# G03. Playing a saved film, the time of the match, the pose of remote characters

The code: `../reimpl2/G03/redone.cpp`, written from this text only. The groups G11 (chapter 3) and G51 (chapter 4) use
it too. The four chapters have nothing to do with each other, except that
chapter 1 calls the function of chapter 2. Each chapter stands alone: it can be taken out and used without the others.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_rp_update` | a saved film plays in the Cinema: pause, speed, keys, camera, bookmarks |
| 2 | `u3x_rp_cycle_player` | up and down in a film go to the next player who is there |
| 3 | `u3x_time_sample` | all PCs of a match agree about the time |
| 4 | `r2_G51::g51::snapshot_step`, `r2_G51::g51::pose_commands` | the other players move the way they really do |

Rules are outcomes. Any code with these outcomes is right, whatever its shape, its helper functions and their names.
Tables have no order: their rows and the sections are sorted for reading. Where an order matters, the chapter says so and
says why; everything else is free. A function marked "query" changes nothing: call it as often as you like, whenever you
like, or not at all. Every other call is made exactly as often as the rules say.

u8 / u16 / u32 / u64 are unsigned, s32 is signed, all little-endian. A "float" in memory is given by its 32-bit pattern
(0x3f800000 = 1.0). "Word n" is entry n of the helper's diagnostic words (`ext_eb()` if not said otherwise).

**Building (all chapters).** There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist, but the
compiler can still put calls to them in, for copied or zero-filled blocks above all. The finished object file may want
only the functions that the chapter names and `u3h_ext`: look at its list of undefined symbols. Constant data goes into
`U3X_RO` arrays only, private functions are `U3X_FN` or always inlined, and no float is a parameter or a result of a
function that is not inlined. Private names go into a namespace of their own, so that they do not clash with other code.

---

## 1. `u3x_rp_update`: one frame of a film

### 1.1 Purpose

In the Cinema the player watches a saved match. The film is a list of events with times; the game plays the match again
by carrying them out at the right moment. This function does the film's work for one frame: the keys, pause and speed,
the events that are due, the camera, the bookmarks for jumping back, and the copy into a new film when the player records
one from the film. It takes the place of a game function that is empty in this version of the game.

### 1.2 Interface

`extern "C" U3X_FN int u3x_rp_update(uintptr_t base, uint8_t *st);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image 0x..." below means `base + 0x...` |
| `st` | the game's record for "a film is running". Its u64 at +8 is the address of the film player's record, `own` below |

Result: 1; only a frame with a screenshot has another source for it (1.5). It is called once per frame in the game thread.

Functions of the helper that it may call (`extern "C"` if not said otherwise):

| Function | Meaning |
|---|---|
| `uint8_t *u3x_rp_trk(uintptr_t base, uint32_t i);` | query: the record of player `i`, 0..9; null while no net game runs |
| `uint8_t *u3x_rp_self(uint8_t *own);` | query: the object that gets the film's messages; can be null, the message is sent all the same |
| `uint32_t *u3x_rp_pad(uintptr_t base);` | query: address of the word with the keys that were pressed in this frame |
| `int u3x_rp_enter_cross(uintptr_t base);` | query: not 0 = cross is the enter key and circle the back key; 0 = the other way round |
| `int u3x_rp_menu_up(uintptr_t base);` | query: not 0 = a menu lies over the film |
| `uint8_t *u3x_rp_cammgr(uintptr_t base);` | the camera manager. It stops the game with an error when there is none, so it is asked only for the calls that need it |
| `void u3x_rp_cycle_player(uintptr_t base, uint8_t *own, int32_t dir, const uint8_t *cur);` | chapter 2: shows the next player in direction `dir`; `cur` = the record of the player shown now |
| `void u3x_rp_send(uintptr_t base, uint32_t msg, uint8_t *target);` | sends the message `msg`. It is carried out before the function returns |
| `void u3x_ovr_scale(uintptr_t base, uint8_t *addr, const void *val);` | sets the time scale at `addr` to the float at `val` for this frame; `val` is read during the call only |
| `U3X_FN void rp_rumble_off(uintptr_t base, int k);` (C++, in the unnamed namespace of the file) | keeps pad `k` from rumbling for two frames |
| `void u3x_render_defaults(uintptr_t base);` | takes the picture settings of the game as the film's own |
| `void u3x_clock_reset(uint8_t *clock, uint32_t game_time, int32_t t);` | sets the film clock to the time `t` |
| `uint32_t u3x_stream_read(uintptr_t base, uint8_t *stream, uint32_t n);` | reads the next `n` bits (1..32) of a bit stream and moves its position on |
| `void u3x_stream_write(uintptr_t base, uint8_t *stream, uint32_t value, uint32_t n);` | writes the low `n` bits of `value` and moves the position on |
| `void u3x_bookmark_create(uintptr_t base, uint8_t *bookmark, int32_t t);` | fills a bookmark with the state of the match now, for the film time `t` |
| `void u3x_bookmark_move(uint8_t *to, const uint8_t *from);` | the bookmark `to` gets what `from` holds; `from` stays as it is |
| `int u3x_rp_screenshot_step(uintptr_t base, uint8_t *st, uint8_t *own);` | the work of a frame with a screenshot |
| `void u3h_rp_cam_mode12(uintptr_t base, uint8_t *st, uint8_t *own);` | the free camera and the camera around a player |
| `void u3h_rp_render_vars(uintptr_t base, uint8_t *own);` | the film's picture settings |
| `void u3h_rp_cam_target(uintptr_t base, uint8_t *own);` | puts the camera on the player who is shown. It can write the number of that player to image 0x17c5a34 and switch on parts of the HUD |

Functions of the game (`game_call<Result>(base + offset, ...)`):

| Image offset | Signature | Meaning |
|---|---|---|
| 0x560280 | `void (uint64_t zero, int paused)` | tells the game that the film was paused (1) or goes on (0) |
| 0x6a2700 | `int32_t (uint8_t *film)` | query: how many seconds of the film have run |
| 0x6a28c0 | `void (uint8_t *file)` | loads and saves a film file piece by piece; once per frame for each file |
| 0x6a3130 | `void (uint8_t *copy)` | closes the new film |
| 0x6c2b50 | `uint8_t *(uint32_t type)` | an event object for an event of this type (never null) |
| 0x7230f0 | `void (uint8_t *net, uint8_t *own, int zero)` | the frame work of the net game: brings the player records and the limits (1.3) up to date |
| 0xda1590 | `void (const uint32_t *heap, uint8_t *name, uint64_t zero, uint8_t *name_again)` | from now on memory comes from the film's heap. `*heap` is 0x14, both names are image 0x13ac250 |
| 0xda18b0 | `void ()` | ends that |
| 0x101b530 | `uint8_t *(uint8_t *manager, uint64_t *type, uint64_t *zero, void *null)` | sets a camera of a type; `*type` is an address, `*zero` is 0; the result has no use |
| 0x1019550 | `void (uint8_t *manager)` | moves the cameras for this frame |
| 0x125c770 | `void (uint8_t *st)` | the work that every such record needs once per frame |

Two kinds of objects bring functions of their own: the object starts with the address of its function table, and the
function's address stands at a byte offset in the table.

