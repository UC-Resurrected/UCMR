# G39. Entering and leaving multiplayer, the lobby stage

The code: `../reimpl2/G39/redone_startup.cpp` (the block `g39-startup`), written from this text only. The work of the
Connecting page in front of it is in `G39_connect_progress.md`, the rest of the group in `G39_mp_startup.md`. This text says
what the code must achieve, not how.

## 1. Purpose

The PS4 game still has its multiplayer code but no longer runs the work that switches multiplayer on and off around
the menus. This group supplies four pieces of that work:

- the **main network start**: in one menu frame of the Connecting page it sets the multiplayer network state up
  (flags, the own name, the services, allocators, clock, the LAN or online backend, the player's multiplayer
  profile, emblems) and then lets the startup wait for the "net" level;
- the **boot-level release**: at that start, the story-mode levels requested at game boot are dropped from both want
  lists of the level manager (the title screen's pair of levels as well), freeing their memory for multiplayer;
- the **boot-level return**: when multiplayer ends, those boot levels are requested once more;
- the **lobby stage tick**: while multiplayer is on, the backdrop level behind the lobby menus stays requested,
  visible and drawn, with the lobby camera placed in it; once multiplayer is off the backdrop is dropped.

## 2. What the new code must provide

| Name | Signature | Linkage |
|---|---|---|
| `u3x_net_init_levels` | `void u3x_net_init_levels(uintptr_t base, void *s)` | `extern "C"`, `U3X_FN` |
| `u3x_net_shutdown_levels` | `void u3x_net_shutdown_levels(uintptr_t base, void *s)` | `extern "C"`, `U3X_FN` |
| `u3x_stage_tick` | `void u3x_stage_tick(uintptr_t base, void *s)` | `extern "C"`, `U3X_FN` |
| `netinit_main` | `void netinit_main(uintptr_t base, void *s)` | `U3X_FN`, **not** `extern "C"`, defined directly in `namespace g39p3` |

`base` = load address of the game image (every game address below is `base + offset`); `s` = the helper's state
object (5.5). None of the four returns a value.

The three `extern "C"` names are declared earlier in `u3x_fixes.cpp` and called from the C part. `netinit_main` is
already declared (`U3X_FN void netinit_main(uintptr_t base, void *s);`) inside `namespace g39p3` by existing code;
the part stands inside the group's enclosing namespace, so the definition must be
`namespace g39p3 { U3X_FN void netinit_main(uintptr_t base, void *s) { ... } }`. Put every private helper, constant
and text of the part in a nested namespace of its own (for example `g39p3::start` or a new namespace), because the
names `g39p1`, `g39_part2` and `g39p3` already hold other code of the group.

Callers (unchanged, for context; single-threaded: everything runs on the game thread, no locks):
- `netinit_main`: at most once per startup, from the existing staging code of the Connecting page (5.9); nothing
  else runs after it in that menu frame; on entry the startup phase is 1 and the network script is loaded.
- `u3x_net_init_levels`: from `netinit_main` (the new code) only.
- `u3x_net_shutdown_levels`: from `u3x_stage_tick` (the new code) only.
- `u3x_stage_tick`: from the C part (data-source events of the startup pages; each time a player-list page is
  drawn), and from the existing NetShutdown body (`u3x_net_shutdown_do`).

## 3. Build constraints

- Flags: `--target=x86_64-unknown-elf -std=c++20 -O2 -ffreestanding -fno-builtin -fPIC -mno-sse -mno-red-zone
  -fno-exceptions -fno-rtti -fno-jump-tables -nostdlibinc`; no library, no heap.
- Every function `U3X_FN`; constant texts `U3X_RO` char arrays (no string literals outside them); no static tables
  of game values. No float or double anywhere (this group has no float arithmetic).
- Tools of `process\CONVENTIONS.h`: `rd`, `at`, `ptr_ok`, `game_call`, `u3h_ext`, `ext_eb`.
- Game functions and natives: `game_call<Result>(address, args...)` with the address read from where 5.4 says.
- The 0x18-byte request (5.3) passed to native 41 is a local, aligned to 8 bytes or more; the game reads it only during
  the call.
- The result of a native or of a function pointer is used at its declared width (u32 / int: low 32 bits).

## 4. Existing project functions the new code may call

Declare them exactly as below (C linkage unless noted). All exist and stay unchanged.

```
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
}
namespace g39p3 {
U3X_FN void fill_net_allocators(uintptr_t base, void *s);
U3X_FN void set_net_clock(uintptr_t base, void *s);
}
```

| Function | What it does, for this spec |
|---|---|
| `u3h_crc_sid` | 32-bit id (sid) the game uses for a name text |
| `u3x_level_want_entry` | address of the first level-want-list entry carrying that sid; null when absent or when that list cannot be read. Only the level list is looked at |
| `u3h_stage_unwant` | deletes all entries carrying that sid from the level list and from the actor list, keeping them packed; answer = number deleted |
| `u3x_actor_want` | puts a name on the actor want list unless it is on one already (answer not needed here) |
| `u3x_title_unwant` | drops the title screen's pair of levels from the want lists and records them in LW[1] / LW[15] (5.6) |
| `u3h_multi_all` | keep != 0: holds the session-wide multiplayer packages; keep == 0: releases them |
| `u3h_stage_logout_hold` | non-zero = this tick must not touch the backdrop level; it remembers what it saw on earlier calls |
| `u3h_match_stage_cleanup` | during a match, hides and drops backdrop levels belonging to other maps; `find` / `show` are natives 42 / 45 |
| `u3x_mp_lan_or_online` | non-zero while LAN or online multiplayer is on |
| `u3x_random_stage` | a backdrop level name (31 characters at most) or null; it keeps memory of its picks, so every call has an effect |
| `u3h_k43_step` | sets P (5.1) |
| `u3h_onb_lan_flag` | non-zero when this session uses the LAN backend |
| `u3h_ngm_init` | default match settings of the game's net game manager |
| `u3h_onp_name_apply` | for online play, overwrites the own name with the account name |
| `u3h_cin_netinit` | the films (cinema) part of the network start |
| `u3x_netinit_services` | starts friends, leaderboards and invites |
| `u3h_lnb_netinit` / `u3h_onb_netinit` | start of the LAN / online backend (the online answer is not used) |
| `u3h_mp_profile_start` | puts the chosen multiplayer profile into the game's profile objects; also leaves EC101 (5.6) |
| `u3h_onp_fail_take` | non-zero once after a failed online-profile download; each call resets that mark |
| `u3h_so_note` | writes one line to the session log |
| `u3x_net_shutdown_do` | the NetShutdown body: leaves multiplayer, puts the startup phase to 0, runs `u3x_stage_tick` itself |
| `u3h_show` | opens a menu page; 0 = it did not open |
| `u3h_k01_back_page` | id of the page a startup goes back to |
| `u3x_online_failed` | shows the network-failure dialog |
| `u3h_emb_netinit` | the emblem part of the network start; non-zero = emblem tables are already prepared |
| `g39p3::fill_net_allocators` | lends a general allocator to the game's two unregistered network allocator slots and fills its probe words in `s` |
| `g39p3::set_net_clock` | points the game's network clock (image 0x17c3580) at a clock; reads its own switch |

"Queries" (calls without effect: natives 13, 40 and 42, `u3x_level_want_entry`, `u3x_mp_lan_or_online`,
`u3h_onb_lan_flag`, `u3h_k01_back_page`, `u3h_crc_sid`) are free in count and order, as long as each answer used
reflects the state at the point the rules below name.

## 5. Records and fields

### 5.1 Game data (image offsets)

| Offset | Type | Meaning |
|---|---|---|
| 0x16e7170 | u8 | abort flag of the game's network code |
| 0x17b2a94 | u8 | "all store items available" |
| 0x17bba90 | object | menu scene object, passed to natives 46 / 47 |
| 0x17bde75 | u8 | set while the menu acts for local player two |
| 0x17bf714 | u32 | index of the user the menu acts for |
| 0x17c3440 | object | emblem state; first byte = its state byte |
| 0x17c3b40 | object | multiplayer character manager: +0x28 s32 cached index, +0x2c u32 script symbol id, +0x30 u64 cached pointer |
| 0x17d1868 | u32 | net game match state; 2 = a match is running |
| 0x17d2518 | 32 bytes | lobby stage level name, NUL-terminated; first byte 0 = no stage named |
| 0x17d5c60 | u8 | LAN flag |
| 0x17d5c61 | u8 | multiplayer-active flag |
| 0x17d6010 | text | own network name |
| 0x17d6038 | u32 | P, written only through `u3h_k43_step` |
| 0x17d6420 | object | match session object |
| 0x17dd610 | pointer | null, or the first of the per-user multiplayer profile objects (stride 0x7b00); an object's clan tag = its 4 bytes at +0xac0 |
| 0x1afcf10 | object | level manager (5.2) |

### 5.2 Level manager, want lists, level objects

Level manager fields (manager = image 0x1afcf10): level want list count u32 +0x28, capacity u32 +0x2c, entries
pointer +0x30; actor want list count u32 +0x38, capacity u32 +0x3c, entries pointer +0x40. A list entry is 0x18
bytes: u64 name hash +0, u32 sid +8, u16 number +0xc, u8 flags +0xe (bit 0 = wanted, bit 1 = shown), rest zero.

A **level object** (what native 42 finds): flags u16 at +2 (bit 4, 0x10, marks "shown for the lobby" by this
group); state u32 at +0x30; **loaded** = that full u32 is 8 (0x108 is not loaded).

### 5.3 Request block (native 41 argument)

0x18 bytes: +0 u64 = native 40 hash of the name, +8 u32 = sid of the name, +0xc u16 = number, +0xe u8 = flags,
all remaining bytes zero. This group makes three kinds:

| Kind | Name | number | flags |
|---|---|---|---|
| boot level again | a boot-list name | 4 | 3 |
| lobby stage | the stage name | 0 | 3 |
| "net" level | `net` (sid 0x4240ef2e) | 0 | 0x0a |

Example bytes (hash H = 0x40000000b4db1653, sid 0xb4db1653, boot kind):
`53 16 db b4 00 00 00 40 | 53 16 db b4 | 04 00 | 03 | 00 x9`.

### 5.4 Natives and state-object functions

Native k is the pointer stored at `s` + 768 + 8·k; each of them can be null.

| k | Call | Meaning |
|---|---|---|
| 11 | `void (void *emblem_state)` | game: emblem state reset plus emblem table fill |
| 12 | `void (void *session)` (answer ignored) | game: prepares a session object |
| 13 | `const uint8_t *(uint32_t symbol)` | game: script symbol value, or null |
| 40 | `uint64_t (const char *name)` | game: the 64-bit hash that level requests carry |
| 41 | `void (void *manager, void *request_block)` | game: request a level |
| 42 | `void *(void *manager, uint32_t sid)` | game: find a level object, or null |
| 45 | `void (void *level, int on)` | game: show a level (called with 1) |
| 46 | `void (void *menu_scene)` | game: switches the menus to the multiplayer scene |
| 47 | `void (void *menu_scene)` | game: places the lobby camera at the backdrop level's menu spawner |
| 52 | `void (uint64_t title_state)` | game: re-enters the title state, which takes the camera back |

State-object function: pool set-up at `s` + 672, `int (uintptr_t base)`, 0 = failed. It is never null when
`netinit_main` runs (precondition; behaviour with null is not specified).

### 5.5 State object `s`

| Offset | Type | Meaning |
|---|---|---|
| 128 | u32 | number of saved profiles |
| 132 | u32 | selected profile, 1-based; 0 = none |
| 136 + 64·(k-1) | 64-byte text | name of profile k (k from 1) |
| 648 | pointer | show-page function (only tested for null here) |
| 680 | u32 | startup phase: 0 idle, 1 network start pending, 2 waiting for the "net" level, 4 stopped by an error |
| 684 | u32 | startup error: 3 = no network pools |
| 0x20c0 | u32 | switch word: bit 3 (8) = leave the network allocators alone |
| 0x26c0 | 2 × u64 | CAM[0] = a recorded title state, CAM[1] non-zero = camera return to the title is pending |
| 0x3d78 | u32 | second switch word: bit 22 (0x400000) = skip the match-time backdrop cleanup; bit 30 (0x40000000) = skip the game's own emblem start |
| 0x3e10 | 6 × u32 | stage words STW[0..5] (5.7) |

### 5.6 State block words (`u3h_ext()`); read by maintainer tools, so their places and meanings are fixed

LW = sixteen u32 at `u3h_ext()` + 0x1ff0; BW = five u32 at `u3h_ext()` + 0x2030; ext_eb() words as in CONVENTIONS.h;
EC101 = u32 at `u3h_ext()` + 0x4450 + 4·101.

| Word | Meaning |
|---|---|
| LW[0] | number of boot-level releases run |
| LW[1] | title-level entries removed (written by `u3x_title_unwant`) |
| LW[2] | boot list count seen by the latest release; 0xffffffff = the list was not usable |
| LW[3..10] | sids of boot-list names 0..7 |
| LW[11] | bit k: the release found boot name k on the level want list |
| LW[12] | number of times the stage entry was given its wanted+shown bits |
| LW[13] | flags byte of the backdrop's want entry as the latest upkeep tick left it; 0xff = there was no entry |
| LW[14] | backdrop entries deleted by stage releases |
| LW[15] | title level states (written by `u3x_title_unwant`) |
| BW[0] | boot-level entries removed by releases |
| BW[1] | boot levels requested again |
| BW[2] | switches, normally 0 (only set by hand while the game runs): bit 0 set = boot levels stay requested; bit 1 set = the release also deletes package sid 0xe0fdf8f6 (story-mode prototype animations) |
| BW[3] | proto package entries removed |
| BW[4] | 1 = a release removed boot levels that have not been requested again yet |
| ext_eb()[1] bit 3 (8) | the lobby camera is the stage tick's job (another group's per-frame scene work is off) |
| ext_eb()[150] | online start result word (diagnostic); 8 = profile download failed |
| EC101 | download status of the online profile, written by `u3h_mp_profile_start` |

