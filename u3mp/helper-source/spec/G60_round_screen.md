# G60. The board between rounds, and the fade of the film HUD

The code: `../reimpl2/G60/redone.cpp`, written from this text only. Chapter 5 describes the two functions of the group
that stayed (`../reimpl2/G60/part_a.cpp`). Each chapter stands alone: it can be taken out and used without the
others.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_r19_tick` | the scoreboard opens with Select, the results show after a round, boards fade in and out |
| 2 | `u3x_r19_draw` | the board that is open is drawn over the running game, sliding in and out |
| 3 | `u3x_rp_hud_fade` | the HUD of a film fades when the watched player looks through a scope |

Rules are outcomes. Any code with these outcomes is right, whatever its shape. Lists and tables are sorted by address,
by number or by slot, not by when something has to happen. Where an order matters, the text says so and why; everything
else is free. Reading memory and calling a function marked "query" may happen as often as you like and in any order.

"image 0x..." means `base + 0x...`, where `base` is the load address of the game image. All types are little-endian;
f32 is a single-precision float. A pointer read from the game is usable when `ptr_ok` (CONVENTIONS.h) says so;
otherwise treat it as missing.

## 0. The board object (chapters 1 and 2)

Every local screen has one board object of 0x74 bytes: screen 0 at image 0x17dd670, screen 1 at image 0x17dd6e4. It has
four slots. A slot is one menu page that can lie over the running game.

| Offset | Type | Meaning |
|---|---|---|
| +0x00 | u8 | 1 = the screen's player counts as dead, 0 = not |
| +0x08 + 24 * n | 24 bytes | slot n, n = 0..3 |
| +0x68 | s32 | the round state at the last run of chapter 1 |
| +0x6c | u8 | non-zero = the results of the round are ready (the game sets it) |

| Offset in the slot | Type | Meaning |
|---|---|---|
| +0x00 | u8 | 1 = open, 0 = closed |
| +0x04 | f32 | visibility, 0.0 (not to be seen) to 1.0 (fully there) |
| +0x08 | f32 | fade speed; the game starts with 1.0 |
| +0x0c | u8 | non-zero = the background gets darker behind this page |
| +0x10 | u32 | id of the menu page |
| +0x14 | s32 | when the slot was opened; only the game's switch function uses it |

| Slot | Page |
|---|---|
| 0 | the scoreboard that the player opens and closes with Select |
| 1 | not used: neither the game nor the helper ever opens it |
| 2 | the results of the round |
| 3 | the scoreboard of Elimination (game type 10) |

A closed slot can still be visible: it fades out.

The one caller of both functions is the helper's frame function. While multiplayer is active it calls, once per frame
and in the game thread, chapter 1 and then chapter 2 for screen 1, and then both for screen 0. Before that it has made
sure that the game functions named in chapters 1 and 2 are the known ones; do not use any others.

---

## 1. `u3x_r19_tick`: which boards are open, and how far they have faded

### 1.1 Interface

`extern "C" U3X_FN void u3x_r19_tick(uintptr_t base, void *s, uint8_t *obj, int scr);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image |
| `s` | the helper's own state; only handed on to the two game type queries |
| `obj` | the board object of the screen |
| `scr` | the screen, 0 or 1 |

What it may call:

| Function | Meaning |
|---|---|
| slot switch, image 0x796640: `void (uint8_t *obj, uint32_t slot, uint32_t open, uint32_t sound)` | opens (1) or closes (0) a slot. Does nothing when the slot is already like that. Otherwise it sets the slot's open byte and does what belongs to it: opening notes the time and has the page laid out anew, closing takes down a popup that lies over the menu, with the popup's sound. With `sound` 1, slot 0 makes its open or close sound |
| event, image 0x1197380: `void (uint64_t *result, void *sender, uint32_t id, uint8_t *process, uint64_t *a, uint64_t *b, uint64_t *c, uint64_t *d)` | query for the three ids of 1.2: asks a process of the game something. `result` and `a` to `d` point to three u64 each, 16-byte aligned, all zero before the call; `sender` is null; `process` may be null. There is an answer when the third u64 of `result` is non-zero afterwards. The answer is the first u64 |
| `extern "C" int32_t u3h_pm_type(uintptr_t base, void *s);` | query: the game type. 10 = Elimination |
| `extern "C" int u3h_pm_coop(uintptr_t base, void *s);` | query: non-zero = a co-op game type. Types 10 and 12 never are |
| `extern "C" int u3x_rp_dead(const uint8_t *record);` | query: non-zero = the player of this net player record is dead |
| `extern "C" uint8_t *u3x_rp_h(const uint8_t *handle);` | query: the object that a handle of the game stands for, or null |
| `ext_eb()` (CONVENTIONS.h) | the helper's switch and diagnostic words |

### 1.2 Game data

