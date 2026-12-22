// g39-startup: entering and leaving multiplayer, the lobby stage. M, O and rule numbers: spec/G39_enter_leave.md. Needs
// u3x_split_screen and split_entry::u3x_guest_profile at global scope in front of it.

extern "C" {
uint32_t u3h_crc_sid(const char *text);
uint8_t *u3x_level_want_entry(uintptr_t base, uint32_t sid);
int u3h_stage_unwant(uintptr_t base, uint32_t sid);
int u3x_actor_want(uintptr_t base, void *s, const char *name);
void u3x_title_unwant(uintptr_t base, void *s);
void u3h_multi_all(uintptr_t base, void *s, int keep);
int u3h_stage_logout_hold(uintptr_t base, void *s, const char *stage);
void u3h_match_stage_cleanup(uintptr_t base, void *s, void *find, void *show);
int u3x_mp_lan_or_online(uintptr_t base);
const char *u3x_random_stage(uintptr_t base, void *s);
void u3h_k43_step(uintptr_t base, uint32_t v);
int u3h_onb_lan_flag(void);
void u3h_ngm_init(uintptr_t base);
void u3h_onp_name_apply(uintptr_t base);
void u3h_cin_netinit(uintptr_t base, void *s);
void u3x_netinit_services(uintptr_t base, void *s);
void u3h_lnb_netinit(uintptr_t base, void *s);
int u3h_onb_netinit(uintptr_t base, void *s);
void u3h_mp_profile_start(uintptr_t base, void *s);
int u3h_onp_fail_take(void);
void u3h_so_note(const char *a, const char *name, int32_t v, const char *b);
void u3x_net_shutdown_do(uintptr_t base, void *s);
int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
uint32_t u3h_k01_back_page(void);
void u3x_online_failed(uintptr_t base, void *s);
int u3h_emb_netinit(uintptr_t base, void *s);
// this part's own entry points (also declared earlier in u3x_fixes.cpp)
void u3x_net_init_levels(uintptr_t base, void *s);
void u3x_net_shutdown_levels(uintptr_t base, void *s);
void u3x_stage_tick(uintptr_t base, void *s);
}
namespace g39p3 {
U3X_FN void fill_net_allocators(uintptr_t base, void *s);
U3X_FN void set_net_clock(uintptr_t base, void *s);
}

namespace g39_startup {

// ---- texts
U3X_RO const char txt_net[] = "net";
U3X_RO const char txt_proto[] = "anim-proto-multiplayer";
U3X_RO const char txt_default_stage[] = "san-upper-multi-stage";
U3X_RO const char txt_profile_failed[] =
    "Play Online stopped (No connection found): the online profile could not be downloaded, state ";

// ---- image offsets
constexpr uintptr_t IMG_ABORT = 0x16e7170;
constexpr uintptr_t IMG_STORE = 0x17b2a94;
constexpr uintptr_t IMG_MENU_SCENE = 0x17bba90;
constexpr uintptr_t IMG_SECOND_USER = 0x17bde75;
constexpr uintptr_t IMG_MENU_USER = 0x17bf714;
constexpr uintptr_t IMG_EMBLEM = 0x17c3440;
constexpr uintptr_t IMG_CHAR_MGR = 0x17c3b40;
constexpr uintptr_t IMG_MATCH_STATE = 0x17d1868;
constexpr uintptr_t IMG_STAGE_NAME = 0x17d2518;
constexpr uintptr_t IMG_LAN = 0x17d5c60;
constexpr uintptr_t IMG_MP_ON = 0x17d5c61;
constexpr uintptr_t IMG_OWN_NAME = 0x17d6010;
constexpr uintptr_t IMG_SESSION = 0x17d6420;
constexpr uintptr_t IMG_PROFILES = 0x17dd610;
constexpr uintptr_t IMG_LEVEL_MGR = 0x1afcf10;

// ---- state object offsets
constexpr uintptr_t S_PROFILE_COUNT = 128;
constexpr uintptr_t S_PROFILE_SEL = 132;
constexpr uintptr_t S_PROFILE_NAMES = 136;
constexpr uintptr_t S_SHOW_PAGE = 648;
constexpr uintptr_t S_POOL_SETUP = 672;
constexpr uintptr_t S_PHASE = 680;
constexpr uintptr_t S_ERROR = 684;
constexpr uintptr_t S_NATIVES = 768;
constexpr uintptr_t S_SWITCH = 0x20c0;
constexpr uintptr_t S_CAM = 0x26c0;
constexpr uintptr_t S_SWITCH2 = 0x3d78;
constexpr uintptr_t S_STW = 0x3e10;

// ---- natives
constexpr int N_EMBLEM_FILL = 11;
constexpr int N_SESSION_PREP = 12;
constexpr int N_SYMBOL = 13;
constexpr int N_HASH = 40;
constexpr int N_REQUEST = 41;
constexpr int N_FIND = 42;
constexpr int N_SHOW = 45;
constexpr int N_MP_SCENE = 46;
constexpr int N_LOBBY_CAMERA = 47;
constexpr int N_TITLE_STATE = 52;

// ---- ids and bits
constexpr uint32_t SID_NET = 0x4240ef2e;
constexpr uint32_t SID_PROTO = 0xe0fdf8f6;
constexpr uint32_t SYM_BOOT_LIST = 0x1020810b;
constexpr uint32_t SYM_CHAR = 0x916e03b0;
constexpr uint32_t STW0_NAMED = 1u;
constexpr uint32_t STW0_SCENE = 0x10000u;
constexpr uint32_t STW0_PROTO = 0x20000u;
constexpr int MAX_HANDLED = 32;

// state block words (5.6)
U3X_FN uint32_t *lw() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x1ff0); }
U3X_FN uint32_t *bw() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x2030); }
U3X_FN uint32_t ec101() { return *reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450 + 4 * 101); }

