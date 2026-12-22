// pose-stream: the animations of a network pose, written (send_animations) and read (u3x_decode_anim).
// The section numbers below are those of spec/S15_pose_stream.md.
// minsize: the helper has little room left (3.5 KB instead of 4 KB).

// the shared tools and the kept functions of section 3
extern "C" {
void u3x_bsw(uint8_t *bs, uint32_t val, uint32_t n);
int u3x_layer_replicated(uintptr_t base, uint32_t layer);
uint8_t *u3x_stream_root(uintptr_t base, uint8_t *anim, uint32_t *phase);
int u3x_anim_lookup(uintptr_t base, uint32_t *group, int32_t *position, uint32_t id, uint8_t *anim, uint8_t **tabs);
uint8_t *u3x_art_tab(uint8_t *group);
int32_t u3x_tab_find(uint8_t *table, uint32_t id);
uint8_t *u3x_anim_by_index(uint8_t *group, int32_t position);
uint32_t u3x_v_frames(const uint8_t *anim);
void u3x_bits_init(void *reader, uint8_t *buf, uint32_t nbytes);
uint32_t u3x_bits_read(void *reader, uint32_t n);
void u3x_frame_fresh(uint8_t *f);
void u3x_bits_frame(uintptr_t base, void *reader, uint8_t *f);
void u3x_bits_vector(uintptr_t base, void *reader, uint8_t *v);
uint8_t *u3x_art_group_sid(uintptr_t base, uint32_t id);
uint8_t *u3x_anim_by_sid(uint8_t *group, uint32_t id);
int u3x_xp_ps3_present(void);
int32_t u3x_ps3_anim_index(uint8_t *group, uint32_t position);
uint8_t *u3x_stream_record(uintptr_t base, uint32_t id);
void u3x_v_begin(void *visitor);
void u3x_v_error(void *visitor, int code);
void u3x_v_blend(void *visitor, uint32_t weight, uint32_t first, uint32_t second, uint32_t into, uint32_t mode);
void u3x_v_anim(void *visitor, uint32_t phase, uint8_t *anim, uint32_t slot);
void u3x_v_mark(void *visitor, uint32_t phase, uint8_t *anim, uint32_t slot, int32_t a7);
void u3x_v_sub0(void *visitor, uint32_t slot);
void u3x_v_sub2(void *visitor);
void u3x_v_sub3(void *visitor, uint32_t slot);
void u3x_v_sub4(void *visitor);
}

// ---- what both directions share
namespace pose_stream {
namespace {

constexpr uint32_t max_entries = 31;           // a table has a 5-bit count
constexpr uint32_t default_animation = 0xfff;  // T3: "the default animation of the character"
constexpr uint32_t own_groups = 7;             // group codes 0..6; 7 = a group by its name id

// The commands of 4.3. The short ones have two bits, the long ones `11` and three more.
enum Short : uint32_t { s_blend = 0, s_blend_full = 1, s_pose = 2, s_long = 3 };
enum Long : uint32_t { l_mirror = 0, l_end = 1, l_edge = 2, l_empty = 3, l_drop = 4, l_other = 5 };

[[gnu::always_inline]] inline uint32_t &diagnostic(uint32_t i) {
    return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450)[i];
}

[[gnu::always_inline]] inline uint32_t name_id(const uint8_t *animation_or_group) {
    return rd<uint32_t>(animation_or_group, 0x18);
}

[[gnu::always_inline]] inline uint32_t entry_width(uint32_t entries) {
    uint32_t n = 1;
    while ((1u << n) < entries) ++n;
    return n;
}

[[gnu::always_inline]] inline uint32_t phase_width(bool wide, uint32_t frames) {
    if (wide || frames > 64) return 16;
    return frames > 8 ? 8 : 4;
}

// A number 0.0..1.0 and its field of n bits (all ones = 1.0).
[[gnu::always_inline]] inline uint32_t to_field(uint32_t number, uint32_t n) {
    return static_cast<uint32_t>(f_to_int(f_mul(number, f_from_int((1 << n) - 1))));
}
[[gnu::always_inline]] inline uint32_t from_field(uint32_t field, uint32_t n) {
    return f_div(f_from_int(static_cast<int32_t>(field)), f_from_int((1 << n) - 1));
}

}  // namespace
}  // namespace pose_stream

