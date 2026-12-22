# S14. Message queue, the guest profile, the late-join entry, the lobby line-up

The code: `../reimpl2/S14/part.cpp` (four blocks in `u3x_fixes.cpp`), written from this text only. The four functions
have nothing to do with each other. Each chapter
stands alone: it can be taken out and used without the others.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_queue_post` | messages that reach the PC outside the game's own connections (a friend who wants to join, for example) work like all others |
| 2 | `split_entry::u3x_guest_profile` | the second player on one PC plays with player 1's ranks and loadout |
| 3 | `u3x_jip_enter` | a player who joins a match that already runs gets into it |
| 4 | `lobby_lineup::update` | the team mates in the lobby line-up move into their pose instead of standing frozen |

Rules are outcomes. Any code with these outcomes is right, whatever its shape. Reading memory and calling a function
marked "query" may happen as often as you like and in any order. Where an order matters, the chapter says so and why;
everything else is free.

---

## 1. `u3x_queue_post`: a received message goes into the game's message queue

### 1.1 Purpose

The PCs of a party or a match send each other small messages, such as a request to join. Most of them come by the
game's own connections, and the game puts those into its message queue itself. Others reach the helper in a different
way. This function puts such a message into the same queue, so that the game treats it like any other.

### 1.2 Interface

`extern "C" U3X_FN int32_t u3x_queue_post(uintptr_t base, const uint8_t *id, uint32_t type, const void *data, uint32_t length);`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image 0x..." below means `base + 0x...` |
| `id` | the sender's id, 0x24 bytes |
| `type` | the message type; every value is allowed |
| `data` | the message's bytes. They belong to the caller, who may use the memory for something else after the call. May be null when `length` is 0 |
| `length` | how many bytes |

Result: 0 = the message is queued, -1 = it is refused.

It runs in the game thread, like everything that uses this queue.

What it may call:

| Function | Meaning |
|---|---|
| the game's allocator, image 0xd9eae0: `uint8_t *(uint64_t size, uint32_t *heap, uint64_t alignment)` | a new block of one of the game's heaps, or null when that heap has no room. `heap` points to four u32, 16-byte aligned: the heap's id and three zeros. They are read during the call only |
| `extern "C" void u3x_a0_msg(uint32_t dir, uint32_t via, uint32_t type, const void *who, const void *d, uint32_t n);` | the helper's message log (existing code). `dir` 0 = received; `via` 0 = not by a game connection; `who` = the sender's id; `d`, `n` = the bytes and their number. It reads what it is given during the call and does not look at the queue |
| `ext_ea()` (CONVENTIONS.h) | the helper's diagnostic words. Word 97 counts the messages that this function has queued |

### 1.3 The queue

| Place | Type | Meaning |
|---|---|---|
| image 0x1b6d3c0 | u32 | number of messages in the queue, always 0..64 |
| image 0x1b6d3d0 | 64 entries of 0x40 bytes | the messages, the oldest in entry 0. Entries from the number on are not part of the queue |

One entry, and what it holds for a message of this function:

| Offset | Size | Field | Value |
|---|---|---|---|
| +0x00 | 0x24 bytes | sender's id | the 0x24 bytes at `id` |
| +0x24 | u32 | the connection the message came by | 0 (none) |
| +0x28 | u32 | message type | `type` |
| +0x2c | 4 bytes | not used | does not matter |
| +0x30 | u64 | address of the message's bytes | the block with the copy; null when `length` is 0 |
| +0x38 | u32 | number of bytes | `length` |
| +0x3c | 4 bytes | not used | does not matter |

Two facts explain the values:

- The game frees the bytes itself after it has handled the message. They must therefore lie in a block of the heap with
  the id 0x14, 8-byte aligned.
- The game does not clean an entry whose message is gone. The entry for a new message may still hold an old message's
  connection, address and number of bytes.

### 1.4 Rules

| Messages in the queue | `length` | The allocator | Result |
|---|---|---|---|
| 64 | any | is not asked | -1 |
| 0..63 | 508 or more (up to 0xffffffff) | is not asked | -1 |
| 0..63 | 1..507 | is asked once and returns null | -1 |
| 0..63 | 1..507 | is asked once and returns a block | 0 |
| 0..63 | 0 | is not asked | 0 |

The allocator is asked for `length` bytes with the heap id 0x14 and the alignment 8.

| Result | Number of messages | Entries | Message log | Word 97 |
|---|---|---|---|---|
| 0 | one more | the new message is the last one, complete as in 1.3; the older ones are untouched | one call: received, not by a game connection, `type`, the sender's id, the message's bytes, `length` | one more |
| -1 | unchanged | the messages in the queue are untouched | no call | unchanged |

- After a refusal the bytes of the entry behind the last message do not matter: it is not part of the queue.
- The message log may get the caller's bytes or the copy; for `length` 0 its byte pointer may be anything, null too.
- No order has to be kept, and reads are free in count: the queue belongs to one thread, and neither called function
  looks at it.

### 1.5 Examples

| Messages before | `length`, `data` | Allocator returns | Result | Messages after | Log calls |
|---|---|---|---|---|---|
| 0 | 0, null | not asked | 0 | 1 | 1 |
| 5 | 16, 16 bytes | a block | 0 | 6 | 1 |
| 63 | 507, 507 bytes | a block | 0 | 64 | 1 |
| 63 | 508, 508 bytes | not asked | -1 | 63 | 0 |
| 3 | 0xffffffff, any | not asked | -1 | 3 | 0 |
| 3 | 8, 8 bytes | null | -1 | 3 | 0 |
| 64 | 0, null | not asked | -1 | 64 | 0 |
| 64 | 8, 8 bytes | not asked | -1 | 64 | 0 |

The second row in detail, with the type 0x10b, a block at address B, and an entry 5 that still holds connection 7,
address 0x1234 and 32 bytes from an old message:

| Address | After the call |
|---|---|
| image 0x1b6d3c0 | 6 |
| image 0x1b6d510 .. 0x1b6d533 | the sender's id |
| image 0x1b6d534 | 0 |
| image 0x1b6d538 | 0x10b |
| image 0x1b6d540 | B |
| image 0x1b6d548 | 16 |
| B .. B + 15 | the 16 bytes |
| word 97 | one more than before |

The first row in detail, when entry 0 holds the same old values: connection 0, address null, 0 bytes.

### 1.6 Building

- There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist. The compiler can still put calls to
  them in, for copied or zero-filled blocks above all. The finished object file may want only the functions named in 1.2
  and `u3h_ext`; look at its list of undefined symbols.
- Constant data goes into `U3X_RO` arrays only. An array with starting values inside a function can become a constant in
  a section of its own; look at the object file's sections as well.

---

## 2. `split_entry::u3x_guest_profile`: the second player on this PC gets or gives back a profile

### 2.1 Purpose

Two people can play on one PC in split screen. The second one has no account of their own. They play as a guest of
player 1: with player 1's ranks, loadout and unlocks as they are at that moment. Nothing the guest reaches is ever
saved. This function sets the second profile up when the second player comes in and clears it when they leave. In both
cases the other PCs of the party learn about it through the machine's member data.

### 2.2 Interface

`namespace split_entry { U3X_FN void u3x_guest_profile(uintptr_t base, bool in); }`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image 0x..." below means `base + 0x...` |
| `in` | true: the second player comes in; false: they leave |

- It is a C++ function of that namespace (not `extern "C"`). It is called when the lobby row switches the second player
  on or off, and with `in` = true when the network starts while split screen is already on.
- The namespace holds other code of the project. Private names of the new code belong into a nested namespace of their
  own.

What it may call (the game's functions by address):

| Function | Meaning |
|---|---|
| member data, image 0x74c980: `void ()` | builds what the other PCs are told about this one (the guest's id and levels are part of it) and hands it to the party and to the match session |
| publish switch, image 0x77ee70: `void (uint8_t *profile, int32_t user, int32_t off)` | `off` 1: the game never saves or publishes this profile. `user` must be the profile's own user index: the game stops with an error on any other number |
| loadout check, image 0x77fb80: `void (uint8_t *profile)` | replaces loadout items that the player has not unlocked. Looks at the load state and the multiplayer record; can change both |
| profile reset, image 0x780cc0: `void (uint8_t *profile, int32_t zero)` | puts all records of the profile back to their defaults and its load state to 0. The user index and the publish mark stay |
| unlock update, image 0x7bd0b0: `void (void *unlocks, int32_t user)` | works out what user `user` has unlocked, from the load state and the multiplayer record of that user's profile; can change both. `unlocks` = image 0x17f3068 |
| `extern "C" int u3h_mp_natives_ok(uintptr_t base);` | query: non-zero = this is the game version whose functions the helper knows |
| `extern "C" void u3h_boot_line(uintptr_t base, const char *line);` | writes one line into the log |

### 2.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17dd610 | pointer | player 1's profile; null as long as the game has none. The second profile lies right behind it, 0x7b00 bytes further |
| image 0x17f2f98 | text | the second player's name, NUL-terminated, at most 16 characters |
| profile +0x248 | 0x2828 bytes | the multiplayer record: ranks, loadout, statistics |
| profile +0x1850 | u32 | part of that record: 1 = the first online connection is done |
| profile +0x7ae8 | u32 | load state; 3 = loaded |
| profile +0x7afc | u8 | the profile's user index |

### 2.4 Rules

Nothing happens at all (no call into the game, no change, no line) when there is no profile yet or
`u3h_mp_natives_ok` returns 0. Reads and queries are free in count and order. In every other case:

| Call into the game, once at most | The second player comes in | The second player leaves |
|---|---|---|
| loadout check | yes | no |
| member data | yes | yes |
| profile reset, second argument 0 | yes | yes |
| publish switch | yes: the profile's own user index, `off` = 1 | no: the mark stays as it is |
| unlock update | yes: the profile's own user index | no |

| At the end | The second player comes in | The second player leaves |
|---|---|---|
| the second profile's load state | 3, unless one of the game's functions has put it back | as the reset leaves it |
| its multiplayer record | the same bytes as player 1's, except that +0x1850 is 1, and except for what the game's functions change in it | as the reset leaves it |
| the rest of it | as the game's functions leave it | as the game's functions leave it |
| player 1's profile | unchanged | unchanged |
| log | the line "in" | the line "out" |

| Line | Text |
|---|---|
| out | `Uncharted 3: splitscreen: player 2 out, profile 1 reset` |
| in | `Uncharted 3: splitscreen: player 2 in as <name>, profile 1 = player 1's record (not saved), loaded <n>` |