template <typename T> [[gnu::always_inline]] inline T &field(void *s, uintptr_t off) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(s) + off);
}
[[gnu::always_inline]] inline uintptr_t native(void *s, int k) { return field<uintptr_t>(s, S_NATIVES + 8u * k); }
[[gnu::always_inline]] inline uint32_t *stw(void *s) { return &field<uint32_t>(s, S_STW); }

// one level request (5.3): 0x18 bytes, built in three words so it is all zero except the named fields
U3X_FN void request_level(uintptr_t base, void *s, const char *name, uint32_t sid, uint32_t number, uint32_t flags) {
    alignas(8) uint64_t block[3];
    block[0] = game_call<uint64_t>(native(s, N_HASH), name);
    block[1] = static_cast<uint64_t>(sid) | (static_cast<uint64_t>(number & 0xffff) << 32) |
               (static_cast<uint64_t>(flags & 0xff) << 48);
    block[2] = 0;
    game_call<void>(native(s, N_REQUEST), reinterpret_cast<void *>(base + IMG_LEVEL_MGR), static_cast<void *>(block));
}

U3X_FN bool level_wanted(uintptr_t base, uint32_t sid) { return u3x_level_want_entry(base, sid) != nullptr; }

// the boot list (5.8): null when not usable; *count receives the count when usable
U3X_FN const uint8_t *boot_list(void *s, int32_t *count) {
    const uintptr_t fn = native(s, N_SYMBOL);
    if (!fn) return nullptr;
    const uint8_t *list = game_call<const uint8_t *>(fn, SYM_BOOT_LIST);
    if (!ptr_ok(list)) return nullptr;
    const int32_t n = rd<int32_t>(list, 0);
    if (n < 0 || n > 256) return nullptr;
    *count = n;
    return list;
}

// name of handled record k, or null when that record is not handled (records pointer already checked)
U3X_FN const char *boot_name(const uint8_t *records, int k) {
    const uintptr_t p = rd<uintptr_t>(records, 16u * k);
    if (p < 0x10000u || p >= (1ull << 47)) return nullptr;
    return reinterpret_cast<const char *>(p);
}

U3X_FN int handled_limit(int32_t count) { return count < MAX_HANDLED ? count : MAX_HANDLED; }

// copy at most `limit` characters of src, then a NUL; bytes behind the NUL are left alone
U3X_FN void copy_text(char *dst, const char *src, int limit) {
    int i = 0;
    while (i < limit && src[i]) { dst[i] = src[i]; ++i; }
    dst[i] = 0;
}

// ---- stage tick parts

