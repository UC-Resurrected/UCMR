// Uncharted 2 and 3, 15 Dec 2026: in multiplayer, aim assist measures its cone around the sight in PS3 screen pixels.
//
// Aim assist weighs each character near the sight by how far it is from the sight on screen, in pixels: the weight
// projects the character and the sight and scales both by the render size the game keeps (a block with the width at +8
// and the height at +0xc, which each of the weight's two projections reads through one lea). The presets give that
// cone in pixels of the screen they were made for. Multiplayer takes PS3's presets (the import, dctools/dcconv.cpp
// aim_settings_convert), made for PS3 multiplayer's 1280x720; measured in 1080 render lines the cone was two thirds of
// PS3's as an angle, in 2160 lines one third, so aim assist caught and held fewer targets. In net games both
// projections now read a size block of ours instead: 720 lines and the width that keeps the render's shape (width * 720
// / height), so a pixel is the same angle as on PS3 at any resolution. Outside net games (the campaign, with the
// remaster's own presets) the block holds the game's own size and nothing changes. Uncharted 2's runtime installs this
// only for multiplayer (u2mp), where it applies always.
//
// The two projections are found by their bytes (the same in both games), both or none.
// UNCHARTED_AIM_PS3_SCREEN=0 leaves the game alone.
#include "u3fix.h"
#include "u3fix_hook.h"

#include "../../gpu/shim/gow3_netgame.h"

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace u3fix {

namespace {

// after the lea of the size block (lea rax,[rip+block]): the projection starts, then mov ecx,[rax+8]; mov eax,[rax+0xc]
// and the conversion of the width
constexpr unsigned char kFirst[] = {0xc4, 0xe3, 0x79, 0x04, 0xc7, 0xff, 0xc5, 0xf8, 0x53, 0xd0, 0xc5, 0xf8, 0x59,
                                    0xc2, 0x8b, 0x48, 0x08, 0x8b, 0x40, 0x0c, 0xc4, 0xe1, 0xfa, 0x2a, 0xf1};
constexpr unsigned char kSecond[] = {0xc4, 0xe3, 0x79, 0x04, 0xc1, 0xff, 0xc5, 0xf8, 0x53, 0xe0, 0xc5, 0xf8, 0x59,
                                     0xc4, 0x8b, 0x48, 0x08, 0x8b, 0x40, 0x0c, 0xc4, 0xe1, 0xfa, 0x2a, 0xd9};
constexpr unsigned char kLea[] = {0x48, 0x8d, 0x05};   // lea rax,[rip+disp32]
constexpr unsigned kLeaLength = 7;
constexpr double kPs3Lines = 720.0;

// the size the weight measures with, laid out as the game's block (width at +8, height at +0xc)
struct alignas(16) MeasureSize {
    int32_t unused[2];
    std::atomic<int32_t> width, height;
};
static_assert(sizeof(std::atomic<int32_t>) == 4 && offsetof(MeasureSize, width) == 8 && offsetof(MeasureSize, height) == 12);

MeasureSize g_measure;
const unsigned char *g_game = nullptr;   // the game's size block
bool g_always = false;                   // Uncharted 2 multiplayer: every game is a net game

__attribute__((sysv_abi)) void measure_size() {
    int32_t width, height;
    std::memcpy(&width, g_game + 8, 4);
    std::memcpy(&height, g_game + 12, 4);
    if ((g_always || Gow3NetGame::Active()) && width > 0 && height > 0) {
        width = static_cast<int32_t>(std::lround(width * kPs3Lines / height));
        height = static_cast<int32_t>(kPs3Lines);
    }
    g_measure.width.store(width, std::memory_order_relaxed);
    g_measure.height.store(height, std::memory_order_relaxed);
}

}  // namespace

bool install_aim_screen(unsigned char *image, uint64_t size, const char *game, bool always) {
    const uint64_t first = find_unique(image, size, kFirst, sizeof kFirst);
    const uint64_t second = find_unique(image, size, kSecond, sizeof kSecond);
    if (first == kNotFound || second == kNotFound) return false;
    if (first < kLeaLength || second < kLeaLength || std::memcmp(image + first - kLeaLength, kLea, sizeof kLea) ||
        std::memcmp(image + second - kLeaLength, kLea, sizeof kLea)) {
        std::printf("%s: aim assist screen: the game's bytes differ from the expected ones, left alone\n", game);
        std::fflush(stdout);
        return false;
    }
    int32_t to_first, to_second;
    std::memcpy(&to_first, image + first - 4, 4);
    std::memcpy(&to_second, image + second - 4, 4);
    const uint64_t block = first + static_cast<int64_t>(to_first);   // the lea ends where the pattern starts
    if (second + static_cast<int64_t>(to_second) != block || block + 16 > size) {
        std::printf("%s: aim assist screen: the two projections read different blocks, left alone\n", game);
        std::fflush(stdout);
        return false;
    }
    const char *off = std::getenv("UNCHARTED_AIM_PS3_SCREEN");
    if (off && std::strcmp(off, "0") == 0) {
        std::printf("%s: UNCHARTED_AIM_PS3_SCREEN=0: aim assist measures in render pixels\n", game);
        std::fflush(stdout);
        return false;
    }
    g_game = image + block;
    g_always = always;
    // the lea's replacement, run after the handler: mov rax,&g_measure
    unsigned char tail[10] = {0x48, 0xb8};
    const uint64_t measure = reinterpret_cast<uint64_t>(&g_measure);
    std::memcpy(tail + 2, &measure, 8);
    const uint64_t sites[2] = {first - kLeaLength, second - kLeaLength};
    const unsigned char *stubs[2];
    for (int i = 0; i < 2; i++) {
        stubs[i] = call_stub(image, size, {}, reinterpret_cast<uint64_t>(&measure_size), tail, sizeof tail, sites[i] + kLeaLength);
        if (!stubs[i]) return false;
    }
    for (int i = 0; i < 2; i++)
        if (!jump_to(image, sites[i], kLeaLength, stubs[i])) return false;
    std::printf("%s: aim assist measures its cone in PS3 screen pixels (720 lines)%s (%#llx, %#llx)\n", game,
                always ? "" : " in net games", static_cast<unsigned long long>(sites[0]),
                static_cast<unsigned long long>(sites[1]));
    std::fflush(stdout);
    return true;
}

}  // namespace u3fix