### 5.7 Stage words STW

STW[0] bits: bit 0 = the stage name was chosen by this group; bit 16 (0x10000) = native 46 has run for this
multiplayer session; bit 17 (0x20000) = the multiplayer prototype package has been requested.
STW[1] = sid of the stage that counts as shown (set once it was found loaded while native 47 exists; 0 = none).
STW[4] = the stage level's flags and state (see 6.4), 0xffffffff = no level object. STW[5] = number of upkeep
ticks. STW[2] and STW[3] are not touched.

### 5.8 Boot list

The value of native 13 for symbol 0x1020810b: s32 count at +0, pointer at +8 to an array of 16-byte records; the
first 8 bytes of a record point at a level name (NUL-terminated). The game owns it; read it when needed, never keep a
copy across calls.

- The list is **usable** when native 13 exists, its answer passes `ptr_ok`, and the count is 0..256.
- **Handled names** of a usable list: the records with index k below both the count and 32, provided the records
  pointer passes `ptr_ok`, and only those whose name pointer lies in [0x10000, 2^47) (alignment not required).
  When the records pointer fails `ptr_ok`, no name is handled.

### 5.9 The startup around the main stage (context)

Existing staging code reaches `netinit_main` after it has opened the Connecting page, completed the sign-in and made
sure the network script module is present; this frame ends phase 1 of the startup. Afterwards the existing startup
tick holds phase 2 until the "net" level is ready, then opens the lobby. The page draws P as it stands when the frame
ends.

