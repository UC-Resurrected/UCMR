// ===== 9 of 9: accept an invite =====
// ---- 9. "Accept" on an invite in the Friends page --------------------------------------------------------------------

extern "C" int32_t u3h_fi_selected(void);
extern "C" int u3h_key_ok(uintptr_t base, uint32_t key);
extern "C" uint8_t *u3h_fr_ent(uintptr_t base, uint32_t i);
extern "C" int u3h_fr_strcmp(uintptr_t base, const void *a, const void *b);
extern "C" int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
extern "C" void u3x_send_join(uintptr_t base, const uint8_t *id, uint64_t party, uintptr_t callback);
extern "C" void u3h_fi_delete(uintptr_t base, int32_t row);

namespace invite {

constexpr uint32_t kIdSize = 0x24, kNameSize = 0x14;

// The network id of the friend with this name, null = there is none or the list of friends is just being loaded.
U3X_FN static const uint8_t *friend_id(uintptr_t base, const uint8_t *name) {
    if (at<uint64_t>(base + 0x17caf78) != 0) return nullptr;
    const uint32_t friends = at<uint32_t>(base + 0x17caeb0);
    for (uint32_t i = 0; i < friends; ++i) {
        const uint8_t *id = u3h_fr_ent(base, i) + 1;
        if (id[0] != 0 && u3h_fr_strcmp(base, id, name) == 0) return id;
    }
    return nullptr;
}

}  // namespace invite

extern "C" U3X_FN void u3x_invite_accept(uintptr_t base, void *s, uintptr_t callback) {
    using namespace invite;
    const int32_t row = u3h_fi_selected();
    if (row < 0 || static_cast<uint32_t>(row) >= at<uint32_t>(base + 0x17d6088)) return;

    // Everything is read first, because the row holds another invite once this one is off the list.
    const auto *record = reinterpret_cast<const uint8_t *>(base + 0x17d6090 + 0x28 * static_cast<uintptr_t>(row));
    const uint32_t key = rd<uint32_t>(record, 0);
    const uint64_t party = rd<uint64_t>(record, 8);
    uint8_t name[kIdSize];   // the name with zeros behind it, which also is an id for a player who is no friend
    bool more = true;
    for (uint32_t i = 0; i < kIdSize; ++i) {
        more = more && i < kNameSize && record[0x10 + i] != 0;
        name[i] = more ? record[0x10 + i] : 0;
    }

    if (at<uint32_t>(base + 0x17d603c) != 0) u3h_show(base, s, 0xb99a3235, 0);   // back to the lobby we are in
    if (name[0] != 0 && u3h_key_ok(base, key)) {
        const uint8_t *id = friend_id(base, name);
        u3x_send_join(base, id ? id : name, party, callback);
    }
    u3h_fi_delete(base, row);
    ++ext_ea()[112];
}

// ===== 3 of 9: animations of a pose =====
// ---- 3. Sounds and other effects of another player's animations ------------------------------------------------------

extern "C" uint8_t *u3h_stream_root(uintptr_t base, uint8_t *anim, uint32_t *phase);

namespace effect_list {

struct Entry {
    uint32_t key;
    uint8_t *animation;
    uint32_t phase;
    uint8_t valid, referred_to;
};
static_assert(sizeof(Entry) == 0x18);

struct List {
    Entry entries[22];
    uint32_t used;
};

struct Visitor {
    uint8_t unknown0[0x120];
    uintptr_t base;
    List *list;
    uint8_t unknown1[0x14];
    uint32_t last_key;   // the animation seen last; 0 = it had no effects
};
static_assert(__builtin_offsetof(List, used) == 0x210 && __builtin_offsetof(Visitor, last_key) == 0x144);

}  // namespace effect_list

