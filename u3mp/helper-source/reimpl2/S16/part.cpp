// emblem-look: emblems, hats, taunts and the lobby character's kit. Numbers of chapters: spec/S16_emblem_look.md.
// Needs the names of CONVENTIONS.h, and for plan_layer the file's own struct Layer.
// Every chapter is complete in itself: its declarations, its private helpers in a namespace of their own, its functions.

// ---------------------------------------------------------------------------------------------------------------------
// 1. The right emblem on characters, the lobby banner and the editor's board

extern "C" uint8_t *u3h_ext(void);
extern "C" uint8_t *u3x_emblem_object_player(uintptr_t b, const uint8_t *object);
extern "C" uint8_t *u3x_emblem_team_player(uintptr_t b, int32_t team);
extern "C" int u3x_emblem_tag(uintptr_t b, const uint8_t *spawner, uint32_t tag);
extern "C" int u3h_emb_is_record(uint64_t address);
extern "C" U3X_FN int u3x_emblem_look(uintptr_t b, const uint64_t *regs);

namespace emblem_on_object {

[[gnu::always_inline]] inline uint32_t &note(uint32_t n) { return *reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450 + 4 * n); }

// The two emblem records an object shows: one for its first changeable picture, one for its second.
struct Pair { uint64_t first, second; };

[[gnu::always_inline]] inline uint64_t empty_record(uintptr_t b) { return at<uint64_t>(b + 0x17c34b8); }

// In a match an object wears the emblem of its player, else the one its team uses, else none.
U3X_FN static Pair pair_in_match(uintptr_t b, const uint8_t *object) {
    const uint8_t *player = u3x_emblem_object_player(b, object);
    if (!player) player = u3x_emblem_team_player(b, game_call<int32_t>(b + 0x737eb0, b + 0x17cb060));
    if (!player) return {empty_record(b), empty_record(b)};
    return {rd<uint64_t>(player, 0x7e8), rd<uint64_t>(player, 0x7f0)};
}

// In the menus everything wears the emblem being edited; only the editor's board shows the flat version of it.
U3X_FN static Pair pair_in_menus(uintptr_t b, const uint8_t *object) {
    const uint64_t flat = at<uint64_t>(b + 0x17c34a8), sprayed = at<uint64_t>(b + 0x17c34b0);
    const bool board = u3x_emblem_tag(b, rd<const uint8_t *>(object, 0x38), 0x32f2d823u) != 0;
    return {board ? flat : sprayed, sprayed};
}

// For the log: which mesh the object is drawn with.
U3X_FN static void note_mesh(uintptr_t b, const uint8_t *object) {
    const uint8_t *drawing = rd<const uint8_t *>(object, 0x130);
    if (!drawing || !rd<uint32_t>(drawing, 0x18)) return;
    const uint8_t *part = rd<const uint8_t *>(drawing, 0x10);
    if (!part || !rd<uint8_t>(part, 0x60)) return;
    const uint8_t *mesh = rd<const uint8_t *>(part, 0);
    const uint8_t *info = mesh ? game_call<const uint8_t *>(b + 0xe48ea0, mesh) : nullptr;
    if (info) note(144) = rd<uint32_t>(info, 0xd4);
}

[[gnu::always_inline]] inline bool in_menu_scene(uintptr_t b, const uint8_t *object) {
    const uint8_t *const *character = at<const uint8_t *const *>(b + 0x17bcf10);
    return character && *character == object;
}