## 6. Rules

### 6.1 Boot-level release: `u3x_net_init_levels`

| Field / effect | Usable boot list | No usable boot list |
|---|---|---|
| Title levels | `u3x_title_unwant(base, s)` once | same |
| BW[3] (only when BW[2] bit 1 is set) | grows by the answer of `u3h_stage_unwant(base, 0xe0fdf8f6)` | same |
| BW[0], BW[4] with BW[2] bit 0 set | unchanged; no boot name is removed | unchanged |
| BW[0], BW[4] with BW[2] bit 0 clear | every handled name's sid goes through `u3h_stage_unwant` once; BW[0] grows by the total of the answers; BW[4] becomes 1 when that total is non-zero, else keeps its value | unchanged |
| LW[11] | exactly the bits k of handled names k found in the level want list at the moment the release gets to them (6.5 O1); every other bit 0 | unchanged |
| LW[3+k], k < 8 | sid of handled name k; an index that is not handled keeps its word | unchanged |
| LW[2] | the count (as u32) | 0xffffffff |
| LW[0] | +1 | +1 |

The membership test (LW[11]) uses the level want list only; the removal acts on both lists.

### 6.2 Boot-level return: `u3x_net_shutdown_levels`

| Condition (rows disjoint) | Outcome |
|---|---|
| BW[4] non-zero; natives 40 and 41 present; boot list usable with a records pointer that passes `ptr_ok` | BW[4] = 0; for each handled name, in list order, that is not in the level want list when it is reached (6.5 O2): one boot-kind request (5.3) to native 41 with the level manager, and BW[1] + 1 |
| BW[4] non-zero, and at least one condition of the row above fails | BW[4] = 0; nothing else |
| BW[4] is 0 | nothing at all |

