// u2mp diagnostics (GOW3_BULLET_PEEK=1, 2 to also test every layer, 3 to also clear the exclusion flag, 4 for both): what an instant bullet's collision probe reports.
//
// An instant bullet (ProjectileBulletInstant) kicks one collision probe per step and evaluates it on the next update
// (0xaf8e80, called from the bullet update at 0xafa09e). The evaluation takes the probe's first hit and returns
// 0 (nothing hit), 2 (a game object, e.g. a character), 1 or 3 (the world: 1 when bit 14 of the surface flags of the
// hit is set, 3 otherwise); the update stops the bullet on 3 and lets it go on after an impact on 1. Bullets that
// leave a mark on cover and still hit the enemy behind it show up here: this logs every hit of the probe (fraction
// along the step, surface flags, body, and the body's collision filter word with its layer), the step and the result, so the
// cause can be read off one test. With 2, the layer mask and flags the bullet asked for are logged too.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#include "u2mp_internal.h"

namespace u2mp {
namespace {

constexpr uint64_t kEvaluateCall = 0xafa09e;   // call of the probe evaluation in the bullet update
constexpr uint64_t fEvaluate = 0xaf8e80;       // evaluation: (bullet, pos*, normal*, object**, flags*, out*, out*)
constexpr uint64_t fSurfaceFlags = 0x4f12a0;   // surface flags of a hit: (probe, query, hit)
constexpr uint64_t kProbe = 0x2b0;             // the probe inside the bullet
constexpr uint64_t kResults = 0x308;           // the probe's query results (0x50 each)
constexpr uint64_t kStart = 0x3a0, kStep = 0x3c0;
constexpr uint64_t kFilter = 0x2c;             // collision filter word in a hit body (collidable)
// GOW3_BULLET_PEEK=2 also lets the probe test every layer (the bullet asks for layers 1-9, mask 0x3fe), to show the
// layer of what it skips
// calls of the probe layer set-up: pellet, first probe, KickCollisionProbe, and the fourth bullet probe
constexpr uint64_t kLayersCalls[] = {0xad4277, 0xaf8b5f, 0xaf927f, 0xb01445};
constexpr uint64_t fLayers = 0x4f0ca0;         // (probe, query, layer mask, flags, arg)

using EvaluateFn = int(U2MP_GUEST *)(void *, float *, float *, void **, uint32_t *, void *, void *);
using FlagsFn = uint32_t(U2MP_GUEST *)(void *, uint32_t, uint32_t);
using LayersFn = uint64_t(U2MP_GUEST *)(void *, uint32_t, uint32_t, uint32_t, void *);

unsigned g_lines = 0;

unsigned g_layer_lines = 0;

U2MP_GUEST uint64_t all_layers(void *probe, uint32_t query, uint32_t mask, uint32_t flags, void *arg) {
    if (g_layer_lines < 8) {
        g_layer_lines++;
        log("bullet probe: asked for layer mask 0x%x, flags 0x%x (testing every layer instead)", mask, flags);
    }
    return reinterpret_cast<LayersFn>(image.base + fLayers)(probe, query, 0xffffffffu, flags, arg);
}

// GOW3_BULLET_PEEK=2 also logs, once per distinct value, the collision filter word of every body or triangle the
// bullet's probe is checked against, and whether the bullet's own layer mask (0x3fe) would test it or skip it. The
// game's filter check (0xbfee0: filter object, word a, word b) takes a probe word (bit 31 set: its layer mask in the
// low 16 bits, its exclusion flags in bits 26-30, its group in bits 16-25) and a body or triangle word (the layer in
// the low 4 bits). The bullet's probe word is the one with every layer set (the test above) and exclusion flags 2.
constexpr uint64_t fFilter = 0xbfee0;
// the calls and tail jumps to it from the ray / shape cast checks of single triangles and bodies
constexpr uint64_t kFilterSites[] = {0xc0140, 0xc02bf, 0xc0348, 0xc03bf, 0xc0405, 0xc043a, 0xc0446};
using FilterFn = bool(U2MP_GUEST *)(void *, uint32_t, uint32_t);

std::mutex g_seen_lock;
uint32_t g_seen[96];
unsigned g_nseen = 0;

bool bullet_word(uint32_t w) {
    const uint32_t flags = (w >> 26) & 31;
    return (w >> 31) && (flags == 2 || flags == 0) && (w & 0xfdfd) == 0xfdfd;
}

U2MP_GUEST bool filter_check(void *filter, uint32_t a, uint32_t b) {
    const auto check = reinterpret_cast<FilterFn>(image.base + fFilter);
    const bool result = check(filter, a, b);
    const uint32_t probe = bullet_word(a) ? a : bullet_word(b) ? b : 0;
    if (probe) {
        const uint32_t other = probe == a ? b : a;
        std::lock_guard<std::mutex> hold(g_seen_lock);
        bool seen = false;
        for (unsigned i = 0; i < g_nseen && !seen; i++) seen = g_seen[i] == other;
        if (!seen && g_nseen < sizeof g_seen / sizeof *g_seen) {
            g_seen[g_nseen++] = other;
            const bool own = probe == a ? check(filter, (probe & 0xffff0000u) | 0x3feu, b)
                                        : check(filter, a, (probe & 0xffff0000u) | 0x3feu);
            log("bullet probe: candidate filter 0x%x (layer %u, flags 0x%x, group 0x%x): %s with the bullet's mask 0x3fe",
                other, other & 15, (other >> 26) & 31, (other >> 16) & 0x3ff, own ? "tested" : "SKIPPED");
        }
    }
    return result;
}

// GOW3_BULLET_PEEK=3 logs as 1 and also clears the exclusion flag the bullet probes ask for (0x200, exclusion bit 27
// of the probe word): the probes then no longer skip surfaces whose collision filter carries that bit. A test: if walls
// then stop bullets, that bit is what lets them through.
constexpr uint64_t kExclusionSites[] = {0xad4265, 0xaf8b57, 0xaf9274, 0xb0143d};   // mov ecx, 0x200 before 0x4f0ca0

void clear_exclusion(int &installed) {
    static const unsigned char kMov[] = {0xb9, 0x00, 0x02, 0x00, 0x00};
    for (uint64_t site : kExclusionSites)
        if (!image.executable(site, sizeof kMov) || !image.matches(site, kMov, sizeof kMov)) {
            log("bullet probe: exclusion flag at 0x%llx differs, left alone", (unsigned long long)site);
            return;
        }
    for (uint64_t site : kExclusionSites) image.base[site + 2] = 0;   // mov ecx, 0
    log("bullet probe: bullets no longer skip surfaces with exclusion flag 0x200 (%zu sites, test)",
        sizeof kExclusionSites / sizeof *kExclusionSites);
    installed += 1;
}

// GOW3_BULLET_PEEK=4 also takes over the filter check itself, to log what refuses the bullet's probe once layers and
// exclusion flags no longer can: the rule, as the game applies it to two filter words a and b (bit 31 marks a probe):
//   two probes never collide;
//   a probe and a body or triangle: not when both have the same nonzero group (bits 16-25) or share an exclusion bit
//   (26-30); otherwise when the probe's layer mask (low 16 bits, with bit 0 always on) has the other's layer (low 4);
//   two bodies: not when they have the same nonzero group and one's subsystem (bits 4-9) is the other's
//   "don't collide with" subsystem (bits 10-15); otherwise when the filter's layer table (+0x4c, one 32-bit row per
//   layer) has the pair.
const char *refusal(const unsigned char *filter, uint32_t a, uint32_t b, bool &result) {
    const bool pa = a >> 31, pb = b >> 31;
    const auto group = [](uint32_t w) { return (w >> 16) & 0x3ff; };
    result = false;
    if (pa && pb) return "two probes";
    if (pa || pb) {
        const uint32_t probe = pa ? a : b, other = pa ? b : a;
        if (group(probe) && group(probe) == group(other)) return "same group";
        if ((probe & other) >> 26 & 31) return "shared exclusion bit";
        result = (((probe & 0xfffe) | 1) >> (other & 15)) & 1;
        return result ? nullptr : "layer not in the mask";
    }
    if (group(a) && group(a) == group(b)) {
        const uint32_t sub_a = (a >> 4) & 63, sub_b = (b >> 4) & 63, not_a = (a >> 10) & 63, not_b = (b >> 10) & 63;
        if ((sub_a && sub_a == not_b) || (not_a && not_a == sub_b)) return "same group, excluded subsystem";
    }
    uint32_t row;
    std::memcpy(&row, filter + 0x4c + 4 * (a & 15), 4);
    result = (row >> (b & 15)) & 1;
    return result ? nullptr : "layer table";
}

uint64_t g_refused[128];
unsigned g_nrefused = 0;

U2MP_GUEST bool filter_all(void *filter, uint32_t a, uint32_t b) {
    bool result;
    const char *why = refusal(static_cast<const unsigned char *>(filter), a, b, result);
    const uint32_t probe = bullet_word(a) ? a : bullet_word(b) ? b : 0;
    if (why && probe) {
        const uint32_t other = probe == a ? b : a;
        const uint64_t key = uint64_t(other) << 32 | (probe & 0x03ff0000u);
        std::lock_guard<std::mutex> hold(g_seen_lock);
        bool seen = false;
        for (unsigned i = 0; i < g_nrefused && !seen; i++) seen = g_refused[i] == key;
        if (!seen && g_nrefused < sizeof g_refused / sizeof *g_refused) {
            g_refused[g_nrefused++] = key;
            log("bullet probe: refused filter 0x%x (layer %u, flags 0x%x, group 0x%x) for probe 0x%x (group 0x%x): %s",
                other, other & 15, (other >> 26) & 31, (other >> 16) & 0x3ff, probe, (probe >> 16) & 0x3ff, why);
        }
    }
    return result;
}

template <typename T> T rd(const unsigned char *p, uint64_t offset) {
    T v;
    std::memcpy(&v, p + offset, sizeof v);
    return v;
}

U2MP_GUEST int evaluate(void *bullet, float *pos, float *normal, void **object, uint32_t *flags, void *a, void *b) {
    const auto *self = static_cast<const unsigned char *>(bullet);
    char hits[1024];
    size_t n = 0;
    hits[0] = 0;
    uint32_t count = 0;
    if (const auto *results = rd<const unsigned char *>(self, kResults); results && g_lines < 400) {
        count = rd<uint32_t>(results, 0x3c);
        const auto *list = rd<const unsigned char *>(results, 0x30);
        const auto flags_of = reinterpret_cast<FlagsFn>(image.base + fSurfaceFlags);
        for (uint32_t i = 0; list && i < count && i < 8 && n + 80 < sizeof hits; i++) {
            const unsigned char *hit = list + 0x50ull * i;
            const uint32_t f = flags_of(const_cast<unsigned char *>(self) + kProbe, 0, i);
            // the collision filter word of the hit body (its broad-phase handle, +0x2c of the collidable): the low five
            // bits are its collision layer, the one the probe's layer mask tests
            const auto *body = rd<const unsigned char *>(hit, 0x48);
            const uint32_t filter = body ? rd<uint32_t>(body, kFilter) : 0;
            n += size_t(std::snprintf(hits + n, sizeof hits - n, " [%.4f flags 0x%x body %p filter 0x%x layer %u]",
                                      rd<float>(hit, 0x10), f, static_cast<const void *>(body), filter, filter & 31));
        }
    }
    const float *s = reinterpret_cast<const float *>(self + kStart), *d = reinterpret_cast<const float *>(self + kStep);
    const float s0[3] = {s[0], s[1], s[2]}, d0[3] = {d[0], d[1], d[2]};
    const int result = reinterpret_cast<EvaluateFn>(image.base + fEvaluate)(bullet, pos, normal, object, flags, a, b);
    if ((result != 0 || count != 0) && g_lines < 400) {
        g_lines++;
        log("bullet probe: %p from %.2f,%.2f,%.2f step %.2f,%.2f,%.2f: %u hit(s)%s -> result %d at %.2f,%.2f,%.2f "
            "flags 0x%x object %p",
            bullet, s0[0], s0[1], s0[2], d0[0], d0[1], d0[2], count, hits, result, pos[0], pos[1], pos[2], *flags,
            *object);
    }
    return result;
}

}  // namespace

void install_bulletprobe(int &installed) {
    const char *env = std::getenv("GOW3_BULLET_PEEK");
    // 4: both 2 and 3 (every layer and no exclusion flag): whatever the bullet's line crosses in the collision world
    const int mode = env && env[0] >= '1' && env[0] <= '4' && !env[1] ? env[0] - '0' : 0;
    if (!image.base || !mode) return;
    if (retarget_call(kEvaluateCall, fEvaluate, reinterpret_cast<void *>(&evaluate), "bullet probe log")) installed += 1;
    if (mode == 3 || mode == 4) clear_exclusion(installed);
    if (mode != 2 && mode != 4) return;
    for (uint64_t site : kLayersCalls)
        if (retarget_call(site, fLayers, reinterpret_cast<void *>(&all_layers), "bullet probe: every layer")) installed += 1;
    if (mode == 4) {
        // the start of the check: two instructions, 5 bytes (mov esi to ecx; shr ecx, 31)
        static const unsigned char kStart[] = {0x89, 0xf1, 0xc1, 0xe9, 0x1f};
        if (image.matches(fFilter, kStart, sizeof kStart) &&
            replace_function(fFilter, sizeof kStart, reinterpret_cast<void *>(&filter_all), "bullet probe: filter rule"))
            installed += 1;
        return;
    }
    for (uint64_t site : kFilterSites)
        if (retarget_call(site, fFilter, reinterpret_cast<void *>(&filter_check), "bullet probe: filter check")) installed += 1;
}

}  // namespace u2mp