// ---- sending (section 5)
namespace r2_G49::g49c {
namespace pose_send {
namespace {

using pose_stream::max_entries, pose_stream::name_id, pose_stream::entry_width, pose_stream::phase_width, pose_stream::to_field;
using enum pose_stream::Short;
using enum pose_stream::Long;

constexpr uint32_t base_layer = 0x7339d08cu;
constexpr uint32_t max_uses = 63;

enum Kind : uint32_t {
    k_end = 4, k_pose = 8, k_blend = 9, k_mirror = 0xa, k_ready = 0xc, k_empty = 0xd,
    k_layer = 0x19, k_state = 0x1a, k_other = 0x1b
};

[[gnu::always_inline]] inline uint32_t kind_of(const uint8_t *command) { return rd<uint16_t>(command, 0); }

// The table stands in front of the commands and its form depends on all of them. So the list is walked twice with the
// same rules: the first time the used animations are noted, the second time the commands are written.
struct Sender {
    uintptr_t base;
    uint8_t *bs;
    uint8_t **tabs;
    const uint8_t *words, *words_end;
    int32_t limit;
    uint32_t stand_in;   // name id of the animation that is sent for a ready pose
    bool writing;
    bool too_many;       // more entries or uses than a stream can have
    uint32_t written;    // uses written so far
    struct Use { uint16_t phase; uint8_t width, entry; } use[max_uses];
    Notes notes;

    // the command at c, or null behind the end of the list
    [[gnu::always_inline]] const uint8_t *command(const uint8_t *c) const {
        return c < words_end && kind_of(c) != k_end && rd<uint16_t>(c, 2) ? c : nullptr;
    }
    [[gnu::always_inline]] const uint8_t *next(const uint8_t *c) const { return command(c + 4 * rd<uint16_t>(c, 2)); }

    // Does a state mark of the same layer stand behind this command?
    [[gnu::always_inline]] bool state_follows(const uint8_t *c) const {
        while ((c = next(c)) && kind_of(c) != k_layer)
            if (kind_of(c) == k_state) return true;
        return false;
    }

    [[gnu::always_inline]] void put(uint32_t value, uint32_t n) {
        if (writing) u3x_bsw(bs, value, n);
    }

    // First walk: one use of an animation (5.4). False when the animation cannot be named.
    [[clang::minsize]] U3X_FN bool note(const uint8_t *c) {
        uint32_t id = stand_in, group = 0, phase = 0;
        uint32_t frames = 1;         // a stand-in without an animation at its position is sent like one with one frame
        int32_t position = -1;
        if (kind_of(c) == k_ready) {
            if (uint8_t *const table = u3x_art_tab(tabs[0])) position = u3x_tab_find(table, id);
            const uint8_t *const anim = position >= 0 ? u3x_anim_by_index(tabs[0], position) : nullptr;
            if (anim) frames = u3x_v_frames(anim);
        } else {
            uint8_t *anim = rd<uint8_t *>(c, 4);
            uint8_t *const whole = u3x_stream_root(base, anim, &phase);
            if (whole) anim = whole;
            id = name_id(anim);
            if (!u3x_anim_lookup(base, &group, &position, id, anim, tabs)) return not_found(id);
            frames = u3x_v_frames(anim);
            if (frames < 2) phase = 0;   // also for a streamed animation
            else if (!whole) phase = f_div(rd<uint32_t>(c, 0x10), f_from_int(static_cast<int32_t>(frames - 1)));
        }
        if (static_cast<uint32_t>(position) > 0xfff) return not_found(id);
        if (too_many) return true;   // the pose is lost, but a missing animation further on counts more (5.6)

        uint32_t e = 0;
        while (e < notes.entries && (notes.group[e] != group || notes.index[e] != static_cast<uint32_t>(position))) ++e;
        if (e == max_entries || notes.uses == max_uses) {
            too_many = true;
            return true;
        }
        if (e == notes.entries) {
            notes.index[e] = static_cast<uint32_t>(position);
            notes.group[e] = group;
            notes.sid[e] = id;
            notes.gsid[e] = group < 8 ? name_id(tabs[group]) : group;
            ++notes.entries;
        }
        Use &u = use[notes.uses++];
        const uint32_t width = phase_width(notes.wide, frames);
        u.entry = static_cast<uint8_t>(e);
        u.width = static_cast<uint8_t>(width);
        u.phase = static_cast<uint16_t>(to_field(phase, width));
        return true;
    }