Names already in the level want list get no request.

### 6.3 Stage tick: `u3x_stage_tick`, multiplayer off (`u3x_mp_lan_or_online(base)` answers 0)

Two independent parts.

**Stage release** (only when STW[0] is not 0):

| Effect | Value |
|---|---|
| STW[0], STW[1] | 0 (STW[2..5] unchanged) |
| stage name, when not empty | LW[14] grows by `u3h_stage_unwant(base, sid of the name)`; then the name's first byte = 0 (the other 31 bytes unchanged) |
| stage name, when empty | untouched, no removal |
| `u3h_multi_all(base, s, 0)` | called once |
| `u3x_net_shutdown_levels(base, s)` | called once |

With STW[0] = 0 none of this happens (a named stage stays named).

**Camera hand-back**: when CAM[1] is not 0, CAM[0] is not 0 and native 52 exists: CAM[1] = 0 and native 52 is called
once with CAM[0] (6.5 O7). Otherwise nothing.

### 6.4 Stage tick, multiplayer on (`u3x_mp_lan_or_online(base)` answers non-zero)

| Case (rows disjoint) | Outcome |
|---|---|
| natives 42, 40, 41 and 45 all exist, the hold answers 0, match state is not 2 | multi-all keep, hold question, **upkeep** (below) |
| natives 42, 40, 41 and 45 all exist, the hold answers 0, match state is 2 | multi-all keep, hold question; then `u3h_match_stage_cleanup(base, s, native 42, native 45)` unless second switch word bit 22 is set; nothing else |
| natives 42, 40, 41 and 45 all exist, the hold answers non-zero | multi-all keep, hold question; nothing else |
| at least one of natives 42, 40, 41, 45 is null | nothing at all (no call, no write) |

"Multi-all keep" = `u3h_multi_all(base, s, 1)` once. "Hold question" = `u3h_stage_logout_hold(base, s, the stage
name text at image 0x17d2518)` once per tick (6.5 O3).

**Upkeep**, end state (S = sid of the stage name as it is after naming):

