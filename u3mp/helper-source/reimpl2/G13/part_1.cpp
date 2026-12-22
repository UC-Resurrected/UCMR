// G13 part 1: how online play is entered and initialised. Play Online menu action, LAN chosen, the sign-in wait of
// the multiplayer startup and the backend object's setup.
// Written from the behaviour description spec/G13_online_backend_in.md (sections 4.1 to 4.6).

extern "C" {
// the C part and other groups (spec 2.3)
int u3h_onb_shell_route(uintptr_t base);
int u3h_online_config(void *s);
int u3h_online_cfg_ok(void);
int32_t u3h_online_status(void);
int u3h_smn_up(void);
int u3h_rc_signing_in(void);
int32_t u3h_rc_state(void);
const char *u3h_rc_state_name(void);   // v7.312
int u3h_rp_settings(void);             // v7.312
int u3x_sync_first(void);              // v7.312: G39 part 3
void u3x_signin_recheck(int on);       // v7.312: G39 part 3
int u3x_bar_moved(void);               // v7.312: G39 part 3
int u3x_lso_active(void);              // the launcher has the account signed out (end of the file)
const char *u3x_lso_why(void);         // v7.312: its reason
int u3h_rc_server_ready(void);
int u3h_srv_retry_pending(void);
uint32_t u3h_profile_state(int *has_memory);
int u3h_onp_pending(void);
void u3h_profile_retry(void);
int u3h_offline_ok(void);
void u3h_go_offline(void);
void u3h_set_onb_mode(int mode);
int u3h_onb_mode_get(void);
int u3h_k01_play_online(uintptr_t base, void *s);
void u3h_k01_lan(void);
uint32_t u3h_k01_back_page(void);
int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
void u3x_online_failed(uintptr_t base, void *s);
void u3h_so_note(const char *a, const char *name, int32_t v, const char *b);
void u3h_onp_name_apply(uintptr_t base);
void u3h_k43_step(uintptr_t base, uint32_t v);
void *u3h_onb_object(void);
void **u3h_onb_vt(void);
void u3x_onb_vtable(void);
void u3h_onb_addr_reset(void);

// v7.254 svc hooks block (services 2 R11, sub 38)
void u3x_svc_signin_popup(uintptr_t base);
int u3x_svc_signin_failed(void);
// this part
void u3x_play_online(uintptr_t base, void *s);
void u3x_lan_chosen(void);
int u3x_signin_wait(uintptr_t base, void *s);
void *u3x_onb_setup(uintptr_t base);
}

