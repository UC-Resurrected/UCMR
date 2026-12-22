# G39. The Connecting page, from Play Online to the network start

The code: `../reimpl2/G39/redone_connect.cpp` (the block `connect-progress`), written from this text only. It covers
everything the page does: the level data sync that runs inside the game, a fresh sign-in at the game server in front of
it, and the exchange of a script module whose file that sync has renewed. What happens before and after is in
`G39_mp_startup.md` and `G39_enter_leave.md`.

## 1. Purpose

After a press on Play Online the player sees the Connecting page at once and gets the lobby when multiplayer is ready.
This group does the work in between in small pieces, spread over the menu frames, so that the page keeps drawing and
shows how far it is:

- online, the runtime brings the server's level data up to date each time (new maps, skins, texts);
- the player's sign-in is waited for;
- the network script is loaded, or exchanged when the sync has written a newer file than the one in memory;
- the two live-data lists of that script, levels and actors, are taken in, a single entry in each frame;
- one frame at the end sets up the whole network state (the main stage, existing code). The rest of the helper, which
  also works in every frame, therefore meets either no network state or a complete one.

A LAN game needs no server: it goes straight to the script and the main stage.

## 2. Interface

### 2.1 Functions to provide

All are `U3X_FN`. Names and signatures stay; everything else (helper functions, private names, private memory, how the
work is split) is free.

| Function | Signature | Linkage | Who calls it |
|---|---|---|---|
| `u3x_begin_startup` | `void u3x_begin_startup(uintptr_t base, void *s)` | `extern "C"` | the Play Online press, the profile dialog (LAN play too) |
| `netinit_step` | `void netinit_step(uintptr_t base, void *s)` | in `namespace g39p3`, not `extern "C"` | the startup tick, startup phase 1 only |
| `u3x_sync_first` | `int u3x_sync_first(void)` | `extern "C"` | the Play Online press |
| `u3x_signin_recheck` | `void u3x_signin_recheck(int on)` | `extern "C"` | the Play Online press |
| `u3x_bar_moved` | `int u3x_bar_moved(void)` | `extern "C"` | the sign-in wait |

`base` is the load address of the game image, `s` the state object of the helper. All calls come from the game thread.
`namespace g39p3` already holds other code of the project: private names of the new part belong into a nested namespace
of their own. As CONVENTIONS.h asks, the texts of 5.8 are `U3X_RO` arrays and private memory is `U3X_BSS`.

### 2.2 Existing code around them (not part of the job)

- **Startup tick**, `extern "C" void u3x_startup_tick(uintptr_t base, void *s)`: it feeds the Connecting page and is
  therefore called once per drawn frame of that page, and only then. In startup phase 1 it adds 1 to the startup ticks
  and calls `netinit_step`; during a page change of the menu it skips both. `netinit_step` leaves the ticks alone. Phase 2
  (until the "net" level runs and the lobby opens) belongs to the tick; in phases 0, 3 and 4 it is idle.
- **Main stage**, `U3X_FN void netinit_main(uintptr_t base, void *s);` in `namespace g39p3`: sets up the network state.
  The new code only declares and calls it. It expects startup phase 1 and the net script module in memory. It writes P
  and the startup phase itself: phase 2 and P = 44 on success; phase 4, error 3 and P = 5 without network memory pools;
  phase 0 when fetching the player's online profile has failed (it then closes multiplayer and reports it on its own).
- **Play Online press**: not possible in startup phases 1 and 2. When the player is not signed in and no sign-in is under
  way, the press asks `u3x_sync_first()`. On 1 it goes ahead all the same, since the sync needs no account, and leaves
  its sign-in check for later with `u3x_signin_recheck(1)`. In every other case it calls `u3x_signin_recheck(0)`. LAN play
  calls neither function.
- **Phase 4** (error) is put back to 0 by the press, by the profile dialog and by the network shutdown, never here.

### 2.3 Helper functions to call

```cpp
extern "C" {
int u3h_level_sync(int op, uint32_t *step, char *note, uint32_t cap);           // 2.4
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
```