| Object | Offset in the table | Signature | Meaning |
|---|---|---|---|
| `own` | 0x1c0 | `void (uint8_t *own)` | the waiting time is over |
| `own` | 0x1c8 | `void (uint8_t *own)` | jumps to the chosen bookmark |
| `own` | 0x1d8 | `void (uint8_t *own)` | leaves the film |
| event | 0x08 | `void (uint8_t *event)` | the event object is not needed any more |
| event | 0x10 | `void (uint8_t *event, uint8_t *stream)` | reads the event's content from the stream, as many bits as it needs |
| event | 0x18 | `void (uint8_t *event, uint8_t *stream)` | writes the event's content to the stream |
| event | 0x20 | `void (uint8_t *event, int zero)` | carries the event out |

### 1.3 Fields

Times are in ticks of 1/300 second if nothing else is said.

| Image offset | Type | Name below | Meaning |
|---|---|---|---|
| 0x16e716c | u32, float | SPEED | the speed of the film; 1.0 = normal. The function has to handle 0.0 to 1000.0; what it does with other values is free |
| 0x16e7170 | u8 | LEAVE | not 0: the film is to be left |
| 0x17b4a5d | u8 | | the game clocks' own copy of the pause state |
| 0x17b4a68 | u64 | HOLD | not 0: the game holds its clocks |
| 0x17b4adc, 0x17b4b1c | u32, float each | | the time scales of the two world clocks |
| 0x17b4af4, 0x17b4b34 | u16 each | | how many pauses the two world clocks have |
| 0x17c3570 | u8 | TOLD | the pause state the game was told last, 0 or 1 |
| 0x17c3571 | u8 | PAUSE | the pause state that is wanted, 0 or 1 |
| 0x17c3572 | u8 | NEXT | what PAUSE becomes after the next picture. PAUSE 0 with NEXT 1 shows exactly one picture |
| 0x17c3580 | address | CLOCK | the film clock; its s32 at +0xc is the film time now |
| 0x17c3838 | bit stream | FILM | the events of the film, being read |
| 0x17c3850 | bit stream | COPY | the events of the new film, being written |
| 0x17c3ba8 | record | FILE | the film: s32 +0x158 its length in seconds (0 to 7000000 have to be handled, the rest is free), s32 +0x1dbc the film time of its start, s32 +0x1fc4 number of bookmarks |
| 0x17c5a10 | s32 | MODE | the camera: 0 on a player, 1 free, 2 around a player |
| 0x17c5a34 | s32 | | number of the player whom the camera follows, -1 = nobody |
| 0x17c5b70 | u8 | EXPORT | not 0: the film is being saved as a video, the player has no keys |
| 0x17c5cf8 | record | COPYFILE | the file of the new film; its u32 at +8 is not 0 while the player records one |
| 0x17cb060 | record | | the net game |
| 0x17d1d10 | u8 | NOCAMERA | a limit: not 0 = no camera, no bookmarks, no other player, at most normal speed |
| 0x17d1d11 | u8 | NOFREE | a limit: not 0 = no free camera, at most three times the normal speed |
| 0x1805fa8 | u32 | | which parts of the HUD are shown, one bit each |
| 0x1ae95e0 | | | the camera type "none"; only its address is used |
| 0x1b24b98 | address | GAME | the game's clocks: u32 +0x20, for `u3x_clock_reset`; s32 +0x114 the game time now |
| 0x1b377d8 | address | | a record that wants to know the speed, as a s32 at +0x90 |

A bit stream: u64 +0 address of its words, u32 +8 position in bits, u32 +0xc size in bits.

| `own` | Type | Meaning |
|---|---|---|
| +0x198, +0x19c | u32, float each | how far two camera changes have come; 1.0 = finished |
| +0x1b0 | u8 | not 0: the film shows a player |
| +0x1b1 | u8 | not 0: somebody has asked for one picture |
| +0x1b2 | u8 | not 0: a screenshot is being taken |
| +0x1b8 | s32 | number of the player who is shown |
| +0x1bc | u8 | 1: the help with the keys is switched on. Always 0 or 1 |
| +0x1bd | u8 | 1: the HUD of the film is switched on. Always 0 or 1 |
| +0x1be | u8 | not 0: somebody has asked for a pause |
| +0x1bf | u8 | not 0: the film has taken the picture settings |
| +0x1c4 | s32 | film time at which the waiting time began |
| +0x1c8 | u8 | not 0: a waiting time runs |
| +0x1f8 | 25 x 0x30 bytes | the bookmarks, place 0 first |
| +0x6a8 | s32 | number of bookmarks, 0..25 |
| +0x6ac | s32 | film time of the last bookmark |
| +0x6b0 | s32 | place of the last bookmark |
| +0x6b4 | s32 | game time at which the jump to a chosen bookmark is due; 0 or less = no jump |

| Record | Offset | Type | Meaning |
|---|---|---|---|
| player | +0xe1 | u8 | not 0: he takes part |
| player | +0x5e4 | u8 | not 0: he is not to be shown |
| event object | +0x08 | u8 | the type of the event |
| event object | +0x0a | u8 | how many still need the object, 1 or more |
| bookmark | +0x08, +0x10, +0x18, +0x1c | u32 each | 0 in an empty place |
| bookmark | +0x28 | u64 | 0 in an empty place |
| bookmark | +0x00, +0x0c, +0x20 | | its memory; belongs to the place and stays there |

Keys in the word of `u3x_rp_pad`: up 0x10, down 0x40, R2 0x200, triangle 0x1000, circle 0x2000, cross 0x4000, square
0x8000.

### 1.4 Words

| Word | Meaning |
|---|---|
| *stopped* | HOLD is not 0, or a menu lies over the film |
| *keys work* | no menu lies over the film and EXPORT is 0 |
| *help shown* | `own` +0x1bc is 1 and EXPORT is 0, after the keys of this frame |
| *the enter key*, *the back key* | cross and circle, or the other way round, as `u3x_rp_enter_cross` says |
| *send* | one call of `u3x_rp_send` with the target `u3x_rp_self(own)` |
| NOW | the film time after the rule for the end of the film (1.5.4) and before the first event of this frame |

### 1.5 Rules

There are three kinds of frames:

| Frame | When | Result | What it does |
|---|---|---|---|
| with a screenshot | `own` +0x1b2 is not 0 | the result of `u3x_rp_screenshot_step(base, st, own)`, which is called once | nothing else but the calls of `u3h_rp_cam_mode12` and `u3h_rp_render_vars` in 1.5.1 |
| cut short | the new film has no room for an event (1.5.6) | 1 | everything up to that event; 1.5.6 says what is left out |
| normal | all others | 1 | everything below |

Word 40 is one higher after every frame.

#### 1.5.1 Work of every frame

| Call | When |
|---|---|
| `u3h_rp_cam_mode12(base, st, own)` | once when MODE is 1 or 2 at the start of the frame, else not |
| `u3h_rp_render_vars(base, own)` | once |
| net game, image 0x7230f0, with the record at image 0x17cb060, `own`, 0 | once |
| file work, image 0x6a28c0 | once for FILE and once for COPYFILE |
| cameras, image 0x1019550, with the camera manager | once when HOLD is 0, else not |
| the film's heap: image 0xda1590 and 0xda18b0 | once each |
| `st`, image 0x125c770 | once |