extern "C" U3X_FN void u3x_v_push(void *visitor, uint32_t phase, uint8_t *anim) {
    using namespace effect_list;
    auto &v = *static_cast<Visitor *>(visitor);
    v.last_key = 0;
    if (!anim || !rd<const void *>(anim, 0x28)) return;   // an animation without movement does not count
    const auto *effects = rd<const uint32_t *>(anim, 0x48);
    if (!effects || effects[1] == 0) return;
    v.last_key = effects[0];

    List &list = *v.list;
    if (list.used >= 22) {
        ++reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450)[102];   // no room: the effects of this one are not played
        return;
    }
    uint32_t unused = 0;
    uint8_t *whole = u3h_stream_root(v.base, anim, &unused);
    Entry &entry = list.entries[list.used++];
    entry.key = effects[0];
    entry.animation = whole ? whole : anim;
    entry.phase = phase;
    entry.valid = 1;
    entry.referred_to = 0;
}

// ===== 8 of 9: grid cells =====
// ---- 8. The game knows when somebody leaves the playable area --------------------------------------------------------

// The two grid cells next to a place, in one direction. They are the same cell when the place is exactly on one.
extern "C" U3X_FN void u3x_vis_axis(uint32_t p, uint32_t sc, uint32_t o, int64_t out[2]) {
    const uint32_t cells = f_mul(f_sub(p, o), sc);
    constexpr uint32_t kTooFar = 0x4f000000, kTooFarBack = 0xcf000000;   // 2^31 and -2^31
    if (f_less(cells, kTooFarBack) || !f_less(cells, kTooFar)) {          // the second is also true for "no number"
        out[0] = out[1] = int64_t{1} << 40;                               // a cell that no grid has
        return;
    }
    const int32_t whole = f_to_int(cells);   // the fraction is cut off, so this is the cell on the side of 0
    const uint32_t cut = f_from_int(whole);
    out[0] = int64_t{whole} - f_less(cells, cut);
    out[1] = int64_t{whole} + f_less(cut, cells);
}

// ===== 2 of 9: tab boxes =====
// ---- 2. The shaded box behind each tab of a menu's tab strip ---------------------------------------------------------

extern "C" uint64_t u3x_gradient_texture(uintptr_t base);
extern "C" void u3x_box_quad(uintptr_t base, uint64_t context, uint64_t texture, const uint8_t *item, uint32_t x, uint32_t y,
                             uint32_t argb);
extern "C" uint32_t u3h_h13_mode(void);
extern "C" uint32_t *u3h_w03_diag(void);

namespace box_item {

// Float patterns of the limits and factors.
constexpr uint32_t kQuarter = 0x3e800000, kHalf = 0x3f000000, k255 = 0x437f0000;
constexpr uint32_t kLeastOpacity = 0x3b808081;   // 1 / 255: less than one step of a colour byte cannot be seen
constexpr uint32_t kThousandth = 0x3a83126f;     // 0.001
constexpr uint32_t kDark = 0x3e19999a;           // 0.15

[[gnu::always_inline]] inline uint32_t *ec_word(uint32_t n) { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450) + n; }

[[gnu::always_inline]] inline void count(uint32_t k) {
    ++u3h_w03_diag()[k];
    ++*ec_word(164 + k);
}

[[gnu::always_inline]] inline bool usable(uint64_t address) {
    return address >= 0x10000 && address < (1ull << 47) && address % 4 == 0;
}

[[gnu::always_inline]] inline uint32_t to_byte(uint32_t value) { return static_cast<uint32_t>(f_to_int(f_mul(value, k255))); }

// Where the box starts in one direction: 0 = at the start of the area, 2 = at its end, everything else = in its middle.
[[gnu::always_inline]] inline uint32_t place(int32_t where, uint32_t start, uint32_t area, uint32_t box, uint32_t shift) {
    const uint32_t room = f_sub(area, box);
    if (where == 2) start = f_add(start, room);
    else if (where != 0) start = f_add(start, f_mul(room, kHalf));
    return f_add(start, shift);
}

}  // namespace box_item

