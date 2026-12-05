// u2mp: bullets stop at cover again.
//
// A bullet (and a shotgun pellet, bolt or grenade) finds what it hits with a collision probe that tests only the
// collision layers in a mask: layers 1 to 9 (0x3fe; 0x3fc while the bullet is close to the shooter). In the PS4 levels
// a good part of the walls and cover is on layers 12, 13 and 15, which that mask leaves out, so the bullet flew on
// through them and hit the player behind, while the decal ray cast (which tests the drawn mesh) still left a mark on
// the wall. On the PS3 the same walls stopped bullets. The masks here add layers 12, 13 and 15; layer 0 (the shooter's
// own body) and layer 14 (water) stay out, as before.
//
// Found with GOW3_BULLET_PEEK=2 (bulletprobe.cpp): with every layer allowed, the shots that went through cover stop on
// layer 15 (filter 0xf / 0x800000f) and 13 (0xd) walls.
#include <cstdint>
#include <cstring>

#include "u2mp_internal.h"

namespace u2mp {
namespace {

constexpr uint32_t kExtraLayers = (1u << 12) | (1u << 13) | (1u << 15);

struct Site {
    uint64_t offset;               // the instruction
    unsigned char bytes[7];        // what it must be
    unsigned length;
    unsigned immediate;            // where its 32-bit mask starts
    const char *what;
};

// Each instruction loads or applies the bullet's layer mask.
constexpr Site kSites[] = {
    {0xaf91b8, {0xb8, 0xfe, 0x03, 0x00, 0x00}, 5, 1, "bullet probe"},                          // mov eax, 0x3fe
    {0xaf91dd, {0x41, 0x81, 0xe4, 0xfc, 0x03, 0x00, 0x00}, 7, 3, "bullet probe near the shooter"},   // and r12d, 0x3fc
    {0xaf8ab6, {0xb8, 0xfe, 0x03, 0x00, 0x00}, 5, 1, "bullet first probe"},                    // mov eax, 0x3fe
    {0xaf8ad9, {0x81, 0xe2, 0xfc, 0x03, 0x00, 0x00}, 6, 2, "bullet first probe near the shooter"},   // and edx, 0x3fc
    {0xad4260, {0xba, 0xfe, 0x03, 0x00, 0x00}, 5, 1, "pellet probe"},                          // mov edx, 0x3fe
    {0xad82e4, {0xc7, 0x45, 0xb0, 0xfe, 0x03, 0x00, 0x00}, 7, 3, "pellet first probe"},         // mov [rbp-0x50], 0x3fe
    {0xaf4ff3, {0xc7, 0x45, 0x80, 0xfe, 0x03, 0x00, 0x00}, 7, 3, "projectile probe"},           // mov [rbp-0x80], 0x3fe
};

}  // namespace

void install_bulletcover(int &installed) {
    if (!image.base) return;
    for (const Site &s : kSites)
        if (!image.executable(s.offset, s.length) || !image.matches(s.offset, s.bytes, s.length)) {
            log("bullet cover: %s at 0x%llx differs, layer masks left alone", s.what, (unsigned long long)s.offset);
            return;
        }
    for (const Site &s : kSites) {
        uint32_t mask;
        std::memcpy(&mask, image.base + s.offset + s.immediate, 4);
        mask |= kExtraLayers;
        std::memcpy(image.base + s.offset + s.immediate, &mask, 4);
    }
    log("bullet cover: bullets, pellets and projectiles also hit collision layers 12, 13 and 15 (%zu sites)",
        sizeof kSites / sizeof kSites[0]);
    installed += 1;
}

}  // namespace u2mp
