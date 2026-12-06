// u2mp PS3 conversion: the net events whose PS3 1.10 form differs from the PC form, converted per peer.
//
// Behaviour: u2mp/docs/spec/crossplay-ps3-events.md (research SPEC-events R1..R16, SPEC-anim R1..R11, SPEC-match-start
// R2 / R3 / R6 / R7). The rules are game-free (ps3_events.h, ps3_anim.h); this file wraps the events' Read / Write /
// Apply vtable slots and calls them only while u2mp::ps3_form::active says the game packs or unpacks for a PS3 peer
// (gamenet.cpp sets it). With the flag clear every wrapper only calls the game's own slot, so PC <-> PC bytes and game
// state stay as they were. The one change for all peers: type 43's Read takes its u32 again (SPEC-events R8, F16),
// which matches what every Write already sends.
// Types 8 and 9 are converted in events.cpp (their PC words are appended there); type 69's host kick is remaining.cpp B7.
#include "bitstream.h"
#include "ps3_anim.h"
#include "ps3_anim_groups.h"
#include "ps3_events.h"
#include "ps3_form.h"
#include "u2mp_internal.h"
#include "unlocks.h"

#include <atomic>
#include <cstring>

namespace u2mp {
namespace {

using Serialize = void(U2MP_GUEST *)(void *, BitStream *);
using Apply = void(U2MP_GUEST *)(void *, void *);
using ps3_events::Bits;

template <typename T> T load(const void *p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t *>(p) + off, sizeof v);
    return v;
}
template <typename T> void store(void *p, size_t off, T v) { std::memcpy(static_cast<uint8_t *>(p) + off, &v, sizeof v); }

// Image facts (PS4 1.02). Event payloads start at +0xc; PS4 offsets of the fields used here: SPEC-events F12 (7, 64),
// T16 (16 +0x68, 17 +0x6c inferred), SPEC-match-start F1 (2 +0xc); 24 / 25 +0x48 and 43 +0xc follow F4 (inferred).
constexpr uint64_t kVtablesFrom = 0x103e000, kVtablesTo = 0x1043000;
constexpr uint64_t kLookupPointer = 0xa15e70;
constexpr uint32_t kNetGamesId = 0x3b9a067d;
constexpr size_t kLoadLevelIndex = 0x0c;
constexpr size_t kKillTrailer16 = 0x68, kKillTrailer17 = 0x6c;
constexpr size_t kPickupSpawner = 0x48;
constexpr size_t kOwnershipWord = 0x0c;
constexpr size_t kBulletAnimIndex = 0x48, kDeathAnimIndex = 0x38;   // the group slot sits 4 bytes before
constexpr size_t kMoveBlob = 0x10, kMoveBlobBits = 0xbc;            // type 12: blob memory, its bit count

struct GameSlots {
    Serialize read = nullptr, write = nullptr;
    Apply apply = nullptr;
};
GameSlots g_game[80];

bool g_pc_anim_form = false;   // netanim's 10-bit phases are in place

// ---- the anim groups: identity over the PC's own tables, guarded (SPEC-anim-tables R1..R7) ---------------------------

// The game's net anim group resolver: (row, slot) -> the resident art group, NULL when none (SPEC-anim-tables F3, the
// PS4 address in its section 5; row and slot are its two arguments).
constexpr uint64_t kGroupOfSlot = 0x66b070;
using GroupOfSlot = void *(U2MP_GUEST *)(uint32_t row, uint32_t slot);

void *group_of_slot(uint32_t row, uint32_t slot) {
    static const bool usable = !is_ret_stub(kGroupOfSlot) && image.executable(kGroupOfSlot, 16);
    return usable ? reinterpret_cast<GroupOfSlot>(image.base + kGroupOfSlot)(row, slot) : nullptr;
}

// Player row 0: one table per slot, read again when the slot's group or its count changes (a group load).
struct RuntimeGroups : ps3_anim::GroupTables {
    struct Slot {
        const void *group = nullptr;
        int32_t count = -1;
        ps3_anim::GroupTable table;
        bool logged = false;
    };
    mutable Slot slots[7];