extern "C" U3X_FN int u3x_box_item(uintptr_t base, const uint64_t *r) {
    using namespace box_item;
    if (!usable(r[7])) return 0;
    const auto *item = reinterpret_cast<const uint8_t *>(r[7]);
    if (rd<uint32_t>(item, 0) != 0x2d) return 0;
    count(0);
    if (!(ext_ea()[240] & 4)) {   // the boxes are switched off
        count(1);
        return 0;
    }
    constexpr uint32_t kExpectedCode = 0xe5894855;   // how both drawing functions of the game begin
    if (!usable(r[3]) || !usable(r[6]) || at<uint32_t>(base + 0xe42310) != kExpectedCode ||
        at<uint32_t>(base + 0x11b89b0) != kExpectedCode) {
        count(2);
        return 0;
    }

    const auto *area = reinterpret_cast<const uint32_t *>(r[3]);
    const auto *style = reinterpret_cast<const uint32_t *>(r[6]);
    const uint32_t scale = style[0], red = style[1], green = style[2], blue = style[3], opacity = style[4];
    const uint32_t distance = style[5];
    if (f_less(opacity, kLeastOpacity) || f_less(scale, kThousandth)) return 1;   // nobody could see it
    const uint64_t picture = u3x_gradient_texture(base);
    if (!picture) {
        count(4);
        return 1;
    }

    const uint64_t context = u3h_h13_mode() == 1 ? 0 : r[5];
    *ec_word(175) = context != 0;
    const uint32_t x = place(static_cast<int32_t>(r[2]), area[0], area[2], rd<uint32_t>(item, 0x3c), style[8]);
    const uint32_t y = place(static_cast<int32_t>(r[11]), area[1], area[3], rd<uint32_t>(item, 0x40), style[9]);

    if (f_less(kThousandth, distance)) {   // the shadow lies under the box, so it is drawn first
        const uint32_t pixels = f_from_int((f_to_int(f_add(distance, distance)) + 1) / 2);   // to the nearest pixel
        uint32_t strength = f_mul(distance, kQuarter);   // the farther away, the stronger, up to a half
        if (f_less(kHalf, strength)) strength = kHalf;
        if (f_less(red, kDark) && f_less(green, kDark) && f_less(blue, kDark)) strength = f_mul(strength, kHalf);
        u3x_box_quad(base, context, picture, item, x, f_add(y, pixels), to_byte(f_mul(opacity, strength)) << 24);
    }
    const uint32_t colour = to_byte(opacity) << 24 | to_byte(red) << 16 | to_byte(green) << 8 | to_byte(blue);
    u3x_box_quad(base, context, picture, item, x, y, colour);
    return 1;
}

// ===== 7 of 9: sine and cosine =====
// ---- 7. Sine and cosine: emblems look the same in every player's game ------------------------------------------------

