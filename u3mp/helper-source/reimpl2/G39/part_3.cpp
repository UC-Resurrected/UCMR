// G39 part 3: the multiplayer startup (the per-frame startup tick, the net services).
// Written from spec G39_mp_startup.md, sections 6.1 to 6.6 (facts: section 3).

extern "C" {
// other groups and the C part (spec 2.4)
int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
uint32_t u3h_k01_back_page(void);
int u3h_k43_gate(uintptr_t base, void *s);
void u3x_friend_init(uintptr_t base);
void u3x_lb_init(uintptr_t base, void *s);
void u3h_fi_netinit(uintptr_t base, void *s);

void u3x_startup_tick(uintptr_t base, void *s);
void u3x_netinit_services(uintptr_t base, void *s);
}

namespace g39p3 {

// ---- the helper's state object (spec 3.4)
constexpr uintptr_t S_DIALOG_PHASE = 76;
constexpr uintptr_t S_PHASE = 680, S_ERROR = 684, S_TICKS = 688;
constexpr uintptr_t S_PROBE_MARKER = 1280, S_PROBE_RUN = 1284, S_PROBE_MASK_LOW = 1472, S_PROBE_MASK_HIGH = 1476;
constexpr uintptr_t S_PROBE_ALLOCATOR = 1480, S_OWN_CLOCK = 0x2000, S_SWITCHES_2 = 0x3d78;

enum : uint32_t { PHASE_IDLE = 0, PHASE_NETINIT = 1, PHASE_NET_LEVEL = 2, PHASE_LOBBY = 3, PHASE_ERROR = 4 };
enum : uint32_t { ERR_NO_CONNECTING_PAGE = 1, ERR_NO_NET_MODULE = 2, ERR_NO_POOLS = 3, ERR_NO_LOBBY_PAGE = 4 };

// ---- game data (spec 3.1)
constexpr uintptr_t G_CLOCK_3 = 0x17b4b98, G_CLOCK_7 = 0x17b4c98;
constexpr uintptr_t G_MENU_UI_STATE = 0x17bd080 + 8;
constexpr uintptr_t G_NET_CLOCK = 0x17c3580;
constexpr uintptr_t G_ALLOCATORS = 0x18417b0;

// ---- ids (spec 3.7)
constexpr uint32_t PAGE_LOBBY = 0x53cbb5f2;
constexpr uint32_t PROBE_MARKER = 0x424f5250;

template <typename T> [[gnu::always_inline]] inline T &field(void *s, uintptr_t off) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(s) + off);
}

// 6.4: the two network allocators (table entries 0x14, 0x15) share the first general one that exists
U3X_FN void fill_net_allocators(uintptr_t base, void *s) {
    uintptr_t *table = &at<uintptr_t>(base + G_ALLOCATORS);
    field<uint32_t>(s, S_PROBE_MASK_LOW) = 0;
    field<uint32_t>(s, S_PROBE_MASK_HIGH) = 0;
    field<uint32_t>(s, S_PROBE_MARKER) = PROBE_MARKER;
    field<uint32_t>(s, S_PROBE_RUN) = 1;
    for (uint32_t i = 0; i < 64; i++)
        if (table[i]) field<uint32_t>(s, i < 32 ? S_PROBE_MASK_LOW : S_PROBE_MASK_HIGH) |= 1u << (i & 31);

    // the helper's own order of preference: 9, 5, 7, 0x13
    uint32_t pick = 9;
    if (!table[pick]) pick = 5;
    if (!table[pick]) pick = 7;
    if (!table[pick]) pick = 0x13;
    if (!table[pick]) return;
    if (!table[0x14]) {
        table[0x14] = table[pick];
        field<uint32_t>(s, S_PROBE_ALLOCATOR) = pick;
    }
    if (!table[0x15]) table[0x15] = table[pick];
}

// 6.5: the net clock is engine clock 7, or the helper's own clock started from the local clock
U3X_FN void set_net_clock(uintptr_t base, void *s) {
    if (!(field<uint32_t>(s, S_SWITCHES_2) & 0x80000000u)) {
        at<uintptr_t>(base + G_NET_CLOCK) = base + G_CLOCK_7;
        return;
    }
    uint8_t *own = &field<uint8_t>(s, S_OWN_CLOCK);
    const uint8_t *local = &at<uint8_t>(base + G_CLOCK_3);
    for (int i = 0; i < 0x40; i++) {
        // zero: the time (8 bytes at 0xc), u32 at 0x18, u16 at 0x1c, the four u32 from 0x20
        const bool cleared = (i >= 0xc && i < 0x14) || (i >= 0x18 && i < 0x1e) || (i >= 0x20 && i < 0x30);
        own[i] = cleared ? 0 : local[i];
    }
    at<uintptr_t>(base + G_NET_CLOCK) = reinterpret_cast<uintptr_t>(own);
}

// The main stage of a start: everything that sets network state, in one frame (steps 0, 5, 7, 43, 44 of the bar). The block
// connect-progress calls it when the online work of the Connecting page is done; netinit_step is that block's too.
U3X_FN void netinit_step(uintptr_t base, void *s);

}  // namespace g39p3

// 6.2: one step of the startup per menu frame
extern "C" U3X_FN void u3x_startup_tick(uintptr_t base, void *s) {
    using namespace g39p3;
    const uint32_t phase = field<uint32_t>(s, S_PHASE);
    if (phase == PHASE_IDLE || phase >= PHASE_LOBBY) return;
    const uint32_t ui_state = at<uint32_t>(base + G_MENU_UI_STATE);
    if (ui_state == 7 || ui_state == 8) return;   // the menu is changing pages
    field<uint32_t>(s, S_TICKS) += 1;

    if (phase == PHASE_NETINIT) {
        netinit_step(base, s);
        return;
    }
    // waiting for the "net" level, then the lobby opens over the page the startup goes back to
    if (u3h_k43_gate(base, s)) return;
    field<uint32_t>(s, S_PHASE) = PHASE_LOBBY;
    field<uint32_t>(s, S_DIALOG_PHASE) = 0;
    if (!u3h_show(base, s, u3h_k01_back_page(), 1) || !u3h_show(base, s, PAGE_LOBBY, 0)) {
        field<uint32_t>(s, S_ERROR) = ERR_NO_LOBBY_PAGE;
        field<uint32_t>(s, S_PHASE) = PHASE_ERROR;
    }
}

// 6.6: friends, leaderboards, invites
extern "C" U3X_FN void u3x_netinit_services(uintptr_t base, void *s) {
    u3x_friend_init(base);
    u3x_lb_init(base, s);
    u3h_fi_netinit(base, s);
}