#### 1.5.2 Speed

| NOCAMERA | NOFREE | SPEED | Time scale | SPEED afterwards |
|---|---|---|---|---|
| not 0 | any | above 1.0 | 1.0 | unchanged |
| 0 | not 0 | above 3.0 | 3.0 | 3.0 |
| all other cases | | | SPEED | unchanged |

Both world clocks get the time scale, each with one `u3x_ovr_scale`. The record at the address in image 0x1b377d8 gets,
at +0x90, the whole part of SPEED x 20 (cut toward zero), plus 20. This goes by SPEED as it is before the limit of 3.0. The whole part is
that of the exact product: for 0x3eb33333 (a little below 0.35) the product is a little below 7, which gives 26. A
product that is rounded to a float first would be 7 and give 27.

#### 1.5.3 Pause

PAUSE, NEXT and the request for one picture (`own` +0x1b1). "Before" is after the messages of this frame (1.6):

| Stopped | PAUSE before | +0x1b1 before | R2 pressed | PAUSE | NEXT | +0x1b1 |
|---|---|---|---|---|---|---|
| no | 1 | not 0 | any | 0 | 1 | 0 |
| no | 1 | 0 | yes | 0 | 1 | 0 |
| no | 1 | 0 | no | 1 | unchanged | 0 |
| no | 0 | any | any | 0 | unchanged | unchanged |
| yes | any | any | any | 1 | 1 | unchanged |

R2 has no other condition: it works while the help is shown, too. While the film is not stopped, the pads 2 and 0 are
kept from rumbling, with one `rp_rumble_off` each.

When PAUSE is then not the same as TOLD, image 0x560280 is called once with 0 and PAUSE. Afterwards TOLD and the byte
at image 0x17b4a5d are the same as PAUSE, and the two pause counts are one higher (paused) or one lower (goes on). A count
that is 0 is not lowered. When PAUSE and TOLD are the same, none of this happens.

Two other rules set PAUSE to 1 as well (1.5.5 and 1.5.8). They come too late for this frame: the game is told in the next
one.

#### 1.5.4 The end of the film

When the seconds that have run (image 0x6a2700 with FILE) are more than the film's length, the film clock is set to the
film's last moment, once: `u3x_clock_reset(CLOCK, the u32 at GAME +0x20, t)` with t = start + 300 x length.

#### 1.5.5 Events

In FILM one event follows the other:

| Field | Size |
|---|---|
| time | 32 bits, signed; 0 = the film ends here, nothing follows |
| type | 8 bits |
| content | as many bits as the event reads |

FILM stands at the first bit of a time when the frame starts. Every event whose time is not later than NOW is due. All
due events are handled in the order of the film. For one event, the object that image 0x6c2b50 gives for the type

- reads its content from FILM (0x10 in its table), while FILM stands right behind the type,
- is carried out (0x20 in its table, with 0) after it has read,
- is copied into the new film after that, if one is being recorded (1.5.6),
- is needed by one less at the end (+0x0a). When that makes it 0, its function 0x08 is called as the last thing.

| What comes after the last due event | FILM afterwards | What else happens |
|---|---|---|
| an event that is later than NOW | at the first bit of its time | nothing |
| the end, EXPORT is 0 | at the first bit of the time 0 | PAUSE and NEXT are 1; image 0x6a3130 is called once with COPYFILE |
| the end, EXPORT is not 0 | does not matter | `own` leaves the film: 0x1d8 in its table, once |

#### 1.5.6 The new film

An event is copied when the u32 at COPYFILE +8 is not 0 after the event was carried out. An event has the same form in
COPY as in FILM: the time as it was read, the type as it stands in the event object then (+0x08), and the content, which
the event writes itself (0x18 in its table).

COPY has room as long as its position, rounded up to whole bytes, is at most 0x1fc00 bytes. When it has no room for a due
event, the frame is cut short right there:

- The event has been carried out. It is not copied, its +0x0a keeps its value and its function 0x08 is not called.
- FILM stands behind this event.
- Word 41 is one higher.
- The film's heap is ended (image 0xda18b0), once as in every frame. The result is 1.
- No further event is handled, there is no bookmark, nothing of 1.5.8 and of the part "Camera" of 1.5.9 happens, and image
  0x125c770 is not called.

#### 1.5.7 Bookmarks

A bookmark is made when NOCAMERA is 0 and NOW is more than 3000 ticks later than the last one (NOW - +0x6ac, 32-bit,
signed).

When all 25 places are used, 12 bookmarks are kept first and the others are given up:

| Place afterwards | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| holds what was in place | 0 | 2 | 4 | 6 | 8 | 10 | 13 | 14 | 15 | 16 | 17 | 18 |

"What was in place n" means before anything was moved. Each of the 11 bookmarks that change places is moved once, with
`u3x_bookmark_move`, straight to its new place; the one in place 0 is not touched. The places 12 to 24 are emptied before
the new bookmark is made: the fields that 1.3 names for it are 0, the memory of the place stays as it is.

The new bookmark goes to the first place that is not used: `u3x_bookmark_create(base, place, film time)`, once, with the
film time as it is after the events of the frame.

| Afterwards | Value |
|---|---|
| `own` +0x6a8 and FILE +0x1fc4 | the number of bookmarks with the new one |
| `own` +0x6ac | NOW |
| `own` +0x6b0 | the place of the new one |
| word 42 | one more than before |

When no bookmark is made, none of these fields changes.

#### 1.5.8 Requests

A request for a pause (`own` +0x1be not 0) is carried out and used up: PAUSE and NEXT are 1, +0x1be is 0.

After that at most one of these functions of `own` is called. "Waited" = +0x1c8 is not 0 and the film time is more than
750 ticks later than +0x1c4 (32-bit difference, signed). "Jump due" = +0x6b4 is above 0 and not later than the game time
(GAME +0x114).

| LEAVE | Waited | Jump due | Function in the table | Set before the call |
|---|---|---|---|---|
| not 0 | any | any | 0x1d8, leaves the film | |
| 0 | yes | any | 0x1c0, the waiting time is over | `own` +0x198 and +0x19c are 1.0 |
| 0 | no | yes | 0x1c8, jumps | |
| 0 | no | no | none | |

The byte +0x1c8 of `own` and the function 0x1c8 in its table have nothing to do with each other.

#### 1.5.9 Player, camera, HUD and keys

**Player.** Only while the film shows a player (`own` +0x1b0 not 0) and NOCAMERA is 0. "Good" = the record of the player
with the number +0x1b8 is not null, its +0xe1 is not 0 and its +0x5e4 is 0.

| Good | Keys work | Pressed | Call |
|---|---|---|---|
| yes | yes | down (with or without up) | `u3x_rp_cycle_player(base, own, -1, record)` |
| yes | yes | up, not down | `u3x_rp_cycle_player(base, own, 1, record)` |
| yes | yes | neither | none |
| yes | no | any | none |
| no | any | any | `u3x_rp_cycle_player(base, own, 1, record)` |

**Camera.** In every normal frame:

| NOCAMERA | Call | Image 0x17c5a34 | `own` +0x198 |
|---|---|---|---|
| 0 | `u3h_rp_cam_target(base, own)`, once | -1 when the call is made, afterwards what the call leaves there | what the call leaves there |
| not 0 | image 0x101b530 with the camera manager, the type image 0x1ae95e0, a u64 that is 0, and null, once | -1 | 1.0 |

**Keys.** They only do something while the keys work:

| Key | Also needed | What it does |
|---|---|---|
| back | | the HUD switch `own` +0x1bd changes between 0 and 1 |
| square | | the help switch `own` +0x1bc changes between 0 and 1 |
| enter | help not shown | sends 0x953b8f2a (go on) when PAUSE is 1, 0x43348860 (pause) when PAUSE is 0 |
| triangle | help not shown | sends the message for the next camera |

| MODE | NOFREE | Message of the triangle key |
|---|---|---|
| 0 | any | 0x887c7d6e (camera around a player) |
| 2 | 0 | 0x806c9824 (free camera) |
| 2 | not 0 | 0xff502160 (camera on a player) |
| any other | any | 0xff502160 |

The free camera does not stay where it is not allowed: in every normal and cut-short frame in which MODE is 1 and NOFREE
is not 0, 0xff502160 is sent, whether the keys work or not. This goes by MODE after the message of the triangle key.

**HUD** (image 0x1805fa8):

| Bits | Afterwards |
|---|---|
| 0x72800 | all set when `own` +0x1bd is 1, all clear when it is 0 |
| 0x80000 | set while the help is shown, else clear |
| all others | unchanged |

**Picture settings.** In the first frame in which the keys do not work, that is while `own` +0x1bf is 0,
`u3x_render_defaults(base)` is called once, and +0x1bf is 1 afterwards.

### 1.6 What has to come first

Everything that is not in this table is free.

| First | Later | Why |
|---|---|---|
| all messages | the rules for the player, the speed, the pause and the cameras | a message is carried out at once and can change PAUSE, NEXT, SPEED, MODE, `own` +0x1b0 and +0x1b8 and the film camera. The new values count in the same frame |
| the bookmark, the camera (1.5.9), the request for a pause | the function of `own` (1.5.8) | the order of effects is fixed; the functions of `own` only ask for what comes after this frame |
| the call of 0x1d8 at the end of the film (EXPORT not 0) | the function of `own` (1.5.8) | the first call of 0x1c0, 0x1c8 or 0x1d8 in a frame counts, later ones have no effect; both are still called |
| the events | the bookmark, the camera (1.5.9) | a bookmark holds the match and the position of FILM after the events; the camera goes to where the player is then |
| everything else | image 0x125c770, and after it the end of the film's heap, image 0xda18b0 | they finish the frame |
| file work, image 0x6a28c0, both calls | the rule for the end of the film, the first event | it loads the film |
| the film's heap begins, image 0xda1590 | the first event | events, bookmarks and requests create their objects in the film's heap |
| the HUD bits | `u3h_rp_cam_target` | it can add bits of its own |
| the message of the triangle key | the check for a free camera that is not allowed | the message changes MODE |
| messages, player, speed, pause, cameras, file work | the film's heap begins | what they create must not lie in the film's heap |
| messages, player, speed, pause, cameras | the first event | events change PAUSE, NEXT, SPEED, MODE and the players; that counts from the next frame on |
| the net game, image 0x7230f0 | everything that looks at NOCAMERA, NOFREE, a player record, the pad or the menu | it brings them up to date. Pad and menu count for the whole frame as they are after this call |
| the rule for the end of the film | the first event | it changes the film clock, and NOW goes by the film clock |
| the rule for the player | the cameras, image 0x1019550 | it can send the film camera away |
| `u3h_rp_cam_mode12` and `u3h_rp_render_vars` (these two in any order) | everything else | they go by MODE and by `own` +0x1bf as the last frame left them |

### 1.7 Examples

**The quiet frame.** All fields of 1.3 are 0, except: SPEED 1.0; film time 10000; GAME +0x20 = 0x42280000 and +0x114 =
5000; the film is 600 seconds long, starts at 4000 and has run for 20 seconds; the next event has the time 20000; HUD
0x00000005; `own` +0x1b0, +0x1bd and +0x1bf are 1, +0x1b8 is 3, 2 bookmarks, the last one at 10000; the handle +0x1a0
stands for a camera; all ten players are there and good. No menu, no key, cross is the enter key. Each example below is
this frame with the changes that it names. A message changes the fields that its meaning says (go on: PAUSE and NEXT 0,
SPEED 1.0; pause: PAUSE and NEXT 1; the three camera messages: MODE 2, 1 and 0).

The quiet frame itself makes these calls and no others (queries are not listed): `u3h_rp_render_vars`, net game, file work
twice, cameras, `u3x_ovr_scale` for both clocks with 1.0, `rp_rumble_off` for 2 and 0, the film's heap begins and ends,
`u3h_rp_cam_target` (image 0x17c5a34 is -1 then), image 0x125c770. Afterwards the speed record has 40, the HUD word is
0x00072805, word 40 is one higher, and the result is 1.

**Speed** (1.5.2):

| SPEED | NOCAMERA, NOFREE | Both time scales | SPEED afterwards | Speed record +0x90 |
|---|---|---|---|---|
| 1.0 | 0, 0 | 1.0 | 1.0 | 40 |
| 2.5 | 0, 0 | 2.5 | 2.5 | 70 |
| 0.25 | 0, 0 | 0.25 | 0.25 | 25 |
| 0x3eb33333 | 0, 0 | 0x3eb33333 | 0x3eb33333 | 26 |
| 8.0 | 1, 0 | 1.0 | 8.0 | 180 |
| 8.0 | 1, 1 | 1.0 | 8.0 | 180 |
| 8.0 | 0, 1 | 3.0 | 3.0 | 180 |
| 3.0 | 0, 1 | 3.0 | 3.0 | 80 |
| 0.5 | 1, 1 | 0.5 | 0.5 | 30 |

**Pause** (1.5.3). The pause counts are 1 (image 0x17b4af4) and 0 (image 0x17b4b34) before; TOLD is the same as PAUSE
before.

| Stopped by | PAUSE, NEXT before | +0x1b1 | R2 | PAUSE, NEXT, +0x1b1 afterwards | The game is told | Counts afterwards |
|---|---|---|---|---|---|---|
| - | 0, 0 | 0 | no | 0, 0, 0 | no | 1, 0 |
| - | 1, 1 | 0 | no | 1, 1, 0 | no | 1, 0 |
| - | 1, 1 | 0 | yes | 0, 1, 0 | 0 | 0, 0 |
| - | 1, 1 | 1 | no | 0, 1, 0 | 0 | 0, 0 |
| - | 0, 0 | 1 | yes | 0, 0, 1 | no | 1, 0 |
| menu | 0, 0 | 0 | no | 1, 1, 0 | 1 | 2, 1 |
| HOLD | 0, 0 | 1 | yes | 1, 1, 1 | 1 | 2, 1 |
| menu | 1, 1 | 0 | yes | 1, 1, 0 | no | 1, 0 |

