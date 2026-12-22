// ---- G12: a player's connection when a match starts, the connection monitor's check of the members, the reliable
// header of game packets. Written from spec/G12_packets_monitor.md (section numbers in the comments are the spec's).

extern "C" {
// helpers of the C part and of other groups
int u3x_key_equal(const uint8_t *a, const uint8_t *b);
uint8_t *u3x_find_member(uint8_t *session, uint32_t id);
int u3x_session_host(const uint8_t *s);
void u3x_session_kick(uint8_t *s, uint32_t id);
uint8_t *u3x_entry_by_id(uintptr_t base, int32_t id);
void u3h_gt_free(uintptr_t base, void *p);
uint32_t u3x_gt_read(GtStream *s, int count);
// this group
uint32_t u3x_session_members(uint8_t *session, uint8_t **out);
uint8_t *u3x_ec_find_np(uintptr_t base, const uint8_t *member, int32_t idx);
void u3x_members_check(uintptr_t base, int arg);
int u3x_fam_member_kick(uintptr_t base, const uint8_t *member, const uint8_t *entry);    // v7.254 fam block (end)
int u3x_gt_base_header(uintptr_t base, uint8_t *sub, void *b);
void u3x_gt_drop_expired(uintptr_t base, uint8_t *sub);
int u3x_gt_has_data(uintptr_t base, uint8_t *sub);
}

namespace {
namespace g12 {

// image offsets (3.1, 3.2, 3.5)
constexpr uintptr_t net_manager_at = 0x17cb060;
constexpr uintptr_t match_session_at = 0x17d6420;
constexpr uintptr_t frame_clock_at = 0x1b24b98;

constexpr uint32_t list_max = 10;        // member slots of a session, net player records of the manager
constexpr uintptr_t player_size = 0x9c0;

// a field to write
template <typename T> [[gnu::always_inline]] inline T &fld(void *p, uintptr_t off) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(p) + off);
}

// virtual slot n of an object: the function at (function table) + 8 n
template <typename R, typename... A> [[gnu::always_inline]] inline R slot_call(const void *object, uint32_t slot, A... args) {
    return game_call<R>(rd<uintptr_t>(rd<const uint8_t *>(object, 0), 8u * slot), args...);
}

U3X_FN uint8_t *net_player(uintptr_t base, uint32_t index) {
    return reinterpret_cast<uint8_t *>(base + net_manager_at + 0x390 + index * player_size);
}

U3X_FN void count_eb(uint32_t index) { ++ext_eb()[index]; }

}  // namespace g12
}  // namespace

// 4.2: the net player with the member's key and the user number idx
extern "C" U3X_FN uint8_t *u3x_ec_find_np(uintptr_t base, const uint8_t *member, int32_t idx) {
    for (uint32_t i = 0; i < g12::list_max; ++i) {
        uint8_t *np = g12::net_player(base, i);
        if (u3x_key_equal(np + 0x5b8, member) && rd<int32_t>(np, 0x1e8) == idx) return np;
    }
    return nullptr;
}

// 4.4: the host asks to kick every match member whose connection is gone or dropped
extern "C" U3X_FN void u3x_members_check(uintptr_t base, int arg) {
    uint8_t *const match = reinterpret_cast<uint8_t *>(base + g12::match_session_at);
    if (!u3x_session_host(match) || !arg) return;

    uint8_t *members[g12::list_max];
    const uint32_t count = u3x_session_members(match, members);
    const uint8_t *self = nullptr;
    if (rd<uint64_t>(match, 0x18)) self = u3x_find_member(match, rd<uint32_t>(match, 0x12e4));

    for (uint32_t m = 0; m < count; ++m) {
        uint8_t *member = members[m];
        if (member == self) continue;
        const uint8_t *entry = u3x_entry_by_id(base, rd<int32_t>(member, 0x34));
        if (!u3x_fam_member_kick(base, member, entry)) continue;   // v7.254 fam (F1-R1): dropped, or no entry and no link
        u3x_session_kick(match, rd<uint32_t>(member, 0x2c));
        g12::count_eb(121);
        u3x_hs_monitor_note(1, rd<uint32_t>(member, 0x2c));   // v7.253 hs (R9): a helper rule, logged
    }
}

