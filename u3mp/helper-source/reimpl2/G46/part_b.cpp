// G46 part B: the group of a kill weapon (spec G46_kill_record.md, 12).

namespace g46b {
constexpr uintptr_t STAT_WEAPONS = 0x13a6170;      // 19 u32: the fixed statistics weapons
constexpr uintptr_t WEAPON_SLOTS = 0x13a66d0;      // u32 entries 1 .. 0x1a: the weapon slots
}  // namespace g46b

// 4.15: 6 for a close-combat / stealth kill kind, 4 for a thrown explosive, else 0; both sets are read from the image
extern "C" U3X_FN int u3x_kr_weapon_group(uintptr_t base, uint32_t weapon) {
    const uint32_t *stat_weapons = reinterpret_cast<const uint32_t *>(base + g46b::STAT_WEAPONS);
    for (uint32_t i = 1; i <= 13; ++i) {
        const bool close_combat = i == 1 || (i >= 6 && i <= 9) || i == 13;
        if (close_combat && stat_weapons[i] == weapon) return 6;
    }
    const uint32_t *slots = reinterpret_cast<const uint32_t *>(base + g46b::WEAPON_SLOTS);
    for (uint32_t j = 20; j <= 23; ++j)
        if (slots[j] == weapon) return 4;
    return 0;
}