`<name>` is the second player's name. `<n>` is 1 when the second profile's load state is 3 at the very end, after all
calls into the game, and otherwise 0: the game's functions can find the record bad and mark it as not loaded.

What has to come before what:

| Earlier | Later | Reason |
|---|---|---|
| everything else that is done to the second profile | member data | it is built from the finished profile |
| loadout check | unlock update | it works from the record, and the check can change the record |
| record, +0x1850 and load state are in place | loadout check | it judges exactly these |
| profile reset | record, +0x1850 and load state are set | the reset would wipe them |

Every other order is free. The publish switch, for example, may come anywhere before the member data.

### 2.5 Examples

Player 1's record is called A here, the defaults after a reset D. The second profile's user index is 1. The game's
functions change nothing beyond what 2.2 says, unless the row says otherwise. "All five" means: each of the five game
functions once, the publish switch with the numbers 1 and 1, the unlock update with the number 1.

| `in` | Situation | Calls into the game | Second profile afterwards | Line |
|---|---|---|---|---|
| true | name `GUEST` | all five | record A with +0x1850 = 1, load state 3 | `Uncharted 3: splitscreen: player 2 in as GUEST, profile 1 = player 1's record (not saved), loaded 1` |
| true | +0x1850 is 0 in A | all five | record A with +0x1850 = 1, load state 3 | the same |
| true | the loadout check finds the record bad and sets the load state to 2 | all five | load state 2 | ends with `loaded 0` |
| true | the member data call sets the load state to 2 | all five | load state 2 | ends with `loaded 0` |
| true | the name is empty | all five | record A with +0x1850 = 1, load state 3 | `Uncharted 3: splitscreen: player 2 in as , profile 1 = player 1's record (not saved), loaded 1` |
| false | record and load state from an earlier "in" | profile reset and member data, once each (order: 2.4) | record D, load state 0 | `Uncharted 3: splitscreen: player 2 out, profile 1 reset` |
| true or false | image 0x17dd610 is null | none | - | none |
| true or false | `u3h_mp_natives_ok` returns 0 | none | unchanged | none |

