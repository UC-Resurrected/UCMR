// g46-kill-record: the score manager's bookkeeping of one multiplayer kill.
// One entry point, u3x_kr_port; everything else is file-private in namespace kill_book.

extern "C" {
// queries (no side effect)
uint8_t *u3h_kr_np_by_id(uintptr_t base, uint32_t id);
uint8_t *u3h_kr_prec(uint8_t *S, uint8_t *np);
int u3h_kr_30feec(uintptr_t base);
int u3x_kr_friendly(uintptr_t base, const uint8_t *a, const uint8_t *b);
int u3x_kr_34fc04(uintptr_t base);
int32_t u3x_kr_37c984(uintptr_t base);
int32_t u3x_kr_37c914(uintptr_t base);
int32_t u3x_kr_37c9f4(uintptr_t base);
int32_t u3x_kill_points(uintptr_t base, uint32_t fn, uint8_t *np);
int u3x_double_points(uintptr_t base, const uint8_t *np);
int u3x_kr_30ffa8(uintptr_t base, const uint8_t *np, int b);
int32_t u3x_ai_kill_points(uintptr_t base, uint32_t w, uint32_t id, uint8_t *knp, int b);
uint32_t u3x_kr_sid_cat(uintptr_t base, uint32_t h, const char *text);
int u3x_score_member(const uint8_t *S, uint32_t id);
uint32_t u3x_weapon_stat_number(const uint32_t *fixed, const uint32_t *extra, uint32_t weapon);
uint8_t *u3x_handle_obj(uint8_t *h);
int u3x_has_tag(const uint8_t *bucket_head, const uint8_t *tags, uint32_t id);
int u3x_kr_weapon_group(uintptr_t base, uint32_t weapon);
// effects
void u3h_kr_stat(uintptr_t base, void *s, uint32_t id, uint32_t amount, uint8_t *np);
void u3x_add_score(uintptr_t base, void *s, uint8_t *S, uint8_t *np, int32_t pts);
void u3x_team_score(uintptr_t base, void *s, uint8_t *S, uint32_t team, int32_t pts);
void u3x_award(uintptr_t base, void *s, uint8_t *S, uint8_t *np, int32_t pts, uint32_t type, uint32_t flag);
void u3x_kill_popup(uintptr_t base, void *s, uint8_t *np, uint8_t *other, const uint8_t *info, int32_t pts, uint32_t type,
                    uint32_t dbl);
void u3x_kr_prof_add(uintptr_t base, const uint8_t *np, uint32_t n, uint32_t amount);
void u3x_booster_kill(uintptr_t base, void *s, uint8_t *knp, uint32_t flags, uint32_t w);
void u3x_weapon_boosters(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_category_medals(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, const uint8_t *info, int team_mode);
void u3x_three_of_each(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_379c18(uintptr_t base, void *s, uint8_t *knp, uint8_t *info);
void u3x_kr_37952c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_3817b8(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info, int team_mode);
void u3x_kr_37992c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);
void u3x_kr_37ab00(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);
void u3x_kr_37a4bc(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_379ed8(uintptr_t base, void *s, uint8_t *S);
void u3x_kr_379ff0(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_379430(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_3791ec(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *vnp, uint8_t *info);
void u3x_kr_37a914(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_37a16c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);
void u3x_kr_37a32c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);
}

namespace kill_book {
namespace {   // file-private: u3x_kr_port is the only exported name

U3X_RO const char killed_suffix[] = "-killed";

// switch word bits (state object + 0x3d78)
constexpr uint32_t SW_OFF = 0x200, SW_NO_LOG = 0x400, SW_NO_TALLY = 0x800, SW_NO_CHECKS = 0x2000,
                   SW_NO_ENEMY_DOWN = 0x4000, SW_NO_CHARACTER = 0x8000000, SW_NO_IGNORE_MARK = 0x10000000;
// kill message flag bits used in more than one place
constexpr uint32_t MF_KILLER = 0x1, MF_VICTIM = 0x2, MF_AI_BONUS = 0x200, MF_ALT = 0x4000, MF_TRAITOR = 0x80000,
                   MF_PRESET = 0x200000, MF_SNEAK = 0x8000000;
constexpr uint32_t STEALTH_WEAPON = 0xc58ae515u;   // string id of "net-kill-stealth"
constexpr uint32_t FLOAT_16 = 0x41800000u, FLOAT_900 = 0x44610000u;

enum : uint32_t { WORLD_KILL, SUICIDE, ENTITY_VICTIM, TEAM_KILL, OPPONENT_KILL };

// Everything one call works with; filled once by u3x_kr_port, then read by the steps.
struct Kill {
    uintptr_t base;
    uint8_t *info;
    void *s;
    uint8_t *ext;        // helper extension block
    uint8_t *ngm;        // network game object
    uint8_t *sm;         // score manager
    uint8_t *e0;         // log entry 0
    uint8_t *kp, *vp;    // killer / victim net player (or null)
    uint8_t *kr, *vr;    // their score records (spare record for null)
    uint8_t *handle;     // victim handle from the entity table (or null)
    uint32_t sw, mf, kid, vid, w, cls;
    int32_t mt, mode;
    bool solo, ai, paid, tallies, checks;
};

// ---- small tools
template <typename T> [[gnu::always_inline]] inline uint32_t bump(uint8_t *p, uint32_t off) {   // "++", new value
    T *f = reinterpret_cast<T *>(p + off);
    *f = static_cast<T>(*f + 1u);
    return static_cast<uint32_t>(*f);
}
template <typename T> [[gnu::always_inline]] inline void put(uint8_t *p, uint32_t off, T v) {
    *reinterpret_cast<T *>(p + off) = v;
}
[[gnu::always_inline]] inline int32_t team_of(const uint8_t *np) { return rd<int32_t>(np, 0x21c); }
[[gnu::always_inline]] inline uint8_t *log_entry(const Kill &k, uint32_t i) { return k.sm + 0xe4 + uintptr_t(i) * 0x28; }
[[gnu::always_inline]] inline uint32_t log_size(const Kill &k) { return rd<uint32_t>(k.sm, 0xe0); }
[[gnu::always_inline]] inline uint8_t *image(const Kill &k, uintptr_t off) { return reinterpret_cast<uint8_t *>(k.base + off); }
[[gnu::always_inline]] inline void report(const Kill &k, uint32_t id, uint32_t amount, uint8_t *np) {
    u3h_kr_stat(k.base, k.s, id, amount, np);
}
[[gnu::always_inline]] inline void award(const Kill &k, uint8_t *np, int32_t pts) { u3x_award(k.base, k.s, k.sm, np, pts, 0, 0); }
[[gnu::always_inline]] inline void profile(const Kill &k, uint32_t n) { u3x_kr_prof_add(k.base, k.kp, n, 1); }
[[gnu::always_inline]] inline int32_t points(const Kill &k, uint32_t getter, uint8_t *np) {
    return u3x_kill_points(k.base, getter, np);
}
[[gnu::always_inline]] inline bool pair_rule(const Kill &k, uint8_t *p, uint8_t *q) {
    return game_call<uint8_t>(k.base + 0x77c880, image(k, 0x17dc230), p, q) != 0;
}

U3X_FN bool is_local(const Kill &k, const uint8_t *np) {
    return np && (np == rd<uint8_t *>(k.ngm, 0x370) || np == rd<uint8_t *>(k.ngm, 0x378));
}

U3X_FN int32_t base_kill_value(const Kill &k) {
    if (k.mf & MF_PRESET) return u3x_kr_34fc04(k.base) ? 0 : 3;
    return u3x_kr_37c9f4(k.base);
}

// ---- 6.4: the victim's game handle, looked up by id in the entity table (only for kills without a victim player)
U3X_FN uint8_t *find_victim_handle(const Kill &k) {
    if (k.mf & MF_VICTIM) return nullptr;
    uint8_t **const buckets = rd<uint8_t **>(k.ngm, 0x6520);
    const uint32_t size = rd<uint32_t>(k.ngm, 0x655c);
    if (!buckets || size == 0) return nullptr;
    uint32_t h = 0x811c9dc5u;   // FNV-1a over the id's four bytes, low byte first
    for (uint32_t shift = 0; shift < 32; shift += 8) h = (h ^ ((k.vid >> shift) & 0xffu)) * 0x01000193u;
    for (uint8_t *node = buckets[h % size]; node; node = rd<uint8_t *>(node, 0)) {
        if (rd<uint32_t>(node, 0x10) != k.vid) continue;
        return node == buckets[size] ? nullptr : node + 0x18;   // the end marker is no match
    }
    return nullptr;
}

U3X_FN bool victim_ignored(const Kill &k) {
    if (!k.handle || (k.sw & SW_NO_IGNORE_MARK)) return false;
    const uint8_t *ch = u3x_handle_obj(k.handle);
    return ch && ((rd<uint64_t>(ch, 0x708) >> 48) & 1);
}

// ---- 6.2: the log step
[[gnu::always_inline]] inline uint16_t sixteenths(uint32_t c) {
    // cvttss2si gives 0x80000000 for NaN and anything outside the s32 range, whose low half is 0 as required
    return static_cast<uint16_t>(f_to_int(f_mul(c, FLOAT_16)));
}

U3X_FN void age_log(const Kill &k) {   // entry i + 1 = old entry i (bytes 0 .. 0x25), newest last
    const uint32_t n = log_size(k);
    if (n == 0) return;
    uint32_t i = n - 1 < 0x1fd ? n - 1 : 0x1fd;
    for (;;) {
        const uint8_t *from = log_entry(k, i);
        uint8_t *to = log_entry(k, i + 1);
        for (uint32_t b = 0; b < 0x24; b += 4) put<uint32_t>(to, b, rd<uint32_t>(from, b));
        put<uint16_t>(to, 0x24, rd<uint16_t>(from, 0x24));
        __asm__ volatile("" ::: "memory");   // keep it a plain loop (no library move)
        if (i == 0) break;
        --i;
    }
}

U3X_FN void write_newest(const Kill &k) {
    uint8_t *e = k.e0;
    const uint8_t *m = k.info;
    const uint32_t mf = k.mf;
    e[0] = (mf & 0x20) ? 6 : (mf & 4) ? 1 : (mf & 0x40) ? 2 : 0;
    put<uint16_t>(e, 2, (mf & MF_KILLER) ? static_cast<uint16_t>(k.kid) : 0);
    put<uint16_t>(e, 4, (mf & MF_VICTIM) ? static_cast<uint16_t>(k.vid) : 0);
    put<int32_t>(e, 8, k.mt);
    const uint8_t *slot = game_call<uint8_t *>(k.base + 0x11f2bf0, 0x9e354807u);
    const uint32_t *extra = slot ? rd<const uint32_t *>(slot, 0) : nullptr;
    e[0xc] = static_cast<uint8_t>(
        u3x_weapon_stat_number(reinterpret_cast<const uint32_t *>(k.base + 0x13a6170), extra, k.w));
    for (uint32_t a = 0; a < 3; ++a) {
        put<uint16_t>(e, 0xe + 2 * a, sixteenths(rd<uint32_t>(m, 0x10 + 4 * a)));
        put<uint16_t>(e, 0x14 + 2 * a, sixteenths(rd<uint32_t>(m, 0x20 + 4 * a)));
    }
    put<int32_t>(e, 0x1c, rd<int32_t>(m, 0x6c));
    e[0x23] = (mf & MF_SNEAK) ? 1 : 0;
    e[0x24] = (mf & 0x2000) ? 1 : 0;
}

// ---- 6.3: bytes of entry 0 set in every call
U3X_FN void mark_newest(const Kill &k, bool logged, bool exempt) {
    uint8_t *e = k.e0;
    e[0x22] = (k.mf & 0x100000) ? 1 : 0;
    e[0x21] = (k.mf & MF_TRAITOR) ? 1 : 0;
    if (k.solo && k.cls != SUICIDE) {
        e[6] = 0;
        e[7] = 1;
    } else {
        if (k.kp) e[6] = static_cast<uint8_t>(team_of(k.kp));
        else if (logged) e[6] = 0xff;
        if (k.vp) e[7] = static_cast<uint8_t>(team_of(k.vp));
        else if (logged) e[7] = 0xff;
    }
    if (exempt) e[0x25] = 1;
    else if (logged) e[0x25] = 0;
}

// ---- 6.5: deaths, suicides, team kills
U3X_FN void count_casualties(const Kill &k) {
    if (!k.tallies) return;
    const bool death = k.cls == OPPONENT_KILL || k.cls == TEAM_KILL || k.cls == SUICIDE || (k.cls == WORLD_KILL && k.vp);
    if (!death) return;
    if (k.cls == TEAM_KILL || k.cls == SUICIDE) bump<uint16_t>(k.kr, 0x12);
    if (k.cls == SUICIDE) bump<uint16_t>(k.kr, 0x10);
    bump<uint16_t>(k.vr, 0xc);
    bump<uint32_t>(k.ext, 0x2bd4);
}

// ---- 6.6: a suicide or team kill with the traitor flag; the last attacker of the killer gets the credit
U3X_FN void credit_last_attacker(const Kill &k) {
    const uint8_t *clock = at<uint8_t *>(k.base + 0x17c3580);
    const int32_t now = clock ? rd<int32_t>(clock, 0xc) : 0;
    const uint32_t attacker_id = rd<int32_t>(k.kp, 0x9a0) > now ? rd<uint32_t>(k.kp, 0x9a4) : 0;
    uint8_t *h = u3h_kr_np_by_id(k.base, attacker_id);
    const bool alt = (k.mf & MF_ALT) != 0;
    if (h) {
        if (team_of(h) == team_of(k.kp)) return;
        uint8_t *hr = u3h_kr_prec(k.sm, h);
        if (k.tallies) bump<uint16_t>(hr, 8);
        if (alt) {
            const uint32_t alt_kills = bump<uint8_t>(hr, 0x57);
            u3x_add_score(k.base, k.s, k.sm, h, u3x_kr_37c984(k.base));
            report(k, 0xb477093d, alt_kills, h);
        } else {
            u3x_add_score(k.base, k.s, k.sm, h, base_kill_value(k));
        }
        return;
    }
    if (alt && u3x_kr_34fc04(k.base)) return;
    const uint32_t other_team = 1u - static_cast<uint32_t>(team_of(k.kp));
    u3x_team_score(k.base, k.s, k.sm, other_team, alt ? u3x_kr_37c984(k.base) : base_kill_value(k));
}

// ---- 6.7: a suicide or team kill without the traitor flag
U3X_FN void score_own_goal(const Kill &k) {
    const uint32_t u = team_of(k.vp) != 0 ? 0 : 1;
    if (k.mf & MF_ALT) u3x_team_score(k.base, k.s, k.sm, u, u3x_kr_37c984(k.base));
    else if (k.mf & MF_PRESET) u3x_team_score(k.base, k.s, k.sm, u, u3x_kr_34fc04(k.base) ? 0 : 3);
}

// ---- 6.8: opponent kill
U3X_FN void score_alt_kill(const Kill &k, int32_t pts) {   // Score, then the alt-score count and its report
    u3x_add_score(k.base, k.s, k.sm, k.kp, pts);
    report(k, 0xb477093d, bump<uint8_t>(k.kr, 0x57), k.kp);
}

U3X_FN void give_kill_points(const Kill &k, int32_t p) {
    if (p == 0) return;
    uint32_t shift = (k.mf & MF_TRAITOR) ? 1 : 0;
    if (u3x_double_points(k.base, k.kp)) ++shift;
    const int32_t paid_out = static_cast<int32_t>(static_cast<uint32_t>(p) << shift);
    if (is_local(k, k.kp)) u3x_kill_popup(k.base, k.s, k.kp, k.vp, k.info, paid_out, 0, shift ? 1 : 0);
    award(k, k.kp, paid_out);
}

U3X_FN bool revenge_for_mate(const Kill &k) {   // the victim lately killed a mate of the killer on another side
    const uint32_t n = log_size(k);
    const int32_t killer_team = team_of(k.kp);
    const uint16_t kk = static_cast<uint16_t>(k.kid), vv = static_cast<uint16_t>(k.vid);
    for (uint32_t i = 1; i < n; ++i) {
        const uint8_t *e = log_entry(k, i);
        if (static_cast<int32_t>(static_cast<uint32_t>(k.mt) - rd<uint32_t>(e, 8)) > 750) break;
        const int8_t killer_side = rd<int8_t>(e, 6), victim_side = rd<int8_t>(e, 7);
        if (victim_side == killer_team && victim_side != killer_side && rd<uint16_t>(e, 4) != kk &&
            rd<uint16_t>(e, 2) == vv)
            return true;
    }
    return false;
}

U3X_FN void score_opponent_kill(const Kill &k) {
    if (k.mf & MF_ALT) {
        score_alt_kill(k, u3x_kr_37c984(k.base));
    } else {
        int32_t p = 0;   // 0 = no award
        if (game_call<uint8_t>(k.base + 0x729b10, k.ngm)) {   // kill-score mode
            u3x_add_score(k.base, k.s, k.sm, k.kp, base_kill_value(k));
            if (k.mf & 0x40000) score_alt_kill(k, u3x_kr_37c914(k.base));
            if (k.paid) {
                if (k.mode != 0xf) p = points(k, 0x6621a0, k.kp);
                else p = points(k, pair_rule(k, k.kp, k.vp) ? 0x6622a0 : 0x662320, k.kp);
            }
        } else if (k.mode == 0xe) {
            u3x_add_score(k.base, k.s, k.sm, k.kp, 1);
            if (k.paid) p = points(k, 0x6621a0, k.kp);
        } else if (k.mode == 10) {
            if (k.paid) {
                p = points(k, 0x6621a0, k.kp);
                if (!(rd<uint32_t>(k.ext, 0x4450) & 1)) {
                    p = static_cast<int32_t>(static_cast<uint32_t>(p) * 2u);
                    bump<uint32_t>(k.ext, 0x4490);
                }
            }
        } else if (k.paid && !k.ai) {
            p = points(k, 0x662220, k.kp);
        }
        give_kill_points(k, p);
    }
    if (!k.solo && revenge_for_mate(k)) report(k, 0x5258a989, 1, k.kp);
}

// ---- 6.10: stat reports of a scored kill
U3X_FN uint32_t sneak_entries(const Kill &k) {   // entries with byte 0x23, any killer
    const uint32_t n = log_size(k);
    uint32_t count = 0;
    for (uint32_t i = 0; i < n; ++i) count += log_entry(k, i)[0x23] ? 1 : 0;
    return count;
}

U3X_FN uint32_t own_flagged_entries(const Kill &k) {   // this killer, across sides, byte 0x24
    const uint32_t n = log_size(k);
    const uint16_t kk = static_cast<uint16_t>(k.kid);
    uint32_t count = 0;
    for (uint32_t i = 0; i < n; ++i) {
        const uint8_t *e = log_entry(k, i);
        if (e[6] != e[7] && rd<uint16_t>(e, 2) == kk && e[0x24]) ++count;
    }
    return count;
}

U3X_FN bool far_kill(const uint8_t *m) {   // squared distance >= 900 in single precision
    const uint32_t dx = f_sub(rd<uint32_t>(m, 0x10), rd<uint32_t>(m, 0x20));
    const uint32_t dy = f_sub(rd<uint32_t>(m, 0x14), rd<uint32_t>(m, 0x24));
    const uint32_t dz = f_sub(rd<uint32_t>(m, 0x18), rd<uint32_t>(m, 0x28));
    const uint32_t d = f_add(f_add(f_mul(dx, dx), f_mul(dy, dy)), f_mul(dz, dz));
    return d == FLOAT_900 || f_less(FLOAT_900, d);
}

U3X_FN void flag_report(const Kill &k, uint32_t bit, uint32_t id) {
    if (k.mf & bit) report(k, id, 1, k.kp);
}

U3X_FN void stat_reports(const Kill &k) {
    const uint32_t mf = k.mf;
    const int group = u3x_kr_weapon_group(k.base, k.w);
    if (mf & 0x2000000) report(k, 0x15fd6bcd, bump<uint8_t>(k.kr, 0x65), k.kp);
    flag_report(k, 0x40000000, 0x1e8153a6);
    if (mf & MF_SNEAK) {
        report(k, 0xd4f91f9a, sneak_entries(k), k.kp);
        if (group == 6) report(k, 0xbb000af1, 1, k.kp);
        else if (group == 4) report(k, 0x5398047b, 1, k.kp);
    }
    if (k.w == 0x3d2f108bu && !((mf & MF_SNEAK) && group != 6 && group != 4)) report(k, 0xc2b00a95, 1, k.kp);
    flag_report(k, 0x4000000, 0x78573763);
    flag_report(k, 0x10000000, 0xd323c81d);
    flag_report(k, 0x20000000, 0xdc380255);
    if (mf & 0x100) report(k, 0x76f0c8c8, bump<uint8_t>(k.kr, 0x56), k.kp);
    if (mf & MF_AI_BONUS) report(k, 0x77240247, bump<uint16_t>(k.kr, 0x58), k.kp);
    flag_report(k, 0x400, 0xcff265ed);
    flag_report(k, 0x8000, 0x87cbf9cb);
    flag_report(k, 0x800, 0x3838b544);
    flag_report(k, 0x1000, 0x68774d94);
    flag_report(k, 0x20000, 0xb4210460);
    flag_report(k, 0x400000, 0x6685348e);
    flag_report(k, 0x800000, 0x0b854093);
    flag_report(k, 0x1000000, 0xcd644ff7);
    report(k, u3x_kr_sid_cat(k.base, rd<uint32_t>(k.info, 0x70), killed_suffix), 1, k.kp);
    if (mf & 0x2000) report(k, 0xa622ff01, own_flagged_entries(k), k.kp);
    else flag_report(k, 0x10000, 0xe5ad0b24);
    if (group == 4 && far_kill(k.info)) report(k, 0xd294ccd1, 1, k.kp);
    uint8_t *opening = k.ngm + 0x31d;
    if (*opening == 0) {
        report(k, 0x1bdbd578, 1, k.kp);
        *opening = 1;
    }
    if (k.checks) {
        u3x_kr_379c18(k.base, k.s, k.kp, k.info);
        u3x_kr_37952c(k.base, k.s, k.sm, k.kp);
        bump<uint32_t>(k.ext, 0x2bec);
    }
}

// ---- 6.11: an AI enemy went down
U3X_FN void enemy_report(const Kill &k, uint32_t id, uint32_t amount) {   // reports of steps 5 and 6
    report(k, id, amount, k.kp);
    bump<uint32_t>(k.ext, 0x31e8);
    put<uint32_t>(k.ext, 0x31ec, id);
}

U3X_FN void ai_enemy_down(const Kill &k) {
    const uint8_t *ch = (k.handle && !(k.sw & SW_NO_CHARACTER)) ? u3x_handle_obj(k.handle) : nullptr;
    if (ch) {
        bump<uint32_t>(k.ext, 0x31e0);
        const uint64_t marks = rd<uint64_t>(ch, 0x708);
        if ((marks >> 48) & 1) {
            const uint32_t v = rd<uint32_t>(k.ext, 0x31e4);
            put<uint32_t>(k.ext, 0x31e4, (v & 0xffff0000u) | ((v + 1) & 0xffffu));
            return;
        }
    }
    const int32_t p = u3x_ai_kill_points(k.base, k.w, rd<uint32_t>(k.info, 0x68), k.kp, (k.mf & MF_AI_BONUS) ? 1 : 0);
    if (!(k.sw & SW_NO_ENEMY_DOWN)) {
        int32_t when = k.mt;   // a copy of the message time, never the message itself
        game_call<void>(k.base + 0x661ca0, image(k, 0x17c3404), static_cast<uint32_t>(k.info[0x64]), &when);
    }
    const bool local = is_local(k, k.kp);
    if (local && k.paid) u3x_kill_popup(k.base, k.s, k.kp, nullptr, k.info, p, 0, 0);
    if (local) profile(k, 0x17b);
    if (k.paid) award(k, k.kp, p);
    if (!ch) return;
    if ((rd<uint64_t>(ch, 0x708) >> 49) & 1) enemy_report(k, 0x0c65fecd, 1);
    const uint8_t *special = rd<const uint8_t *>(ch, 0xbf8);
    if (special && rd<uint32_t>(special, 4)) {
        enemy_report(k, 0x9c498eb3, 1);
        return;
    }
    const uint8_t *tags = rd<const uint8_t *>(ch, 0x38);
    if (tags && at<uint8_t>(k.base + 0x1b3efd8) && u3x_has_tag(image(k, 0x1b3efd8 + 0x9e8), tags, 0xfd2c9c09u)) return;
    const int32_t kind = rd<int32_t>(ch, 0xc60);
    if (kind == 4) enemy_report(k, 0x38771768, 1);
    else if (kind == 2 && k.w == 0xb934b2b2u) enemy_report(k, 0x35cfda1f, bump<uint8_t>(k.kr, 0x64));
}

// ---- 6.9: scored kill (opponent kill or entity victim)
U3X_FN uint32_t weapon_slot(const Kill &k) {   // lowest j in 1 .. 0x1a with WS[j] = W, else 0
    const uint32_t *ws = reinterpret_cast<const uint32_t *>(k.base + 0x13a66d0);
    for (uint32_t j = 1; j <= 0x1a; ++j)
        if (ws[j] == k.w) return j;
    return 0;
}

U3X_FN void scored_kill(const Kill &k) {
    if (k.tallies) {
        bump<uint16_t>(k.kr, 8);
        bump<uint32_t>(k.ext, 0x2bd8);
        if (team_of(k.kp) == 1 && k.ai && at<uint8_t>(k.base + 0x17d5c61)) bump<uint16_t>(k.kr, 0x6c);
        const int member = u3x_score_member(k.sm, k.kid);
        if (member >= 0) bump<uint16_t>(k.sm + 0x60cc + uintptr_t(member) * 0x130, 0xee + 2 * weapon_slot(k));
    }
    report(k, 0x5c494554, rd<uint16_t>(k.kr, 8), k.kp);
    if (is_local(k, k.kp)) {
        const uintptr_t user = rd<uint32_t>(k.kp, 0x1e8);
        game_call<void>(k.base + 0x773b50, image(k, 0x17da200 + 0x1018 * user), k.w, 1u, 0u, k.w,
                        static_cast<uint32_t>(k.info[0x3c]));
    }
    if (!k.e0[0x25]) stat_reports(k);
    u3x_booster_kill(k.base, k.s, k.kp, k.mf, k.w);
    if (k.tallies && k.handle) bump<uint16_t>(k.kr, 0xa);
    if (k.ai) ai_enemy_down(k);
}

// ---- 6.13: runs. Walk the log newest first, skipping exempt entries; count the entries in which `who` holds
// the `own` field, up to (not including) the first one where `who` holds `own` against side K0 or holds `other`.
U3X_FN uint32_t run_length(const Kill &k, uint16_t who, uint32_t own, uint32_t other) {
    const uint32_t n = log_size(k);
    const uint8_t k0 = k.e0[6];
    uint32_t count = 0;
    for (uint32_t i = 0; i < n; ++i) {
        const uint8_t *e = log_entry(k, i);
        if (e[0x25]) continue;
        const bool mine = rd<uint16_t>(e, own) == who;
        if ((mine && e[7] == k0) || rd<uint16_t>(e, other) == who) break;
        if (mine) ++count;
    }
    return count;
}

U3X_FN void runs(const Kill &k) {
    if ((k.mf & 8) && k.e0[6] != k.e0[7]) {
        report(k, 0x89c96ded, 1, k.kp);
        bump<uint8_t>(k.kr, 0x6a);
    }
    report(k, 0x58b0d53d, run_length(k, static_cast<uint16_t>(k.kid), 2, 4), k.kp);
    if (k.checks) u3x_kr_37a32c(k.base, k.s, k.sm, k.kp, k.info);
    report(k, 0x6f593a9b, run_length(k, static_cast<uint16_t>(k.vid), 4, 2), k.vp);
    if (k.checks) {
        u3x_kr_3791ec(k.base, k.s, k.sm, k.kp, k.vp, k.info);
        u3x_kr_37a914(k.base, k.s, k.sm, k.kp);
        u3x_three_of_each(k.base, k.s, k.sm, k.kp);
        u3x_kr_37a16c(k.base, k.s, k.sm, k.kp);
        bump<uint32_t>(k.ext, 0x2bf4);
    }
}

// ---- 6.12: follow-up of every kill by a player
U3X_FN void follow_up(const Kill &k) {
    const uint8_t *e0 = k.e0;
    if (!e0[0x25]) {
        const bool suicide = k.cls == SUICIDE;
        const int team_mode = k.ai ? 1 : 0;
        if ((k.mf & 0x80) && k.cls == OPPONENT_KILL) report(k, 0x744a942b, bump<uint16_t>(k.kr, 0x54), k.kp);
        if ((k.mf & 4) && !suicide) report(k, 0xb759f1c7, bump<uint16_t>(k.kr, 0x48), k.kp);
        if ((k.mf & 0x40) && !suicide) report(k, 0xaa22db16, bump<uint16_t>(k.kr, 0x4e), k.kp);
        flag_report(k, 0x10, 0x5cff7436);
        if (k.checks) u3x_kr_3817b8(k.base, k.s, k.sm, k.kp, k.info, team_mode);
        if (u3x_kr_weapon_group(k.base, k.w) == 6) {
            if (is_local(k, k.kp)) {
                profile(k, 0x17c);
                if (k.w == STEALTH_WEAPON) profile(k, 0x17d);
            }
            if (k.checks) u3x_kr_37992c(k.base, k.s, k.sm, k.kp, k.info);
        } else if (k.checks) {
            u3x_category_medals(k.base, k.s, k.sm, k.kp, k.info, team_mode);
        }
        if (k.checks) {
            u3x_kr_37ab00(k.base, k.s, k.sm, k.kp, k.info);
            u3x_kr_37a4bc(k.base, k.s, k.sm, k.kp);
            u3x_kr_379ed8(k.base, k.s, k.sm);
            u3x_kr_379ff0(k.base, k.s, k.sm, k.kp);
            u3x_kr_379430(k.base, k.s, k.sm, k.kp);
            bump<uint32_t>(k.ext, 0x2bf0);
        }
        if (!suicide && e0[6] == e0[7] && !e0[0x21] && e0[0x22]) report(k, 0xffc1c7b5, 1, k.kp);
        if (k.vp) runs(k);
    }
    if (is_local(k, k.kp)) u3x_weapon_boosters(k.base, k.s, k.sm, k.kp);
}

// ---- 6.14: assists
U3X_FN void assists(const Kill &k) {
    int32_t side = static_cast<int8_t>(k.e0[6]);
    if (k.mode == 0x12 && side == -1) side = 1;
    const int32_t victim_side = static_cast<int8_t>(k.e0[7]);
    for (uint32_t i = 0; i < 8; ++i) {
        const uint32_t id = rd<uint32_t>(k.info, 0x40 + 4 * i);
        uint8_t *a = id ? u3h_kr_np_by_id(k.base, id) : nullptr;
        if (!a || team_of(a) != side || team_of(a) == victim_side) continue;
        uint8_t *rec = u3h_kr_prec(k.sm, a);
        if (k.tallies) {
            bump<uint16_t>(rec, 0xe);
            bump<uint32_t>(k.ext, 0x2bf8);
        }
        if (k.paid) {
            uint32_t q;
            if (k.mode == 0xf) {
                q = static_cast<uint32_t>(points(k, pair_rule(k, a, k.vp) ? 0x6624a0 : 0x662520, a));
            } else {
                const int32_t factor = u3x_kr_30ffa8(k.base, k.kp, (k.mf & MF_AI_BONUS) ? 1 : 0);
                q = static_cast<uint32_t>(points(k, 0x6623a0, a)) * static_cast<uint32_t>(factor);
            }
            if (u3x_double_points(k.base, k.kp)) q *= 2u;
            if (is_local(k, a)) u3x_kill_popup(k.base, k.s, a, k.vp, k.info, static_cast<int32_t>(q), 1, 0);
            award(k, a, static_cast<int32_t>(q));
        }
        report(k, 0x83daf02c, rd<uint16_t>(rec, 0xe), a);
    }
}

}  // namespace
}  // namespace kill_book

extern "C" U3X_FN void u3x_kr_port(uintptr_t base, uint8_t *info, void *s) {
    using namespace kill_book;
    uint8_t *const ext = u3h_ext();
    bump<uint32_t>(ext, 0x2bc0);
    const uint32_t sw = rd<uint32_t>(s, 0x3d78);
    if (sw & SW_OFF) {
        bump<uint32_t>(ext, 0x2bfc);
        return;
    }
    uint8_t *const ngm = reinterpret_cast<uint8_t *>(base + 0x17cb060);
    const uint8_t *const mode_record = game_call<uint8_t *>(base + 0x721050, ngm);
    if (!mode_record) return;

    Kill k;
    k.base = base;
    k.info = info;
    k.s = s;
    k.ext = ext;
    k.ngm = ngm;
    k.sm = reinterpret_cast<uint8_t *>(base + 0x17dd780);
    k.e0 = k.sm + 0xe4;
    k.sw = sw;
    k.mt = rd<int32_t>(info, 0);
    k.kid = rd<uint32_t>(info, 0x30);
    k.vid = rd<uint32_t>(info, 0x34);
    k.w = rd<uint32_t>(info, 0x38);
    k.mf = rd<uint32_t>(info, 0x60);
    k.mode = rd<int32_t>(mode_record, 0xc);
    k.solo = k.mode == 0xe;
    k.ai = game_call<uint8_t>(base + 0x722670, ngm) != 0;
    k.paid = game_call<uint8_t>(base + 0x7270f0, ngm) != 0 || (rd<uint32_t>(ext, 0x4824) & 1);
    k.tallies = !(sw & SW_NO_TALLY);
    k.checks = !(sw & SW_NO_CHECKS);
    bump<uint32_t>(ext, 0x2bc4);
    put<uint32_t>(ext, 0x2bdc, k.mf);
    put<uint32_t>(ext, 0x2be0, k.kid);
    put<uint32_t>(ext, 0x2be8, k.vid);

    k.kp = (k.mf & MF_KILLER) ? u3h_kr_np_by_id(base, k.kid) : nullptr;
    k.vp = (k.mf & MF_VICTIM) ? u3h_kr_np_by_id(base, k.vid) : nullptr;
    k.kr = u3h_kr_prec(k.sm, k.kp);
    k.vr = u3h_kr_prec(k.sm, k.vp);
    if (!k.kp) k.cls = WORLD_KILL;
    else if (k.vp == k.kp) k.cls = SUICIDE;
    else if (!k.vp) k.cls = ENTITY_VICTIM;
    else k.cls = u3x_kr_friendly(base, k.kp, k.vp) ? TEAM_KILL : OPPONENT_KILL;
    k.handle = find_victim_handle(k);

    // memory first: log, entry-0 bytes, deaths
    const bool logged = !(sw & SW_NO_LOG);
    const bool exempt = (!(k.mf & MF_AI_BONUS) && u3h_kr_30feec(base)) || victim_ignored(k);
    if (logged) {
        age_log(k);
        write_newest(k);
        uint32_t n = log_size(k);
        if (n < 0x200) put<uint32_t>(k.sm, 0xe0, ++n);
        put<uint32_t>(ext, 0x2bd0, n);
    }
    mark_newest(k, logged, exempt);
    count_casualties(k);

    // effects, phase by phase
    if (k.cls == SUICIDE || k.cls == TEAM_KILL) {
        if (k.mf & MF_TRAITOR) credit_last_attacker(k);
        else score_own_goal(k);
    } else if (k.cls == OPPONENT_KILL) {
        score_opponent_kill(k);
    }
    if (k.cls == OPPONENT_KILL || k.cls == ENTITY_VICTIM) scored_kill(k);
    if (k.kp) follow_up(k);
    if (!k.solo) assists(k);
    game_call<void>(base + 0x7aa560, k.sm);
}