extern "C" U3X_FN int u3x_emblem_look(uintptr_t b, const uint64_t *regs) {
    if (note(0) & 0x4000u) return 0;   // emblems are off: the game does its own thing
    uint8_t *object = reinterpret_cast<uint8_t *>(regs[5]);
    if (!object) return 1;

    const bool match = at<int32_t>(b + 0x17d1868) == 2;
    const uint32_t kind = rd<uint32_t>(object, 0x30);
    if (match && (kind == 0xb95beddbu || kind == 0x2db62a42u)) {
        // A flag or banner of the map: its picture comes from elsewhere, it only has to be drawn.
        const uint8_t *table = rd<const uint8_t *>(object, 0x240);
        if (table && rd<uint64_t>(table, 8)) ++*reinterpret_cast<uint32_t *>(object + 0x258);
        return 1;
    }

    const Pair own = match ? pair_in_match(b, object) : pair_in_menus(b, object);
    const uint64_t empty = empty_record(b);
    const uintptr_t table_count = rd<uintptr_t>(rd<const void *>(object, 0), 0x2c0);
    const int32_t count = game_call<int32_t>(table_count, static_cast<const uint8_t *>(object));

    uint32_t written = 0, replaced = 0, absent = 0, without_entry = 0;
    uint64_t entry = 0, last_picture = 0;
    for (int32_t i = 0; i < count; ++i) {
        entry = i == 0 ? own.first : i == 1 ? own.second : i == 2 ? empty : 0;
        if (!entry) ++without_entry;
        const uint64_t record = entry ? entry : empty;   // nobody's emblem: an empty picture, not an old one
        if (!u3h_emb_is_record(record)) continue;
        uint8_t *table = rd<uint8_t *>(object, 0x240 + 8 * static_cast<uintptr_t>(i));
        if (!table) { ++absent; continue; }
        const uint64_t picture = at<uint64_t>(record);
        if (!picture) continue;
        uint64_t &shown = *reinterpret_cast<uint64_t *>(table + 8);
        if (shown) ++replaced;
        shown = last_picture = picture;
        ++written;
    }

    // What happened, for the log.
    ++note(118);
    ++note(133);
    note(119) += written;
    if (match) ++note(135);
    note(136) += absent;
    if (in_menu_scene(b, object)) note(137) += written;
    if (written) {
        note(138) = static_cast<uint32_t>(last_picture);
        note(139) = static_cast<uint32_t>(last_picture >> 32);
    }
    note(140) += replaced;
    note(141) = kind;
    note(142) += without_entry;
    note(143) = static_cast<uint32_t>(regs[5]);
    note_mesh(b, object);
    if (count > 0) {
        note(134) = static_cast<uint32_t>(count);
        const bool edited = entry == at<uint64_t>(b + 0x17c34a8) || entry == at<uint64_t>(b + 0x17c34b0);
        note(145) = !entry ? 3 : edited ? 2 : 1;
    }
    return 1;
}

}  // namespace emblem_on_object

// ---------------------------------------------------------------------------------------------------------------------
// 2. The emblem manager: whose emblem gets painted next

extern "C" uint8_t *u3h_ext(void);
extern "C" uint8_t *u3h_emb_np(uintptr_t b, uint32_t index);
extern "C" int u3x_emb_valid(const uint8_t *player);
extern "C" uint32_t u3x_emb_local(uintptr_t b);
extern "C" uint8_t *u3h_emb_profile(uintptr_t b, uint32_t user);
extern "C" uint8_t *u3h_emb_records(uint8_t **flag);
extern "C" void u3h_emb_new_records(uintptr_t b, uint32_t place, uint32_t size);
extern "C" void u3h_emb_set_record(uintptr_t b, uint8_t *player, int32_t k, uint64_t record);
extern "C" void u3h_emb_free_record(uintptr_t b, uint64_t record);
extern "C" uint64_t u3h_emb_alloc_default(uintptr_t b);
extern "C" void u3h_emb_bind(uintptr_t b, void *s);
extern "C" void u3h_cg_log(const char *text, int32_t value);
extern "C" U3X_FN void u3x_emblem_players(uintptr_t b, void *s);
extern "C" U3X_FN void u3x_emblem_editor(uintptr_t b, void *s);
extern "C" U3X_FN void u3x_emblem_update(uintptr_t b, void *s);
extern "C" U3X_FN int u3x_emblem_netinit(uintptr_t b, void *s);
namespace r2_G58 { extern uint32_t emb_notes_left; }

namespace emblem_queue {

U3X_RO const char asked_again[] = "emblem: menus without the editor emblem, asked again ";

struct Layers { uint8_t bytes[32]; };   // the four layers of one emblem

struct Manager {
    uint8_t mode;             // 0 = match, else menus
    uint8_t turn;             // 1 = the painter has this frame, 0 = it rests
    uint8_t failed;           // the painter still waits for a picture
    uint8_t gap_03;
    int32_t editor_count;
    Layers editor_layers;
    int32_t player_count;
    Layers player_layers;
    uint32_t user;            // whose emblem the editor's layers are
    uint64_t player_pair[2];  // records being painted for a net player
    int32_t player;           // the net player in work, -1 = nobody
    uint32_t gap_64;
    uint64_t editor_pair[2];
    uint64_t empty_record;
    uint32_t gap_80;
    int32_t countdown;        // frames left of the editor's request
};
static_assert(__builtin_offsetof(Manager, player_layers) == 0x2c && __builtin_offsetof(Manager, player_pair) == 0x50 &&
              __builtin_offsetof(Manager, editor_pair) == 0x68 && __builtin_offsetof(Manager, countdown) == 0x84);

[[gnu::always_inline]] inline Manager &manager(uintptr_t b) { return at<Manager>(b + 0x17c3440); }
[[gnu::always_inline]] inline uint32_t &note(uint32_t n) { return *reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450 + 4 * n); }

// Lets the painter work in this frame, or not.
U3X_FN static void let_paint(bool yes) {
    uint8_t *flag = nullptr;
    u3h_emb_records(&flag);
    *flag = yes ? 1 : 0;
}