| Function | Meaning for this spec |
|---|---|
| `ext_eb()` (CONVENTIONS.h) | the helper's switch words (u32) |
| `u3h_k01_back_page` | the menu page to go back to (its id); a query |
| `u3h_k43_step` | writes P (section 3), the step the page shows. It writes nothing while the switch U3MP_CONNECT_STEPS is off (`ext_eb()[1]` & 0x200 set) |
| `u3h_onb_lan_flag` | non-zero: LAN play; 0: online. A query |
| `u3h_onb_signin_wait` | looks after the sign-in for this frame (account, server contact, online profile). 0: signed in. Non-zero: not yet, or it has given up and closed the start itself (phase 0, back page, message to the player). Its time limits (some of them only 10 seconds) run from its first call on; a gap of more than 3 seconds between two calls starts them again. While it waits it may set P = 0 (spinner), but only if `u3x_bar_moved()` answers 0; with U3MP_CONNECT_WORK off it shows values of its own instead |
| `u3h_register_lobby_click` | makes the lobby's main list react to clicks. Harmless when repeated; its result does not matter |
| `u3h_show` | shows a menu page; 0: not possible. `silent` 0: a normal page change, 1: a silent one |
| `u3h_so_note` | one line in the log: `a`, `name`, `v` in decimal (only if `v` ≥ 0), `b`, joined without blanks; null parts are left out |
| `u3h_srv_again` | the sign-in at the game server once more. Op 1 asks for it: 0 = nothing to do (LAN, not signed in at the server), non-zero = asked. Op 0, a query: non-zero while it is still asked for or running |
| `u3h_toast` | a short notification in the upper right corner of the game window (UTF-8) |
| `u3x_cg_load`, `u3x_pv_load` | each takes its part of the server's values file from disk again |
| `u3x_signin_possible` | the sign-in check of the press. Non-zero: signed in, or a sign-in is under way. 0: neither, and it has closed the start itself (phase 0, back page, log line, message to the player) |

### 2.4 The runtime's level data sync: `u3h_level_sync(op, step, note, cap)`

The runtime does the sync on a thread of its own; this group starts it, follows it and acts on its result.

| op | Says or asks | Answer |
|---|---|---|
| 0 | start a sync. One that still runs (an earlier start the player has left) is joined instead | RUNNING (0): it runs. Anything else: there is no sync here |
| 1 | how far is it? Through non-null pointers it gives the step to show (`*step`, 0..18: 1..7 while it checks and downloads, 8..17 while it converts, 18 when something was converted and that is finished) and a text for the player (`note`, NUL-ended, cut to `cap` bytes with its NUL) | RUNNING (0); DONE (1): the data is in place; KEPT (2): not synced, the game keeps its present files, the note says why; RESTART (3): in place, but the game already holds an older copy of a changed file; -1: no sync was started |
| 2 | "this helper exchanges the net script module by itself", so that a newer file of that module is no reason for RESTART | AVAILABLE (16): a sync exists here |
| 3 | "the net script module now comes from its newer file" | not used |
| 4 | is the net script module in memory older than its file? A query | RELOAD (4): yes |
| 5 | was the last sync KEPT because this player's own import is out of date? A query | UPDATE_DUE (17): yes |

Only the exact value means yes: a runtime that does not know ops 2 to 5 treats them like op 1, and a build without the
sync answers -1 to everything. Pass null, null, 0 for `step`, `note` and `cap` where they are not used.

### 2.5 Game functions and the loader's list

| What | Where | Use |
|---|---|---|
| symbol lookup | pointer at `s` + 656 | called with a u32 symbol id. It answers null or the address of a slot; the slot holds the address of the symbol's data (null while its module is not loaded) |
| module loader | pointer at `s` + 664 | called with a u32 module id and the address of a u32 tag; loads the module |
| module release | image offset 0x11f8740 | called with (u32 module id, u32 0): gives one reference back. With none left, the loader's steps take the module out of memory. The second argument must be 0: with any other value the game stands still for as long as the unloading takes, without a limit |
| loader step | image offset 0x11f7f40 | called with (u32 1): one piece of the loader's pending work |
| loaded modules | pointer at image offset 0x1b3aea8 to the head of a ring | the head and every record begin with the address of the next record; the ring ends where that is the head again (or null). Record: module id, u32 at +0x10; reference count, s32 at +0x24 |

The **reference count** of a module is the one in its record; it is 0 for a module without a record and when there is no
head.

## 3. Fields and records