namespace g13_p1 {

// game data (image offsets)
constexpr uintptr_t LOCAL_CLOCK = 0x17b4ba4;      // s32, ticks of 1/300 second
constexpr uintptr_t MENU_UI_STATE = 0x17bd080 + 8;
constexpr uintptr_t OWN_NAME = 0x17d6010;         // 0x24 bytes
constexpr uintptr_t SPLIT_COOP = 0x17d6065;
constexpr uintptr_t LAN_BACKEND = 0x17dd758;
constexpr uintptr_t ONLINE_BACKEND = 0x17dd760;
constexpr uintptr_t SESSION_MANAGER = 0x17dd768;

constexpr uint32_t NAME_SIZE = 0x24;
constexpr uint32_t BACKEND_SIZE = 0x1060;
constexpr uint32_t PAGE_CHOOSE_PROFILE = 0x4608c1ad;

// state object fields
constexpr uintptr_t S_PROFILE_COUNT = 128, S_PROFILE_SELECTED = 132, S_PROFILE_NAMES = 136, S_SHOW_PAGE = 648,
                    S_STARTUP_PHASE = 680;

// eb[] words
constexpr int EB_OBJECT = 128, EB_SETUPS = 129, EB_STARTUP = 150, EB_WAIT_CALLS = 151;

// v7.312: the note names the state the sign-in was in (it said "no sign-in settings" while the launcher's were there)
U3X_RO static const char NOTE_NOT_SIGNED_IN[] =
    "Play Online stopped (No connection found): not signed in and no sign-in running (RPCN: ";
U3X_RO static const char NOTE_FROM_LAUNCHER[] = "; sign-in settings from the launcher)";
U3X_RO static const char NOTE_FROM_FILE[] = "; sign-in settings from u3-rpcn.cfg)";
U3X_RO static const char NOTE_NO_ACCOUNT[] = "; no sign-in settings)";
U3X_RO static const char NOTE_LAUNCHER_OUT[] =
    "Play Online stopped (No connection found): the launcher is not signed in: ";
U3X_RO static const char NOTE_NO_MATCHMAKING[] = "Play Online stopped (No connection found): online play is switched off";
U3X_RO static const char NOTE_PROFILE_RETRY[] =
    "Play Online: the profile download failed earlier; Play Online pressed again: one new download (as PS3)";
U3X_RO static const char NOTE_TIMED_OUT[] =
    "Play Online stopped (No connection found): sign-in not finished in time, RPCN state ";

// kept between calls, zero when the helper is loaded
U3X_BSS static int32_t wait_start;    // clock when the current wait began
U3X_BSS static int32_t wait_last;     // clock at the last wait call
U3X_BSS static int32_t retry_asked;   // clock when the profile retry was last asked
U3X_BSS static uint8_t retry_step;    // v7.252: 0 none this wait, 1 asked, 2 the new download is running

[[gnu::always_inline]] inline bool matchmaking_on() { return (ext_eb()[0] & 0x10u) != 0; }

// ticks from `then` to `now`, as a signed 32-bit difference
[[gnu::always_inline]] inline int32_t ticks_since(int32_t now, int32_t then) {
    return static_cast<int32_t>(static_cast<uint32_t>(now) - static_cast<uint32_t>(then));
}

// v7.312: why Play Online cannot sign in, for the log (no values)
U3X_FN static void note_not_signed_in() {
    // the launcher refused its session (its sign-out notice): its reason
    if (u3x_lso_active()) {
        u3h_so_note(NOTE_LAUNCHER_OUT, nullptr, -1, u3x_lso_why());
        return;
    }
    const int from = u3h_rp_settings();
    u3h_so_note(NOTE_NOT_SIGNED_IN, u3h_rc_state_name(), -1,
                from == 1 ? NOTE_FROM_LAUNCHER : from == 2 ? NOTE_FROM_FILE : NOTE_NO_ACCOUNT);
}

// the press's sign-in check: settings of the old server table, the RPCN session up, or a sign-in under way
U3X_FN static bool signin_coming(void *s) {
    return u3h_online_config(s) || u3h_smn_up() == 1 || u3h_rc_signing_in();
}

U3X_FN static void copy_bytes(uint8_t *to, const uint8_t *from, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) to[i] = from[i];
}

// the selected profile's name becomes the own network name: at most 16 characters and one NUL
U3X_FN static void apply_profile_name(uintptr_t base, const void *s) {
    const uint32_t selected = rd<uint32_t>(s, S_PROFILE_SELECTED);
    if (selected == 0 || selected > rd<uint32_t>(s, S_PROFILE_COUNT)) return;
    const char *profile = static_cast<const char *>(s) + S_PROFILE_NAMES + 64 * static_cast<uintptr_t>(selected - 1);
    char *own = &at<char>(base + OWN_NAME);
    int n = 0;
    while (n < 16 && profile[n]) { own[n] = profile[n]; ++n; }
    own[n] = 0;
}

}  // namespace g13_p1

