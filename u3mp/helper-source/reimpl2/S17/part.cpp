// ===== 1 of 3: chapters 1 to 6, 9 to 12 =====
// session-bits: the people in a party or match and their connections, what boosters and medals give for a kill,
// watching the hunter AIs in co-op, and melee hits on story enemies. Numbers of chapters:
// spec/S17_session_bits.md; chapters 7 and 8 stand where they are called.

extern "C" {
// written here
uint32_t u3x_session_members(uint8_t *session, uint8_t **out);
void u3x_ec_enter(uintptr_t base, uint8_t *st);
void u3x_players_check(uintptr_t base);
void u3x_gt_base_write(uintptr_t base, uint8_t *sub, void *b);
int32_t u3x_cm_get(uintptr_t base, const char *name);
int32_t u3x_cm_release(uintptr_t base, int32_t id);
int32_t u3x_add_member(uintptr_t base, uint8_t *session, const void *info, int you, int host);
void u3x_booster_kill(uintptr_t base, void *s, uint8_t *knp, uint32_t flags, uint32_t w);
void u3x_weapon_boosters(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_category_medals(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, const uint8_t *info, int team_mode);
int u3x_coop_spectate(uintptr_t base, void *s, uint8_t *p, uint8_t *menu);
int64_t u3x_native_npc_fight(int32_t argc, uint64_t *argv, void *ctx);

// written elsewhere in the helper
uint8_t *u3x_ec_find_np(uintptr_t base, const uint8_t *member, int32_t user);
int u3x_v52_not_leader(uintptr_t base);
void u3x_hs_ec_enter(uintptr_t base);
int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *hex);
uint32_t u3x_net_player_id(const uint8_t *record);
uint8_t *u3x_entry_by_id(uintptr_t base, int32_t connection);
int u3x_session_host(const uint8_t *session);
void u3x_fam_gone(uintptr_t base, uint8_t *record, uint32_t index, const uint8_t *main);
int u3x_fam_silent(uintptr_t base, uint8_t *entry, int leader);
void u3x_session_kick(uint8_t *session, uint32_t id);
void u3x_hs_monitor_note(int kind, uint32_t id);
void u3x_gt_header(const uint8_t *sub, void *b, uint32_t flag);
void u3h_gt_stamp(uintptr_t base, uint8_t *sub, int offset);
void u3x_cm_reset_entry(uint8_t *entry);
void u3h_onb_cm_np(uintptr_t base, uint8_t *entry, const char *name);
void u3h_pl_drop(const char *name);
int u3x_party_players(const uint8_t *session);
int64_t u3h_lnb_call(void *session, int entry);
int u3x_lnb_srv_running(const void *server);
uint32_t u3x_lnb_srv_count(const void *server);
int32_t u3x_sock_sendto(const void *socket, const void *bytes, uint32_t length, uint32_t ip, uint32_t port);
int32_t u3h_mq_send(uintptr_t base, const uint8_t *name, uint32_t type, const void *data, uint32_t length);
uint8_t *u3h_kr_np_by_id(uintptr_t base, uint32_t id);
uint32_t u3h_kr_statw(uintptr_t base, uint32_t index);
void u3h_kr_stat(uintptr_t base, void *s, uint32_t event, uint32_t number, uint8_t *record);
uint32_t u3h_crc_sid(const char *text);
uint32_t u3x_float_call(uintptr_t function, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);
uint8_t *u3x_weapon_definition(uintptr_t base, uint32_t weapon);
uint32_t u3x_hunter_count(uintptr_t base);
int32_t u3x_hunter_id(uintptr_t base, uint32_t place);
uint32_t u3x_hunter_index(uintptr_t base, int32_t id);
uint32_t u3x_pad_pressed(uintptr_t base, int32_t screen);
int u3x_menu_open(const uint8_t *menu);
uint32_t u3x_menu_page(const uint8_t *menu);
void u3x_menu_show(uintptr_t base, uint8_t *menu, uint32_t page);
int u3x_menu_back(uintptr_t base, uint8_t *menu, int silent);
void u3x_menu_close(uintptr_t base, uint8_t *menu);
int u3h_cam_fixed(uintptr_t base, void *s, uint8_t *p, int32_t number);
void u3x_camera_kill(uint8_t *p);
int u3x_spawner_occupied(uintptr_t base, void *s, int32_t id);
void u3x_send_spoiler(uintptr_t base, uint32_t player);
}

namespace session_bits {
namespace {

// ---- places used by more than one chapter

constexpr uintptr_t PARTY = 0x17dc298, MATCH = 0x17d6420;
constexpr uintptr_t NETWORK_CLOCK = 0x17c3580, NETWORK_RUNS = 0x17d5c61;
constexpr uintptr_t LOCAL_PLAYERS = 0x17cb3d0, MAIN_PLAYER = 0x17cb3e0, PLAYERS = 0x17cb3f0;
constexpr uint32_t PLAYER_COUNT = 10, PLAYER_SIZE = 0x9c0;

enum Session : uint32_t {   // the party or the match
    SESSION_SERVICE = 0x08, SESSION_ROOM = 0x18, SESSION_MOST_PEOPLE = 0x20c, SESSION_SLOTS = 0x680,
    SESSION_NEXT_INDEX = 0x12e0, SESSION_OWN_ID = 0x12e4, SESSION_LEADER_ID = 0x12e8,
};
constexpr uint32_t SLOT_COUNT = 10, SLOT_SIZE = 0x120;
enum Slot : uint32_t {      // a member of a session; the name comes first
    SLOT_USED = 0x25, SLOT_INDEX = 0x28, SLOT_ID = 0x2c, SLOT_NAT = 0x30, SLOT_CONNECTION = 0x34,
    SLOT_DATA_LENGTH = 0x3c, SLOT_DATA = 0x40,
};
enum Player : uint32_t {    // a player record
    PLAYER_CHARACTER = 0x10, PLAYER_JOINED = 0xe1, PLAYER_ID_WORD = 0x1e4, PLAYER_USER = 0x1e8,
    PLAYER_SECOND_SCREEN = 0x1ec, PLAYER_CAMERA = 0x388, PLAYER_MEMBER_ID = 0x5b0, PLAYER_CONNECTION = 0x5b4,
    PLAYER_GONE = 0x5e4, PLAYER_READY = 0x5ee, PLAYER_WISH_SENT = 0x5fd, PLAYER_CHOSEN_AI = 0x600,
    PLAYER_CLASS_PICKED = 0x60c, PLAYER_LINKED_TO = 0x674,
};

template <typename T> [[gnu::always_inline]] inline T &field(void *object, uintptr_t offset) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(object) + offset);
}
[[gnu::always_inline]] inline uint8_t *image(uintptr_t base, uintptr_t offset) {
    return reinterpret_cast<uint8_t *>(base + offset);
}
[[gnu::always_inline]] inline void count_ext(uint32_t offset, uint32_t amount = 1) {
    field<uint32_t>(u3h_ext(), offset) += amount;
}

// Calls function n of the object's own function table. Every argument must have the exact type that the game wants.
template <typename Result, typename... Args>
[[gnu::always_inline]] inline Result table_call(uint8_t *object, uint32_t n, Args... args) {
    const uintptr_t *table = rd<const uintptr_t *>(object, 0);
    return game_call<Result>(table[n], object, args...);
}