| Where | Offset | Type | Meaning |
|---|---|---|---|
| game image | 0x17d6038 | u32 | **P**, the step the Connecting page shows, 0..44. Written only through `u3h_k43_step` |
| `s` | +128 | u32 | number of profiles |
| `s` | +132 | u32 | selected profile, counted from 1 |
| `s` | +648 | pointer | show-page function: only tested for null, never called |
| `s` | +656, +664 | pointers | symbol lookup, module loader (2.5) |
| `s` | +680 | u32 | startup phase. 0: idle. 1: the work of this group. 2: main stage done, the "net" level loads. 3: the lobby is open. 4: error |
| `s` | +684 | u32 | startup error. 1: the Connecting page did not open. 2: the net script module could not be loaded. 3: network memory missing. 4: the lobby did not open |
| `s` | +688 | u32 | startup ticks: the frames of a start, counted by the startup tick |
| switch words | `ext_eb()[3]` & 0x200 | bit | set: the switch U3MP_CONNECT_WORK is off |

Ids: Connecting page 0x9e1863b1; net script module 0x4240ef2e ("net"), its load tag 0x12.

- The **net script module** is *in memory* when symbol 0xbd3bb3b9 has data: the lookup answers a slot, and the slot is not
  null. *Loading* it means calling the module loader with its id and the address of a u32 holding 0x12. Should the module
  not be in memory after that, the start fails: startup phase 4, startup error 2, and nothing more happens in that frame.
- The **level list** (symbol 0x4e45f19f) and the **actor list** (symbol 0x5a4731d2) are records of the net script: u32
  entry count at +0, address of the entries at +8. A list whose symbol, slot, record or entries are missing is empty.
  The entries themselves are never read: the files they name are already in place, so an entry is done as soon as its
  turn comes. The lists do not change between R (section 4) and the main stage.
- With a null lookup pointer nothing is in memory and both lists are empty. With a null loader pointer nothing can be
  loaded.

## 4. Words used below

- **Start**: from the `u3x_begin_startup` that sets phase 1 until the phase is no longer 1.
- **Frame**: one call of `netinit_step`. Calls the tick leaves out do not count.
- **Live**: online with U3MP_CONNECT_WORK on. LAN play, or the switch off, is **not live**.
- **F**: the frame in which the sign-in wait answers 0.
- **R** (ready): the frame in which the net script module is in place for this start. R = F unless the module has to be
  exchanged first (5.8).
- A piece of work **uses a frame up** when nothing after it is done in that frame.

Frames up to R go by what the LAN flag and the switch say in that same frame; R settles for the rest of the start
whether it is live. (In the game neither changes during a start. The check and the wait of 5.7 could turn an online start
into an offline lobby, which answers as LAN, but the offline lobby is switched off today: how the rest of such a frame
is treated is free.)

## 5. Rules

### 5.1 Begin

A start needs all of this: startup phase 0; a selected profile, that is, from 1 up to the number of profiles; a show-page
pointer that is not null. If anything is missing `u3x_begin_startup` has no effect, on private memory neither.

Otherwise:

| Effect | Value |
|---|---|
| Connecting page | opened once with `u3h_show(base, s, 0x9e1863b1, 0)`, after the values of the last three rows are in place, whose own order is free (the page is fed by the startup tick, which reads them) |
| lobby click | `u3h_register_lobby_click(base)` once, also when the page then does not open; before or after the page, both are right |
| P | 0 |
| startup phase, error, ticks | 1, 0, 0 |
| private memory of the start | as if nothing was done or shown yet: the fresh server sign-in, the sync, the sign-in and the lists all come again |

If the page does not open: phase 0, error 1.

Three private things are **not** touched by begin: a check the press has asked for (it asks just before begin), and the
two marks of 5.8, which last as long as the program runs. All private memory is zero when the helper is loaded.

### 5.2 What the bar shows

In a live start, P is the highest value asked for so far in this start, so it never decreases before the main stage.
Pieces of work ask for:

| Piece of work | Value |
|---|---|
| actor entries | own choice in 19..29, never decreasing |
| begin | 0 |
| fresh server sign-in, press's check, sign-in wait | nothing |
| level entries | own choice in 8..18, never decreasing; 18 not before the last entry, or not before the 21st in a longer list |
| live data done | own choice in 19..43 |
| net script module, F up to and including R (failed loads too) | own choice below 8 |
| sync | exactly the step the runtime gives at each poll; a step it does not give counts as 0 |

- The highest value counts on in the same way while U3MP_CONNECT_STEPS is off, although P is then never written: that
  switch changes no frame of a start.
