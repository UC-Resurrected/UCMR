// G39 part 2: leaving multiplayer (spec G39_mp_startup.md, sections 5.2 to 5.5).

extern "C" {
// other groups and the C part
int u3x_mp_lan_or_online(uintptr_t base);
uint32_t u3h_active_page(uintptr_t base);
void u3x_emblem_shutdown(uintptr_t base);
void u3x_lan_shutdown(uintptr_t base);
void u3x_friend_shutdown(uintptr_t base, void *s);
void u3x_lobby_scene_shutdown(uintptr_t base);
// this part
void u3x_net_shutdown_parts(uintptr_t base, void *s);
void u3x_net_shutdown_do(uintptr_t base, void *s);
void u3x_net_shutdown_tick(uintptr_t base, void *s);
int u3x_leave_mp_yes(uintptr_t base, void *s);
}

namespace g39_part2 {

// game data (image offsets)
constexpr uintptr_t MATCH_STATE = 0x17d1868;   // u32, 2 = in a match
constexpr uintptr_t LAN_FLAG = 0x17d5c60;
constexpr uintptr_t MP_ACTIVE = 0x17d5c61;
constexpr uintptr_t NET_STATE = 0x1b68810;     // u32, the net state machine's state (0 = not in multiplayer)

// the helper's state object
constexpr uintptr_t S_PHASE = 680;             // startup phase
constexpr uintptr_t S_SWITCHES = 0x20c0;       // bit 8 = NetShutdown switched off
constexpr uintptr_t S_SHUTDOWNS = 0x20c4;      // NetShutdowns run

// the helper's state block: the LOB words

// the front-end pages that lie before NetInit
constexpr uint32_t PAGE_ROOT_TILES = 0xd45dfccau;
constexpr uint32_t PAGE_ROOT_MAIN = 0x37656388u;
constexpr uint32_t PAGE_MP_CHOICE = 0x1e66a744u;
constexpr uint32_t PAGE_COOP_CHOICE = 0xb0e67b0eu;

// diagnostics only
U3X_BSS uint32_t leave_yes_calls;
U3X_BSS uint32_t leave_yes_shutdowns;

template <typename T> [[gnu::always_inline]] inline T &field(void *p, uintptr_t off) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(p) + off);
}

// NetShutdown must not run now: switched off, startup under way, or in a match
[[gnu::always_inline]] inline bool shutdown_blocked(uintptr_t base, void *s) {
    if (field<uint32_t>(s, S_SWITCHES) & 0x100u) return true;
    if (field<uint32_t>(s, S_PHASE) == 1) return true;
    if (field<uint32_t>(s, S_PHASE) == 2) return true;
    return at<uint32_t>(base + MATCH_STATE) == 2;
}

}  // namespace g39_part2

// 5.2: the four service shutdowns of NetShutdown
extern "C" U3X_FN void u3x_net_shutdown_parts(uintptr_t base, void *s) {
    u3x_emblem_shutdown(base);
    u3x_lan_shutdown(base);
    u3x_friend_shutdown(base, s);
    u3x_lobby_scene_shutdown(base);
}

// 5.3: the NetShutdown body
extern "C" U3X_FN void u3x_net_shutdown_do(uintptr_t base, void *s) {
    using namespace g39_part2;
    u3x_net_shutdown_parts(base, s);
    at<uint8_t>(base + MP_ACTIVE) = 0;
    at<uint8_t>(base + LAN_FLAG) = 0;
    // mp-campaign-reset: PS3's NetShutdown ends with the net state back at 0, as a fresh start has it (PS4 kept the
    // lobby's 0x13 CHOOSE_HOST_JOIN after Leave Multiplayer)
    at<uint32_t>(base + NET_STATE) = 0;
    field<uint32_t>(s, S_PHASE) = 0;
    field<uint32_t>(s, S_SHUTDOWNS)++;
    u3x_stage_tick(base, s);
}

// 5.4: NetShutdown when a front-end page before NetInit is on screen
extern "C" U3X_FN void u3x_net_shutdown_tick(uintptr_t base, void *s) {
    using namespace g39_part2;
    if (base == 0 || !u3x_mp_lan_or_online(base) || shutdown_blocked(base, s)) return;
    const uint32_t page = u3h_active_page(base);
    if (page != PAGE_ROOT_TILES && page != PAGE_ROOT_MAIN && page != PAGE_MP_CHOICE && page != PAGE_COOP_CHOICE) return;
    u3x_net_shutdown_do(base, s);
}

// 5.5: "Leave Multiplayer?" Yes
extern "C" U3X_FN int u3x_leave_mp_yes(uintptr_t base, void *s) {
    using namespace g39_part2;
    leave_yes_calls++;
    if (!u3x_mp_lan_or_online(base) || shutdown_blocked(base, s)) return 0;
    u3x_net_shutdown_do(base, s);
    leave_yes_shutdowns++;
    return 0;
}
