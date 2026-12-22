// ===== 1 of 4: message queue =====
// ---------------------------------------------------------------------------------------------------------------------
// 1. A message that did not come by one of the game's connections goes into the game's message queue.

extern "C" void u3x_a0_msg(uint32_t dir, uint32_t via, uint32_t type, const void *who, const void *d, uint32_t n);

namespace queue_post_part {

constexpr uintptr_t QUEUE_COUNT = 0x1b6d3c0, QUEUE = 0x1b6d3d0, ALLOCATE = 0xd9eae0;
constexpr uint32_t QUEUE_ROOM = 64;
constexpr uint32_t LONGEST = 507;
constexpr uint32_t MESSAGE_HEAP = 0x14;   // the game gives a handled message's bytes back to this heap
constexpr int QUEUED_WORD = 97;

struct Message {
    uint8_t sender[0x24];
    uint32_t connection;
    uint32_t type;
    uint32_t unused_2c;
    uint8_t *bytes;
    uint32_t length;
    uint32_t unused_3c;
};
static_assert(sizeof(Message) == 0x40 && __builtin_offsetof(Message, connection) == 0x24);
static_assert(__builtin_offsetof(Message, bytes) == 0x30 && __builtin_offsetof(Message, length) == 0x38);

// a block of the message heap with a copy of the bytes, or null when the heap is full
[[gnu::always_inline]] inline uint8_t *keep_copy(uintptr_t base, const void *data, uint32_t length) {
    alignas(16) uint32_t heap[4];
    heap[0] = MESSAGE_HEAP;
    heap[1] = heap[2] = heap[3] = 0;
    uint8_t *const block = game_call<uint8_t *>(base + ALLOCATE, uint64_t{length}, &heap[0], uint64_t{8});
    if (block) {
        // one instruction instead of a loop: the compiler may turn a loop into a call of memcpy, which does not exist
        void *to = block;
        uint64_t left = length;
        __asm__ volatile("rep movsb" : "+D"(to), "+S"(data), "+c"(left) : : "memory");
    }
    return block;
}

[[gnu::always_inline]] inline int32_t post(uintptr_t base, const uint8_t *id, uint32_t type, const void *data, uint32_t length) {
    uint32_t &count = at<uint32_t>(base + QUEUE_COUNT);
    if (count >= QUEUE_ROOM || length > LONGEST) return -1;

    uint8_t *bytes = nullptr;
    if (length) {
        bytes = keep_copy(base, data, length);
        if (!bytes) return -1;
    }

    // every field is written: the entry can still hold an old message
    Message &message = at<Message>(base + QUEUE + count * sizeof(Message));
    __builtin_memcpy_inline(message.sender, id, sizeof message.sender);
    message.connection = 0;
    message.type = type;
    message.bytes = bytes;
    message.length = length;
    count = count + 1;

    ext_ea()[QUEUED_WORD] += 1;
    u3x_a0_msg(0, 0, type, id, bytes, length);
    return 0;
}

}  // namespace queue_post_part

extern "C" U3X_FN int32_t u3x_queue_post(uintptr_t base, const uint8_t *id, uint32_t type, const void *data, uint32_t length) {
    return queue_post_part::post(base, id, type, data, length);
}

// ===== 2 of 4: guest profile =====
// ---------------------------------------------------------------------------------------------------------------------
// 2. The second player on this PC plays as a guest with player 1's record, and gives it back when they leave.

extern "C" int u3h_mp_natives_ok(uintptr_t base);
extern "C" void u3h_boot_line(uintptr_t base, const char *line);