| Item | Outcome |
|---|---|
| STW[5] | +1 |
| STW[4] | L = native 42(level manager, S) after this tick's request (6.5 O4): L null -> 0xffffffff; else (u16 at L+2) OR (u32 state of L shifted left 16), 32 bits, both read after this tick's show (6.5 O5) |
| STW[1] | S when L exists, L is loaded after the show and native 47 exists; otherwise unchanged |
| STW[0] bit 17 | if clear: `u3x_actor_want(base, s, "anim-proto-multiplayer")` once (answer ignored) and the bit is set |
| STW[0] bit 16 | if clear and native 46 exists: native 46(menu scene) once and the bit is set; with native 46 null it stays clear |
| STW[0] bit 0 and the stage name | name empty: `u3x_random_stage(base, s)` exactly once; its answer, or `san-upper-multi-stage` when it answers null, is written with its NUL into the name field; bit 0 set; the field's bytes behind that NUL keep their content. Name not empty: kept, `u3x_random_stage` not called, bit 0 unchanged |
| level want list | if no entry with S is in it: one lobby-stage request (5.3) to native 41. Then E = `u3x_level_want_entry(base, S)` |
| E's flags byte | if E exists and lacks bit 0 or bit 1: both set and LW[12] + 1 |
| LW[13] | E's flags byte after that, or 0xff when E is null |
| show | L exists, L is loaded, STW[1] (as at tick start) differs from S: native 45(L, 1) once, then L's flags get bit 4 (0x10, OR into the low byte of the u16 at +2). Otherwise no show and no bit |
| lobby camera | L exists, L is loaded after the show, native 47 exists, ext_eb()[1] bit 3 set: native 47(menu scene) once. Otherwise not called |
| title levels | `u3x_title_unwant(base, s)` once |

### 6.5 Orders that are observable

Everything not listed here may happen in any order (and queries any number of times).

- **O1 (release, LW[11] and BW)**: the handled names are processed in list order, and the membership test of name k
  sees the want lists after the removals made for names before k but before its own removal. Reason: a name that
  appears twice is removed at its first place, so its second place is not counted as wanted (example NI3).
  The proto-package removal and the title step come after all boot names, so a boot name that is also a title
  level counts as a boot removal (BW[0], BW[4]) and not in LW[1] (example NI9).
- **O2 (return)**: requests go out in list order, and the membership test of a name sees the requests of the names
  before it. Reason: the game streams wanted levels in the order of its list, and a name listed twice must be
  requested once (example NS3).
- **O3 (hold question)**: asked before this tick names a stage or makes its request, with the name as it is at tick
  start. Reason: it compares the stage's presence in the want list with what it saw on the previous tick.
- **O4 (request before looking)**: E and L are taken after this tick's request. Reason: the game may enter the
  level at once when asked.
- **O5 (show)**: bit 0x10 at L+2 is set after native 45 returns; the camera decision, STW[1] and STW[4] use the
  level as it is after the show; native 47 comes after native 45. Reason: the game's show writes the level's
  flags and may change its state; the camera is placed at a spawner of the shown stage.
- **O6 (scene first)**: native 46 is called before this tick's prototype-package want, title-level removal and
  stage want. Reason:
  entering the game's menu scene is not known to leave the want lists alone; the tick's own removals and wants must
  be the last word.
- **O7 (camera hand-back)**: CAM[1] is 0 before native 52 runs. Reason: re-entering the title state may lead back
  into the stage tick through the menu, and the camera return must happen only once.
- **O8 (keep first)**: in an active tick the keep call of `u3h_multi_all` comes before native 46 and before this tick's request
  of the stage. Reason: native 46 is game code that sets up the multiplayer menu scene and may ask for shared objects; one
  it asked for before the keep call would count as wanted by the game itself and would stay after the session. The keep
  call also asks for the shared level when that is not wanted yet, and the shared level has to come before the stage in the
  game's list. The place of the release call inside the release step is free.
- Main stage orders: 6.6.3.

### 6.6 Main network start: `g39p3::netinit_main`

#### 6.6.1 Exits

| Exit (rows disjoint) | Outcome |
|---|---|
| the pool set-up function answers 0 | phase = 4, error = 3, P = 5 at the end; no other effect of 6.6.2 and nothing else written or called |
| pools ready, and `u3h_onp_fail_take()` (asked exactly once, after the profile load) answers non-zero | every set-up effect of 6.6.2; then the **failure handling** below; P = 43 at the end; no emblem step; this function writes neither phase nor error (the NetShutdown body leaves phase 0) |
| pools ready, the fail mark is 0 | every set-up effect of 6.6.2; the **emblem step**; P = 44 and phase = 2 at the end; error untouched |

**Failure handling** (the three calls in M7 keep that order; the other two items are free):
- `u3x_online_failed(base, s)` once;
- the back page opened silently (`u3h_show` with the id from `u3h_k01_back_page()` and silent = 1) once, but only if
  `s` + 648 holds a non-null pointer;
- `u3x_net_shutdown_do(base, s)` once;
- ext_eb()[150] = 8;
- one log line `u3h_so_note(T, nullptr, (int32_t)EC101, nullptr)`, T = the text
  `Play Online stopped (No connection found): the online profile could not be downloaded, state ` (one trailing
  blank), EC101 = the value the profile load left there.

**Emblem step**: `u3h_emb_netinit(base, s)` once. When it answers 0, second switch word bit 30 is clear and native 11
exists: the emblem state byte (image 0x17c3440) = 1 and native 11(image 0x17c3440) once. Otherwise neither.

#### 6.6.2 Set-up effects (each exactly once per run that passes the pool step)

Listed alphabetically by target; the table order means nothing (orders: 6.6.3).