| Place | Type | Meaning |
|---|---|---|
| image 0x16e2fa0 | pointer | the pad object. The record of pad n is at that address + 0x7e0 + 0x1d8 * n |
| pad record +0x94 | u32 | buttons that went down in this frame; bit 0x100000 = Select |
| pad record +0x9c | u32 | bit 0x2 = the pad's input is blocked |
| image 0x17b4a68 | u64 | Select works only while this is 0 |
| image 0x17b4bac | f32 | length of this frame in seconds |
| image 0x17bd080, 0x17bfa10 | object | the menu of screen 0, of screen 1. u32 at +0x08 non-zero and u32 at +0x0c equal to 1 = a menu page is open |
| image 0x17c5b70 | u8 | non-zero = Select does not work in film playback |
| image 0x17cb3d0 + 8 * k | pointer | the net player record of screen k's player |
| image 0x17cb3f0 + 0x9c0 * i | record | the net player record of player i, i = 0..9 |
| image 0x17d1868 | s32 | the round state: 2 = the round runs, 3 = the round is over, 4 and 5 = the stages after it |
| image 0x17d186c | s32 | the mode word of the ended match |
| image 0x17d1870 | s32 | the step word, used in round state 5 |
| image 0x17d1a84 | u8 | non-zero = film playback |
| image 0x17d7aa4 | u8 | non-zero = always show the results (a test setting) |
| image 0x17d7ab4 | u8 | non-zero = Select does not work |
| image 0x17d7b06 | u8 | non-zero = there is a second player on this PC |
| image 0x17f2fc0 | s32 | 3 = there is a second player on this PC |
| image 0x1b3ee38 | handle | the process that runs the net game (for `u3x_rp_h`) |
| net player record +0x21c | s32 | team; in co-op, 1 = the hunters |
| net player record +0x600 | s32 | co-op hunter: the enemy the player has picked to play next, 0 = none |

The state id of a process P: the pointer at P + 0x80 leads to A, the pointer at A + 0 to B, the pointer at B + 0x10 to
C, and the id is the u32 at C + 0x18. When P or one of these pointers is missing, the process has no state id.

| State id | Word used below |
|---|---|
| 0x1f574fac | the match is **rewinding** |
| 0x9f514949, and the mode word is 3 or 8 | the player is **leaving** |

| Event id | Question to the net game process |
|---|---|
| 0x8a87d1da | film playback only: which player is watched? The low 32 bits of the answer are the index |
| 0xe68ae001 | is the free camera on? Yes when there is an answer whose low 8 bits are not 0 |
| 0xf498c2b5 | film playback only: is the HUD shown? Yes when there is an answer whose low 8 bits are not 0 |

### 1.3 When it does nothing

For screen 1 without a second player on this PC (neither of the two places in 1.2 says so) the function changes nothing
and calls nothing except queries. In every other case all of 1.4 to 1.9 holds.

### 1.4 Which slots open and close

| Word in the tables | Meaning |
|---|---|
| opened | the slot switch with open 1, without sound |
| closed | the slot switch with open 0, without sound |
| closed quietly | only the open byte of the slot becomes 0; the slot switch is not used |
| unchanged | nothing |

A slot that is already like that needs no call: the switch would do nothing.

**Slot 0, the scoreboard**

| Game type | Round state | Condition | Slot 0 |
|---|---|---|---|
| 12 | any | | closed quietly |
| not 12 | 5 | rewinding | closed |
| not 12 | 5 | not rewinding, co-op | closed quietly |
| not 12 | 5 | not rewinding, no co-op, step word 3 | unchanged |
| not 12 | 5 | not rewinding, no co-op, step word not 3 | opened |
| 10 | 4 | leaving | opened |
| not 10, not 12 | 4 | leaving | opened, then closed quietly |
| not 12 | 3 | leaving, results ready | opened, then closed quietly |
| not 12 | 3 | leaving, results not ready | opened |
| not 12 | 3 or 4 | not leaving | closed |
| not 12 | 2 | | see 1.5 |
| not 12 | any other | leaving | opened |
| not 12 | any other | not leaving | closed |

**Slot 2, the results**

| Game type | Round state | Slot 2 |
|---|---|---|
| 12 | 3, results ready | closed quietly, then opened |
| 12 | any other case | closed quietly |
| not 12 | 3, results ready | opened |
| not 12 | any other case | closed |

**Slot 3, the Elimination scoreboard**

| Game type | Round state | Slot 3 |
|---|---|---|
| 10 | 4 | opened |
| 10 | 5, step word 3, not rewinding | opened, then closed |
| 12 | any | closed quietly |
| co-op | 5 | closed quietly |
| not 10, not 12 | 4 | closed quietly |
| not 12 | 3, results ready | closed quietly |
| any other case | | closed |

**Slot 1** must not be opened. No code of the game or the helper ever sets its open byte, so it is always closed already,
and nobody can notice whether this function closes it.

**On top of the tables** come, in this order, the test setting and then the free camera. Each starts from what is there
by then.