With the user index 3 in the second profile the publish switch gets 3 and 1, and the unlock update gets 3.

### 2.6 Building

- There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist. The compiler can still put calls to
  them in, for a copied block above all; the 0x2828 bytes of the record are such a block. The finished object file may
  want only the functions named in 2.2; look at its list of undefined symbols.
- Texts are `U3X_RO` arrays. Both lines fit into one `Line` (190 characters).

---

## 3. `u3x_jip_enter`: the game goes into its late-join flow

### 3.1 Purpose

A player joins friends whose match already runs ("join in progress"). When everything needed for it has arrived, this
function is called once. It starts the game's own late-join flow: the match level begins to load, the player sees the
late-join page with a countdown of 15 seconds, and after that the game lets them into the match. The page also waits for
the level, so a slow load is never cut short. The 15 seconds are this project's choice.

### 3.2 Interface

`extern "C" U3X_FN void u3x_jip_enter(uintptr_t base);`

`base` is the load address of the game image; "image 0x..." below means `base + 0x...`. The function runs in the game
thread. Its callers have already chosen the match's map and mode.

What it may call:

| Function | Meaning |
|---|---|
| show page, image 0x651940: `void (void *menu, uint32_t page, int32_t zero, int32_t zero)` | opens a menu page. `menu` = image 0x17bd080; the late-join page is 0x69e10dad. Code of the menu runs inside this call |
| match set-up, image 0x72b570: `void (void *manager, int32_t, int32_t, int32_t, int32_t, int32_t)` | prepares the chosen match and starts to load its level. `manager` = image 0x17cb060; the five numbers for a late join are 1, 1, 0, 0, 0 |
| client set-up, image 0x74ba60: `void ()` | prepares this PC to receive a running match and sets the late-join status accordingly |
| `extern "C" void u3h_jip_started(void);` | tells the helper's own late-join watch that the flow has begun. It only notes this for later frames |
| `extern "C" void u3h_fj_note(const char *a, const uint8_t *id, const char *b, int32_t v);` | writes the log line `U3MP online: <a><id><b><v>`; `id` and `b` are left out when they are null; `v` is a decimal number, left out when negative |

