// ===== 1 of 13: used by several chapters =====
// ---- used by several chapters ---------------------------------------------------------------------------------------
namespace {
namespace menu_bits {

// the bit pattern of a float constant, worked out by the compiler
consteval uint32_t bits(float value) { return __builtin_bit_cast(uint32_t, value); }

constexpr uint32_t not_listed = 0xffffffffu;

// Where a table of HUD pictures has the picture `id`: the number of its first entry, or not_listed.
[[gnu::always_inline]] inline uint32_t find_picture(const uint8_t *table, uint32_t id) {
    const uint8_t *entries = table ? rd<const uint8_t *>(table, 8) : nullptr;
    if (!entries) return not_listed;
    const uint32_t count = rd<uint16_t>(table, 2);
    for (uint32_t i = 0; i < count; i++)
        if (rd<uint32_t>(entries, i * 0x28 + 8) == id) return i;
    return not_listed;
}

// eight bytes from any address, also one that is not a multiple of 8
[[gnu::always_inline]] inline uint64_t read_u64(const uint8_t *from) {
    uint64_t value;
    __builtin_memcpy(&value, from, sizeof value);
    return value;
}

}  // namespace menu_bits
}  // namespace

// ===== 5 of 13: weapon bar =====
// ---- 4. a bar on the weapon pages: track, the weapon's own value, what the mods add ------------------------------------
extern "C" uint32_t u3h_active_page(uintptr_t base);

namespace {
namespace weapon_bar {

using menu_bits::bits;

// `percent` of a width
[[gnu::always_inline]] inline uint32_t share(uint32_t width, uint32_t percent) {
    return f_div(f_mul(f_from_int(static_cast<int32_t>(percent)), width), bits(100.0f));
}
// a colour part from 0..255 to 0..1; `value` holds it in its lowest byte
[[gnu::always_inline]] inline uint32_t colour_part(uint32_t value) {
    return f_div(f_from_int(static_cast<int32_t>(value)), bits(255.0f));
}

}  // namespace weapon_bar
}  // namespace

extern "C" U3X_FN int u3x_i02_bar(uintptr_t base, const uint64_t *r, uint32_t *counters) {
    using namespace weapon_bar;
    const uintptr_t frame = r[0], item = r[1];
    if (!frame || !item) return 1;

    // First of all, because float register 0 still holds the opacity of the list, which this call multiplies in.
    alignas(16) uint32_t track_colour[4];
    game_call<void>(base + 0x5b9580, track_colour, 0xb9f73e49u);

    const auto fill = [&](const uint32_t *rectangle, const uint32_t *colour) __attribute__((always_inline)) {
        game_call<void>(base + 0x647470, at<void *>(frame - 0x2060), at<void *>(frame - 0x2070), rectangle, colour);
    };
    const uint32_t *bar = reinterpret_cast<const uint32_t *>(frame - 0x1eb0);
    alignas(16) uint32_t rectangle[4] = {bar[0], bar[1], bar[2], bar[3]};
    fill(rectangle, track_colour);

    const uint32_t values = at<uint32_t>(item + 0x10);
    const uint32_t weapon = values & 0xffff, with_mods = values >> 16;
    const uint32_t red = r[2] >> 16 & 0xff, green = r[5] >> 8 & 0xff, blue = r[3] & 0xff, alpha = r[4] >> 8 & 0xff;

    if (weapon) {
        // both parts lie inside the track, with 2 left free on every side
        const uint32_t inside = f_sub(rectangle[2], bits(4.0f));
        rectangle[0] = f_add(rectangle[0], bits(2.0f));
        rectangle[1] = f_add(rectangle[1], bits(2.0f));
        rectangle[3] = f_sub(rectangle[3], bits(4.0f));

        // a weak weapon still shows a thin line
        const uint32_t width = share(inside, weapon);
        rectangle[2] = f_less(width, F_ONE) ? F_ONE : width;
        alignas(16) uint32_t colour[4] = {colour_part(red), colour_part(green), colour_part(blue), colour_part(alpha)};
        fill(rectangle, colour);
        counters[1]++;

        if (with_mods > weapon) {
            rectangle[0] = f_add(rectangle[0], rectangle[2]);
            rectangle[2] = share(inside, with_mods - weapon);
            colour[0] = f_mul(colour[0], bits(0.8f));
            colour[1] = f_mul(colour[1], bits(0.8f));
            colour[2] = f_mul(colour[2], bits(0.4f));
            fill(rectangle, colour);
            counters[2]++;
        }
    }

    const uint32_t page = u3h_active_page(base);
    counters[0]++;
    counters[3] = values;
    counters[4] = alpha << 24 | red << 16 | green << 8 | blue;
    if (page == 0x35957e36u) counters[5]++;
    if (page == 0x6d627b29u) counters[6]++;
    counters[7] = page;
    return 1;
}

// ===== 9 of 13: progress ring =====
// ---- 8. the progress ring round a marker or a counter -----------------------------------------------------------------
namespace ring_pieces {

using menu_bits::bits;

struct Corner {
    uint32_t x, y, zero_1;
    uint32_t u, v, zero_2[3];   // u, v = the place in the picture
    uint32_t colour[4];
    uint32_t ones[4];
};
struct Piece {
    Corner corner[4];
    uint32_t depth, zero[3];
};
static_assert(sizeof(Piece) == 68 * sizeof(uint32_t));

// Writes everything that does not depend on the angle, word by word and the zeros, too. "= {}" would be shorter, but the
// compiler fills a block of this size with a call to memset, and there is none.
[[gnu::always_inline]] inline void write_shared_words(Piece &piece, const uint32_t *rgb, uint32_t alpha, uint32_t depth) {
    for (Corner &corner : piece.corner) {
        corner.zero_1 = 0;
        for (uint32_t &zero : corner.zero_2) zero = 0;
        for (int i = 0; i < 3; i++) corner.colour[i] = rgb[i];
        corner.colour[3] = alpha;
        for (uint32_t &one : corner.ones) one = F_ONE;
    }
    piece.depth = depth;
    for (uint32_t &zero : piece.zero) zero = 0;
}

// a line across the ring, from the inner to the outer edge, at one angle
struct Cut {
    uint32_t cosine, sine;
};
[[gnu::always_inline]] inline Cut cut_at(uint32_t angle) { return {u3h_sincos(angle, 1), u3h_sincos(angle, 0)}; }

// one edge of the ring: its radius on the screen and in the picture
struct Edge {
    uint32_t radius, picture_radius;
};

[[gnu::always_inline]] inline void place(Corner &corner, uint32_t x, uint32_t y, const Edge &edge, const Cut &cut) {
    corner.x = f_madd(edge.radius, cut.cosine, x);
    corner.y = f_madd(edge.radius, cut.sine, y);
    corner.u = f_madd(edge.picture_radius, cut.cosine, bits(0.5f));
    corner.v = f_madd(edge.picture_radius, cut.sine, bits(0.5f));
}

}  // namespace ring_pieces