| Condition | Slots |
|---|---|
| the test setting "always show the results" is on | 0, 1 and 3 closed quietly, 2 opened |
| the free camera is on | all four closed quietly |

**Opening and closing again within one call must really happen**, wherever the tables say "then" and also when the test
setting or the free camera turns back what came before. The open bytes at the end do not show it, but the player can:

- Each real opening has the page laid out from the present size of its parts, not from the sizes kept from before. A page
  that is opened anew in every call is laid out like that in every frame, also while it fades out.
- Each real closing takes down a popup that lies over the menu, with the popup's sound. With the test setting on, for
  example, slot 2 closes and opens in every call of a running round, so no popup stays up.

The order matters only for one and the same slot. Between different slots it is free: an opening does not touch the
popup, and the popup can go only once, no matter which slot takes it down.

**Setting "only the scoreboard".** While bit 0x80 of `ext_eb()[0]` is set, "opened" does nothing for slots 2 and 3, in the
tables as well as for the test setting; it is only counted (word 188). Everything else stays the same. The setting is
made when the program starts and does not change.

### 1.5 The scoreboard while the round runs (round state 2, game type not 12)

| Last round state (+0x68) | Select | Slot 0 before | Slot 0 |
|---|---|---|---|
| not 5 | not pressed | any | unchanged |
| 5 | not pressed | any | closed |
| any | pressed | closed | opened with sound |
| not 5 | pressed | open | closed with sound |
| 5 | pressed | open | closed (without sound), then opened with sound |

"With sound" means the slot switch with `sound` 1. The test setting and the free camera come on top of this as well: a
press of Select can be heard and counts also when one of them closes the scoreboard again.

"Pressed" means that all of this holds; pad and menu are those of the screen (`scr`):

- the pad object is there, bit 0x100000 of pad record +0x94 is set and bit 0x2 of pad record +0x9c is not;
- the u64 at image 0x17b4a68 is 0;
- no menu page is open;
- the u8 at image 0x17c5b70 is 0, or this is not film playback;
- the u8 at image 0x17d7ab4 is 0.

With every press the fade speed of slot 0 becomes 2.0 (and stays so), and word 185 of `ext_eb()` goes up by one.

In all other round states, and in game type 12, Select does nothing here.

### 1.6 Is the player dead? (+0x00)

Only while the round runs (round state 2) and the game type is not 12; otherwise the byte keeps its value.

| Playback | The byte is 1 exactly when all of this holds |
|---|---|
| film | the exception below does not apply; the match is not rewinding; the HUD is shown; there is an answer to "which player is watched", its index is 0 to 9, and that player is dead |
| no film | the exception below does not apply; the net player record of the screen's player is missing, or it says that the player is dead |

Exception: in a co-op game, a screen's player with a record who is a hunter (team 1) and has picked an enemy (record
+0x600 is not 0) does not count as dead.

### 1.7 Fading

The visibility of each of the four slots moves by 4 * fade speed * frame length: up when the slot is open at the end of
this call, down when it is closed. It never leaves the range 0.0 to 1.0, and it ends at exactly 0.0 or exactly 1.0 when
the step would reach or pass that end. A slot at speed 1.0 thus needs a quarter of a second.

The results may differ from the exact value by up to 0.000001. The inputs are ordinary numbers; the sign of a zero does
not matter.

### 1.8 What is kept

At the end, +0x68 holds the round state of this call (also in game type 12).

### 1.9 Diagnostic words (`ext_eb()`)

| Word | At the end of a call that did something |
|---|---|
| 181 | one higher |
| 185 | one higher when Select was pressed as in 1.5 |
| 188 | with the setting "only the scoreboard": higher by the number of times the tables of 1.4 and the test setting say "opened" for slot 2 or 3 in this call (0, 1 or 2), whether the slot is open or not. Without the setting: unchanged |
| 190 | the bit pattern of slot 0's visibility |

### 1.10 Examples

Unless a row says something else: screen 0, one player, game type 1, no co-op, no film, no free camera, no setting, the
player's record is there and says "alive", Select not pressed, last round state = round state, results not ready, the
process has no state id, all visibilities 0.0 and all speeds 1.0, frame length 0.03125 s (one step = 0.125).

**Slots.** "Open before" and "open after" name the open slots. "Switch" lists the calls of the slot switch that change
something, as slot, open, sound. For one slot they stand in the order in which they happen; between different slots the
order does not matter. What is closed quietly is not in the list.