### 3.3 Fields

Clock times are in ticks, 300 a second.

| Image offset | Type | Meaning | On return |
|---|---|---|---|
| 0x17b4ba4 | u32 | the game clock ("now"); it stands still during the call | - |
| 0x17d5c84 | s32 | time at which the countdown is over | now + 4500, as a 32-bit sum |
| 0x17d6060 | u32 | step of the network flow | 4 |
| 0x17d7758 | u8 | "start to load now" of the match session | 0 |
| 0x1b68810 | u32 | network state | 0x31 (late join) |
| 0x1b68814 | u32 | time at which the network state began | now |
| 0x1b69530 | s32 | late-join status | as the client set-up leaves it |

The table counts for the moment of return. The three functions of the game are not known to write the five fields that
get a new value here.

### 3.4 Rules

Every call of `u3x_jip_enter` does all of this, whatever the fields held before. Reads are free in count and order.

| What | How often | With |
|---|---|---|
| late-join page opened | once | menu, 0x69e10dad, 0, 0 |
| match set-up | once | manager, 1, 1, 0, 0, 0 |
| client set-up | once | - |
| the five fields | - | the values of 3.3 |
| `u3h_jip_started` | once | - |
| `u3h_fj_note` | once | `a` = `join in progress: late join started (0x31), status ` (with the blank at the end), `id` and `b` null, `v` = the late-join status |

The status for the log is the one after the client set-up has run: the line is there to show what that call has made of
it. In the log it reads `U3MP online: join in progress: late join started (0x31), status <status>`.

Game code that runs inside the match set-up and inside the page call looks at some of these things. So the two calls must
find them like this:

| What | When the late-join page is opened | When the match set-up is called | Reason |
|---|---|---|---|
| time at which the countdown is over | the new value | does not matter | the page shows the seconds that are left |
| step of the network flow | the new value | the new value | the match set-up looks up the map of the chosen match only when the step is above 0 |
| network state | still the value from before | still the value from before | both calls are made out of the old state |
| late-join status | as the client set-up has left it | as the client set-up has left it | the match set-up may look at it |
| "start to load now" (u8 at image 0x17d7758) | 0, or what the match set-up itself has made of it | 0, whatever it was before | the match set-up and the page look at it. It is not cleared a second time after them |
| the match | prepared: the match set-up has returned | - | the page is about this match |

Every other order is free.

### 3.5 Examples

| Clock | Network state, step, "load now" before | Status before | Status set by the client set-up | On return: state, since, step, "load now", end of countdown | Log line ends with |
|---|---|---|---|---|---|
| 1000 | 0x12, 0, 1 | 0 | 6 | 0x31, 1000, 4, 0, 5500 | `status 6` |
| 0 | 0x12, 4, 0 | 6 | 6 | 0x31, 0, 4, 0, 4500 | `status 6` |
| 123456 | 0x31, 2, 1 | 3 | 5 | 0x31, 123456, 4, 0, 127956 | `status 5` |
| 0xfffffff0 | 0x12, 0, 0 | 0 | 6 | 0x31, 0xfffffff0, 4, 0, 0x1184 (4484) | `status 6` |

In the first row the match set-up finds step 4, network state 0x12 and status 6. The page call finds the same and 5500 as
the end of the countdown.

### 3.6 Building

There is no C library, and constant data goes into `U3X_RO` arrays only: the text for the log line is such an array. The
finished object file may want only the functions named in 3.2.

---

## 4. `lobby_lineup::update`: idle pose and hands of the lobby line-up

### 4.1 Purpose

After the map vote the lobby shows the team mates in a line beside the player's own character, in up to four places
("slots"). Each of them comes in with an entrance animation. This function runs once per frame for each of them. When a
character's entrance time is over it asks the game to go on into the character's idle pose, and it gives the hands the
animation that belongs to the pose. Without it the team mates would stand still in the last picture of their entrance,
with hands that do not fit.

### 4.2 Interface

`namespace lobby_lineup { LU_FN void update(uintptr_t base, uint8_t *ch, uint32_t k); }`

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image 0x..." below means `base + 0x...` |
| `ch` | the character: never null, 16-byte aligned |
| `k` | its slot, 0..3 |

These parts exist already and stay as they are. The new code uses them and must not define them again; only a test build
of the new code alone needs a copy of them, in a separate file:

```cpp
#define LU_FN [[gnu::section(".text.d"), gnu::noinline, clang::minsize]]   // functions of this part of the helper
#define LU_RO [[gnu::section(".rodata.d")]]                                // its constant data (texts)
namespace lobby_lineup {
struct State { uint32_t id[4]; uint8_t running[4]; uint8_t logged[4]; uint32_t lines; };
U3X_BSS State st;
U3X_BSS volatile uint32_t lu_d[4];
}
```

The namespace also holds the names `SCENE`, `SLOT_HANDLES`, `SLOTS`, `C_CLASS`, `C_ID`, `C_MENU`, `CLASS_NET_CHARACTER`,
`MENU_FLAG` and `live`. Private names of the new code belong into a nested namespace of their own.

The caller (existing) goes through the four slots once per frame. It calls `update` for a slot only while a living
multiplayer character of the lobby stands in it. When a different character stands there than in the frame before, it
first sets `st.running[k]` and `st.logged[k]` to 0. It also looks after `st.id`, `lu_d[0]` and `lu_d[3]`; `update` does
not touch those.

| Memory of `update` | Meaning |
|---|---|
| `st.running[k]` | 1 = an earlier frame has found this character's timer set; 0 = not yet |
| `st.logged[k]` | log lines written about this character: 0 none, 1 the "seen" line, 2 the "idle" line, 3 both |
| `st.lines` | log lines of this function since the game was started |
| `lu_d[1]` | how many idle requests have queued something |
| `lu_d[2]` | how many hands animations have been started |

What it may call:

| Function | Meaning |
|---|---|
| `extern "C" void u3h_boot_line(uintptr_t base, const char *line);` | writes one line into the log |
| play, image 0xfc6590: `uint64_t (void *hands, uint32_t animation, const void *request)` | starts an animation on the hands layer, where it becomes the newest one. It can also set a fade of the layer. The result has no use here. `request`: 4.5 |
| idle request, image 0xfcd4d0: `uint64_t (void *base_layer, uint32_t state, const void *placement, uint64_t zero)` | asks the base layer to go to the state `state`. The low 32 bits of the result are 0xffffff when the game has queued nothing (no way leads into that state, for example); any other value means queued. The character's current state does not change during the call. The game copies the 0x60 bytes at `placement`, which must be 16-byte aligned, and does not change them |

### 4.3 Fields

Character:

| Offset | Type | Meaning |
|---|---|---|
| +0xb0 | 0x60 bytes | its placement (16-byte aligned) |
| +0x138 | pointer | its animation control, or null |
| +0x288c | s32 | timer: the clock time at which the entrance is over. 0 = not set |
| +0x2d04 | u32 | name id of the entrance state |
| +0x2d08 | u32 | name id of the idle state; 0 = none |

Clock: image 0x1b24b98 holds a pointer to an object, or null. The s32 at +0x114 of the object is "now".

Animation control and its list of layers:

| Record | Offset | Type | Meaning |
|---|---|---|---|
| animation control | +0x20 | u32 | number of entries in the list |
| animation control | +0x28 | pointer | the list, or null; 0x20 bytes per entry |
| entry | +0x00 | u32 | name id of the layer |
| entry | +0x08 | pointer | the layer, or null |
| entry | +0x14 | u8 | not 0 = the entry is in use |

Two layers matter. Of several entries in use with the same name id the first one counts. A character without such an
entry, or with a null pointer in it, does not have the layer.

| Layer | Name id | Condition |
|---|---|---|
| base layer | 0x7339d08c | none |
| hands layer | 0x2dcf3713 | its type (+0x08) must be 1; with any other type the character counts as having no hands layer |

| Record | Offset | Type | Meaning |
|---|---|---|---|
| base layer | +0x5e8 | pointer | list of pointers to states, the current one first; or null |
| base layer | +0x5fc | u32 | number of states in that list |
| state | +0x88 | u32 | its name id |
| hands layer | +0x08 | u32 | type; 1 = a layer that plays single animations |
| hands layer | +0x20 | float bits | strength now: 0 = the layer does not show, 1.0 = it shows fully |
| hands layer | +0x24 | float bits | fade: strength at the end |
| hands layer | +0x28 | float bits | fade: seconds left |
| hands layer | +0x2c | float bits | fade: length in seconds |
| hands layer | +0x30 | float bits | fade: strength at the start |
| hands layer | +0x34 | u32 | fade: kind of curve |
| hands layer | +0x38 | u8 | not 0 = the strength is locked |
| hands layer | +0x48 | pointer | the newest animation, or null |
| hands layer | +0x84 | u32 | number of animations on the layer |
| animation | +0x68 | u32 | its name id |

The **current state** is the name id of the first state in the base layer's list. It is 0 when there is none: no base
layer, no list, a number of 0, or a null pointer as the first element.

### 4.4 The outcome of one frame

A character without an animation control gets nothing in this frame: no call, no line, no change anywhere. For all others
the frame has four results: hands animation, idle request, log lines, strength of the hands. Each has its own table; the
rows of a table exclude each other. Reads are free in count and order.

**Hands animation.** The pose decides:

| Current state | Its name | Hands animation | Its name |
|---|---|---|---|
| 0xa543fb96 | front-end-idle-low | 0x0019a47e | loadout-idle-low-nw--hands |
| 0x78a1fd9b | front-end-idle-low2 | 0x8247a76d | loadout-idle-low-nw-02--hands |
| 0x19703b91 | front-end-idle3 | 0x96d39916 | loadout-idle-nw-02--hands |
| 0x1db12626 | front-end-idle2 | 0x96d39916 | loadout-idle-nw-02--hands |
| any other, also 0 | - | none | - |

| Hands layer | Hands animation of the pose | Newest animation on the layer | Result |
|---|---|---|---|
| there | one | a different one, or none (the number is 0 or the pointer is null) | one play call with this animation and the request of 4.5; `lu_d[2]` goes up by 1 |
| there | one | the same one | no play call |
| there | none | any | no play call |
| not there | any | - | no play call |