namespace turning {

// A double kept in an ordinary register. This part is built without SSE, where the compiler would take the old x87
// instructions for a double; so every operation names its own instruction, which all machines do alike.
struct Real {
    uint64_t bits;
    consteval Real(double value) : bits(__builtin_bit_cast(uint64_t, value)) {}
    explicit constexpr Real(uint64_t pattern) : bits(pattern) {}
};
[[gnu::always_inline]] inline Real operator+(Real a, Real b) {
    __asm__("movq %0,%%xmm0\n\tmovq %1,%%xmm1\n\taddsd %%xmm1,%%xmm0\n\tmovq %%xmm0,%0" : "+r"(a.bits) : "r"(b.bits) : "xmm0", "xmm1");
    return a;
}
[[gnu::always_inline]] inline Real operator-(Real a, Real b) {
    __asm__("movq %0,%%xmm0\n\tmovq %1,%%xmm1\n\tsubsd %%xmm1,%%xmm0\n\tmovq %%xmm0,%0" : "+r"(a.bits) : "r"(b.bits) : "xmm0", "xmm1");
    return a;
}
[[gnu::always_inline]] inline Real operator*(Real a, Real b) {
    __asm__("movq %0,%%xmm0\n\tmovq %1,%%xmm1\n\tmulsd %%xmm1,%%xmm0\n\tmovq %%xmm0,%0" : "+r"(a.bits) : "r"(b.bits) : "xmm0", "xmm1");
    return a;
}
[[gnu::always_inline]] inline Real from_float(uint32_t value) {
    uint64_t bits;
    __asm__("movd %1,%%xmm0\n\tcvtss2sd %%xmm0,%%xmm0\n\tmovq %%xmm0,%0" : "=r"(bits) : "r"(value) : "xmm0");
    return Real(bits);
}
[[gnu::always_inline]] inline uint32_t to_float(Real value) {
    uint32_t r;
    __asm__("movq %1,%%xmm0\n\tcvtsd2ss %%xmm0,%%xmm0\n\tmovd %%xmm0,%0" : "=r"(r) : "r"(value.bits) : "xmm0");
    return r;
}
[[gnu::always_inline]] inline int32_t nearest(Real value) {   // the nearest whole number
    int32_t r;
    __asm__("movq %1,%%xmm0\n\tcvtsd2si %%xmm0,%0" : "=r"(r) : "r"(value.bits) : "xmm0");
    return r;
}
[[gnu::always_inline]] inline Real from_int(int32_t value) {
    uint64_t bits;
    __asm__("cvtsi2sd %1,%%xmm0\n\tmovq %%xmm0,%0" : "=r"(bits) : "r"(value) : "xmm0");
    return Real(bits);
}

}  // namespace turning

extern "C" U3X_FN uint32_t u3x_sincos119(uint32_t x, uint32_t cosine) {
    using namespace turning;
    constexpr uint32_t kOne = 0x3f800000, kNoNumber = 0x7fc00000;
    const uint32_t size = x & 0x7fffffff;
    if (size < 0x39800000) return cosine ? kOne : x;   // below 2^-12 the angle itself is the nearest float to its sine
    if (size >= 0x7f800000) return kNoNumber;

    // Take off the nearest number of quarter turns. A quarter turn (pi / 2) is split in two: the first part is so short
    // that its product with the number of turns is exact, the second part brings the digits behind it.
    const Real angle = from_float(x);
    const int32_t quarters = nearest(angle * Real(0.63661977236758134308));   // 2 / pi
    const Real turns = from_int(quarters);
    const Real rest = angle - turns * Real(0x1.921fb54p0) - turns * Real(0x1.10b4611a62633p-30);

    // The rest is at most an eighth of a turn, where the Taylor series need few terms. The cosine is the sine one quarter
    // turn further; every odd quarter takes the other series, and the second half of a turn turns the sign round.
    const uint32_t quarter = static_cast<uint32_t>(quarters) + cosine;
    const Real q = rest * rest;
    Real sum(0.0);
    if (quarter & 1)
        sum = Real(1.0) + q * (Real(-1.0 / 2) + q * (Real(1.0 / 24) + q * (Real(-1.0 / 720) + q * (Real(1.0 / 40320) + q * Real(-1.0 / 3628800)))));
    else
        sum = rest + rest * q * (Real(-1.0 / 6) + q * (Real(1.0 / 120) + q * (Real(-1.0 / 5040) + q * (Real(1.0 / 362880) + q * Real(-1.0 / 39916800)))));
    return to_float(sum) ^ (quarter & 2) << 30;
}

// Nothing to fetch: the series need no numbers from the game image.
extern "C" U3X_FN void u3x_sincos_bind(uintptr_t) {}

// ===== 4 of 9: Start Match =====
// ---- 4. "Start Match" in a party's lobby -----------------------------------------------------------------------------

// "Start Match" in the lobby of a party. The leader starts the search for a match and tells the members to come along;
// a member who chooses it leaves the party. Either way the player first gets out of the match room he may still be in.
extern "C" int u3h_party_send(uintptr_t base, uint32_t message, const void *data, uint32_t length);
extern "C" int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);