U3X_FN bool draw_quads(uintptr_t b, uint32_t rin, uint32_t rout, uint32_t p, int32_t n, uint32_t depth, uint32_t x,
                       uint32_t y, const uint8_t *desc, const uint32_t *col) {
    using namespace ring_pieces;
    const uint64_t handle = game_call<uint64_t>(b + 0x11b89b0, menu_bits::read_u64(desc), rd<uint32_t>(desc, 8));
    if (!handle) return false;
    const uint64_t picture[4] = {handle, 0, 0, 0};

    alignas(16) Piece piece;   // place() writes the words that are missing after this
    write_shared_words(piece, col, f_mul(col[3], at<uint32_t>(b + 0x16eafe0)), depth);

    const Edge outer = {rout, bits(0.45f)};
    const Edge inner = {rin, f_div(f_mul(bits(0.45f), rin), rout)};
    const uint32_t piece_angle = f_div(f_mul(p, bits(6.2831853f)), f_from_int(n));
    const uint32_t start = bits(1.5707963f);

    // Every piece begins with the very cut the one before it ended with, so there are no gaps.
    Cut first = cut_at(start);
    for (int32_t i = 1; i <= n; i++) {
        const Cut last = cut_at(f_madd(piece_angle, f_from_int(i), start));
        place(piece.corner[0], x, y, inner, first);
        place(piece.corner[1], x, y, outer, first);
        place(piece.corner[2], x, y, outer, last);
        place(piece.corner[3], x, y, inner, last);
        uint64_t context[6] = {};   // the game makes notes in here, so every piece gets a clean one
        game_call<void>(b + 0xe42310, &context[0], &picture[0], reinterpret_cast<const uint32_t *>(&piece));
        first = last;
    }
    return true;
}

// ===== 10 of 13: mission complete =====
// ---- 9. a mission is complete -----------------------------------------------------------------------------------------
extern "C" int u3x_ms_hud(uintptr_t base, int user, const char *line, uint32_t type, int32_t level, const uint32_t *icon);
extern "C" const char *u3x_ms_text(uintptr_t base, uint32_t id);

namespace {
namespace mission_done {

constexpr uint32_t first_booster_mission = 0x100;   // the missions below pay money
constexpr uint32_t marked_missions = 0x400;         // the profile has a mark for the missions below

U3X_RO const char mark_needed[] = "[A]";
U3X_RO const char mark_reached[] = "[B]";
U3X_RO const char mark_name[] = "[TEXT]";

// a line for the HUD; what does not fit into 127 characters is dropped
struct HudLine {
    char text[0x80];
    uint32_t length = 0;

    [[gnu::always_inline]] void add(char c) {
        if (length < sizeof text - 1) text[length++] = c;
    }
    [[gnu::always_inline]] void add(const char *more) {
        while (*more) add(*more++);
    }
    [[gnu::always_inline]] void add_number(int64_t value) {
        if (value < 0) add('-');
        uint64_t rest = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
        char digits[20];
        int count = 0;
        do digits[count++] = static_cast<char>('0' + rest % 10);
        while (rest /= 10);
        while (count) add(digits[--count]);
    }
    [[gnu::always_inline]] const char *finish() {
        text[length] = 0;
        return text;
    }
};

// Moves `text` behind `mark` when it begins with it.
[[gnu::always_inline]] inline bool skip_mark(const char *&text, const char *mark) {
    const char *t = text;
    for (; *mark; t++, mark++)
        if (*t != *mark) return false;
    text = t;
    return true;
}

// Fills in "you reached level ... of the booster ...". What is filled in is not searched for marks again.
[[gnu::always_inline]] inline void write_booster_line(HudLine &line, const char *pattern, int32_t level, const char *name) {
    while (*pattern) {
        if (skip_mark(pattern, mark_needed)) line.add_number(int64_t{level} + 2);
        else if (skip_mark(pattern, mark_reached)) line.add('0');
        else if (skip_mark(pattern, mark_name)) line.add(name);
        else line.add(*pattern++);
    }
}

// Which HUD picture stands beside the line: its id, the table that has it (1 = the second one), its place in there.
struct Icon {
    uint32_t word[3];
};
[[gnu::always_inline]] inline Icon make_icon(uint32_t id, uint32_t second_table, uint32_t entry) {
    return {{id, second_table, entry}};
}
[[gnu::always_inline]] inline Icon booster_icon(uintptr_t base, uint32_t id) {
    const uint8_t *pictures = at<const uint8_t *>(base + 0x1b24bc8);
    Icon icon = make_icon(id, 1, menu_bits::not_listed);
    if (!pictures) return icon;
    icon.word[2] = menu_bits::find_picture(rd<const uint8_t *>(pictures, 0x28), id);
    if (icon.word[2] == menu_bits::not_listed)
        icon = make_icon(id, 0, menu_bits::find_picture(rd<const uint8_t *>(pictures, 0x20), id));
    return icon;
}

// The booster a mission unlocks; null when the game does not have it (or has no boosters yet).
[[gnu::always_inline]] inline const uint8_t *find_booster(uintptr_t base, uint32_t id) {
    if (!at<uint32_t>(base + 0x17c3b6c)) return nullptr;
    return game_call<const uint8_t *>(base + 0x687d30, reinterpret_cast<void *>(base + 0x17c3b40), id);
}

[[gnu::always_inline]] inline bool show_money_line(uintptr_t base, int32_t user, uint32_t name_id, int32_t money) {
    char amount[0x20], line[0x80];
    game_call<void>(base + 0xf32080, &amount[0], int32_t{sizeof amount}, money);
    game_call<void>(base + 0xf32bd0, reinterpret_cast<void *>(base + 0x17026b8), &line[0], int32_t{sizeof line},
                    0xc423e4f5u, u3x_ms_text(base, name_id), static_cast<const char *>(amount),
                    static_cast<const char *>(nullptr));
    const Icon without_picture = make_icon(0, 0, menu_bits::not_listed);
    return u3x_ms_hud(base, user, line, 0, 0, without_picture.word) == 1;
}

[[gnu::always_inline]] inline bool show_booster_line(uintptr_t base, int32_t user, const uint8_t *booster, int32_t level) {
    HudLine line;
    write_booster_line(line, u3x_ms_text(base, 0x065ba916u), level, u3x_ms_text(base, rd<uint32_t>(booster, 0x08)));
    const Icon icon = booster_icon(base, rd<uint32_t>(booster, 0x28));
    return u3x_ms_hud(base, user, line.finish(), 0x2e, level + 1, icon.word) == 1;
}

}  // namespace mission_done
}  // namespace