    // Second walk: the fields of the next use.
    [[gnu::always_inline]] void put_use() {
        const Use &u = use[written++];
        if (notes.entries != notes.uses) put(u.entry, entry_width(notes.entries));
        put(u.phase, u.width);
    }

    // One walk over the list (5.2, 5.3). False when an animation of a sent command cannot be named.
    [[clang::minsize]] U3X_FN bool walk() {
        uint32_t layer = 0;
        int32_t states = 0;        // state marks of this layer so far
        bool silent = false;
        uint32_t depth = 0;        // slots the receiver has in use
        uint32_t newest = 0;       // slot of the newest sent result
        for (const uint8_t *c = command(words); c; c = next(c)) {
            const uint32_t kind = kind_of(c);
            if (kind == k_layer) {
                const uint32_t id = rd<uint32_t>(c, 4);
                if (id == base_layer || layer == base_layer) put(s_long << 3 | l_edge, 5);
                layer = id;
                states = 0;
                silent = !u3x_layer_replicated(base, id);
                continue;
            }
            if (kind == k_state) ++states;
            if (silent) continue;
            const bool late = states >= limit;

            if (kind == k_blend) {
                // the last blend of a layer mixes the whole layer into the body, so it is never late
                if (depth < 2 || (late && state_follows(c))) continue;
                const uint32_t a = rd<uint32_t>(c, 4), b = rd<uint32_t>(c, 8), into = rd<uint32_t>(c, 0xc);
                const uint32_t mode = rd<uint32_t>(c, 0x10), weight = rd<uint32_t>(c, 0x14);
                const bool full = weight == F_ONE;
                put(full ? s_blend_full : s_blend, 2);
                put(b < a, 1);
                put(into == a, 1);
                put(mode == 2 ? 1 : mode == 6 ? 2 : 0, 2);
                if (!full) put(to_field(weight, 8), 8);
                if (into == (a < b ? a : b)) --depth;
                newest = into;
                continue;
            }
            if (late) continue;

            if (kind == k_mirror) {
                const uint32_t back = (newest - rd<uint32_t>(c, 4)) & 3;
                if (back < depth) put((s_long << 3 | l_mirror) << 2 | back, 7);
                continue;
            }
            const bool named = kind == k_pose || kind == k_other;
            if (!named && kind != k_ready && kind != k_empty) continue;
            if (kind == k_empty) {
                put(s_long << 3 | l_empty, 5);
            } else if (!writing) {
                if (!note(c)) return false;
            } else {
                if (kind == k_other) put(s_long << 3 | l_other, 5);
                else put(s_pose, 2);
                put_use();
            }
            ++depth;
            newest = rd<uint32_t>(c, named ? 0xc : 4);
        }
        return true;
    }
};

}  // namespace
}  // namespace pose_send

[[clang::minsize]] U3X_FN bool send_animations(uintptr_t base, uint8_t *bs, const uint8_t *words, uint32_t count, uint8_t **tabs,
                            int32_t player, int32_t limit, bool wide) {
    pose_send::Sender s;
    s.base = base;
    s.bs = bs;
    s.tabs = tabs;
    s.words = words;
    s.words_end = words + 4ull * count;
    s.limit = limit;
    s.stand_in = player ? 0x86dfee10u : 0x1a1c52d3u;
    s.too_many = false;
    s.written = 0;
    s.notes.wide = wide;
    s.notes.entries = s.notes.uses = 0;
    s.notes.group[0] = s.notes.gsid[0] = 0;   // an empty table still has one group code, 0

    s.writing = false;
    if (!s.walk()) return false;
    if (s.too_many) {
        ++pose_stream::diagnostic(70);
        return false;
    }
    if (wide && !u3x_shared_animation_notes(base, s.notes, tabs, s.stand_in)) return false;

    write_table(bs, &s.notes);
    s.writing = true;
    s.walk();
    u3x_bsw(bs, pose_stream::s_long << 3 | pose_stream::l_end, 5);
    return true;
}

}  // namespace r2_G49::g49c