| # | Case | Open before | Open after | Switch |
|---|---|---|---|---|
| A1 | state 2, Select pressed | none | 0 | (0, 1, 1) |
| A2 | state 2, Select pressed | 0 | none | (0, 0, 1) |
| A3 | state 2 | 0 | 0 | none |
| A4 | state 2, last state 5 | 0 | none | (0, 0, 0) |
| A5 | state 2, last state 5, Select pressed | none | 0 | (0, 1, 1) |
| A6 | state 2, last state 5, Select pressed | 0 | 0 | (0, 0, 0), (0, 1, 1) |
| A7 | state 3, results ready | 0 | 2 | (0, 0, 0), (2, 1, 0) |
| A8 | state 3, results ready | 2 | 2 | none |
| A9 | state 3, results not ready, leaving (mode word 3) | none | 0 | (0, 1, 0) |
| A10 | state 3, results not ready, process state 0x9f514949 with mode word 4 | 0 | none | (0, 0, 0) |
| A11 | state 3, results ready, leaving (mode word 8) | 0 | 2 | (2, 1, 0) |
| A11b | state 3, results ready, leaving (mode word 8) | none | 2 | (0, 1, 0), (2, 1, 0) |
| A12 | state 4, type 10 | 0, 2 | 3 | (0, 0, 0), (2, 0, 0), (3, 1, 0) |
| A13 | state 4, type 10, leaving (mode word 8) | none | 0, 3 | (0, 1, 0), (3, 1, 0) |
| A14 | state 4, type 1 | 2 | none | (2, 0, 0) |
| A14b | state 4, type 1, leaving (mode word 3) | none | none | (0, 1, 0) |
| A15 | state 5, step word 1 | 2 | 0 | (0, 1, 0), (2, 0, 0) |
| A16 | state 5, step word 3 | 0 | 0 | none |
| A17 | state 5, step word 3, type 10 | 3 | none | (3, 0, 0) |
| A17b | state 5, step word 3, type 10 | none | none | (3, 1, 0), (3, 0, 0) |
| A18 | state 5, step word 1, type 8 (co-op) | 0, 2 | none | (2, 0, 0) |
| A19 | state 5, step word 1, rewinding | 0 | none | (0, 0, 0) |
| A20 | state 0 | 0, 2 | none | (0, 0, 0), (2, 0, 0) |
| A21 | state 2, type 12, Select pressed | none | none | none |
| A22 | state 3, type 12, results ready | none | 2 | (2, 1, 0) |
| A22b | state 3, type 12, results ready | 2 | 2 | (2, 1, 0) |
| A23 | state 2, test setting on | 0 | 2 | (2, 1, 0) |
| A23b | state 2, test setting on | 2 | 2 | (2, 0, 0), (2, 1, 0) |
| A23c | state 3, results ready, test setting on | 2 | 2 | none |
| A23d | state 2, type 12, test setting on | 2 | 2 | (2, 1, 0) |
| A23e | state 5, step word 1, test setting on | 2 | 2 | (0, 1, 0), (2, 0, 0), (2, 1, 0) |
| A24 | state 3, results ready, free camera | 2 | none | none |
| A24b | state 3, results ready, free camera | none | none | (2, 1, 0) |
| A24c | state 5, step word 1, free camera | none | none | (0, 1, 0) |
| A24d | state 2, free camera, test setting on | none | none | (2, 1, 0) |
| A25 | state 3, results ready, "only the scoreboard" | 0 | none | (0, 0, 0) |
| A26 | state 2, "only the scoreboard", Select pressed | none | 0 | (0, 1, 1) |
| A27 | state 4, type 10, "only the scoreboard" | 2 | none | (2, 0, 0) |
| A28 | state 3, results ready, the answer about the free camera is 0x100 | 2 | 2 | none |
| A29 | state 0, free camera | 0 | none | (0, 0, 0) |
| A30 | state 2, free camera, Select pressed | none | none | (0, 1, 1) |
| A31 | state 2, free camera, Select pressed | 0 | none | (0, 0, 1) |
| A32 | state 5, step word 3, type 10, "only the scoreboard" | none | none | none |
| A33 | state 3, results ready, "only the scoreboard", test setting on | none | none | none |
| A34 | state 2, last state 5, free camera, Select pressed | 0 | none | (0, 0, 0), (0, 1, 1) |

More about some rows:

| # | Also |
|---|---|
| A1 | speed of slot 0 = 2.0, its visibility 0.25, word 185 one higher, word 190 = 0x3e800000 |
| A2 | with visibility 1.0 before: 0.75 after |
| A6 | speed of slot 0 = 2.0, word 185 one higher; with visibility 0.5 before: 0.75 after |
| A7 | visibility of slot 2 = 0.125 |
| A21 | the dead byte keeps its value, word 185 stays |
| A22b, A23b | with visibility 0.5 of slot 2 before: 0.625 after |
| A24b, A24c | the same again in every further call. In A24b, with visibility 1.0 of slot 2 before: 0.875 after |
| A25, A27, A32 | word 188 one higher |
| A33 | word 188 two higher |
| A30, A31, A34 | speed of slot 0 = 2.0, word 185 one higher |

**Select that does nothing.** State 2, slot 0 closed, Select pressed, and in addition one of these; slot 0 stays closed
and word 185 stays:

| # | In addition |
|---|---|
| B1 | bit 0x2 of the pad's +0x9c is set |
| B2 | the u64 at image 0x17b4a68 is 1 |
| B3 | u32 menu +0x08 = 1 and u32 menu +0x0c = 1 |
| B4 | the u8 at image 0x17c5b70 is 1, film playback |
| B5 | the u8 at image 0x17d7ab4 is 1 |
| B6 | the pad object is null |

With menu +0x08 = 1 and menu +0x0c = 0 (B7), and with image 0x17c5b70 = 1 without film playback (B8), slot 0 does open.

**The dead byte.** State 2; the byte is 1 before when the result is 0, and 0 before when the result is 1.

| # | Case | Byte after |
|---|---|---|
| C1 | the player's record says "alive" | 0 |
| C2 | the player's record says "dead" | 1 |
| C3 | no record for the screen's player | 1 |
| C4 | type 8 (co-op), dead, team 1, picked enemy 5 | 0 |
| C5 | type 8 (co-op), dead, team 1, picked enemy 0 | 1 |
| C6 | type 8 (co-op), dead, team 0, picked enemy 5 | 1 |
| C7 | type 1, dead, team 1, picked enemy 5 | 1 |
| C8 | film, watched player 4 is dead, HUD shown | 1 |
| C9 | film, watched player 4 is dead, HUD not shown (answer 0) | 0 |
| C10 | film, watched player 4 is dead, no answer about the HUD | 0 |
| C11 | film, answer 10 for the watched player | 0 |
| C12 | film, no answer about the watched player, the screen's own player is dead | 0 |
| C13 | film, watched player 4 is dead, HUD shown, rewinding | 0 |
| C14 | film, watched player 4 is alive, HUD shown | 0 |

**Fading.** One slot, one call.

| # | Slot at the end | Visibility before | Speed | Frame length | Visibility after |
|---|---|---|---|---|---|
| F1 | open | 0.5 | 1.0 | 0.03125 | 0.625 |
| F2 | closed | 0.5 | 1.0 | 0.03125 | 0.375 |
| F3 | open | 0.9 | 2.0 | 0.03125 | 1.0 exactly |
| F4 | closed | 0.1 | 1.0 | 0.03125 | 0.0 exactly |
| F5 | open | 0.0 | 1.0 | 0.016666667 | 0.0666667 |
| F6 | open | 1.0 | 1.0 | 0.03125 | 1.0 exactly |
| F7 | closed | 0.75 | 2.0 | 0.0 | 0.75 |

**The second screen.** `scr` = 1, state 2, Select pressed on pad 1:

| # | Second player | Slot 0 of screen 1 | Word 181 | Last round state of screen 1 |
|---|---|---|---|---|
| S1 | none | stays closed | unchanged | unchanged |
| S2 | the u8 at image 0x17d7b06 is 1 | open | one higher | 2 |
| S3 | the s32 at image 0x17f2fc0 is 3 | open | one higher | 2 |
| S4 | the s32 at image 0x17f2fc0 is 2 | stays closed | unchanged | unchanged |

---

## 2. `u3x_r19_draw`: the open board over the running game

### 2.1 Interface

`extern "C" U3X_FN void u3x_r19_draw(uintptr_t base, void *s, uint8_t *obj, int scr);`

`base`, `obj` and `scr` are those of chapter 1; `s` is not needed. The board object is only read.

What it may call. Pages and their children are objects of the game: their first u64 points to a table of functions, and
"table + 0x10" is the function whose address stands at offset 0x10 of that table.

| Function | Meaning |
|---|---|
| layout, image 0x624500: `void (uint8_t *page, void *context, uint8_t *out)` | puts the page's parts in their places. `out` = 0x320 bytes, 16-byte aligned, all zero before the call. Its first four f32 are the page's rectangle afterwards |
| page frame, image 0x627520: `void (uint8_t *page, void *zero, void *context, void *look, void *rectangle)` | draws the page itself. `zero` = null, `look` = the address context + 0x08, `rectangle` = the four f32 from the layout, at a 16-byte aligned address |
| layer, image 0x63c430: `void (void *zero, void *zero)` | both null. Draws the layer that parts the focused child from the rest, with the strength at image 0x16e8110 |
| menu input, image 0x658050: `int32_t (uint8_t *menu, uint64_t zero, uint64_t zero)` | what the player does in the menu right now, as a number. Uses the user number of 2.4 |
| pad commands, image 0x10dda70: `void (uint8_t *pad_record, uint32_t pad, uint32_t value, const uint32_t *ids, uint32_t count)` | for a few frames, `value` 2 blocks the commands of the list on this pad. Copies at most ten ids; a shorter list is filled up with zeros. The order of the ids has no meaning |
| page, table + 0x10: `void (uint8_t *page, void *update)` | updates the page |
| page, table + 0x30: `void (uint8_t *page, int32_t one)` | with 1: switches the page on |
| child, table + 0x18: `void (uint8_t *child, void *zero, void *context)` | draws the child. `zero` = null |
| `extern "C" uint32_t u3h_crc_sid(const char *name);` | query: the id of a name |
| `ext_eb()` (CONVENTIONS.h) | the helper's diagnostic words |

