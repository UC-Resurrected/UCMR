// G58 part B: emblem manager state machine (written from spec G58_emblem_manager.md, sections 2.2, 2.3, 3, 4.5 to 4.13).
// No float anywhere. Game memory is read at the point the spec names and stores are made in the spec's order.

// ---- other groups and the C part (spec 2.3)
extern "C" int u3h_emb_is_record(uint64_t p);
extern "C" uint8_t *u3h_emb_records(uint8_t **flag);
extern "C" void u3h_emb_free_record(uintptr_t b, uint64_t r);
extern "C" void *u3h_emb_ralloc(uint32_t size);
extern "C" int u3x_emb_texcreate(uintptr_t b, void *rec, const uint8_t *pix, uint32_t size);
extern "C" const uint8_t *u3h_emb_zero(void);
extern "C" void u3h_emb_frame_parts(uintptr_t b, void *s, int which);

// ---- this part (spec 2.2)
extern "C" uint8_t *u3x_emb_np(uintptr_t b, uint32_t i);
extern "C" int u3x_emb_valid(const uint8_t *np);
extern "C" uint32_t u3x_emb_local(uintptr_t b);
extern "C" uint8_t *u3x_emb_prof(uintptr_t b, uint32_t u);
extern "C" void u3x_emb_setrec(uintptr_t b, uint8_t *np, int32_t k, uint64_t r);
extern "C" void u3x_emb_newrecs(uintptr_t b, uint32_t off, uint32_t size);
extern "C" void u3x_emblem_update(uintptr_t b, void *s);
extern "C" void u3x_emblem_sweep(uintptr_t b);
extern "C" void u3x_emblem_tick(uintptr_t b, void *s);
extern "C" uint64_t u3x_emblem_default_record(uintptr_t b);
extern "C" void u3x_emblem_shutdown(uintptr_t b);

namespace g58b {

// image offsets (spec 3.1)
constexpr uintptr_t IMG_EM = 0x17c3440;          // emblem manager
constexpr uintptr_t IMG_NET_PLAYERS = 0x17cb3f0; // ten net player records
constexpr uintptr_t NET_PLAYER_SIZE = 0x9c0;
constexpr uintptr_t IMG_MP_ACTIVE = 0x17d5c61;
constexpr uintptr_t IMG_MENU_USER1 = 0x17bde75;
constexpr uintptr_t IMG_MENU_USER = 0x17bf714;
constexpr uintptr_t IMG_PROFILES = 0x17dd610;
constexpr uintptr_t FN_SET_RECORD = 0x78fa70;    // (net player, k, record)

// emblem manager fields (spec 3.2)
constexpr uintptr_t EM_MODE = 0x00;
constexpr uintptr_t EM_PL_SLOTS = 0x50;
constexpr uintptr_t EM_ED_SLOTS = 0x68, EM_DEFAULT = 0x78;

// texture record (spec 3.3) and net player record (spec 3.5)
constexpr uintptr_t REC_SIZE = 0x50, REC_PIN = 0x24, REC_USED = 0x26;
constexpr uint32_t REC_COUNT = 24;
constexpr uintptr_t NP_IN_USE = 0xe1, NP_LEAVING = 0x5e4, NP_RECORDS = 0x7e8;

constexpr uint32_t OFF_BIT = 0x4000;             // ec[0]: emblems switched off

template <typename T> [[gnu::always_inline]] inline T &fld(uintptr_t address) {
    return *reinterpret_cast<T *>(address);
}

[[gnu::always_inline]] inline uint32_t *ec() {
    return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450);
}

[[gnu::always_inline]] inline bool off() { return (ec()[0] & OFF_BIT) != 0; }

// unpin and free a value when it is a record of the store
U3X_FN void drop_record(uintptr_t b, uint64_t r) {
    if (r != 0 && u3h_emb_is_record(r) != 0) {
        fld<uint16_t>(r + REC_PIN) = 0;
        u3h_emb_free_record(b, r);
    }
}