extern "C" {

// 4.1 the Play Online menu action
U3X_FN void u3x_play_online(uintptr_t base, void *s) {
    using namespace g13_p1;
    const uint32_t ui_state = at<uint32_t>(base + MENU_UI_STATE);
    if (ui_state == 7 || ui_state == 8) return;   // the menu is changing pages
    // v7.270: Play Online is already starting (startup phase 1 or 2, its Connecting page is open): a second press
    // changes nothing (the startup would refuse it and the profile page would open)
    const uint32_t startup = rd<uint32_t>(s, S_STARTUP_PHASE);
    if (startup == 1 || startup == 2) return;
    if (u3h_onb_shell_route(base)) return;

    bool possible = matchmaking_on() && signin_coming(s);
    // v7.312: with a sync, the server's data comes first, whatever the sign-in is doing: the startup syncs, then runs
    // this same check (u3x_signin_possible)
    const bool sync_first = !possible && matchmaking_on() && u3x_sync_first();
    u3x_signin_recheck(sync_first);
    if (sync_first) possible = true;
    if (possible) {
        u3h_set_onb_mode(1);
    } else if (u3h_offline_ok()) {
        u3h_go_offline();
    } else {
        if (!matchmaking_on()) u3h_so_note(NOTE_NO_MATCHMAKING, nullptr, -1, nullptr);
        else note_not_signed_in();
        u3x_online_failed(base, s);
        return;
    }

    at<uint8_t>(base + SPLIT_COOP) = 0;
    if (u3h_k01_play_online(base, s)) return;     // the shortcut started the startup itself
    if (rd<const void *>(s, S_SHOW_PAGE)) u3h_show(base, s, PAGE_CHOOSE_PROFILE, 0);
}

// v7.312: the press's sign-in check after the startup's sync: 1 = go on (signed in or signing in, or the offline lobby),
// 0 = the startup has ended with the failure note and dialog, as the press would have
U3X_FN int u3x_signin_possible(uintptr_t base, void *s) {
    using namespace g13_p1;
    if (signin_coming(s)) return 1;
    if (u3h_offline_ok()) {
        ext_eb()[EB_STARTUP] = 7;
        u3h_go_offline();
        return 1;
    }
    note_not_signed_in();
    ext_eb()[EB_STARTUP] = 3;
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(s) + S_STARTUP_PHASE) = 0;
    if (rd<const void *>(s, S_SHOW_PAGE)) u3h_show(base, s, u3h_k01_back_page(), 1);
    u3x_online_failed(base, s);
    return 0;
}

// 4.2 the player chose LAN play
U3X_FN void u3x_lan_chosen(void) {
    u3h_set_onb_mode(0);
    u3h_k01_lan();
}