With `own` +0x1be = 1: PAUSE and NEXT are 1 afterwards, +0x1be is 0, TOLD is still 0 and the game is not told.

**End of the film** (1.5.4; the next event has the time 200000 here):

| Seconds run | Length | Start | The film clock is set to |
|---|---|---|---|
| 600 | 600 | 4000 | not set |
| 601 | 600 | 4000 | 184000 |
| 1 | 0 | 4000 | 4000 |

**Events and the new film** (1.5.5, 1.5.6). The content of each event has 16 bits here, so an event is 56 bits long. A has
time 9000, type 5, content 0x1111; B time 10000, type 6, content 0x2222; C time 10001, type 7. Each event object has 1
at +0x0a if nothing else is said.

| FILM | Changes | Handled | FILM position | What else |
|---|---|---|---|---|
| A, B, C | | A, then B; both objects get their call 0x08 | 112 | |
| A, C | the object has 2 at +0x0a | A; the object has 1, no call 0x08 | 56 | |
| A, end | | A | 56 | PAUSE and NEXT 1, TOLD 0, image 0x6a3130 called once |
| A, end | EXPORT 1 | A | does not matter | `own` 0x1d8 once, PAUSE and NEXT stay 0 |
| A, end | EXPORT 1, LEAVE 1 | A | does not matter | `own` 0x1d8 twice: for the end and for the request |
| A, C | COPYFILE +8 = 1, COPY position 800; carrying A out changes the type in the object to 9 | A | 56 | COPY gets time 9000, type 9, content 0x1111; its position is 856 |
| A, C | COPYFILE +8 = 1, COPY position 1040384 (0x1fc00 bytes) | A | 56 | A is copied; COPY position 1040440 |
| A, B, C | COPYFILE +8 = 1, COPY position 1040385; `own` +0x1be = 1, LEAVE 1, last bookmark at 0 | A | 56 | cut short: A is carried out but not copied, its object has 1, no call 0x08; words 40 and 41 one higher; no bookmark, no `u3h_rp_cam_target`, no 0x1d8, no image 0x125c770; +0x1be stays 1; the film's heap ends once; result 1 |

**Bookmarks** (1.5.7):

| Last one at | Number before | Changes | New bookmark | Number, FILE +0x1fc4 | +0x6ac | +0x6b0 |
|---|---|---|---|---|---|---|
| 7000 | 2 | | none | 2, 2 | 7000 | unchanged |
| 6999 | 2 | | place 2, for 10000 | 3, 3 | 10000 | 2 |
| 6999 | 24 | | place 24, for 10000 | 25, 25 | 10000 | 24 |
| 6999 | 25 | | place 12, for 10000 | 13, 13 | 10000 | 12 |
| 6999 | 2 | NOCAMERA 1 | none | 2, 2 | 6999 | unchanged |
| 6999 | 2 | an event of this frame sets the film clock to 10500 | place 2, for 10500 | 3, 3 | 10000 | 2 |

In the row with 25: when place n held a bookmark with n x 100 at +0x18, the places 0 to 12 have 0, 200, 400, 600, 800,
1000, 1300, 1400, 1500, 1600, 1700, 1800, 10000 there afterwards, and the places 13 to 24 are empty.

**Requests** (1.5.8):

| LEAVE | +0x1c8 | +0x1c4 | +0x6b4 | Function of `own` |
|---|---|---|---|---|
| 1 | 1 | 9000 | 5000 | 0x1d8 |
| 0 | 1 | 9249 | 5000 | 0x1c0, with +0x198 and +0x19c = 0x3f800000 |
| 0 | 1 | 9250 | 5000 | 0x1c8 |
| 0 | 1 | 9250 | 0 | none |
| 0 | 0 | 9000 | 5000 | 0x1c8 |
| 0 | 0 | 9000 | 1 | 0x1c8 |
| 0 | 0 | 9000 | 5001 | none |
| 0 | 0 | 9000 | 0 | none |
| 0 | 0 | 9000 | -1 | none |

**Player** (1.5.9), number at `own` +0x1b8 afterwards:

| Changes | Number | Changes | Number |
|---|---|---|---|
| no key | 3 | player 3 has +0xe1 = 0 | 4 |
| up | 4 | player 3 has +0xe1 = 0; down | 4 |
| down | 2 | player 3 has +0x5e4 = 1; a menu | 4 |
| up and down | 2 | player 3 has +0xe1 = 0; `own` +0x1b0 = 0 | 3 |
| up; a menu | 3 | player 3 has +0xe1 = 0; up; NOCAMERA 1 | 3 |
| up; `own` +0x1bc = 1 | 4 | | |

**Camera** (1.5.9), image 0x17c5a34 being 6 before: with NOCAMERA 1 there is one call of image 0x101b530 and none of
`u3h_rp_cam_target`; afterwards image 0x17c5a34 is -1 and `own` +0x198 is 0x3f800000.

**Keys and HUD** (1.5.9):

| Pressed | Changes | +0x1bd, +0x1bc | HUD word | Message |
|---|---|---|---|---|
| circle | | 0, 0 | 0x00000005 | |
| cross | circle is the enter key | 0, 0 | 0x00000005 | |
| circle | +0x1bd = 0 | 1, 0 | 0x00072805 | |
| - | +0x1bd = 0, HUD word 0xffffffff | 0, 0 | 0xfff0d7ff | |
| square | | 1, 1 | 0x000f2805 | |
| square, cross | | 1, 1 | 0x000f2805 | |
| square, cross | +0x1bc = 1 | 1, 0 | 0x00072805 | 0x43348860 |
| cross | | 1, 0 | 0x00072805 | 0x43348860; the game is told of the pause in the same frame |
| cross | PAUSE, NEXT, TOLD 1; SPEED 8.0 | 1, 0 | 0x00072805 | 0x953b8f2a; the speed record has 40, PAUSE, NEXT and TOLD are 0 |
| triangle | MODE 0 | 1, 0 | 0x00072805 | 0x887c7d6e |
| triangle | MODE 2 | 1, 0 | 0x00072805 | 0x806c9824 |
| triangle | MODE 2, NOFREE 1 | 1, 0 | 0x00072805 | 0xff502160 |
| triangle | MODE 1 | 1, 0 | 0x00072805 | 0xff502160 |
| triangle | MODE 1, NOFREE 1 | 1, 0 | 0x00072805 | 0xff502160, once: MODE is 0 after it |
| - | MODE 1, NOFREE 1 | 1, 0 | 0x00072805 | 0xff502160 |
| - | MODE 1, NOFREE 1, a menu, +0x1bc = 1 | 1, 1 | 0x000f2805 | 0xff502160 |
| circle, cross, square, triangle | a menu | 1, 0 | 0x00072805 | |
| circle, cross, square, triangle | EXPORT 1, +0x1bc = 1 | 1, 1 | 0x00072805 | |

**Picture settings** (1.5.9), `own` +0x1bf before and a menu or not: 0 and a menu: `u3x_render_defaults` once, +0x1bf is 1
afterwards; 1 and a menu: no call; 0 and no menu: no call, +0x1bf stays 0.

**A frame with a screenshot**: `own` +0x1b2 = 1, MODE 2, all keys pressed, and `u3x_rp_screenshot_step` gives 5. The calls
are `u3h_rp_cam_mode12`, `u3h_rp_render_vars` and `u3x_rp_screenshot_step`; the result is 5; word 40 is one higher.