namespace split_entry {
namespace guest_profile_part {

// image offsets
constexpr uintptr_t FIRST_PROFILE = 0x17dd610, GUEST_NAME = 0x17f2f98, UNLOCKS = 0x17f3068;
constexpr uintptr_t SEND_MEMBER_DATA = 0x74c980, SWITCH_PUBLISHING = 0x77ee70, CHECK_LOADOUT = 0x77fb80;
constexpr uintptr_t RESET_PROFILE = 0x780cc0, UPDATE_UNLOCKS = 0x7bd0b0;
// profile offsets
constexpr uintptr_t PROFILE_SIZE = 0x7b00;
constexpr uintptr_t MP_RECORD = 0x248, MP_RECORD_SIZE = 0x2828;
constexpr uintptr_t FIRST_CONNECTION_DONE = 0x1850, LOAD_STATE = 0x7ae8, USER_INDEX = 0x7afc;

constexpr uint32_t LOADED = 3;

U3X_RO const char out_line[] = "Uncharted 3: splitscreen: player 2 out, profile 1 reset";
U3X_RO const char in_as[] = "Uncharted 3: splitscreen: player 2 in as ";
U3X_RO const char in_loaded[] = ", profile 1 = player 1's record (not saved), loaded ";

// the guest's profile becomes a loaded profile with player 1's record of this moment
[[gnu::always_inline]] inline void fill(uintptr_t base, uint8_t *guest, const uint8_t *player1) {
    __builtin_memcpy_inline(guest + MP_RECORD, player1 + MP_RECORD, MP_RECORD_SIZE);
    *reinterpret_cast<uint32_t *>(guest + FIRST_CONNECTION_DONE) = 1;
    *reinterpret_cast<uint32_t *>(guest + LOAD_STATE) = LOADED;

    const int32_t user = guest[USER_INDEX];
    game_call<void>(base + SWITCH_PUBLISHING, guest, user, int32_t{1});
    game_call<void>(base + CHECK_LOADOUT, guest);   // can change the record, so the unlocks come after it
    game_call<void>(base + UPDATE_UNLOCKS, reinterpret_cast<void *>(base + UNLOCKS), user);
}

[[gnu::always_inline]] inline void change(uintptr_t base, bool in) {
    uint8_t *const player1 = at<uint8_t *>(base + FIRST_PROFILE);
    if (!player1 || !u3h_mp_natives_ok(base)) return;
    uint8_t *const guest = player1 + PROFILE_SIZE;

    game_call<void>(base + RESET_PROFILE, guest, int32_t{0});
    if (in) fill(base, guest, player1);
    game_call<void>(base + SEND_MEMBER_DATA);   // last: the other PCs are told about the finished profile

    if (!in) {
        u3h_boot_line(base, out_line);
        return;
    }
    // the load state is read again here: the game takes it back when it does not like the record
    const uint32_t loaded = rd<uint32_t>(guest, LOAD_STATE) == LOADED ? 1 : 0;
    Line line;
    line.s(in_as).s(reinterpret_cast<const char *>(base + GUEST_NAME)).s(in_loaded).d(loaded);
    u3h_boot_line(base, line.z());
}

}  // namespace guest_profile_part

U3X_FN void u3x_guest_profile(uintptr_t base, bool in) { guest_profile_part::change(base, in); }

}  // namespace split_entry

// ===== 3 of 4: late join =====
// ---------------------------------------------------------------------------------------------------------------------
// 3. Everything for joining a running match has arrived: the game goes into its own late-join flow.

extern "C" void u3h_jip_started(void);
extern "C" void u3h_fj_note(const char *a, const uint8_t *id, const char *b, int32_t v);

namespace jip_enter_part {

// functions and objects of the game
constexpr uintptr_t SHOW_PAGE = 0x651940, SET_UP_MATCH = 0x72b570, SET_UP_CLIENT = 0x74ba60;
constexpr uintptr_t MENU = 0x17bd080, MATCH_MANAGER = 0x17cb060;
// fields of the game
constexpr uintptr_t CLOCK = 0x17b4ba4, COUNTDOWN_END = 0x17d5c84, FLOW_STEP = 0x17d6060, LOAD_NOW = 0x17d7758;
constexpr uintptr_t NETWORK_STATE = 0x1b68810, NETWORK_STATE_SINCE = 0x1b68814, JOIN_STATUS = 0x1b69530;

constexpr uint32_t LATE_JOIN_PAGE = 0x69e10dad;
constexpr uint32_t LATE_JOIN_STATE = 0x31;
constexpr uint32_t LATE_JOIN_STEP = 4;
constexpr uint32_t COUNTDOWN = 15 * 300;   // 15 seconds in clock ticks

U3X_RO const char started_text[] = "join in progress: late join started (0x31), status ";

[[gnu::always_inline]] inline void enter(uintptr_t base) {
    const uint32_t now = at<uint32_t>(base + CLOCK);

    // what the match set-up and the page may look at has to be there first: the status, the step, the countdown and
    // "load now", which must not be left over from an earlier match
    game_call<void>(base + SET_UP_CLIENT);
    const int32_t status = at<int32_t>(base + JOIN_STATUS);   // for the log: what this call has made of it
    at<uint32_t>(base + FLOW_STEP) = LATE_JOIN_STEP;
    at<uint32_t>(base + COUNTDOWN_END) = now + COUNTDOWN;
    at<uint8_t>(base + LOAD_NOW) = 0;
    game_call<void>(base + SET_UP_MATCH, reinterpret_cast<void *>(base + MATCH_MANAGER),
                    int32_t{1}, int32_t{1}, int32_t{0}, int32_t{0}, int32_t{0});
    game_call<void>(base + SHOW_PAGE, reinterpret_cast<void *>(base + MENU), LATE_JOIN_PAGE, int32_t{0}, int32_t{0});

    // both calls belong to the old network state, so the new one begins after them
    at<uint32_t>(base + NETWORK_STATE) = LATE_JOIN_STATE;
    at<uint32_t>(base + NETWORK_STATE_SINCE) = now;

    u3h_jip_started();
    u3h_fj_note(started_text, nullptr, nullptr, status);
}

}  // namespace jip_enter_part