U3X_FN void stage_release(uintptr_t base, void *s) {
    uint32_t *w = stw(s);
    if (!w[0]) return;
    w[0] = 0;
    w[1] = 0;
    char *name = &at<char>(base + IMG_STAGE_NAME);
    if (name[0]) {
        lw()[14] += static_cast<uint32_t>(u3h_stage_unwant(base, u3h_crc_sid(name)));
        name[0] = 0;
    }
    u3h_multi_all(base, s, 0);
    u3x_net_shutdown_levels(base, s);
}

U3X_FN void camera_hand_back(void *s) {
    uint64_t *cam = &field<uint64_t>(s, S_CAM);
    const uintptr_t fn = native(s, N_TITLE_STATE);
    if (!cam[1] || !cam[0] || !fn) return;
    cam[1] = 0;   // O7: cleared before the title state is re-entered
    game_call<void>(fn, cam[0]);
}

U3X_FN void stage_upkeep(uintptr_t base, void *s) {
    uint32_t *w = stw(s);
    const uint32_t shown_at_start = w[1];
    void *scene = reinterpret_cast<void *>(base + IMG_MENU_SCENE);
    void *manager = reinterpret_cast<void *>(base + IMG_LEVEL_MGR);
    w[5] += 1;

    // O6: the multiplayer scene comes before this tick's wants and removals
    const uintptr_t scene_fn = native(s, N_MP_SCENE);
    if (!(w[0] & STW0_SCENE) && scene_fn) {
        game_call<void>(scene_fn, scene);
        w[0] |= STW0_SCENE;
    }
    if (!(w[0] & STW0_PROTO)) {
        u3x_actor_want(base, s, txt_proto);
        w[0] |= STW0_PROTO;
    }
    u3x_title_unwant(base, s);

    char *name = &at<char>(base + IMG_STAGE_NAME);
    if (!name[0]) {
        const char *pick = u3x_random_stage(base, s);
        copy_text(name, pick ? pick : txt_default_stage, 31);
        w[0] |= STW0_NAMED;
    }
    const uint32_t sid = u3h_crc_sid(name);

    // O4: look at the entry and the level only after the request
    if (!level_wanted(base, sid)) request_level(base, s, name, sid, 0, 3);
    uint8_t *entry = u3x_level_want_entry(base, sid);
    if (entry) {
        if ((entry[0xe] & 3) != 3) {
            entry[0xe] |= 3;
            lw()[12] += 1;
        }
        lw()[13] = entry[0xe];
    } else {
        lw()[13] = 0xff;
    }

    uint8_t *level = game_call<uint8_t *>(native(s, N_FIND), manager, sid);
    if (!level) {
        w[4] = 0xffffffffu;
        return;
    }
    if (rd<uint32_t>(level, 0x30) == 8 && shown_at_start != sid) {
        game_call<void>(native(s, N_SHOW), static_cast<void *>(level), 1);
        level[2] |= 0x10;   // O5: after the show returns
    }
    // O5: everything below sees the level as the show left it
    const bool loaded = rd<uint32_t>(level, 0x30) == 8;
    const uintptr_t camera_fn = native(s, N_LOBBY_CAMERA);
    if (loaded && camera_fn) {
        w[1] = sid;
        if (ext_eb()[1] & 8) game_call<void>(camera_fn, scene);
    }
    w[4] = static_cast<uint32_t>(rd<uint16_t>(level, 2)) | (rd<uint32_t>(level, 0x30) << 16);
}

U3X_FN void stage_on(uintptr_t base, void *s) {
    const uintptr_t find = native(s, N_FIND);
    const uintptr_t show = native(s, N_SHOW);
    if (!find || !native(s, N_HASH) || !native(s, N_REQUEST) || !show) return;
    u3h_multi_all(base, s, 1);
    // O3: asked with the name as it stands at tick start, before any naming or request
    if (u3h_stage_logout_hold(base, s, &at<const char>(base + IMG_STAGE_NAME))) return;
    if (at<uint32_t>(base + IMG_MATCH_STATE) == 2) {
        if (!(field<uint32_t>(s, S_SWITCH2) & 0x400000u))
            u3h_match_stage_cleanup(base, s, reinterpret_cast<void *>(find), reinterpret_cast<void *>(show));
        return;
    }
    stage_upkeep(base, s);
}