namespace lobby_go {

constexpr uint32_t kAction = 0xa0448333u;
constexpr uint32_t kSearchPage = 0xe35f0f1au;
constexpr uint32_t kSearchTab = 0xea2119f2u;
constexpr uint32_t kFollowMessage = 0x118;
constexpr uint32_t kLookForMatch = 20;
constexpr int kUseCounter = 169;   // word of eb[] that counts the uses of the entry
constexpr int kLeaveRoomEntry = 7;

// One of the game's two network sessions (match or party).
struct Session {
    uintptr_t address;

    [[gnu::always_inline]] uint64_t room() const { return at<uint64_t>(address + 0x18); }
    [[gnu::always_inline]] bool leaving() const { return at<uint8_t>(address + 0xc8) == 0; }
    [[gnu::always_inline]] bool hosted_by_us() const { return at<uint32_t>(address + 0x12e4) == at<uint32_t>(address + 0x12e8); }

    // Leaves the room through the backend; without a usable backend there is nothing to leave.
    [[gnu::always_inline]] void leave_room() const {
        void *const backend = at<void *>(address + 8);
        if (!backend) return;
        const uintptr_t *const functions = rd<const uintptr_t *>(backend, 0);
        if (functions) game_call<int64_t>(functions[kLeaveRoomEntry], backend, reinterpret_cast<void *>(address));
    }
};

// The member's side: ask to get out of the party and go back to the page before the lobby.
[[gnu::always_inline]] inline void quit_party(uintptr_t base, Session party) {
    at<uint8_t>(party.address + 0x1334) = 1;
    game_call<void>(base + 0x652200, reinterpret_cast<void *>(base + 0x17bd080), int32_t{0});
}

// Tells the party which match room we are in, so that the members can come along (0 when we are just leaving it).
[[gnu::always_inline]] inline void call_party(uintptr_t base, Session match) {
    const uint64_t room = match.leaving() ? 0 : match.room();
    u3h_party_send(base, kFollowMessage, &room, sizeof room);
}

// The leader's side: start looking for a match and show the search.
[[gnu::always_inline]] inline void lead_search(uintptr_t base, void *s) {
    at<int32_t>(base + 0x1b68814) = at<int32_t>(base + 0x17b4ba4);
    at<uint32_t>(base + 0x1b68810) = kLookForMatch;

    if (rd<void *>(s, 648)) u3h_show(base, s, kSearchPage, 0);
    // after the page, which may have chosen a tab of its own
    game_call<void>(base + 0x751aa0, kSearchPage, kSearchTab);
}

}  // namespace lobby_go

extern "C" U3X_FN int u3x_start_match_catch(uintptr_t base, void *s, uint32_t id) {
    using namespace lobby_go;
    if (id != kAction) return 0;
    ++ext_eb()[kUseCounter];

    const Session match{base + 0x17d6420}, party{base + 0x17dc298};
    const bool leader = !party.room() || party.hosted_by_us();

    // the message goes first: it names the room, and members may be reached over the connections of the match
    if (leader) call_party(base, match);
    match.leave_room();

    if (leader) lead_search(base, s);
    else quit_party(base, party);
    return 1;
}

// ===== 5 of 9: film pictures =====
// ---- 5. The film player's request for a picture, which cannot be fulfilled here --------------------------------------

extern "C" void u3x_ovr_scale(uintptr_t base, uint8_t *address, const void *value);
extern "C" uint32_t *u3x_rp_pad(uintptr_t base);

// Ends the request at once. The film stands still in this frame and stays paused until the player goes on.
extern "C" U3X_FN int u3x_rp_screenshot_step(uintptr_t base, uint8_t *, uint8_t *own) {
    const uint32_t stopped = 0;   // the float 0
    u3x_ovr_scale(base, reinterpret_cast<uint8_t *>(base + 0x17b4adc), &stopped);
    u3x_ovr_scale(base, reinterpret_cast<uint8_t *>(base + 0x17b4b1c), &stopped);
    at<uint8_t>(base + 0x17c3571) = 1;
    at<uint8_t>(base + 0x17c3572) = 1;
    *u3x_rp_pad(base) = 0;   // a press does nothing else
    own[0x1bc] = 0;          // no help lines
    own[0x1b2] = 0;          // the request is over
    return 1;
}