extern "C" U3X_FN void u3x_jip_enter(uintptr_t base) { jip_enter_part::enter(base); }

// ===== 4 of 4: lobby line-up =====
// ---------------------------------------------------------------------------------------------------------------------
// 4. A team mate in the lobby line-up goes from the entrance into the idle pose, with the hands that belong to it.

extern "C" void u3h_boot_line(uintptr_t base, const char *line);

namespace lobby_lineup {
namespace update_part {

constexpr uintptr_t PLAY = 0xfc6590, REQUEST_STATE = 0xfcd4d0, CLOCK = 0x1b24b98;   // image offsets
constexpr uint32_t BASE_LAYER = 0x7339d08c, HANDS_LAYER = 0x2dcf3713;               // name ids
constexpr uint32_t NOTHING_QUEUED = 0xffffff;
constexpr uint32_t TENTH = 0x3dcccccd, THREE_TENTHS = 0x3e99999a, NOT_GIVEN = 0x7fcccccc;   // float bits
constexpr uint32_t MOST_LINES = 64;
enum : uint8_t { SEEN = 1, IDLE = 2 };   // bits of st.logged

LU_RO const char slot_text[] = "U3MP line-up: slot ";
LU_RO const char entrance_text[] = " character, entrance ";
LU_RO const char idle_text[] = ", idle ";
LU_RO const char in_idle_text[] = " character is in its idle ";

// the layer with this name id, or null
[[gnu::always_inline]] inline uint8_t *find_layer(const uint8_t *control, uint32_t name) {
    const uint8_t *entry = rd<const uint8_t *>(control, 0x28);
    if (!entry) return nullptr;
    for (uint32_t left = rd<uint32_t>(control, 0x20); left; --left, entry += 0x20)
        if (entry[0x14] && rd<uint32_t>(entry, 0) == name) return rd<uint8_t *>(entry, 8);
    return nullptr;
}

// the name id of the state the character is in, 0 = none
[[gnu::always_inline]] inline uint32_t current_state(const uint8_t *layer) {
    if (!layer || !rd<uint32_t>(layer, 0x5fc)) return 0;
    const uint8_t *const *const states = rd<const uint8_t *const *>(layer, 0x5e8);
    return states && states[0] ? rd<uint32_t>(states[0], 0x88) : 0;
}

// the name id of the hands animation for an idle pose, 0 = this state has none
[[gnu::always_inline]] inline uint32_t hands_for(uint32_t state) {
    if (state == 0xa543fb96) return 0x0019a47e;                          // idle-low
    if (state == 0x78a1fd9b) return 0x8247a76d;                          // idle-low2
    if (state == 0x19703b91 || state == 0x1db12626) return 0x96d39916;   // idle3 and idle2 share one
    return 0;
}

// the name id of the newest animation on the hands layer, 0 = none
[[gnu::always_inline]] inline uint32_t newest_animation(const uint8_t *hands) {
    const uint8_t *const animation = rd<const uint8_t *>(hands, 0x48);
    return animation && rd<uint32_t>(hands, 0x84) ? rd<uint32_t>(animation, 0x68) : 0;
}

[[gnu::always_inline]] inline void play(uintptr_t base, uint8_t *hands, uint32_t animation) {
    alignas(16) uint32_t request[0x90 / 4];
    __builtin_memset_inline(request, 0, sizeof request);
    request[0x00 / 4] = 2;
    request[0x08 / 4] = TENTH;   // seconds to blend in
    request[0x0c / 4] = F_ONE;
    request[0x20 / 4] = NOT_GIVEN;
    request[0x24 / 4] = NOT_GIVEN;
    request[0x5c / 4] = F_ONE;
    request[0x7c / 4] = F_ONE;
    request[0x84 / 4] = THREE_TENTHS;
    request[0x88 / 4] = 2;
    game_call<uint64_t>(base + PLAY, static_cast<void *>(hands), animation, static_cast<const void *>(request));
    lu_d[2] = lu_d[2] + 1;
}

// the hands layer comes up to full strength, unless it is locked or already on its way
[[gnu::always_inline]] inline void show_hands(uint8_t *hands) {
    if (hands[0x38] || (rd<uint32_t>(hands, 0x24) == F_ONE && rd<uint32_t>(hands, 0x2c) == TENTH)) return;
    *reinterpret_cast<uint32_t *>(hands + 0x30) = rd<uint32_t>(hands, 0x20);   // from the strength of now
    *reinterpret_cast<uint32_t *>(hands + 0x24) = F_ONE;                       // to full strength
    *reinterpret_cast<uint32_t *>(hands + 0x28) = TENTH;                       // seconds left
    *reinterpret_cast<uint32_t *>(hands + 0x2c) = TENTH;                       // seconds in all
    *reinterpret_cast<uint32_t *>(hands + 0x34) = 1;                           // curve
}

// the entrance time is set, was already set in an earlier frame, and is over
[[gnu::always_inline]] inline bool entrance_over(uintptr_t base, const uint8_t *ch, uint32_t k) {
    const int32_t end = rd<int32_t>(ch, 0x288c);
    if (end <= 0) return false;
    if (!st.running[k]) {
        st.running[k] = 1;
        return false;
    }
    const uint8_t *const clock = at<const uint8_t *>(base + CLOCK);
    return clock && end <= rd<int32_t>(clock, 0x114);
}

// true once for each line of a character, as long as the log has room
[[gnu::always_inline]] inline bool may_log(uint32_t k, uint8_t which) {
    if ((st.logged[k] & which) || st.lines >= MOST_LINES) return false;
    st.logged[k] = static_cast<uint8_t>(st.logged[k] | which);
    st.lines += 1;
    return true;
}

[[gnu::always_inline]] inline void frame(uintptr_t base, uint8_t *ch, uint32_t k) {
    const uint8_t *const control = rd<const uint8_t *>(ch, 0x138);
    if (!control) return;
    uint8_t *const layer = find_layer(control, BASE_LAYER);
    const uint32_t state = current_state(layer);
    const uint32_t idle = rd<uint32_t>(ch, 0x2d08);

    if (may_log(k, SEEN)) {
        Line line;
        line.s(slot_text).d(k).s(entrance_text).x(rd<uint32_t>(ch, 0x2d04), 8).s(idle_text).x(idle, 8);
        u3h_boot_line(base, line.z());
    }
    if (idle && state == idle && may_log(k, IDLE)) {
        Line line;
        line.s(slot_text).d(k).s(in_idle_text).x(idle, 8);
        u3h_boot_line(base, line.z());
    }

    if (entrance_over(base, ch, k) && layer && idle) {
        const uint64_t queued = game_call<uint64_t>(base + REQUEST_STATE, static_cast<void *>(layer), idle,
                                                    static_cast<const void *>(ch + 0xb0), uint64_t{0});
        if (static_cast<uint32_t>(queued) != NOTHING_QUEUED) lu_d[1] = lu_d[1] + 1;
    }

    uint8_t *const hands = find_layer(control, HANDS_LAYER);
    if (!hands || rd<uint32_t>(hands, 0x08) != 1) return;
    const uint32_t animation = hands_for(state);
    if (animation && animation != newest_animation(hands)) play(base, hands, animation);
    show_hands(hands);   // after the play call, which brings a fade of its own that has to stay
}

}  // namespace update_part

LU_FN void update(uintptr_t base, uint8_t *ch, uint32_t k) { update_part::frame(base, ch, k); }

}  // namespace lobby_lineup