    const ps3_anim::GroupTable *group(bool player, uint32_t code, uint32_t) const override {
        if (!player || code >= 7) return nullptr;   // object rows: the character's row is not known here
        Slot &s = slots[code];
        const void *g = group_of_slot(ps3_anim::kPlayerRow, code);
        if (!g) return nullptr;
        const int32_t count = netanim_group_count(g);
        if (g != s.group || count != s.count) {
            std::vector<uint32_t> ids;
            std::vector<uint16_t> frames;
            s.group = g, s.count = count, s.logged = false;
            netanim_group_table(g, ids, frames);
            s.table = ps3_anim::make_group(ps3_anim::name_id(ps3_anim::kNetAnimRows[0][code]), std::move(ids),
                                           std::move(frames));
        }
        if (!s.logged) {
            s.logged = true;
            const ps3_anim::GroupTable &t = s.table;
            if (t.proven)
                log("ps3 anim: group %s (slot %u): %u anims, fingerprint %08x, same as the PS3", slot_name(code), code,
                    t.count(), t.fingerprint);
            else
                log("ps3 anim: group %s (slot %u): %u anims, fingerprint %08x, PS3 %u / %08x: not proven, its anims "
                    "cross as the bind pose",
                    slot_name(code), code, t.count(), t.fingerprint, t.ps3 ? t.ps3->count : 0,
                    t.ps3 ? t.ps3->fingerprint : 0);
        }
        return &s.table;
    }
    static const char *slot_name(uint32_t code) { return ps3_anim::kNetAnimRows[0][code]; }
};
const RuntimeGroups g_anim;

// SPEC-anim-tables O-1: the run-time counts of proto and npc-normal-base (1548 / 4 = animations only), once.
void log_table_counts() {
    static bool done = false;
    if (done) return;
    done = true;
    const void *proto = group_of_slot(0, 0), *npc = group_of_slot(1, 1);
    log("ps3 anim: run-time table counts: proto %d, npc-normal-base %d (PS3 data: 1548 / 4 animations; -1 = not "
        "resident)",
        proto ? netanim_group_count(proto) : -1, npc ? netanim_group_count(npc) : -1);
}

std::atomic<bool> g_load_level_refused{false};
std::atomic<int32_t> g_load_level_index{0};

// Once-per-type log marks (the net frame's thread only).
enum : uint8_t { kWrote = 1, kRead = 2, kWriteFail = 4, kReadFail = 8, kUnproven = 16, kUnknown = 32 };
uint8_t g_seen[80];
bool first(int type, uint8_t mark) {
    if (g_seen[type] & mark) return false;
    g_seen[type] |= mark;
    return true;
}
void note(int type, bool write, bool ok) {
    if (ok && first(type, write ? kWrote : kRead))
        log("ps3 events: type %d %s in the PS3 form", type, write ? "written" : "read");
    else if (!ok && first(type, write ? kWriteFail : kReadFail))
        log("ps3 events: type %d %s: payload does not fit the stream, left as it is", type, write ? "write" : "read");
}

// ---- index maps (types 18, 45) ---------------------------------------------------------------------------------------

struct Maps {
    ps3_events::SkinMaps skins;
    ps3_events::BoosterMaps boosters;
};

// Built from the live tables at each use (types 18 and 45 cross a few times per match).
Maps current_maps() {
    Maps m;
    IndexTableIds ids;
    unlocks_index_tables(ids);
    m.skins.build({ids.skin_pc, ids.side_pc}, {ids.skin_ps3, ids.side_ps3});
    m.boosters.build({ids.booster_pc, {}}, {ids.booster_ps3, {}});
    static size_t logged[4] = {~size_t(0)};
    const size_t now[4] = {ids.skin_pc.size(), ids.skin_ps3.size(), ids.booster_pc.size(), ids.booster_ps3.size()};
    if (std::memcmp(logged, now, sizeof now) != 0) {
        std::memcpy(logged, now, sizeof now);
        int pc_only = 0;
        for (int32_t v : m.skins.pc_to_ps3) pc_only += v < 0 ? 1 : 0;
        log("ps3 events: skin map %zu PC / %zu PS3 records (%d PC-only, sent as the side's default); boosters %zu PC / "
            "%zu PS3 (%s)",
            now[0], now[1], pc_only, now[2], now[3],
            m.boosters.identity() ? "same order" : now[3] ? "by id, unknown -> none" : "no PS3 table: all none");
    }
    return m;
}

// ---- 2 LoadLevel: an index this PC has no record for is not applied (SPEC-match-start R2) ---------------------------

int32_t net_game_records() {
    const auto lookup = reinterpret_cast<const uint8_t *(U2MP_GUEST *)(uint32_t)>(image.base + kLookupPointer);
    const uint8_t *table = lookup(kNetGamesId);
    return table ? load<int32_t>(table, 0) : 0;
}

U2MP_GUEST void apply_load_level(void *ev, void *conn) {
    if (ps3_form::active) {
        const int32_t index = load<int32_t>(ev, kLoadLevelIndex);
        const int32_t records = net_game_records();
        if (!ps3_events::load_level_known(index, records)) {
            log("LoadLevel index %d -> none (map not on PC)", index);
            g_load_level_index.store(index);
            g_load_level_refused.store(true);
            return;
        }
        if (first(2, kRead)) log("ps3 events: LoadLevel from a PS3 host: net game %d (same on the PC, %d records)", index, records);
    }
    g_game[2].apply(ev, conn);
}

// ---- 7 EmitProjectileBullet, 64 PlayerDeath: the (slot, index) of an animation (SPEC-events R11, SPEC-anim R10) ------

void anim_write(int type, size_t index_at, void *ev, BitStream *bs) {
    if (!ps3_form::active) return g_game[type].write(ev, bs);
    log_table_counts();
    const int32_t slot = load<int32_t>(ev, index_at - 4), index = load<int32_t>(ev, index_at);
    const int32_t sent = index == -1 ? -1 : ps3_anim::event_anim_to_ps3(g_anim, slot, index);
    if (sent != index) store<int32_t>(ev, index_at, sent);
    g_game[type].write(ev, bs);
    if (sent != index) store<int32_t>(ev, index_at, index);
    if (index != -1 && sent == -1 && first(type, kUnproven))
        log("ps3 events: type %d anim (slot %d, index %d) not proven on the PS3: sent without an anim", type, slot, index);
    note(type, true, true);
}
void anim_read(int type, size_t index_at, void *ev, BitStream *bs) {
    g_game[type].read(ev, bs);
    if (!ps3_form::active) return;
    log_table_counts();
    note(type, false, true);
    const int32_t slot = load<int32_t>(ev, index_at - 4), index = load<int32_t>(ev, index_at);
    if (index == -1) return;
    const int32_t pc = ps3_anim::event_anim_to_pc(g_anim, slot, index);
    if (pc != index) store<int32_t>(ev, index_at, pc);
    if (pc == -1 && first(type, kUnknown))
        log("ps3 events: type %d anim (slot %d, index %d) from the PS3 not known on the PC: applied without", type, slot,
            index);
}
U2MP_GUEST void write_bullet(void *ev, BitStream *bs) { anim_write(7, kBulletAnimIndex, ev, bs); }
U2MP_GUEST void read_bullet(void *ev, BitStream *bs) { anim_read(7, kBulletAnimIndex, ev, bs); }
U2MP_GUEST void write_death(void *ev, BitStream *bs) { anim_write(64, kDeathAnimIndex, ev, bs); }
U2MP_GUEST void read_death(void *ev, BitStream *bs) { anim_read(64, kDeathAnimIndex, ev, bs); }

// ---- 12 CharacterMove: the animation blob (SPEC-anim R3..R6) ---------------------------------------------------------

struct AnimStats {
    unsigned count = 0;
    unsigned outcome[4] = {};
};
AnimStats g_to_ps3, g_from_ps3;

void count_outcome(AnimStats &s, ps3_anim::Outcome o, const char *dir, uint32_t from_bits, uint32_t to_bits) {
    const unsigned k = unsigned(o);
    if (s.outcome[k]++ == 0)
        log("ps3 anim: first CharacterMove %s with %s (blob %u -> %u bits)", dir, ps3_anim::outcome_name(o), from_bits,
            to_bits);
    if (++s.count % 512 == 0)
        log("ps3 anim: %u CharacterMove %s: same tree %u, bind-pose leaves %u, bind pose only %u, no leaves %u", s.count,
            dir, s.outcome[0], s.outcome[1], s.outcome[2], s.outcome[3]);
}

U2MP_GUEST void write_move(void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[12].write(ev, bs);
    if (!ps3_form::active) return;
    log_table_counts();
    ps3_anim::BodyBlob before;
    const bool found = ps3_anim::find_blob(bs->data, start, bs->bits, before);
    bool ok = false;
    const ps3_anim::Outcome o = ps3_anim::body_to_ps3(*bs, start, g_anim, ok, g_pc_anim_form);
    if (!ok) {
        // Nothing a PS3 could read safely can be made here; the body stays as the game wrote it.
        if (first(12, kWriteFail)) log("ps3 anim: CharacterMove body does not fit the stream (found %d), left as written", found);
        return;
    }
    count_outcome(g_to_ps3, o, "to a PS3", before.n, ps3_events::get_bits(bs->data, start + 11, 11));
}

U2MP_GUEST void read_move(void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[12].read(ev, bs);
    if (!ps3_form::active) return;
    log_table_counts();
    ps3_anim::BodyBlob b;
    if (!ps3_anim::find_blob(bs->data, start, bs->max_bits, b)) {
        if (first(12, kReadFail)) log("ps3 anim: CharacterMove from a PS3 shorter than its blob, left as read");
        return;
    }
    Bits blob;
    blob.copy(bs->data, b.blob_at, b.n);
    // The game's Read kept the count and the bytes in order (memory order = logical order for a PS3 blob).
    auto *mem = static_cast<uint8_t *>(ev) + kMoveBlob;
    bool same = b.n <= ps3_anim::kMaxBlobBits && load<uint32_t>(ev, kMoveBlobBits) == b.n;
    for (uint32_t j = 0; same && 8 * j + 8 <= b.n; ++j) same = mem[j] == blob.get(8 * j, 8);
    if (!same) {
        if (first(12, kUnknown))
            log("ps3 anim: CharacterMove event memory not as expected (count %u at +0xbc, wire %u bits): PS3 anim data "
                "left as read",
                load<uint32_t>(ev, kMoveBlobBits), b.n);
        return;
    }
    Bits pc;
    const ps3_anim::Outcome o = ps3_anim::ps3_to_pc(blob, b.player, g_anim, pc);
    ps3_anim::blob_to_memory(pc, mem, ps3_anim::kEventBlobBytes);
    store<uint32_t>(ev, kMoveBlobBits, pc.n);
    count_outcome(g_from_ps3, o, "from a PS3", b.n, pc.n);
}

// ---- 16 KillInfoClient, 17 KillInfo: the trailing word (SPEC-events R6) ----------------------------------------------

void kill_write(int type, size_t at, void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[type].write(ev, bs);
    if (!ps3_form::active) return;
    bool ok = bs->bits >= start + 7;
    if (ok && ps3_events::kill_info_has_trailer(bs->data, start)) {
        Bits word;
        word.push(load<uint32_t>(ev, at), 32);
        ok = ps3_events::replace(*bs, bs->bits, bs->bits, word);
    }
    note(type, true, ok);
}
void kill_read(int type, size_t at, void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[type].read(ev, bs);
    if (!ps3_form::active) return;
    bool ok = start <= bs->max_bits && bs->max_bits - start >= 7;
    if (ok && ps3_events::kill_info_has_trailer(bs->data, start)) {
        uint32_t v = 0;
        ok = read_bits(*bs, v, 32);
        if (ok) store<uint32_t>(ev, at, v);
    }
    note(type, false, ok);
}
U2MP_GUEST void write_kill16(void *ev, BitStream *bs) { kill_write(16, kKillTrailer16, ev, bs); }
U2MP_GUEST void read_kill16(void *ev, BitStream *bs) { kill_read(16, kKillTrailer16, ev, bs); }
U2MP_GUEST void write_kill17(void *ev, BitStream *bs) { kill_write(17, kKillTrailer17, ev, bs); }
U2MP_GUEST void read_kill17(void *ev, BitStream *bs) { kill_read(17, kKillTrailer17, ev, bs); }

// ---- 18 AssignTeam: booster positions (SPEC-events R13) --------------------------------------------------------------

U2MP_GUEST void write_assign_team(void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[18].write(ev, bs);
    if (!ps3_form::active) return;
    const Maps m = current_maps();
    note(18, true, ps3_events::map_assign_team(bs->data, start, bs->bits, [&](uint32_t b) { return m.boosters.to_ps3(b); }));
}
U2MP_GUEST void read_assign_team(void *ev, BitStream *bs) {
    if (ps3_form::active) {
        const Maps m = current_maps();
        note(18, false,
             ps3_events::map_assign_team(bs->data, bs->bits, bs->max_bits, [&](uint32_t b) { return m.boosters.to_pc(b); }));
    }
    g_game[18].read(ev, bs);
}

// ---- 24 AddDroppedPickupClient, 25 AddDroppedPickup: the spawner id (SPEC-events R7) --------------------------------

void pickup_write(int type, void *ev, BitStream *bs) {
    g_game[type].write(ev, bs);
    if (ps3_form::active) note(type, true, ps3_events::dropped_pickup_to_ps3(*bs, load<uint32_t>(ev, kPickupSpawner)));
}
void pickup_read(int type, void *ev, BitStream *bs) {
    const bool ps3 = ps3_form::active;
    bool ok = ps3 && ps3_events::dropped_pickup_from_ps3(*bs);
    g_game[type].read(ev, bs);
    if (!ps3) return;
    uint32_t v = 0;
    ok = ok && read_bits(*bs, v, 32);
    if (ok) store<uint32_t>(ev, kPickupSpawner, v);
    note(type, false, ok);
}
U2MP_GUEST void write_pickup24(void *ev, BitStream *bs) { pickup_write(24, ev, bs); }
U2MP_GUEST void read_pickup24(void *ev, BitStream *bs) { pickup_read(24, ev, bs); }
U2MP_GUEST void write_pickup25(void *ev, BitStream *bs) { pickup_write(25, ev, bs); }
U2MP_GUEST void read_pickup25(void *ev, BitStream *bs) { pickup_read(25, ev, bs); }

// ---- 43 NpcChangeOwnership: the u32 the PS4 Read skips (SPEC-events R8; all peers) ------------------------------------

U2MP_GUEST void read_ownership(void *ev, BitStream *bs) {
    uint32_t v = 0;
    if (read_bits(*bs, v, 32)) store<uint32_t>(ev, kOwnershipWord, v);
    g_game[43].read(ev, bs);
}

// ---- 45 PlayerInfo: skin and booster positions (SPEC-events R12, SPEC-match-start R6 / R7) ---------------------------

void log_player_info(const char *dir, const uint32_t *w, uint32_t start, const uint32_t before[4]) {
    static int lines = 0;
    if (++lines > 20) return;
    log("ps3 events: PlayerInfo %s: net id %u hero %u -> %u, villain %u -> %u, boosters %d %d -> %d %d", dir,
        ps3_events::get_bits(w, start, 12), before[0], ps3_events::get_bits(w, start + 12, 8), before[1],
        ps3_events::get_bits(w, start + 20, 8), int8_t(before[2]), int8_t(before[3]),
        int8_t(ps3_events::get_bits(w, start + 28, 8)), int8_t(ps3_events::get_bits(w, start + 36, 8)));
}
bool player_info_map(uint32_t *w, uint32_t start, uint32_t limit, bool to_ps3, const char *dir) {
    if (start > limit || limit - start < 44) return false;
    const uint32_t before[4] = {ps3_events::get_bits(w, start + 12, 8), ps3_events::get_bits(w, start + 20, 8),
                                ps3_events::get_bits(w, start + 28, 8), ps3_events::get_bits(w, start + 36, 8)};
    const Maps m = current_maps();
    const bool ok = ps3_events::map_player_info(
        w, start, limit, [&](uint32_t i, int side) { return to_ps3 ? m.skins.to_ps3(i, side) : m.skins.to_pc(i, side); },
        [&](uint32_t b) { return to_ps3 ? m.boosters.to_ps3(b) : m.boosters.to_pc(b); });
    if (ok) log_player_info(dir, w, start, before);
    return ok;
}
U2MP_GUEST void write_player_info(void *ev, BitStream *bs) {
    const uint32_t start = bs->bits;
    g_game[45].write(ev, bs);
    if (ps3_form::active) note(45, true, player_info_map(bs->data, start, bs->bits, true, "to a PS3"));
}
U2MP_GUEST void read_player_info(void *ev, BitStream *bs) {
    if (ps3_form::active) note(45, false, player_info_map(bs->data, bs->bits, bs->max_bits, false, "from a PS3"));
    g_game[45].read(ev, bs);
}

// ---- install -----------------------------------------------------------------------------------------------------

struct Hook {
    int type;
    const char *name;
    uint64_t read, write, apply;   // the game's slots 2, 3, 4 (FUNCTIONS-MATCH-GAMEPLAY.md section 7)
    Serialize my_read, my_write;
    Apply my_apply;
};
const Hook kHooks[] = {
    {2, "LoadLevel", 0x63bad0, 0x63b760, 0x63b6b0, nullptr, nullptr, apply_load_level},
    {7, "EmitProjectileBullet", 0x62c6e0, 0x62c340, 0x62b9d0, read_bullet, write_bullet, nullptr},
    {12, "CharacterMove", 0x6398a0, 0x6387f0, 0x6382d0, read_move, write_move, nullptr},
    {16, "KillInfoClient", 0x634490, 0x633ef0, 0x633cb0, read_kill16, write_kill16, nullptr},
    {17, "KillInfo", 0x6335b0, 0x632f80, 0x632d50, read_kill17, write_kill17, nullptr},
    {18, "AssignTeam", 0x6328a0, 0x632340, 0x632110, read_assign_team, write_assign_team, nullptr},
    {24, "AddDroppedPickupClient", 0x6255a0, 0x6251a0, 0x624fb0, read_pickup24, write_pickup24, nullptr},
    {25, "AddDroppedPickup", 0x624cc0, 0x6248c0, 0x6242f0, read_pickup25, write_pickup25, nullptr},
    {43, "NpcChangeOwnership", 0x620080, 0x61ff60, 0x61fe10, read_ownership, nullptr, nullptr},
    {45, "PlayerInfo", 0x62e780, 0x62e260, 0x62e090, read_player_info, write_player_info, nullptr},
    {64, "PlayerDeath", 0x61cfd0, 0x61cd60, 0x61cb50, read_death, write_death, nullptr},
};

// The event vtable whose Read and Write slots hold the game's functions (vtables lie together in the data section).
uint64_t find_vtable(uint64_t read, uint64_t write) {
    const uint64_t base = uint64_t(uintptr_t(image.base));
    for (uint64_t at = kVtablesFrom; at + 0x28 <= kVtablesTo && at + 0x28 <= image.size; at += 8)
        if (*image.at<uint64_t>(at + 0x10) == base + read && *image.at<uint64_t>(at + 0x18) == base + write) return at;
    return 0;
}

}  // namespace