extern "C" U3X_FN void u3x_mission_done(uintptr_t base, const uint8_t *trk, const int32_t *def) {
    using namespace mission_done;
    const uint32_t id = rd<uint32_t>(def, 0x00);
    uint32_t *words = reinterpret_cast<uint32_t *>(u3h_ext() + 0x2da0);
    words[0]++;
    words[4] = id;

    const int32_t user = rd<int32_t>(trk, 0x1004);
    uint8_t *profiles = at<uint8_t *>(base + 0x17dd610);
    if ((user != 0 && user != 1) || !profiles) return;
    uint8_t *profile = profiles + 0x7b00 * user;

    // the mark in the profile
    bool marked_before = false;
    if (id < marked_missions) {
        uint8_t &marks = profile[0xecc + id / 8];
        const uint8_t mark = static_cast<uint8_t>(1u << id % 8);
        marked_before = marks & mark;
        marks |= mark;
    }
    // the player is not working on this mission any more
    if (uint32_t &active = *reinterpret_cast<uint32_t *>(profile + 0x1864); !marked_before && active == id) {
        active = 0;
        *reinterpret_cast<uint32_t *>(profile + 0x0f4c) = 0;   // progress
        *reinterpret_cast<uint32_t *>(profile + 0x1868) = 0;   // start time
    }

    if (id < first_booster_mission) {   // a simple one: money, every time
        const int32_t money = rd<int32_t>(def, 0x24);
        if (show_money_line(base, user, rd<uint32_t>(def, 0x04), money)) words[1]++;
        game_call<void>(base + 0x660fb0, static_cast<void *>(nullptr), user, money);
        words[3]++;
        words[5] += static_cast<uint32_t>(money);
        return;
    }

    const uint8_t *booster = find_booster(base, rd<uint32_t>(def, 0x34));
    if (booster && marked_before) {   // the player has had this one before
        words[6]++;
        return;
    }
    if (id < marked_missions) words[3]++;
    if (booster && show_booster_line(base, user, booster, rd<int32_t>(def, 0x1c))) words[2]++;
}

// ===== 13 of 13: no zipline =====
// ---- 12. a level script keeps a player off the ziplines for a moment ----------------------------------------------------
namespace {
namespace no_ziplines {

enum Kind : uint32_t { cancel_waiting = 0x309861e2u, set_value = 0x4d95edb1u };

// Asks the game to change the one-byte setting later on. Returns the new entry of its queue, or null when that is full.
[[gnu::always_inline]] inline uint8_t *queue_change(uintptr_t base, Kind kind, uintptr_t setting, uint8_t value,
                                                    uintptr_t writer) {
    GameCall call = {};
    call.fn = base + 0x12284e0;
    call.i[0] = kind;
    call.i[1] = setting;
    call.i[2] = reinterpret_cast<uintptr_t>(&value);
    call.i[3] = sizeof value;
    call.i[4] = base + 0x12284c0;   // reads one byte
    call.i[5] = base + writer;
    call.x[0] = at<uint32_t>(base + 0x14481f0);
    return reinterpret_cast<uint8_t *>(u3x_k26_call(&call));
}

[[gnu::always_inline]] inline void set_priority(uint8_t *entry, uint32_t priority) {
    *reinterpret_cast<uint32_t *>(entry + 0x28) = priority;
}

}  // namespace no_ziplines
}  // namespace

extern "C" U3X_FN int64_t u3x_native_disable_zipline(int32_t argc, uint64_t *argv) {
    using namespace no_ziplines;
    uint8_t *ext = u3h_ext();
    uint32_t *words = reinterpret_cast<uint32_t *>(ext + 0x2218);
    words[3]++;
    const uintptr_t base = rd<uint64_t>(ext, 0x21b0);
    if (!base) return 0;

    const int32_t player = argc > 0 && argv ? static_cast<int32_t>(argv[0]) : 0;
    words[4] = static_cast<uint32_t>(player);
    const uintptr_t setting = base + 0x17fad0f + static_cast<uintptr_t>(int64_t{player} * 0x20);

    // what an earlier call left waiting goes away first, or it would undo this one
    if (uint8_t *entry = queue_change(base, cancel_waiting, setting, 0, 0x1228ca0)) {
        set_priority(entry, 0);
        entry[0x49] |= 0x08;
    }
    if (uint8_t *entry = queue_change(base, set_value, setting, 1, 0x12284d0)) {
        const uint8_t *clock = at<const uint8_t *>(base + 0x1b24b98);
        const uint32_t now = clock ? rd<uint32_t>(clock, 0x94) : 0;
        set_priority(entry, 101);
        *reinterpret_cast<uint32_t *>(entry + 0x10) = now + 9;
        entry[0x49] = static_cast<uint8_t>((entry[0x49] | 0x04) & ~0x20);
        words[5]++;
    }
    return 0;
}

// ===== 12 of 13: spotted =====
// ---- 11. the picture "you are spotted" ----------------------------------------------------------------------------------
extern "C" uint8_t u3h_spot_flag(uintptr_t base, uint8_t *player);

namespace {
namespace spotted {

// The HUD's element for "spotted": which picture, where, how big and in which colour. Null when the level has none.
[[gnu::always_inline]] inline const uint8_t *find_element(uintptr_t base) {
    const uint8_t *settings = game_call<const uint8_t *>(base + 0x11f2e30, 0x9353ed16u);
    const uint8_t *elements = settings ? rd<const uint8_t *>(settings, 0x78) : nullptr;
    return elements ? rd<const uint8_t *>(elements, 0x158) : nullptr;
}

// the player whose half of the screen is being drawn, or null
[[gnu::always_inline]] inline uint8_t *player_of_screen(uintptr_t base) {
    const uint8_t *hud = at<const uint8_t *>(base + 0x1806480);
    if (!hud) return nullptr;
    const uint32_t screen = rd<uint32_t>(hud, 0x1d0);
    return screen < 2 ? at<uint8_t *>(base + 0x17cb3d0 + 8 * screen) : nullptr;
}

}  // namespace spotted
}  // namespace