// ---- main start pieces

U3X_FN void copy_profile_name(uintptr_t base, void *s) {
    const uint32_t sel = field<uint32_t>(s, S_PROFILE_SEL);
    if (sel < 1 || sel > field<uint32_t>(s, S_PROFILE_COUNT)) return;
    const char *src = &field<const char>(s, S_PROFILE_NAMES + 64u * (sel - 1));
    copy_text(&at<char>(base + IMG_OWN_NAME), src, 16);
}

U3X_FN void fix_clan_tag(uintptr_t base) {
    const uint32_t user = at<uint8_t>(base + IMG_SECOND_USER) ? 1u : at<uint32_t>(base + IMG_MENU_USER);
    const uintptr_t profiles = at<uintptr_t>(base + IMG_PROFILES);
    if (user > 3 || !profiles) return;
    uint8_t *tag = reinterpret_cast<uint8_t *>(profiles + 0x7b00u * user + 0xac0);
    for (int i = 0; i < 4; ++i)
        if (tag[i] == 0x5c) tag[i] = 0x20;
}

U3X_FN void reset_char_handle(uintptr_t base) {
    const uintptr_t mgr = base + IMG_CHAR_MGR;
    if (at<uint32_t>(mgr + 0x2c)) return;
    at<uint32_t>(mgr + 0x2c) = SYM_CHAR;
    at<uint64_t>(mgr + 0x30) = 0;
    at<int32_t>(mgr + 0x28) = -1;
}

U3X_FN void request_net_level(uintptr_t base, void *s) {
    const uintptr_t find = native(s, N_FIND);
    if (!find || !native(s, N_HASH) || !native(s, N_REQUEST)) return;
    if (game_call<void *>(find, reinterpret_cast<void *>(base + IMG_LEVEL_MGR), SID_NET)) return;
    request_level(base, s, txt_net, SID_NET, 0, 0x0a);
}

// download_state = EC101 as the profile load left it
U3X_FN void profile_failed(uintptr_t base, void *s, uint32_t download_state) {
    ext_eb()[150] = 8;
    u3h_so_note(txt_profile_failed, nullptr, static_cast<int32_t>(download_state), nullptr);
    // M7: leave multiplayer, then the back page, then the dialog over it
    u3x_net_shutdown_do(base, s);
    if (field<uintptr_t>(s, S_SHOW_PAGE)) u3h_show(base, s, u3h_k01_back_page(), 1);
    u3x_online_failed(base, s);
}

U3X_FN void emblem_step(uintptr_t base, void *s) {
    if (u3h_emb_netinit(base, s)) return;
    const uintptr_t fn = native(s, N_EMBLEM_FILL);
    if ((field<uint32_t>(s, S_SWITCH2) & 0x40000000u) || !fn) return;
    at<uint8_t>(base + IMG_EMBLEM) = 1;   // M8
    game_call<void>(fn, reinterpret_cast<void *>(base + IMG_EMBLEM));
}

// ---- 6.1 boot-level release
U3X_FN void release_boot_levels(uintptr_t base, void *s) {
    uint32_t *l = lw();
    uint32_t *b = bw();
    int32_t count = 0;
    const uint8_t *list = boot_list(s, &count);
    if (!list) {
        l[2] = 0xffffffffu;
    } else {
        l[2] = static_cast<uint32_t>(count);
        const uint8_t *records = rd<const uint8_t *>(list, 8);
        const bool remove = !(b[2] & 1);
        uint32_t found = 0, removed = 0;
        if (ptr_ok(records)) {
            const int n = handled_limit(count);
            for (int k = 0; k < n; ++k) {   // O1: list order; membership before this name's own removal
                const char *name = boot_name(records, k);
                if (!name) continue;
                const uint32_t sid = u3h_crc_sid(name);
                if (k < 8) l[3 + k] = sid;
                if (level_wanted(base, sid)) found |= 1u << k;
                if (remove) removed += static_cast<uint32_t>(u3h_stage_unwant(base, sid));
            }
        }
        l[11] = found;
        if (remove) {
            b[0] += removed;
            if (removed) b[4] = 1;
        }
    }
    // O1: proto package and title levels after all boot names
    if (b[2] & 2) b[3] += static_cast<uint32_t>(u3h_stage_unwant(base, SID_PROTO));
    u3x_title_unwant(base, s);
    l[0] += 1;
}