[[gnu::always_inline]] inline void put_bytes(void *to, const void *from, uint32_t length) {
    uint8_t *t = static_cast<uint8_t *>(to);
    const uint8_t *f = static_cast<const uint8_t *>(from);
    for (uint32_t i = 0; i < length; i++) t[i] = f[i];
}
[[gnu::always_inline]] inline void clear_bytes(void *to, uint32_t length) {
    uint8_t *t = static_cast<uint8_t *>(to);
    for (uint32_t i = 0; i < length; i++) t[i] = 0;
}
// Writes a number for the network: its lowest `bytes` bytes, the highest one first.
[[gnu::always_inline]] inline void put_high_first(uint8_t *to, uint64_t value, uint32_t bytes) {
    while (bytes) {
        to[--bytes] = static_cast<uint8_t>(value);
        value >>= 8;
    }
}

constexpr uint32_t NAME_SIZE = 0x24;
U3X_FN bool equal_names(const void *a, const void *b) {
    const uint8_t *x = static_cast<const uint8_t *>(a), *y = static_cast<const uint8_t *>(b);
    for (uint32_t i = 0; i < NAME_SIZE; i++) {
        if (x[i] != y[i]) return false;
        if (!x[i]) break;
    }
    return true;
}

// The object behind a handle, or null when it does not exist any more.
U3X_FN uint8_t *deal_with_object(const uint8_t *handle) {
    uint8_t *const *place = rd<uint8_t *const *>(handle, 0);
    const uint32_t id = rd<uint32_t>(handle, 8);
    if (!place || !id) return nullptr;
    uint8_t *object = *place;
    return object && rd<uint32_t>(object, 0x7c) == id ? object : nullptr;
}

[[gnu::always_inline]] inline uint8_t *connection_place(uint8_t *session, uint32_t i) {
    return session + SESSION_SLOTS + SLOT_SIZE * i;
}
[[gnu::always_inline]] inline uint8_t *player_at(uintptr_t base, uint32_t i) {
    return image(base, PLAYERS + PLAYER_SIZE * i);
}
[[gnu::always_inline]] inline bool plays_here(uintptr_t base, const uint8_t *player) {
    return player == at<uint8_t *>(base + LOCAL_PLAYERS) || player == at<uint8_t *>(base + LOCAL_PLAYERS + 8);
}

// Asks the service behind a session to take a member out (it does that later). False: there is nobody to ask.
U3X_FN bool ask_to_remove(uint8_t *session, uint32_t id, int32_t flag) {
    uint8_t *service = rd<uint8_t *>(session, SESSION_SERVICE);
    if (!service || !rd<void *>(service, 0)) return false;
    table_call<uint64_t>(service, 9, session, id, flag);
    return true;
}

}  // namespace

// ---- 1. the PCs in a party or match, this one first

extern "C" U3X_FN uint32_t u3x_session_members(uint8_t *session, uint8_t **out) {
    if (!rd<uint64_t>(session, SESSION_ROOM) || !rd<void *>(session, SESSION_SERVICE)) return 0;
    const uint32_t own_id = rd<uint32_t>(session, SESSION_OWN_ID);
    uint32_t members = 0;
    for (uint32_t i = 0; i < SLOT_COUNT; i++) {
        uint8_t *slot = connection_place(session, i);
        if (!slot[SLOT_USED]) continue;
        out[members] = slot;
        if (rd<uint32_t>(slot, SLOT_ID) == own_id) {   // this PC changes places with whoever is in front
            out[members] = out[0];
            out[0] = slot;
        }
        members++;
    }
    return members;
}

// ---- 2. a match is about to start: put the "ready" marks back, send away who has no counterpart

namespace {

U3X_RO const char game_function_start[] = "554889e54157415641554154";
constexpr uint32_t DROP_WAITING_STATES = 0x74b290, LOBBY_RECORD = 0x7a3400;
constexpr uintptr_t MENU_MODE = 0x17d603c;
constexpr uint32_t STARTED_BY_PARTY = 2;

[[gnu::always_inline]] inline void take_ready_mark(uintptr_t base, const uint8_t *member, int32_t user) {
    if (uint8_t *player = u3x_ec_find_np(base, member, user)) player[PLAYER_READY] = 0;
}

U3X_FN void take_ready_marks(uintptr_t base, uint8_t *match) {
    uint8_t *members[SLOT_COUNT];
    const uint32_t count = u3x_session_members(match, members);
    const bool lobby_known = u3h_mp_code_is(base, LOBBY_RECORD, game_function_start) != 0;
    for (uint32_t i = 0; i < count; i++) {
        take_ready_mark(base, members[i], 0);
        if (!lobby_known) continue;
        const uint8_t *lobby = game_call<const uint8_t *>(base + LOBBY_RECORD, match, members[i]);
        if (lobby && lobby[25]) take_ready_mark(base, members[i], 1);   // two people play on that PC
    }
}

// Asks party members without a player and players without a member to leave. Result: how many were asked.
U3X_FN uint32_t send_strays_away(uintptr_t base) {
    uint8_t *match = image(base, MATCH), *party = image(base, PARTY);
    const bool by_party = at<uint32_t>(base + MENU_MODE) == STARTED_BY_PARTY;
    uint8_t *members[SLOT_COUNT], *player_of[SLOT_COUNT];
    const uint32_t count = u3x_session_members(by_party ? party : match, members);
    uint32_t asked = 0;
    for (uint32_t i = 0; i < count; i++) {
        player_of[i] = u3x_ec_find_np(base, members[i], 0);
        if (by_party && !player_of[i]) asked += ask_to_remove(party, rd<uint32_t>(members[i], SLOT_ID), 0);
    }
    if (!at<uint8_t>(base + NETWORK_RUNS)) return asked;
    for (uint32_t i = 0; i < PLAYER_COUNT; i++) {
        uint8_t *player = player_at(base, i);
        if (rd<int32_t>(player, PLAYER_USER) != 0 || !(rd<uint32_t>(player, PLAYER_ID_WORD) & 0xfff)) continue;
        bool has_member = false;
        for (uint32_t m = 0; m < count; m++) has_member |= player_of[m] == player;
        if (!has_member) asked += ask_to_remove(match, rd<uint32_t>(player, PLAYER_MEMBER_ID), 1);
    }
    return asked;
}

}  // namespace

extern "C" U3X_FN void u3x_ec_enter(uintptr_t base, uint8_t *st) {
    u3x_hs_ec_enter(base);
    field<uint8_t>(st, 0x18) = u3x_v52_not_leader(base) ? 1 : 0;   // only the leader sends the match settings
    const uint8_t *clock = at<const uint8_t *>(base + NETWORK_CLOCK);
    if (clock) field<int32_t>(st, 0x1c) = rd<int32_t>(clock, 0xc);

    take_ready_marks(base, image(base, MATCH));
    if (u3h_mp_code_is(base, DROP_WAITING_STATES, game_function_start)) game_call<void>(base + DROP_WAITING_STATES);
    count_ext(0x3b00, send_strays_away(base));
    count_ext(0x3b04);
    field<int32_t>(u3h_ext(), 0x3b08) = rd<int32_t>(st, 0x1c);
}

// ---- 3. a player whose PC went silent does not stand in the match for ever