extern "C" U3X_FN void u3x_hud_spotted(uintptr_t base) {
    using namespace spotted;
    uint32_t *words = reinterpret_cast<uint32_t *>(u3h_ext() + 0x2fe0);
    words[0]++;

    const uint8_t *element = find_element(base);
    if (!element) return;
    uint8_t *player = player_of_screen(base);
    if (!player || !u3h_spot_flag(base, player)) return;

    const uint32_t picture = rd<uint32_t>(element, 0x04);
    const uint8_t *pictures = at<const uint8_t *>(base + 0x1b24bc8);
    const uint8_t *table = pictures ? rd<const uint8_t *>(pictures, 0x20) : nullptr;
    const uint32_t entry = menu_bits::find_picture(table, picture);
    alignas(16) uint32_t colour[4];
    __builtin_memcpy(colour, element + 0x30, sizeof colour);
    const bool from_middle = rd<int32_t>(element, 0x24) != 0;

    GameCall draw = {};
    draw.fn = base + 0x11b8dd0;
    draw.i[1] = picture;
    draw.i[2] = entry;
    draw.i[3] = reinterpret_cast<uintptr_t>(colour);
    draw.i[4] = from_middle;
    draw.i[5] = 1;
    draw.x[0] = menu_bits::read_u64(element + 0x1c);   // place
    draw.x[1] = menu_bits::read_u64(element + 0x14);   // size
    draw.x[2] = menu_bits::read_u64(element + 0x28);   // direction
    draw.x[4] = uint64_t{F_ONE} << 32 | F_ONE;
    u3x_k26_call(&draw);

    words[1]++;
    words[2] = picture;
    words[3] = entry;
}

// ===== 2 of 13: party rows =====
// ---- 1. the party list: the leader first, then the leader's team, then the others ------------------------------------
extern "C" void *u3h_i01_state(void);
extern "C" uint8_t *u3x_i01_md(uintptr_t base, uint8_t *slot);
extern "C" uint8_t *u3h_ec_find_np(uintptr_t base, const uint8_t *slot, int32_t user);

namespace {
namespace party_rows {

constexpr int slot_count = 10;
constexpr uint32_t slot_size = 0x120;
constexpr uint32_t second_player_row = 0x100;

// Fills the list that the drawing and clicking code reads. Most of the list belongs to other code, so this knows only
// the places it writes to, and nothing else is touched.
class ListWriter {
    enum Place : uint32_t {
        times_built = 0x000,
        rows_last_time = 0x004,
        shown_slots = 0x030,   // addresses
        shown_total = 0x080,
        row_words = 0x084,
        row_total = 0x0d4,
        stand_in_slot = 0x0dc,
    };
    static_assert(shown_slots + slot_count * sizeof(uint8_t *) == shown_total);
    static_assert(row_words + 2 * slot_count * sizeof(uint32_t) == row_total);

    uint8_t *const start;
    uint32_t members = 0, rows = 0;

    [[gnu::always_inline]] uint32_t &word(uint32_t place) { return *reinterpret_cast<uint32_t *>(start + place); }

public:
    [[gnu::always_inline]] explicit ListWriter(void *list) : start(static_cast<uint8_t *>(list)) {}

    [[gnu::always_inline]] uint8_t *stand_in() { return start + stand_in_slot; }
    [[gnu::always_inline]] uint32_t shown() const { return members; }
    [[gnu::always_inline]] uint8_t *shown_slot(uint32_t i) const { return rd<uint8_t *>(start, shown_slots + 8 * i); }

    [[gnu::always_inline]] void show(uint8_t *slot) {
        *reinterpret_cast<uint8_t **>(start + shown_slots + 8 * members++) = slot;
    }
    [[gnu::always_inline]] void add_row(uint32_t row) { word(row_words + 4 * rows++) = row; }
    [[gnu::always_inline]] void finish() {
        word(shown_total) = members;
        word(row_total) = rows;
        word(rows_last_time) = rows;
        word(times_built)++;
    }
};

// The number members are grouped by: the team in the running match, else the one chosen in the lobby, else 0.
[[gnu::always_inline]] inline int32_t team_value(uintptr_t base, uint8_t *slot) {
    const uint8_t *player = u3h_ec_find_np(base, slot, 0);
    const int32_t match_team = player ? rd<int32_t>(player, 0x21c) : -1;
    if (match_team != -1) return match_team;
    const uint8_t *lobby = u3x_i01_md(base, slot);
    return lobby ? lobby[0x09] : 0;
}

// Without a party the player still sees a row of their own; this slot stands for this PC then.
[[gnu::always_inline]] inline void fill_stand_in(uint8_t *slot, uint32_t own_id) {
    for (uint32_t i = 0; i < slot_size; i++) slot[i] = 0;
    *reinterpret_cast<uint32_t *>(slot + 0x2c) = own_id;
    *reinterpret_cast<int32_t *>(slot + 0x34) = -1;
}

// Puts the party's members into the list in the order they are shown.
[[gnu::always_inline]] inline void list_members(uintptr_t base, uintptr_t session, ListWriter &list) {
    const uint32_t leader_id = at<uint32_t>(session + 0x12e8);
    uint8_t *used[slot_count];
    int32_t team[slot_count];
    int used_count = 0, leader = -1;
    for (int i = 0; i < slot_count; i++) {
        uint8_t *slot = reinterpret_cast<uint8_t *>(session + 0x680 + slot_size * static_cast<uint32_t>(i));
        if (!slot[0x25]) continue;
        if (rd<uint32_t>(slot, 0x2c) == leader_id) leader = used_count;
        used[used_count] = slot;
        team[used_count] = team_value(base, slot);
        used_count++;
    }
    const int32_t leader_team = leader >= 0 ? team[leader] : 0;

    if (leader >= 0) list.show(used[leader]);
    for (int i = 0; i < used_count; i++)
        if (i != leader && team[i] == leader_team) list.show(used[i]);
    for (int i = 0; i < used_count; i++)
        if (team[i] != leader_team) list.show(used[i]);
}

}  // namespace party_rows
}  // namespace