---

## 2. `u3x_rp_cycle_player`: the film goes on to another player

### 2.1 Purpose

A film can show the match as one of its players saw it. This function chooses the next player in one direction. Players
who are not there are passed over, so that the picture never stays with nobody.

### 2.2 Interface

`extern "C" U3X_FN void u3x_rp_cycle_player(uintptr_t base, uint8_t *own, int32_t dir, const uint8_t *cur);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image |
| `own` | the record of the film player |
| `dir` | 1 = towards higher numbers, -1 = towards lower ones |
| `cur` | the player record that is shown now; can be null. Only its address is of interest |

What it may call:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3x_rp_trk(uintptr_t base, uint32_t i);` | query: the record of player `i`, 0..9. It is null while no net game runs, which does not happen during a film; treat null as a player who is not there |
| `extern "C" int u3x_rp_trk_live(uint8_t *t);` | query: not 0 = the player of this record (not null) is there |
| `extern "C" uint8_t *u3x_rp_h(const uint8_t *handle);` | query: the object that a handle stands for, or null |
| the camera's own function | a camera object starts with the address of its function table. The function at byte 0x160 of the table, `void (uint8_t *camera, const uint32_t *zero, int32_t two)`, sends the camera away. `zero` points to a u32 of the caller that is 0, `two` is 2 |

### 2.3 Fields

| Place | Type | Meaning |
|---|---|---|
| `own` +0x1a0 | handle: u64 +0x1a0, u32 +0x1a8 | the film camera; both parts 0 = no camera |
| `own` +0x1b8 | s32 | number of the player who is shown, 0..9 |

### 2.4 Rules

The ten players form a ring: after 9 comes 0. Starting from the number at +0x1b8, the first player in the direction of
`dir` who is there is chosen. The player at +0x1b8 comes last, after all nine others.

| Chosen | +0x1b8 afterwards | Camera |
|---|---|---|
| a player whose record is not `cur` | his number | when the handle stands for a camera, it is sent away, once. Afterwards both parts of the handle are 0, also when it stood for no camera |
| the player whose record is `cur` | his number | nothing happens, the handle keeps its value |
| nobody is there | unchanged | nothing happens, the handle keeps its value |

No order has to be kept.

### 2.5 Examples

| +0x1b8 | `dir` | Players who are there | `cur` | +0x1b8 afterwards | Camera and handle |
|---|---|---|---|---|---|
| 3 | 1 | all | record 3 | 4 | sent away, handle 0 |
| 3 | 1 | all, but the handle stands for nothing | record 3 | 4 | no call, handle 0 |
| 3 | 1 | all | null | 4 | sent away, handle 0 |
| 3 | 1 | 3 | record 3 | 3 | no call, handle unchanged |
| 3 | 1 | 3 | null | 3 | sent away, handle 0 |
| 0 | -1 | all | record 0 | 9 | sent away, handle 0 |
| 2 | -1 | 7 | record 2 | 7 | sent away, handle 0 |
| 9 | 1 | 1, 5 | record 9 | 1 | sent away, handle 0 |
| 6 | -1 | nobody | record 6 | 6 | no call, handle unchanged |
| 3 | 1 | nobody | record 3 | 3 | no call, handle unchanged |

---

## 3. `u3x_time_sample`: this PC's net time is set to the match host's

### 3.1 Purpose

In an online match every PC goes by the time of the match host, the *net time* (ticks of 1/300 second). After it has
joined, a guest asks the host for that time again and again. An answer is a little old when it arrives, by about half of
the time that the question and the answer were under way together. This function takes one answer. When it has eight
good ones, it sets this PC's net time, and from then on everybody sees shots, doors and round times at the same moment.

### 3.2 Interface