**Idle request.** Comparisons are signed.

| `st.running[k]` before the frame | Timer | Result |
|---|---|---|
| 1 | above 0 and not later than now | one idle request, provided that the character has a base layer and an idle state and that there is a clock |
| 1 | later than now | no request |
| 1 | 0 or less | no request |
| 0 | above 0 | no request in this frame, even when the time is over; `st.running[k]` becomes 1 |
| 0 | 0 or less | no request; `st.running[k]` stays 0 |

The request goes to the base layer, with the idle state's name id, the character's 0x60 bytes of placement and 0.
`lu_d[1]` goes up by 1 when the low 32 bits of the result are not 0xffffff. The request is made again in every frame in
which the first row holds, whatever the current state is and whatever came of the earlier requests.

**Log lines.** Every character gets each of the two lines once at most.

| Line | Written in the first frame in which | Text |
|---|---|---|
| "seen" | `update` runs for this character | `U3MP line-up: slot <k> character, entrance <entrance state>, idle <idle state>` |
| "idle" | the current state is the idle state, and this is not 0 | `U3MP line-up: slot <k> character is in its idle <idle state>` |

`<k>` is a decimal number, a state is written as `0x` and eight lower-case hex digits. Each line adds 1 to `st.lines`.
At 64 lines it is over: nothing more is written, and `st.logged` no longer matters. When one frame writes both, "seen"
comes first: the log is output, and it introduces a character before it says what the character does.

**Strength of the hands.** It has nothing to do with whether the pose has a hands animation. The values are compared as
bit patterns.

| Hands layer | Locked | Fade fields | Result |
|---|---|---|---|
| there | no | +0x24 is 0x3f800000 and +0x2c is 0x3dcccccd | no change: the fade is on its way or done |
| there | no | anything else | a new fade: the five values below, in any order |
| there | yes | any | no change |
| not there | - | - | no change |

| Field of the hands layer | Value for a new fade |
|---|---|
| +0x34 | 1 |
| +0x30 | the value of +0x20 |
| +0x2c | 0x3dcccccd (0.1) |
| +0x28 | 0x3dcccccd (0.1) |
| +0x24 | 0x3f800000 (1.0) |

+0x20 stays as it is: the game moves it itself.

**Order.** Lock and fade fields are judged as the play call leaves them. That call sets a fade to 1.0 in 0.1 seconds of
its own, with the curve 2 in +0x34, and this fade must stay. Apart from this and from the two log lines no order can be
seen. In particular the current state may be read before or after the idle request, because the request does not change
it during the call.

### 4.5 The play request

0x90 bytes, 16-byte aligned; the game copies them during the call. Nine u32 have a value, all other bytes are 0. The
order in which they are filled in does not matter.

| Value | At | Meaning |
|---|---|---|
| 0x7fcccccc | +0x20 and +0x24 | "not given" |
| 0x3f800000 (1.0) | +0x0c, +0x5c and +0x7c | - |
| 0x3e99999a (0.3) | +0x84 | - |
| 0x3dcccccd (0.1) | +0x08 | seconds to blend in |
| 2 | +0x88 | - |
| 2 | +0x00 | how the animation is played |

The 0 at +0x04 makes the animation start at its beginning.

### 4.6 Examples

**One character over six frames.** Slot 1, entrance state 0x5a5a0001, idle state 0xa543fb96, timer 900. Before frame 1
`st` and `lu_d` are 0. The hands layer is fresh: strength 0, +0x24 = 0, +0x2c = 1.0, not locked, no animation. The play
call puts the animation on the layer.

| Frame | Now | Current state | Idle request (result) | Hands | Log line | Afterwards |
|---|---|---|---|---|---|---|
| 1 | 890 | 0x5a5a0001 | none | new fade (4.4) from strength 0 | `U3MP line-up: slot 1 character, entrance 0x5a5a0001, idle 0xa543fb96` | `st.running[1]` 1, `st.logged[1]` 1, `st.lines` 1 |
| 2 | 895 | 0x5a5a0001 | none: the timer is later | - | none | the same |
| 3 | 900 | 0x5a5a0001 | 0xa543fb96 (0x11) | - | none | `lu_d[1]` 1 |
| 4 | 905 | 0x5a5a0001 | 0xa543fb96 (0xffffff) | - | none | the same |
| 5 | 910 | 0xa543fb96 | 0xa543fb96 (0xffffff) | play 0x0019a47e; the fade that the call sets stays | `U3MP line-up: slot 1 character is in its idle 0xa543fb96` | `lu_d[2]` 1, `st.logged[1]` 3, `st.lines` 2 |
| 6 | 915 | 0xa543fb96 | 0xa543fb96 (0xffffff) | - | none | the same |