// ---- receiving (section 6)
namespace pose_stream {
namespace {

// The defects of 6.4.
enum Defect : int { d_none = 0, d_cut_off = 1, d_no_slots = 2, d_no_group = 3, d_no_animation = 4, d_no_entry = 11, d_empty = 12 };

struct Receiver {
    alignas(8) uint8_t reader[0x20];
    uint8_t *visitor;
    uintptr_t base;
    uint8_t **tabs;
    int32_t default_position, skeleton;
    bool wide, in_order, one_group;
    uint32_t entries;
    uint32_t used;                       // animation commands so far
    uint32_t name[max_entries];
    uint8_t *group[max_entries];         // null: not there

    [[gnu::always_inline]] uint32_t take(uint32_t n) { return u3x_bits_read(reader, n); }
    [[gnu::always_inline]] bool cut_off() const { return rd<uint32_t>(reader, 0x18) != 0; }
    [[gnu::always_inline]] uint32_t position() const { return rd<uint32_t>(reader, 8); }
    // the visitor is done, or one of its functions has set an error
    [[gnu::always_inline]] bool stopped() const { return rd<uint8_t>(visitor, 0x14c) || rd<int32_t>(visitor, 0x154); }

    // P1 to P7 (4.1)
    [[gnu::always_inline]] void read_head(bool camera) {
        wide = take(1);
        const bool attached = take(1);
        *reinterpret_cast<uint32_t *>(visitor + 0x140) = attached ? take(13) : 0;
        u3x_bits_frame(base, reader, visitor);
        if (!camera) return;
        alignas(16) uint8_t unused[0x60];
        u3x_frame_fresh(unused);
        u3x_bits_frame(base, reader, unused);
        take(8);
        u3x_bits_vector(base, reader, unused);
    }

    // T1 to T5 (4.2)
    [[gnu::always_inline]] void read_table() {
        entries = take(5);
        in_order = take(1);
        for (uint32_t i = 0; i < entries; ++i) name[i] = take(wide ? 32 : 12);
        one_group = take(1);
        for (uint32_t i = 0; i < (one_group ? 1 : entries); ++i) {
            const uint32_t code = take(3);
            group[i] = code < own_groups ? tabs[code] : u3x_art_group_sid(base, take(32));
        }
    }

    // The fields of an animation command: the animation and the phase for the visitor (6.3).
    [[gnu::always_inline]] Defect read_animation(uint8_t *&anim, uint32_t &phase) {
        const uint32_t entry = in_order ? used++ : take(entry_width(entries));
        if (entry >= entries) return d_no_entry;
        uint8_t *const from = group[one_group ? 0 : entry];
        if (!from) return d_no_group;

        const uint32_t called = name[entry];
        if (called == default_animation) anim = tabs[0] ? u3x_anim_by_index(tabs[0], default_position) : nullptr;
        else if (wide) anim = u3x_anim_by_sid(from, called);
        else anim = u3x_anim_by_index(from, u3x_xp_ps3_present() ? u3x_ps3_anim_index(from, called)
                                                                 : static_cast<int32_t>(called));
        if (!anim || !rd<const void *>(anim, 0x28)) return d_no_animation;

        const uint32_t width = phase_width(wide, u3x_v_frames(anim));
        phase = from_field(take(width), width);
        if (rd<uint32_t>(anim, 0x24) & 4) {   // streamed: played by the clock of its own record
            const uint32_t id = name_id(anim);
            const uint8_t *const record = u3x_stream_record(base, id);
            phase = record ? rd<uint32_t>(record, 0x20) : 0;
            anim = record ? game_call<uint8_t *>(base + 0xfd4c60, anim, id, &phase) : nullptr;
        }
        return d_none;
    }