namespace {

constexpr uintptr_t NETWORK_STATE = 0x17d5c98, GAME_OBJECT = 0x1b24b80;
enum Connection : uint32_t {   // an entry of the connection table
    CONNECTION_USED = 0x04, CONNECTION_LOST = 0x06, CONNECTION_NAME = 0x07, CONNECTION_ADDRESS = 0x2c,
    CONNECTION_PORT = 0x30, CONNECTION_HANDLE = 0x34, CONNECTION_USES = 0x38, CONNECTION_PACKETS = 0x40,
    CONNECTION_LOOKED_AFTER = 0xe0,
};

// Silence is only judged while nothing else keeps the network busy.
[[gnu::always_inline]] inline bool silence_counts(uintptr_t base) {
    if (at<int32_t>(base + NETWORK_STATE) == 0) return true;
    const uint8_t *game = at<const uint8_t *>(base + GAME_OBJECT);
    return game && game[0x3a04];
}

U3X_FN void check_player(uintptr_t base, uint8_t *player, const uint8_t *main_player) {
    const int32_t connection = rd<int32_t>(player, PLAYER_CONNECTION);
    if (!player[PLAYER_JOINED] || player[PLAYER_GONE] || connection == -1) return;
    const uint32_t id = u3x_net_player_id(player);
    if (!id) return;

    uint8_t *entry = u3x_entry_by_id(base, connection);
    const bool usable = entry && !entry[CONNECTION_LOST];
    if (!usable && main_player && u3x_net_player_id(main_player) == id) {   // the main player went
        player[PLAYER_GONE] = 1;
        field<uint32_t>(player, PLAYER_ID_WORD) = 0;
        ext_eb()[122]++;
        return;
    }
    if (!entry) return;
    const uint8_t *clock = at<const uint8_t *>(base + NETWORK_CLOCK);
    field<int32_t>(entry, CONNECTION_LOOKED_AFTER) = clock ? rd<int32_t>(clock, 0xc) : 0;
    ext_eb()[123]++;
    if (!usable || !silence_counts(base)) return;

    // The question comes before the look at the second screen: on a PC that does not lead, asking uses the answer up.
    uint8_t *match = image(base, MATCH);
    const bool leads = u3x_session_host(match) != 0;
    if (!u3x_fam_silent(base, entry, leads ? 1 : 0) || player[PLAYER_SECOND_SCREEN]) return;
    const uint32_t id_word = rd<uint32_t>(player, PLAYER_ID_WORD);
    if (leads) {
        u3x_session_kick(match, id_word);
        ext_eb()[124]++;
        u3x_hs_monitor_note(2, id_word);
    } else {
        entry[CONNECTION_LOST] = 1;
        ext_eb()[125]++;
        u3x_hs_monitor_note(3, id_word);
    }
}

}  // namespace

extern "C" U3X_FN void u3x_players_check(uintptr_t base) {
    for (uint32_t i = 0; i < PLAYER_COUNT; i++) {
        uint8_t *player = player_at(base, i);
        if (plays_here(base, player)) continue;
        const uint8_t *main_player = at<const uint8_t *>(base + MAIN_PLAYER);
        u3x_fam_gone(base, player, i, main_player);   // may empty the record, so everything is read after it
        check_player(base, player, main_player);
    }
}

// ---- 4. numbered game packets, so that lost ones are noticed and sent again

namespace {

enum Packets : uint32_t {   // the packet object of a connection
    PACKETS_LAST_SENT = 0x08, PACKETS_NEWEST_RECEIVED = 0x0c, PACKETS_REPORTED = 0x18, PACKETS_RECEIVED_THEN = 0x1c,
    PACKETS_TIME = 0xa0, PACKETS_LAST_STAMP = 0xa4, PACKETS_OLDEST = 0x100, PACKETS_NEWEST = 0x108,
};
struct PacketRecord {       // a sent packet that waits for the other side's report
    uint32_t time, number;
    PacketRecord *next;
};
constexpr uint32_t MOST_WAITING = 31;

}  // namespace

extern "C" U3X_FN void u3x_gt_base_write(uintptr_t base, uint8_t *sub, void *b) {
    uint32_t &last_sent = field<uint32_t>(sub, PACKETS_LAST_SENT);
    if (last_sent - rd<uint32_t>(sub, PACKETS_REPORTED) >= MOST_WAITING) {   // the other side is behind: only a report
        u3x_gt_header(sub, b, 0);
        ext_eb()[118]++;
        return;
    }

    const uint32_t number = ++last_sent;
    field<uint32_t>(sub, PACKETS_RECEIVED_THEN + 4 * (number & 31)) = rd<uint32_t>(sub, PACKETS_NEWEST_RECEIVED);
    u3h_gt_stamp(base, sub, PACKETS_LAST_STAMP);
    u3x_gt_header(sub, b, 1);

    PacketRecord *record = table_call<PacketRecord *>(sub, 0);
    if (!record) return;
    record->time = rd<uint32_t>(sub, PACKETS_TIME);
    record->number = number;
    record->next = nullptr;
    PacketRecord *&oldest = field<PacketRecord *>(sub, PACKETS_OLDEST);
    PacketRecord *&newest = field<PacketRecord *>(sub, PACKETS_NEWEST);
    (oldest ? newest->next : oldest) = record;
    newest = record;
    table_call<void>(sub, 2, b, record);   // the game writes what the packet is about
    ext_eb()[101]++;
}

// ---- 5. one connection per other player, shared by party and match

namespace {

constexpr uintptr_t NEXT_CONNECTION_ID = 0x17f31b0, CONNECTIONS = 0x17f31b8;
constexpr uintptr_t BLOCKED_COUNT = 0x17f75b8, BLOCKED_NAMES = 0x17f75bc;
constexpr uintptr_t LOCAL_ADDRESSES = 0x17f7a40, OWN_NAME = 0x17f7f40, ON_LOCAL_NETWORK = 0x17f7f64;
constexpr uintptr_t RESET_PACKETS = 0x6aa150;
constexpr uint32_t CONNECTION_COUNT = 32, CONNECTION_SIZE = 0x220, BLOCKED_MOST = 32;
constexpr uint32_t LOCAL_ADDRESS_COUNT = 32, LOCAL_ADDRESS_SIZE = 0x28;
constexpr uint16_t GAME_PORT = 3233;

[[gnu::always_inline]] inline uint8_t *connection_at(uintptr_t base, uint32_t i) {
    return image(base, CONNECTIONS + CONNECTION_SIZE * i);
}
[[gnu::always_inline]] inline void reset_packets(uintptr_t base, uint8_t *entry) {
    game_call<void>(base + RESET_PACKETS, entry + CONNECTION_PACKETS);
}

U3X_FN bool is_blocked(uintptr_t base, const char *name) {
    const uint32_t listed = at<uint32_t>(base + BLOCKED_COUNT);
    for (uint32_t i = 0; i < listed && i < BLOCKED_MOST; i++)
        if (equal_names(image(base, BLOCKED_NAMES + NAME_SIZE * i), name)) return true;
    return false;
}

// Where a player in the local network is. Who is not in the list gets an empty address until they are found.
U3X_FN void set_local_address(uintptr_t base, uint8_t *entry, const char *name) {
    uint32_t address = 0;
    uint16_t port = 0;
    for (uint32_t i = 0; i < LOCAL_ADDRESS_COUNT; i++) {
        const uint8_t *listed = image(base, LOCAL_ADDRESSES + LOCAL_ADDRESS_SIZE * i);
        if (!equal_names(listed, name)) continue;
        address = rd<uint32_t>(listed, 0x24);
        port = GAME_PORT;
        break;
    }
    field<uint32_t>(entry, CONNECTION_ADDRESS) = address;
    field<uint16_t>(entry, CONNECTION_PORT) = port;
    field<uint32_t>(entry, CONNECTION_HANDLE) = 1;
}

}  // namespace

