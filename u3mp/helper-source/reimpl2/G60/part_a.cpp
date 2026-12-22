// G60 part A: the per-frame entry of the round screen and the callee check.
// Written from spec G60_round_screen.md (section 5).

// ---- functions of other groups / the C part (prototypes as the spec gives them)
extern "C" void u3h_ol01_tick(uintptr_t base);
extern "C" void u3h_rc_auto_tick(uintptr_t base);
extern "C" void u3x_r19_tick(uintptr_t base, void *s, uint8_t *obj, int scr);
extern "C" void u3x_r19_draw(uintptr_t base, void *s, uint8_t *obj, int scr);

namespace g60a {

// image offsets (game facts)
constexpr uintptr_t ROUND_OBJ = 0x17dd670;     // round-screen object of screen 0; + 0x74 per screen
constexpr uintptr_t MP_BYTE = 0x17d5c61;

// page of slot 3 (string id)
constexpr uint32_t SLOT3_PAGE = 0xf650325d;

// callee check: our own guard values = first u32 of each function this group calls
struct Callee { uint32_t off, first; };
constexpr uint32_t PROLOGUE = 0xe5894855;      // push rbp; mov rbp, rsp
U3X_RO const Callee callees[] = {
    {0x624500, PROLOGUE}, {0x627520, PROLOGUE}, {0x658050, 0x0d8d4853}, {0x10dda70, PROLOGUE},
    {0x796640, PROLOGUE}, {0x1197380, PROLOGUE}, {0x63c430, PROLOGUE},
};

// private variables (zero at load, never reset)
U3X_BSS uint8_t callee_result;      // 0 unchecked, 1 all as expected, 2 one differs
U3X_BSS uint8_t slot3_page_set[2];  // per screen

}  // namespace g60a

// ---- entry points

extern "C" U3X_FN int u3x_r19_callees(uintptr_t base) {
    using namespace g60a;
    if (callee_result == 0) {
        callee_result = 1;
        for (const Callee &c : callees) {
            if (at<uint32_t>(base + c.off) != c.first) {
                callee_result = 2;
                ext_eb()[189] += 1;
            }
        }
    }
    return callee_result == 1 ? 1 : 0;
}

extern "C" U3X_FN int u3x_r19_frame(uintptr_t base, void *s) {
    using namespace g60a;
    ext_eb()[180] += 1;
    u3h_ol01_tick(base);
    u3h_rc_auto_tick(base);
    if (u3x_r19_callees(base) == 0) return 0;
    if (at<uint8_t>(base + MP_BYTE) == 0) return 0;
    for (int k = 1; k >= 0; k--) {
        uint8_t *obj = reinterpret_cast<uint8_t *>(base + ROUND_OBJ + 0x74 * static_cast<uintptr_t>(k));
        if (slot3_page_set[k] == 0) {
            slot3_page_set[k] = 1;
            if (rd<uint32_t>(obj, 0x60) == 0) {
                *reinterpret_cast<uint32_t *>(obj + 0x60) = SLOT3_PAGE;
                ext_eb()[191] += 1;
            }
        }
        u3x_r19_tick(base, s, obj, k);
        u3x_r19_draw(base, s, obj, k);
    }
    return 0;
}