// "Flag := v": one u3h_emb_records call per store
U3X_FN void set_flag(uint8_t v) {
    uint8_t *flag;
    u3h_emb_records(&flag);
    *flag = v;
}

}  // namespace g58b

// ---- small services (spec 4.5)

extern "C" U3X_FN uint8_t *u3x_emb_np(uintptr_t b, uint32_t i) {
    if (g58b::fld<uint8_t>(b + g58b::IMG_MP_ACTIVE) == 0 || i > 9) return nullptr;
    return reinterpret_cast<uint8_t *>(b + g58b::IMG_NET_PLAYERS + g58b::NET_PLAYER_SIZE * i);
}

extern "C" U3X_FN int u3x_emb_valid(const uint8_t *np) {
    return rd<uint8_t>(np, g58b::NP_IN_USE) != 0 && rd<uint8_t>(np, g58b::NP_LEAVING) == 0 ? 1 : 0;
}

extern "C" U3X_FN uint32_t u3x_emb_local(uintptr_t b) {
    if (g58b::fld<uint8_t>(b + g58b::IMG_MENU_USER1) != 0) return 1;
    return g58b::fld<uint32_t>(b + g58b::IMG_MENU_USER);
}

extern "C" U3X_FN uint8_t *u3x_emb_prof(uintptr_t b, uint32_t u) {
    uint8_t *profiles = g58b::fld<uint8_t *>(b + g58b::IMG_PROFILES);
    if (!profiles) return nullptr;
    return profiles + static_cast<uintptr_t>(0x7b00) * u + 0x1510;
}

extern "C" U3X_FN void u3x_emb_setrec(uintptr_t b, uint8_t *np, int32_t k, uint64_t r) {
    const uint64_t old = rd<uint64_t>(np + static_cast<intptr_t>(k) * 8, g58b::NP_RECORDS);
    g58b::drop_record(b, old);
    game_call<void>(b + g58b::FN_SET_RECORD, np, k, r);
}

extern "C" U3X_FN void u3x_emb_newrecs(uintptr_t b, uint32_t off, uint32_t size) {
    for (uint32_t k = 0; k < 2; ++k) {
        const uintptr_t slot = b + g58b::IMG_EM + off + 8 * k;
        if (g58b::fld<uint64_t>(slot) != 0) continue;
        const uintptr_t r = reinterpret_cast<uintptr_t>(u3h_emb_ralloc(size));
        if (r) g58b::fld<uint16_t>(r + g58b::REC_PIN) = 1;
        g58b::fld<uint64_t>(slot) = r;
    }
}

// ---- port (v7.214): emblem life-cycle notes in boot.log ("U3MP online: custom game: emblem ...")

extern "C" void u3h_cg_log(const char *text, int32_t value);
extern "C" uint32_t *u3h_emb_wall_diag(void);
U3X_RO const char emb_note_mode[] = "emblem: manager mode (1 menus / editor, 0 match / players) ";
U3X_RO const char emb_note_hand[] = "emblem: player emblems handed over so far ";
U3X_RO const char emb_note_look[] = "emblem: character tables written so far ";
U3X_RO const char emb_note_dds[] = "emblem: layer images that could not be read so far ";
U3X_RO const char emb_note_wall[] = "emblem: wall objects filled so far ";
U3X_RO const char emb_note_wallp[] = "emblem: wall objects given a player's emblem so far ";
U3X_BSS uint32_t emb_notes_left;   // notes of the 'asked again' kind still allowed (set on each mode change)
U3X_BSS uint8_t emb_mode_seen;     // the manager mode + 1 last seen, 0 = none yet

// a change of the manager mode (the game's match setup 0x66b510 / match end 0x66b090) is noted with the counters of
// the phase that ended, so a test log shows whether the match composed player emblems and filled tables
U3X_FN void emblem_mode_watch(uintptr_t b) {
    using namespace g58b;
    const uint8_t mode = fld<uint8_t>(b + IMG_EM + EM_MODE);
    if (emb_mode_seen == static_cast<uint8_t>(mode + 1)) return;
    emb_mode_seen = static_cast<uint8_t>(mode + 1);
    emb_notes_left = 4;
    const uint32_t *ew = u3h_emb_wall_diag();
    u3h_cg_log(emb_note_mode, mode);
    u3h_cg_log(emb_note_hand, static_cast<int32_t>(ec()[121]));
    u3h_cg_log(emb_note_look, static_cast<int32_t>(ec()[119]));
    u3h_cg_log(emb_note_dds, static_cast<int32_t>(ec()[123]));
    u3h_cg_log(emb_note_wall, static_cast<int32_t>(ew[1]));
    u3h_cg_log(emb_note_wallp, static_cast<int32_t>(ec()[147]));
}