// Every second frame is the painter's.
U3X_FN static void next_turn(Manager &m) {
    m.turn = m.turn ? 0 : 1;
    let_paint(m.turn != 0);
}

[[gnu::always_inline]] inline void set_pin(uint64_t record, uint16_t pin) {
    if (record) at<uint16_t>(record + 0x24) = pin;
}
[[gnu::always_inline]] inline void set_pins(const uint64_t (&pair)[2], uint16_t pin) {
    set_pin(pair[0], pin);
    set_pin(pair[1], pin);
}

// The first net player who takes part and has no finished emblem yet, or -1.
U3X_FN static int32_t first_waiting(uintptr_t b) {
    for (uint32_t i = 0; i < 10; ++i) {
        const uint8_t *player = u3h_emb_np(b, i);
        if (!player || !u3x_emb_valid(player)) continue;
        if (!rd<uint64_t>(player, 0x7e8) || !rd<uint64_t>(player, 0x7f0)) return static_cast<int32_t>(i);
    }
    return -1;
}

[[gnu::always_inline]] inline bool texture_loading(uintptr_t b) {
    const uint8_t *loader = at<const uint8_t *>(b + 0x1b37530);
    return loader && rd<uint64_t>(loader, 0x20);
}

// A net player comes into work: something to paint on, the emblem to paint, and the painter ready for a fresh start.
U3X_FN static void start_player(uintptr_t b, Manager &m, int32_t index) {
    u3h_emb_new_records(b, 0x50, 0x80);
    let_paint(true);
    m.turn = 1;

    const uint8_t *player = u3h_emb_np(b, static_cast<uint32_t>(index));
    m.player_count = 4;
    m.player_layers = rd<Layers>(player, 0x980);

    m.failed = 0;   // what an earlier emblem still waited for does not count for this one
    m.player = index;
}

// The painter is through with a net player: hand the emblem over, or drop a half-painted one (the player waits on).
U3X_FN static void finish_player(uintptr_t b, Manager &m) {
    uint8_t *player = u3h_emb_np(b, static_cast<uint32_t>(m.player));
    const bool good = player && !m.failed;
    for (int32_t k = 0; k < 2; ++k) {
        const uint64_t record = m.player_pair[k];
        m.player_pair[k] = 0;
        if (good) {
            set_pin(record, 0);
            u3h_emb_set_record(b, player, k, record);
        } else {
            u3h_emb_free_record(b, record);
        }
    }
    if (good) note(121) += 2;
    m.player = -1;
    let_paint(false);
}

// Has the menu user's emblem painted from the start.
U3X_FN static void new_request(uintptr_t b, void *s) {
    Manager &m = manager(b);
    ++note(120);
    m.user = u3x_emb_local(b);
    if (const uint8_t *profile = u3h_emb_profile(b, m.user)) m.editor_layers = rd<Layers>(profile, 0);
    m.editor_count = 4;
    m.player = -1;
    m.countdown = 4;
    m.turn = 1;
    u3h_emb_new_records(b, 0x68, 0x100);
    u3h_emb_bind(b, s);
    let_paint(true);
}

// Another user has the menus now: keep the old user's emblem, take up the new user's.
U3X_FN static void change_user(uintptr_t b, Manager &m, uint32_t user) {
    if (const uint8_t *profile = u3h_emb_profile(b, user)) {
        game_call<void>(b + 0x66c190, reinterpret_cast<uint8_t *>(&m));   // saves the layers for m.user: still the old one
        m.editor_layers = rd<Layers>(profile, 0);
    }
    m.user = user;
    m.editor_count = 4;
}

// One frame of the editor's emblem. A request is painted twice, with a pause after each time; pictures that are not
// loaded yet start it over.
U3X_FN static void editor_frame(uintptr_t b, void *s) {
    Manager &m = manager(b);
    if (!m.editor_pair[0]) {   // a match has taken the records away
        new_request(b, s);
        if (r2_G58::emb_notes_left) {
            --r2_G58::emb_notes_left;
            u3h_cg_log(asked_again, 0);
        }
        return;
    }
    if (m.failed || m.countdown > 2) {
        m.countdown = m.failed ? 4 : m.countdown - 1;
        set_pins(m.editor_pair, 1);
        next_turn(m);
        return;
    }
    if (m.countdown == 2) {
        m.countdown = 1;
    } else {
        m.countdown = 0;
        set_pins(m.editor_pair, 0);
    }
    let_paint(false);
}

// In a match: one net player after the other.
extern "C" U3X_FN void u3x_emblem_players(uintptr_t b, void *) {
    Manager &m = manager(b);
    if (m.player < 0) {
        const int32_t index = texture_loading(b) ? -1 : first_waiting(b);
        if (index < 0) let_paint(false);
        else start_player(b, m, index);
    } else if (m.turn) {
        m.turn = 0;   // the painter had the last frame and rests in this one
        let_paint(false);
    } else {
        finish_player(b, m);
    }
}