extern "C" U3X_FN int32_t u3x_cm_get(uintptr_t base, const char *name) {
    if (is_blocked(base, name)) return -1;
    uint8_t *entry = nullptr;
    for (uint32_t i = 0; i < CONNECTION_COUNT; i++) {
        uint8_t *candidate = connection_at(base, i);
        if (!candidate[CONNECTION_USED]) {
            if (!entry) entry = candidate;
        } else if (equal_names(candidate + CONNECTION_NAME, name)) {   // we have a line to this player already
            field<uint32_t>(candidate, CONNECTION_USES)++;
            return rd<int32_t>(candidate, 0);
        }
    }
    if (!entry) return -1;

    const uint32_t id = at<uint32_t>(base + NEXT_CONNECTION_ID)++;
    u3x_cm_reset_entry(entry);   // also sets the lost marks, the port and the handle to 0
    reset_packets(base, entry);
    field<uint32_t>(entry, 0) = id;
    put_bytes(entry + CONNECTION_NAME, name, NAME_SIZE);
    field<uint32_t>(entry, CONNECTION_USES) = 1;
    entry[CONNECTION_USED] = 1;
    ext_eb()[86]++;

    if (!equal_names(image(base, OWN_NAME), name)) {   // nobody needs a line to themselves
        if (at<uint8_t>(base + ON_LOCAL_NETWORK)) set_local_address(base, entry, name);
        else u3h_onb_cm_np(base, entry, name);       // last: it looks for the finished entry in the table
    }
    return static_cast<int32_t>(id);
}

extern "C" U3X_FN int32_t u3x_cm_release(uintptr_t base, int32_t id) {
    for (uint32_t i = 0; i < CONNECTION_COUNT; i++) {
        uint8_t *entry = connection_at(base, i);
        if (!entry[CONNECTION_USED] || rd<int32_t>(entry, 0) != id) continue;
        const bool last_use = rd<int32_t>(entry, CONNECTION_USES) <= 1;
        field<uint32_t>(entry, CONNECTION_USES)--;
        if (last_use) {
            entry[CONNECTION_USED] = 0;
            reset_packets(base, entry);
            if (at<uint8_t>(base + ON_LOCAL_NETWORK)) field<uint32_t>(entry, CONNECTION_HANDLE) = 0;
            else u3h_pl_drop(reinterpret_cast<const char *>(entry + CONNECTION_NAME));
        }
        return 0;
    }
    return -1;
}

// ---- 6. a player comes into the party or match

namespace {

constexpr uintptr_t SECOND_PERSON_HERE = 0x17d7b06, PEOPLE_SETUP = 0x17f2fc0;
constexpr uint32_t MEMBER_DATA_MOST = 0x40;
enum NewMember : uint32_t {   // what the room says about the player
    NEW_NAME = 0x00, NEW_ID = 0x08, NEW_NAT = 0x0c, NEW_DATA_LENGTH = 0x10, NEW_DATA = 0x18, NEW_HAS_DATA = 0x20,
};

U3X_FN uint32_t people_in(uintptr_t base, const uint8_t *session) {
    if (rd<uint64_t>(session, SESSION_ROOM)) return static_cast<uint32_t>(u3x_party_players(session));
    return at<uint8_t>(base + SECOND_PERSON_HERE) || at<int32_t>(base + PEOPLE_SETUP) == 3 ? 2 : 1;
}

U3X_FN void fill_slot(uint8_t *slot, const void *info, int32_t index, int32_t connection) {
    put_bytes(slot, rd<const char *>(info, NEW_NAME), NAME_SIZE);
    field<int32_t>(slot, SLOT_INDEX) = index;
    field<uint32_t>(slot, SLOT_ID) = rd<uint32_t>(info, NEW_ID) & 0xffff;
    field<uint32_t>(slot, SLOT_NAT) = rd<uint32_t>(info, NEW_NAT) & 0xff;
    field<int32_t>(slot, SLOT_CONNECTION) = connection;
    uint32_t length = rd<uint32_t>(info, NEW_HAS_DATA) == 1 ? rd<uint32_t>(info, NEW_DATA_LENGTH) : 0;
    if (length > MEMBER_DATA_MOST) length = MEMBER_DATA_MOST;
    put_bytes(slot + SLOT_DATA, rd<const uint8_t *>(info, NEW_DATA), length);
    field<uint32_t>(slot, SLOT_DATA_LENGTH) = length;
    slot[SLOT_USED] = 1;
}

}  // namespace

extern "C" U3X_FN int32_t u3x_add_member(uintptr_t base, uint8_t *session, const void *info, int you, int host) {
    const char *name = rd<const char *>(info, NEW_NAME);
    uint8_t *slot = nullptr;
    for (uint32_t i = 0; i < SLOT_COUNT; i++) {
        uint8_t *candidate = connection_place(session, i);
        if (!candidate[SLOT_USED]) {
            if (!slot) slot = candidate;
        } else if (equal_names(candidate, name)) {   // already in
            return rd<int32_t>(candidate, SLOT_INDEX);
        }
    }
    if (!slot) return -1;

    const int32_t index = rd<int32_t>(session, SESSION_NEXT_INDEX);
    field<uint32_t>(session, SESSION_NEXT_INDEX)++;
    fill_slot(slot, info, index, u3x_cm_get(base, name));
    const uint32_t id = rd<uint32_t>(slot, SLOT_ID);
    if (you) field<uint32_t>(session, SESSION_OWN_ID) = id;
    if (host) field<uint32_t>(session, SESSION_LEADER_ID) = id;
    ext_eb()[80]++;

    // Everything is in place now; whoever is told looks at the whole session.
    const uint32_t most = rd<uint32_t>(session, SESSION_MOST_PEOPLE);
    if (most && most < people_in(base, session)) ask_to_remove(session, id, 0);   // no place for them after all
    else if (most) table_call<void>(session, 3, slot);
    return index;
}

}  // namespace session_bits