`extern "C" U3X_FN void u3x_time_sample(uintptr_t base, int32_t t0, int32_t th);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image 0x..." below means `base + 0x...` |
| `t0` | this PC's net time at the moment it asked; the host sends it back unchanged |
| `th` | the host's net time at the moment it answered |

It is called in the game thread, once for every answer that arrives, also for answers that come after the work is done.

What it may call:

| Function | Meaning |
|---|---|
| `extern "C" int32_t u3x_net_clock(uintptr_t base);` | query: this PC's net clock, in ticks. It does not change during a call of this function |
| `extern "C" uint32_t *u3h_time_sync(int which);` | query: the memory of the time work. 0: a s32, the number of answers kept so far. 1: 128 bytes, 8-byte aligned, that belong to this function alone. Other values of `which` are other code's |
| `ext_eb()` (CONVENTIONS.h) | the helper's words; 108, 109 and 110 are written here |

### 3.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17c3578 | s32 | this PC's net time |
| image 0x17cb3f0 + i x 0x9c0, i = 0..9 | ten player records | the players of the match |
| player +0xe1 | u8 | not 0: the player has joined |
| player +0x5f0, +0x5f4 | u32 each | when the next two kinds of state message go to this player; 0 = as soon as possible |

| Kept between the calls | Who else looks at it |
|---|---|
| the number of answers | other code reads it (8 or more = the time is set) and puts it back to 0 when the time has to be set anew |
| the 128 bytes | nobody. Their layout is up to you. They are not cleared when the number goes back to 0: what an earlier round left there has no meaning |
| word 109, word 110 | the code that moves the net clock: when word 109 has changed since the last frame, it takes word 110 as the correction that was made |
| word 108 | shown in the log |

### 3.4 Rules

All sums and differences are 32-bit and wrap around. All divisions are signed and cut toward zero. For one answer, with
NOW = the net clock:

| Name | Value |
|---|---|
| trip | NOW - `t0`, taken as signed |
| half | trip / 2 |
| offset | `th` - NOW + half: how far this PC's clock is behind the host's |

| Answers kept before the call | trip | What the call does |
|---|---|---|
| 0..6 | 2 or more | the answer is kept: their number and word 108 are one higher |
| 7 | 2 or more | the answer is kept: their number is 8, word 108 is one higher, and the net time is set (below) |
| 0..7 | 1, 0 or negative | nothing that can be seen outside: the answer is dropped |
| 8 or more | any | nothing |

When the net time is set, the four best of the eight answers count: those with the smallest half. Of answers with the
same half the earlier one is better. (Trips of 4 and 5 ticks have the same half, 2.) With M = the sum of their four
offsets, divided by 4:

| Place | Afterwards |
|---|---|
| net time | NOW + M |
| word 110 | M |
| word 109 | one more than before |
| +0x5f0 and +0x5f4 of every player who has joined | 0 |
| +0x5f0 and +0x5f4 of the other player records | unchanged |

No order has to be kept: all this belongs to one thread, and none of the called functions looks at it.

### 3.5 Examples

**Single answers** (NOW, `t0`, `th` in ticks; the number of answers goes from the first to the last column):

| Kept before | NOW | `t0` | `th` | trip, half, offset | Kept afterwards | Word 108 |
|---|---|---|---|---|---|---|
| 0 | 1000 | 980 | 5000 | 20, 10, 4010 | 1 | one more |
| 3 | 1000 | 998 | 400 | 2, 1, -599 | 4 | one more |
| 3 | 1000 | 999 | 5000 | 1 | 3 | unchanged |
| 7 | 1000 | 1000 | 5000 | 0 | 7 | unchanged |
| 5 | 1000 | 1200 | 5000 | -200 | 5 | unchanged |
| 2 | -2147483640 | 2147483640 | 7 | 16, 8, -2147483641 | 3 | one more |
| 8 | 1000 | 980 | 5000 | not looked at | 8 | unchanged |

In all these rows the net time, words 109 and 110 and the players stay as they are.

**Eight answers in a row**, the number being 0 before the first:

| Answer | NOW | `t0` | `th` | half | offset | One of the best four |
|---|---|---|---|---|---|---|
| 1 | 1000 | 980 | 5000 | 10 | 4010 | |
| 2 | 1100 | 1096 | 5100 | 2 | 4002 | yes |
| 3 | 1200 | 1195 | 5203 | 2 | 4005 | yes |
| 4 | 1300 | 1297 | 5300 | 1 | 4001 | yes |
| 5 | 1400 | 1360 | 5400 | 20 | 4020 | |
| 6 | 1500 | 1494 | 5498 | 3 | 4001 | yes, the earliest of three with half 3 |
| 7 | 1600 | 1594 | 5610 | 3 | 4013 | |
| 8 | 1700 | 1693 | 5720 | 3 | 4023 | |

The sum is 16009, so M = 4002. Afterwards: net time 5702, word 110 = 4002, word 109 one more, word 108 eight more, the
number of answers 8. A player with +0xe1 = 1, +0x5f0 = 0x41200000 and +0x5f4 = 0x40a00000 has 0 and 0 there; a player
record with +0xe1 = 0 keeps both values.

**Rounding of a negative M.** Eight answers, all with NOW = 1000, `t0` = 996 (half 2) and these values of `th`: 996,
997, 997, 997, 2000, 2000, 2000, 2000. The four earliest count, their offsets are -2, -1, -1, -1, the sum is -5 and M is
-1 (not -2): net time 999, word 110 = 0xffffffff.
---

## 4. `snapshot_step` and `pose_commands`: the pose commands of a remote character

### 4.1 Purpose

The other PCs send the pose of every character several times a second. This PC keeps the last few received poses of a
character (its *snapshots*). To show the character, the game wants a list of animation commands. `snapshot_step` adds the
commands for one snapshot. Working out a snapshot from its bits costs time, so the finished pose can be stored in one of
two *stored poses* of the character and played from there when the same snapshot is needed again. `pose_commands` is for
a character that has no snapshots yet: it shows the character's standard animation, so that nobody stands with
stretched-out arms.

### 4.2 Interface

Both are C++ functions of the existing namespace `r2_G51::g51` (not `extern "C"`):

`U3X_FN void snapshot_step(uint8_t *visitor, uint8_t *generator, uint8_t *snap, uint8_t *other, uint32_t instance, int32_t depth, uint32_t group);`

`U3X_FN void pose_commands(uintptr_t base, uint8_t *visitor, uint8_t *generator, uint32_t first);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image |
| `visitor` | the record through which commands are written (4.3); not yours to look into, except for the error |
| `generator` | the character's record (4.3) |
| `snap` | the snapshot to show |
| `other` | the second snapshot that is of use now: the character is shown between the two. It is only needed for its time |
| `instance`, `first` | the number of the pose that the commands make; it is handed on |
| `depth` | a number that is handed on to `u3h_decode` |
| `group` | 0 or 1. The game wants the commands of a picture for two groups of its work, 0 and 1 |

Two callers use them: one for the two snapshots around the current time (it blends the poses afterwards), and one that
tries a single snapshot when the first way has failed. So a call must not count on a second call for `other`.

The namespace holds other code. Private names of the new code belong into a nested namespace of their own.

What they may call:

| Function (`extern "C"`) | Meaning |
|---|---|
| `void u3h_decode(void *visitor, uint8_t *snapshot, uint8_t *generator, int32_t instance, int32_t depth);` | works a snapshot out: adds the commands that make its pose as number `instance`. Can set the error. It does not look at the stored poses |
| `void u3h_v_ice(void *visitor, uint16_t type, uint32_t instance, uint64_t p1, uint64_t p2, uint64_t p3);` | adds one command for a finished pose. Type 0xc: play it as number `instance`. Type 0xe: store the pose with the number `instance` |
| `void u3h_v_pose(void *visitor, uint32_t frame, uint8_t *animation, uint32_t instance);` | adds one command: frame `frame` (a float pattern) of an animation as pose `instance` |
| `void u3h_v_bind(void *visitor, uint32_t instance);` | adds one command: the resting pose as pose `instance` |
| `void u3h_v_error(void *visitor, int code);` | sets the error, unless there is one already |
| `int u3x_float_equal(uint32_t a, uint32_t b);` | query: 1 when two float patterns are the same number (0.0 and -0.0 are; not-a-number never is) |
| `uint8_t *u3h_net_art_group(uintptr_t base, uint32_t row, uint32_t column);` | query: a group of animations, or null |
| `uint8_t *u3h_anim_by_sid(uint8_t *group, uint32_t id);` | query: the animation with this name id in a group (not null), or null |
| `int32_t u3h_skeleton(uint8_t *generator);` | query: the number of the character's skeleton |
| `uint64_t u3h_call_f32(uintptr_t fn, uint32_t f, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);` | calls the game function at the address `fn` with a float `f` (a pattern) and four more arguments. Here only for the function of 4.5 |
| `ec()` (of this namespace, gives a `uint32_t *`) | the helper's words; number 103 is counted here |

Queries are free in count and order. The other functions change something: call them exactly as the rules say.

### 4.3 Records

| Place | Type | Meaning |
|---|---|---|
| visitor +0x154 | s32 | the error: 0 = none. It is 0 when one of the two functions is called |
| snapshot +0x04 | u32 | its time, a float pattern |
| animation +0x40 | s32 | the number of the skeleton it is made for |
| generator +0x08 | 0x20 bytes | stored pose A |
| generator +0x28 | 0x20 bytes | stored pose B |
| generator +0x60, +0x2178 | u32 each | the standard animation: row and column of its group |
| generator +0x217c | u32 | the standard animation: name id |

A stored pose:

| Offset | Type | Meaning |
|---|---|---|
| +0x00, +0x08, +0x10 | u64 each | three addresses of its memory; never changed here |
| +0x18 | u8 | mark: 0 = it is complete and can be played; not 0 = it still has to be made |
| +0x1c | u32 | the time of the snapshot it is for, a float pattern |

"A stored pose is *for* a time" below means that `u3x_float_equal` gives 1 for its time and that time. "Play" and "store"
mean one `u3h_v_ice` call with type 0xc or 0xe, with `instance`, and with the stored pose's addresses in this order:
`p1` = the one at +0x08, `p2` = the one at +0x10, `p3` = the one at +0x00.

### 4.4 Rules of `snapshot_step`

The stored pose *of the snapshot* is the one that is for the time of `snap`; when both are, it is A. When there is none,
a stored pose is *free* when it is neither for the time of `snap` nor for the time of `other`, whatever its mark says;
when both are free, A is taken.

