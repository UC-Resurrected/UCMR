// G54 part 1: the taunt package wants of a match and the "previous taunt" store.
// Written from spec G54_taunt_kit_packages.md (sections 3, 4.2, 4.3, 6).

extern "C" void u3x_taunt_want(uintptr_t base, uint32_t id);
extern "C" void u3x_taunt_start_record(uintptr_t base, uint8_t *controller);
extern "C" void u3x_match_taunt_wants(uintptr_t base);

namespace g54_part1 {

// image offsets
constexpr uintptr_t PLAYER0_HANDLE = 0x1bb9500;
constexpr uintptr_t PLAYER0_PROCESS = 0x1bb9508;

// ec words of the helper's state block
enum : uint32_t { EC_SWITCHES = 0, EC_SETUP_RUNS = 31, EC_WANTED = 32, EC_LAST_WANTED = 33, EC_NO_NAME = 34,
                  EC_STARTS = 35, EC_LAST_PREVIOUS = 36 };
[[gnu::always_inline]] inline uint32_t *ec() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450); }

// the previous-taunt store: a record with a null controller is free; records are never released
struct Previous {
    uint8_t *controller;
    uint32_t player;
    uint32_t taunt;
};
U3X_BSS static Previous store[8];

// process id of a controller's owner, 0 without owner
[[gnu::always_inline]] inline uint32_t owner_process(const uint8_t *controller) {
    const uint8_t *owner = rd<const uint8_t *>(controller, 0x118);
    return owner ? rd<uint32_t>(owner, 0x7c) : 0;
}

}  // namespace g54_part1

// Remembers, per controller and player, the taunt that is current before a new one starts.
U3X_FN void u3x_taunt_start_record(uintptr_t, uint8_t *controller) {
    using namespace g54_part1;
    if (!controller) return;
    const uint32_t player = owner_process(controller);
    uint32_t *e = ec();

    int same = -1, free_one = -1;
    for (int i = 0; i < 8; i++) {
        if (store[i].controller == controller && store[i].player == player) { same = i; break; }
        if (!store[i].controller && free_one < 0) free_one = i;
    }
    const int pick = same >= 0 ? same : free_one >= 0 ? free_one : static_cast<int>(e[EC_STARTS] & 7);

    const uint32_t previous = rd<uint32_t>(controller, 0x128);
    store[pick].controller = controller;
    store[pick].player = player;
    store[pick].taunt = previous;

    e[EC_STARTS]++;
    e[EC_LAST_PREVIOUS] = previous;
}

// Match setup: wants the local player's current taunt and, for the menu's lobby character, the previous one.
U3X_FN void u3x_match_taunt_wants(uintptr_t base) {
    using namespace g54_part1;
    uint32_t *e = ec();
    e[EC_SETUP_RUNS]++;
    if (e[EC_SWITCHES] & 8) return;

    const uint64_t handle = at<uint64_t>(base + PLAYER0_HANDLE);
    const uint32_t process = at<uint32_t>(base + PLAYER0_PROCESS);
    if (!handle || !process) return;
    const uint8_t *player = at<const uint8_t *>(handle);
    if (!player || rd<uint32_t>(player, 0x7c) != process) return;
    uint8_t *controller = rd<uint8_t *>(player, 0x6e8);
    if (!controller) return;

    // entry 6 of the controller's function table: its current taunt id
    const uintptr_t current_fn = rd<uintptr_t>(rd<const uint8_t *>(controller, 0), 6 * 8);
    u3x_taunt_want(base, game_call<uint32_t, uint8_t *>(current_fn, controller));

    if (rd<uint8_t>(player, 0xcea)) {
        const uint32_t owner = owner_process(controller);
        uint32_t previous = 0;   // nothing recorded: "taunt 0" is wanted
        for (int i = 0; i < 8; i++)
            if (store[i].controller == controller && store[i].player == owner) { previous = store[i].taunt; break; }
        u3x_taunt_want(base, previous);
    }
}
