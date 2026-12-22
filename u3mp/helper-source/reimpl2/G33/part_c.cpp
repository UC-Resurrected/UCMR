// G33 part C: the two script natives the PS4 game does not register ("is-camera-underwater?",
// "player-disable-zipline") and the HUD's spotted icon. Written from spec G33_publish_prompts.md (3.1, 3.4, 3.6,
// 3.7, 4.11, 4.12). No float arithmetic: float values are only moved as 32-bit patterns.

// ---- functions of the C part and the shared tools that this part calls
extern "C" uint8_t *u3h_ext(void);                               // the helper's state block
extern "C" uint8_t u3h_spot_flag(uintptr_t base, uint8_t *np);   // non-zero: net player np counts as spotted
extern "C" uint64_t u3x_k26_call(void *game_call_block);         // performs a GameCall block

// ---- this part
extern "C" int64_t u3x_native_underwater(int32_t argc, uint64_t *argv);
extern "C" int64_t u3x_native_disable_zipline(int32_t argc, uint64_t *argv);
extern "C" void u3x_hud_spotted(uintptr_t base);

namespace g33c {

// the helper's state block
constexpr uintptr_t EXT_IMAGE_BASE = 0x21b0;   // u64: image base for the natives (0 before they are linked)
constexpr uintptr_t EXT_NATIVE     = 0x2218;   // u32 n[]: counters of the natives

enum : uint32_t { N_WATER_CALLS = 1, N_WATER_ANSWER };

// game functions
constexpr uintptr_t FN_CAMERA_UNDERWATER = 0x1221430;   // (s32 screen) -> u8

U3X_FN static uint32_t *ext_words(uintptr_t offset)
{
    return reinterpret_cast<uint32_t *>(u3h_ext() + offset);
}

// the script call's first argument as a signed 32-bit number; 0 when there is none
U3X_FN static int32_t first_argument(int32_t argc, const uint64_t *argv)
{
    if (argc <= 0 || !argv) return 0;
    return static_cast<int32_t>(static_cast<uint32_t>(argv[0]));
}

}  // namespace g33c

// "is-camera-underwater?": 1 when the camera of the screen given as first argument is under water
extern "C" U3X_FN int64_t u3x_native_underwater(int32_t argc, uint64_t *argv)
{
    using namespace g33c;
    uint32_t *n = ext_words(EXT_NATIVE);
    n[N_WATER_CALLS] += 1;
    const uintptr_t image = rd<uint64_t>(u3h_ext(), EXT_IMAGE_BASE);
    if (!image) return 0;
    const uint8_t under = game_call<uint8_t, int32_t>(image + FN_CAMERA_UNDERWATER, first_argument(argc, argv));
    n[N_WATER_ANSWER] = under;
    return under ? 1 : 0;
}