// 4.7: the header of a received data packet; 1 when its payload is new and reliable
extern "C" U3X_FN int u3x_gt_base_header(uintptr_t base, uint8_t *sub, void *b) {
    GtStream *stream = static_cast<GtStream *>(b);
    const uint32_t flag = u3x_gt_read(stream, 1);
    const uint32_t seq = u3x_gt_read(stream, 11);
    const uint32_t ack = u3x_gt_read(stream, 10);

    const uint32_t in = rd<uint32_t>(sub, 0xc);
    const uint32_t ahead = (seq - in) & 0x7ff;   // how far the packet is ahead of the newest one received
    if (ahead >= 32) return 0;
    const uint32_t acked = rd<uint32_t>(sub, 0x18);
    const uint32_t reported = (ack - acked) & 0x3ff;   // own packets the other side newly reports on
    if (acked + reported > rd<uint32_t>(sub, 8)) return 0;   // acknowledges something never sent
    const uint32_t bits = u3x_gt_read(stream, 32);

    const bool fresh = ahead != 0 && flag != 0;
    g12::fld<uint32_t>(sub, 0x14) = (rd<uint32_t>(sub, 0x14) << ahead) | (fresh ? 1u : 0u);

    // the oldest in-flight records leave the list, one per reported packet: acked or lost by the packet's bit
    for (uint32_t left = reported; left; --left) {
        uint8_t *record = rd<uint8_t *>(sub, 0x100);
        if (!record) break;
        g12::fld<uint8_t *>(sub, 0x100) = rd<uint8_t *>(record, 8);
        if ((bits >> ((left - 1) & 31)) & 1) {
            g12::slot_call<void>(sub, 3, sub, record, static_cast<void *>(nullptr));
            ++g12::fld<uint32_t>(sub, 0xb0);
            g12::count_eb(103);
        } else {
            g12::slot_call<void>(sub, 4, sub, record, static_cast<void *>(nullptr));
            ++g12::fld<uint32_t>(sub, 0xac);
            g12::count_eb(104);
        }
        u3h_gt_free(base, record);
    }

    g12::fld<uint32_t>(sub, 0xc) = in + ahead;
    g12::fld<uint32_t>(sub, 0x18) = acked + reported;
    return fresh ? 1 : 0;
}

// 4.8: expired events leave the queue of unreliable events.
// v7.241: so do the oldest ones beyond 256. A peer whose game hangs stops acknowledging, no data packet goes out to it
// (window full), and the game keeps queueing a 576-byte state (type 16) per character per send for it: in about a
// minute that filled the 2 MiB net message pool and every other machine of the match crashed on an allocation
// (2026-11-22, three PCs). Unreliable events may be dropped by design; a live connection holds a handful.
// v7.253 sync (F7): PS3 has no such bound, only the expiry; the bound now applies only while the queue is not drained:
// no data packet goes to this connection (entry = sub - 0x40: not in use, no player, no port) or its reliable window is
// full (31 packets unacknowledged, the write sends no reliable part).
extern "C" void u3x_sync_dropped(int bound);   // v7.253 sync (R10 counts, end of the file)
extern "C" U3X_FN [[clang::minsize]] void u3x_gt_drop_expired(uintptr_t base, uint8_t *sub) {
    constexpr uint32_t KEEP = 256;
    const uint8_t *entry = sub - 0x40;
    const bool live = rd<uint8_t>(entry, 4) && rd<int32_t>(entry, 0x34) && rd<uint16_t>(entry, 0x30) &&
                      rd<uint32_t>(sub, 8) - rd<uint32_t>(sub, 0x18) < 31;
    uint32_t queued = 0;
    for (const uint8_t *n = rd<uint8_t *>(sub, 0x120); n; n = rd<const uint8_t *>(n, 0x20)) queued++;
    uint32_t excess = !live && queued > KEEP ? queued - KEEP : 0;   // dropped from the front: the oldest go first
    uint8_t *kept = nullptr;   // the last node that stays
    uint8_t *node = rd<uint8_t *>(sub, 0x120);
    while (node) {
        uint8_t *next = rd<uint8_t *>(node, 0x20);
        uint8_t *event = rd<uint8_t *>(node, 0);
        const bool over = excess != 0;
        if (over) excess--;
        if (!over && (!event || !(g12::slot_call<uint64_t>(event, 7, event) & 0xff))) {
            kept = node;
        } else {
            if (kept)
                g12::fld<uint8_t *>(kept, 0x20) = next;
            else
                g12::fld<uint8_t *>(sub, 0x120) = next;
            if (event) {
                const uint8_t references = static_cast<uint8_t>(rd<uint8_t>(event, 10) - 1);
                g12::fld<uint8_t>(event, 10) = references;
                if (!references) g12::slot_call<void>(event, 1, event);
            }
            if (void *extra = rd<void *>(node, 0x10)) u3h_gt_free(base, extra);
            u3h_gt_free(base, node);
            g12::count_eb(116);
            u3x_sync_dropped(over ? 1 : 0);
        }
        node = next;
    }
    g12::fld<uint8_t *>(sub, 0x128) = kept;
}

// 4.9: is there anything worth a data packet
extern "C" U3X_FN int u3x_gt_has_data(uintptr_t base, uint8_t *sub) {
    // an in-flight packet that carries a real event (type 2 does not count)
    for (const uint8_t *record = rd<const uint8_t *>(sub, 0x100); record; record = rd<const uint8_t *>(record, 8))
        for (const uint8_t *node = rd<const uint8_t *>(record, 0x10); node; node = rd<const uint8_t *>(node, 0x20)) {
            const uint8_t *event = rd<const uint8_t *>(node, 0);
            if (event && rd<uint8_t>(event, 9) != 2) return 1;
        }
    // the keep-alive timer (150 ticks = 0.5 s)
    const int32_t now = rd<int32_t>(at<const uint8_t *>(base + g12::frame_clock_at), 0x114);
    if (rd<int32_t>(sub, 0x164) <= now) {
        g12::fld<int32_t>(sub, 0x164) = static_cast<int32_t>(static_cast<uint32_t>(now) + 150u);
        return 1;
    }
    // events waiting to be sent
    return rd<const uint8_t *>(sub, 0x110) || rd<const uint8_t *>(sub, 0x120) ? 1 : 0;
}