- "Syncing Level Data..." is the page's caption for 8..18 (5.13). So it shows while level data is worked on; after a
  sync that converted something it also stays through the sign-in and the module, because P waits there for the actor
  entries. Nothing but the sync and the level entries asks for a value in 8..18.
- The main stage writes P on its own. Only its last value is drawn, so what it writes in between does not matter.

In a start that is not live P stays what the sign-in wait makes it until F. From F on it is 0 until the main stage; a
failed load in F leaves 0 too.

### 5.3 The pieces of work and their frames

This order is visible to the player and to the server, and required. A piece begins in the frame in which the one before
it ends, unless that frame is used up; then in the next.

| Piece | Starts | Frames it uses up |
|---|---|---|
| fresh server sign-in (5.4) | live | none, or 1 to 900 |
| sync (5.5) | live | none when there is no sync; otherwise the frame that starts it and every frame that polls it, also the one that gets the result |
| sync of an earlier start (5.6) | not live | every frame in which it still runs |
| press's check (5.7) | online, only when asked for | none |
| sign-in wait (5.7) | all | every frame in which it answers non-zero |
| net script module (5.8) | all | live: R. While the module is exchanged also every frame from F up to R, live or not |
| level list, then actor list (5.9) | live | one per entry |
| live data done (5.9) | live | exactly one |
| main stage (5.9) | all | live: a frame of its own, right after "live data done". Not live: it runs in R |

Why this order: the live data is asked for while the sign-in at the server is fresh; it needs no account, so it does not
wait for the player's sign-in, whose time limits would run out meanwhile; the module must be read after the sync has
written its file; the lists come out of the module; and a start that has to end, for want of a sign-in or of usable data,
does so while there is no network state yet.

### 5.4 The fresh server sign-in (live)

- `u3h_srv_again(1)` is called in the first live frame, once per start, also when the game then turns out to have no
  sync.
- Answer 0: nothing to wait for, the frame goes on with the sync.
- Any other answer: the start is held. The frame of the request is used up, and so is each following one in which
  `u3h_srv_again(0)` answers non-zero, up to 900 frames in all. Frame 901 goes on with the sync whatever the sign-in
  does.

### 5.5 The sync (live)

- Once per start, in the first frame that is not held: op 2, and op 0 to start it.
- Op 0 does not answer RUNNING: this start has no sync, and the same frame goes on with 5.7.
- Op 0 answers RUNNING: from the next frame on, one poll (op 1) per frame, with a `step` and a `note` buffer of 160
  bytes. A started sync is followed to its result.

| Poll answers | Op 5 | Toast | What follows |
|---|---|---|---|
| anything not named here (DONE, -1, ...) | any | none | the start goes on |
| KEPT | not UPDATE_DUE | the note, if it is not empty | the start goes on |
| KEPT | UPDATE_DUE | the note (there always is one) | the start ends early (5.10): the level data of an old import differs from that of the other players, so a match with them would not fit together |
| RESTART | any | the note (there always is one) | the start ends early |
| RUNNING | any | none | polled again in the next frame |

**The start goes on** means here: in the frame of the result `u3x_pv_load(s)` and `u3x_cg_load(s)` are each called once
(the sync has put a new values file in place), and the next frame continues with 5.7. No other answer calls them.

### 5.6 A sync of an earlier start (LAN play, or the switch off)

Such a start never starts a sync. It may still meet one that the player left behind on the Connecting page, and that one
is writing files this start is about to read. So op 1 is polled before 5.7: RUNNING uses the frame up. Any other answer
lets the frame go on, and its result, step and note are ignored: no toast, no values reload, P unchanged. Polling again
in later frames of the same start is allowed, not needed.

### 5.7 The press's check and the sign-in wait

- A check asked for with `u3x_signin_recheck(1)` stays open until a start gets this far. Then it is settled, once:
  - online: `u3x_signin_possible(base, s)` is called. If it answers 0 the start is over and nothing more is done in this
    frame; otherwise the frame goes on;
  - LAN: the check is dropped without the call.
- `u3h_onb_signin_wait(base, s)` is called exactly once in every frame that gets this far, up to and including F. It is
  not called in frames used up by 5.4, 5.5 or 5.6, nor after F. While it answers non-zero nothing more is done in the
  frame (it may have ended the start itself).

### 5.8 The net script module

