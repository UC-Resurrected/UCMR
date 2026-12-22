# S17. People and connections of a session, rewards of a kill, spectating and melee hits in co-op

The code: `../reimpl2/S17/part.cpp` (the three blocks `session-bits`), written from this text only. Chapters 1 to 4 belong
to `G12_packets_monitor.md`, 5 and 6 to `G07_lan_sockets.md`, 7 to `G10_lan_backend_slots.md`, 8 to
`G21_party_join.md`, 9 and 10 to `G44_kill_rewards.md`, 11 and 12 to `G43_coop_spectate.md`. Every chapter stands alone and
can be used without the others.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_session_members` | the list of the PCs in a party or match, used wherever all of them are told something |
| 2 | `u3x_ec_enter` | a match starts with a clean list of players: who has no PC behind them is asked to leave |
| 3 | `u3x_players_check` | a player whose PC went silent does not stand in the match for ever |
| 4 | `u3x_gt_base_write` | the numbering that lets lost game packets be noticed and sent again |
| 5 | `u3x_cm_get`, `u3x_cm_release` | one connection per other player, shared by party and match |
| 6 | `u3x_add_member` | a new player gets a place in the party or match |
| 7 | `g10a::answer_query` | a party on this PC shows up in the local network's list of parties |
| 8 | `g21b::tell_our_party` | the party follows its leader into a friend's room |
| 9 | `u3x_booster_kill`, `u3x_weapon_boosters` | ammunition, grenades and kickback points that boosters give for a kill |
| 10 | `u3x_category_medals` | medals for kills by kind of weapon, and the ammunition booster for every third or fifth kill |
| 11 | `u3x_coop_spectate` | a dead hunter watches the hunter AIs and takes one over |
| 12 | `u3x_native_npc_fight` | melee hits on story enemies count in co-op |

## 0. For all chapters

- Rules are outcomes. Any code with these outcomes is right, whatever its shape.
- `base` is the load address of the game image; "image 0x..." means `base + 0x...`.
- A function marked "query" changes nothing. It may be called as often as you like, at any time. Reads are free too.
- Where an order matters, the chapter says so and why. All other orders are free.
- "Counter ... +1" is a plain u32 increment that may wrap. `eb[n]` = `ext_eb()[n]`, `ea[n]` = `ext_ea()[n]`,
  "ext +0x..." = `u3h_ext() + 0x...`. Counters are diagnostics; the player never sees them.
- "Table entry n" of an object: the object's first 8 bytes point to a table of function pointers; entry n is the pointer
  at 8 · n. The object itself is always the first argument.
- Everything runs in the game thread.
- Numbers are little-endian in memory. Numbers on the network have the byte order that the chapter states.
- There is no C library: no `memcpy`, `memset`, `memmove`, `memcmp`, and the compiler must not put calls to them in. The
  finished object may want only the functions that the chapter names (and `u3h_ext`, `u3x_k26_call`). Constant data
  goes into `U3X_RO` arrays.
- Keep private helpers in a nested namespace of your own, so that their names cannot meet others.

**A name** (chapters 5 to 8) is a field of 0x24 bytes with a text that ends with a NUL. Two names are equal when their
texts are equal; bytes behind the NUL do not count; a text that fills all 0x24 bytes has no NUL. Two empty names are
equal. Copying a name copies all 0x24 bytes.

**A session** is the party (image 0x17dc298) or the match (image 0x17d6420). Both have the same layout; each chapter
lists the fields it needs. Its ten **member slots** lie at session + 0x680 + 0x120 · i, i = 0..9.

**A handle** (chapters 9, 11, 12) is 0xc bytes: a pointer at +0 to a place that holds the object's address, and the
object's id (u32) at +8. It is valid when the pointer is not null, the id is not 0, the address found there is not null
and the u32 at object + 0x7c equals the id. Everything else is "no object".

---

## 1. `u3x_session_members`: the members of a session

### 1.1 Interface

`extern "C" U3X_FN uint32_t u3x_session_members(uint8_t *session, uint8_t **out);`

`session` is a party or match, never null. `out` has room for ten pointers. The result is the number of members. The
function calls nothing.

| Place | Type | Meaning |
|---|---|---|
| session +0x08 | pointer | the service behind the session; null = none |
| session +0x18 | u64 | room id; 0 = the session has no room |
| session +0x12e4 | u32 | this PC's own member id |
| slot +0x25 | u8 | non-zero = the slot is in use |
| slot +0x2c | u32 | member id |

### 1.2 Rules

- Without a room or without a service the result is 0.
- Otherwise the result is the number of slots in use, and the first entries of `out` are the addresses of exactly these
  slots, each once.
- The own member (slot in use, member id = own member id) is `out[0]`. The order of the others does not matter, and no
  caller looks at it. When no slot in use has the own id, the whole order is free.
- Entries of `out` behind the number do not matter. The session is not changed.

### 1.3 Examples

| No. | Slots in use (number: member id) | Own id | Room, service | Result | `out[0]` | The others, in any order |
|---|---|---|---|---|---|---|
| 1.1 | 0: 5, 2: 7, 9: 3 | 7 | yes | 3 | slot 2 | slots 0 and 9 |
| 1.2 | 0: 5, 2: 7, 9: 3 | 99 | yes | 3 | one of 0, 2, 9 | the other two |
| 1.3 | all ten, slot i: 20 + i | 29 | yes | 10 | slot 9 | slots 0 to 8 |
| 1.4 | 4: 8 (slot 1 has id 6 but is not in use) | 6 | yes | 1 | slot 4 | none |
| 1.5 | 0: 5, 2: 7 | 7 | room id 0 | 0 | | |
| 1.6 | 0: 5, 2: 7 | 7 | service null | 0 | | |
| 1.7 | none | 7 | yes | 0 | | |

---

## 2. `u3x_ec_enter`: the start of "establish connection"

### 2.1 Purpose

Before a match the game waits in a state called EstablishConnection until all players are connected. This function runs
once each time that state begins. It puts the players' "ready" marks back, notes the time and asks those to leave that
have no counterpart: a party member without a player, and a player without a member.

### 2.2 Interface

`extern "C" U3X_FN void u3x_ec_enter(uintptr_t base, uint8_t *st);`

`st` is the game's state object, never null.

| May call | Meaning |
|---|---|
| `extern "C" uint32_t u3x_session_members(uint8_t *session, uint8_t **out);` | query, chapter 1: writes the members' slots into `out` (room for ten), result = how many |
| `extern "C" uint8_t *u3x_ec_find_np(uintptr_t base, const uint8_t *member, int32_t user);` | query: the first of the ten player records whose key equals the member's key and whose user number is `user`; null = none |
| `extern "C" int u3x_v52_not_leader(uintptr_t base);` | 1 = the match has a room and another PC leads it; else 0. Writes a log line the first time for a room; asking again is harmless |
| `extern "C" void u3x_hs_ec_enter(uintptr_t base);` | tells the helper's start handshake that this state begins. Must be called exactly once |
| `extern "C" int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *hex);` | query: non-zero when the code at that image offset starts with the bytes written in `hex` |
| the game's reset of waiting player states, image 0x74b290: `void ()` | drops player states that were still to be sent. Only when `u3h_mp_code_is` says yes for 0x74b290 |
| the game's lobby data, image 0x7a3400: `const uint8_t *(uint8_t *session, uint8_t *member)` | query: the member's lobby record or null. Its byte 25 is non-zero when a second person plays on that PC. Only when `u3h_mp_code_is` says yes for 0x7a3400 |
| table entry 9 of the session's service: `uint64_t (void *service, uint8_t *session, uint32_t id, int32_t flag)` | asks for a member to be removed. The removal comes later, never during the call. The result means nothing |

The text for `u3h_mp_code_is` is `554889e54157415641554154` in both cases.

| Place | Type | Meaning |
|---|---|---|
| image 0x17c3580 | pointer | the network clock, may be null; s32 at +0xc = network time |
| image 0x17d5c61 | u8 | non-zero = the multiplayer network runs |
| image 0x17d603c | u32 | menu mode; 2 = the match was started by a party (custom game) |
| image 0x17cb3f0 + 0x9c0 · i | record | player record i = 0..9 |
| record +0x1e4 | u32 | id word; the low 12 bits are 0 in a free record |
| record +0x1e8 | s32 | user number: 0 = first person on a PC, 1 = second |
| record +0x5b0 | u32 | id of the member the player came with |
| record +0x5b8 | text | the player's key |
| record +0x5ee | u8 | "ready" mark of this state |
| session +0x08 | pointer | the service, may be null; its table pointer (first 8 bytes) may be null too |
| slot +0x2c | u32 | member id |
| st +0x18 | u8 | non-zero = the match settings need not be sent by this PC |
| st +0x1c | s32 | network time at which the state began |

### 2.3 Rules

**State object.** +0x18 becomes 1 when `u3x_v52_not_leader` says 1, else 0. +0x1c becomes the network time; without a
clock it keeps its value.

**Ready marks.** The mark becomes 0 for the player with user number 0 of every match member, and for the player with user
number 1 of every match member whose lobby record says that a second person plays there. All other marks stay.
"The player with user number n of a member" is what `u3x_ec_find_np` answers.

**Waiting player states.** The game's reset is called once (when the code check says yes).

**Who is asked to leave.** The list that counts is the party's member list in menu mode 2 and the match's in every other
mode. A player record belongs to a member when `u3x_ec_find_np(base, member, 0)` gives this very record; a second record
with the same key belongs to nobody.

| Who | Only when | Through which session | `id` | `flag` |
|---|---|---|---|---|
| a player record with user number 0 and at least one of the low 12 bits of its id word set, which belongs to no member of the list that counts | the multiplayer network runs | always the match | the record's u32 at +0x5b0 | 1 |
| a party member (the own one too) that has no player with user number 0 | menu mode 2 | the party | the member's id | 0 |

- One request each, in any order. When the session has no service, or the service's table pointer is null, there is no
  request.
- An empty list that counts has no members, so every player of the first row is asked to leave.

**Diagnostics.** The u32 at ext +0x3b00 goes up by the number of requests that were really made, the one at ext +0x3b04
by 1. The one at ext +0x3b08 gets the value that st +0x1c has at the end.

The parts are independent of each other; no order is needed.

### 2.4 Examples

Common start: menu mode 0, the network runs, clock = 5000, both sessions have a room and a service, all checks say yes,
`u3x_v52_not_leader` says 0, st +0x18 = 9, all ready marks are 1.

| Match member | Key | Id | Lobby record |
|---|---|---|---|
| own | anna | 1 | byte 25 = 0 |
| other | ben | 2 | byte 25 = 1 |

| Record | Key | User number | Id word | +0x5b0 |
|---|---|---|---|---|
| 0 | anna | 0 | 0x101 | 1 |
| 1 | ben | 0 | 0x202 | 2 |
| 2 | ben | 1 | 0x202 | 2 |
| 3 | carl | 0 | 0x303 | 3 |
| 4..9 | empty | 0 | 0 | 0 |

| No. | Difference from the common start | Marks that become 0 | Requests (session, id, flag) | Other results |
|---|---|---|---|---|
| 2.1 | none | records 0, 1, 2 | (match, 3, 1) | st +0x18 = 0, +0x1c = 5000; ext +0x3b00 +1, +0x3b04 +1, +0x3b08 = 5000 |
| 2.2 | menu mode 2; the party has the members anna (1) and dora (4) | records 0, 1, 2 | (party, 4, 0), (match, 2, 1), (match, 3, 1) | ext +0x3b00 +3 |
| 2.3 | the network does not run | records 0, 1, 2 | none | |
| 2.4 | the match has no room | none | (match, 1, 1), (match, 2, 1), (match, 3, 1) | |
| 2.5 | the match has no service | none | none | ext +0x3b00 stays |
| 2.6 | the clock is null, st +0x1c = 77 | records 0, 1, 2 | (match, 3, 1) | st +0x1c = 77, ext +0x3b08 = 77 |
| 2.7 | `u3h_mp_code_is` says no for both | records 0, 1 | (match, 3, 1) | the reset at 0x74b290 is not called |
| 2.8 | `u3x_v52_not_leader` says 1 | records 0, 1, 2 | (match, 3, 1) | st +0x18 = 1 |
| 2.9 | record 5: ben, user 0, id word 0x505, +0x5b0 = 5 | records 0, 1, 2 | (match, 3, 1), (match, 5, 1) | record 5 keeps its mark |
| 2.10 | record 3 has the id word 0xf000 | records 0, 1, 2 | none | |

In all of them `u3x_hs_ec_enter` is called once.

---

## 3. `u3x_players_check`: who is still there

### 3.1 Purpose

Runs once per network frame during a match. It looks at every player of another PC: is their connection still in use, was
something heard lately, did the main player go? The PC that leads the match asks for silent players to be removed; every
other PC only marks its own connection to them as lost.

### 3.2 Interface

`extern "C" U3X_FN void u3x_players_check(uintptr_t base);`

| May call | Meaning |
|---|---|
| `extern "C" uint32_t u3x_net_player_id(const uint8_t *record);` | query: the player's id; 0 = nobody |
| `extern "C" uint8_t *u3x_entry_by_id(uintptr_t base, int32_t connection);` | query: the connection entry with that id, or null |
| `extern "C" int u3x_session_host(const uint8_t *session);` | query: 1 = this PC leads the session, or it has no room |
| `extern "C" void u3x_fam_gone(uintptr_t base, uint8_t *record, uint32_t index, const uint8_t *main);` | cleans up behind a player who is marked as gone. It can end their character and empty the whole record |
| `extern "C" int u3x_fam_silent(uintptr_t base, uint8_t *entry, int leader);` | 1 = nothing was heard on this connection for more than 20 s. With `leader` 1 a query. With `leader` 0 it has a memory: after a 1 it says 0 for this entry for the next 10 s |
| `extern "C" void u3x_session_kick(uint8_t *session, uint32_t id);` | asks the session's service to remove a member (flag 0); does nothing without a service. The removal comes later |
| `extern "C" void u3x_hs_monitor_note(int kind, uint32_t id);` | writes a log line (not again for the same id) |

| Place | Type | Meaning |
|---|---|---|
| image 0x17c3580 | pointer | the network clock, may be null; s32 at +0xc = network time |
| image 0x17cb3d0, 0x17cb3d8 | pointers | the player records of the up to two people on this PC |
| image 0x17cb3e0 | pointer | the main player's record, may be null |
| image 0x17cb3f0 + 0x9c0 · i | record | player record i = 0..9 |
| image 0x17d5c98 | s32 | a state word of the network; not 0 = the silence rule may have to wait |
| image 0x17d6420 | session | the match |
| image 0x1b24b80 | pointer | the game object, may be null; u8 at +0x3a04 |
| record +0xe1 | u8 | non-zero = the player has joined |
| record +0x1e4 | u32 | id word |
| record +0x1ec | u8 | non-zero = second screen of a PC |
| record +0x5b4 | s32 | connection id; -1 = none |
| record +0x5e4 | u8 | non-zero = gone |
| entry +0x06 | u8 | non-zero = the connection is lost |
| entry +0xe0 | s32 | network time at which this connection was last looked after |

### 3.3 Rules

**Which records.** Nothing at all happens for a record that is one of the two local ones. For each of the other records,
free ones too, `u3x_fam_gone(base, record, i, main)` is called exactly once per run, with the main player's record as
`main`. It comes before anything else for this record, because it can empty the record.

After that a record is **checked** when all of these hold: it has joined, it is not marked as gone, it has a connection id
other than -1, and its player id is not 0.

**What a check does.** "Usable" = the entry with the record's connection id exists and is not lost. "Main" = the main
player's record is not null and its player id equals the player id of this record.

| Connection | Main | Effect |
|---|---|---|
| no entry | no | none |
| entry exists, but is lost | no | time mark |
| no entry, or the entry is lost | yes | the player is marked as gone: record +0x5e4 = 1, record +0x1e4 = 0; `eb[122]` +1. No time mark |
| usable | either | time mark, and the silence rule |

Time mark: entry +0xe0 = the network time, or 0 without a clock; `eb[123]` +1.

**The silence rule** works when the word at image 0x17d5c98 is 0, or when the game object exists and its byte +0x3a04 is
not 0. When it works, `u3x_fam_silent(base, entry, leader)` is asked, with `leader` = this PC leads the match.

| Answer | Record +0x1ec | This PC leads the match | Effect |
|---|---|---|---|
| 0 | any | any | none |
| 1 | not 0 | any | none |
| 1 | 0 | no | entry +6 = 1; `eb[125]` +1; note of kind 3 with the whole id word |
| 1 | 0 | yes | `u3x_session_kick(match, the whole id word)`; `eb[124]` +1; note of kind 2 with the whole id word |

- "The whole id word" is the u32 at record +0x1e4 with all its bits, as it is in the record.
- On a PC that does not lead, the question must be asked exactly once per run for every record that gets this far, also
  for one with a non-zero +0x1ec: the answer 1 is given only once in 10 s, and whoever asks first gets it.
- On the leading PC there is no pause: the request goes out in every frame until the member is removed.

**Order.** The records are finished one after the other, 0 to 9. Two records can share a connection (two people on one
PC). When the first one marks it as lost, the second one already finds a lost connection in the same run (example 3.13).

### 3.4 Examples

Common start: network time 9000, state word 0, the match has a room, record 2 is another PC's player: joined, not gone,
id word 0x00010102, user number 0, connection 40, +0x1ec = 0. Entry 40 exists and is not lost. The main player is
somebody else. All other records are free.

| No. | Difference | Effect on record 2 and its entry |
|---|---|---|
| 3.1 | none | entry +0xe0 = 9000, `eb[123]` +1; the silence question is asked once and answered with 0; nothing else |
| 3.2 | silent, this PC leads | time mark; kick (match, 0x00010102); `eb[124]` +1; note (2, 0x00010102); the entry is not lost |
| 3.3 | silent, this PC does not lead | time mark; entry +6 = 1; `eb[125]` +1; note (3, 0x00010102); no kick |
| 3.4 | silent, does not lead, +0x1ec = 1 | time mark; the question is asked; nothing else |
| 3.5 | the entry is lost | time mark only; the question is not asked |
| 3.6 | the entry is lost, record 2 is the main player | +0x5e4 = 1, id word 0, `eb[122]` +1, entry +0xe0 unchanged |
| 3.7 | there is no entry 40, record 2 is the main player | +0x5e4 = 1, id word 0, `eb[122]` +1 |
| 3.8 | there is no entry 40 | nothing |
| 3.9 | silent, state word 5, no game object | time mark; the question is not asked |
| 3.10 | silent, leads, state word 5, game object with byte +0x3a04 = 1 | like 3.2 |
| 3.11 | record 2 is a local player | nothing, `u3x_fam_gone` is not called for it |
| 3.12 | `u3x_fam_gone` empties record 2 | nothing more; `u3x_fam_gone` was called with 2 |
| 3.13 | silent, does not lead; record 3 is the second person of that PC: id word 0x103, user number 1, connection 40 | entry +6 = 1; two time marks; one question; `eb[125]` +1 |
| 3.14 | like 3.13, but record 2 has +0x1ec = 1 | two questions; the first one gets the 1, the second one 0; the entry is not lost |
| 3.15 | the clock is null | entry +0xe0 = 0, `eb[123]` +1 |
| 3.16 | not joined; or gone; or connection -1; or id word 0 (user number 0) | nothing, but `u3x_fam_gone` was called |
| 3.17 | id word 0xf000 (user number 0): the player id is 0 | nothing, but `u3x_fam_gone` was called |
| 3.18 | id word 0, user number 1: the player id is 0x1000 | like 3.1 |

With no other record in use, `u3x_fam_gone` is called ten times in 3.1 (no local record is set).

---

## 4. `u3x_gt_base_write`: the numbered header of a game packet

### 4.1 Purpose

Game packets travel over a line that may lose them. Every packet gets a number, tells the other side what has arrived
from there, and is remembered here until the other side has reported on it. This function writes that part of a packet
and lets the game write the contents behind it.

### 4.2 Interface

`extern "C" U3X_FN void u3x_gt_base_write(uintptr_t base, uint8_t *sub, void *b);`

`sub` is the connection's packet object, `b` the packet's bit stream. The function only hands `b` on.

| May call | Meaning |
|---|---|
| `extern "C" void u3x_gt_header(const uint8_t *sub, void *b, uint32_t flag);` | writes the header of 4.3 to the stream, from the fields that `sub` has at the time of the call |
| `extern "C" void u3h_gt_stamp(uintptr_t base, uint8_t *sub, int offset);` | writes the game time in seconds (float) to `sub` + offset |
| table entry 0 of `sub`: `uint8_t *(uint8_t *sub)` | a new packet record, or null when there is none left |
| table entry 2 of `sub`: `void (uint8_t *sub, void *b, uint8_t *record)` | the game writes the packet's contents to the stream and notes in the record what they were |

| Place | Type | Meaning |
|---|---|---|
| sub +0x08 | u32 | number of the last numbered packet sent |
| sub +0x0c | u32 | number of the newest packet received |
| sub +0x14 | u32 | bit j set = the packet with the number (newest received - j) arrived |
| sub +0x18 | u32 | the highest own number that the other side has reported on |
| sub +0x1c + 4 · n, n = 0..31 | u32 | for a sent packet with (number AND 31) = n: the newest number received at that time |
| sub +0xa0 | u32 | network time at which the connection was last looked after |
| sub +0xa4 | float | game time of the last numbered packet |
| sub +0x100 | pointer | the oldest record that waits for a report; null = none waits |
| sub +0x108 | pointer | the newest one; it means nothing while +0x100 is null |
| record +0x00 | u32 | time |
| record +0x04 | u32 | the packet's number |
| record +0x08 | pointer | the next newer record, null = this is the newest |

### 4.3 The header on the network

54 bits, one behind the other. In every field the highest bit comes first. PS3 consoles read the same header.

| Bits | Contents |
|---|---|
| 1 | flag: 1 = a numbered packet with contents, 0 = only a report |
| 11 | the low 11 bits of the number (sub +0x08) |
| 10 | the low 10 bits of sub +0x0c |
| 32 | sub +0x14 |

The contents follow directly behind it.

### 4.4 Rules

"Waiting" = the last number sent minus the highest number reported on, as u32 (it may wrap).

| | Waiting is 31 or more | Waiting is 0..30, a record is there | Waiting is 0..30, no record |
|---|---|---|---|
| header | flag 0, the old number | flag 1, the new number | flag 1, the new number |
| sub +0x08 | unchanged | one more (wraps) = the new number N | one more = N |
| sub +0x1c + 4 · (N AND 31) | unchanged | the value of sub +0x0c | the value of sub +0x0c |
| sub +0xa4 | unchanged | stamped | stamped |
| record | is not asked for | time = sub +0xa0, number = N, next = null; it is the newest one waiting | none |
| records waiting | unchanged | the new one behind all others | unchanged |
| contents (table entry 2) | not written | written once | not written |
| counter | `eb[118]` +1 | `eb[101]` +1 | none |

Order that matters:

- the new number is in sub +0x08 before the header is written, because `u3x_gt_header` takes it from there;
- the header is in the stream before the contents;
- the record is finished and in its place among the waiting ones before the game writes the contents, because the game
  gets the record then.

### 4.5 Examples

| No. | +0x08 | +0x18 | +0x0c | +0x14 | Records waiting | Entry 0 gives | Result |
|---|---|---|---|---|---|---|---|
| 4.1 | 5 | 3 | 9 | 0x80000001 | none | R | number 6; the stream's first 54 bits are `1` `00000000110` `0000001001` and the 32 bits of 0x80000001; +0x34 = 9; +0x100 = +0x108 = R; R: time = +0xa0, number 6, next null |
| 4.2 | 5 | 3 | 9 | 0 | A, B | R | B's next = R, +0x100 = A, +0x108 = R |
| 4.3 | 40 | 9 | 9 | 0 | A | R | waiting 31: flag 0, number 40 in the header, `eb[118]` +1, nothing else changes |
| 4.4 | 40 | 10 | 9 | 0 | A | R | waiting 30: number 41, +0x40 = 9 |
| 4.5 | 0xffffffff | 0xfffffff0 | 0x7ff | 0 | none | R | number 0, +0x1c = 0x7ff; header: flag 1, 11 zero bits, 10 one bits, 32 zero bits |
| 4.6 | 5 | 5 | 9 | 0 | none | null | number 6, header with flag 1, +0x34 = 9, +0xa4 stamped, +0x100 null, no contents, neither counter |

In 4.1 +0x108 holds an old address before the call; it is not used.

---

## 5. `u3x_cm_get` and `u3x_cm_release`: the connection table

### 5.1 Purpose

There is one connection to every other player, no matter how many sessions both are in. The game's table holds them, 32
at most. `u3x_cm_get` answers with the connection for a player's name and makes it when there is none; `u3x_cm_release`
gives one use of it back. The last one to give it back ends it.

### 5.2 Interface

`extern "C" U3X_FN int32_t u3x_cm_get(uintptr_t base, const char *name);` : result = the connection's id, or -1.
`extern "C" U3X_FN int32_t u3x_cm_release(uintptr_t base, int32_t id);` : result 0, or -1 when there is no such connection.

`name` points to a name (0x24 bytes, chapter 0).

| May call | Meaning |
|---|---|
| `extern "C" void u3x_cm_reset_entry(uint8_t *entry);` | clears an entry: id, in-use mark, lost marks, name, port, handle and uses become 0, and so does what the helper keeps about the line in the packet object. The address and the game's part of the packet object stay |
| the game's packet reset, image 0x6aa150: `void (uint8_t *packets)` | empties the game's part of the packet object at entry + 0x40 |
| `extern "C" void u3h_onb_cm_np(uintptr_t base, uint8_t *entry, const char *name);` | online: finds out the player's address and builds up the line. Sets the entry's address, port and handle itself, now or later. It searches the table for used entries by name |
| `extern "C" void u3h_pl_drop(const char *name);` | online: ends the line to the player with this name |

| Place | Type | Meaning |
|---|---|---|
| image 0x17f31b0 | s32 | the id that the next new connection gets |
| image 0x17f31b8 + 0x220 · i, i = 0..31 | 0x220 bytes | connection entry i |
| image 0x17f75b8 | u32 | number of blocked names; a value above 32 counts as 32 |
| image 0x17f75bc + 0x24 · j | names | the blocked names |
| image 0x17f7a40 + 0x28 · k, k = 0..31 | 0x28 bytes | local network: a name at +0, that player's address (u32) at +0x24 |
| image 0x17f7f40 | name | this PC's own player |
| image 0x17f7f64 | u8 | not 0 = local network, 0 = online |
| entry +0x00 | s32 | the connection's id |
| entry +0x04 | u8 | 1 = in use |
| entry +0x05, +0x06 | u8 | lost marks |
| entry +0x07 | name | the other player |
| entry +0x2c | u32 | address |
| entry +0x30 | u16 | port |
| entry +0x34 | u32 | handle: not 0 = the address is known |
| entry +0x38 | s32 | uses |
| entry +0x40 | object | the packet object |

### 5.3 Rules of `u3x_cm_get`

| The name is blocked | An entry in use has the name | An entry is not in use | Result | Change |
|---|---|---|---|---|
| yes | any | any | -1 | none |
| no | yes | any | that entry's id | its uses +1 |
| no | no | no | -1 | none |
| no | no | yes | the new id | the entry with the lowest number that is not in use becomes the new connection |

The new connection gets the id from image 0x17f31b0, which goes up by 1 (it wraps); `eb[86]` +1. The entry was cleared
with `u3x_cm_reset_entry`, its packet object with the game's packet reset, and it holds: in use = 1, uses = 1, lost
marks 0, the name. Address, port and handle:

| The name is | Mode | Address | Port | Handle |
|---|---|---|---|---|
| this PC's own player | either | as it was before | 0 | 0 |
| another one, the address list has the name (the lowest k counts) | local network | the one in the list | 3233 | 1 |
| another one, not in the list | local network | 0 | 0 | 1 |
| another one | online | what `u3h_onb_cm_np(base, entry, name)` makes of it | the same | the same |

`u3h_onb_cm_np` is called once, only in the last case, and when everything else in the entry is finished: it looks into
the table itself.

### 5.4 Rules of `u3x_cm_release`

| Entry | Uses before | Result | Change |
|---|---|---|---|
| none in use has the id | | -1 | none |
| in use | 2 or more | 0 | uses one less |
| in use | 1 or less | 0 | uses one less; not in use any more; the game's packet reset is called for its packet object; local network: handle 0; online: `u3h_pl_drop` is called with the entry's name |

Everything else in the entry stays, the id and the name too. Entries that are not in use can still have the wanted id;
they do not count.

### 5.5 Examples

Common start: local network, own player "anna", next id 0x1234, no blocked names, address list: 0 = "ben" 0x0501a8c0,
1 = "carl" 0x0601a8c0. Entry 0 is in use: "ben", id 0x1230, uses 1, address 0x0501a8c0, port 3233, handle 1. The free
entries have the address 0x99 from earlier.

| No. | Call | Difference | Result | Afterwards |
|---|---|---|---|---|
| 5.1 | get "ben" | | 0x1230 | uses 2, next id 0x1234 |
| 5.2 | get "carl" | | 0x1234 | entry 1: in use, uses 1, "carl", address 0x0601a8c0, port 3233, handle 1; packet reset for entry 1; next id 0x1235; `eb[86]` +1 |
| 5.3 | get "dora" | | 0x1234 | entry 1: address 0, port 0, handle 1 |
| 5.4 | get "anna" | | 0x1234 | entry 1: address 0x99, port 0, handle 0 |
| 5.5 | get "dora" | online | 0x1234 | `u3h_onb_cm_np` once, for a finished entry 1 (id 0x1234, in use, uses 1, "dora") |
| 5.6 | get "anna" | online | 0x1234 | address 0x99, port 0, handle 0; no call of `u3h_onb_cm_np` |
| 5.7 | get "ben" | "ben" is blocked | -1 | uses still 1 |
| 5.8 | get "dora" | all 32 entries in use | -1 | nothing changes |
| 5.9 | get "ben" | all 32 entries in use, "ben" in entry 0 | 0x1230 | uses 2 |
| 5.10 | get "carl" | entry 0 is not in use (it still says "ben", 0x1230); entry 1 is in use by "eve" | 0x1234 | entry 0 is the new connection |
| 5.11 | release 0x1230 | uses 2 | 0 | uses 1, in use, no packet reset |
| 5.12 | release 0x1230 | | 0 | uses 0, not in use, packet reset for entry 0, handle 0; id, name, address, port as before |
| 5.13 | release 0x1230 | online, handle 7 | 0 | `u3h_pl_drop("ben")` once, handle still 7 |
| 5.14 | release 0x1230 | entry 0 is not in use | -1 | nothing changes |
| 5.15 | release 0x7777 | | -1 | nothing changes |
| 5.16 | get "ben" | the text in entry 0 has other bytes behind its NUL than the caller's | 0x1230 | uses 2 |

---

## 6. `u3x_add_member`: a player comes into a session

### 6.1 Purpose

The PC that keeps a room tells the others who is in it. This function gives the player a member slot in the session,
takes a connection to them and lets the game know. A player for whom there is no place any more gets a slot too, but the
session's service is asked to remove them again.

### 6.2 Interface

`extern "C" U3X_FN int32_t u3x_add_member(uintptr_t base, uint8_t *session, const void *info, int you, int host);`

`you` not 0: this is the player at this PC. `host` not 0: this player leads the session. The result is the member's
index, or -1 when all ten slots are in use.

| `info` offset | Type | Meaning |
|---|---|---|
| +0x00 | pointer | the player's name (0x24 bytes) |
| +0x08 | u32 | member id; only the low 16 bits count |
| +0x0c | u32 | kind of network connection (NAT type); only the low 8 bits count |
| +0x10 | u32 | length of the member data |
| +0x18 | pointer | member data |
| +0x20 | u32 | 1 = there is member data; every other value = there is none |

| May call | Meaning |
|---|---|
| `extern "C" int32_t u3x_cm_get(uintptr_t base, const char *name);` | takes a connection for the player (chapter 5). Result: its id, or -1 |
| `extern "C" int u3x_party_players(const uint8_t *session);` | query: the people in a session that has a room; a slot in use counts 1, or 2 when its u8 at +0x59 (byte 0x19 of the member data) is not 0 |
| table entry 3 of the session: `void (uint8_t *session, uint8_t *slot)` | the game's "a member has joined". It looks at the whole session |
| table entry 9 of the session's service: `void (void *service, uint8_t *session, uint32_t id, uint32_t flag)` | asks for a member to be removed |

| Place | Type | Meaning |
|---|---|---|
| image 0x17d7b06 | u8 | not 0 = a second person plays on this PC |
| image 0x17f2fc0 | s32 | 3 = a second person plays on this PC |
| session +0x08 | pointer | the service, may be null |
| session +0x18 | u64 | room id, 0 = no room |
| session +0x20c | u32 | the most people that may be in the session; 0 = not known yet |
| session +0x12e0 | s32 | the index that the next new member gets |
| session +0x12e4 | u32 | own member id |
| session +0x12e8 | u32 | the leader's member id |
| slot +0x00 | name | the player's name |
| slot +0x25 | u8 | 1 = in use |
| slot +0x28 | s32 | member index |
| slot +0x2c | u32 | member id |
| slot +0x30 | u32 | kind of network connection |
| slot +0x34 | s32 | connection id, -1 = none |
| slot +0x3c | u32 | length of the member data, 0..0x40 |
| slot +0x40 | 0x40 bytes | member data |

### 6.3 Rules

| A slot in use has this name | A slot is free | Result | Effect |
|---|---|---|---|
| yes | any | that slot's index | none at all; `you`, `host` and the rest of `info` are not looked at |
| no | no | -1 | none |
| no | yes | the new member's index | the free slot with the lowest number becomes the new member |

A new member:

| What | Value at the time of the game call (or at return, when there is none) |
|---|---|
| slot: name | copied from `info` |
| slot: in use | 1 |
| slot: index | session +0x12e0, which is one higher afterwards |
| slot: id | low 16 bits of the id |
| slot: kind of connection | low 8 bits of the NAT type |
| slot: connection id | the result of `u3x_cm_get` for the name, asked once; -1 is stored like any other |
| slot: data | with member data: the first (length, at most 0x40) bytes and that length. Without: length 0. The rest of the data area keeps its old bytes |
| session +0x12e4 | with `you`: the new id; else unchanged |
| session +0x12e8 | with `host`: the new id; else unchanged |
| `eb[80]` | +1 |

Then the game or the service is told. "People" = in a session with a room what `u3x_party_players` says with the new
member in it; without a room 2 when a second person plays on this PC, else 1.

| Most people (+0x20c) | Told |
|---|---|
| 0 | nobody |
| fewer than people | the service: remove the member with the new id, flag 0. Without a service nobody. The member stays in the slot for now, and the game is not told that they joined |
| people or more | the game: table entry 3 with the session and the slot |

This call is the last thing: whoever is told looks at the finished session. What it may change in the slot does not
matter for the result.

### 6.4 Examples

Common start: room 77, most people 10, service there, next index 12, own id 1, leader 1. Slot 0: "anna", id 1, index 4.
The slots 1..9 are free. Call: "ben", id 0x00070002, NAT type 0x103, data flag 1, length 0x40, data bytes 0x80, 0x81,
0x82 ... (byte 0x19 is 0), `you` 0, `host` 0. `u3x_cm_get` gives 0x1234.

| No. | Difference | Result | Effect |
|---|---|---|---|
| 6.1 | none | 12 | slot 1: "ben", in use, index 12, id 2, kind 3, connection 0x1234, length 0x40, the data; next index 13; the game is told (session, slot 1); `eb[80]` +1; own id and leader still 1 |
| 6.2 | the call is for "anna" with `you` and `host` 1 | 4 | nothing changes, no connection is taken |
| 6.3 | all ten slots in use, none by "ben" | -1 | nothing changes, no connection is taken |
| 6.4 | most people 1 | 12 | the slot is filled as in 6.1; the service is asked (session, 2, 0); the game is not told |
| 6.5 | most people 1, no service | 12 | nobody is told |
| 6.6 | most people 0 | 12 | nobody is told |
| 6.7 | most people 2, data byte 0x19 is 1 | 12 | 3 people: the service is asked |
| 6.8 | no room, most people 1, image 0x17d7b06 = 1 | 12 | 2 people: the service is asked |
| 6.9 | no room, most people 1 | 12 | 1 person: the game is told |
| 6.10 | length 0x50 | 12 | length 0x40 and 0x40 bytes; the byte at slot +0x80 is not touched |
| 6.11 | data flag 2; the slot's data area holds 0x55 bytes from earlier | 12 | length 0, the data area is unchanged |
| 6.12 | `you` 1 and `host` 1 | 12 | own id 2, leader 2, already when the game is told |
| 6.13 | `u3x_cm_get` gives -1 | 12 | connection -1, the game is told |
| 6.14 | no room, most people 1, image 0x17f2fc0 = 3 | 12 | 2 people: the service is asked |

In 6.11 the byte 0x19 is 0x55, so the member counts as 2 people: 3 of 10, the game is told.

---

## 7. `g10a::answer_query`: "which parties are here?"

### 7.1 Purpose

Somebody in the local network looks for parties and has sent a question to all PCs. This function sends back the list of
the party rooms that this PC keeps. It also answers when there is none.

### 7.2 Interface

`U3X_FN void answer_query(void *be, uint32_t ip, uint32_t port);` in `namespace g10a` (not `extern "C"`).

`be` is the local network's service object, `ip` and `port` say who asked.

| May call | Meaning |
|---|---|
| `extern "C" int64_t u3h_lnb_call(void *session, int entry);` | with entry 0 a query: the low 8 bits are not 0 when the session is a party. The other bits mean nothing |
| `extern "C" int u3x_lnb_srv_running(const void *server);` | query: 1 = the room server runs |
| `extern "C" uint32_t u3x_lnb_srv_count(const void *server);` | query: the number of PCs connected to it |
| `extern "C" int32_t u3x_sock_sendto(const void *socket, const void *bytes, uint32_t length, uint32_t ip, uint32_t port);` | sends one datagram |
| `extern "C" void u3x_stream_put(void *stream, uint64_t value, int bytes);` | may be used for writing: puts the low `bytes` bytes of the value behind each other, highest first. The stream is `{ uint8_t *buffer; uint32_t position; uint32_t limit; }` |

| Place | Type | Meaning |
|---|---|---|
| be +0x08 | name | this PC's player |
| be +0x4b8 + 0x9140 · i, i = 0..3 | binding | a session and its room server |
| be +0x249bc | socket | the socket that the question came in by |
| binding +0x00 | pointer | the session; null = the binding is not used |
| binding +0x08 | server | the room server object |
| server +0x04 | u32 | the most people |
| server +0x10 | u64 | room id |
| server +0x20 | u32 | the TCP port it listens on |

### 7.3 Rules

A binding is **listed** when it has a session, that session is a party, and its room server runs. `u3h_lnb_call` must not
be called for a null session.

One datagram goes to `ip` and `port` by the socket at be +0x249bc, in every case, with exactly the bytes below;
`eb[74]` +1.

| Offset | Size | Contents |
|---|---|---|
| 0 | 1 | 0xc9 |
| 1 | 4 | n = the number of rooms that follow, 0..4 |
| 5 + 0x8e · k | 0x8e | room k = 0..n-1, in the order of the bindings |

| Offset in a room | Size | Contents |
|---|---|---|
| +0x00 | 2 | TCP port (low 16 bits) |
| +0x02 | 8 | room id |
| +0x0a | 2 | number of connected PCs (low 16 bits) |
| +0x0c | 2 | the most people (low 16 bits) |
| +0x0e | 0x24 | the player's name, all 0x24 bytes as they are at be +0x08 |
| +0x32 | 0x5c | zeros |

Every number has its **highest byte first**. PS3 consoles and older versions of the helper read the same bytes. The
datagram is 5 + 0x8e · n bytes long, 573 at most.

### 7.4 Examples

The player is "anna" (zeros behind it). Party room: port 0x2333, room id 0xc0a8010523330001, 2 PCs connected, 5 people at
most.

| No. | Bindings | Datagram |
|---|---|---|
| 7.1 | 0: match, runs; 1: the party room, runs; 2, 3: not used | 147 bytes: `c9` `00000001` `2333` `c0a8010523330001` `0002` `0005` `616e6e61`, then 124 zeros |
| 7.2 | none used | 5 bytes: `c9` `00000000` |
| 7.3 | 1: the party room, does not run | 5 bytes: `c9` `00000000` |
| 7.4 | all four are running party rooms | 573 bytes, number 4 |
| 7.5 | like 7.1, port field 0x00012333, most people 0x00010005 | the same bytes as 7.1 |

In all of them there is one datagram to the `ip` and `port` of the call and `eb[74]` +1.

---

## 8. `g21b::tell_our_party`: the party comes along

### 8.1 Purpose

The leader of a party joins a friend's room. The others of the party get a message with the room's id, so that their
games go there too.

### 8.2 Interface

`U3X_FN void tell_our_party(uintptr_t base, uint64_t room);` in the unnamed namespace inside `namespace g21b` (not
`extern "C"`). Its caller asks for it only when this PC leads the party.

| May call | Meaning |
|---|---|
| `extern "C" uint32_t u3x_session_members(uint8_t *session, uint8_t **out);` | query, chapter 1: the slots in use, the own one first; 0 without a room or a service |
| `extern "C" int32_t u3h_mq_send(uintptr_t base, const uint8_t *name, uint32_t type, const void *data, uint32_t length);` | sends a message to the player with that name. The data is copied during the call |

| Place | Type | Meaning |
|---|---|---|
| image 0x17dc298 | session | the party |
| session +0x12e4 | u32 | own member id |
| slot +0x00 | name | the member's name |
| slot +0x28 | s32 | member index |
| slot +0x2c | u32 | member id |

### 8.3 Rules

Every member of the party except this PC's own gets one message:

| Part | Value |
|---|---|
| receiver | the member's name |
| type | 0x116 |
| length | 8 |
| data | `room` as it lies in memory: a u64 with the **lowest byte first** |

- When no slot in use has the own member id, nobody gets a message.
- The order of the receivers is free. The results of the sending do not matter.
- In a session no two members have the same id, and no two have the same index; either may be used to tell the own slot
  from the others.

### 8.4 Examples

`room` is 0x1122334455667788.

| No. | Party | Messages |
|---|---|---|
| 8.1 | anna (id 1, own), ben (2), carl (3) | to ben and to carl, each: type 0x116, 8 bytes `88 77 66 55 44 33 22 11` |
| 8.2 | anna alone | none |
| 8.3 | ben, carl; own id 1 is in no slot | none |
| 8.4 | like 8.1, the party has no room | none |

---

## 9. `u3x_booster_kill` and `u3x_weapon_boosters`: what boosters give for a kill

### 9.1 Purpose

Players can wear boosters. Some of them give something for a kill: ammunition, grenades or kickback points. Both
functions run on every PC when a kill is handled, and give only what the people at this PC have earned.

- `u3x_booster_kill`: the rewards of the player to whom the killer is linked.
- `u3x_weapon_boosters`: the rewards of the killer that depend on the weapon. Its caller asks for it only for a killer
  who plays on this PC.

### 9.2 Interface

`extern "C" U3X_FN void u3x_booster_kill(uintptr_t base, void *s, uint8_t *knp, uint32_t flags, uint32_t w);`
`extern "C" U3X_FN void u3x_weapon_boosters(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);`

| Parameter | Meaning |
|---|---|
| `s` | the helper's state object |
| `knp` | the killer's player record, never null |
| `flags` | flags of the kill; the value 0x20 = killed with a grenade |
| `w` | weapon id of the kill |
| `S` | the game's score object |

| May call | Meaning |
|---|---|
| `extern "C" uint8_t *u3h_kr_np_by_id(uintptr_t base, uint32_t id);` | query: the player record with this player id, or null |
| `extern "C" uint32_t u3h_kr_statw(uintptr_t base, uint32_t index);` | query: the weapon id for a weapon number of a kill entry |
| `extern "C" uint32_t u3h_crc_sid(const char *text);` | query: the id of a name |
| `extern "C" uint32_t u3x_float_call(uintptr_t function, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);` | calls a game function that gives a float; the result is its bit pattern. For the booster value, see below |
| the game's weapon definition, image 0xd436b0: `const uint8_t *(const uint8_t *weapon object)` | query: the definition or null |
| table entry 14 of the inventory: `uint8_t *(uint8_t *inventory, uint32_t place)` | query: the weapon object in a place (2 = grenades), or null |
| table entry 15 of the inventory: `uint8_t *(uint8_t *inventory)` | query: the long gun that the player carries, or null |
| table entry 16 of the inventory: `uint8_t *(uint8_t *inventory)` | query: the weapon in the player's hand, or null |
| table entry 29 of the inventory: `void (uint8_t *inventory, const void *order, void *scratch)` | adds ammunition |
| table entry 30 of the inventory: `void (uint8_t *inventory, const void *pickup, uint32_t zero, uint32_t zero, void *scratch)` | gives a pick-up |
| table entry 115 of a weapon object: `int32_t (uint8_t *weapon object)` | query: how much ammunition it holds |

**The booster value** is the result of the game function at image 0x689d20 with `a0` = the address image 0x17c3b78, `a1` =
the effect's id, `a2` = the player record, `a3` = the address of a scratch of 8 bytes, or 0. It is a float: 0.0 when the
player has no such booster. A scratch is 0 before its first use. The game writes into it, and the call that gives the reward
gets the same scratch. It may be used again for the next value.

| Place | Type | Meaning |
|---|---|---|
| s +0x3d78 | u32 | switches; the value 0x10000 = no booster rewards |
| image 0x17cb3d0, 0x17cb3d8 | pointers | the player records of the up to two people on this PC |
| image 0x17d79f0 + 0x20 · user | s32 | kickback points of a person on this PC, by user number |
| record +0x10 | handle | the player's character |
| record +0x1e8 | u32 | user number |
| record +0x674 | u32 | player id of the player to whom this one is linked |
| character +0x520 | pointer | the inventory, may be null |
| weapon object +0x6ec | u32 | weapon id |
| weapon definition +0x58 | s32 | ammunition in one pick-up |
| S +0xe4 | u8 | kind of the newest kill |
| S +0xf0 | u8 | weapon number of the newest kill |

### 9.3 Giving ammunition, grenades and points

- **Ammunition**: table entry 29 of the inventory with an order of 0x10 bytes: weapon id (u32) at +0, amount (s32) at +4,
  zeros in the other 8 bytes. ext +0x2d94 +1.
- **A pick-up of grenades**: table entry 30 of the inventory with the block below, 0 and 0. ext +0x2d98 +1. The block is
  0xa0 bytes long, its address is a multiple of 16, and it is zero except for:

| Offset | Type | Value |
|---|---|---|
| +0x10 | 16 bytes | the 16 bytes at image 0x1402ac0 |
| +0x30 | 16 bytes | the same 16 bytes |
| +0x6c | u8 | 0xff |
| +0x78 | u32 | 0x0b8bd6d6 (the hand grenade) |
| +0x7c | s32 | how many |
| +0x90 | u8 | 0xff |

- **Kickback points**: the person's word becomes the old value plus the points, or 0 when that sum is negative.
  ext +0x2d9c +1, also when the points are 0.
- ext +0x2d90 counts the booster values that were asked for.
- "Whole part" means cut towards zero, as `f_to_int` does it.

### 9.4 Rules of `u3x_booster_kill`

The rewards go to the **linked player**: the one with the player id at `knp` +0x674. When there is none, when they do not
play on this PC, or when the switch "no booster rewards" is set, nothing happens and no value is asked for. Otherwise:

| Reward | Only when | Effect asked for | Scratch | Given |
|---|---|---|---|---|
| kickback points | `w` is the id of "net-kill-stealth" | 0x8e5e947e | none (0) | the whole part of the value, added to the points of the linked player's user number |
| grenades | the kill was with a grenade; the linked player has a character with an inventory | 0xfca72e93 | yes | when the whole part of the value is not 0: a pick-up of that many grenades |
| ammunition | the kill was not with a grenade; the linked player has a character with an inventory, a weapon in the hand, and that has a definition | 0x0a1b799a | yes | when the value is above 0.0: for the weapon in the hand, the whole part of (ammunition in one pick-up · value). The product is a single-precision float. An amount of 0 is given too |

The points do not depend on the character: a dead linked player gets them.

### 9.5 Rules of `u3x_weapon_boosters`

"The weapon" is the one of the newest kill in `S`. Nothing happens when the switch "no booster rewards" is set, or when
the killer has no character or no inventory.

| Weapon | Only when | Effect asked for | Given |
|---|---|---|---|
| 0x5136f850 | the kind of the newest kill is 1 | 0x966ccd32 | when the whole part of the value is above 0: that much ammunition for this weapon |
| 0xc92d29c1 | always | 0x966ccd32 | when the whole part of the value is above 0: that much ammunition for this weapon |
| the id of "net-kill-stealth" | always | 0x43d8284d | when the whole part g of the value is not 0: grenades. The player holds a grenade object (place 2) with ammunition above 0: g as ammunition for that object's weapon id. Otherwise: a pick-up of g grenades |
| the id of "net-kill-stealth" | the player carries a long gun and it has a definition | 0xed737cfb | when the whole part n of the value is not 0: ammunition for the long gun, n · (ammunition in one pick-up), as a 32-bit product |

All these values are asked for with a scratch. The two rewards of a stealth kill are independent of each other.

**Free in both functions:** the order of the rewards, one scratch or several, and whether a value is asked for when the
reward cannot be given for another reason of the same row ("only when").

### 9.6 Examples

Common start: Lina is record 0, user number 0, plays on this PC, has a character with an inventory; in the hand weapon id
0xaaaa with 30 in one pick-up; long gun 0xbbbb with 40 in one pick-up; the grenade object has the weapon id 0x0b8bd6d6
and holds 2. Kickback points 5. Stealth = the id of "net-kill-stealth" = 0xc58ae515.

`u3x_booster_kill`, the killer is record 1 and linked to Lina:

| No. | `flags`, `w` | Values | Difference | Result |
|---|---|---|---|---|
| 9.1 | 0, 0x11 | 0x0a1b799a: 0.35 | | ammunition (0xaaaa, 10) |
| 9.2 | 0, 0x11 | 0x0a1b799a: 0.0 | | nothing |
| 9.3 | 0, 0x11 | 0x0a1b799a: 0.01 | | ammunition (0xaaaa, 0) |
| 9.4 | 0x20, 0x11 | 0xfca72e93: 2.0 | | a pick-up of 2 grenades |
| 9.5 | 0x20, 0x11 | 0xfca72e93: 0.9 | | nothing |
| 9.6 | 0, stealth | 0x0a1b799a: 1.0, 0x8e5e947e: 3.7 | | ammunition (0xaaaa, 30), kickback points 8 |
| 9.7 | 0, stealth | 0x8e5e947e: 3.0 | Lina's handle is not valid | kickback points 8 |
| 9.8 | 0, stealth | 0x8e5e947e: -9.0 | | kickback points 0 |
| 9.9 | 0, stealth | all 3.0 | Lina does not play on this PC | nothing |
| 9.10 | 0, stealth | all 3.0 | the switch is set | nothing |
| 9.11 | 0, stealth | all 3.0 | nobody has the linked player id | nothing |
| 9.12 | 0, 0x11 | 0x0a1b799a: 1.0 | nothing in the hand | nothing |
| 9.23 | 0, stealth | 0x8e5e947e: 3.0 | Lina is the second person on this PC (user number 1), whose points are 6; the linked player id is 0x1011 | that person's points 9, the first person's still 5 |

`u3x_weapon_boosters`, Lina is the killer:

| No. | Weapon, kind of the kill | Values | Difference | Result |
|---|---|---|---|---|
| 9.13 | 0xc92d29c1, 4 | 0x966ccd32: 5.9 | | ammunition (0xc92d29c1, 5) |
| 9.14 | 0x5136f850, 1 | 0x966ccd32: 5.0 | | ammunition (0x5136f850, 5) |
| 9.15 | 0x5136f850, 2 | 0x966ccd32: 5.0 | | nothing |
| 9.16 | 0xc92d29c1, 4 | 0x966ccd32: -5.0 | | nothing |
| 9.17 | stealth, 1 | 0xed737cfb: 2.0, 0x43d8284d: 1.0 | | ammunition (0xbbbb, 80) and ammunition (0x0b8bd6d6, 1) |
| 9.18 | stealth, 1 | 0x43d8284d: 3.0 | the grenade object holds 0 | a pick-up of 3 grenades |
| 9.19 | stealth, 1 | 0x43d8284d: 3.0 | there is no grenade object | a pick-up of 3 grenades |
| 9.20 | stealth, 1 | 0xed737cfb: 2.0, 0x43d8284d: 1.0 | no long gun | ammunition (0x0b8bd6d6, 1) |
| 9.21 | stealth, 1 | all 3.0 | the switch is set | nothing |
| 9.22 | stealth, 1 | all 3.0 | no inventory | nothing |

---

## 10. `u3x_category_medals`: medals by kind of weapon

### 10.1 Purpose

After a kill the game wants to know how many kills the killer has with this kind of weapon, how many with sniper rifles,
how many in a row, and so on. Medals and missions react to these numbers. The same count decides about a booster: every
third (or fifth) kill with pistols or long guns gives some ammunition back.

### 10.2 Interface

`extern "C" U3X_FN void u3x_category_medals(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, const uint8_t *info, int team_mode);`

`s` = the helper's state object, `S` = the game's score object, `knp` = the killer's player record, `info` = the message
about the kill, `team_mode` not 0 = a co-op kind of match.

| May call | Meaning |
|---|---|
| `extern "C" uint8_t *u3x_weapon_definition(uintptr_t base, uint32_t weapon);` | query: the weapon's definition or null |
| `extern "C" uint32_t u3h_kr_statw(uintptr_t base, uint32_t index);` | query: the weapon id for a weapon number of a kill entry |
| `extern "C" uint32_t u3h_crc_sid(const char *text);` | query: the id of a name |
| `extern "C" void u3h_kr_stat(uintptr_t base, void *s, uint32_t event, uint32_t number, uint8_t *record);` | tells the game an event with a number, for a player. It does not change what this function reads |
| the game's weapon data, image 0xd415e0: `uint8_t *(uint32_t weapon)` | query: the data or null |
| `extern "C" uint32_t u3x_float_call(uintptr_t function, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);` | with the function image 0x689d20, `a0` = the address image 0x17c3b78, `a1` = an effect's id, `a2` = the player record, `a3` = the address of 8 bytes that are 0: the player's value for a booster effect, as the bit pattern of a float (0.0 = no such booster). The game writes into the 8 bytes |
| table entry 29 of the inventory: `void (uint8_t *inventory, const void *order, void *scratch)` | adds ammunition. The order is 0x10 bytes: weapon id (u32) at +0, amount (s32) at +4, zeros behind. `scratch` = the 8 bytes from the booster value |

| Place | Type | Meaning |
|---|---|---|
| s +0x3d78 | u32 | switches; the value 0x10000 = no booster rewards |
| info +0x30 | u32 | the killer's player id |
| info +0x38 | u32 | **the weapon** of this kill |
| S +0xe0 | u32 | number of kill entries |
| S +0xe4 + 0x28 · i | 0x28 bytes | kill entry i; 0 is the newest |
| entry +0x02 | u16 | the killer's player id (low 16 bits) |
| entry +0x04 | u16 | the victim's player id (low 16 bits) |
| entry +0x06, +0x07 | s8, s8 | team of the killer, team of the victim |
| entry +0x0c | u8 | weapon number |
| entry +0x25 | u8 | not 0 = this entry does not count |
| weapon definition +0x08 | u32 | category |
| weapon data +0x00 | pointer | tuning, may be null |
| weapon data +0x20 | s32 | not 0 = a power weapon |
| tuning +0x04 | s32 | ammunition in one pick-up |
| tuning +0x17c | s32 | 4 = a sniper rifle |
| image 0x17cb3d0, 0x17cb3d8 | pointers | the player records of the up to two people on this PC |
| knp +0x10 | handle | the killer's character |
| character +0x520 | pointer | the inventory, may be null |

### 10.3 What is counted

When both teams in the newest entry are the same, the function does nothing at all.

- **An own kill** is an entry that counts, with the killer id of `info` (low 16 bits) and two different teams.
- **An own death** is an entry that counts, is no own kill, and has the killer id of `info` as its victim.
- **A sniper kill** is an own kill with a sniper rifle; the weapon has data with a tuning of type 4.
- **A power kill** is an own kill with a power weapon.
- **The sniper run** is the number of sniper kills that are newer than the newest own death and newer than the newest own
  kill that is no sniper kill.

Other entries (other players' kills, team kills, entries that do not count) change none of these numbers and do not end
the run. All entries from 0 to the number at S +0xe0 are looked at.

### 10.4 Events

Each event goes out once when its condition holds, also with the number 0. The order is free.

| Event (id of this name, or number) | Condition on the weapon of `info` | Number |
|---|---|---|
| 0xa828aa55 | it is 0x159df996 | 1 |
| 0xcc5567c6 | it is 0x33e29a1b | own kills with this weapon |
| "net-kill-propane" | it is the id of "propane" | 1 |
| "net-power-weapon-kills" | it is a power weapon | power kills |
| "net-sniper-kills" | it is a sniper rifle | sniper kills |
| "net-sniper-streak" | it is a sniper rifle | the sniper run |
| the name of its category, see below | its category has a name | own kills with weapons of this category |

| Category | 0 | 1 | 2 | 3 | 4 | 5 | other, or the weapon has no definition |
|---|---|---|---|---|---|---|---|
| Name | "net-kill-pistol" | "net-kill-longgun" | "net-kill-grenade" | none | "net-kill-turret" | "net-kill-heavy" | none |

### 10.5 Ammunition for every third or fifth kill

All of this must hold:

- the weapon's category is 0 or 1, and the number of own kills of this category is a multiple of 5 when `team_mode` is not
  0, or of 3 when it is 0 (0 is a multiple too);
- the switch "no booster rewards" is not set;
- the killer plays on this PC, and has a character with an inventory;
- the weapon has data with a tuning, and is no power weapon;
- the value of the booster effect "ammo-award" (the id of this name) is above 0.0.

Then the inventory gets ammunition for this weapon: the whole part (cut towards zero) of (tuning +4 · value), where the
product is a single-precision float. ext +0x2d94 +1. An amount of 0 is given too.

The value is not asked for when one of the first two points or "plays on this PC" does not hold; for the others that is
free. ext +0x2d90 counts how often it was asked for.

### 10.6 Examples

| Weapon | Id | Category | Data |
|---|---|---|---|
| P | 0x100 | 0 | tuning: 12 in one pick-up |
| L | 0x200 | 1 | tuning: 30 in one pick-up |
| Z | 0x300 | 1 | sniper rifle, 5 in one pick-up |
| H | 0x400 | 5 | power weapon |
| N | 0x500 | no definition | none |

Lina (player id 0x11) is the killer, plays on this PC and has an inventory. The value of "ammo-award" is 0 unless the
table says otherwise. Entries from the newest to the oldest: "Z" = Lina killed an enemy with Z; "D" = an enemy killed
Lina; "(P)" = an own kill that does not count; "team" = Lina killed a team mate with P; "x" = another player's kill with
P. `team_mode` is 0.

| No. | Weapon of `info` | Entries | Difference | Result |
|---|---|---|---|---|
| 10.1 | Z | Z Z x team (P) Z P Z D | | "net-sniper-kills" 4, "net-sniper-streak" 3, "net-kill-longgun" 4 |
| 10.2 | Z | Z D Z | | "net-sniper-kills" 2, "net-sniper-streak" 1, "net-kill-longgun" 2 |
| 10.3 | P | P L P | | "net-kill-pistol" 2 |
| 10.4 | H | H H P | | "net-power-weapon-kills" 2, "net-kill-heavy" 2 |
| 10.5 | N | N N | | nothing |
| 10.6 | P | team P P | | nothing |
| 10.7 | Z | Z N Z | | "net-sniper-kills" 2, "net-sniper-streak" 1, "net-kill-longgun" 2 |
| 10.8 | 0x159df996, no definition, no data | that weapon | | 0xa828aa55 1 |
| 10.9 | 0x33e29a1b, no definition, no data | that weapon, P, that weapon | | 0xcc5567c6 2 |
| 10.10 | "propane", category 2, no data | that weapon | | "net-kill-propane" 1, "net-kill-grenade" 1 |
| 10.11 | P | P P P | value 0.5 | "net-kill-pistol" 3, ammunition (0x100, 6) |
| 10.12 | P | P P P | value 0.5, `team_mode` 1 | "net-kill-pistol" 3 |
| 10.13 | L | L L Z L L | value 0.35, `team_mode` 1 | "net-kill-longgun" 5, ammunition (0x200, 10) |
| 10.14 | P | (P) | value 0.5 | "net-kill-pistol" 0, ammunition (0x100, 6) |
| 10.15 | P | P P P | value 0.5, Lina does not play on this PC | "net-kill-pistol" 3, the value is not asked for |
| 10.16 | P | P P P | value 0.5, the switch is set | "net-kill-pistol" 3, the value is not asked for |
| 10.17 | P | P P P | value 0.5, no inventory | "net-kill-pistol" 3 |

The ids of the names: "net-kill-pistol", for example, has the id that `u3h_crc_sid` gives for it. "ammo-award" has the id
0x314d02e8.

---

## 11. `u3x_coop_spectate`: a dead hunter picks a hunter AI

### 11.1 Purpose

In co-op matches with hunters a dead hunter does not wait. They watch the hunters that the game plays (AIs), step through
them with left and right, choose a class, and take the AI's place. This function does one frame of that. Its caller asks
for it in every frame in which the player is a dead hunter.

### 11.2 Interface

`extern "C" U3X_FN int u3x_coop_spectate(uintptr_t base, void *s, uint8_t *p, uint8_t *menu);`

`s` = the helper's state object, `p` = the player's record (never null), `menu` = the menu of the player's screen, may be
null. Result: 1 = the player watches an AI, 0 = not.

| May call | Meaning |
|---|---|
| `extern "C" uint32_t u3x_hunter_count(uintptr_t base);` | query: the number of AIs, 0..32 |
| `extern "C" int32_t u3x_hunter_id(uintptr_t base, uint32_t place);` | query: the id of the AI in a place, 0..number-1 |
| `extern "C" uint32_t u3x_hunter_index(uintptr_t base, int32_t id);` | query: the place of the AI with this id, or the number of AIs when it is not there |
| `extern "C" uint32_t u3x_pad_pressed(uintptr_t base, int32_t screen);` | query: the buttons pressed in this frame; 0x20 = right, 0x80 = left |
| `extern "C" uint32_t u3x_net_player_id(const uint8_t *record);` | query: the player's id |
| `extern "C" int u3x_menu_open(const uint8_t *menu);` | query: 1 = the menu is open; 0 for null |
| `extern "C" uint32_t u3x_menu_page(const uint8_t *menu);` | query: the page on top; 0 for null |
| `extern "C" void u3x_menu_show(uintptr_t base, uint8_t *menu, uint32_t page);` | opens the menu on a page. It can set the menu's user itself |
| `extern "C" int u3x_menu_back(uintptr_t base, uint8_t *menu, int silent);` | one page back: shows the page below |
| `extern "C" void u3x_menu_close(uintptr_t base, uint8_t *menu);` | closes the menu |
| `extern "C" int u3h_cam_fixed(uintptr_t base, void *s, uint8_t *p, int32_t number);` | gives the player a new camera at the place of the chosen AI (p +0x600), instead of the one they have |
| `extern "C" void u3x_camera_kill(uint8_t *p);` | ends the camera that the player has; does nothing when p +0x388 is no valid handle. The handle may stay valid until the next frame |
| `extern "C" int u3x_spawner_occupied(uintptr_t base, void *s, int32_t id);` | asks the game whether somebody stands in the AI's place; 0 = no (today it always says 0) |
| `extern "C" void u3x_send_spoiler(uintptr_t base, uint32_t player);` | sends the wish for the AI, see 11.4. It reads the player's record during the call |

| Place | Type | Meaning |
|---|---|---|
| image 0x17d1868 | s32 | state of the round; 2 = it runs |
| p +0x1e8 | s32 | the player's screen, 0 or 1 |
| p +0x388 | handle | the player's camera |
| p +0x5fd | u8 | 1 = the wish was sent |
| p +0x600 | s32 | the chosen AI's id, 0 = none |
| p +0x60c | u8 | not 0 = a class was picked |
| menu +0x2694 | s32 | the menu's user (screen) |

The class page has the id 0xd3a938b7.

### 11.3 Rules

**The round does not run, or there is no AI.** The result is 0 and the choice (p +0x600) becomes 0. If there was a choice
and the player's camera handle is valid, that camera is ended. If the class page is on top of the menu, the menu goes one
page back (`silent` 0) and is then closed; in this order, because going back shows a page. No camera is made.

**The round runs and there is an AI.** The result is 1.

*The choice.* When there is none, or the chosen AI is not there any more, the AI in place 0 is chosen, and the camera that
the player has (if its handle is valid) is ended.

*The menu.* At most one row applies:

| Class page on top | Menu open | Class picked (p +0x60c) | Wish sent (p +0x5fd) | What happens |
|---|---|---|---|---|
| yes | yes | any | any | the buttons: right chooses the AI in the next place, left the one in the place before; behind the last comes the first and the other way round. Right wins when both are pressed. The counter at ext +0x118 +1 for each step |
| any | no, `menu` is not null | no | any | the class page is opened; the menu's user is the player's screen when the function returns; the counter at ext +0x110 +1 |
| any | no, or `menu` is null | yes | no | the wish, but only when `u3x_spawner_occupied` for the chosen AI says 0: p +0x5fd = 1 and `u3x_send_spoiler` once with the player's id |
| every other case | | | | nothing |

`u3x_spawner_occupied` is asked only in the row of the wish. p +0x5fd is already 1 and the choice is final when the wish
is sent, because the message contains both. The mark stays 1 even if nothing could be sent; it is not cleared here.

*The camera.* `u3h_cam_fixed(base, s, p, 0)` is called when one of these holds:

- the player has no valid camera handle (looked at after an old camera was ended);
- the class page was opened in this frame;
- a button chose an AI in this frame, also when it is the same one again.

The last such call of the frame comes after the choice is final. One call is enough; earlier ones do no harm.

**Counters** (u32 at ext): +0x10c +1 in every frame in which the round runs and there is an AI; +0x134 = the number of
AIs, in every call; +0x130 = the choice at the end, when the result is 1.

### 11.4 The message

`u3x_send_spoiler` exists already and builds the message. It is the game's net message 0x5e; the PC that leads the match
reads it. This is what it takes from the player's record and what the values are here:

| Offset in the message | Type | Value |
|---|---|---|
| +0x08 | u8 | 0x5e |
| +0x14 | u32 | the player's id |
| +0x18 | u32 | p +0x608 (the class) |
| +0x1c | u32 | p +0x600 (the chosen AI) |
| +0x20 | u8 | p +0x5fd, so 1 |

### 11.5 Examples

Common start: the round runs; three AIs with the ids 501, 502, 503 in the places 0, 1, 2; the player's screen is 0, their
id 0x21, class 4; a valid camera; choice 502; no class picked; no wish sent; the menu is open with the class page on top.

| No. | Difference | Result | Effect |
|---|---|---|---|
| 11.1 | none | 1 | nothing changes; ext +0x10c +1, +0x134 = 3, +0x130 = 502 |
| 11.2 | right | 1 | choice 503, a camera for 503, ext +0x118 +1 |
| 11.3 | right, choice 503 | 1 | choice 501, a camera for 501 |
| 11.4 | left, choice 501 | 1 | choice 503, a camera for 503 |
| 11.5 | left and right | 1 | choice 503 |
| 11.6 | choice 0 | 1 | choice 501, the old camera is ended (its handle is still valid in this frame, so there is no new one yet) |
| 11.7 | choice 777 | 1 | like 11.6 |
| 11.8 | no valid camera | 1 | a camera for 502 |
| 11.9 | the menu is closed | 1 | the class page is opened, menu +0x2694 = 0, a camera for 502, ext +0x110 +1 |
| 11.10 | the menu is closed, a class is picked | 1 | place 502 is asked about; p +0x5fd = 1; one wish for player 0x21 |
| 11.11 | like 11.10, the wish was sent already | 1 | nothing; nobody is asked |
| 11.12 | like 11.10, somebody stands there | 1 | nothing is sent, p +0x5fd stays 0 |
| 11.13 | another page is on top, right is pressed | 1 | nothing changes |
| 11.14 | `menu` is null, a class is picked | 1 | like 11.10 |
| 11.15 | `menu` is null | 1 | nothing changes |
| 11.16 | the round does not run | 0 | page back, then menu closed; the camera is ended; choice 0; ext +0x134 = 3 |
| 11.17 | no AIs, choice 0, another page on top | 0 | nothing but ext +0x134 = 0 |
| 11.18 | one AI (501), choice 501, right | 1 | choice 501, a camera for 501, ext +0x118 +1 |
| 11.19 | right, the camera handle is not valid | 1 | the last camera is for 503 |

---

## 12. `u3x_native_npc_fight`: a melee hit on a story enemy

### 12.1 Purpose

In co-op a player can fight a story enemy (NPC) hand to hand. The level script then calls the command
"net-apply-npc-fight-damage" on every PC. This function is that command: the NPC takes the damage, the leading PC
remembers who did how much, and when the hit kills the NPC, the leading PC tells the others.

### 12.2 Interface

`extern "C" U3X_FN int64_t u3x_native_npc_fight(int32_t argc, uint64_t *argv, void *ctx);`

The result is always 0. The script gives four arguments, 8 bytes each; only the low 32 bits count:

| No. | Meaning |
|---|---|
| 0 | player id of the attacker (a number) |
| 1 | name id of the NPC (a name) |
| 2 | damage (a number, not negative) |
| 3 | name id of the attack (a name) |

A number that the script left out is 0. The two names are taken with the game's reader, because it reports a wrong script
to the game's log:

| May call | Meaning |
|---|---|
| reader set-up, image 0x11cc560: `void (void *reader, int32_t argc, uint64_t *argv, void *ctx, int32_t expected)` | fills a reader block of 0x28 bytes; `expected` = 4 |
| name argument, image 0x11cc9d0: `uint32_t (void *reader, uint32_t kind, uint64_t step)` | the argument at the reader's position as a name id, 0 when it is missing; moves the position one on. `kind` = the u32 at image 0x16f0ae0, `step` = the u64 at image 0x16f0ae8 (not 0 in the game) |
| `extern "C" uint32_t u3x_net_player_id(const uint8_t *record);` | query: the player id of a record |
| table entry 15 of the health part: `int32_t (uint8_t *part)` | query: the NPC's health |
| table entry 117 of the NPC: `uint8_t (uint8_t *npc)` | query: not 0 = dead |
| table entry 188 of the NPC: `void (uint8_t *npc, uint32_t damage)` | the NPC takes damage. It can die in this call |
| attacker's part, image 0x55cb20: `void (void *hit, uint8_t *attacker)` | writes into a hit block who attacked |
| kill message, image 0x6ae7a0, ten arguments, see 12.5 | tells the other PCs that this NPC was killed |

Reader block: u32 at +0x00 = number of arguments, pointer at +0x08 = the arguments, u32 at +0x10 = the position (number of
the next argument). It must be 1 when the NPC's name is taken and 3 when the attack's name is taken; when the script gave
fewer arguments, only the result 0 matters.

| Place | Type | Meaning |
|---|---|---|
| ext +0x21b0 | u64 | load address of the game image; 0 = not known yet. This function has no `base` parameter |
| image 0x17d5c61 | u8 | not 0 = multiplayer is active |
| image 0x17b4ca4 | s32 | network time |
| image 0x17d6420 | session | the match: room id (u64) at +0x18, own member id (u32) at +0x12e4, the leader's (u32) at +0x12e8 |
| image 0x17cb3f0 + 0x9c0 · i | record | player record i = 0..9 |
| record +0x10 | handle | the player's character |
| image 0x17d15bc | s32 | number of buckets in the table of NPCs |
| image 0x17d1580 | pointer | the buckets: one pointer each to a node, null = empty. May be null |
| node +0x00 | pointer | the next node, null = the last one |
| node +0x10 | u32 | name id of the NPC |
| node +0x18 | handle | the NPC |
| node +0x68 + 4 · k, k = 0..2 | u32 | place k: player id of an attacker, 0 = free |
| node +0x98 + 4 · k | u32 | place k: this attacker's damage so far |
| NPC +0x310 | pointer | its health part, may be null |
| NPC +0x70a | u8 | bit 0: its death was announced |

The bucket of a name: h modulo the number of buckets (unsigned), where h is the 32-bit FNV-1a hash (start 0x811c9dc5,
prime 0x01000193) of the name id's four bytes, lowest byte first. The table has one more pointer behind the last bucket;
it is the game's own mark and no node: when the search ends at this address, the NPC is not there.

### 12.3 When nothing happens

- The load address is not known, or multiplayer is not active: nothing is called at all.
- There is no player with this id among the ten records (the first one with the id counts; the id 0 is nobody), or they
  have no character; the NPC is not in the table, or its handle is not valid: the two names are read, nothing else.

### 12.4 Rules

"This PC leads" = the match has no room, or own and leader's member id are the same.

**The note (only on the PC that leads).** Of the three places of the NPC, the first one (0, 1, 2) that has the attacker's
id or is free counts. The attacker's place: its damage goes up by the damage (32 bits, wraps). A free place: it gets the
attacker's id and its damage becomes the damage. Are all three taken by others, nothing is noted. The note is written
before the NPC takes the damage, because the NPC can die from it and the game then looks at the notes. It is written also
when the NPC has no health part.

**The damage.**

| Health part | This PC leads | Damage compared with the health | The NPC |
|---|---|---|---|
| null | any | any | takes no damage |
| there | yes | any | takes the damage |
| there | no | damage is lower | takes no damage |
| there | no | damage is the same or higher | takes the damage |

The damage counts as an unsigned number, the health as a signed one. "Takes the damage": table entry 188 once with the
damage; `ea[46]` +1.

**The announcement.** When this PC leads, and the NPC was alive before it took the damage and is dead after it, the kill
message is sent once (12.5). After that bit 0 of NPC +0x70a is 1 (the other bits stay) and `ea[47]` is 1 higher.

### 12.5 The kill message

A hit block has 0x90 bytes and an address that is a multiple of 16. It is zero except for:

| Offset | Type | Value |
|---|---|---|
| +0x10, +0x14 | u32 each | 0x7fcccccc (a pattern that stands for "no value") |
| +0x4c, +0x6c | u32 each | 0x3f800000 (1.0) |

The function at image 0x55cb20 then writes the attacker's part into it. After that the function at image 0x6ae7a0 gets:

| Argument | Type | Value |
|---|---|---|
| 1 | u32 | name id of the attack |
| 2 | pointer | the attacker's character |
| 3 | pointer | the NPC |
| 4 | pointer | an s32 with the network time |
| 5 to 9 | u64 each | 0 |
| 10 | pointer | the hit block |

The game builds the network message from these values; the other PCs show the death by them.

### 12.6 Examples

Common start: multiplayer active, this PC leads, network time 7000. The attacker is player 0x21 (record 3) with a
character C. The NPC has the name 0x11223344, health 100, and is alive; its notes are empty. The table has 8 buckets.
Arguments: 0x21, 0x11223344, 40, 0x55667788. The hash of 0x11223344 is 0xce4211d5, so it is in bucket 5.

| No. | Difference | Result |
|---|---|---|
| 12.1 | none | place 0: player 0x21, damage 40; the NPC takes 40; `ea[46]` +1; no message |
| 12.2 | damage 100, the NPC dies | as 12.1 with 100; one kill message (0x55667788, C, NPC, time 7000, five zeros, hit block); NPC +0x70a bit 0; `ea[47]` +1 |
| 12.3 | place 0: player 0x33, 5; place 1: player 0x21, 7 | place 1: 47 |
| 12.4 | the places belong to 0x33, 0x34, 0x35 | no note; the NPC takes 40 |
| 12.5 | another PC leads | no note, the NPC takes nothing |
| 12.6 | another PC leads, damage 100, the NPC dies | no note; the NPC takes 100; `ea[46]` +1; no message, bit 0 stays 0 |
| 12.7 | no health part | place 0: player 0x21, 40; nothing else |
| 12.8 | the NPC is dead already | the note; the NPC takes 40; no message |
| 12.9 | player id 0 | nothing (the names are read) |
| 12.10 | nobody has the player id | nothing |
| 12.11 | the attacker has no character | nothing |
| 12.12 | the name is not in the table | nothing |
| 12.13 | two nodes in the bucket, the NPC is the second | like 12.1 |
| 12.14 | number of buckets 0, or no buckets | nothing |
| 12.15 | multiplayer is not active, or ext +0x21b0 is 0 | no call at all |
| 12.16 | the match has no room, own and leader's id differ | like 12.1 |
| 12.17 | another PC leads, health 0, damage 0 | the NPC takes 0 |
| 12.18 | the script gave only the first two arguments | place 0: player 0x21, damage 0; the NPC takes 0; no message |

---

## 13. Details

- Chapters 9 and 10: 0x20 in the flags of a kill and 0x10000 in the word at s +0x3d78 are single bits; the other bits of the two
  words do not matter.
- Chapter 10: the entries are 0 to number - 1; the number is used as it is stored, there is no other limit. The two teams of
  entry 0 are looked at even when the number is 0.
- Chapter 6: a service that is attached to a session always has its table; without one nobody is asked.
- Chapter 5: the address list has no number of used places. All 32 places are searched, the first one with the name counts.
- Chapter 12: `attacker` of the function at image 0x55cb20 is the attacker's **character**, the same pointer as argument 2 of
  the kill message, not the player record. The end mark of the table is the **value** stored behind the last bucket.
