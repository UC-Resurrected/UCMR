// G44 part B: weapon definitions and the medal for three of each (spec G44_kill_rewards.md, sections 4.17 and 4.21).
// Written from the behaviour description only.

extern "C" {
// C part and other groups (spec 2.4)
uint32_t u3x_net_player_id(const uint8_t *np);
uint32_t u3h_kr_statw(uintptr_t base, uint32_t index);
uint8_t *u3h_kr_prec(uint8_t *S, uint8_t *np);
void u3h_kr_stat(uintptr_t base, void *s, uint32_t id, uint32_t amount, uint8_t *np);
uint32_t u3h_crc_sid(const char *name);

// this part (spec 2.2)
uint8_t *u3x_weapon_definition(uintptr_t base, uint32_t w);
void u3x_three_of_each(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
}

namespace g44b {

// ---- image offsets (spec 3.3 to 3.5)
constexpr uintptr_t SCRIPT_SYMBOL_FN = 0x11f2e30;

// ---- score keeper and kill records
constexpr uintptr_t KILL_COUNT = 0xe0;
constexpr uintptr_t KILL_RECORDS = 0xe4;
constexpr uintptr_t KILL_RECORD_SIZE = 0x28;
constexpr uint8_t KILL_KIND_EXPLOSIVE = 6;
constexpr uintptr_t SETS_REWARDED = 0x4c;

// ---- ids without a known name (spec 3.7)
constexpr uint32_t SYMBOL_WEAPON_DEFINITIONS = 0x61d589d9;

U3X_RO const char name_triple_threat[] = {'n','e','t','-','k','i','l','l','-','t','r','i','p','l','e','-','t','h','r','e','a','t',0};

// ---- small pieces

[[gnu::always_inline]] inline const uint8_t *kill_record(const uint8_t *S, uint32_t i) {
    return S + KILL_RECORDS + KILL_RECORD_SIZE * static_cast<uintptr_t>(i);
}

struct Kill {
    const uint8_t *r;
    uint8_t kind() const { return rd<uint8_t>(r, 0); }
    uint16_t killer() const { return rd<uint16_t>(r, 2); }
    uint16_t victim() const { return rd<uint16_t>(r, 4); }
    bool teams_differ() const { return rd<int8_t>(r, 6) != rd<int8_t>(r, 7); }
    uint8_t weapon_index() const { return rd<uint8_t>(r, 0xc); }
    bool counted() const { return rd<uint8_t>(r, 0x25) == 0; }
};

}  // namespace g44b

// 4.17: the definition of a weapon from the script's weapon table (open addressing, home slot = id modulo slots)
U3X_FN uint8_t *u3x_weapon_definition(uintptr_t base, uint32_t w) {
    const uint8_t *table = game_call<const uint8_t *>(base + g44b::SCRIPT_SYMBOL_FN, g44b::SYMBOL_WEAPON_DEFINITIONS);
    if (!table) return nullptr;
    const uint32_t slots = rd<uint32_t>(table, 0);
    if (!slots || !w) return nullptr;
    const uint32_t *keys = rd<const uint32_t *>(table, 8);
    uint8_t *const *definitions = rd<uint8_t *const *>(table, 0x10);
    uint32_t slot = w % slots;
    for (uint32_t tried = 0; tried < slots; ++tried) {
        if (keys[slot] == w) return definitions[slot];
        if (!keys[slot]) return nullptr;
        if (++slot == slots) slot = 0;
    }
    return nullptr;
}

// 4.21: one stat event when the killer has a new set of three pistol, three explosive and three long gun kills
U3X_FN void u3x_three_of_each(uintptr_t base, void *s, uint8_t *S, uint8_t *knp) {
    using namespace g44b;
    const uint16_t me = static_cast<uint16_t>(u3x_net_player_id(knp));
    uint32_t pistol = 0, explosive = 0, long_gun = 0;
    // the kill count is read again every round: calls inside the loop may change it
    for (uint32_t i = 0; i < rd<uint32_t>(S, KILL_COUNT); ++i) {
        const Kill kill{kill_record(S, i)};
        if (!kill.counted() || kill.killer() != me || kill.victim() == me || !kill.teams_differ()) continue;
        if (kill.kind() == KILL_KIND_EXPLOSIVE) {
            ++explosive;
            continue;
        }
        const uint8_t *definition = u3x_weapon_definition(base, u3h_kr_statw(base, kill.weapon_index()));
        if (!definition) continue;
        const uint32_t category = rd<uint32_t>(definition, 8);
        if (category == 0) ++pistol;
        else if (category == 1) ++long_gun;
    }
    uint32_t sets = pistol / 3;
    if (explosive / 3 < sets) sets = explosive / 3;
    if (long_gun / 3 < sets) sets = long_gun / 3;

    uint8_t *record = u3h_kr_prec(S, knp);
    uint16_t &rewarded = *reinterpret_cast<uint16_t *>(record + SETS_REWARDED);
    if (rewarded < sets) {
        rewarded = static_cast<uint16_t>(sets);
        u3h_kr_stat(base, s, u3h_crc_sid(name_triple_threat), 1, knp);
    }
}