// In the menus: the emblem of the menu user has to be painted. A request that already runs just starts counting again.
extern "C" U3X_FN void u3x_emblem_editor(uintptr_t b, void *s) {
    Manager &m = manager(b);
    if (!m.mode) return;
    if (!m.countdown) {
        new_request(b, s);
    } else {
        m.countdown = 4;
        ++note(120);
    }
}

// Every frame, straight before the painter.
extern "C" U3X_FN void u3x_emblem_update(uintptr_t b, void *s) {
    Manager &m = manager(b);
    if (!m.mode) {
        set_pins(m.editor_pair, 0);
        u3x_emblem_players(b, s);
        return;
    }
    const uint32_t user = u3x_emb_local(b);
    if (user != m.user) {
        change_user(b, m, user);
        u3x_emblem_editor(b, s);
    }
    editor_frame(b, s);
}

// When multiplayer starts.
extern "C" U3X_FN int u3x_emblem_netinit(uintptr_t b, void *s) {
    if (note(0) & 0x4000u) return 0;
    Manager &m = manager(b);
    if (!m.empty_record) m.empty_record = u3h_emb_alloc_default(b);
    set_pin(m.empty_record, 0);
    u3h_emb_bind(b, s);
    ++note(127);
    if (m.mode) {
        u3x_emblem_editor(b, s);
        ++note(146);
    }
    return 1;
}

}  // namespace emblem_queue

// ---------------------------------------------------------------------------------------------------------------------
// 3. Where the pictures of an emblem lie. Coordinates count from the left and the top edge; a whole side is 1.

extern "C" U3X_FN void u3x_emb_layer_uv(uint32_t *uv, uint32_t s, uint32_t cs, uint32_t sn);
extern "C" U3X_FN void u3x_emb_drip_quad(uint32_t *q, const uint8_t *point, uint32_t grid, uint32_t s, uint32_t cs,
                                         uint32_t sn, uint32_t half);

namespace emblem_place {

constexpr uint32_t F_HALF = 0x3f000000u, F_QUARTER = 0x3e800000u;

[[gnu::always_inline]] inline uint32_t half_plus(uint32_t a) { return f_add(F_HALF, a); }
[[gnu::always_inline]] inline uint32_t half_minus(uint32_t a) { return f_sub(F_HALF, a); }

// How far a grid coordinate is from the middle of the layer, in layer sides.
[[gnu::always_inline]] inline uint32_t from_middle(int32_t v, uint32_t grid) { return f_sub(f_div(f_from_int(v), grid), F_HALF); }

// An edge of a picture on the sheet of 4 x 4 pictures.
[[gnu::always_inline]] inline uint32_t sheet_edge(uint32_t i) { return f_mul(f_from_int(static_cast<int32_t>(i)), F_QUARTER); }

// Which point of the layer's picture lies on each corner of the emblem.
extern "C" U3X_FN void u3x_emb_layer_uv(uint32_t *uv, uint32_t s, uint32_t cs, uint32_t sn) {
    // The corners are half a side away from the centre both ways, so only the sum and the difference of the two turned
    // half sides occur, each with either sign.
    const uint32_t reach = f_div(F_HALF, s);
    const uint32_t c = f_mul(cs, reach), d = f_mul(sn, reach);
    const uint32_t sum = f_add(c, d), diff = f_sub(c, d);
    uv[0] = half_minus(diff);   // bottom left
    uv[1] = half_plus(sum);
    uv[2] = half_minus(sum);    // top left
    uv[3] = half_minus(diff);
    uv[4] = half_plus(diff);    // top right
    uv[5] = half_minus(sum);
    uv[6] = half_plus(sum);     // bottom right
    uv[7] = half_plus(diff);
}

// Where a drip lies on the emblem, and where its picture lies on the sheet.
extern "C" U3X_FN void u3x_emb_drip_quad(uint32_t *q, const uint8_t *point, uint32_t grid, uint32_t s, uint32_t cs,
                                         uint32_t sn, uint32_t half) {
    // The drip's middle moves, grows and turns with its layer; the drip itself stays upright.
    const uint32_t x = from_middle(rd<int32_t>(point, 4), grid), y = from_middle(rd<int32_t>(point, 8), grid);
    const uint32_t across = half_plus(f_mul(s, f_sub(f_mul(x, cs), f_mul(y, sn))));
    const uint32_t down = half_plus(f_mul(s, f_add(f_mul(x, sn), f_mul(y, cs))));
    q[0] = f_sub(across, half);
    q[1] = f_add(across, half);
    q[2] = f_sub(down, half);
    q[3] = f_add(down, half);

    const uint32_t picture = rd<uint32_t>(point, 0), column = picture % 4, row = picture / 4;
    q[4] = sheet_edge(column);
    q[5] = sheet_edge(column + 1);
    q[6] = sheet_edge(row);
    q[7] = sheet_edge(row + 1);
}

}  // namespace emblem_place