An earlier match since the program was opened, for example on LAN, may have left the module in memory, and the sync may
have written a newer file since. Online the new data has to be used, so the module is **exchanged**: released, given time
to leave memory, loaded again. That is safe only while nothing else uses it, that is, with a reference count of exactly 1.

Two private marks last until the program is closed. They are never both set.

- **leaving**: this helper has released the module and has not seen it gone yet;
- **stuck**: the module could not be exchanged. Only closing the program and opening it again helps, so online play is
  refused from then on; LAN play goes on with the module there is.

*Newer file* below means: online, not stuck, and op 4 answers RELOAD.

What F does, by the state it finds (the rows exclude each other):

| | In memory | Leaving | Stuck | Newer file | Outcome |
|---|---|---|---|---|---|
| a | yes | yes | no | any | the frame is used up; the module is given time (below) |
| b | yes | no | no, or LAN | no | ready; nothing is called |
| c | yes | no | no | yes, reference count 1 | log line L1; released once; marked leaving; the frame is used up; the module is given time |
| d | yes | no | no | yes, any other count | log line L2; marked stuck; toast T; the start ends early (5.10) |
| e | any | no | yes, online | - | toast T; the start ends early. No log line, nothing released or loaded |
| f | no | no | no, or LAN | no | loaded; ready |
| g | no | yes | no | any | no longer leaving; loaded; op 3; ready |
| h | no | no | no | yes | loaded; op 3; ready |

**Given time** means: each of the following frames calls the loader step exactly once, with 1. What the frame does
besides depends on what that call has left:

| After the call | Outcome of this frame |
|---|---|
| in memory, fewer than 600 such frames in this start | used up, nothing else |
| in memory, the 600th such frame, LAN | no longer leaving, but stuck; log line L3; ready, with the old module |
| in memory, the 600th such frame, online | no longer leaving, but stuck; log line L3; toast T; the start ends early (5.10) |
| not in memory | no longer leaving; loaded; op 3; ready |

- Where the tables name op 3 it is said once, and only when the load has worked. A failed load (section 3) ends the start
  with error 2 in all cases; the module is no longer "leaving" then either.
- A start that the player leaves while the module is leaving does not change the mark. The next start, LAN or online,
  finds row a or row g and has 600 frames of its own.
- LAN play never releases a module because of a newer file. It says op 3 only for a module this helper has released.

| | Text |
|---|---|
| L1 | `the sync changed dc1/ps4/net.bin after the game had loaded it (a LAN game): the net script module is loaded again` |
| L2 | `the sync changed dc1/ps4/net.bin after the game had loaded it; the old net script module stays (references: <count>): restart needed` (`<count>` = the reference count, decimal) |
| L3 | `the old net script module was released but did not unload within 600 frames: restart needed` |
| T | `New level data from the server is in place: start the game again to play online.` |

### 5.9 The lists, the end of the live data, the main stage

- **Live**: R is used up. In the frames after it the level entries have their turn, then the actor entries, one per
  frame. An empty list takes no frame.
- The level list is over when each entry had its frame or when the highest value of 5.2 has reached 18, whichever comes
  first. So after a sync that converted something (it ends at 18) the level list takes no frame, however long it is. A
  list that begins below 18 takes exactly one frame per entry up to 21 entries, and at least 21 frames if it is longer.
- After the last entry, or right after R when both lists are empty or over, one frame marks the live data as done.
- The main stage, `netinit_main(base, s)`, is called once per start, as the last thing in its frame, with phase 1 and
  the module in memory. Whatever phase it leaves, this group does nothing more in this start.

### 5.10 A start that ends early

Phase 0, then the player is taken back with `u3h_show(base, s, u3h_k01_back_page(), 1)`; no page is opened when the
show-page pointer is null. The error stays 0. The main stage is not reached, so multiplayer stays as it was before the
press. The toast that goes with it tells the player why.

### 5.11 The three small functions

| Call | Answer or effect |
|---|---|
| `u3x_bar_moved()` | non-zero when the current start has asked for a value above 0 under 5.2, 0 otherwise; so 0 after begin, and 0 all through a LAN start. The main stage's own writes do not count. Between starts any answer is right |
| `u3x_signin_recheck(on)` | `on` non-zero: the press's check is asked for; 0: it is not, also when it was before |
| `u3x_sync_first()` | switch U3MP_CONNECT_WORK on: op 2 is called; 1 when it answers AVAILABLE, 0 otherwise. Switch off: 0, and the runtime is not told anything |

