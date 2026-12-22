// G58 part A: whose emblem a character shows (written from spec G58_emblem_manager.md, sections 2.1, 3, 4.1 to 4.3).

extern "C" uint8_t *u3x_emblem_team_player(uintptr_t b, int32_t team);
extern "C" uint8_t *u3x_emblem_object_player(uintptr_t b, const uint8_t *obj);
extern "C" int u3x_emblem_tag(uintptr_t b, const uint8_t *spawner, uint32_t sid);

namespace g58a {

// the three single ids of spec 3.9
constexpr uint32_t CLASS_LOCAL_PLAYER = 0xa5a63e9bu;
constexpr uint32_t CLASS_NET_CHARACTER = 0xf2c86c22u;

// image offsets (spec 3.1, 3.8)
constexpr uintptr_t NET_MANAGER = 0x17cb060;
constexpr uintptr_t NET_PLAYERS = 0x17cb3f0;      // 10 records of 0x9c0 bytes
constexpr uintptr_t MP_ACTIVE = 0x17d5c61;        // u8
constexpr uintptr_t MEMBER_COUNT = 0x17dd780;     // u32
constexpr uintptr_t MEMBER_IDS = 0x17e2864;       // u32, step 0xa4
constexpr uintptr_t MEMBER_STATE = 0x17e384c;     // s16, step 0x130
constexpr uintptr_t DEFAULT_STATE = 0x1b7f114;    // s16
constexpr uintptr_t TAG_TABLE = 0x1b3efd8;

constexpr uint32_t NET_PLAYER_COUNT = 10;
constexpr uintptr_t NET_PLAYER_SIZE = 0x9c0;

[[gnu::always_inline]] inline uint8_t *net_player(uintptr_t b, uint32_t i) {
    return reinterpret_cast<uint8_t *>(b + NET_PLAYERS + NET_PLAYER_SIZE * i);
}

// in use and not leaving (spec 3.5)
[[gnu::always_inline]] inline bool player_valid(const uint8_t *np) {
    return rd<uint8_t>(np, 0xe1) != 0 && rd<uint8_t>(np, 0x5e4) == 0;
}

// net player id (spec 2.3)
[[gnu::always_inline]] inline uint32_t player_id(const uint8_t *np) {
    uint32_t low = rd<uint32_t>(np, 0x1e4) & 0xfffu;
    if (rd<uint8_t>(np, 0x1ec) != 0 && low != 0) low += 0x800u;
    return low + 0x1000u * rd<uint32_t>(np, 0x1e8);
}

// "this player's emblem represents its team" word: the member record's, or the game's default
[[gnu::always_inline]] inline int16_t team_state_word(uintptr_t b, const uint8_t *np) {
    const uint32_t count = at<uint32_t>(b + MEMBER_COUNT);
    if (count != 0) {
        const uint32_t id = player_id(np);
        for (uint32_t j = 0; j < count; ++j)
            if (at<uint32_t>(b + MEMBER_IDS + 0xa4 * static_cast<uintptr_t>(j)) == id)
                return at<int16_t>(b + MEMBER_STATE + 0x130 * static_cast<uintptr_t>(j));
    }
    return at<int16_t>(b + DEFAULT_STATE);
}

}  // namespace g58a

// The first valid player of the team whose emblem stands for the team, or null.
extern "C" U3X_FN uint8_t *u3x_emblem_team_player(uintptr_t b, int32_t team) {
    using namespace g58a;
    for (uint32_t i = 0; i < NET_PLAYER_COUNT; ++i) {
        uint8_t *np = net_player(b, i);
        if (!player_valid(np) || rd<int32_t>(np, 0x21c) != team) continue;
        if (team_state_word(b, np) == 1) return np;
    }
    return nullptr;
}

// The net player record behind a character object, or null.
extern "C" U3X_FN uint8_t *u3x_emblem_object_player(uintptr_t b, const uint8_t *obj) {
    using namespace g58a;
    if (!obj || at<uint8_t>(b + MP_ACTIVE) == 0) return nullptr;
    const uint32_t cls = rd<uint32_t>(obj, 0x30);
    if (cls == CLASS_LOCAL_PLAYER) {
        const int64_t screen = rd<int32_t>(obj, 0x1c68);
        return at<uint8_t *>(b + NET_MANAGER + 0x370 + static_cast<uintptr_t>(screen * 8));
    }
    if (cls == CLASS_NET_CHARACTER) {
        const uint32_t id = rd<uint32_t>(obj, 0x3f8);
        if (id == 0) return nullptr;
        for (uint32_t i = 0; i < NET_PLAYER_COUNT; ++i) {
            uint8_t *np = net_player(b, i);
            if (player_id(np) == id) return np;
        }
    }
    return nullptr;
}

// 1 when the spawner carries the tag with this id.
extern "C" U3X_FN int u3x_emblem_tag(uintptr_t b, const uint8_t *spawner, uint32_t sid) {
    using namespace g58a;
    const uint8_t *table = reinterpret_cast<const uint8_t *>(b + TAG_TABLE);
    if (rd<uint8_t>(table, 0) == 0 || !spawner) return 0;
    const uint8_t *bucket = table + 8 + 0x10 * static_cast<uintptr_t>(sid % 0x101u);
    for (const uint8_t *e = rd<const uint8_t *>(bucket, 0); e && e != bucket; e = rd<const uint8_t *>(e, 0)) {
        if (rd<uint32_t>(e, 0x10) != sid) continue;
        const uint32_t bit = rd<uint32_t>(e, 0x14);
        return static_cast<int>((rd<uint64_t>(spawner, 0x20 + 8 * static_cast<uintptr_t>(bit >> 6)) >> (bit & 63)) & 1);
    }
    return 0;
}