// ---------------------------------------------------------------------------------------------------------------------
// 4. What one layer of an emblem consists of

extern "C" uint8_t *u3h_emb_h(uintptr_t b, void *s, uintptr_t place);
extern "C" uint8_t *u3h_emb_cache(uintptr_t b, const char *name);

namespace emblem_layer {

U3X_RO const char spray_name[] = "emblems/spray-01";
U3X_RO const char drips_name[] = "emblems/emblem-16-drips";

constexpr uint32_t F_255 = 0x437f0000u, F_FULL_TURN = 0x40c90fdbu;   // 255, 2 pi

[[gnu::always_inline]] inline bool loaded(const uint8_t *texture) { return texture && texture[0x10]; }

// Gets a picture that all layers share. A loaded one is kept: an earlier layer may need it.
U3X_FN static bool get_shared(uintptr_t b, const char *name, uint8_t *&texture) {
    if (loaded(texture)) return true;
    uint8_t *found = u3h_emb_cache(b, name);
    if (!loaded(found)) return false;
    texture = found;
    return true;
}

[[gnu::always_inline]] inline int32_t entry_count(const uint8_t *list) { return list ? rd<int32_t>(list, 0) : 0; }

// The entry of a list that a layer's byte stands for.
[[gnu::always_inline]] inline uint32_t choose(const uint8_t *list, uint8_t byte) {
    const int32_t count = entry_count(list);
    return count > 0 ? byte % static_cast<uint32_t>(count) : 0;
}

// From `low` at byte 0 to `high` at byte 255, evenly.
[[gnu::always_inline]] inline uint32_t between(uint32_t low, uint32_t high, uint8_t byte) {
    return f_div(f_add(f_mul(low, f_from_int(255 - byte)), f_mul(high, f_from_int(byte))), F_255);
}

}  // namespace emblem_layer

namespace r2_G57 { namespace g57a {

U3X_FN void plan_layer(uintptr_t b, void *s, uint32_t sl, uint32_t n, Layer &l, uint8_t *&mask_info,
                       uint8_t *&drips_info) {
    namespace el = ::emblem_layer;
    uint8_t &failed = at<uint8_t>(b + 0x17c3442);
    const bool net_player = at<int32_t>(b + 0x17c34a0) >= 0;
    const uint8_t *data = reinterpret_cast<const uint8_t *>(b + (net_player ? 0x17c346c : 0x17c3448) + 8 * n);
    l.data = data;
    l.plan = 0;

    const uint8_t *pictures = u3h_emb_h(b, s, 0x1b67e60 + 0x18 * n);
    const uint32_t picture = el::choose(pictures, data[0]);

    // The game loads one picture at a time and forgets what it is asked for meanwhile, so everything the emblem will want
    // is asked for as early as possible: the layer's own picture, then the shared ones, needed by this layer or not.
    uint8_t *texture = nullptr;
    if (picture) {
        texture = game_call<uint8_t *>(b + 0x66bc30, reinterpret_cast<uint8_t *>(b + 0x17c3440), static_cast<int32_t>(n));
    }
    const bool spray_there = el::get_shared(b, el::spray_name, mask_info);
    if (!picture) return;   // an empty layer

    // Something is not loaded yet: leave the layer out for now and have the emblem painted again later.
    if (!el::loaded(texture) || (sl && !spray_there)) {
        failed = 1;
        return;
    }
    l.plan = 1;
    l.texture = texture;

    const bool drips_there = el::get_shared(b, el::drips_name, drips_info);
    const uint8_t *entries = rd<const uint8_t *>(pictures, 8);
    const uint8_t *drips = sl && entries ? rd<const uint8_t *>(entries, 0x18 * picture + 0x10) : nullptr;
    if (drips) {
        if (drips_there) {
            l.plan = 3;
            l.decals = drips;
        } else {
            failed = 1;   // painted without its drips until they are there
        }
    }

    l.angle = f_div(f_mul(el::F_FULL_TURN, f_from_int(data[1])), el::F_255);
    const uint8_t *sizes = u3h_emb_h(b, s, 0x1b67ee0 + 0x18 * n);
    l.scale = sizes ? el::between(rd<uint32_t>(sizes, 0), rd<uint32_t>(sizes, 4), data[2]) : 0;

    const uint8_t *colours = u3h_emb_h(b, s, 0x1b67ec0);
    const uint8_t *palette = el::entry_count(colours) > 0 ? rd<const uint8_t *>(colours, 8) : nullptr;
    const uint8_t *colour = palette ? palette + 12 * el::choose(colours, data[4]) : nullptr;
    l.red = colour ? rd<uint32_t>(colour, 0) : 0;
    l.green = colour ? rd<uint32_t>(colour, 4) : 0;
    l.blue = colour ? rd<uint32_t>(colour, 8) : 0;
}

} }  // namespace r2_G57::g57a