### 5.12 What is left alone before the main stage

The network state comes into being in the main stage and nowhere else. Up to there the only effects are those named in
5.1 to 5.11: P, phase, error, ticks, private memory, the runtime calls, the values reloads, the module itself, pages,
toasts and log lines.

### 5.13 How the page draws P (context, not to implement)

P = 0: the loading spinner. P ≥ 1: a bar, filled to round(min(P / 44, 1) x 100) percent. The caption is "Syncing Level
Data..." while 8 ≤ P ≤ 18, otherwise "Connecting...".

## 6. Orders inside a frame

Required, each for the reason given:

| First | Then | Reason |
|---|---|---|
| all values of 5.1 | the Connecting page is opened | the page reads them |
| loading the module | op 3 | op 3 tells the runtime that the new file is in memory |
| op 2 | op 0 | the runtime judges a changed module file by what op 2 has said |
| phase 0 (5.10) | the back page is opened | other menu code asks whether a start is still running |
| the poll with the result | the values reloads, op 5 | both belong to the sync that has just ended |

Everything else inside one frame is free: the toast against the end of the start, a log line against the release or the
mark it speaks of, the two values reloads against each other, the lobby click, the private marks. Queries (the LAN flag,
the switches, the lookup, the list counts, the reference count, the back page, op 4, op 5 and `u3h_srv_again(0)`) are free
in number and place, as long as the frame acts on what they answer in that frame, and op 4 is asked before op 3 is said.

## 7. Edge cases

| Input | Output |
|---|---|
| begin in phase 1, 2, 3 or 4 | nothing changes; a running start goes on undisturbed |
| begin with selected profile 0, or above the number of profiles, or no show-page pointer | nothing changes |
| lookup pointer null, or loader pointer null with the module not in memory | phase 4, error 2 in F |
| loader answers without loading | the same |
| the show-page pointer has become null when a start ends early | phase 0, no page opened |
| sync poll gives step 0, or a step below an earlier one | P stays |
| sync poll gives step 18 and RUNNING | P 18; polled again |
| KEPT with an empty note, op 5 not UPDATE_DUE | no toast; the start goes on |
| RESTART, or KEPT with op 5 UPDATE_DUE, with an empty note (the runtime always sends one) | the toast is called all the same, with the empty text; the start ends early |
| note of 200 characters | the toast shows its first 159 |
| op 2 answers 1, 2 or 3 (older runtime) | `u3x_sync_first()` = 0; the sync still starts if op 0 answers RUNNING |
| op 4 answers -1, 1, 2 or 3 | no newer file |
| reference count 0 (no record), 2 or more | row d; L2 names the count |
| module gone at the 600th loader step | exchanged, not stuck |
| stuck, online, module no longer in memory | row e, not loaded |
| stuck, LAN, module no longer in memory | loaded, no op 3 |
| released, gone, load fails; next start LAN | loaded, no op 3 (the mark was already cleared) |

## 8. Examples

Computed by running today's helper; own-choice values (5.2) are given as their ranges, and P in a start that is not live
follows 5.2. Frames are numbered f1, f2, ... from the first call after begin, and P is the value at the end of the frame.
**Unless a row says otherwise**: online, both switches on; `u3h_srv_again(1)` answers 0; the game has no sync (op 0
answers -1); no check asked for; the sign-in wait answers 0 at its first call; the module is not in memory and loading it
works; both lists are empty (n = level entries, m = actor entries); no mark is set. "main" is the main stage; it ends
with P 44, phase 2.

### 8.1 No sync

| # | Situation | Frames |
|---|---|---|
| 1 | n = 4, m = 2 | f1 = F = R: loaded, P below 8. f2-f5: 8..18, never decreasing. f6-f7: 19..29. f8: 19..43. f9: main |
| 2 | n = 11, m = 0 | f1 below 8; f2-f12 8..18; f13 19..43; f14 main |
| 3 | n = 22, m = 0 | f1 below 8; 21 or 22 frames in 8..18; one in 19..43; main |
| 4 | both lists empty (symbol missing, slot null, entry pointer null, count 0) | f1 below 8; f2 19..43; f3 main |
| 5 | n = 0, m = 3 | f1 below 8; f2-f4 19..29; f5 19..43; f6 main. No P in 8..18 |
| 6 | the sign-in wait answers non-zero 200 times; n = 1 | f1-f200 P 0; f201 below 8; f202 8..18; f203 19..43; f204 main |
| 7 | the sign-in wait answers non-zero twice, then ends the start | f3: phase 0. No more frames; the module was never looked for or loaded |
| 8 | loading fails | f1: P below 8, phase 4, error 2. No more frames |
| 9 | n = 4; the menu changes pages for 3 calls in the middle of the level list | those calls are not frames: still 4 level frames |
| 10 | U3MP_CONNECT_STEPS off, n = 4, m = 2 | P is never written; the frames are those of row 1 |