| Stored pose of the snapshot | Its mark | `u3h_decode` | Error after it | Result |
|---|---|---|---|---|
| there is one | 0 | is not called | - | it is played |
| there is one | not 0 | called once | 0 | the pose is stored in it. Afterwards its mark is 0 when `group` is 1, and as before when `group` is 0 |
| none, but one is free | any | called once | 0 | the pose is stored in the free one. Afterwards its time is the pattern at `snap` +4 and its mark is 1, for both groups |
| none, and none is free | any | called once | 0 | error 9; nothing is stored |
| none, or one with a mark that is not 0 | any | called once | not 0 | the error stays as it is; nothing is played or stored |

- `u3h_decode` gets `snap`, `generator`, `instance` and `depth`. Its commands come before the store command, because the
  game carries the commands out in the order in which they were added.
- Nothing else changes: not the other stored pose, not the addresses.
- When the error is not 0 at return, both callers throw the added commands away and put both stored poses back to what
  they were before. What the stored poses hold then does not matter. The number of the error does matter: it is logged,
  and one number is treated in a special way.
- When a stored pose is chosen, and when its mark and time are written, is free.

### 4.5 Rules of `pose_commands`

The standard animation is the one with the name id at generator +0x217c in the group of row +0x60 and column +0x2178.

An animation made for another skeleton can be converted by the game function at image 0xdc4240. It is reached with
`u3h_call_f32(base + 0xdc4240, 0, animation, skeleton, &joints, &valid)`: `f` 0 is frame 0.0, `skeleton` is the
character's skeleton number as an unsigned 32-bit number, `joints` and `valid` are two u64 of the caller that are 0
before the call. The answer is yes when the low byte of the result is not 0; the other bytes have no meaning. Then the two
u64 hold the addresses of the converted pose.

Exactly one command is added:

| Standard animation | Made for | Conversion | Command | Word 103 |
|---|---|---|---|---|
| there is none (no group, or not in it) | - | is not asked for | `u3h_v_bind` with `first` | unchanged |
| there is one | the character's skeleton | is not asked for | `u3h_v_pose` with frame 0, the animation and `first` | unchanged |
| there is one | another skeleton | asked for once, yes | `u3h_v_ice` with type 0xc, `first`, `joints`, 0, `valid` | one more |
| there is one | another skeleton | asked for once, no | `u3h_v_bind` with `first` | unchanged |

An error that the command sets is left to the caller; no second command follows. The generator is not changed.

### 4.6 Examples

**`snapshot_step`.** The time of `snap` is 10.0 (0x41200000), the time of `other` 11.0 (0x41300000), `instance` 5, `depth`
1. Stored pose A has the addresses a0, a8, a16 (at +0x00, +0x08, +0x10), stored pose B has b0, b8, b16. "10.0 / 1" is
time and mark.

| A before | B before | `group` | `u3h_decode` | Calls | A afterwards | B afterwards | Error |
|---|---|---|---|---|---|---|---|
| 10.0 / 0 | 11.0 / 0 | 0 | - | type 0xc, 5, a8, a16, a0 | 10.0 / 0 | 11.0 / 0 | 0 |
| 9.0 / 1 | 10.0 / 0 | 1 | - | type 0xc, 5, b8, b16, b0 | 9.0 / 1 | 10.0 / 0 | 0 |
| 10.0 / 1 | 11.0 / 0 | 0 | good | decode, type 0xe, 5, a8, a16, a0 | 10.0 / 1 | 11.0 / 0 | 0 |
| 10.0 / 1 | 11.0 / 0 | 1 | good | decode, type 0xe, 5, a8, a16, a0 | 10.0 / 0 | 11.0 / 0 | 0 |
| 8.0 / 0 | 9.0 / 0 | 0 | good | decode, type 0xe, 5, a8, a16, a0 | 10.0 / 1 | 9.0 / 0 | 0 |
| 8.0 / 0 | 9.0 / 0 | 1 | good | decode, type 0xe, 5, a8, a16, a0 | 10.0 / 1 | 9.0 / 0 | 0 |
| 11.0 / 0 | 9.0 / 1 | 0 | good | decode, type 0xe, 5, b8, b16, b0 | 11.0 / 0 | 10.0 / 1 | 0 |
| 10.0 / 1 | 10.0 / 0 | 0 | good | decode, type 0xe, 5, a8, a16, a0 | 10.0 / 1 | 10.0 / 0 | 0 |
| 11.0 / 0 | 11.0 / 0 | 0 | good | decode | does not matter | does not matter | 9 |
| 11.0 / 0 | 11.0 / 0 | 0 | sets 12 | decode | does not matter | does not matter | 12 |
| 8.0 / 0 | 9.0 / 0 | 0 | sets 4 | decode | does not matter | does not matter | 4 |

With the time 0.0 (pattern 0) for `snap` and a stored pose A with the pattern 0x80000000 (-0.0) and the mark 0, A is
played.

**`pose_commands`** with `first` = 3; the character's skeleton has the number 7. G is the group, N the animation.

| Group | Animation | Skeleton at N +0x40 | Conversion | Command | Word 103 |
|---|---|---|---|---|---|
| null | - | - | not asked for | bind 3 | unchanged |
| G | null | - | not asked for | bind 3 | unchanged |
| G | N | 7 | not asked for | pose: frame 0, N, 3 | unchanged |
| G | N | 8 | result 0x101, `joints` = 0x1000, `valid` = 0x2000 | type 0xc, 3, 0x1000, 0, 0x2000 | one more |
| G | N | 8 | result 0x100 | bind 3 | unchanged |
| G | N | 8 | result 0 | bind 3 | unchanged |

## 5. Details

- The film clock, the game's clocks and the record that wants the speed are there as long as a film runs (1.3): no check
  is needed. Every film ends with the time 0.
- The functions 0x1c0, 0x1c8 and 0x1d8 of `own` close nothing while they are called: each only asks for what comes after
  this frame, and the first of these calls in a frame counts. So at the end of FILM with EXPORT not 0 the call of 0x1d8
  comes before the function of `own` from 1.5.8, and a finished video is left even when the waiting time is over or a jump
  is due in the same frame. 1.5.8 is still carried out in full after it. That call of 0x1d8 may come before or after the
  bookmark, the camera and the request for a pause.

  | FILM at its end | Functions of `own`, in this order |
  |---|---|
  | EXPORT 1 | 0x1d8 |
  | EXPORT 1, +0x1c8 = 1, +0x1c4 = 9000 | 0x1d8, 0x1c0 (+0x198 and +0x19c are 1.0) |
  | EXPORT 1, +0x6b4 = 5000 | 0x1d8, 0x1c8 |
  | EXPORT 1, LEAVE 1 | 0x1d8, 0x1d8 |

- NOCAMERA, NOFREE and EXPORT count as they are when their rule is carried out: before the events for the player, the
  speed and the keys, after them for the bookmark, the camera and the end of FILM. Whether keys work can be worked out
  once, after the net game's work.
- `other` of a single snapshot (chapter 4) is never null: both callers hand over two neighbouring snapshots, also when only
  one of them is shown.
- The film time in "waited" is the time after the events of the frame, not NOW.