### 2.2 Game data

| Place | Type | Meaning |
|---|---|---|
| image 0x16e2fa0 | pointer | the pad object. The record of pad n is at that address + 0x7e0 + 0x1d8 * n |
| image 0x16e8110 | f32 | strength of the layer |
| image 0x17b4a5f | u8 | non-zero = no board is drawn at all |
| image 0x17b4ba4 | s32 | the game clock, 300 ticks per second |
| image 0x17b4bac | u32 | length of this frame (an f32; it is only handed on) |
| image 0x17bd080 | object | the menu of screen 0, called "the menu" below |
| image 0x17c23a0 | u32 | the user number the menu code works with |
| image 0x17d1d10 | u8 | non-zero = a board does not darken the background |

| Offset in the menu | Type | Meaning |
|---|---|---|
| +0x08 | u32 | non-zero = a menu page is up |
| +0x390 | 160 pointers | the known pages. The list ends at the first null or after 160 |
| +0xdcc | f32 | how dark the background gets, 0.0 to 1.0 |
| +0xdd4 | u8 | 1 = somebody has already asked for a dark background in this frame |
| +0xdf5 | u8 | the menu's user, 0 or 1 |
| +0x13fc | u32 | is handed on in the context |
| +0x2694 | u32 | the user number again |

| Offset in a page | Type | Meaning |
|---|---|---|
| +0x10 | u32 | the page's id |
| +0xac | s32 | number of children |
| +0xb0 | pointer | array of pointers to the children |

A child has the focus when the u8 at its offset +0x08 is not 0.

### 2.3 Which slot is drawn, and how it moves

The slot with the highest number whose visibility is not 0.0 is drawn, open or not; the others are not.

| Situation | What happens |
|---|---|
| no slot is visible | nothing |
| the u8 at image 0x17b4a5f is not 0 | nothing |
| screen 1, some slot is visible, that u8 is 0 | only word 186 of `ext_eb()` goes up by one: this program draws the boards of screen 0 only |
| screen 0, some slot is visible, that u8 is 0 | 2.4 for the page of the slot, and 2.6 |

With the visibility v of that slot:

| The slot is | Strength g | Vertical shift of the page |
|---|---|---|
| open | 1 - (1 - v)² | -20 * (1 - g) |
| closed | v² | +20 * (1 - g) |

So an opening page comes quickly and settles gently, and a closing page moves off to the other side. The page is drawn
with the opacity v (not g). Tolerance: 0.000001 for g and v, 0.0001 for the shift.

### 2.4 Drawing the page

The page is the first known page of the menu with the slot's page id. Unusable pointers in the list are passed over. The
drawing is refused in these cases; then no game function is called, word 183 goes up by one, and of what this chapter
writes only 2.6 is left:

- the menu has no such page;
- the page's function table is missing, or one of the two functions of the page is missing (table + 0x10, table + 0x30);
- a menu page is up (menu +0x08).

Otherwise each of these happens once:

| Call | Values |
|---|---|
| layout | the page, the context of 2.5, a zeroed output block |
| menu input | the menu, 0, 0 |
| pad commands, only when the pad object is there | pad 2 when the menu's user is 0, else pad 3; the record of that pad; value 2; the nine ids below; count 9 |
| page frame | the page, null, the context, context + 0x08, the rectangle from the layout |
| page, table + 0x10 | the page, the update block below |
| page, table + 0x30 | the page, 1 |
| the children and the layer | see 2.4.1 |

What has to come first, and why:

- The menu's user (menu +0xdf5) stands in image 0x17c23a0 and in menu +0x2694 before the first call: the game functions
  look there.
- The page is switched on, then updated, then laid out, then its frame is drawn, then its children: each of these works
  with what the one before has made.
- The menu input is asked before the update, which gets the answer.
- The pad commands are set before the page is switched on: the page finds these commands blocked from the first frame on.

The update block, 16 bytes:

| Offset | Type | Value |
|---|---|---|
| +0x00 | u64 | address of the menu |
| +0x08 | s32 | from the menu input: 1 gives 1, 2 gives 2, 8 gives 5, everything else gives 0 |
| +0x0c | u32 | the frame length, bit for bit |

The nine ids, in any order: 0xc1e54d53 (its name is not known) and those of the names "buddy-up", "look", "look-press",
"medal-streak", "melee-attack", "melee-attack-hold", "melee-attack-release" and "melee-attack-repeat". The eight are
worked out with `u3h_crc_sid`, not written down as numbers. So looking around and hitting do not work while a board is
drawn. A tenth id 0 (count 10) is the same for the game and allowed.

After a page was drawn, word 182 is one higher and word 184 is the page's id, also when the children were left out.

#### 2.4.1 The children

| Children | What is drawn |
|---|---|
| more than 64, or at least one but no usable array | no child and no layer; word 183 goes up by one |
| 0 or less | only the layer |
| 1 to 64 | all of them, and the layer once |