// ---- free the records nobody references (spec 4.9)

extern "C" U3X_FN void u3x_emblem_sweep(uintptr_t b) {
    using namespace g58b;
    const uintptr_t em = b + IMG_EM;
    uint8_t *flag;
    const uintptr_t recs = reinterpret_cast<uintptr_t>(u3h_emb_records(&flag));

    // every place that can hold a record: all read before the first question
    uint64_t held[25];
    held[0] = fld<uint64_t>(em + EM_PL_SLOTS);
    held[1] = fld<uint64_t>(em + EM_PL_SLOTS + 8);
    held[2] = fld<uint64_t>(em + EM_ED_SLOTS);
    held[3] = fld<uint64_t>(em + EM_ED_SLOTS + 8);
    held[4] = fld<uint64_t>(em + EM_DEFAULT);
    for (uint32_t i = 0; i < 10; ++i) {
        const uintptr_t np = b + IMG_NET_PLAYERS + NET_PLAYER_SIZE * i;
        held[5 + 2 * i] = fld<uint64_t>(np + NP_RECORDS);
        held[6 + 2 * i] = fld<uint64_t>(np + NP_RECORDS + 8);
    }

    uint32_t referenced = 0;                           // one bit per record of the store
    for (uint32_t n = 0; n < 25; ++n) {
        const uint64_t v = held[n];
        if (v != 0 && u3h_emb_is_record(v) != 0) referenced |= 1u << ((v - recs) / REC_SIZE);
    }

    for (uint32_t n = 0; n < REC_COUNT; ++n) {
        const uintptr_t r = recs + REC_SIZE * n;
        if (fld<uint16_t>(r + REC_USED) == 0 || (referenced >> n & 1) != 0) continue;
        fld<uint16_t>(r + REC_PIN) = 0;
        u3h_emb_free_record(b, r);
    }
}

// ---- once per frame (spec 4.10)

extern "C" U3X_FN void u3x_emblem_tick(uintptr_t b, void *s) {
    using namespace g58b;
    u3h_emb_frame_parts(b, s, 0);                      // the empty texture: also when emblems are off
    if (off()) return;
    u3h_emb_frame_parts(b, s, 1);
    u3x_emblem_sweep(b);
    if (fld<uint8_t>(b + IMG_MP_ACTIVE) == 0) return;
    emblem_mode_watch(b);
    u3x_emblem_update(b, s);
    u3h_emb_frame_parts(b, s, 2);
    ec()[126] += 1;
}

// ---- network start (spec 4.11)

extern "C" U3X_FN uint64_t u3x_emblem_default_record(uintptr_t b) {
    void *r = u3h_emb_ralloc(4);
    if (r) {
        g58b::fld<uint16_t>(reinterpret_cast<uintptr_t>(r) + g58b::REC_PIN) = 1;
        const uint8_t *pixels = u3h_emb_zero();
        u3x_emb_texcreate(b, r, pixels, 4);            // result not used
    }
    return reinterpret_cast<uint64_t>(r);
}

// ---- network shutdown (spec 4.12)

extern "C" U3X_FN void u3x_emblem_shutdown(uintptr_t b) {
    using namespace g58b;
    if (off()) return;
    set_flag(0);
    for (uint32_t k = 0; k < 2; ++k) {
        const uintptr_t slot = b + IMG_EM + EM_ED_SLOTS + 8 * k;
        drop_record(b, fld<uint64_t>(slot));
        fld<uint64_t>(slot) = 0;
    }
    ec()[128] += 1;
}