namespace session_bits {

// ---- 9. what boosters give for a kill

namespace {

constexpr uint32_t KILL_WITH_GRENADE = 0x20;                             // flags of a kill
constexpr uint32_t HELPER_SWITCHES = 0x3d78, NO_BOOSTER_REWARDS = 0x10000;   // in the helper's state object
constexpr uintptr_t BOOSTER_VALUE = 0x689d20, BOOSTERS = 0x17c3b78, WEAPON_OBJECT_DEFINITION = 0xd436b0;
constexpr uintptr_t KICKBACK_POINTS = 0x17d79f0, PICKUP_PLACE = 0x1402ac0;
constexpr uint32_t KICKBACK_SIZE = 0x20;
constexpr uint32_t CHARACTER_INVENTORY = 0x520, WEAPON_ID = 0x6ec, DEFINITION_AMMO = 0x58;
constexpr uint32_t HAND_GRENADE = 0x0b8bd6d6, GRENADE_PLACE = 2;

// Weapons with a booster of their own: the first one only for a kill of kind 1, the second one for every kill.
constexpr uint32_t REFILL_WEAPON_KIND_1 = 0x5136f850, REFILL_WEAPON = 0xc92d29c1, REFILL_KILL_KIND = 1;

enum BoosterEffect : uint32_t {
    LINKED_POINTS = 0x8e5e947e, LINKED_GRENADES = 0xfca72e93, LINKED_AMMO = 0x0a1b799a,
    WEAPON_REFILL = 0x966ccd32, STEALTH_GRENADES = 0x43d8284d, STEALTH_LONG_GUN = 0xed737cfb,
};
enum InventoryCall : uint32_t {
    WEAPON_IN_PLACE = 14, LONG_GUN = 15, WEAPON_IN_HAND = 16, ADD_AMMO = 29, GIVE_PICKUP = 30,
};
constexpr uint32_t AMMO_HELD = 115;   // function of a weapon object

U3X_RO const char sid_stealth[] = "net-kill-stealth";

struct KillEntry {   // one kill in the game's score object
    uint8_t kind, unknown1;
    uint16_t killer, victim;
    int8_t killer_team, victim_team;
    uint8_t unknown2[4], weapon, unknown3[0x18], ignored, unknown4[2];
};
static_assert(sizeof(KillEntry) == 0x28 && __builtin_offsetof(KillEntry, weapon) == 0xc &&
              __builtin_offsetof(KillEntry, ignored) == 0x25);
constexpr uint32_t KILL_COUNT = 0xe0, KILLS = 0xe4;
[[gnu::always_inline]] inline const KillEntry *kills_of(const uint8_t *score) {   // the newest one first
    return reinterpret_cast<const KillEntry *>(score + KILLS);
}

[[gnu::always_inline]] inline bool rewards_off(const void *s) {
    return rd<uint32_t>(s, HELPER_SWITCHES) & NO_BOOSTER_REWARDS;
}
[[gnu::always_inline]] inline uint8_t *carried_items(const uint8_t *player) {
    const uint8_t *character = deal_with_object(player + PLAYER_CHARACTER);
    return character ? rd<uint8_t *>(character, CHARACTER_INVENTORY) : nullptr;
}

// What an effect is worth for a player, as the bits of a float; 0.0 = they wear no such booster. The game keeps notes
// in `scratch`, which is 0 before, and gets the same one again with the reward.
U3X_FN uint32_t boost_amount(uintptr_t base, uint32_t effect, const uint8_t *player, uint64_t *scratch) {
    count_ext(0x2d90);
    return u3x_float_call(base + BOOSTER_VALUE, base + BOOSTERS, effect, reinterpret_cast<uintptr_t>(player),
                          reinterpret_cast<uintptr_t>(scratch));
}

// So many times what one pick-up holds, cut to a whole number.
[[gnu::always_inline]] inline int32_t part_of_pickup(int32_t pickup, uint32_t value) {
    return f_to_int(f_mul(f_from_int(pickup), value));
}

U3X_FN void give_ammo(uint8_t *inventory, uint32_t weapon, int32_t amount, uint64_t *scratch) {
    struct { uint32_t weapon; int32_t amount; uint64_t nothing; } order;
    order.weapon = weapon;
    order.amount = amount;
    order.nothing = 0;
    table_call<void>(inventory, ADD_AMMO, static_cast<const void *>(&order), static_cast<void *>(scratch));
    count_ext(0x2d94);
}

U3X_FN void give_grenades(uintptr_t base, uint8_t *inventory, int32_t amount, uint64_t *scratch) {
    alignas(16) uint8_t pickup[0xa0];
    clear_bytes(pickup, sizeof pickup);
    put_bytes(pickup + 0x10, image(base, PICKUP_PLACE), 16);
    put_bytes(pickup + 0x30, image(base, PICKUP_PLACE), 16);
    pickup[0x6c] = 0xff;
    field<uint32_t>(pickup, 0x78) = HAND_GRENADE;
    field<int32_t>(pickup, 0x7c) = amount;
    pickup[0x90] = 0xff;
    table_call<void>(inventory, GIVE_PICKUP, static_cast<const void *>(pickup), uint32_t{0}, uint32_t{0},
                     static_cast<void *>(scratch));
    count_ext(0x2d98);
}

U3X_FN void give_kickback_points(uintptr_t base, uint32_t user, int32_t points) {
    uint32_t &word = at<uint32_t>(base + KICKBACK_POINTS + KICKBACK_SIZE * user);
    const uint32_t sum = word + static_cast<uint32_t>(points);
    word = static_cast<int32_t>(sum) < 0 ? 0 : sum;
    count_ext(0x2d9c);
}

// Ammunition for a weapon that has its own booster.
U3X_FN void reward_refill(uintptr_t base, uint8_t *inventory, const uint8_t *player, uint32_t weapon) {
    uint64_t scratch = 0;
    const int32_t amount = f_to_int(boost_amount(base, WEAPON_REFILL, player, &scratch));
    if (amount > 0) give_ammo(inventory, weapon, amount, &scratch);
}

// Grenades for a stealth kill: into the grenades that the player holds, or as a pick-up when there are none.
U3X_FN void reward_stealth_grenades(uintptr_t base, uint8_t *inventory, const uint8_t *player) {
    uint64_t scratch = 0;
    const int32_t amount = f_to_int(boost_amount(base, STEALTH_GRENADES, player, &scratch));
    if (!amount) return;
    uint8_t *grenades = table_call<uint8_t *>(inventory, WEAPON_IN_PLACE, GRENADE_PLACE);
    if (grenades && table_call<int32_t>(grenades, AMMO_HELD) > 0) {
        give_ammo(inventory, rd<uint32_t>(grenades, WEAPON_ID), amount, &scratch);
    } else {
        give_grenades(base, inventory, amount, &scratch);
    }
}

// The game's data about a weapon that somebody carries; null when there is no weapon.
[[gnu::always_inline]] inline const uint8_t *definition_of(uintptr_t base, const uint8_t *weapon) {
    return weapon ? game_call<const uint8_t *>(base + WEAPON_OBJECT_DEFINITION, weapon) : nullptr;
}

// Pick-ups for the long gun after a stealth kill.
U3X_FN void reward_stealth_long_gun(uintptr_t base, uint8_t *inventory, const uint8_t *player) {
    const uint8_t *gun = table_call<uint8_t *>(inventory, LONG_GUN);
    const uint8_t *definition = definition_of(base, gun);
    if (!definition) return;
    uint64_t scratch = 0;
    const int32_t pickups = f_to_int(boost_amount(base, STEALTH_LONG_GUN, player, &scratch));
    if (!pickups) return;
    const uint32_t amount = static_cast<uint32_t>(pickups) * rd<uint32_t>(definition, DEFINITION_AMMO);
    give_ammo(inventory, rd<uint32_t>(gun, WEAPON_ID), static_cast<int32_t>(amount), &scratch);
}

}  // namespace

// The rewards of the player to whom the killer is linked.
extern "C" U3X_FN void u3x_booster_kill(uintptr_t base, void *s, uint8_t *knp, uint32_t flags, uint32_t w) {
    if (rewards_off(s)) return;
    const uint8_t *linked = u3h_kr_np_by_id(base, rd<uint32_t>(knp, PLAYER_LINKED_TO));
    if (!linked || !plays_here(base, linked)) return;

    if (w == u3h_crc_sid(sid_stealth)) {   // also for a linked player who is dead
        const int32_t points = f_to_int(boost_amount(base, LINKED_POINTS, linked, nullptr));
        give_kickback_points(base, rd<uint32_t>(linked, PLAYER_USER), points);
    }

    uint8_t *inventory = carried_items(linked);
    if (!inventory) return;
    uint64_t scratch = 0;
    if (flags & KILL_WITH_GRENADE) {
        const int32_t amount = f_to_int(boost_amount(base, LINKED_GRENADES, linked, &scratch));
        if (amount) give_grenades(base, inventory, amount, &scratch);
        return;
    }
    const uint8_t *weapon = table_call<uint8_t *>(inventory, WEAPON_IN_HAND);
    const uint8_t *definition = definition_of(base, weapon);
    if (!definition) return;
    const uint32_t value = boost_amount(base, LINKED_AMMO, linked, &scratch);
    if (f_less(0, value)) {
        const int32_t amount = part_of_pickup(rd<int32_t>(definition, DEFINITION_AMMO), value);
        give_ammo(inventory, rd<uint32_t>(weapon, WEAPON_ID), amount, &scratch);
    }
}

// The killer's own rewards that depend on the weapon.
extern "C" U3X_FN void u3x_weapon_boosters(uintptr_t base, void *s, uint8_t *S, uint8_t *knp) {
    if (rewards_off(s)) return;
    uint8_t *inventory = carried_items(knp);
    if (!inventory) return;
    const KillEntry &kill = kills_of(S)[0];
    const uint32_t weapon = u3h_kr_statw(base, kill.weapon);
    if (weapon == REFILL_WEAPON || (weapon == REFILL_WEAPON_KIND_1 && kill.kind == REFILL_KILL_KIND)) {
        reward_refill(base, inventory, knp, weapon);
    } else if (weapon == u3h_crc_sid(sid_stealth)) {
        reward_stealth_grenades(base, inventory, knp);
        reward_stealth_long_gun(base, inventory, knp);
    }
}

// ---- 10. medals by kind of weapon, and ammunition for every third or fifth kill

namespace {

constexpr uint32_t WEAPON_DATA = 0xd415e0, SNIPER_TYPE = 4;
constexpr uint32_t INFO_KILLER = 0x30, INFO_WEAPON = 0x38;
constexpr uint32_t EVENT_WEAPON_A = 0xa828aa55, WEAPON_A = 0x159df996;   // one medal per kill
constexpr uint32_t EVENT_WEAPON_B = 0xcc5567c6, WEAPON_B = 0x33e29a1b;   // counts the kills with this weapon
constexpr uint32_t KILLS_PER_AMMO = 3, KILLS_PER_AMMO_COOP = 5;

U3X_RO const char sid_propane[] = "propane";
U3X_RO const char sid_kill_propane[] = "net-kill-propane";
U3X_RO const char sid_power_kills[] = "net-power-weapon-kills";
U3X_RO const char sid_sniper_kills[] = "net-sniper-kills";
U3X_RO const char sid_sniper_streak[] = "net-sniper-streak";
U3X_RO const char sid_ammo_award[] = "ammo-award";
U3X_RO const char sid_kill_pistol[] = "net-kill-pistol";
U3X_RO const char sid_kill_long_gun[] = "net-kill-longgun";
U3X_RO const char sid_kill_grenade[] = "net-kill-grenade";
U3X_RO const char sid_kill_turret[] = "net-kill-turret";
U3X_RO const char sid_kill_heavy[] = "net-kill-heavy";

enum Category : uint32_t { PISTOL = 0, LONG_GUN_CATEGORY = 1, GRENADE = 2, TURRET = 4, HEAVY = 5, NO_CATEGORY = ~0u };

[[gnu::always_inline]] inline const char *medal_of(uint32_t category) {
    switch (category) {
    case PISTOL: return sid_kill_pistol;
    case LONG_GUN_CATEGORY: return sid_kill_long_gun;
    case GRENADE: return sid_kill_grenade;
    case TURRET: return sid_kill_turret;
    case HEAVY: return sid_kill_heavy;
    default: return nullptr;
    }
}

struct WeaponKind {
    uint32_t category;
    bool power, sniper;
    const uint8_t *tuning;   // may be null
};
U3X_FN void look_up_weapon(uintptr_t base, uint32_t weapon, WeaponKind &kind) {
    const uint8_t *definition = u3x_weapon_definition(base, weapon);
    kind.category = definition ? rd<uint32_t>(definition, 8) : static_cast<uint32_t>(NO_CATEGORY);
    const uint8_t *data = game_call<uint8_t *>(base + WEAPON_DATA, weapon);
    kind.power = data && rd<int32_t>(data, 0x20) != 0;
    kind.tuning = data ? rd<const uint8_t *>(data, 0) : nullptr;
    kind.sniper = kind.tuning && rd<uint32_t>(kind.tuning, 0x17c) == SNIPER_TYPE;
}

struct KillCounts {
    uint32_t with_weapon, in_category, power, sniper, sniper_run;
};
// Goes through the killer's kills and deaths of the match, from the newest to the oldest.
U3X_FN void count_kills(uintptr_t base, const uint8_t *score, uint16_t killer, uint32_t weapon, uint32_t category,
                        KillCounts &counts) {
    counts.with_weapon = counts.in_category = counts.power = counts.sniper = counts.sniper_run = 0;
    const KillEntry *entries = kills_of(score);
    const uint32_t entry_count = rd<uint32_t>(score, KILL_COUNT);
    bool run_goes_on = true;
    for (uint32_t i = 0; i < entry_count; i++) {
        const KillEntry &entry = entries[i];
        if (entry.ignored) continue;
        if (entry.killer != killer || entry.killer_team == entry.victim_team) {
            if (entry.victim == killer) run_goes_on = false;   // the killer died here
            continue;
        }
        const uint32_t used = u3h_kr_statw(base, entry.weapon);
        WeaponKind kind;
        look_up_weapon(base, used, kind);
        counts.with_weapon += used == weapon;
        counts.in_category += kind.category == category;
        counts.power += kind.power;
        counts.sniper += kind.sniper;
        run_goes_on = run_goes_on && kind.sniper;
        counts.sniper_run += run_goes_on;
    }
}

// The "ammo-award" booster: part of a pick-up for the weapon that was used.
U3X_FN void award_ammo(uintptr_t base, const uint8_t *player, uint32_t weapon, const WeaponKind &kind) {
    if (!plays_here(base, player) || !kind.tuning || kind.power) return;
    uint8_t *inventory = carried_items(player);
    if (!inventory) return;
    uint64_t scratch = 0;
    const uint32_t value = boost_amount(base, u3h_crc_sid(sid_ammo_award), player, &scratch);
    if (f_less(0, value)) give_ammo(inventory, weapon, part_of_pickup(rd<int32_t>(kind.tuning, 4), value), &scratch);
}

}  // namespace

extern "C" U3X_FN void u3x_category_medals(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, const uint8_t *info,
                                           int team_mode) {
    const KillEntry &newest = kills_of(S)[0];
    if (newest.killer_team == newest.victim_team) return;

    const uint32_t weapon = rd<uint32_t>(info, INFO_WEAPON);
    WeaponKind kind;
    look_up_weapon(base, weapon, kind);
    KillCounts counts;
    count_kills(base, S, static_cast<uint16_t>(rd<uint32_t>(info, INFO_KILLER)), weapon, kind.category, counts);

    if (weapon == WEAPON_A) u3h_kr_stat(base, s, EVENT_WEAPON_A, 1, knp);
    if (weapon == WEAPON_B) u3h_kr_stat(base, s, EVENT_WEAPON_B, counts.with_weapon, knp);
    if (weapon == u3h_crc_sid(sid_propane)) u3h_kr_stat(base, s, u3h_crc_sid(sid_kill_propane), 1, knp);
    if (kind.power) u3h_kr_stat(base, s, u3h_crc_sid(sid_power_kills), counts.power, knp);
    if (kind.sniper) {
        u3h_kr_stat(base, s, u3h_crc_sid(sid_sniper_kills), counts.sniper, knp);
        u3h_kr_stat(base, s, u3h_crc_sid(sid_sniper_streak), counts.sniper_run, knp);
    }
    if (const char *medal = medal_of(kind.category)) u3h_kr_stat(base, s, u3h_crc_sid(medal), counts.in_category, knp);

    const bool gun = kind.category == PISTOL || kind.category == LONG_GUN_CATEGORY;
    const uint32_t every = team_mode ? KILLS_PER_AMMO_COOP : KILLS_PER_AMMO;
    if (gun && counts.in_category % every == 0 && !rewards_off(s)) award_ammo(base, knp, weapon, kind);
}

// ---- 11. a dead hunter watches the hunter AIs and takes one over

namespace {

constexpr uintptr_t ROUND_STATE = 0x17d1868;
constexpr int32_t ROUND_RUNS = 2;
constexpr uint32_t CLASS_PAGE = 0xd3a938b7, MENU_USER = 0x2694;
constexpr uint32_t BUTTON_RIGHT = 0x20, BUTTON_LEFT = 0x80;

[[gnu::always_inline]] inline bool has_camera(const uint8_t *player) {
    return deal_with_object(player + PLAYER_CAMERA) != nullptr;
}
[[gnu::always_inline]] inline void end_camera(uint8_t *player) {
    if (has_camera(player)) u3x_camera_kill(player);
}

// Left and right step through the AIs, round and round. True = an AI was chosen.
U3X_FN bool step_through_ais(uintptr_t base, uint8_t *player, uint32_t place, uint32_t ai_count) {
    const uint32_t pressed = u3x_pad_pressed(base, rd<int32_t>(player, PLAYER_USER));
    if (pressed & BUTTON_RIGHT) place = place + 1 < ai_count ? place + 1 : 0;
    else if (pressed & BUTTON_LEFT) place = place ? place - 1 : ai_count - 1;
    else return false;
    field<int32_t>(player, PLAYER_CHOSEN_AI) = u3x_hunter_id(base, place);
    count_ext(0x118);
    return true;
}

// Asks the leading PC for the chosen AI's place, once.
U3X_FN void wish_for_ai(uintptr_t base, void *s, uint8_t *player) {
    if (player[PLAYER_WISH_SENT] || u3x_spawner_occupied(base, s, rd<int32_t>(player, PLAYER_CHOSEN_AI))) return;
    player[PLAYER_WISH_SENT] = 1;   // the message tells this too
    u3x_send_spoiler(base, u3x_net_player_id(player));
}

// Nothing to watch: back to the usual waiting.
U3X_FN void stop_watching(uintptr_t base, uint8_t *player, uint8_t *menu) {
    int32_t &chosen = field<int32_t>(player, PLAYER_CHOSEN_AI);
    if (chosen) end_camera(player);
    chosen = 0;
    if (u3x_menu_page(menu) == CLASS_PAGE) {
        u3x_menu_back(base, menu, 0);   // shows the page below, so the menu is closed after it
        u3x_menu_close(base, menu);
    }
}

}  // namespace

extern "C" U3X_FN int u3x_coop_spectate(uintptr_t base, void *s, uint8_t *p, uint8_t *menu) {
    const uint32_t ai_count = u3x_hunter_count(base);
    field<uint32_t>(u3h_ext(), 0x134) = ai_count;
    if (at<int32_t>(base + ROUND_STATE) != ROUND_RUNS || !ai_count) {
        stop_watching(base, p, menu);
        return 0;
    }
    count_ext(0x10c);

    int32_t &chosen = field<int32_t>(p, PLAYER_CHOSEN_AI);
    uint32_t place = chosen ? u3x_hunter_index(base, chosen) : ai_count;
    if (place >= ai_count) {   // nobody chosen yet, or that AI is gone
        place = 0;
        chosen = u3x_hunter_id(base, place);
        end_camera(p);
    }

    bool new_view = false;
    if (u3x_menu_open(menu)) {
        if (u3x_menu_page(menu) == CLASS_PAGE) new_view = step_through_ais(base, p, place, ai_count);
    } else if (p[PLAYER_CLASS_PICKED]) {
        wish_for_ai(base, s, p);
    } else if (menu) {
        u3x_menu_show(base, menu, CLASS_PAGE);
        field<int32_t>(menu, MENU_USER) = rd<int32_t>(p, PLAYER_USER);
        count_ext(0x110);
        new_view = true;
    }

    if (new_view || !has_camera(p)) u3h_cam_fixed(base, s, p, 0);
    field<int32_t>(u3h_ext(), 0x130) = chosen;
    return 1;
}

// ---- 12. a melee hit on a story enemy in co-op

namespace {

constexpr uint32_t EXT_IMAGE_BASE = 0x21b0;
constexpr uintptr_t OPEN_ARGUMENTS = 0x11cc560, READ_NAME = 0x11cc9d0, NAME_KIND = 0x16f0ae0, NAME_STEP = 0x16f0ae8;
constexpr uintptr_t NPC_BUCKET_COUNT = 0x17d15bc, NPC_BUCKETS = 0x17d1580, NETWORK_TIME = 0x17b4ca4;
constexpr uintptr_t WRITE_ATTACKER = 0x55cb20, SEND_KILL = 0x6ae7a0;
constexpr uint32_t READER_POSITION = 0x10, NODE_NAME = 0x10, NODE_NPC = 0x18, NODE_ATTACKERS = 0x68, NODE_DAMAGE = 0x98;
constexpr uint32_t NPC_HEALTH_PART = 0x310, NPC_DEATH_FLAGS = 0x70a;
constexpr uint32_t HEALTH_OF_PART = 15, NPC_IS_DEAD = 117, NPC_TAKE_DAMAGE = 188;
constexpr uint32_t NOTE_COUNT = 3, NO_VALUE = 0x7fcccccc;

struct FightArguments {
    uint32_t player, npc_name, damage, attack_name;
};

[[gnu::always_inline]] inline uint32_t read_name(uintptr_t base, uint8_t *reader, uint32_t position) {
    field<uint32_t>(reader, READER_POSITION) = position;
    return game_call<uint32_t>(base + READ_NAME, static_cast<void *>(reader), at<uint32_t>(base + NAME_KIND),
                               at<uint64_t>(base + NAME_STEP));
}
// The names go through the game's own reader, which reports a wrong script to the game's log.
U3X_FN void read_arguments(uintptr_t base, int32_t argc, uint64_t *argv, void *ctx, FightArguments &fight) {
    alignas(16) uint8_t reader[0x28];
    clear_bytes(reader, sizeof reader);
    game_call<void>(base + OPEN_ARGUMENTS, static_cast<void *>(reader), argc, argv, ctx, int32_t{4});
    fight.player = argc > 0 ? static_cast<uint32_t>(argv[0]) : 0;
    fight.npc_name = read_name(base, reader, 1);
    fight.damage = argc > 2 ? static_cast<uint32_t>(argv[2]) : 0;
    fight.attack_name = read_name(base, reader, 3);
}

U3X_FN uint8_t *owner_character(uintptr_t base, uint32_t player_id) {
    for (uint32_t i = 0; player_id && i < PLAYER_COUNT; i++) {
        const uint8_t *player = player_at(base, i);
        if (u3x_net_player_id(player) == player_id) return deal_with_object(player + PLAYER_CHARACTER);
    }
    return nullptr;
}

[[gnu::always_inline]] inline uint32_t fnv1a(uint32_t value) {   // the hash of the value's four bytes, lowest first
    uint32_t hash = 0x811c9dc5u;
    for (int i = 0; i < 4; i++, value >>= 8) hash = (hash ^ (value & 0xff)) * 0x01000193u;
    return hash;
}

// The game's table entry for a story enemy, or null.
U3X_FN uint8_t *find_npc_node(uintptr_t base, uint32_t name) {
    uint8_t *const *buckets = at<uint8_t *const *>(base + NPC_BUCKETS);
    const int32_t count = at<int32_t>(base + NPC_BUCKET_COUNT);
    if (!buckets || count <= 0) return nullptr;
    const uint32_t bucket_count = static_cast<uint32_t>(count);
    uint8_t *const *mark = buckets + bucket_count;   // the pointer behind the last bucket stands for "the end"
    const uint8_t *end = reinterpret_cast<const uint8_t *>(mark);
    for (uint8_t *node = buckets[fnv1a(name) % bucket_count]; node; node = rd<uint8_t *>(node, 0)) {
        if (node == end || node == *mark) return nullptr;
        if (rd<uint32_t>(node, NODE_NAME) == name) return node;
    }
    return nullptr;
}

// Remembers who did how much damage; the game shares the reward for the kill by it.
[[gnu::always_inline]] inline void remember_hit(uint8_t *node, uint32_t player, uint32_t damage) {
    for (uint32_t k = 0; k < NOTE_COUNT; k++) {
        uint32_t &attacker = field<uint32_t>(node, NODE_ATTACKERS + 4 * k);
        uint32_t &total = field<uint32_t>(node, NODE_DAMAGE + 4 * k);
        if (attacker && attacker != player) continue;
        total = attacker ? total + damage : damage;
        attacker = player;
        return;
    }
}

// Tells the other PCs that this NPC died and by whom.
U3X_FN void announce_kill(uintptr_t base, uint32_t attack_name, uint8_t *character, uint8_t *npc) {
    alignas(16) uint8_t hit[0x90];
    clear_bytes(hit, sizeof hit);
    field<uint32_t>(hit, 0x10) = field<uint32_t>(hit, 0x14) = NO_VALUE;
    field<uint32_t>(hit, 0x4c) = field<uint32_t>(hit, 0x6c) = F_ONE;
    game_call<void>(base + WRITE_ATTACKER, static_cast<void *>(hit), character);
    const int32_t time = at<int32_t>(base + NETWORK_TIME);
    constexpr uint64_t none = 0;
    game_call<void>(base + SEND_KILL, attack_name, character, npc, &time, none, none, none, none, none,
                    static_cast<void *>(hit));
    npc[NPC_DEATH_FLAGS] |= 1;
    ext_ea()[47]++;
}

}  // namespace

extern "C" U3X_FN int64_t u3x_native_npc_fight(int32_t argc, uint64_t *argv, void *ctx) {
    const uintptr_t base = rd<uint64_t>(u3h_ext(), EXT_IMAGE_BASE);
    if (!base || !at<uint8_t>(base + NETWORK_RUNS)) return 0;

    FightArguments fight;
    read_arguments(base, argc, argv, ctx, fight);
    uint8_t *character = owner_character(base, fight.player);
    uint8_t *node = character ? find_npc_node(base, fight.npc_name) : nullptr;
    uint8_t *npc = node ? deal_with_object(node + NODE_NPC) : nullptr;
    if (!npc) return 0;

    const uint8_t *match = image(base, MATCH);
    const bool leads = !rd<uint64_t>(match, SESSION_ROOM) ||
                       rd<uint32_t>(match, SESSION_OWN_ID) == rd<uint32_t>(match, SESSION_LEADER_ID);
    if (leads) remember_hit(node, fight.player, fight.damage);   // first: the game looks at it when the NPC dies

    uint8_t *health_part = rd<uint8_t *>(npc, NPC_HEALTH_PART);
    if (!health_part) return 0;
    // Another PC leads: here the NPC only takes a hit that ends it; smaller ones come from the leading PC.
    if (!leads && static_cast<int64_t>(fight.damage) < table_call<int32_t>(health_part, HEALTH_OF_PART)) return 0;

    const bool was_alive = !table_call<uint8_t>(npc, NPC_IS_DEAD);
    table_call<void>(npc, NPC_TAKE_DAMAGE, fight.damage);
    ext_ea()[46]++;
    const bool killed = was_alive && table_call<uint8_t>(npc, NPC_IS_DEAD);
    if (leads && killed) announce_kill(base, fight.attack_name, character, npc);
    return 0;
}

}  // namespace session_bits