extern "C" U3X_FN void u3x_i01_rows(uintptr_t base) {
    using namespace party_rows;
    const uintptr_t session = base + 0x17dc298;
    ListWriter list(u3h_i01_state());

    const bool in_party = at<uint64_t>(session + 0x18) != 0;
    if (in_party) {
        list_members(base, session, list);
    } else {
        fill_stand_in(list.stand_in(), at<uint32_t>(session + 0x12e4));
        list.show(list.stand_in());
    }

    // one row for each member, and one directly below it for a second player on the same PC
    for (uint32_t i = 0; i < list.shown(); i++) {
        list.add_row(i);
        const uint8_t *lobby = u3x_i01_md(base, list.shown_slot(i));
        if (lobby && lobby[0x19]) list.add_row(i | second_player_row);
    }
    list.finish();
}

// ===== 3 of 13: row colours =====
// ---- 2. the party list of a custom game: every name in the colour of its team ----------------------------------------
extern "C" void u3h_set_text(int32_t *event, const char *text);
extern "C" uint32_t u3x_i01_colour(uintptr_t base, int32_t team);
extern "C" uint8_t *u3x_np_by_id(uintptr_t base, uint32_t id);
extern "C" uint8_t *u3x_netgame_cur(uintptr_t base, void *s);
extern "C" int u3x_pm_coop(uintptr_t base, void *s);

namespace {
namespace row_colour {

constexpr int32_t no_team = -1;
constexpr uint32_t opaque = 0x80000000u;
U3X_RO const char blank_answer[] = "";

[[gnu::always_inline]] inline bool names_match(const uint8_t *a, const uint8_t *b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

[[gnu::always_inline]] inline int32_t players_in_party(uintptr_t base) {
    return game_call<int32_t>(base + 0x7a2b10, reinterpret_cast<void *>(base + 0x17dc298));
}

// The team this PC's player has in the running match. The match knows the PC by its name.
[[gnu::always_inline]] inline int32_t team_in_match(uintptr_t base, const uint8_t *member) {
    const uint8_t *slot = reinterpret_cast<const uint8_t *>(base + 0x17d6420 + 0x680);
    for (int i = 0; i < 10; i++, slot += 0x120) {
        if (!slot[0x25] || !names_match(slot, member)) continue;
        const uint8_t *player = u3x_np_by_id(base, rd<uint32_t>(slot, 0x2c));
        const int32_t team = player ? rd<int32_t>(player, 0x21c) : no_team;
        return team < 0 ? no_team : team;
    }
    return no_team;
}

// Two players at one PC, nobody else, in a match of two teams: do they play against each other?
[[gnu::always_inline]] inline bool pair_plays_apart(uintptr_t base, void *s) {
    if (players_in_party(base) != 2) return false;
    if (game_call<int32_t>(base + 0x7210a0, reinterpret_cast<void *>(base + 0x17cb060)) != 2) return false;
    const uint8_t *match = u3x_netgame_cur(base, s);
    if (!match) return true;
    const int32_t type = rd<int32_t>(match, 0x0c);
    return type <= 1 || type == 10 || type == 18 || type == 19;
}

}  // namespace row_colour
}  // namespace

extern "C" U3X_FN void u3x_i01_row_colour(uintptr_t base, void *s, int32_t *event, uint8_t *m, int guest, uint32_t row) {
    using namespace row_colour;
    if (at<uint32_t>(base + 0x17d603c) != 2) {   // not the lobby of a custom game
        u3h_set_text(event, blank_answer);
        event[1] = 0;
        return;
    }
    if (event[0x16] != 2) return;
    if (u3x_pm_coop(base, s) && players_in_party(base) < 2) return;

    uint8_t *list = static_cast<uint8_t *>(u3h_i01_state());
    uint32_t *words = reinterpret_cast<uint32_t *>(list);
    const uint8_t *lobby = u3x_i01_md(base, m);
    if (!lobby) {
        words[0x20 / 4]++;
        return;
    }

    const uint32_t lobby_value = lobby[0x09];
    int32_t lobby_team = lobby_value ? static_cast<int32_t>(lobby_value) - 1 : no_team;
    if (guest && lobby_team != no_team && pair_plays_apart(base, s)) lobby_team = lobby_team == 0 ? 1 : 0;

    const bool is_stand_in = m == list + 0xdc;
    const int32_t match_team = is_stand_in ? no_team : team_in_match(base, m);

    const int32_t team = match_team != no_team ? match_team : lobby_team;
    const uint32_t colour = opaque | (team != no_team ? u3x_i01_colour(base, team) & 0xffffffu : 0);
    event[0x0f] = static_cast<int32_t>(colour);

    words[0x08 / 4]++;
    words[0x0c / 4] = lobby_value | (static_cast<uint32_t>(lobby_team) & 0xff) << 8 |
                      (static_cast<uint32_t>(match_team) & 0xff) << 16 | row << 24;
    words[0x24 / 4] = colour;
}

// ===== 6 of 13: Start button =====
// ---- 5. the Start button of the lobby ---------------------------------------------------------------------------------
extern "C" int u3x_party_guest(const uint8_t *party);
extern "C" int u3h_onb_startmatch(uintptr_t base, void *s);
extern "C" int u3h_m03_startmatch(uintptr_t base, void *s);
extern "C" void u3h_cg_commit_selection(uintptr_t base, void *s);
extern "C" void u3x_start_game_now(uintptr_t base, void *s);
extern "C" int u3x_mp_lan_or_online(uintptr_t base);
extern "C" int u3x_start_checks(uintptr_t base, void *s);
extern "C" int u3x_lan_party_size(uintptr_t base);
extern "C" void u3x_start_prepare(uintptr_t base, void *s);
extern "C" void u3x_pmsg_ps3(uintptr_t base, uint32_t type, const void *data, uint32_t length);
extern "C" int u3x_popup_timed(uintptr_t base, void *s, uint32_t text, int seconds, uint32_t done, uint32_t cancel);
extern "C" uint32_t *u3h_cg_t0_ptr(void);
extern "C" void u3h_cg_log(const char *text, int32_t value);

namespace {
namespace start_button {

constexpr uintptr_t party_session = 0x17dc298;
constexpr uintptr_t popups = 0x17bd080;
constexpr uint32_t half_a_minute = 9000;   // clock steps

U3X_RO const char log_pressed[] = "Start pressed, net mode ";
U3X_RO const char log_guest[] = "only the party leader can start (this PC is a party member)";
U3X_RO const char log_already[] = "already starting, net state ";
U3X_RO const char log_refused[] = "a start check refused it (2 party too big, 3 too few players, 4 teams, 5 content): ";
U3X_RO const char log_passed[] = "checks passed, countdown next; party size ";

// when the last countdown began; `any` tells "never" from "at clock 0"
struct LastCountdown {
    uint32_t any, clock;
};
U3X_BSS LastCountdown last_countdown;

// A countdown of ours ended a moment ago and the game is still on its way into that match.
[[gnu::always_inline]] inline bool under_way(uint32_t clock, uint32_t net_state) {
    return last_countdown.any && clock - last_countdown.clock < half_a_minute && (net_state == 3 || net_state == 0xb);
}

[[gnu::always_inline]] inline bool countdown_is_up(uintptr_t base) {
    const uint8_t *popup = at<const uint8_t *>(base + popups + 0x898);
    return popup && rd<uint32_t>(popup, 0x10) == 0x453470ddu;
}

// Nobody can join the party while the match starts. False when there is nothing to lock.
[[gnu::always_inline]] inline bool lock_party(uintptr_t base) {
    void *connection = at<void *>(base + party_session + 8);
    if (!connection) return false;
    const uintptr_t lock = rd<uintptr_t>(rd<const void *>(connection, 0), 0x40);
    if (!lock) return false;
    game_call<uint64_t>(lock, connection, reinterpret_cast<void *>(base + party_session), 1);
    return true;
}

[[gnu::always_inline]] inline void count_down(uintptr_t base, void *s, uint32_t clock, uint32_t *words) {
    u3h_cg_log(log_passed, u3x_lan_party_size(base));
    *u3h_cg_t0_ptr() = clock ? clock : 1;
    last_countdown = {1, clock};
    u3x_start_prepare(base, s);
    if (lock_party(base)) words[3]++;
    u3x_pmsg_ps3(base, 0x114, log_passed, 0);   // an empty message: only its type counts
    at<uint8_t>(base + popups + 0x269a) = 0;

    if (u3x_popup_timed(base, s, 0x73a73dd8u, 5, 0xe2707dbeu, 0xbf6ce4d5u)) {
        words[4]++;
    } else {   // no countdown to wait for, so the match begins right away
        words[5]++;
        game_call<void>(rd<uintptr_t>(s, 824));
    }
}

}  // namespace start_button
}  // namespace

extern "C" U3X_FN void u3x_start_game(uintptr_t base, void *s) {
    using namespace start_button;
    uint32_t *words = reinterpret_cast<uint32_t *>(u3h_ext() + 0x2238);
    const uintptr_t menu_mode = base + 0x17d603c;
    words[0]++;
    u3h_cg_log(log_pressed, at<int32_t>(menu_mode));

    // whose press is it?
    if (u3x_party_guest(reinterpret_cast<const uint8_t *>(base + party_session))) {
        u3h_cg_log(log_guest, -1);
        return;
    }
    if (u3h_onb_startmatch(base, s)) return;
    if (u3h_m03_startmatch(base, s)) return;

    // a custom game
    u3h_cg_commit_selection(base, s);
    const bool without_countdown = rd<uint32_t>(s, 0x3d78) & 0x40;
    if (without_countdown) {
        u3x_start_game_now(base, s);
        return;
    }
    const bool ready = rd<uintptr_t>(s, 824) && at<int32_t>(menu_mode) == 2 && u3x_mp_lan_or_online(base);
    if (!ready) return;

    const uint32_t clock = at<uint32_t>(base + 0x17b4ba4), net_state = at<uint32_t>(base + 0x1b68810);
    if (under_way(clock, net_state)) {
        u3h_cg_log(log_already, static_cast<int32_t>(net_state));
        return;
    }
    if (countdown_is_up(base)) return;
    if (!u3x_start_checks(base, s)) {   // the player has read the reason already
        u3h_cg_log(log_refused, static_cast<int32_t>(words[6] & 0xff));
        return;
    }
    count_down(base, s, clock, words);
}

// ===== 11 of 13: waiting for new players =====
// ---- 10. "waiting for new players" in Elimination -----------------------------------------------------------------------
extern "C" volatile uint8_t *u3h_elim_received(void);
extern "C" volatile uint8_t *u3h_elim_send(void);
extern "C" void u3x_elim_wait_set(uintptr_t base);
extern "C" int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *first_bytes);