// 4.3 once per frame in the startup's phase 1: 1 = still waiting, 0 = go on with NetInit, -1 = failed
U3X_FN int u3x_signin_wait(uintptr_t base, void *s) {
    using namespace g13_p1;
    if (u3h_onb_mode_get() != 1 || !matchmaking_on()) return 0;

    apply_profile_name(base, s);
    u3h_onp_name_apply(base);

    // the wait's clock: a wait that was not continued for more than 3 s starts over
    uint32_t *eb = ext_eb();
    const int32_t now = at<int32_t>(base + LOCAL_CLOCK);
    eb[EB_WAIT_CALLS] += 1;
    int has_memory = 0;
    const uint32_t profile = u3h_profile_state(&has_memory);
    if (eb[EB_STARTUP] != 1 || ticks_since(now, wait_last) > 900) {
        eb[EB_STARTUP] = 1;
        wait_start = now;
        retry_step = 0;
        // v7.252 (SPEC-profile-download 3.3, PS3 rule): a Play Online press after a failed download starts one new
        // download; there is no timed retry
        if (profile == 3 && has_memory) {
            retry_asked = now;
            retry_step = 1;
            u3h_profile_retry();
            u3h_so_note(NOTE_PROFILE_RETRY, nullptr, -1, nullptr);
        }
    }
    wait_last = now;
    const int32_t waited = ticks_since(now, wait_start);
    if (retry_step == 1 && profile != 3) retry_step = 2;   // the new download has started
    // v7.254 services 2 R11: the sign-in wait popup ended without a session: stop here, no failure dialog (PS3)
    if (u3x_svc_signin_failed()) {
        eb[EB_STARTUP] = 3;
        *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(s) + S_STARTUP_PHASE) = 0;
        if (rd<const void *>(s, S_SHOW_PAGE)) u3h_show(base, s, u3h_k01_back_page(), 1);
        return -1;
    }

    // signed in, but the profile download has not finished: hold (at most 30 s). A failed download (state 3) stops
    // at once, unless the one new download of this press has not started yet (at most 3 s).
    const bool retry_coming = profile == 3 && retry_step == 1 && ticks_since(now, retry_asked) < 900;
    if ((u3h_online_status() == 2 || u3h_smn_up() == 1) && has_memory && u3h_rc_server_ready() &&
        (profile == 0 || retry_coming) && waited < 9000) {
        // v7.270: the online profile download is server contact before NetInit, which PS3 shows at step 0 (spinner,
        // "Connecting..."); steps 8..18 ("Syncing Level Data...") now stand for the live-data level list only (G39
        // netinit_step). U3MP_CONNECT_WORK=0 (eb[3] bit 9): 8 + one step per 3 s as before.
        const uint32_t steps = static_cast<uint32_t>(waited) / 900;
        // v7.312: not back to step 0 after the sync's steps (the bar never goes back)
        if ((ext_eb()[3] & 0x200u) || !u3x_bar_moved()) u3h_k43_step(base, (ext_eb()[3] & 0x200u) ? 8 + (steps < 10 ? steps : 10) : 0);
        return 1;
    }

    // signed in
    if (u3h_online_status() == 2 || (u3h_smn_up() == 1 && !u3h_onp_pending())) {
        eb[EB_STARTUP] = 2;
        return 0;
    }

    // still coming
    if (((u3h_online_cfg_ok() && u3h_online_status() != 3 && u3h_online_status() != 4) || u3h_smn_up() == 2) &&
        waited < 3000)
        return 1;
    // v7.270 (owner, 29 Nov 2026): no "Signing in..." popup (v7.254 sub 38) in the multiplayer start: the launcher signs
    // in to RPCN and PS3's Play Online goes straight to the Connecting page; while the sign-in still runs, the page's
    // step 0 (spinner, "Connecting...") simply holds
    if ((u3h_rc_signing_in() || (u3h_smn_up() == 1 && u3h_onp_pending())) && waited < 9000) return 1;
    if (u3h_srv_retry_pending() && waited < 45000) return 1;

    // offline lobby instead
    if (u3h_offline_ok()) {
        eb[EB_STARTUP] = 7;
        u3h_go_offline();
        return 0;
    }

    // failed: stop the startup, go back and show the network failure dialog
    eb[EB_STARTUP] = 3;
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(s) + S_STARTUP_PHASE) = 0;
    u3h_so_note(NOTE_TIMED_OUT, nullptr, u3h_rc_state(), nullptr);
    if (rd<const void *>(s, S_SHOW_PAGE)) u3h_show(base, s, u3h_k01_back_page(), 1);
    u3x_online_failed(base, s);
    return -1;
}

// 4.5 builds the online backend object and registers it as the session manager
U3X_FN void *u3x_onb_setup(uintptr_t base) {
    using namespace g13_p1;
    uint32_t *eb = ext_eb();
    eb[EB_SETUPS] += 1;
    u3x_onb_vtable();
    u3h_onb_addr_reset();

    uint8_t *object = static_cast<uint8_t *>(u3h_onb_object());
    for (uint32_t i = 0; i < BACKEND_SIZE; ++i) object[i] = 0;
    *reinterpret_cast<void ***>(object) = u3h_onb_vt();
    *reinterpret_cast<uint64_t *>(object + 0x1058) = base;
    eb[EB_OBJECT] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(object));

    at<void *>(base + LAN_BACKEND) = nullptr;
    at<void *>(base + ONLINE_BACKEND) = object;
    at<void *>(base + SESSION_MANAGER) = object;
    copy_bytes(object + 8, &at<uint8_t>(base + OWN_NAME), NAME_SIZE);
    return object;
}

}  // extern "C"
