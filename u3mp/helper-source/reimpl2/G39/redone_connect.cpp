// connect-progress: the work behind the Connecting page, from the Play Online press to the network start.
//
// A start begins in u3x_begin_startup. From then on the startup tick calls g39p3::netinit_step once per drawn frame of
// the page, and each call does one small piece of the work, in this order:
//
//   live (online, U3MP_CONNECT_WORK on)                   not live (LAN play, or the switch off)
//   -----------------------------------------------------------------------------------------------------------
//   1. fresh sign-in at the game server                   1. a sync that an earlier start left running ends
//   2. level data sync, followed to its result
//   3. the press's sign-in check, the player's sign-in    2. the same
//   4. net script module loaded, or exchanged when the    3. the same; the main stage follows in the very
//      sync has written a newer file                         frame that has the module in place
//   5. level list, then actor list, one entry per frame
//   6. one frame "live data done"
//   7. main stage
//
// Existing code, not defined here: u3x_startup_tick (the caller; it counts the startup ticks) and g39p3::netinit_main
// (the main stage).

// ---- functions of other groups
extern "C" {
int u3h_level_sync(int op, uint32_t *step, char *note, uint32_t cap);
int u3h_onb_lan_flag(void);
int u3h_onb_signin_wait(uintptr_t base, void *s);
int u3h_register_lobby_click(uintptr_t base);
int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
int u3h_srv_again(int op);
int u3x_signin_possible(uintptr_t base, void *s);
uint32_t u3h_k01_back_page(void);
void u3h_k43_step(uintptr_t base, uint32_t v);
void u3h_so_note(const char *a, const char *name, int32_t v, const char *b);
void u3h_toast(const char *text);
void u3x_cg_load(void *s);
void u3x_pv_load(void *s);
}