namespace {
namespace elim_wait {

constexpr uint32_t get_text = 0xf32ae0, copy_text = 0x139c740;   // two functions of the game, and how they begin
U3X_RO const char get_text_code[] = "554889e541565389f34989fe";
U3X_RO const char copy_text_code[] = "ff25826c3400681a000000e9";

// the message in the middle of the HUD; the game takes it away by itself
struct Message {
    char text[0x80];   // empty = no message is up
    uint32_t since, colour;
    uint32_t zero_1, zero_2;
    uint8_t zero_3;
};
static_assert(__builtin_offsetof(Message, zero_3) == 0x90);

[[gnu::always_inline]] inline const char *wait_text(uintptr_t base) {
    const char *text = game_call<const char *>(base + get_text, reinterpret_cast<void *>(base + 0x17026b8), 0x02277bd7u);
    return text ? text : at<const char *>(base + 0x17026c8);
}

}  // namespace elim_wait
}  // namespace

extern "C" U3X_FN void u3x_elim_wait_text(uintptr_t base) {
    using namespace elim_wait;
    uint8_t *ext = u3h_ext();
    const bool switched_off = rd<uint32_t>(ext, 0x4450) & 4;
    if (switched_off) return;

    // the leader's news: the pause begins here, too; only the leader passes it on
    if (volatile uint8_t *news = u3h_elim_received(); *news) {
        *news = 0;
        u3x_elim_wait_set(base);
        *u3h_elim_send() = 0;
    }

    const bool waiting = at<uint8_t>(base + 0x17cb3b4) != 0;
    uint8_t *elements = at<uint8_t *>(base + 0x18061d8);
    if (!waiting || !elements) return;
    Message &message = *reinterpret_cast<Message *>(elements + 0x25f0);
    if (message.text[0]) return;
    if (!u3h_mp_code_is(base, get_text, get_text_code) || !u3h_mp_code_is(base, copy_text, copy_text_code)) return;
    const char *text = wait_text(base);
    if (!text) return;

    const uintptr_t hud = base + 0x1805fa0;
    at<uintptr_t>(base + 0x1806480) = hud;
    at<uintptr_t>(base + 0x1b24bd8) = hud;
    game_call<char *>(base + copy_text, &message.text[0], text, uint64_t{sizeof message.text - 1});
    message.text[sizeof message.text - 1] = 0;
    message.since = at<uint32_t>(base + 0x17b4ba4);
    message.colour = 0xffffffffu;
    message.zero_1 = 0;
    message.zero_2 = 0;
    message.zero_3 = 0;
    ++*reinterpret_cast<uint32_t *>(ext + 0x44bc);
}

