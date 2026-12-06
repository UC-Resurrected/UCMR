// u2mp PS3 anim groups: the animation tables a CharacterMove / PlayerDeath index points into, checked against the
// PS3 1.10 tables (crossplay-ps3-events.md section 3). Game-free, header-only: the glue hands in the PC's own run-time
// tables (ps3_convert.cpp).
//
// The comparison of both games' data found the 7 x 8 net anim group rows, the slot order and all 13 groups the rows
// name equal on both sides (count, name ids, index of every name id, frame count of every animation). So the index
// mapping is the identity and no table data ships. What stays is a guard: a group whose run-time table on this PC
// does not have the PS3's count and fingerprint (a mod, a changed build) is not proven, and its entries cross as the
// bind pose; received indices are bounds-checked against the PC's own table.
#pragma once
#include "ps3_anim.h"

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace u2mp::ps3_anim {

// Name id of a name: CRC-32, polynomial 0x04c11db7, MSB first, start 0, no final xor (crossplay-ps3-events.md section 3).
constexpr uint32_t name_id(const char *s) {
    uint32_t crc = 0;
    for (; *s; ++s) {
        crc ^= uint32_t(uint8_t(*s)) << 24;
        for (int i = 0; i < 8; ++i) crc = (crc & 0x80000000u) ? (crc << 1) ^ 0x04c11db7u : crc << 1;
    }
    return crc;
}

// FNV-1 32 (F5): start 0x811c9dc5; per byte multiply by 0x01000193, then xor the byte.
constexpr uint32_t kFnvStart = 0x811c9dc5u;
constexpr uint32_t fnv1(uint32_t h, uint8_t byte) { return (h * 0x01000193u) ^ byte; }

// One group of the PS3 tables: name, name id, animation count, fingerprint (F5).
struct GroupConst {
    const char *name;
    uint32_t id, count, fingerprint;
};
inline constexpr GroupConst kPs3Groups[] = {
    {"proto", 0x1003d654, 1548, 0x845e2291},
    {"anim-proto-multiplayer", 0x67adb399, 235, 0xaa125f62},
    {"anim-fight-soldier", 0x0bc84cf5, 405, 0x564c6883},
    {"anim-proto-carry-objects", 0x8850c647, 137, 0xf01ebd57},
    {"anim-proto-shield", 0xefdf02c0, 60, 0x0e9e9ac5},
    {"anim-shield", 0x07c845c3, 111, 0x1b4b1393},
    {"anim-heavy", 0xac7746b3, 69, 0x1a210e91},
    {"anim-soldier", 0x1fdb361a, 846, 0x0110f852},
    {"npc-normal-base", 0xb91c4ea3, 4, 0xddded5a9},
    {"anim-npc-multiplayer", 0x1ccc0dc1, 24, 0x38b2c240},
    {"anim-civilian", 0x8f6d4c13, 184, 0x8501bb90},
    {"anim-civilian-female", 0x28075e1f, 10, 0xab7d0f06},
    {"anim-civilian-child", 0xd22a242d, 0, 0x811c9dc5},
};
constexpr bool group_ids_match() {
    for (const GroupConst &g : kPs3Groups)
        if (name_id(g.name) != g.id) return false;
    return true;
}
static_assert(group_ids_match(), "group name ids");

// The net anim group rows (F2): row 0 players, rows 1..6 object characters; "" = no group. Rows 5 and 6 name a group
// that exists on neither side ("civillian"), which resolves to no group on both.
inline constexpr const char *kNetAnimRows[7][8] = {
    {"proto", "anim-proto-multiplayer", "anim-fight-soldier", "anim-proto-carry-objects", "anim-proto-shield",
     "anim-shield", "anim-heavy", ""},
    {"anim-soldier", "npc-normal-base", "anim-fight-soldier", "anim-npc-multiplayer", "anim-proto-shield", "anim-shield",
     "anim-proto-multiplayer", ""},
    {"anim-soldier", "npc-normal-base", "anim-shield", "anim-npc-multiplayer", "anim-proto-shield", "anim-fight-soldier",
     "", ""},
    {"anim-heavy", "anim-fight-soldier", "anim-npc-multiplayer", "anim-proto-shield", "anim-shield", "", "", ""},
    {"anim-soldier", "npc-normal-base", "anim-civilian", "anim-npc-multiplayer", "", "", "", ""},
    {"anim-civillian-female", "", "", "", "", "", "", ""},
    {"anim-civillian-child", "", "", "", "", "", "", ""},
};
constexpr uint32_t kPlayerRow = 0;
constexpr uint32_t kSlots = 8;

constexpr uint32_t kPlayerBindPose = 0xc45cf708u;   // "bindpose-anim" (F6)
constexpr uint32_t kObjectBindPose = 0x1a1c52d3u;   // "bindpose"
constexpr uint32_t kNpcNormalBase = 0xb91c4ea3u;
constexpr uint32_t kNpcNormalBaseSent = 3;          // R7: only indices 0..2 go to a PS3 (null-base at 3 does not)

// A group's run-time table on this PC: name id per index (rising name id) and the frame count of each entry's clip
// (0: no clip found, not an animation).
struct GroupTable {
    uint32_t id = 0;   // the group's name id
    std::vector<uint32_t> ids;
    std::vector<uint16_t> frames;
    uint32_t fingerprint = kFnvStart;
    const GroupConst *ps3 = nullptr;   // the PS3 group of the same name, nullptr when the PS3 has none
    bool proven = false;               // count and fingerprint equal to the PS3's

    uint32_t count() const { return uint32_t(ids.size()); }
};

// F5: per entry in index order, its name id (4 bytes big endian) then its frame count (2 bytes big endian).
inline uint32_t table_fingerprint(const std::vector<uint32_t> &ids, const std::vector<uint16_t> &frames) {
    uint32_t h = kFnvStart;
    for (size_t i = 0; i < ids.size(); ++i) {
        const uint16_t f = i < frames.size() ? frames[i] : 0;
        const uint8_t b[6] = {uint8_t(ids[i] >> 24), uint8_t(ids[i] >> 16), uint8_t(ids[i] >> 8), uint8_t(ids[i]),
                              uint8_t(f >> 8), uint8_t(f)};
        for (uint8_t x : b) h = fnv1(h, x);
    }
    return h;
}

// R3: the table with its fingerprint and the guard's verdict, computed once per group load.
inline GroupTable make_group(uint32_t id, std::vector<uint32_t> ids, std::vector<uint16_t> frames) {
    GroupTable g;
    g.id = id;
    g.ids = std::move(ids);
    g.frames = std::move(frames);
    g.frames.resize(g.ids.size(), 0);
    g.fingerprint = table_fingerprint(g.ids, g.frames);
    for (const GroupConst &c : kPs3Groups)
        if (c.id == id) g.ps3 = &c;
    g.proven = g.ps3 && g.ps3->count == g.count() && g.ps3->fingerprint == g.fingerprint;
    return g;
}

// An entry of a proven group that may go to a PS3 (R1, R7): in range, a clip, npc-normal-base only 0..2.
inline bool sendable(const GroupTable &g, uint32_t index) {
    return g.proven && index < g.count() && g.frames[index] != 0 && (g.id != kNpcNormalBase || index < kNpcNormalBaseSent);
}

// Tables over the PC's own groups (identity, R1): an entry crosses unchanged when its group is proven; its phase
// width comes from the PC's frame count (R2). The source says which group a character form's code names.
struct GroupTables : Tables {
    // The group behind group code `code` (0..6: the slot of the form's net anim row; 7: art group `group`) of the
    // player or object form; nullptr when not known or not resident.
    virtual const GroupTable *group(bool player, uint32_t code, uint32_t group) const = 0;

    bool to_ps3(bool player, const Entry &pc, Entry &ps3, uint32_t &frames) const override {
        const GroupTable *g = group(player, pc.code, pc.group);
        if (!g || !sendable(*g, pc.index)) return false;
        ps3 = pc;
        frames = g->frames[pc.index];
        return true;
    }
    // R4: slot without a group, a group not proven, or an index past the table: the frame count is not known.
    bool from_ps3(bool player, const Entry &ps3, uint32_t &frames, Entry &pc, bool &on_pc) const override {
        const GroupTable *g = group(player, ps3.code, ps3.group);
        if (!g || !g->proven || ps3.index >= g->count() || !g->frames[ps3.index]) return false;
        frames = g->frames[ps3.index];
        pc = ps3;
        on_pc = true;
        return true;
    }
    // The form's bind pose in the lowest slot whose proven group holds it.
    bool ps3_bind_pose(bool player, Entry &ps3, uint32_t &frames) const override {
        const uint32_t want = player ? kPlayerBindPose : kObjectBindPose;
        for (uint32_t code = 0; code < 7; ++code) {
            const GroupTable *g = group(player, code, 0);
            if (!g || !g->proven) continue;
            for (uint32_t i = 0; i < g->count(); ++i)
                if (g->ids[i] == want && sendable(*g, i)) {
                    ps3 = Entry{code, i, 0};
                    frames = g->frames[i];
                    return true;
                }
        }
        return false;
    }
};

// Fixed groups per slot (tests; any source that knows its groups up front).
struct SlotGroups : GroupTables {
    std::array<const GroupTable *, kSlots> player{}, object{};
    const GroupTable *group(bool is_player, uint32_t code, uint32_t) const override {
        return code < 7 ? (is_player ? player : object)[code] : nullptr;
    }
};

}  // namespace u2mp::ps3_anim