// ===== 6 of 9: held tab button =====
// ---- 6. A held button moves the tab cursor again and again -----------------------------------------------------------

namespace held_button {

// A time in seconds as whole ticks of the game's clocks (300 per second), rounded to the nearest one.
[[gnu::always_inline]] inline int64_t to_ticks(uint32_t seconds) {
    constexpr uint64_t kPerSecond = 0x4072c00000000000;   // the double 300
    int64_t ticks;
    __asm__("movd %1,%%xmm0\n\tcvtss2sd %%xmm0,%%xmm0\n\tmovq %2,%%xmm1\n\tmulsd %%xmm1,%%xmm0\n\tcvtsd2si %%xmm0,%0"
            : "=r"(ticks) : "r"(seconds), "r"(kPerSecond) : "xmm0", "xmm1");
    return ticks;
}

// How often the cursor has moved by itself when the button has been down for this many ticks: after 0.2 s and then every
// 0.1 s, from 2 s on every 0.05 s, from 4 s on every 0.025 s (7.5 ticks).
[[gnu::always_inline]] inline int64_t moves(int64_t ticks) {
    if (ticks < 60) return 0;
    if (ticks < 600) return ticks / 30 - 1;
    if (ticks < 1200) return 19 + (ticks - 600) / 15;
    return 59 + (ticks - 1200) * 2 / 15;
}

}  // namespace held_button

extern "C" U3X_FN int u3x_k23_rep(uintptr_t base, uint8_t *pad, uint32_t mask) {
    if (rd<uint32_t>(pad, 0x94) & mask) return 1;   // pressed just now
    if (!(rd<uint32_t>(pad, 0x9c) & mask)) return 0;
    const auto *clocks = at<const uint8_t *>(base + 0x1b24b98);
    if (!ptr_ok(clocks)) return 0;
    const uint8_t *clock = clocks + 64 * static_cast<int64_t>(rd<int32_t>(pad, 0xa8));
    const int64_t pressed = held_button::to_ticks(rd<uint32_t>(pad, 0xbc + 4 * __builtin_ctz(mask)));
    const int64_t before = rd<int32_t>(clock, 0x70) - pressed, now = rd<int32_t>(clock, 0x54) - pressed;
    return held_button::moves(now) > held_button::moves(before);
}

// ===== 1 of 9: start of the network =====
// ---- 1. The network part of the multiplayer start: a LAN party or an online party can be made ------------------------

extern "C" int32_t u3h_gt_open(uintptr_t base);
extern "C" void *u3h_lnb_setup(uintptr_t base, void *s);
extern "C" void u3h_cm_init_lan(uintptr_t base);
extern "C" void *u3x_onb_setup(uintptr_t base);
extern "C" void u3x_cm_reset_entry(uint8_t *entry);
extern "C" void u3h_pl_open(uintptr_t base);