// ===== 4 of 13: match menu =====
// ---- 3. what the menus for game type, map and variation can offer -----------------------------------------------------
extern "C" uint8_t *u3x_m04_map(void *s, uint32_t id);
extern "C" volatile uint32_t *u3h_m04_diag(void);

namespace {
namespace match_menu {

constexpr uint32_t max_maps = 48;
constexpr uint32_t max_records = 8;
constexpr uint32_t record_size = 0xd0;

// one map of the result, with the lower bytes of the numbers of its records
struct MapLine {
    const uint8_t *map;
    uint8_t records_held;
    uint8_t record_low[max_records];
    uint8_t unused[7];
};
struct TypeInfo {
    uint32_t type;
    uint8_t lines_used;
    uint8_t unused[3];
    MapLine line[max_maps];
};
static_assert(sizeof(MapLine) == 0x18 && sizeof(TypeInfo) == 0x488);

// The line of a map; a map that comes up for the first time gets a new one. Null when the map is not offered.
[[gnu::always_inline]] inline MapLine *line_of_map(void *s, TypeInfo &info, uint32_t map_id) {
    for (uint32_t j = 0; j < info.lines_used; j++)
        if (rd<uint32_t>(info.line[j].map, 0) == map_id) return &info.line[j];
    if (info.lines_used == max_maps) return nullptr;
    const uint8_t *map = u3x_m04_map(s, map_id);
    const bool offered = map && rd<uint32_t>(map, 0x94) == 0;
    if (!offered) return nullptr;
    MapLine &line = info.line[info.lines_used++];
    line.map = map;
    line.records_held = 0;
    return &line;
}

}  // namespace match_menu
}  // namespace

extern "C" U3X_FN void u3x_m04_info(void *s, uint8_t *info, uint32_t type, const uint8_t *rec, int32_t n, uint8_t *hi) {
    using namespace match_menu;
    TypeInfo &result = *reinterpret_cast<TypeInfo *>(info);
    result.type = type;
    result.lines_used = 0;

    uint32_t high_numbers = 0;
    for (int32_t number = 0; number < n; number++, rec += record_size) {
        if (rd<uint32_t>(rec, 0x0c) != type) continue;
        MapLine *line = line_of_map(s, result, rd<uint32_t>(rec, 0x04));
        if (!line || line->records_held == max_records) continue;
        const uint32_t place = line->records_held++;
        line->record_low[place] = static_cast<uint8_t>(number);
        hi[(line - result.line) * 8 + place] = static_cast<uint8_t>(number >> 8);
        if (number > 0xff) high_numbers++;
    }

    volatile uint32_t *words = u3h_m04_diag();
    words[2] = words[2] + result.lines_used;
    words[5] = words[5] + high_numbers;
}

// ===== 8 of 13: glow behind a film button =====
// ---- 7. the pulsing glow behind the chosen film button ----------------------------------------------------------------
#ifndef R2_HAVE_FILMBARLAYOUT
#define R2_HAVE_FILMBARLAYOUT 1
struct FilmBarLayout { uint32_t width, left, baseline, top; };   // four floats as bit patterns
#endif
extern "C" void u3x_k26_sprite(uintptr_t base, uint64_t image, uint32_t index, const uint32_t colour[4], uint32_t x,
                               uint32_t y, uint32_t w, uint32_t h, uint32_t centred, uint32_t hud_flag);
extern "C" uint32_t u3h_sincos(uint32_t angle, uint32_t cosine);

namespace {
namespace film_glow {

using menu_bits::bits;

// One swing takes 150 pi clock steps. With pi = 355 / 113 that is 53250 / 113 steps, so the place in the swing can be
// worked out in whole numbers, and it stays exact and smooth however long the game runs.
constexpr uint64_t swings = 113, swings_steps = 53250;

// how strong the glow is at a clock value: 0.7 to 0.4 and back
[[gnu::always_inline]] inline uint32_t strength(uint32_t clock) {
    const int32_t phase = static_cast<int32_t>(clock * swings % swings_steps);   // 0 .. one full swing
    const uint32_t angle = f_mul(f_from_int(phase), bits(6.2831853f / 53250.0f));
    return f_madd(u3h_sincos(angle, 1), bits(0.15f), bits(0.55f));
}

}  // namespace film_glow
}  // namespace

extern "C" U3X_FN void u3x_k26_cursor(uintptr_t base, const uint8_t *element, const FilmBarLayout *layout, uint32_t opacity) {
    using namespace film_glow;
    const uint32_t button_x = f_madd(rd<uint32_t>(element, 0x004), bits(72.0f), layout->left);
    const uint32_t alpha = f_mul(opacity, strength(at<uint32_t>(base + 0x17b4ba4)));
    alignas(16) const uint32_t colour[4] = {F_ONE, F_ONE, bits(0.8f), alpha};
    u3x_k26_sprite(base, menu_bits::read_u64(element + 0x1dc), rd<uint32_t>(element, 0x1e4), colour,
                   f_sub(button_x, bits(3.0f)), f_sub(layout->baseline, bits(35.0f)), bits(70.0f), bits(70.0f), 0, 1);
}

// ===== 7 of 13: film buttons =====
// ---- 6. the buttons under a running film ------------------------------------------------------------------------------
extern "C" int u3x_k23_rep(uintptr_t base, uint8_t *pad, uint32_t button);
extern "C" void u3x_k23_action(uintptr_t base, uint32_t id);