bool ps3_load_level_refused(int32_t &index) {
    if (!g_load_level_refused.exchange(false)) return false;
    index = g_load_level_index.load();
    return true;
}

void install_ps3_events(int &installed) {
    if (!image.base) return;
    g_pc_anim_form = netanim_phases_installed();
    const uint64_t base = uint64_t(uintptr_t(image.base));
    int hooked = 0;
    for (const Hook &h : kHooks) {
        const uint64_t vt = find_vtable(h.read, h.write);
        if (!vt) {
            log("ps3 events: %s (type %d) vtable not found, left alone", h.name, h.type);
            continue;
        }
        uint64_t *slot = image.at<uint64_t>(vt + 0x10);   // slots 2, 3, 4
        if (h.my_apply && slot[2] != base + h.apply) {
            log("ps3 events: %s (type %d) Apply is not 0x%llx, left alone", h.name, h.type, (unsigned long long)h.apply);
            continue;
        }
        GameSlots &g = g_game[h.type];
        if (h.my_read) g.read = reinterpret_cast<Serialize>(slot[0]), slot[0] = uint64_t(uintptr_t(h.my_read));
        if (h.my_write) g.write = reinterpret_cast<Serialize>(slot[1]), slot[1] = uint64_t(uintptr_t(h.my_write));
        if (h.my_apply) g.apply = reinterpret_cast<Apply>(slot[2]), slot[2] = uint64_t(uintptr_t(h.my_apply));
        ++hooked;
    }
    installed += hooked;
    log("ps3 events: %d of %zu event types wrapped for PS3 peers", hooked, sizeof kHooks / sizeof kHooks[0]);
    if (g_game[43].read) log("ps3 events: NpcChangeOwnership Read takes its u32 again (all peers)");
    log("ps3 anim: player anims cross as the same (slot, index) where the group matches the PS3's tables%s; PC anim "
        "form %s",
        is_ret_stub(kGroupOfSlot) ? " (group resolver missing: none does)" : "",
        g_pc_anim_form ? "10-bit phases" : "unknown (netanim off): only the blob header crosses to a PS3");
}

}  // namespace u2mp