namespace g39p3 {

// The main stage (existing code): sets up the whole network state, writes P and the startup phase itself.
U3X_FN void netinit_main(uintptr_t base, void *s);

// Private to this part: a namespace of its own, so that the names cannot meet other g39p3 code.
namespace connect_progress {

// ---- fields of the helper's state object
constexpr uintptr_t S_PROFILE_COUNT = 128;
constexpr uintptr_t S_PROFILE_SEL = 132;   // counted from 1
constexpr uintptr_t S_SHOW_PAGE = 648;     // only tested for null, never called
constexpr uintptr_t S_SYM_LOOKUP = 656;
constexpr uintptr_t S_MODULE_LOAD = 664;
constexpr uintptr_t S_PHASE = 680;
constexpr uintptr_t S_ERROR = 684;
constexpr uintptr_t S_TICKS = 688;         // counted by the tick, only cleared here

constexpr uint32_t PHASE_IDLE = 0;
constexpr uint32_t PHASE_WORK = 1;         // a start runs: the work of this part
constexpr uint32_t PHASE_ERROR = 4;
constexpr uint32_t ERR_NO_PAGE = 1;
constexpr uint32_t ERR_NO_MODULE = 2;

// ---- the game image
constexpr uintptr_t G_LOADER_STEP = 0x11f7f40;      // (1): one piece of the loader's pending work
constexpr uintptr_t G_MODULE_RELEASE = 0x11f8740;   // (module, 0): gives one reference back
constexpr uintptr_t G_LOADED_MODULES = 0x1b3aea8;   // address of the head of the loader's ring
constexpr uintptr_t RECORD_MODULE = 0x10;
constexpr uintptr_t RECORD_REFERENCES = 0x24;

constexpr uint32_t PAGE_CONNECTING = 0x9e1863b1u;
constexpr uint32_t MODULE_NET = 0x4240ef2eu;
constexpr uint32_t MODULE_NET_TAG = 0x12u;
constexpr uint32_t SYM_NET_MODULE = 0xbd3bb3b9u;    // has data while the net script module is in memory
constexpr uint32_t SYM_LEVEL_LIST = 0x4e45f19fu;
constexpr uint32_t SYM_ACTOR_LIST = 0x5a4731d2u;
constexpr uintptr_t LIST_COUNT = 0;
constexpr uintptr_t LIST_ENTRIES = 8;

using SymLookup = const void *const *(*)(uint32_t symbol);
using ModuleLoad = void (*)(uint32_t module, uint32_t *tag);

// ---- the runtime's level data sync. Only the exact answer means yes: an older runtime answers every query like a poll
constexpr int SYNC_START = 0;
constexpr int SYNC_POLL = 1;
constexpr int SYNC_OWN_EXCHANGE = 2;    // tells it that this helper exchanges the net script module by itself
constexpr int SYNC_NEW_LOADED = 3;      // tells it that the module now comes from its newer file
constexpr int SYNC_NEWER_FILE = 4;      // asks whether the module in memory is older than its file
constexpr int SYNC_IMPORT_OLD = 5;      // asks whether the player's own import is out of date

constexpr int SYNC_RUNNING = 0;
constexpr int SYNC_KEPT = 2;
constexpr int SYNC_RESTART = 3;
constexpr int SYNC_RELOAD = 4;
constexpr int SYNC_AVAILABLE = 16;
constexpr int SYNC_UPDATE_DUE = 17;

constexpr uint32_t NOTE_SIZE = 160;

// ---- limits
constexpr uint32_t SERVER_FRAMES_MAX = 900;   // held for the fresh server sign-in, the frame of the request included
constexpr uint32_t UNLOAD_FRAMES_MAX = 600;   // given to a released module (LOG_NOT_UNLOADED names the number)

constexpr uint32_t CONNECT_WORK_OFF = 0x200u;   // in ext_eb()[3]

// ---- values of the bar (P). The page's caption is "Syncing Level Data..." from 8 to 18.
constexpr uint32_t BAR_SPINNER = 0;
constexpr uint32_t BAR_MODULE = 7;
constexpr uint32_t BAR_LEVELS_FIRST = 8;
constexpr uint32_t BAR_LEVELS_LAST = 18;
constexpr uint32_t BAR_ACTORS_FIRST = 19;
constexpr uint32_t BAR_ACTORS_LAST = 29;
constexpr uint32_t BAR_LIVE_DONE = 36;

// ---- texts
constexpr int32_t NO_NUMBER = -1;   // u3h_so_note leaves a negative number out
U3X_RO const char LOG_EXCHANGE[] = "the sync changed dc1/ps4/net.bin after the game had loaded it (a LAN game): "
                                   "the net script module is loaded again";
U3X_RO const char LOG_IN_USE[] = "the sync changed dc1/ps4/net.bin after the game had loaded it; "
                                 "the old net script module stays (references: ";
U3X_RO const char LOG_IN_USE_END[] = "): restart needed";
U3X_RO const char LOG_NOT_UNLOADED[] = "the old net script module was released but did not unload within 600 frames: "
                                       "restart needed";
U3X_RO const char TOAST_START_AGAIN[] = "New level data from the server is in place: "
                                        "start the game again to play online.";

// ---- private memory
enum class Stage : uint32_t {
    SignIn,   // everything up to the frame in which the player is signed in (F in the description)
    Unload,   // the released net script module is given time to leave memory
    Levels,   // level entries, one per frame
    Actors,   // actor entries, one per frame, then the frame "live data done"
    Main,     // the main stage is next
    Over,     // the main stage was called: nothing more in this start
};
enum class Sync : uint32_t { NotStarted, Running, Over };

// One start. Begin sets it back to zero: nothing done, nothing shown.
struct Start {
    Stage stage;
    Sync sync;
    uint32_t server_frames;   // frames held for the fresh server sign-in; SERVER_FRAMES_MAX once that is over
    uint32_t unload_frames;   // frames given to a released module
    uint32_t entries;         // entries of the current list that had their frame
    uint32_t highest;         // highest value a live start has asked for, which is what its bar shows
};
U3X_BSS Start g_start;

// What outlasts a start. Zero when the helper is loaded.
enum class OldModule : uint32_t {
    None,
    Leaving,   // released by this helper and not seen gone yet
    Stuck,     // could not be exchanged: no online play until the program is opened again
};
struct Kept {
    OldModule old_module;
    uint32_t check_asked;     // the press has left its sign-in check to the next start
};
U3X_BSS Kept g_kept;

[[gnu::always_inline]] inline uint32_t &field(void *s, uintptr_t off) {
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(s) + off);
}

// ---- the kind of start, asked anew in every frame until the module is in place
[[gnu::always_inline]] inline bool online() { return !u3h_onb_lan_flag(); }
[[gnu::always_inline]] inline bool work_switch_on() { return !(ext_eb()[3] & CONNECT_WORK_OFF); }
[[gnu::always_inline]] inline bool live() { return online() && work_switch_on(); }

[[gnu::always_inline]] inline int sync_op(int op) { return u3h_level_sync(op, nullptr, nullptr, 0); }

// The bar of a live start shows the highest value asked for so far, so it never runs back. The value is kept here and
// not read back from P, which is not written while U3MP_CONNECT_STEPS is off.
U3X_FN void ask_bar(uintptr_t base, uint32_t value) {
    if (value > g_start.highest) g_start.highest = value;
    u3h_k43_step(base, g_start.highest);
}

// The start ends before there is any network state: back to the menu page the player came from.
U3X_FN void end_early(uintptr_t base, void *s) {
    field(s, S_PHASE) = PHASE_IDLE;   // first: other menu code asks whether a start still runs
    if (rd<const void *>(s, S_SHOW_PAGE)) u3h_show(base, s, u3h_k01_back_page(), 1);
}

U3X_FN void refuse_online(uintptr_t base, void *s) {
    u3h_toast(TOAST_START_AGAIN);
    end_early(base, s);
}

// ---- up to the player's sign-in: the pieces answer true when they use the frame up

// Live: asks the game server once per start for a fresh sign-in and holds the start while that runs.
U3X_FN bool server_sign_in_holds() {
    if (g_start.server_frames == SERVER_FRAMES_MAX) return false;
    const bool first = g_start.server_frames == 0;
    const bool runs = u3h_srv_again(first ? 1 : 0) != 0;
    g_start.server_frames = runs ? g_start.server_frames + 1 : SERVER_FRAMES_MAX;
    return runs;
}

// Live: one look at the running sync. Its result decides whether the start goes on.
U3X_FN void poll_sync(uintptr_t base, void *s) {
    uint32_t step = 0;   // the runtime may give neither a step nor a note
    char note[NOTE_SIZE];
    note[0] = 0;
    const int result = u3h_level_sync(SYNC_POLL, &step, note, NOTE_SIZE);
    ask_bar(base, step);
    if (result == SYNC_RUNNING) return;

    g_start.sync = Sync::Over;
    const bool kept = result == SYNC_KEPT;
    const bool unusable = result == SYNC_RESTART || (kept && sync_op(SYNC_IMPORT_OLD) == SYNC_UPDATE_DUE);
    if (unusable || (kept && note[0])) u3h_toast(note);
    if (unusable) {
        end_early(base, s);
        return;
    }
    u3x_pv_load(s);   // the sync has put a new values file in place
    u3x_cg_load(s);
}

// Live: starts the sync and follows it to its result.
U3X_FN bool sync_holds(uintptr_t base, void *s) {
    if (g_start.sync == Sync::Over) return false;
    if (g_start.sync == Sync::Running) {
        poll_sync(base, s);
        return true;
    }
    sync_op(SYNC_OWN_EXCHANGE);   // before the start: the runtime judges a changed module file by it
    const bool runs = sync_op(SYNC_START) == SYNC_RUNNING;
    g_start.sync = runs ? Sync::Running : Sync::Over;
    return runs;
}

// Not live: a sync that an earlier start left behind still writes files which this start is about to read.
[[gnu::always_inline]] inline bool old_sync_holds() { return sync_op(SYNC_POLL) == SYNC_RUNNING; }

// One frame up to the sign-in. True: the player is signed in and the frame goes on with the module.
U3X_FN bool signed_in(uintptr_t base, void *s) {
    if (live() ? server_sign_in_holds() || sync_holds(base, s) : old_sync_holds()) return false;

    const bool check = g_kept.check_asked != 0;   // settled by the first start that gets here, LAN play drops it
    g_kept.check_asked = 0;
    if (check && online() && !u3x_signin_possible(base, s)) return false;   // it has closed the start itself

    return u3h_onb_signin_wait(base, s) == 0;   // otherwise not yet, or it has closed the start itself
}

// ---- the net script module

// The data of a net script symbol, or null.
U3X_FN const void *symbol_data(void *s, uint32_t symbol) {
    const SymLookup lookup = rd<SymLookup>(s, S_SYM_LOOKUP);
    const void *const *const slot = lookup ? lookup(symbol) : nullptr;
    return slot ? *slot : nullptr;
}

[[gnu::always_inline]] inline bool module_in_memory(void *s) { return symbol_data(s, SYM_NET_MODULE) != nullptr; }

// False: the module did not come into memory, and the start has failed.
U3X_FN bool load_module(void *s) {
    const ModuleLoad load = rd<ModuleLoad>(s, S_MODULE_LOAD);
    uint32_t tag = MODULE_NET_TAG;
    if (load) load(MODULE_NET, &tag);
    if (module_in_memory(s)) return true;
    field(s, S_ERROR) = ERR_NO_MODULE;
    field(s, S_PHASE) = PHASE_ERROR;
    return false;
}

// Loads the module from its newer file, or again after this helper had released it, and tells the runtime.
U3X_FN bool load_new_module(void *s) {
    g_kept.old_module = OldModule::None;   // also when the load fails: nothing of the old module is left
    if (!load_module(s)) return false;
    sync_op(SYNC_NEW_LOADED);
    return true;
}

// The reference count in the loader's record of a module; 0 without a record.
U3X_FN int32_t module_references(uintptr_t base, uint32_t module) {
    const void *const head = at<const void *>(base + G_LOADED_MODULES);
    if (!head) return 0;
    for (const void *r = rd<const void *>(head, 0); r && r != head; r = rd<const void *>(r, 0))
        if (rd<uint32_t>(r, RECORD_MODULE) == module) return rd<int32_t>(r, RECORD_REFERENCES);
    return 0;
}

// The frame in which the player is signed in (F). True: the module is in place.
U3X_FN bool find_module(uintptr_t base, void *s) {
    const bool in_memory = module_in_memory(s);
    if (g_kept.old_module == OldModule::Leaving) return !in_memory && load_new_module(s);   // left by an earlier start

    const bool is_online = online();
    if (is_online && g_kept.old_module == OldModule::Stuck) {
        refuse_online(base, s);
        return false;
    }
    const bool newer_file = is_online && sync_op(SYNC_NEWER_FILE) == SYNC_RELOAD;
    if (!in_memory) return newer_file ? load_new_module(s) : load_module(s);
    if (!newer_file) return true;

    // The old module can only be exchanged while the reference of the script load is the only one.
    const int32_t references = module_references(base, MODULE_NET);
    if (references != 1) {
        u3h_so_note(LOG_IN_USE, nullptr, references, LOG_IN_USE_END);
        g_kept.old_module = OldModule::Stuck;
        refuse_online(base, s);
        return false;
    }
    u3h_so_note(LOG_EXCHANGE, nullptr, NO_NUMBER, nullptr);
    game_call<void>(base + G_MODULE_RELEASE, MODULE_NET, uint32_t{0});   // any other second value blocks the game
    g_kept.old_module = OldModule::Leaving;
    return false;
}

// Each frame after that while the released module leaves memory. True: the module is in place.
U3X_FN bool unload_module(uintptr_t base, void *s) {
    game_call<void>(base + G_LOADER_STEP, uint32_t{1});
    if (!module_in_memory(s)) return load_new_module(s);
    if (++g_start.unload_frames < UNLOAD_FRAMES_MAX) return false;

    u3h_so_note(LOG_NOT_UNLOADED, nullptr, NO_NUMBER, nullptr);
    g_kept.old_module = OldModule::Stuck;
    if (!online()) return true;   // LAN play goes on with the old module
    refuse_online(base, s);
    return false;
}

// ---- from the sign-in to the network start

U3X_FN void main_stage(uintptr_t base, void *s) {
    g_start.stage = Stage::Over;   // whatever phase it leaves, it is called once per start
    netinit_main(base, s);
}

// A frame that works on the module, `first` in the one of the sign-in. The frame that has it in place settles whether
// the start is live: then the lists follow in the next frames, otherwise the main stage at once.
U3X_FN void module_frame(uintptr_t base, void *s, bool first) {
    if (live())
        ask_bar(base, BAR_MODULE);
    else
        u3h_k43_step(base, BAR_SPINNER);

    g_start.stage = Stage::Unload;
    if (!(first ? find_module(base, s) : unload_module(base, s))) return;   // still leaving, or the start is over
    if (live())
        g_start.stage = Stage::Levels;
    else
        main_stage(base, s);
}

// The entry count of a live-data list; 0 when the list or its entries are missing.
U3X_FN uint32_t list_count(void *s, uint32_t list) {
    const void *const record = symbol_data(s, list);
    return record && rd<const void *>(record, LIST_ENTRIES) ? rd<uint32_t>(record, LIST_COUNT) : 0;
}

// Takes in the next entry of a list; false when none is left. The bar goes from `low` to `high` in even steps and is at
// `high` with the last entry, not before.
U3X_FN bool take_entry(uintptr_t base, void *s, uint32_t list, uint32_t low, uint32_t high) {
    const uint32_t count = list_count(s, list);
    if (g_start.entries >= count) return false;
    const uint64_t done = ++g_start.entries;
    ask_bar(base, low + static_cast<uint32_t>(done * (high - low) / count));
    return true;
}

U3X_FN void step(uintptr_t base, void *s) {
    switch (g_start.stage) {
    case Stage::SignIn:
        if (signed_in(base, s)) module_frame(base, s, true);
        return;
    case Stage::Unload:
        module_frame(base, s, false);
        return;
    case Stage::Levels:   // also over when a sync that converted something has brought the bar to the end of this part
        if (g_start.highest < BAR_LEVELS_LAST &&
            take_entry(base, s, SYM_LEVEL_LIST, BAR_LEVELS_FIRST, BAR_LEVELS_LAST))
            return;
        g_start.stage = Stage::Actors;
        g_start.entries = 0;
        [[fallthrough]];
    case Stage::Actors:
        if (take_entry(base, s, SYM_ACTOR_LIST, BAR_ACTORS_FIRST, BAR_ACTORS_LAST)) return;
        ask_bar(base, BAR_LIVE_DONE);
        g_start.stage = Stage::Main;
        return;
    case Stage::Main:
        main_stage(base, s);
        return;
    case Stage::Over:
        return;
    }
}

U3X_FN void begin(uintptr_t base, void *s) {
    const uint32_t profile = field(s, S_PROFILE_SEL);
    if (field(s, S_PHASE) != PHASE_IDLE) return;
    if (profile < 1 || profile > field(s, S_PROFILE_COUNT)) return;
    if (!rd<const void *>(s, S_SHOW_PAGE)) return;

    // Everything is in place before the page opens: the page reads it.
    g_start = Start{};
    field(s, S_ERROR) = 0;
    field(s, S_TICKS) = 0;
    field(s, S_PHASE) = PHASE_WORK;
    u3h_k43_step(base, BAR_SPINNER);
    u3h_register_lobby_click(base);
    if (!u3h_show(base, s, PAGE_CONNECTING, 0)) {
        field(s, S_PHASE) = PHASE_IDLE;
        field(s, S_ERROR) = ERR_NO_PAGE;
    }
}

}  // namespace connect_progress

// Called by the startup tick, once per drawn frame of the Connecting page, in startup phase 1 only.
U3X_FN void netinit_step(uintptr_t base, void *s) { connect_progress::step(base, s); }

}  // namespace g39p3

// Play Online (or LAN play) was chosen: opens the Connecting page and begins a start.
extern "C" U3X_FN void u3x_begin_startup(uintptr_t base, void *s) { g39p3::connect_progress::begin(base, s); }

// The press, without a sign-in: 1 when a start has a level data sync to do first, which needs no account.
extern "C" U3X_FN int u3x_sync_first(void) {
    namespace part = g39p3::connect_progress;
    return part::work_switch_on() && part::sync_op(part::SYNC_OWN_EXCHANGE) == part::SYNC_AVAILABLE;
}

// The press: `on` leaves its sign-in check to the start that follows, 0 takes that back.
extern "C" U3X_FN void u3x_signin_recheck(int on) { g39p3::connect_progress::g_kept.check_asked = on != 0; }

// The sign-in wait: non-zero once the bar of this start has moved, so that it does not put the spinner back.
extern "C" U3X_FN int u3x_bar_moved(void) { return g39p3::connect_progress::g_start.highest != 0; }