// ---------------------------------------------------------------------------------------------------------------------
// 5. What a hat does, and how the player card shows it

extern "C" uint8_t *u3h_ext(void);
extern "C" uint8_t *u3h_np119(void);
extern "C" uint8_t *u3x_netgame_cur(uintptr_t base, void *s);
extern "C" uint8_t *u3x_stat_icon(uintptr_t base, void *s, uint32_t stat, uint32_t value);
extern "C" uint8_t *u3x_sym_table(void *s, uint32_t id);
extern "C" U3X_FN void u3x_hat_mods(uintptr_t base, void *s, uint8_t *player);
extern "C" U3X_FN uint8_t *u3x_hat_icon(uintptr_t base, void *s, uint8_t *player, int32_t i);

namespace worn_items {

constexpr uint32_t MODIFIER_TABLE = 0xb8a3581bu;
constexpr uintptr_t GET_LOOK = 0x784b20, GET_ITEM = 0x9952a0;

// How the two game functions begin in the game version they are known in.
U3X_RO const uint8_t look_begins[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x48, 0x89, 0xfb, 0x40, 0x0f};
U3X_RO const uint8_t item_begins[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54};

[[gnu::always_inline]] inline uint32_t &note(uint32_t n) { return *reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450 + 4 * n); }

U3X_FN static bool begins_with(uintptr_t function, const uint8_t (&bytes)[12]) {
    for (uint32_t i = 0; i < 12; ++i)
        if (at<const uint8_t>(function + i) != bytes[i]) return false;
    return true;
}

[[gnu::always_inline]] inline bool known_version(uintptr_t base) {
    return begins_with(base + GET_LOOK, look_begins) && begins_with(base + GET_ITEM, item_begins);
}

// A net player can play without the effects of hats.
U3X_FN static bool switched_off(uintptr_t base, const uint8_t *player) {
    const uintptr_t address = reinterpret_cast<uintptr_t>(player);
    for (uint32_t k = 0; k < 10; ++k)
        if (address == base + 0x17cb3f0 + 0x9c0 * k) return u3h_np119()[8 * k + 5] != 0;
    return false;
}

[[gnu::always_inline]] inline const uint8_t *look_of(uintptr_t base, uint8_t *player) {
    return game_call<const uint8_t *>(base + GET_LOOK, player, uint32_t{0});
}

// The item the player wears as this part (0 = the hat), or null.
[[gnu::always_inline]] inline const uint8_t *worn(uintptr_t base, const uint8_t *look, uint32_t part) {
    return game_call<const uint8_t *>(base + GET_ITEM, uint64_t{0}, uint32_t{look[0]}, uint32_t{look[1]}, part, uint32_t{look[2 + part]});
}

// The player's list of modifiers has 16 places.
[[gnu::always_inline]] inline uint32_t &list_length(uint8_t *player) { return *reinterpret_cast<uint32_t *>(player + 0x84c); }

// Puts one modifier (stat, value) at the end of the player's list; false when the list is full.
U3X_FN static bool add_modifier(uint8_t *player, const uint8_t *pair, uint32_t part) {
    if (list_length(player) >= 16) return false;
    uint8_t *entry = player + 0x850 + 16 * static_cast<uintptr_t>(list_length(player)++);
    uint32_t *words = reinterpret_cast<uint32_t *>(entry);
    words[0] = rd<uint32_t>(pair, 0);
    words[1] = rd<uint32_t>(pair, 4);
    words[2] = part + 2;
    entry[0xc] = 4;
    entry[0xd] = 0;
    return true;
}

// Adds all that an item brings; it can have several rows in the table. False when something found no place.
U3X_FN static bool add_item(uint8_t *player, const uint8_t *table, uint32_t item, uint32_t part) {
    const uint8_t *row = rd<const uint8_t *>(table, 8);
    bool all = true;
    for (int32_t r = rd<int32_t>(table, 0); r > 0; --r, row += 16) {
        const uint8_t *pair = rd<const uint8_t *>(row, 8);
        if (rd<uint32_t>(row, 0) != item || !pair) continue;
        for (int32_t p = rd<int32_t>(row, 4); p > 0; --p, pair += 8)
            if (!add_modifier(player, pair, part)) all = false;
    }
    return all;
}

