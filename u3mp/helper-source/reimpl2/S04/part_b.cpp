// S04 part B: film tab bar update (u3x_k23_update) and the cinema system module config (u3x_cinema_config_push).
// Written from spec S04_film_leftovers.md, part B.

// Functions of other groups (own glue, stays as it is).
extern "C" int u3x_k23_rep(uintptr_t base, uint8_t *pad, uint32_t m);
extern "C" void u3x_k23_action(uintptr_t base, uint32_t id);

namespace s04b {

constexpr uintptr_t CONFIG_TABLE = 0x1809440;    // entries of 0x30 bytes
constexpr uintptr_t CONFIG_COUNT = 0x1809620;
constexpr uintptr_t NAME_CINEMA = 0x145e698;     // "multi-player-cinema", 20 bytes with its NUL
constexpr uintptr_t NAME_SINGLE = 0x14be998;     // "single-player", 14 bytes with its NUL
constexpr uintptr_t SINGLE_MODULES = 0x16fb760;  // PS4's single-player module list
constexpr uint32_t CONFIG_MAX = 10;

// n bytes at a and b equal?
U3X_FN bool same_bytes(const uint8_t *a, const uint8_t *b, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

}  // namespace s04b


extern "C" U3X_FN int u3x_cinema_config_push(uintptr_t base, const uint64_t *r) {
    using namespace s04b;
    const uint8_t *cinema = reinterpret_cast<const uint8_t *>(base + NAME_CINEMA);
    if (r[4] != base + NAME_CINEMA) return 0;

    uint32_t *eb = ext_eb();
    eb[199] += 1;
    const uint32_t n = at<uint32_t>(base + CONFIG_COUNT);
    uint64_t list = base + SINGLE_MODULES;
    uint64_t value = 0;

    // scan: an existing cinema entry ends everything; the last single-player entry gives list and value
    const uint8_t *single = reinterpret_cast<const uint8_t *>(base + NAME_SINGLE);
    for (uint32_t i = 0; i < n && i < CONFIG_MAX; ++i) {
        const uint8_t *e = reinterpret_cast<const uint8_t *>(base + CONFIG_TABLE + 0x30 * i);
        if (same_bytes(e, cinema, 20)) return 0;
        if (same_bytes(e, single, 14)) {
            list = rd<uint64_t>(e, 0x20);
            value = rd<uint64_t>(e, 0x28);
        }
    }

    if (n >= CONFIG_MAX) { eb[198] += 1; return 0; }

    uint8_t *e = reinterpret_cast<uint8_t *>(base + CONFIG_TABLE + 0x30 * static_cast<uintptr_t>(n));
    for (uint32_t i = 0; i < 20; ++i) e[i] = cinema[i];
    for (uint32_t i = 20; i < 32; ++i) e[i] = 0;
    *reinterpret_cast<uint64_t *>(e + 0x20) = list;
    *reinterpret_cast<uint64_t *>(e + 0x28) = value;
    at<uint32_t>(base + CONFIG_COUNT) = n + 1;
    eb[197] += 1;
    return 0;
}