// ---- 6.2 boot-level return
U3X_FN void return_boot_levels(uintptr_t base, void *s) {
    uint32_t *b = bw();
    if (!b[4]) return;
    b[4] = 0;
    if (!native(s, N_HASH) || !native(s, N_REQUEST)) return;
    int32_t count = 0;
    const uint8_t *list = boot_list(s, &count);
    if (!list) return;
    const uint8_t *records = rd<const uint8_t *>(list, 8);
    if (!ptr_ok(records)) return;
    const int n = handled_limit(count);
    for (int k = 0; k < n; ++k) {   // O2: list order; each test sees the requests made before it
        const char *name = boot_name(records, k);
        if (!name) continue;
        const uint32_t sid = u3h_crc_sid(name);
        if (level_wanted(base, sid)) continue;
        request_level(base, s, name, sid, 4, 3);
        b[1] += 1;
    }
}

// ---- 6.3 / 6.4 stage tick
U3X_FN void stage_tick(uintptr_t base, void *s) {
    if (u3x_mp_lan_or_online(base)) {
        stage_on(base, s);
        return;
    }
    stage_release(base, s);
    camera_hand_back(s);
}

// ---- 6.6 main network start
U3X_FN void main_start(uintptr_t base, void *s) {
    // M1: pool set-up before anything else
    if (!game_call<int>(field<uintptr_t>(s, S_POOL_SETUP), base)) {
        field<uint32_t>(s, S_PHASE) = 4;
        field<uint32_t>(s, S_ERROR) = 3;
        u3h_k43_step(base, 5);
        return;
    }

    // M2: the three bytes first
    const int lan = u3h_onb_lan_flag();
    at<uint8_t>(base + IMG_LAN) = static_cast<uint8_t>(lan);
    at<uint8_t>(base + IMG_MP_ON) = 1;
    at<uint8_t>(base + IMG_STORE) = 1;

    // M3: profile name, then the account name over it
    copy_profile_name(base, s);
    u3h_onp_name_apply(base);
    fix_clan_tag(base);
    u3h_ngm_init(base);
    u3x_netinit_services(base, s);

    // M4: allocators, clock and abort flag before the session preparation
    if (!(field<uint32_t>(s, S_SWITCH) & 8)) g39p3::fill_net_allocators(base, s);
    g39p3::set_net_clock(base, s);
    at<uint8_t>(base + IMG_ABORT) = 0;
    reset_char_handle(base);
    if (const uintptr_t prep = native(s, N_SESSION_PREP))
        game_call<void>(prep, reinterpret_cast<void *>(base + IMG_SESSION));

    request_net_level(base, s);
    u3x_net_init_levels(base, s);
    u3h_cin_netinit(base, s);

    // M5: backend after all of the above; M6: profile, then the fail check
    if (lan) u3h_lnb_netinit(base, s);
    else u3h_onb_netinit(base, s);
    u3h_mp_profile_start(base, s);
    const uint32_t download_state = ec101();

    // M9: a second local player's profile is made out of player 1's, which the load has just filled. Asked only now,
    // because the LAN backend start may be what signs that player in.
    if (::u3x_split_screen(base)) ::split_entry::u3x_guest_profile(base, true);

    if (u3h_onp_fail_take()) {
        profile_failed(base, s, download_state);
        u3h_k43_step(base, 43);
        return;
    }
    emblem_step(base, s);
    u3h_k43_step(base, 44);
    field<uint32_t>(s, S_PHASE) = 2;
}

}  // namespace g39_startup

// ---- the four entry points
extern "C" U3X_FN void u3x_net_init_levels(uintptr_t base, void *s) { g39_startup::release_boot_levels(base, s); }
extern "C" U3X_FN void u3x_net_shutdown_levels(uintptr_t base, void *s) { g39_startup::return_boot_levels(base, s); }
extern "C" U3X_FN void u3x_stage_tick(uintptr_t base, void *s) { g39_startup::stage_tick(base, s); }
namespace g39p3 {
U3X_FN void netinit_main(uintptr_t base, void *s) { g39_startup::main_start(base, s); }
}  // namespace g39p3