// Gives a net player what the worn items bring, on top of what the game has put into the list.
extern "C" U3X_FN void u3x_hat_mods(uintptr_t base, void *s, uint8_t *player) {
    if (!player || (note(0) & 0x40u) || !known_version(base) || switched_off(base, player)) return;
    if (!at<uint8_t>(base + 0x17d5c61) || !at<uint32_t>(base + 0x17d1868)) return;   // no multiplayer, no match
    const uint8_t *game_kind = u3x_netgame_cur(base, s);
    if (game_kind && rd<uint32_t>(game_kind, 0x6c)) return;
    if (!game_call<uint8_t>(base + 0x73fbc0, base + 0x17cb060)) return;
    const uint8_t *table = u3x_sym_table(s, MODIFIER_TABLE);
    if (!table) return;
    ++note(48);

    const uint8_t *look = look_of(base, player);
    if (!look || !rd<const uint8_t *>(table, 8)) return;
    const uint32_t before = list_length(player);
    bool all = true;
    for (uint32_t part = 0; part < 5; ++part) {
        const uint8_t *item = worn(base, look, part);
        if (item && !add_item(player, table, rd<uint32_t>(item, 0), part)) all = false;
    }
    note(47) += list_length(player) - before;
    if (!all) ++note(49);
}

// The picture for effect `i` of the worn hat on the player card.
extern "C" U3X_FN uint8_t *u3x_hat_icon(uintptr_t base, void *s, uint8_t *player, int32_t i) {
    if (!player || !known_version(base) || switched_off(base, player)) return nullptr;
    const uint8_t *table = u3x_sym_table(s, MODIFIER_TABLE);
    const uint8_t *rows = table ? rd<const uint8_t *>(table, 8) : nullptr;
    const uint8_t *look = rows ? look_of(base, player) : nullptr;
    const uint8_t *hat = look ? worn(base, look, 0) : nullptr;
    if (!hat) return nullptr;

    const int32_t row_count = rd<int32_t>(table, 0);
    for (int32_t r = 0; r < row_count; ++r) {
        const uint8_t *row = rows + 16 * static_cast<uintptr_t>(r);
        if (rd<uint32_t>(row, 0) != rd<uint32_t>(hat, 0)) continue;
        const uint8_t *pairs = rd<const uint8_t *>(row, 8);
        if (!pairs || i < 0 || i >= rd<int32_t>(row, 4)) return nullptr;
        const uint8_t *pair = pairs + 8 * static_cast<uintptr_t>(i);
        return u3x_stat_icon(base, s, rd<uint32_t>(pair, 0), rd<uint32_t>(pair, 4));
    }
    return nullptr;
}

}  // namespace worn_items

// ---------------------------------------------------------------------------------------------------------------------
// 6. Load a taunt before it is played

extern "C" uint8_t *u3h_ext(void);
extern "C" const char *u3h_taunt_row_name(uint32_t row);
extern "C" int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *hex);
extern "C" U3X_FN void u3x_taunt_want(uintptr_t base, uint32_t id);

namespace taunt_package {

constexpr uint32_t PACKAGE_HASH = 0x10e95b0, ASK_FOR_PACKAGE = 0x10ebb90, GET_TABLE = 0x11f31b0;

// How the three game functions begin in the game version they are known in.
U3X_RO const char hash_begins[] = "554889e54157415641554154";
U3X_RO const char ask_begins[] = "554889e54157415653504989";
U3X_RO const char table_begins[] = "554889e54156534883ec1049";

struct Request {
    uint64_t package;
    uint32_t taunt;
    uint16_t zero;
    uint8_t soon;
    uint8_t zeros[9];
};
static_assert(sizeof(Request) == 0x18 && __builtin_offsetof(Request, soon) == 0xe);

[[gnu::always_inline]] inline uint32_t &note(uint32_t n) { return *reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450 + 4 * n); }

// The taunt's row in the game's table; 0 = there is none.
U3X_FN static uint32_t find_row(uintptr_t base, uint32_t id) {
    const uint8_t *table = game_call<const uint8_t *>(base + GET_TABLE, 0xb2b6e512u, 0x4240ef2eu, 0u);
    const uint8_t *rows = table ? rd<const uint8_t *>(table, 8) : nullptr;
    const uint32_t count = rows ? rd<uint32_t>(table, 0) : 0;
    for (uint32_t row = 1; row < count; ++row)
        if (rd<uint32_t>(rows, 12 * static_cast<uintptr_t>(row)) == id) return row;
    return 0;
}

// The name must give the id again, else another package would be loaded.
U3X_FN static bool name_fits(uintptr_t base, const char *name, uint32_t id) {
    const uintptr_t name_id = at<uintptr_t>(base + 0x1702720);
    return name && name_id && game_call<uint32_t>(name_id, uint64_t{0}, name, uint64_t{0}) == id;
}