| Target | Effect |
|---|---|
| backend | `u3h_onb_lan_flag()` non-zero: `u3h_lnb_netinit(base, s)`; else `u3h_onb_netinit(base, s)`. Exactly one of the two |
| cinema | `u3h_cin_netinit(base, s)` |
| clan tag | U = the menu's user: 1 if image byte 0x17bde75 is set, otherwise image u32 0x17bf714. If U ≤ 3 and the pointer at 0x17dd610 is non-null: in profile object U's clan tag, backslashes (0x5c) are replaced by spaces (0x20) |
| image 0x16e7170 (abort) | 0 |
| image 0x17b2a94 (store) | 1 |
| image 0x17c3b40 (character handle) | when its u32 at +0x2c is 0: +0x2c = 0x916e03b0, +0x30 (u64) = 0, +0x28 (s32) = -1. Otherwise unchanged |
| image 0x17d5c60 (LAN) | low 8 bits of `u3h_onb_lan_flag()` |
| image 0x17d5c61 (multiplayer active) | 1 |
| level manager, "net" level | one "net"-kind request (5.3) if natives 40, 41, 42 are all present and native 42 finds no level object for sid 0x4240ef2e; otherwise no request |
| level want lists, boot levels | `u3x_net_init_levels(base, s)` (6.1) |
| match defaults | `u3h_ngm_init(base)` |
| match session | native 12(image 0x17d6420) when native 12 exists |
| net clock | `g39p3::set_net_clock(base, s)` |
| net services | `u3x_netinit_services(base, s)` |
| network allocators | `g39p3::fill_net_allocators(base, s)` unless switch word bit 3 is set |
| own name (image 0x17d6010), account | `u3h_onp_name_apply(base)` (always, also without a copy) |
| own name (image 0x17d6010), profile copy | when 1 ≤ selected ≤ profile count: the chosen profile's name text, cut to 16 characters if longer, then a terminating NUL; later bytes of the field stay as they were. Otherwise the copy does not happen |
| profile | `u3h_mp_profile_start(base, s)` |

#### 6.6.3 Orders in the main start (each with its reason)

- **M1**: the pool set-up comes before every other effect of the function except P writes (a failure must leave all
  network state untouched).
- **M2**: the three bytes at 0x17d5c60, 0x17d5c61, 0x17b2a94 are written before any other set-up effect. Reason: the
  calls that follow read the LAN byte (the invites' start does nothing on LAN; the LAN backend start branches on
  it; `u3x_mp_lan_or_online` tests it); the other two bytes are game state that the started services and game code
  may read, not shown independent, so they go with it.
- **M3**: the profile-name copy comes before `u3h_onp_name_apply`. Reason: online, the account name must be what
  remains in the own name.
- **M4**: the allocator step, the net clock step and the abort-flag clear come before native 12. Reason: the game's
  session preparation (native 12) is game code that may take memory from the network allocators and time from the
  network clock and may test the abort flag; it is not shown independent of them.
- **M5**: before the backend start, all of these hold: the three bytes, the own name (copy and account), the clan
  tag, the match defaults (`u3h_ngm_init`), the net services, the allocators, the net clock, the abort flag, native
  12, the character handle. Reason: the backend start makes this machine visible to other players: the LAN
  backend copies the own name into its own object and attaches the match session that native 12 prepared, and it
  branches on the LAN byte; the backend's game calls may use the allocators, the clock and the abort flag, and the
  match defaults, services and character handle are not shown independent of it. Free relative to the backend start
  (only before the fail check): the "net" level request, `u3x_net_init_levels`, `u3h_cin_netinit`. Also free: the
  clan tag relative to the net services and the cinema start (these do not read it).
- **M6**: the profile load comes after the backend start; the fail check after the profile load (the load sets the
  mark and EC101); the emblem step after the fail check.
- **M7**: in the failure handling, `u3x_net_shutdown_do` comes before the back page, and the back page before
  `u3x_online_failed`. Reason: the page opens with multiplayer already left, and the dialog shows over it.
- **M8**: the emblem state byte is 1 when native 11 runs.
- **M9** (a second local player): see section 9.
- **M10**: the own name is complete (profile-name copy, then `u3h_onp_name_apply`) before `u3x_netinit_services` and before
  `u3h_cin_netinit`. Reason: the services' start gives the own name to the leaderboards and, online, asks for the invite
  list with it; the cinema start names the folder of the recorded films after it.
- P: only the final value of each exit is required (6.6.1); intermediate values are never drawn and are free.

## 7. Edge cases

| Input | Output |
|---|---|
| boot count 0 (usable) | LW[2] = 0, LW[11] = 0, no name handled, LW[3..10] unchanged; proto and title steps as usual |
| boot count 256 | usable; 32 names handled |
| boot count 257 or -1, native 13 null, list pointer odd or below 0x10000 | not usable (LW[2] = 0xffffffff, LW[3..11] unchanged) |
| records pointer fails `ptr_ok`, count 1 | LW[2] = 1, LW[11] = 0, LW[3..10] unchanged, no removal |
| name pointer null or 0x8000 at index k | index k skipped: no removal, its bit clear, LW[3+k] unchanged |
| unaligned name pointer above 0x10000 | handled normally |
| boot name only in the actor want list | its LW[11] bit clear, but it is removed and counted in BW[0] |
| return step with BW[4] = 1 but native 40 missing | BW[4] = 0 and the boot levels are not requested again later either |
| upkeep, native 41 adds nothing | E null: LW[13] = 0xff, LW[12] unchanged |
| upkeep, native 47 null, level loaded | shown on every tick (STW[1] stays as it was) |
| upkeep, level state 0x108 | not loaded: no show, no camera; STW[4] = 0x01080000 OR flags |
| selected profile 0 or above the count | own name not copied; `u3h_onp_name_apply` still called |
| profile name of 20 characters | first 16 written, then a NUL |
| user index 4 or more, or profile array null | clan tag untouched |