    // The commands (4.3) up to the end command, a defect, or a visitor that stops the reading.
    [[gnu::always_inline]] Defect read_commands() {
        uint32_t n = 0;   // slots in use
        while (!stopped()) {
            const uint32_t op = take(2);
            const uint32_t sub = op == s_long ? take(3) : 0;

            // All fields first: no call is made for a command that is cut off.
            uint32_t order = 0, target = 0, mode = 0, back = 0, weight = F_ONE, phase = 0;
            uint8_t *anim = nullptr;
            const bool other = op == s_long && sub == l_other;
            if (op == s_blend || op == s_blend_full) {
                order = take(1);
                target = take(1);
                mode = take(2);
                if (op == s_blend) weight = from_field(take(8), 8);
            } else if (op == s_pose || other) {
                if (const Defect d = read_animation(anim, phase)) return d;
            } else if (sub == l_mirror) {
                back = take(2);
            }
            if (cut_off()) return d_cut_off;

            if (op == s_blend || op == s_blend_full) {
                if (n < 2) return d_no_slots;
                const uint32_t lower = n - 2, upper = n - 1;
                const uint32_t first = order ? upper : lower, second = order ? lower : upper;
                const uint32_t into = target ? first : second;
                if (into == lower) --n;
                u3x_v_blend(visitor, weight, first, second, into, mode == 1 ? 2 : mode == 2 ? 6 : 1);
            } else if (op == s_pose) {
                u3x_v_anim(visitor, phase, anim, n++);
            } else if (other) {
                u3x_v_mark(visitor, phase, anim, n++, skeleton);
            } else if (sub == l_end) {
                break;
            } else if (sub == l_mirror) {
                if (back < n) u3x_v_sub0(visitor, n - 1 - back);
            } else if (sub == l_edge) {
                u3x_v_sub2(visitor);
            } else if (sub == l_empty) {
                u3x_v_sub3(visitor, n++);
            } else if (sub == l_drop && n) {
                --n;
                u3x_v_sub4(visitor);
            }
        }
        return d_none;
    }
};

}  // namespace
}  // namespace pose_stream

extern "C" [[clang::minsize]] U3X_FN void u3x_decode_anim(void *visitor, uint8_t *bits, uint32_t nbytes, uint32_t flags, uint8_t **tabs,
                                       int32_t a4, int32_t a5, int32_t a6, int32_t a7) {
    uint8_t *const v = static_cast<uint8_t *>(visitor);
    u3x_v_begin(visitor);
    *reinterpret_cast<int32_t *>(v + 0x138) = a4;
    *reinterpret_cast<int32_t *>(v + 0x13c) = a5;
    if (!nbytes) {
        u3x_v_error(visitor, pose_stream::d_empty);
        return;
    }
    pose_stream::Receiver r;
    r.visitor = v;
    r.base = rd<uintptr_t>(v, 0x120);
    r.tabs = tabs;
    r.default_position = a6;
    r.skeleton = a7;
    r.used = 0;
    u3x_bits_init(r.reader, bits, nbytes);
    r.read_head(flags & 1);
    r.read_table();
    const pose_stream::Defect defect = r.read_commands();
    pose_stream::diagnostic(101) = r.position();   // before the error is reported: its log line shows the position
    if (defect) u3x_v_error(visitor, r.cut_off() ? pose_stream::d_cut_off : defect);
}