extern "C" U3X_FN void u3x_taunt_want(uintptr_t base, uint32_t id) {
    if (id == 0x0e69839du) return;   // "no taunt"
    if (!u3h_mp_code_is(base, PACKAGE_HASH, hash_begins) || !u3h_mp_code_is(base, ASK_FOR_PACKAGE, ask_begins) ||
        !u3h_mp_code_is(base, GET_TABLE, table_begins)) return;
    const uint32_t row = find_row(base, id);
    if (!row) return;
    const char *name = u3h_taunt_row_name(row);
    if (!name_fits(base, name, id)) {
        ++note(34);
        return;
    }
    const Request request = {game_call<uint64_t>(base + PACKAGE_HASH, name), id, 0, 1, {}};
    game_call<void>(base + ASK_FOR_PACKAGE, reinterpret_cast<void *>(base + 0x1afcf10), static_cast<const void *>(&request));
    ++note(32);
    note(33) = id;
}

}  // namespace taunt_package

// ---------------------------------------------------------------------------------------------------------------------
// 7. The character in the lobby puts on the chosen kit

extern "C" uint8_t *u3x_s16_char(uintptr_t base, uint8_t *cm);
extern "C" int u3x_h01_loaded(uintptr_t base, uint32_t id);
extern "C" uint32_t u3h_crc_sid(const char *text);
extern "C" volatile uint32_t *u3h_s16_diag(void);
extern "C" U3X_FN void u3x_h01_redress(uintptr_t base, uint8_t *cm);

namespace lobby_kit {

U3X_RO const char player_kind[] = "Player";

constexpr int32_t LAST_PART = 10;

// The entry of an object's function table.
[[gnu::always_inline]] inline uintptr_t own_function(const void *object, uintptr_t entry) { return rd<uintptr_t>(rd<const void *>(object, 0), entry); }

// Has the menu's user a character type on this side that can be dressed?
U3X_FN static bool type_fits(uintptr_t base, uint8_t *cm, int32_t side) {
    const int32_t user = at<uint8_t>(base + 0x17bde75) ? 1 : at<int32_t>(base + 0x17bf714);
    const int32_t type = game_call<int32_t>(base + 0x995ec0, cm, user, side);
    return type >= 0 && type <= 63;
}

// The name the player wants for a part, or null when nothing is wanted.
[[gnu::always_inline]] inline const char *wanted_name(const uint8_t *cm, int32_t side, int32_t part) {
    const uintptr_t name = rd<uintptr_t>(cm, 0xe00 + 0x58 * static_cast<uintptr_t>(side) + 8 * static_cast<uintptr_t>(part));
    const bool address = name >= 0x10000 && name < (uintptr_t{1} << 47);
    return address && at<const char>(name) ? reinterpret_cast<const char *>(name) : nullptr;
}

// Puts on all wanted parts that are loaded, takes the others off and has the model built with the last one. Returns
// the parts that are wanted but not loaded yet, one bit for each.
U3X_FN static uint32_t dress(uintptr_t base, const uint8_t *cm, int32_t side, uint8_t *character) {
    uint32_t missing = 0;
    for (int32_t part = 0; part <= LAST_PART; ++part) {
        const char *name = wanted_name(cm, side, part);
        if (name && !u3x_h01_loaded(base, u3h_crc_sid(name))) {
            missing |= 1u << part;
            name = nullptr;
        }
        if (!name) name = reinterpret_cast<const char *>(base + 0x13ac250);   // the empty text
        game_call<void>(base + (part == LAST_PART ? 0xbcb7c0 : 0xbc8630), character, name, part);
    }
    return missing;
}

// Tells the object that moves the model that it has a new one.
U3X_FN static void announce_model(uint8_t *character) {
    void *mover = game_call<void *>(own_function(character, 0x1f8), static_cast<void *>(character));
    if (ptr_ok(mover)) game_call<void>(own_function(mover, 0x38), mover, 0x80e056d1u);
}

extern "C" U3X_FN void u3x_h01_redress(uintptr_t base, uint8_t *cm) {
    cm[0x104c] = 0;   // before everything else: a request that comes in during the work is for the next frame
    volatile uint32_t *notes = u3h_s16_diag();
    uint8_t *character = u3x_s16_char(base, cm);
    if (!character || rd<uint32_t>(character, 0x30) != u3h_crc_sid(player_kind)) {
        notes[7] = notes[7] + 1;
        return;
    }
    const int32_t side = rd<int32_t>(cm, 0);
    if (side != 0 && side != 1) return;
    if ((ext_eb()[2] & 0x08000000u) && !type_fits(base, cm, side)) return;

    game_call<void>(base + 0x9964d0, cm);   // the chosen skin and colours go into the character first: the model needs them
    const uint32_t missing = dress(base, cm, side, character);
    announce_model(character);
    game_call<void>(base + 0x9965e0, cm);   // the colours, onto the new model

    notes[3] = notes[3] + 1;
    notes[5] = (notes[5] & 0xffffu) | missing << 16;
    notes[14] = notes[14] | 0x80000000u;
}

}  // namespace lobby_kit