// ===== 3 of 3: chapter 8 =====
// ---- 8. the leader goes into a friend's room and the rest of the party comes along

U3X_FN void tell_our_party(uintptr_t base, uint64_t room) {
    constexpr uint32_t MESSAGE_COME_ALONG = 0x116;
    uint8_t *party = session_bits::image(base, session_bits::PARTY);
    uint8_t *members[session_bits::SLOT_COUNT];
    const uint32_t count = u3x_session_members(party, members);
    const uint32_t own_id = rd<uint32_t>(party, session_bits::SESSION_OWN_ID);
    if (!count || rd<uint32_t>(members[0], session_bits::SLOT_ID) != own_id) return;   // we are not in it ourselves
    for (uint32_t i = 1; i < count; i++) u3h_mq_send(base, members[i], MESSAGE_COME_ALONG, &room, sizeof room);
}

// ===== 2 of 3: chapter 7 =====
// ---- 7. a party on this PC shows up in the local network's list of parties

U3X_FN void answer_query(void *be, uint32_t ip, uint32_t port) {
    constexpr uint32_t BINDINGS = 0x4b8, BINDING_SIZE = 0x9140, BINDING_COUNT = 4, ANSWER_SOCKET = 0x249bc;
    constexpr uint32_t ANSWER_HEAD = 5, ANSWER_ROOM = 0x8e;
    using session_bits::put_high_first;
    uint8_t *service = static_cast<uint8_t *>(be);
    uint8_t answer[ANSWER_HEAD + ANSWER_ROOM * BINDING_COUNT];
    uint32_t rooms = 0;
    for (uint32_t i = 0; i < BINDING_COUNT; i++) {
        uint8_t *binding = service + BINDINGS + BINDING_SIZE * i;
        const uint8_t *server = binding + 8;
        void *session = rd<void *>(binding, 0);
        if (!session || !(u3h_lnb_call(session, 0) & 0xff) || !u3x_lnb_srv_running(server)) continue;
        uint8_t *room = answer + ANSWER_HEAD + ANSWER_ROOM * rooms++;
        session_bits::clear_bytes(room, ANSWER_ROOM);
        put_high_first(room, rd<uint32_t>(server, 0x20), 2);           // the port to join by
        put_high_first(room + 0x02, rd<uint64_t>(server, 0x10), 8);    // the room
        put_high_first(room + 0x0a, u3x_lnb_srv_count(server), 2);     // PCs in it
        put_high_first(room + 0x0c, rd<uint32_t>(server, 0x04), 2);    // the most people
        session_bits::put_bytes(room + 0x0e, service + 8, session_bits::NAME_SIZE);
    }
    answer[0] = 0xc9;
    put_high_first(answer + 1, rooms, 4);
    u3x_sock_sendto(service + ANSWER_SOCKET, answer, ANSWER_HEAD + ANSWER_ROOM * rooms, ip, port);
    ext_eb()[74]++;
}