**Hands animation, single frames** (type 1 unless the row says otherwise):

| Current state | Number, newest animation | Play call |
|---|---|---|
| 0x1db12626 | 0, null | 0x96d39916 |
| 0x19703b91 | 1, 0x96d39916 | none |
| 0x19703b91 | 2, 0x0019a47e | 0x96d39916 |
| 0x78a1fd9b | 1, null | 0x8247a76d |
| 0xa543fb96 | 0, 0x0019a47e | 0x0019a47e |
| 0x5a5a0001 | 1, 0x0019a47e | none |
| 0x1db12626 | layer type 2 | none; the fade fields stay as well |

**Idle request, single frames** (base layer and clock are there and the idle state is not 0, unless the row says
otherwise):

| `st.running[k]` | Timer | Now | Remark | Request | `st.running[k]` afterwards |
|---|---|---|---|---|---|
| 1 | 500 | 500 | | yes | 1 |
| 1 | 100 | 500 | | yes | 1 |
| 1 | 501 | 500 | | no | 1 |
| 1 | 0 | 500 | the character is leaving the line-up | no | 1 |
| 1 | -5 | 500 | | no | 1 |
| 1 | 100 | -1 | | no | 1 |
| 1 | 100 | 500 | idle state 0 | no | 1 |
| 1 | 100 | 500 | no base layer | no | 1 |
| 1 | 100 | - | the clock pointer is null | no | 1 |
| 0 | 100 | 500 | | no | 1 |
| 0 | 100 | 500 | no base layer | no | 1 |
| 0 | 0 | 500 | | no | 0 |
| 0 | 100 | 500 | no animation control | no | 0 |

**Log lines, single frames:**

| `st.logged[k]`, `st.lines` | Idle state | Current state | Lines written | Afterwards |
|---|---|---|---|---|
| 0, 0 | 0x1db12626 | 0x1db12626 | "seen", then "idle" | 3, 2 |
| 0, 0 | 0x1db12626 | 0 (no base layer) | "seen" | 1, 1 |
| 1, 5 | 0 | 0 | none | 1, 5 |
| 3, 7 | 0x1db12626 | 0x1db12626 | none | 3, 7 |
| 0, 63 | 0x1db12626 | 0x1db12626 | "seen" | -, 64 |
| 1, 64 | 0x1db12626 | 0x1db12626 | none | -, 64 |

**Strength of the hands, single frames** (strength now 0x3e800000 = 0.25):

| +0x24, +0x2c, +0x34 before | Locked | Play call in this frame | Afterwards: +0x24, +0x28, +0x2c, +0x30, +0x34 |
|---|---|---|---|
| 0, 1.0, 0 | no | no | 1.0, 0.1, 0.1, 0.25, 1 |
| 1.0, 0.2, 1 | no | no | 1.0, 0.1, 0.1, 0.25, 1 |
| 1.0, 0.1, 1 | no | no | unchanged |
| 0, 1.0, 0 | yes | no | unchanged |
| 0, 1.0, 0 | no | yes; it sets 1.0, 0.1, 0.1, 0.25, 2 | 1.0, 0.1, 0.1, 0.25, 2 |

### 4.7 Building

- There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist. The compiler can still put calls to
  them in; the zero-filled 0x90 bytes of the request and a copy of the placement are typical places. The finished object
  file may want only the functions named in 4.2; look at its list of undefined symbols and at its list of sections.
- Every private function gets `LU_FN` or is inlined, and every text is an `LU_RO` array: code and data in other sections
  do not get into the helper. The name ids of 4.4 and the values of 4.5 stand in the code as numbers, never in a
  constant table.
- All float values here are bit patterns that are compared and copied. No float arithmetic is needed.