- The first child in the list that has the focus is drawn last, over the layer. All others, also further ones with the
  focus, are drawn before the layer, in the order of the list (a later child lies over an earlier one).
- Without a child with the focus, the layer comes after all children.
- A child with an unusable pointer or without its function (table + 0x18) is not drawn; the rest is not affected.
- The strength at image 0x16e8110 is 1.0 while the layer and the focused child are drawn. While the others are drawn, and
  after the call, it has the value from before.

### 2.5 The context

One block of 0x50 bytes, 16-byte aligned. The layout, the page frame and all children get the same block; it is not
filled again in between.

| Offset | Type | Value |
|---|---|---|
| +0x00 | u64 | address of the menu + 0x10 |
| +0x08 | 4 f32 | 1.0 each (colour) |
| +0x18 | f32 | the opacity v |
| +0x1c | 2 f32 | 0.0 each |
| +0x24 | f32 | 1.0 (size) |
| +0x28 | f32 | 0.0 (horizontal shift) |
| +0x2c | f32 | the vertical shift of 2.3 |
| +0x30 | 4 f32 | 0.0, 0.0, 1280.0, 720.0 (the screen) |
| +0x40 | f32 | the game clock in seconds; relative tolerance 0.000001 |
| +0x44 | u8 | 0 |
| +0x48 | u32 | the u32 at menu +0x13fc |
| everything else | | 0 |

### 2.6 Darkening the background

This does not depend on whether the page could be drawn. It happens when all of this holds: the slot darkens the
background (slot +0x0c), the u8 at image 0x17d1d10 is 0, and nobody has asked for it in this frame (menu +0xdd4 is 0
after the page was drawn). Then:

| Place | Value at the end |
|---|---|
| menu +0xdcc | the strength g |
| menu +0xdd4 | 1 |
| word 187 of `ext_eb()` | one higher |

Otherwise the three keep their values.

### 2.7 Examples

Unless a row says something else: screen 0, slot 2 with page id 0x3d437466 that darkens the background, no other slot
visible, a page with that id and no children, menu user 0, pad object there, no menu page up.

**Movement**

| # | Slot 2 | Opacity | Vertical shift | menu +0xdcc |
|---|---|---|---|---|
| M1 | open, visibility 0.25 | 0.25 | -11.25 | 0.4375 |
| M2 | open, visibility 0.5 | 0.5 | -5.0 | 0.75 |
| M3 | open, visibility 1.0 | 1.0 | 0.0 | 1.0 |
| M4 | closed, visibility 0.5 | 0.5 | +15.0 | 0.25 |
| M5 | closed, visibility 0.25 | 0.25 | +18.75 | 0.0625 |

**Which page, and what happens**

| # | Case | Page drawn | Words that go up by one |
|---|---|---|---|
| D1 | slot 0 (page 0xf650325d) and slot 2 both visible | 0x3d437466 | 182, 187 |
| D2 | only slot 0 visible, does not darken | 0xf650325d | 182 |
| D3 | nothing visible | none | none |
| D4 | the u8 at image 0x17b4a5f is 1 | none | none |
| D5 | screen 1 | none | 186 |
| D6 | the menu does not know the page | none | 183, 187 |
| D7 | a menu page is up | none | 183, 187 |
| D8 | the u8 at image 0x17d1d10 is 1 | 0x3d437466 | 182 |
| D9 | menu +0xdd4 is already 1, +0xdcc is 0.3 | 0x3d437466; +0xdcc stays 0.3 | 182 |
| D10 | the page stands behind a null in the list | none | 183, 187 |
| D11 | the page's table has no function at +0x30 | none | 183, 187 |
| D12 | 65 children | 0x3d437466, no child, no layer | 182, 183, 187 |

**Order of the drawing** ("child 1" is the first in the list)

| # | Children | Drawn, first to last |
|---|---|---|
| O1 | 1, 2, 3; none has the focus | child 1, child 2, child 3, layer |
| O2 | 1, 2, 3; 2 has the focus | child 1, child 3, layer, child 2 |
| O3 | 1, 2, 3; 1 and 3 have the focus | child 2, child 3, layer, child 1 |
| O4 | none (number 0, or -1) | layer |
| O5 | 1, null, 3; 3 has the focus | child 1, layer, child 3 |
| O6 | 1 without a function, 2; none has the focus | child 2, layer |

With the strength 0.5 before the call, in O2 children 1 and 3 see 0.5, the layer and child 2 see 1.0, and afterwards it
is 0.5 again.

**Values handed on**

| # | Input | Output |
|---|---|---|
| V1 | menu input answers 0, 1, 2, 3, 5, 8, -1 | update +0x08 = 0, 1, 2, 0, 0, 5, 0 |
| V2 | menu's user 0; 1 | pad 2, record at pad object + 0xb90; pad 3, record at pad object + 0xd68. Image 0x17c23a0 and menu +0x2694 = 0; 1 |
| V3 | clock 450 | context +0x40 = 1.5 |
| V4 | frame length 0x3d088889 | update +0x0c = 0x3d088889 |
| V5 | the pad object is null | no pad commands, everything else as usual |