## 8. Examples (computed by running the shipped code)

Names: a, b, c, d are level names with sids a = 0xb998308a, b = 0xb4db1653, c = 0xb01a0be4, d = 0xae5d5be1. The
native-41 stand-in appends the request to the level want list.

### 8.1 Release

| # | Input | Output |
|---|---|---|
| NI1 | native 13 null; LW[3..11] = 0x55 | LW[0] = 1, LW[2] = 0xffffffff, LW[3..11] = 0x55, BW all 0, `u3x_title_unwant` called |
| NI2 | list a, b, c; a and c in the level list, b only in the actor list; BW[2] = 0; LW[3..11] = 0x55 | LW[2] = 3, LW[3..5] = a, b, c, LW[6..10] = 0x55, LW[11] = 5; BW[0] = 3, BW[4] = 1; both lists empty |
| NI3 | list a, a, b; a twice in the level list, b nowhere | LW[3..5] = a, a, b, LW[11] = 1; BW[0] = 2, BW[4] = 1 |
| NI4 | list a, b; neither wanted; BW[4] = 0 | LW[11] = 0, BW[0] = 0, BW[4] = 0 |
| NI5 | list a (wanted), proto package in the actor list; BW[2] = 1 / 2 / 3 | 1: LW[11] = 1, nothing removed. 2: BW[0] = 1, BW[3] = 1, BW[4] = 1, both lists empty. 3: a kept, BW[3] = 1, BW[0] = 0, BW[4] = 0 |
| NI6 | 40 names, all wanted | LW[2] = 40, LW[3..10] = sids of names 0..7, LW[11] = 0xffffffff, BW[0] = 32, names 32..39 still wanted |
| NI7 | pointers a, null, 0x8000, unaligned "d" (d wanted), c; LW[3..11] = 0x55 | LW[2] = 5, LW[3] = a, LW[4] = LW[5] = 0x55, LW[6] = d, LW[7] = c, LW[8..10] = 0x55, LW[11] = 8, BW[0] = 1, BW[4] = 1 |
| NI8 | records pointer = valid + 1, count 1; LW[3..11] = 0x55 | LW[2] = 1, LW[3..10] = 0x55, LW[11] = 0 |
| NI9 | list a, T1 (first title level); a, T1, T2 wanted; T1 state 0x108, T2 state 5 | BW[0] = 2, LW[11] = 3, LW[1] = 1 (only T2 left for the title step), LW[15] = 0x508 |

### 8.2 Return

| # | Input | Output |
|---|---|---|
| NS1 | BW[4] = 0 | nothing |
| NS2 | BW[4] = 1; native 40 (or 41, or 13) null | BW[4] = 0, no request |
| NS3 | BW[4] = 1, BW[1] = 2; list a, b, c, b, d; a still wanted | requests b, c, d in this order (number 4, flags 3); BW[1] = 5, BW[4] = 0; level list a, b, c, d |
| NS4 | BW[4] = 1; 40 names, name 5 null, none wanted | 31 requests (names 0..31 except 5); BW[1] = 31 |

### 8.3 Stage tick, multiplayer off

| # | Input | Output |
|---|---|---|
| SO1 | STW = 0x30001, sid, 0, 0, 0x1234, 9; name "san-xyz-multi-stage" wanted (byte 25 = 'Q'); BW[4] = 1, boot list a | name first byte 0 (byte 25 still 'Q'); LW[14] = 1; `u3h_multi_all(.., 0)`; a requested again (BW[1] = 1, BW[4] = 0); STW = 0, 0, 0, 0, 0x1234, 9 |
| SO2 | STW[0] = 0, name set | nothing; name kept |
| SO3 | STW[0] = 1, name empty | `u3h_multi_all(.., 0)`, return step (BW[4] = 0: nothing), STW[0] = 0 |
| SO4 | CAM = 0xabc, 1; native 52 set | CAM[1] = 0, native 52(0xabc) sees CAM[1] = 0. With CAM[0] = 0 or native 52 null: CAM[1] stays 1, no call |

### 8.4 Stage tick, multiplayer on

Stage name N = "san-xyz-multi-stage", sid 0x65ca4c44; default stage sid 0x703ab0f4; proto package sid 0x67adb399.