namespace {
namespace film_buttons {

using menu_bits::bits;

constexpr int32_t max_buttons = 14;
enum PadButton : uint32_t { pad_right = 0x20, pad_left = 0x80, pad_circle = 0x2000, pad_cross = 0x4000 };

struct Button {
    uint32_t id, later_id;   // later_id is sent in the next picture; 0 = none
    uint8_t other[0x10];
};
struct Row {
    int32_t chosen;
    uint32_t place;   // float
    uint32_t waiting_id;
    Button button[max_buttons];
    int32_t button_count;
    const Button *shown[max_buttons];
    uint32_t shown_count;
    uint32_t visibility;   // float
    uint32_t clock;
};
static_assert(sizeof(Button) == 0x18 && __builtin_offsetof(Row, button_count) == 0x15c &&
              __builtin_offsetof(Row, shown) == 0x160 && __builtin_offsetof(Row, clock) == 0x1d8);

// the game's own data for one sound that is playing
struct SoundBlock {
    uint8_t game_data[0x200];
};

// what the film is doing, as far as the buttons care
struct Film {
    bool flag, limited, stopped, editing;
    int32_t camera, width;
};

[[gnu::always_inline]] inline Film read_film(uintptr_t base) {
    Film film;
    film.flag = at<uint32_t>(base + 0x17c3ec4) & 1;
    film.limited = at<uint8_t>(base + 0x17d1d10) || at<uint8_t>(base + 0x17d1d11);
    film.stopped = at<uint8_t>(base + 0x17c3571) && !at<uint8_t>(base + 0x17c3572);
    film.editing = at<int32_t>(base + 0x17c5d00) != 0;
    film.camera = at<int32_t>(base + 0x17c5a10);
    film.width = at<int32_t>(base + 0x18c6b58);
    return film;
}

// Does this button make sense at the moment?
[[gnu::always_inline]] inline bool is_offered(uint32_t id, const Film &film) {
    switch (id) {
    case 0xc1f65aebu: return film.width == 1280;
    case 0xbd8d7974u: return !film.editing;
    case 0x682c6868u: return !film.editing && !film.limited;
    case 0x3cf5deedu: return film.flag || !film.stopped;
    // the others need the film flag to be clear
    case 0xa65c61bau: return !film.flag;
    case 0xe8184ce8u: return !film.flag && film.stopped;
    case 0x38231b34u: return !film.flag && !film.editing;
    case 0x516bfbb8u: return !film.flag && film.editing;
    case 0x887c7d6eu: return !film.flag && film.camera == 0;
    case 0x806c9824u: return !film.flag && film.camera == 2 && !film.limited;
    case 0xff502160u: return !film.flag && film.camera == (film.limited ? 2 : 1);
    default: return true;
    }
}

// Works out which buttons are there now; returns how many.
[[gnu::always_inline]] inline int32_t collect_shown(uintptr_t base, Row &row) {
    const Film film = read_film(base);
    const int32_t count = row.button_count < max_buttons ? row.button_count : max_buttons;
    int32_t shown = 0;
    for (int32_t i = 0; i < count; i++)
        if (is_offered(row.button[i].id, film)) row.shown[shown++] = &row.button[i];
    row.shown_count = static_cast<uint32_t>(shown);
    return shown;
}

// The sound for a choice that has moved. The game goes on using the block after the call, so there is one for good.
[[gnu::always_inline]] inline void play_moved(uintptr_t base) {
    U3X_BSS static SoundBlock block;
    void *sound = &block;
    game_call<void>(base + 0x1007610, sound, 0xf57d53ceu, 0u);
    game_call<void>(base + 0x119b250, sound, 0u);
}

// Left and right move the choice, which always stays on a button that is shown (-1 when there is none).
[[gnu::always_inline]] inline void move_choice(uintptr_t base, uint8_t *pad, Row &row, int32_t shown) {
    int64_t wanted = row.chosen;
    if (u3x_k23_rep(base, pad, pad_right)) wanted++;
    if (u3x_k23_rep(base, pad, pad_left)) wanted--;
    if (wanted < 0) wanted = 0;
    if (wanted > shown - 1) wanted = shown - 1;

    const int32_t before = row.chosen;
    row.chosen = static_cast<int32_t>(wanted);
    row.place = f_mul(f_add(row.place, f_from_int(row.chosen)), bits(0.5f));
    if (row.chosen != before) play_moved(base);
}

[[gnu::always_inline]] inline uint32_t confirm_button(uintptr_t base) {
    const uint8_t *settings = at<const uint8_t *>(base + 0x1b24b80);
    return ptr_ok(settings) && settings[0x39b4] == 1 ? pad_cross : pad_circle;
}

}  // namespace film_buttons
}  // namespace

extern "C" U3X_FN void u3x_k23_update(uintptr_t base, uint8_t *el) {
    using namespace film_buttons;
    Row &row = *reinterpret_cast<Row *>(el);
    if (at<uint8_t>(base + 0x1acab73)) {   // no buttons on a screenshot
        row.shown_count = 0;
        ext_eb()[202]++;
        return;
    }
    const int32_t shown = collect_shown(base, row);
    ext_eb()[206] = static_cast<uint32_t>(shown);

    uint8_t *pads = at<uint8_t *>(base + 0x16e2fa0);
    if (!ptr_ok(pads)) return;
    uint8_t *pad = pads + 0x7e0;
    const uint32_t went_down = rd<uint32_t>(pad, 0x94), held = rd<uint32_t>(pad, 0x9c);

    if (!(held & pad_cross)) {
        move_choice(base, pad, row, shown);
        if (const uint32_t id = row.waiting_id) {
            row.waiting_id = 0;
            u3x_k23_action(base, id);
        }
    }

    // Only now: the id that was sent can have opened a menu page. Under a page the row fades out.
    const bool page_open = at<uint32_t>(base + 0x17bd088) != 0;
    const uint32_t goal = page_open ? 0 : F_ONE;
    row.visibility = f_madd(f_sub(goal, row.visibility), bits(0.3f), row.visibility);
    row.clock = at<uint32_t>(base + 0x17b4ba4) - (page_open ? 3000 : 0);

    // a row that can hardly be seen does not react
    const bool pressed = (went_down & confirm_button(base)) && !f_less(row.visibility, bits(0.9f));
    if (!pressed) return;
    if (row.chosen < 0 || row.chosen >= shown) {
        ext_eb()[205]++;
        return;
    }
    const Button &button = *row.shown[row.chosen];
    row.waiting_id = button.later_id;
    u3x_k23_action(base, button.id);
}