### 8.2 With the fresh sign-in and the sync

The poll results are listed as step/answer; "r" is RUNNING.

| # | Situation | Frames |
|---|---|---|
| 11 | `u3h_srv_again(1)` answers 1, `u3h_srv_again(0)` answers 1 in the three frames after that; polls 1r 4r 7r 8r 13r 18r 18/DONE; n = 4, m = 2 | f1 asked, P 0. f2-f4 held, P 0. f5: op 2, op 0. f6-f11: P 1, 4, 7, 8, 13, 18. f12: P 18, both reloads. f13 = F = R: loaded, P 18. f14-f15: 19..29 (the level list is over). f16: 19..43. f17: main |
| 12 | nothing to convert: polls 1r 7r 7/DONE; the wait answers non-zero twice; n = 4 | f1: op 2, op 0, P 0. f2-f4: P 1, 7, 7; reloads in f4. f5-f6: waiting, P 7. f7 = F = R: P 7. f8-f11: 8..18. f12: 19..43. f13: main |
| 13 | polls 1r 8r 12r 12/KEPT, note "why"; n = 5 | f2-f5: P 1, 8, 12, 12; f5 toast "why", both reloads. f6 = F = R: P 12. f7-f11: five frames in 12..18. f12: 19..43. f13: main |
| 14 | polls 1r 1/KEPT, empty note | f3: no toast, both reloads. f4 = F = R: below 8. f5: 19..43. f6: main |
| 15 | polls 1r 8r 18r 18/RESTART, note "start again" | f5: toast "start again", phase 0, error 0, back page (silent 1). No reload, no sign-in wait at all |
| 16 | polls 1r 1/KEPT, note "update first", op 5 answers 17 | f3: toast "update first", phase 0, back page. No reload |
| 17 | polls 2r, then -1 without step or note | f3: P 2, both reloads, no toast. f4 = F = R. f6: main |
| 18 | `u3h_srv_again` never finishes; polls 1r 1/DONE | f1-f900 held. f901: op 2, op 0. f902-f903: P 1. f904 = F = R. f906: main |
| 19 | the same, but the game has no sync | f1-f900 held. f901 = F = R. f903: main |
| 20 | polls 13r 9r 9/DONE | f2-f4: P 13, 13, 13. f5 = F = R: P 13. f6: 19..43 |
| 21 | the player leaves in f3 and presses Play Online again while that sync still runs | begin: P 0. f1: op 2, op 0 answers RUNNING; from f2 on the same sync is polled and its steps are shown |
| 22 | row 11's polls with U3MP_CONNECT_STEPS off | P is never written; `u3x_bar_moved()` answers non-zero from the first poll on; the level list takes no frame |

### 8.3 Not live

| # | Situation | Frames |
|---|---|---|
| 23 | LAN, any n and m | f1 = F = R: op 1 polled, wait, loaded, main |
| 24 | online, U3MP_CONNECT_WORK off | the same; no `u3h_srv_again(1)`, no op 0, no op 2 |
| 25 | LAN; a sync left behind answers RUNNING four times, then DONE with a note | f1-f4: P 0, no sign-in wait. f5: wait, loaded, main. No toast, no reload |
| 26 | LAN, loading fails | f1: P 0, phase 4, error 2 |
| 27 | online, switch off; the wait answers non-zero 5 times and shows 12; loading fails | f1-f5: P 12. f6: P 0, phase 4, error 2 |

### 8.4 The press's check

| # | Situation | Frames |
|---|---|---|
| 28 | asked for; polls 1r 7r 7/DONE; the check answers 1; the wait answers non-zero twice | f1-f4 as in row 12. f5: the check, then the wait. f6: the wait only. f7 = F |
| 29 | asked for; the check answers 0 (it has set phase 0) | the frame of the check calls no sign-in wait and is the last one |
| 30 | asked for, then the player goes to LAN instead | LAN start: no check, main in f1. A later online start without a new request makes no check |