| # | Input | Output |
|---|---|---|
| SA1 | first tick: STW all 0, name empty, random answers N, level unknown | calls made (order bound only by 6.5): request(N, number 0, flags 3), `u3x_random_stage` once, title step, proto want, native 46, hold with "", multi-all keep. Name = N; STW = 0x30001, 0, 0, 0, 0xffffffff, 1; LW[12] = 0, LW[13] = 3 |
| SA2 | next tick: level N loaded (state 8, flags 0x0101); eb[1] bit 3 set | native 45(L, 1), flags 0x0111, native 47; STW[1] = N, STW[4] = 0x00080111, STW[5] = 2; no native 46, no proto want, no random |
| SA3 | next tick, eb[1] bit 3 clear | no show, no camera; STW[4] = 0x00080111, STW[5] = 3 |
| SA4 | name empty, random null; default entry present with flags 1; level state 0x108 | name = `san-upper-multi-stage`; no request; entry flags 3, LW[12] = 1, LW[13] = 3; STW = 0x30001, 0, 0, 0, 0x01080000, 1 |
| SA5 | natives 46 and 47 null; name N, level loaded (flags 0) | STW[0] = 0x20000, show done, STW[1] = 0, STW[4] = 0x00080010; next tick shows again, STW[5] = 2 |
| SA6 | name N, level loaded; the show changes its state to 3 | show once, no camera, STW[1] = 0, STW[4] = 0x00030010 |
| SA7 | native 45 null / hold answers 1 / match state 2 / match state 2 with bit 22 | nothing / keep + hold only / keep + hold + match cleanup(native 42, native 45) / keep + hold only; STW untouched in all |
| SA8 | name N, the level want list is full (native 41 adds nothing) | request made; LW[13] = 0xff, LW[12] = 0, STW[4] = 0xffffffff |

### 8.5 Main network start

Common input: selected profile 2 of 3, its name "Second-Profile-Name-XYZ"; own name field filled with 'z'; boot list
a (wanted); menu user 2 with clan tag `\A\\`; allocator table entries 5, 7, 40 set.

| # | Input | Output |
|---|---|---|
| NM1 | online, all succeeds | own name "Second-Profile-N" + NUL (byte 17 on still 'z'); clan tag " A  "; "net" requested (flags 0x0a); a removed; allocators 0x14, 0x15 = entry 5; net clock = engine clock 7; character handle 0x916e03b0 / 0 / -1; LAN byte 0, MP 1, store 1, abort 0; native 12 on the match session; online backend; profile load; emblem start answers 0 -> native 11 sees byte 1; P = 44, phase 2 |
| NM2 | LAN; emblem start answers 1; switch bit 3; second switch bit 31; character handle id 0x1234 | LAN byte 1, LAN backend (net clock already set when it runs), allocators untouched, handle unchanged, no native 11; P = 44, phase 2 |
| NM3 | pool set-up answers 0 | phase 4, error 3, P = 5; own name, bytes, lists, clan tag, allocators, handle all unchanged; no other call |
| NM4 | online profile download failed (EC101 = 77 after the load) | all set-up effects as NM1; eb[150] = 8; log line "...could not be downloaded, state " with 77; NetShutdown body; back page shown (silent); failure dialog; no emblem step; P = 43; phase 0 (from the NetShutdown body) |
| NM5 | "net" level already known; natives 12 and 11 null; selected 0; profile array null; second-user byte set | no "net" request; own name unchanged (account apply still called); clan untouched; no native 12; no native 11; P = 44, phase 2 |
| NM6 | profile name "Abcde" / selected 4 of 3 | own name bytes 41 62 63 64 65 00 then 'z' / own name unchanged |
| NM7 | menu user index 4; second switch bit 30, emblem start answers 0 | clan tag unchanged; no native 11; P = 44, phase 2 |

## 9. A second local player

When two people play on one machine, the main network start also makes the second one's online profile, so that both
sessions know the second player: when `u3x_split_screen(base)` answers non-zero, `::split_entry::u3x_guest_profile(base, true)`
is called once. When it answers 0 the call is not made.

- It belongs to both exits after the pool step (6.6.1), so also to the one with the fail mark set. When the pool set-up
  answers 0 it does not happen.
- **M9**: the question and the call come after the backend start and after the profile load, and before the failure handling
  and the emblem step. Reasons: the LAN backend start may sign the second player in itself, so an earlier answer can still
  be 0; the profile load fills player 1's profile and empties the second player's, and the call makes the second one out
  of player 1's; the failure handling closes the sessions that get the new player's data.
- Its place relative to `u3h_onp_fail_take()` is free. `u3x_split_screen` only looks and may be asked any number of times
  after the profile load.

| # | Set-up (8.5) | Result |
|---|---|---|
| NM8 | as NM1, `u3x_split_screen` answers 1 | as NM1, and the second player's profile is made once with `true`: after the backend start and the profile load, before the emblem step |
| NM9 | as NM2, `u3x_split_screen` answers 0 until the LAN backend start has run and 1 from then on | as NM2, and the second player's profile is made once |
| NM10 | as NM4, `u3x_split_screen` answers 1 | as NM4, and the second player's profile is made once, before the network shutdown |
| NM11 | as NM3, `u3x_split_screen` answers 1 | as NM3: not made |
| NM12 | as NM1, `u3x_split_screen` answers 0 | as NM1: not made |