---

## 3. `u3x_rp_hud_fade`: the fade of the film HUD

### 3.1 Purpose and interface

In film playback the picture shows what a player saw. When that player looks through a scope, the film cameras let the
HUD of screen 0 fade. This function hands the wanted fade to the game's HUD.

`extern "C" U3X_FN void u3x_rp_hud_fade(uintptr_t base, uint32_t a, uint32_t b, uint32_t c, uint32_t i, uint8_t by);`

`a`, `b` and `c` are f32 values given as bit patterns. All values are allowed; the film cameras use an opacity from 0.0
to 1.0 for `a`, and 0.0, 1.0, 1, 0 for the other four. It calls nothing.

### 3.2 Result

The pointer at image 0x18061c0 leads to the HUD's fade object. It is always there when this function is called. After the
call:

| Offset in the fade object | Type | Value |
|---|---|---|
| +0x04 | u32 | `i` |
| +0x08 | u8 | `by` |
| +0x0c | u32 | `a` |
| +0x10 | u32 | `b` |
| +0x14 | u32 | `c` |

The values are stored bit for bit. Everything else in the object keeps its value, also the three bytes after +0x08. The
object belongs to the game thread, in which this runs, so the order of the writes does not matter.

### 3.3 Example

A fade object of 0x20 bytes, all 0xee before:

| # | Call | Object after, as u32 from +0x00 |
|---|---|---|
| H1 | a = 0x3f400000, b = 0, c = 0x3f800000, i = 1, by = 0 | eeeeeeee 00000001 eeeeee00 3f400000 00000000 3f800000 eeeeeeee eeeeeeee |
| H2 | a = 0x7fc00001, b = 0x80000000, c = 0xffffffff, i = 0xffffffff, by = 0xff | eeeeeeee ffffffff eeeeeeff 7fc00001 80000000 ffffffff eeeeeeee eeeeeeee |

---

## 4. Building (all chapters)

- Functions 1 to 3 have to keep exactly the names and parameters given. Everything else that the new code brings along
  belongs into a namespace of its own.
- Declare the helper functions named in 1.1 and 2.1 as they stand there; they exist already.
- The code is built without SSE: do the float work with the tools of CONVENTIONS.h on bit patterns.
- There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist, but the compiler may put calls to them
  in, above all for zeroed blocks. The finished object file may want only the functions named in 1.1 and 2.1 and
  `u3h_ext`; look at its list of undefined symbols.
- The layout's output block may be a `U3X_BSS` variable: it is needed only during one call, and all of this runs in one
  thread.
- Constant data goes into `U3X_RO` arrays only.

## 5. Kept functions

**`int u3x_r19_frame(uintptr_t base, void *s)`** runs once per frame of the game and always returns 0. The word 180 of
`ext_eb()` counts it, and `u3h_ol01_tick(base)` and `u3h_rc_auto_tick(base)` run in every frame. The rest happens only
when `u3x_r19_callees(base)` says yes and the byte at image 0x17d5c61 is not 0: for screen 1, then for screen 0 (board
object = image 0x17dd670 + 0x74 per screen) the board is worked out (`u3x_r19_tick`) and drawn (`u3x_r19_draw`). The
first time a screen comes along, its slot 3 gets the page 0xf650325d (u32 at +0x60) unless a page stands there already;
word 191 counts that.

**`int u3x_r19_callees(uintptr_t base)`** tells whether the seven game functions the board needs are the expected ones:
the first 32 bits of 0x624500, 0x627520, 0x10dda70, 0x796640, 0x1197380 and 0x63c430 are 0xe5894855, those of 0x658050 are
0x0d8d4853. It looks once and keeps the answer (1 yes, 0 no); word 189 counts each function that differs.

## 6. Details

- Every function address in the table of a page or of a child of a page is a multiple of 16. An address that `ptr_ok`
  refuses counts as missing: the page functions at table + 0x10 and + 0x30 and the child function at table + 0x18.
- The process with the state id is the net game process, which `u3x_rp_h(image 0x1b3ee38)` gives and to which the events
  go. Without it there is no state id: the match is not rewinding and the player is not leaving.
- When the first child with the focus cannot be drawn it still is the one with the focus and is left out. Further
  children with the focus are drawn before the layer, and the layer is drawn as usual. A child with an unusable pointer
  has no focus.
- When the first child with the focus stands more than once in the list it is drawn once, over the layer. Example: list
  1, 2, 1, and 1 has the focus: child 2, layer, child 1.
- The order between menu input and pad commands is free: neither looks at what the other changes.
- The strength of the layer that is put back after the call is the one that stands at image 0x16e8110 right before the
  layer is drawn, after the children without the focus: some drawing functions of the game write there, and what they
  leave has to be kept.