### 8.5 The module

Polls 1r 1/DONE where a sync is needed, so F is f4; op 4 answers RELOAD until op 3 is said.

| # | Situation | Frames |
|---|---|---|
| 31 | in memory, newer file, count 1; gone at the third loader step | F: L1, release (0x4240ef2e, 0). f5-f6: one loader step each. f7 = R: loader step, loaded, op 3. f8: 19..43. f9: main |
| 32 | in memory, newer file, count 2 | F: L2 with 2, toast T, phase 0, back page. Nothing released |
| 33 | online again after row 32 | the sync runs as always; F: toast T, phase 0, back page, no log line |
| 34 | LAN after row 32 | f1: main, with the module there is |
| 35 | in memory, newer file, count 1; never gone | F: L1, release. f5-f603: loader steps. f604: the 600th step, L3, toast T, phase 0, back page |
| 36 | as row 31, but the player leaves after two loader steps and picks LAN; gone at the next step | LAN f1: wait, P 0, nothing released or loaded. f2: loader step, loaded, op 3, main |
| 37 | as row 31, but the player leaves after two loader steps and picks LAN, and the module is gone when that begins | LAN f1: loaded, op 3, main; no loader step |
| 38 | as row 35, but the player leaves after 4 loader steps and picks LAN | LAN f1: P 0. f2-f600: loader steps. f601: the 600th step of this start, L3, main. A later online start: row 33 |
| 39 | newer file, module not in memory | F = R: loaded, op 3; nothing released |
| 40 | newer file, module not in memory, loading fails | F: phase 4, error 2, no op 3 |
| 41 | LAN, in memory, newer file | f1: main; nothing released, no op 3 |
| 42 | online, U3MP_CONNECT_WORK off, in memory, newer file, count 1; gone at the second loader step | f1 = F: L1, release, P 0. f2: loader step, P 0. f3 = R: loader step, loaded, op 3, main |

### 8.6 Begin and the small functions

| # | Situation | Result |
|---|---|---|
| 43 | begin in phase 0 with a valid profile, page opens | lobby click once, page (0x9e1863b1, 0) once; P 0, phase 1, error 0, ticks 0; `u3x_bar_moved()` = 0 |
| 44 | the same, page does not open | lobby click once; P 0, phase 0, error 1, ticks 0 |
| 45 | begin again after a start that ended at P 18 | P 0, and the start does all its work again, the sync included |
| 46 | `u3x_sync_first()` with op 2 answering 16 / -1 / 2 | 1 / 0 / 0 |
| 47 | `u3x_sync_first()` with U3MP_CONNECT_WORK off | 0, op 2 not called |
| 48 | `u3x_bar_moved()` after polls with step 0 only / after a poll with step 1 | 0 / non-zero |

## 9. Details

- **The main stage** is `U3X_FN void netinit_main(uintptr_t base, void *s);` in `namespace g39p3` (`G39_enter_leave.md`, 6.6). When it
  is called the startup phase (`s` + 680) is 1 and the net script module is there. It is called at most once per start and
  is the last thing in its frame. It writes P itself, reads the LAN flag itself and sets up all network state. It ends in
  phase 2, in phase 4 with startup error 3 (no network pools, P shows 5), or it has ended the start itself (the online
  profile could not be downloaded).
- **The startup tick** `u3x_startup_tick` calls `g39p3::netinit_step(base, s)`: only while the startup phase is 1, not while
  the menu's UI state (u32 at image 0x17bd080 + 8) is 7 or 8, at most once per frame, and only while the Connecting page is
  drawn. It has raised the startup ticks (`s` + 688) before that.
- **Showing the page** is `u3h_show(base, s, 0x9e1863b1, 0)`; it answers 0 when the page was not shown.
- **Begin** starts only in startup phase 0, also after an error (phase 4). The callers put the phase back: Play Online
  (`u3h_k01_play_online`, which refuses in phases 1 and 2), the profile dialog when a profile is chosen or made, and the
  network shutdown.
- The LAN flag and U3MP_CONNECT_WORK do not change while a start runs.
- In a start that is not live, polling the earlier sync again in later frames of the sign-in wait is allowed (5.6).