namespace netinit {

constexpr uintptr_t kMatchSession = 0x17d6420, kPartySession = 0x17dc298;
enum BackendEntry { kStart = 0, kAttach = 3, kAllowJoins = 8 };

// Calls one function of the backend's table; the backend itself is always the first argument.
template <typename... A> [[gnu::always_inline]] inline int64_t backend_call(void *backend, BackendEntry entry, A... args) {
    return game_call<int64_t>(rd<const uintptr_t *>(backend, 0)[entry], backend, args...);
}

// Gives the player a new, empty party and lets the backend serve the match session and then the party.
U3X_FN static void new_party(uintptr_t base, void *backend, uint32_t state) {
    const uintptr_t party = base + kPartySession;
    game_call<void>(base + 0x7a2360, party);   // empties it; this also drops its backend, so it has to come first
    at<uint8_t>(party + 0x1334) = 0;           // nobody wants to leave
    at<uint32_t>(party + 0x1338) = state;
    at<uint64_t>(party + 0x1340) = 0;          // no room waits to be joined
    at<uint8_t>(party + 0x1348) = 0;           // no party is being made for somebody else
    at<uint32_t>(party + 0x1370) = 0;
    at<uint8_t>(party + 0x1374) = 0;
    at<uint8_t>(party + 0x1375) = 0;
    backend_call(backend, kAttach, base + kMatchSession);
    backend_call(backend, kAttach, party);
}

// Spreads the parties of all players over the numbers the game's scripts allow: each party gets one of them by chance.
// Without a list the party keeps the number it has.
[[gnu::always_inline]] inline void choose_pool(uintptr_t base, void *s) {
    const uintptr_t lookup = rd<uintptr_t>(s, 656);
    if (!lookup) return;
    const auto *found = game_call<const void *const *>(lookup, 0x8653fbe2u);
    const void *list = found ? *found : nullptr;
    if (!list) return;
    const uint32_t count = rd<uint32_t>(list, 0);
    const uint32_t *numbers = rd<const uint32_t *>(list, 8);
    if (!count || !numbers) return;

    // The chance is the moment of the start: the bits of the game clock are mixed, then scaled to the list's length.
    constexpr uint64_t kMix = 0x9e3779b97f4a7c15u;
    uint64_t chance = at<uint32_t>(base + 0x17b4ba4) * kMix;
    chance = (chance ^ (chance >> 32)) * kMix;
    at<uint32_t>(base + kPartySession + 0x14) = numbers[((chance >> 32) * count) >> 32];
}

// An empty connection table for online play that knows the player's own network name.
[[gnu::always_inline]] inline void clear_connections(uintptr_t base) {
    const uintptr_t table = base + 0x17f31b0;
    at<int32_t>(table) = 0x1234;
    for (uintptr_t i = 0; i < 32; ++i) u3x_cm_reset_entry(reinterpret_cast<uint8_t *>(table + 8 + 0x220 * i));
    at<uint32_t>(table + 0x4408) = 0;
    for (uintptr_t i = 0; i < 0x24; i += 4)   // volatile: the compiler must not make a memcpy call of this
        at<volatile uint32_t>(table + 0x4d90 + i) = at<uint32_t>(base + 0x17d6010 + i);
    at<uint8_t>(table + 0x4db4) = 0;
}

}  // namespace netinit

extern "C" U3X_FN void u3x_lan_netinit(uintptr_t base, void *s) {
    using namespace netinit;
    void *backend = u3h_lnb_setup(base, s);
    const int64_t started = backend_call(backend, kStart);
    ext_eb()[66] = static_cast<uint32_t>(started);

    // Without a working network the player may still play alone, unless that is switched off.
    const bool solo_play = !(ext_eb()[0] & 2);
    if (started != 0 && !solo_play) return;
    new_party(base, backend, at<uint8_t>(base + 0x17d5c60) != 0 ? 1 : 0);
    const bool open = u3h_gt_open(base) == 0;
    if (open || solo_play) u3h_cm_init_lan(base);
}

extern "C" U3X_FN int u3x_online_netinit(uintptr_t base, void *s) {
    using namespace netinit;
    uint32_t *const eb = ext_eb();
    void *backend = u3x_onb_setup(base);
    const int64_t started = backend_call(backend, kStart);
    eb[130] = static_cast<uint32_t>(started);
    if (started != 0) {
        eb[150] = 4;
        return -1;
    }
    new_party(base, backend, 0);
    backend_call(backend, kAllowJoins, base + kPartySession, int32_t{1});
    choose_pool(base, s);
    if (u3h_gt_open(base) != 0) {
        eb[150] = 5;
        return -1;
    }
    clear_connections(base);
    u3h_pl_open(base);
    eb[150] = 6;
    return 0;
}
