# S19. Twelve functions of the menus and the HUD

The code: `../reimpl2/S19/part.cpp` (the thirteen blocks `menu-bits`; the first one holds what several chapters use), written
from this text only. The functions stand where they always stood: chapters 1 and 2 in `G34_party_members.md`, 3 in
`G37_find_game.md`, 4 in `G28_medals_records.md`, 5 and 10 in `G35_custom_game_start.md`, 6 in `S04_film_leftovers.md`, 7 in
`G04_film_hud.md`, 8 and 9 in `G47_hud.md`, 11 and 12 in `G33_publish_prompts.md`. They have nothing to do with each other. Each chapter stands
alone: it can be taken out and used without the others.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_i01_rows` | the party list shows the leader first, then the leader's team, then the others |
| 2 | `u3x_i01_row_colour` | every name in the party list has the colour of its team |
| 3 | `u3x_m04_info` | the menus for game type, map and variation offer what the game really has |
| 4 | `u3x_i02_bar` | the bars on the weapon pages (damage, range and so on) with the part a mod adds |
| 5 | `u3x_start_game` | the Start button of the lobby: checks, countdown, start |
| 6 | `u3x_k23_update` | the buttons under a running film can be chosen and pressed |
| 7 | `u3x_k26_cursor` | the pulsing glow behind the chosen film button |
| 8 | `g47a::draw_quads` | the progress ring round a marker or a counter |
| 9 | `u3x_mission_done` | "mission complete": the line on the HUD, the money, the mark in the profile |
| 10 | `u3x_elim_wait_text` | "waiting for new players" in Elimination |
| 11 | `u3x_hud_spotted` | the picture that says "you are spotted" |
| 12 | `u3x_native_disable_zipline` | a level script can stop a player from using ziplines |

Words used in every chapter:

- `base` is the load address of the game image. "image 0x..." means the address `base + 0x...`.
- A "query" only looks something up. Queries and reads of memory are free in number and order.
- Rules are outcomes. Any code with these outcomes is right, whatever its shape. Where an order matters, the chapter
  says so and why; everything else is free.
- "one higher" is about a diagnostic word: a u32 that only the maintainers read, which may wrap.
- `ext_eb()`, `u3h_ext()`, `GameCall`, `game_call`, `f_...`, `U3X_FN`, `U3X_RO` and `U3X_BSS` are explained in
  CONVENTIONS.h. There is no C library: the finished object file may want only the functions that the chapter names, and never
  `memset`, `memcpy`, `memmove` or `memcmp`, which the compiler puts in for copied or zero-filled blocks.

---

## 1. `u3x_i01_rows`: who stands where in the party list

### 1.1 Purpose

The lobby shows the members of the party in a box. A second player on one of the PCs has a row of their own, directly
below that PC's row. This function works out the list again; the code that draws the box and reacts to clicks reads it.

### 1.2 Interface

`extern "C" U3X_FN void u3x_i01_rows(uintptr_t base);`

It runs in the game thread. Nothing it calls looks at the list. What it may call, all of them queries:

| Function | Answer |
|---|---|
| `extern "C" void *u3h_i01_state(void);` | the address of the list (1.3) |
| `extern "C" uint8_t *u3x_i01_md(uintptr_t base, uint8_t *slot);` | the member's lobby data, or null when there is none yet. Also works for the stand-in (1.3), once its two fields are filled in |
| `extern "C" uint8_t *u3h_ec_find_np(uintptr_t base, const uint8_t *slot, int32_t user);` | the member's player in the running match, or null. `user` is 0 here |

### 1.3 Fields

The party session, at image 0x17dc298:

| Offset | Type | Meaning |
|---|---|---|
| +0x0018 | u64 | the room; 0 = this PC is in no party |
| +0x0680 + 0x120 i | slot | member slot i, i = 0 to 9 |
| +0x12e4 | u32 | this PC's member id |
| +0x12e8 | u32 | the leader's member id |

A slot (0x120 bytes): u8 at +0x25, not 0 = in use; u32 at +0x2c, the member id (no two used slots have the same); s32 at
+0x34, the connection, -1 = none.

Lobby data: u8 at +0x09, the team number; u8 at +0x19, not 0 = a second player plays on that PC.
A player in the match: s32 at +0x21c, the team, -1 = none yet.

The list:

| Offset | Type | Meaning |
|---|---|---|
| +0x000 | u32 | how many times the list was worked out |
| +0x004 | u32 | the number of rows of the last time |
| +0x030 | 10 addresses | the members shown, in order |
| +0x080 | u32 | the number of members shown |
| +0x084 | 20 u32 | the rows, from top to bottom. Bits 0 to 7: which member (0 = the first one at +0x030); bit 8 (0x100) set: the row of that member's second player |
| +0x0d4 | u32 | the number of rows |
| +0x0dc | 0x120 bytes | the stand-in: a slot for this PC while there is no party |

Everything else in the list belongs to other code and stays as it is.

### 1.4 Rules

Without a party the list has one member, the stand-in. All of its bytes are 0, except the member id (this PC's) and the
connection (-1). In a party the stand-in stays as it is.

In a party the members are the used slots, in this order:

| Place | Who |
|---|---|
| first | the leader |
| after that | everybody whose team value is the leader's team value |
| at the end | everybody else |

Members of one place keep the order of their slots.

| Team value of a member | When |
|---|---|
| 0 | neither of the rows below holds |
| the number in the lobby data | there is lobby data, and no player in the match, or that player has team -1 |
| the team of the player in the match | there is such a player and its team is not -1 |

- The two sources count differently: the lobby data begins with 1 for the first team, the match with 0. The values are
  compared as they are, without converting them (example D).
- If no used slot is the leader's, the value to compare with is 0 and nobody stands first.

The rows follow the members. Every member has one row. If the member's lobby data says that there is a second player, the
row with bit 8 comes directly below it. There is always room: 10 members with two rows are 20 rows.

At return the word at +0x000 is one higher and the one at +0x004 is the number of rows. What stands in the two tables
behind the counted entries does not matter.

### 1.5 Examples

"lobby 2" = lobby data with team number 2; "match 0" = a player in the match with team 0; "+2nd" = with a second player.
The letters are the members, numbered by their slot.

| | The party | Members shown | Rows |
|---|---|---|---|
| A | no party, no second player, own id 7 | the stand-in (id 7, connection -1) | 0 |
| B | no party, second player | the stand-in | 0, 0x100 |
| C | slot 0: a, lobby 2. Slot 1: b, leader, lobby 1. Slot 3: c, lobby 1 +2nd. Slot 4: d, no lobby data | b, c, a, d | 0, 1, 0x101, 2, 3 |
| D | slot 0: a, lobby 2. Slot 1: b, leader, lobby 1, match 0. Slot 2: c, lobby 1. Slot 3: d, lobby 0 | b, d, a, c | 0, 1, 2, 3 |
| E | slot 0: a, lobby 2. Slot 2: c, lobby 1, match 2. Slot 5: b, leader, lobby 2, match -1 | b, a, c | 0, 1, 2 |
| F | the leader's slot is not in use. Slot 0: a, lobby 2. Slot 1: d, lobby 0. Slot 2: c, lobby 1 | d, a, c | 0, 1, 2 |
| G | ten members, slot 9 is the leader, everybody lobby 1 +2nd | slot 9, then 0 to 8 | 0, 0x100, 1, 0x101, ... 9, 0x109 |
| H | a room, but no slot in use | nobody | none |

---

## 2. `u3x_i01_row_colour`: the colour of a row in the party list

### 2.1 Purpose

In the lobby of a custom game the names in the party list have the colour of their team. The menu asks for the colour of
one row at a time; this function answers.

### 2.2 Interface

```cpp
extern "C" U3X_FN void u3x_i01_row_colour(uintptr_t base, void *s, int32_t *event, uint8_t *m, int guest, uint32_t row);
```

| Parameter | Meaning |
|---|---|
| `s` | the state object; only handed on |
| `event` | the menu's question, an array of 32-bit words; the answer goes in there, too |
| `m` | the member's slot, in the party session or the stand-in (2.3) |
| `guest` | not 0 = the row of the second player on that member's PC |
| `row` | the number of the row, 0 to 19 |

It runs in the game thread. What it may call; all of them are queries, except for the text answer:

| Function | Answer |
|---|---|
| `extern "C" void u3h_set_text(int32_t *event, const char *text);` | puts a text into the answer. Only the address is kept, so the text has to stay (a `U3X_RO` array) |
| `extern "C" void *u3h_i01_state(void);` | the address of the party list (2.3) |
| `extern "C" uint8_t *u3x_i01_md(uintptr_t base, uint8_t *m);` | the member's lobby data, or null. u8 at +0x09: the team number, 0 = no team, 1 = team 0, 2 = team 1 and so on |
| `extern "C" uint32_t u3x_i01_colour(uintptr_t base, int32_t team);` | the colour of a team of the chosen match, red, green and blue in the lower 24 bits; the upper 8 bits can hold anything. 0 for a team outside 0 to 4 |
| `extern "C" uint8_t *u3x_np_by_id(uintptr_t base, uint32_t id);` | the player in the match with this member id, or null. s32 at +0x21c: the team, below 0 = none yet |
| `extern "C" uint8_t *u3x_netgame_cur(uintptr_t base, void *s);` | the record of the chosen match, or null. s32 at +0x0c: the game type |
| `extern "C" int u3x_pm_coop(uintptr_t base, void *s);` | not 0 = the chosen match is a co-op game |
| players in the party, image 0x7a2b10: `int32_t (void *party)` | how many players the party has, second players included. `party` = image 0x17dc298 |
| teams, image 0x7210a0: `int32_t (void *games)` | how many teams the chosen match has. `games` = image 0x17cb060 |

### 2.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17d603c | u32 | the menu mode; 2 = the lobby of a custom game |
| image 0x17d6420 | object | the session of the match: slot i (i = 0 to 9) at +0x680 + 0x120 i |
| slot + 0x00 | text | the member's name, ends with a 0 byte |
| slot + 0x25 | u8 | not 0 = the slot is in use |
| slot + 0x2c | u32 | the member id of the PC, always below 0x800; 0 = none, and no player has it |
| `event` word 1 | s32 | a number answer |
| `event` word 0xf | u32 | the colour answer |
| `event` word 0x16 | s32 | which colour is asked for; 2 = the team's |
| party list + 0x08, 0x0c, 0x20, 0x24 | four u32 | diagnostic words (2.5) |
| party list + 0x0dc | slot | the stand-in: stands for this PC while there is no party. A row belongs to the stand-in when `m` is this address |

### 2.4 Rules

| Menu mode | Co-op game with fewer than 2 players in the party | Word 0x16 | Lobby data | Answer |
|---|---|---|---|---|
| 2 | no | 2 | there | word 0xf: the colour (below) |
| 2 | no | 2 | none | none; the word at +0x20 is one higher |
| 2 | no | another number | any | none |
| 2 | yes | any | any | none |
| not 2 | any | any | any | the empty text, and word 1 becomes 0 |

"None" means that `event` stays as it is. Where the table does not say so, nothing else changes.

**The colour.** With a team t it is 0x80000000 plus the lower 24 bits of `u3x_i01_colour` of t; without a team it is
0x80000000. The team is, in this order of importance:

| Team | When |
|---|---|
| the team in the match | the PC has a player in the match, and that player has a team |
| the team of the lobby data | there is no team in the match, and the team number is not 0 |
| none | neither |

*The team in the match.* The first used slot of the match session with exactly the name of `m` leads to the member id, the
member id leads to the player (`u3x_np_by_id`). This player's team counts for both rows of the PC. The stand-in has no
player in the match.

*The team of the lobby data* is the team number less 1. For the second player's row it is the other team (1 for team 0, 0
for every other team) when all of this is true:

- the party has exactly 2 players (so both sit at this PC);
- the match has exactly 2 teams;
- the game type is 0, 1, 10, 18 or 19 or below 0, or no match is chosen.

### 2.5 Diagnostic words, when a colour was answered

| Party list | At return |
|---|---|
| +0x08 | one higher |
| +0x0c | bits 0 to 7: the team number of the lobby data. Bits 8 to 15: the team of the lobby data as used here (after "the other team"), 0xff = none. Bits 16 to 23: the team in the match, 0xff = none. Bits 24 to 31: `row` |
| +0x24 | the colour, as in word 0xf |

### 2.6 Examples

`u3x_i01_colour` gives 0x00ff4020 for team 0, 0x7f2040ff for team 1 and 0x12345678 for team 3. Menu mode 2, word 0x16 is 2,
no co-op game, 4 players in the party, 2 teams, game type 0, unless the row says otherwise.

| | The row | Word 0xf | +0x0c |
|---|---|---|---|
| A | row 0, number 1, no player in the match | 0x80ff4020 | 0x00ff0001 |
| B | row 2, number 2, player with team 0 | 0x80ff4020 | 0x02000102 |
| C | row 1, number 0, no player | 0x80000000 | 0x01ffff00 |
| D | row 1, number 0, player with team 1 | 0x802040ff | 0x0101ff00 |
| E | row 1, number 2, player with team -1 | 0x802040ff | 0x01ff0102 |
| F | row 1, second player, number 1, 2 players in the party | 0x802040ff | 0x01ff0101 |
| G | as F, number 2 | 0x80ff4020 | 0x01ff0002 |
| H | as F, game type 4 | 0x80ff4020 | 0x01ff0001 |
| I | as F, 3 players in the party | 0x80ff4020 | 0x01ff0001 |
| J | as F, 3 teams | 0x80ff4020 | 0x01ff0001 |
| K | as F, no match chosen | 0x802040ff | 0x01ff0101 |
| L | as F, the PC's player in the match has team 0 | 0x80ff4020 | 0x01000101 |
| M | as F, number 4 | 0x80ff4020 | 0x01ff0004 |
| N | row 0, number 4 | 0x80345678 | 0x00ff0304 |
| O | row 0, number 6 (`u3x_i01_colour` gives 0) | 0x80000000 | 0x00ff0506 |
| P | the stand-in, number 1; the match session has a slot with the same (empty) name whose player has team 1 | 0x80ff4020 | 0x00ff0001 |
| Q | row 0, number 1; the slot with the same name is not in use | 0x80ff4020 | 0x00ff0001 |

Without a colour answer: menu mode 1 gives the empty text and word 1 = 0; a co-op game with 1 player in the party, word
0x16 = 0, and a member without lobby data leave `event` alone.

---

## 3. `u3x_m04_info`: the maps of one game type, for the menus

### 3.1 Purpose

The menus "game type", "map" and "variation" are filled from the game's own table of matches. Every record of that table
is one match that can be played: a game type on a map, and often several of them for the same pair (the variations). This
function sorts the records of one game type: which maps it has, and which records belong to each map. The menus read the
result.

### 3.2 Interface

```cpp
extern "C" U3X_FN void u3x_m04_info(void *s, uint8_t *info, uint32_t type, const uint8_t *rec, int32_t n, uint8_t *hi);
```

| Parameter | Meaning |
|---|---|
| `s` | the state object; only handed on |
| `info` | the result for this game type, 0x488 bytes (3.3). It may still hold an older result |
| `type` | the game type |
| `rec`, `n` | the records, 0xd0 bytes each, and how many there are. 0 or less: none. Never more than 65,536 |
| `hi` | 48 x 8 bytes: the upper bytes of the record numbers (3.3). They may hold older values, too |

What it may call:

| Function | What it does |
|---|---|
| `extern "C" uint8_t *u3x_m04_map(void *s, uint32_t id);` | query: the entry of a map in the game's map table; null when the game does not know the map |
| `extern "C" volatile uint32_t *u3h_m04_diag(void);` | the diagnostic words of the menus |

### 3.3 Fields

A record: u32 at +0x04 the map's id, u32 at +0x0c the game type.
A map entry: u32 at +0x00 the map's id, u32 at +0x94, not 0 = the map is hidden and must not be offered.

The result:

| Where | Type | Meaning |
|---|---|---|
| `info` +0x00 | u32 | the game type |
| `info` +0x04 | u8 | how many maps are listed, 0 to 48 |
| `info` +0x08 + 0x18 j | address | map j: its map entry |
| `info` +0x10 + 0x18 j | u8 | map j: how many records it has, 1 to 8 |
| `info` +0x11 + 0x18 j + i | u8 | map j, record i (0 to 7): the lower 8 bits of the record's number |
| `hi` + 8 j + i | u8 | map j, record i: the upper 8 bits of the record's number |

A record's number is its place in the table at `rec`, beginning with 0.

### 3.4 Rules

- A map is listed once when at least one record has this game type and this map, the game knows the map, and it is not
  hidden.
- The maps stand in the order in which their first record of this game type comes in the table.
- There is room for 48 maps. The first 48 count; hidden and unknown maps take no room.
- The records of a map stand in the order of the table. Only the first 8 are listed, the others are left out.
- What is not covered by the two counts does not matter: bytes behind the last listed map or record may keep old values
  or get new ones, and nobody reads them.

| Diagnostic word | At return |
|---|---|
| 2 | higher by the number of maps listed |
| 5 | higher by the number of listed records whose number is 256 or more |

### 3.5 Examples

The game type asked for is 4. Map 10, 20 and 30 are known, 40 is hidden, 50 is unknown to the game. "4/20" is a record
with game type 4 and map 20.

| | The table, from record 0 | Maps listed, each with its record numbers | Word 2 | Word 5 |
|---|---|---|---|---|
| A | 4/20, 7/10, 4/10, 4/20, 4/20 | 20: 0, 3, 4. Then 10: 2 | +2 | +0 |
| B | 4/40, 4/50, 4/30, 4/40 | 30: 2 | +1 | +0 |
| C | 7/10, 7/20 | none | +0 | +0 |
| D | empty (n = 0 or -1) | none | +0 | +0 |
| E | ten times 4/10 | 10: 0 to 7 | +1 | +0 |
| F | 250 times 7/10, then ten times 4/30 | 30: 250 to 257 (lower bytes 250 to 255, 0, 1; upper bytes six times 0, then 1, 1) | +1 | +2 |
| G | 50 records of type 4, each with a map of its own, all known and shown | the first 48 maps, one record each: 0 to 47 | +48 | +0 |
| H | as G, but the maps of records 0 and 5 are hidden | the maps of the records 1 to 4 and 6 to 49 | +48 | +0 |
| I | G, and after it a record with the map of record 3 | as G, but map 3 has the records 3 and 50 | +48 | +0 |

Example A in bytes, with `info` full of 0xee before: +0x00 is 4, +0x04 is 2, +0x08 is the address of map 20's entry,
+0x10 is 3, +0x11 to +0x13 are 0, 3, 4, +0x20 is the address of map 10's entry, +0x28 is 1, +0x29 is 2. `hi` 0 to 2 and
8 are 0.

---

## 4. `u3x_i02_bar`: a bar on the weapon pages

### 4.1 Purpose

The weapon pages show what a weapon can do with bars. A bar has a dark track, a filled part for the weapon itself, and a
part in another colour for what the player's mods add. The game's list drawing knows the place and the colour of the bar
but does not draw it; this function does.

### 4.2 Interface

`extern "C" U3X_FN int u3x_i02_bar(uintptr_t base, const uint64_t *r, uint32_t *counters);`

The result is always 1. It is called in the drawing thread, in the middle of the game's list drawing. `r` is never null
and holds six processor registers of that code:

| Word of `r` | What it holds |
|---|---|
| 0 | address F, from which the values of the list drawing are found |
| 1 | address I of the list item |
| 2 | the red part of the bar's colour in bits 16 to 23 |
| 3 | blue in bits 0 to 7 |
| 4 | alpha in bits 8 to 15 |
| 5 | green in bits 8 to 15 |

The other bits of the words 2 to 5 mean nothing here.

| Place | Type | Meaning |
|---|---|---|
| F - 0x1eb0 | 4 floats | the bar's rectangle: x, y, width, height. Always wider than 4 and higher than 4 |
| F - 0x2060 | address | draw value 1 for "fill" |
| F - 0x2070 | address | draw value 2 for "fill" |
| I + 0x10 | u32 | the lower 16 bits: the weapon's value in percent. The upper 16 bits: the value with the mods in percent, 0 = no mods |

`counters` are eight diagnostic words (4.4). What the function may call:

| Function | What it does |
|---|---|
| named colour, image 0x5b9580: `void (float *colour, uint32_t id)` | writes the four parts r, g, b, a of one of the game's own colours. It multiplies the alpha by the number in float register 0 |
| fill, image 0x647470: `void (void *value1, void *value2, const float *rectangle, const float *colour)` | draws a filled rectangle: x, y, width, height and r, g, b, a. Both arrays are 16-byte aligned; they are read during the call only |
| `extern "C" uint32_t u3h_active_page(uintptr_t base);` | query: the id of the menu page that is shown |

**Float register 0.** When the function starts, this register still holds the number the list drawing was called with,
and that number must be the one for "named colour". So the call to "named colour" has two whole-number arguments only,
and nothing that could change the register comes before it: no `f_...` helper, no other call. Whole-number work and
reading memory are fine.

### 4.3 Rules

All parts are filled rectangles. "Inside" is the bar's rectangle without a frame of 2 on every side: x + 2, y + 2,
width - 4, height - 4.

| Part | Left edge | Width | Top and height | Colour |
|---|---|---|---|---|
| track | the bar's | the bar's | the bar's | the game's colour 0xb9f73e49 |
| weapon | inside | the weapon's value in percent of the inside width, but at least 1 | inside | the bar's colour, each part divided by 255 |
| mods | the right edge of the weapon part | (value with the mods - the weapon's value) in percent of the inside width | inside | red and green 0.8 times, blue 0.4 times the weapon part's, the same alpha |

| Weapon's value | Value with the mods | Parts drawn |
|---|---|---|
| 0 | any | track |
| 1 or more | not higher than the weapon's value (0 is one of these cases) | track, weapon |
| 1 or more | higher | track, weapon, mods |

- A value above 100 is not cut: 120 is 1.2 times the inside width.
- The track comes first, because the other parts lie on it. The weapon part and the mods part do not overlap; their order
  is free.
- When word 0 or word 1 of `r` is 0, nothing at all happens: no call, no counter.

Exactness: places and sizes within 0.01, colour parts within 0.0001. A width that is raised to 1 is exactly 1.

### 4.4 Diagnostic words

| `counters` | At return |
|---|---|
| 0 | one higher |
| 1 | one higher when the weapon part was drawn |
| 2 | one higher when the mods part was drawn |
| 3 | the word at I + 0x10 |
| 4 | the bar's colour: alpha in bits 24 to 31, red 16 to 23, green 8 to 15, blue 0 to 7 |
| 5 | one higher when the page is 0x35957e36 |
| 6 | one higher when the page is 0x6d627b29 |
| 7 | the id of the page |

### 4.5 Examples

The rectangle is (100, 50, 204, 20), so inside is (102, 52, 200, 16). The colour is red 255, green 204, blue 51, alpha 128,
that is (1, 0.8, 0.2, 0.502) for the weapon part and (0.8, 0.64, 0.08, 0.502) for the mods part.

| Word at I + 0x10 | Weapon, mods | Weapon part | Mods part |
|---|---|---|---|
| 0x004b003c | 60, 75 | (102, 52, 120, 16) | (222, 52, 30, 16) |
| 0x0000003c | 60, none | (102, 52, 120, 16) | - |
| 0x0028003c | 60, 40 | (102, 52, 120, 16) | - |
| 0x003c003c | 60, 60 | (102, 52, 120, 16) | - |
| 0x003c0000 | 0, 60 | - | - |
| 0x00640001 | 1, 100 | (102, 52, 2, 16) | (104, 52, 198, 16) |
| 0x00000078 | 120, none | (102, 52, 240, 16) | - |

With the rectangle (0, 0, 54, 10) and the word 0x00030001 the weapon part is (2, 2, 1, 6): 1 percent of 50 is 0.5 and is
raised to 1. The mods part is (3, 2, 1, 6).

The track is (100, 50, 204, 20) in every row above. Word 4 is 0x80ffcc33.

---

## 5. `u3x_start_game`: the Start button of the lobby

### 5.1 Purpose

The leader of a party presses Start in the lobby. When everything is fine, a popup counts down from 5 and the match
starts at its end. When something is wrong, the player stays in the lobby.

### 5.2 Interface

`extern "C" U3X_FN void u3x_start_game(uintptr_t base, void *s);`

`s` is the state object: a block with data and with addresses of game functions. The function runs in the game thread,
once per press. What it may call:

| Function | What it does |
|---|---|
| `extern "C" int u3x_party_guest(const uint8_t *party);` | query: not 0 = this PC is in a party that somebody else leads. Its argument is the party session, image 0x17dc298 |
| `extern "C" int u3h_onb_startmatch(uintptr_t base, void *s);` | "Find Game" online: not 0 = the press was meant for it and is dealt with |
| `extern "C" int u3h_m03_startmatch(uintptr_t base, void *s);` | the same for matchmaking without a server |
| `extern "C" void u3h_cg_commit_selection(uintptr_t base, void *s);` | makes the match chosen in the lobby the one to be played |
| `extern "C" void u3x_start_game_now(uintptr_t base, void *s);` | starts at once: no checks, no countdown |
| `extern "C" int u3x_mp_lan_or_online(uintptr_t base);` | query: not 0 = multiplayer runs, on a LAN or online |
| `extern "C" int u3x_start_checks(uintptr_t base, void *s);` | may this party play this match? 0 = no. It has shown the player a message then, and the reason is in the low byte of diagnostic word 6 |
| `extern "C" int u3x_lan_party_size(uintptr_t base);` | query: the number of players in the party |
| `extern "C" void u3x_start_prepare(uintptr_t base, void *s);` | gets the game ready for the start of a match |
| `extern "C" void u3x_pmsg_ps3(uintptr_t base, uint32_t type, const void *data, uint32_t length);` | sends a message to the PS3 consoles in the party |
| `extern "C" int u3x_popup_timed(uintptr_t base, void *s, uint32_t text, int seconds, uint32_t done, uint32_t cancel);` | opens the popup that counts down. `text` = text id; `done` and `cancel` = the actions for the end and for the cancel button. 0 = it could not be opened |
| the start function, at `s` + 824: `void ()` | lets the match begin |
| the lock function (5.3) | locks the party |
| `extern "C" uint32_t *u3h_cg_t0_ptr(void);` | the address of the start watch: a u32 with the clock of the last start; 0 = nothing to watch |
| `extern "C" void u3h_cg_log(const char *text, int32_t value);` | writes the text into the log, and behind it the value when that is 0 or more |

### 5.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17b4ba4 | u32 | the game clock, 300 per second |
| image 0x17d603c | u32 | the menu mode; 2 = the lobby of a custom game |
| image 0x1b68810 | u32 | the net state; 3 and 0xb = a match is being started |
| image 0x17dc298 + 8 | address | the party's connection object; may be null |
| image 0x17bd080 + 0x898 | address | the popup that is up, or null. u32 at +0x10 of a popup: its page id |
| image 0x17bd080 + 0x269a | u8 | "the countdown was cancelled" |
| `s` + 824 | address | the start function; may be null |
| `s` + 0x3d78 | u32 | lobby switches; 0x40 = no countdown |
| `u3h_ext()` + 0x2238 + 4 n | u32 | diagnostic word n |

The lock function: the first 8 bytes of the connection object are the address of a table of functions. Entry 8 of the
table (at +0x40) is `uint64_t (void *connection, void *party_session, int value)`; the value 1 locks the party, so that
nobody can come in while the match starts. The entry can be null.

The function remembers in a u32 of its own (`U3X_BSS`) at which clock it last began a countdown. In the beginning there was
none.

### 5.4 Whose press it is

| The situation | What happens |
|---|---|
| somebody else leads the party | the log line "guest", nothing else |
| `u3h_onb_startmatch` answers not 0 | nothing else |
| `u3h_onb_startmatch` answers 0, `u3h_m03_startmatch` not 0 | nothing else |
| both answer 0 | `u3h_cg_commit_selection`, once, and then 5.5 |

These calls do something, so their order matters: a guest's press reaches none of them, online comes before offline, and
the second one is only asked when the first one did not want the press. The match is chosen before 5.5 because everything in
5.5 is about the chosen match.

In every situation word 0 is one higher and the log line "pressed" is written, before any other line.

### 5.5 The custom game

"Ready" means: the start function is there, the menu mode is 2, and `u3x_mp_lan_or_online` says yes.
"Under way" means: this function began a countdown less than 9000 clock steps ago (30 seconds; a difference of u32
numbers), and the net state is 3 or 0xb.
"Counting" means: a popup is up and its page id is 0x453470dd.

| Switch 0x40 | Ready | Under way | Counting | `u3x_start_checks` | What happens |
|---|---|---|---|---|---|
| set | any | any | any | not asked | `u3x_start_game_now`, once |
| clear | no | any | any | not asked | nothing |
| clear | yes | yes | any | not asked | the log line "already" |
| clear | yes | no | yes | not asked | nothing |
| clear | yes | no | no | 0 | the log line "refused" |
| clear | yes | no | no | not 0 | the countdown (5.6) |

`u3x_start_checks` may only be asked where the table says so, and once, because it shows messages.

### 5.6 The countdown

All of this is done once, in any order, before the popup opens:

- the log line "passed";
- the start watch gets the game clock, or 1 when the clock is 0;
- the function remembers the clock for "under way";
- `u3x_start_prepare`;
- the lock function with the value 1, when there is a connection object and the entry is not null. Word 3 is one higher
  exactly then;
- `u3x_pmsg_ps3` with the type 0x114 and the length 0 (`data` is any address that is not null). The PS3 consoles show
  their own countdown when they get it;
- the "cancelled" byte becomes 0.

Then the popup: `u3x_popup_timed` with the text 0x73a73dd8, 5 seconds, done 0xe2707dbe, cancel 0xbf6ce4d5.

| The popup | Word 4 | Word 5 | The start function |
|---|---|---|---|
| opened | one higher | - | is not called here; the popup's action does that |
| could not be opened | - | one higher | is called at once |

### 5.7 Log lines

| Line | Text | Value |
|---|---|---|
| already | `already starting, net state ` | the net state |
| guest | `only the party leader can start (this PC is a party member)` | -1 |
| passed | `checks passed, countdown next; party size ` | the number of players |
| pressed | `Start pressed, net mode ` | the menu mode |
| refused | `a start check refused it (2 party too big, 3 too few players, 4 teams, 5 content): ` | the low byte of word 6 |

The texts are `U3X_RO` arrays. Those that show a value end with a space.

### 5.8 Examples

Unless the row says otherwise: a leader, both matchmaking functions answer 0, switches 0, ready, net state 0, no popup, the
checks say yes, 4 players, the connection object has a lock function, the clock is 50000, no countdown before.

| | Different | Calls that do something, in an order that is allowed | Words that change |
|---|---|---|---|
| A | - | commit, checks, prepare, lock (connection, party session, 1), message 0x114, popup | 0, 3, 4 |
| B | guest | - | 0 |
| C | online wants the press | online | 0 |
| D | offline wants the press | online, offline | 0 |
| E | switch 0x40, menu mode 0 | commit, start now | 0 |
| F | menu mode 1 | commit | 0 |
| G | no start function | commit | 0 |
| H | the checks say no, word 6 is 0x0304 | commit, checks; the log says 4 | 0 |
| I | the countdown popup is up | commit | 0 |
| J | another popup is up | as A | 0, 3, 4 |
| K | no connection object, or an empty entry | as A without the lock | 0, 4 |
| L | the popup cannot be opened | as A, then the start function | 0, 3, 5 |
| M | a second press 8999 steps after A, net state 0xb | commit; the log says "already", 11 | 0 |
| N | the same 9000 steps after A | as A | 0, 3, 4 |
| O | a second press 100 steps after A, net state 0 | as A | 0, 3, 4 |
| P | first press ever, clock 100, net state 3 | as A | 0, 3, 4 |
| Q | clock 0 | as A; the start watch holds 1 | 0, 3, 4 |

(Rows C to Q name the calls after "whose press it is" was asked; A, too, asks online and offline first.)

---

## 6. `u3x_k23_update`: the buttons under a running film

### 6.1 Purpose

While a recorded match is played back, a row of buttons lies under the picture: camera, pause, clips and so on. The player
goes left and right and presses the confirm button. This function keeps the row up to date, once per picture: which
buttons there are at the moment, which one is chosen, how visible the row is, and what a press does. Other code draws the
row from the same fields.

### 6.2 Interface

`extern "C" U3X_FN void u3x_k23_update(uintptr_t base, uint8_t *el);`

`el` is the row's record (6.3), at a multiple of 8. It runs in the drawing thread. What it may call:

| Function | What it does |
|---|---|
| `extern "C" int u3x_k23_rep(uintptr_t base, uint8_t *pad, uint32_t button);` | query: not 0 = this button acts in this picture. It does so when it is pressed, and again and again while it is held |
| `extern "C" void u3x_k23_action(uintptr_t base, uint32_t id);` | does what a button is for: sends its id to the menu. That can open a menu page at once |
| start sound, image 0x1007610: `void (void *sound, uint32_t id, uint32_t zero)` | gets a sound ready in the sound block |
| play sound, image 0x119b250: `void (void *sound, uint32_t zero)` | plays the sound of the block |
| `ext_eb()` (CONVENTIONS.h) | the diagnostic words |

The sound block is 0x200 bytes of the function's own, 0 in the beginning (`U3X_BSS`), always the same one.

### 6.3 Fields

The row's record:

| Offset | Type | Meaning |
|---|---|---|
| +0x000 | s32 | the chosen button: its number among the buttons that are shown, 0 = the first one, -1 = none |
| +0x004 | float | the place of the choice for the drawing; it follows the chosen button smoothly |
| +0x008 | u32 | an id that still has to be sent; 0 = none |
| +0x00c + 0x18 i | button | button i. u32 at +0 of a button: its id; u32 at +4: a second id that is sent later, or 0 |
| +0x15c | s32 | how many buttons there are. Only the first 14 count; 0 or less = none |
| +0x160 + 8 k | address | the k-th button that is shown |
| +0x1d0 | u32 | how many are shown |
| +0x1d4 | float | how visible the row is, 0 to 1 |
| +0x1d8 | u32 | a clock value that other code takes the age of the row from |

The game:

| Place | Type | Meaning |
|---|---|---|
| image 0x16e2fa0 | address | the pads. The pad used here lies 0x7e0 further; u32 at +0x94 = the buttons that went down in this picture, u32 at +0x9c = the buttons that are held |
| image 0x17b4ba4 | u32 | the game clock, 300 per second |
| image 0x17bd088 | u32 | not 0 = a menu page is open |
| image 0x1acab73 | u8 | not 0 = a screenshot is being taken |
| image 0x1b24b80 | address | the system settings. u8 at +0x39b4 is 1 when cross is the confirm button, else circle is |

Pad buttons: right 0x20, left 0x80, circle 0x2000, cross 0x4000.
The pads' address and the settings' address can be bad. `ptr_ok` tells.

### 6.4 Which buttons are shown

The state of the film:

| Name | Place | Type |
|---|---|---|
| width | image 0x18c6b58 | s32, the width of the picture |
| camera | image 0x17c5a10 | s32, the camera mode |
| film flag | image 0x17c3ec4 | bit 0 of a u32 |
| limits | image 0x17d1d10 and 0x17d1d11 | two u8; "limited" = at least one of them is not 0 |
| stopped | image 0x17c3571 and 0x17c3572 | two u8; "stopped" = the first one is not 0 and the second one is 0 |
| editing | image 0x17c5d00 | s32; "editing" = not 0 |

A button is shown exactly when its row says so. An empty field means that this state does not matter.

| Id | film flag | camera | limited | stopped | editing | width |
|---|---|---|---|---|---|---|
| 0x38231b34 | clear | | | | no | |
| 0x3cf5deed, the film flag set | set | | | | | |
| 0x3cf5deed, the film flag clear | clear | | | no | | |
| 0x516bfbb8 | clear | | | | yes | |
| 0x682c6868 | | | no | | no | |
| 0x806c9824 | clear | 2 | no | | | |
| 0x887c7d6e | clear | 0 | | | | |
| 0xa65c61ba | clear | | | | | |
| 0xbd8d7974 | | | | | no | |
| 0xc1f65aeb | | | | | | 1280 |
| 0xe8184ce8 | clear | | | yes | | |
| 0xff502160, not limited | clear | 1 | no | | | |
| 0xff502160, limited | clear | 2 | yes | | | |
| every other id | | | | | | |

The buttons that are shown keep their order.

### 6.5 What one update does

| Situation | What changes |
|---|---|
| a screenshot is being taken | +0x1d0 becomes 0 and `ext_eb()[202]` is one higher; nothing else |
| no screenshot, the pads' address is bad | only the shown buttons (+0x160, +0x1d0) and `ext_eb()[206]` |
| otherwise | everything below |

`ext_eb()[206]` is the number of buttons shown. Entries of +0x160 behind that number do not matter.

**Moving.** Only while cross is not held:

- The chosen button goes one to the right when 0x20 acts, one to the left when 0x80 acts; when both act it stays. The
  result is kept between 0 and the last button that is shown; without any button it is -1. This holds without a press, too:
  when buttons disappear, the choice moves to the last one.
- The place at +0x004 becomes the middle between its old value and the chosen button.
- When the number of the chosen button is now another one, there is a click: start sound (the sound block, 0xf57d53ce, 0),
  then play sound (the sound block, 0).
- An id at +0x008 that is not 0 is sent with `u3x_k23_action`, and +0x008 becomes 0.

**Visibility.** The value at +0x1d4 goes 30 percent of the way to its goal. The goal is 0 while a menu page is open, else
1. The clock value at +0x1d8 is the game clock, or 3000 less while a menu page is open.

**Pressing.** The confirm button is cross or circle, as the settings say; circle when their address is bad. A press
counts in the picture in which the button goes down, when the new visibility is at least 0.9:

| Is there a chosen button among the shown ones (0 to the last)? | What happens |
|---|---|
| yes | its id is sent with `u3x_k23_action`; +0x008 becomes its second id |
| no | `ext_eb()[205]` is one higher |

The chosen button is the one after the move of this picture. Pressing does not depend on "cross is not held".

**Orders that can be seen.** An id from +0x008 is sent before everything that depends on "a menu page is open", because it
can open one: then the row begins to fade in the same picture, and a press in this picture does not count any more. Its
place before the press also decides what +0x008 holds at the end (the second id of the pressed button).

Exactness: place and visibility within 0.0001. At visibilities closer than that to 0.9 a press may count or not.

### 6.6 Examples: buttons shown

Width 1280, all other states 0, unless the row says otherwise. The row's record has these 11 buttons, in this order:
0xc1f65aeb, 0xff502160, 0x806c9824, 0x887c7d6e, 0x682c6868, 0xe8184ce8, 0x3cf5deed, 0xa65c61ba, 0x38231b34, 0x516bfbb8,
0xbd8d7974. The table names them 1 to 11.

| State | Shown |
|---|---|
| - | 1, 4, 5, 7, 8, 9, 11 |
| camera 1 | 1, 2, 5, 7, 8, 9, 11 |
| camera 2 | 1, 3, 5, 7, 8, 9, 11 |
| camera 2, limited | 1, 2, 7, 8, 9, 11 |
| camera 1, limited | 1, 7, 8, 9, 11 |
| stopped | 1, 4, 5, 6, 8, 9, 11 |
| image 0x17c3571 and 0x17c3572 both 1 | 1, 4, 5, 7, 8, 9, 11 |
| editing | 1, 4, 7, 8, 10 |
| film flag set | 1, 5, 7, 11 |
| film flag set, stopped, editing | 1, 7 |
| width 1920 | 4, 5, 7, 8, 9, 11 |

### 6.7 Examples: one update

Three buttons that are always shown, with the ids 0x101, 0x102, 0x103 and the second ids 0, 0x202, 0. Clock 10000. The
visibility before is 1, no page is open, no button is held, circle confirms, nothing waits at +0x008, unless the row says
otherwise. "Place" is the value at +0x004; before the update it is the number of the chosen button.

| | Before | Chosen | Place | Calls | +0x008 |
|---|---|---|---|---|---|
| A | chosen 0 | 0 | 0 | - | 0 |
| B | chosen 0, right acts | 1 | 0.5 | click | 0 |
| C | chosen 2, right acts | 2 | 2 | - | 0 |
| D | chosen 1, left and right act | 1 | 1 | - | 0 |
| E | chosen 2, but the record has only one button now | 0 | 1 | click | 0 |
| F | chosen 0, the record has no button (+0x15c is 0 or -1) | -1 | -0.5 | click | 0 |
| G | chosen 0, right acts, cross is held, 0x202 waits | 0 | 0 | - | 0x202 |
| H | chosen 0, 0x202 waits | 0 | 0 | send 0x202 | 0 |
| I | chosen 1, cross confirms and goes down (it is held then, too) | 1 | 1 | send 0x102 | 0x202 |
| J | chosen 0, circle goes down, right acts | 1 | 0.5 | click, send 0x102 | 0x202 |
| K | chosen 0, circle goes down, 0x202 waits | 0 | 0 | send 0x202, then 0x101 | 0 |
| L | chosen 1, circle goes down, a page is open | 1 | 1 | - | 0 |
| M | chosen 1, circle goes down, visibility 0.5 | 1 | 1 | - | 0 |
| N | chosen 0, circle goes down, 0x202 waits, and sending 0x202 opens a page | 0 | 0 | send 0x202 | 0 |
| O | chosen 1, circle goes down, the settings' address is null | 1 | 1 | send 0x102 | 0x202 |
| P | chosen 1, cross goes down, circle confirms | 1 | 1 | - | 0 |
| Q | no button, chosen -1, circle goes down | -1 | -1 | -; `ext_eb()[205]` is one higher | 0 |

| | Visibility before | Page open | Visibility after | +0x1d8 |
|---|---|---|---|---|
| A | 1 | no | 1 | 10000 |
| L, N | 1 | yes | 0.7 | 7000 |
| M | 0.5 | no | 0.65 | 10000 |
| | 0 | no | 0.3 | 10000 |

With 15 at +0x15c, 14 are shown when all of them are always shown.

---

## 7. `u3x_k26_cursor`: the glow behind the chosen film button

### 7.1 Purpose

In the row of buttons under a running film a soft light lies behind the chosen button. It glides with the choice and gets
brighter and darker about every one and a half seconds.

### 7.2 Interface

```cpp
#ifndef R2_HAVE_FILMBARLAYOUT
#define R2_HAVE_FILMBARLAYOUT 1
struct FilmBarLayout { uint32_t width, left, baseline, top; };   // four floats as bit patterns
#endif
extern "C" U3X_FN void u3x_k26_cursor(uintptr_t base, const uint8_t *element, const FilmBarLayout *layout, uint32_t opacity);
```

`FilmBarLayout` is defined already where the function goes; the guard lets the part compile alone, too. Floats are handed
over as their bit patterns. What the function may call:

| Function | What it does |
|---|---|
| `extern "C" void u3x_k26_sprite(uintptr_t base, uint64_t image, uint32_t index, const uint32_t colour[4], uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t centred, uint32_t hud_flag);` | draws a picture, w wide and h high, tinted with the colour (r, g, b, a). `centred` 0: (x, y) is its upper left corner. `colour` is read during the call only |
| `extern "C" uint32_t u3h_sincos(uint32_t angle, uint32_t cosine);` | query: the cosine (`cosine` 1) or the sine (0) of an angle in radians |

### 7.3 Fields

| Place | Type | Meaning |
|---|---|---|
| `element` + 0x004 | float | the place of the choice, counted in buttons; 2.5 = half way between button 2 and button 3 |
| `element` + 0x1dc | u64 | the glow's picture, `image`. Not at a multiple of 8 |
| `element` + 0x1e4 | u32 | the glow's picture, `index` |
| `layout` left | float | x of button 0 |
| `layout` baseline | float | the lower line of the buttons |
| image 0x17b4ba4 | s32 | the game clock, 300 per second, never negative |

### 7.4 Rules

There is exactly one call, of `u3x_k26_sprite`:

| Value | What it is |
|---|---|
| picture | `image` and `index` of the glow |
| x | 3 left of the button's place. The buttons are 72 apart, the first one stands at `left` |
| y | 35 above the baseline |
| size | 70 wide, 70 high |
| `centred`, `hud_flag` | 0, 1 |
| colour | red 1, green 1, blue 0.8 |
| alpha | `opacity` times the strength |

The strength swings like a cosine between 0.7 and 0.4, evenly up and down, round the middle 0.55. It is 0.7 at the clock 0,
and one full swing takes 150 pi clock steps (471.24, about 1.57 seconds).

Exactness: x and y within 0.01; alpha within 0.001 up to the clock 300,000. At later clocks the swing has to go on
smoothly with the same period and the same limits; which point of it is reached at a certain clock does not matter then.

### 7.5 Examples

| Place | `left` | `baseline` | `opacity` | Clock | x | y | alpha |
|---|---|---|---|---|---|---|---|
| 0 | 352 | 600 | 1 | 0 | 349 | 565 | 0.7 |
| 2.5 | 352 | 600 | 1 | 0 | 529 | 565 | 0.7 |
| 3 | 100.5 | 576 | 0.5 | 0 | 313.5 | 541 | 0.35 |
| 0 | 352 | 600 | 1 | 118 | 349 | 565 | 0.5496 |
| 0 | 352 | 600 | 1 | 236 | 349 | 565 | 0.4 |
| 0 | 352 | 600 | 1 | 471 | 349 | 565 | 0.7 |
| 0 | 352 | 600 | 1 | 100 | 349 | 565 | 0.5853 |
| -1 | 352 | 600 | 0 | 50 | 277 | 565 | 0 |

---

## 8. `g47a::draw_quads`: the progress ring

### 8.1 Purpose

A ring round a marker in the world or round a counter on the HUD fills up while something goes on, for example while a
team takes a place. This function draws the filled piece of the ring as a chain of small four-cornered pieces with a round
picture on them.

### 8.2 Interface

```cpp
namespace g47a {
U3X_FN bool draw_quads(uintptr_t b, uint32_t rin, uint32_t rout, uint32_t p, int32_t n, uint32_t depth, uint32_t x,
                       uint32_t y, const uint8_t *desc, const uint32_t *col);
}
```

It is a C++ function of that namespace. The existing code there calls it once per ring and picture; `g47a` holds other
names of the project, so private names of the new code belong into a nested namespace of their own.

| Parameter | Meaning |
|---|---|
| `b` | the load address of the game image (`base`) |
| `rin`, `rout` | the inner and the outer radius of the ring, floats; 0 < `rin` < `rout` |
| `p` | how far the ring is filled, float, 0 or more; 1 = once round |
| `n` | how many pieces, 1 to 512 |
| `depth` | a float that is only handed on |
| `x`, `y` | the middle of the ring, floats |
| `desc` | the picture: u64 at +0, u32 at +8 |
| `col` | red, green, blue, alpha, floats |

The result: true = drawn, false = the picture is not there. What it may call:

| Function | What it does |
|---|---|
| picture handle, image 0x11b89b0: `uint64_t (uint64_t key, uint32_t index)` | query: the handle of the picture with the two values of `desc`; 0 = not there |
| draw piece, image 0xe42310: `void (const uint64_t *context, const uint64_t *picture, const uint32_t *corners)` | draws one piece with four corners. Everything is read during the call only |
| `uint32_t u3h_sincos(uint32_t angle, uint32_t cosine);` (`extern "C"`, declared there already) | query: the cosine (`cosine` 1) or the sine (0) of an angle in radians, all of them floats as bit patterns |

The words of "draw piece":

| Block | Content |
|---|---|
| `context` | six u64, all 0 |
| `picture` | four u64: the handle, 0, 0, 0 |
| `corners` | 68 u32, 16-byte aligned: four corners of 16 words each, then `depth`, 0, 0, 0 |

| Word of a corner | Content |
|---|---|
| 0, 1 | x, y on the screen |
| 2 | 0 |
| 3, 4 | the place in the picture, both 0 to 1 |
| 5, 6, 7 | 0 |
| 8, 9, 10 | red, green, blue of `col` |
| 11 | the alpha of `col` times the float at image 0x16eafe0 (how visible the first player's screen is) |
| 12 to 15 | 1.0 each |

### 8.3 Rules

A place on the ring is named by its angle a: the point (x + r cos a, y + r sin a) for the radius r.

- The filled part begins at a = pi / 2 and goes on towards larger angles for `p` times 2 pi.
- It is cut into `n` pieces of the same angle, without gaps. There is one "draw piece" for each of them, in any order.
- A piece has two corners on the inner radius and two on the outer one, at its first and at its last angle. In the
  block the corners go round the piece: neighbours in the block (and the last and the first) are neighbours in the piece.
  In an order that begins with (inner, first angle) the next one is (outer, first angle), then (outer, last angle), then
  (inner, last angle). It may begin with any of the four, but goes round in this direction.
- The picture is a ring, too, round the middle of the picture, (0.5, 0.5). A corner at the angle a lies in the picture at
  (0.5 + t cos a, 0.5 + t sin a). For the outer corners t is 0.45, for the inner ones 0.45 `rin` / `rout`.
- Without a handle nothing is drawn.

Exactness: x and y within 0.02 for radii up to 200, the places in the picture and the alpha within 0.0005.

### 8.4 Examples

`rin` 24, `rout` 33, middle (100, 200), colour (1, 0.5, 0.25, 0.8), the float at image 0x16eafe0 is 0.5. The alpha of all
corners is 0.4. t of the inner corners is 0.32727.

| | `p` | `n` | Pieces |
|---|---|---|---|
| A | 0.25 | 1 | one, from pi / 2 to pi |
| B | 1 | 4 | four: from pi / 2, pi, 3 pi / 2 and 2 pi, a quarter each |
| C | 0 | 10 | ten, all of them without an area at pi / 2 |
| D | 0.5 | 20 | twenty, 9 degrees each |
| E | 0.5, no handle | 20 | none; the result is false |

Example A, the four corners:

| Corner | x, y | Place in the picture |
|---|---|---|
| inner, first angle | 100, 224 | 0.5, 0.82727 |
| outer, first angle | 100, 233 | 0.5, 0.95 |
| outer, last angle | 67, 200 | 0.05, 0.5 |
| inner, last angle | 76, 200 | 0.17273, 0.5 |

---

## 9. `u3x_mission_done`: a mission is complete

### 9.1 Purpose

A player has "missions": small tasks with a reward. When one is complete, a line on the HUD says so. The simple missions pay
money, again and again. The others unlock a booster, once, and the line shows the booster with its picture. The mission
gets its mark in the profile.

### 9.2 Interface

`extern "C" U3X_FN void u3x_mission_done(uintptr_t base, const uint8_t *trk, const int32_t *def);`

`trk` is the mission tracker, `def` the record of the completed mission; neither is null. The function runs in the game
thread. What it may call:

| Function | What it does |
|---|---|
| `extern "C" int u3x_ms_hud(uintptr_t base, int user, const char *line, uint32_t type, int32_t level, const uint32_t *icon);` | queues a line for the HUD of player `user`. 1 = queued, 0 = no room, or longer than 127 characters. `icon` = three u32 (9.5). All of it is copied |
| `extern "C" const char *u3x_ms_text(uintptr_t base, uint32_t id);` | query: the text of a text id in the player's language, never null |
| number as text, image 0xf32080: `void (char *buffer, int32_t size, int32_t value)` | writes a number the way the player's language writes it (with separators) |
| fill in a text, image 0xf32bd0: `void (void *texts, char *buffer, int32_t size, uint32_t id, const char *a, const char *b, const char *c)` | writes the text `id` with its open places filled with `a`, `b` and `c`. `texts` = image 0x17026b8. It writes at most `size` bytes with the 0 byte |
| give money, image 0x660fb0: `void (void *null, int32_t user, int32_t amount)` | the player gets the money. The first argument is null |
| booster, image 0x687d30: `const uint8_t *(void *table, uint32_t id)` | query: the record of a booster, or null. `table` = image 0x17c3b40. Only allowed while the u32 at image 0x17c3b6c is not 0 (the table is there) |

### 9.3 Fields

| Place | Type | Meaning |
|---|---|---|
| `trk` + 0x1004 | s32 | the player, 0 or 1. Any other number: nobody |
| `def` + 0x00 | u32 | the mission's id |
| `def` + 0x04 | u32 | text id of its name |
| `def` + 0x1c | s32 | its level, L |
| `def` + 0x24 | s32 | the money |
| `def` + 0x34 | u32 | the booster's id |
| booster + 0x08 | u32 | text id of the booster's name |
| booster + 0x28 | u32 | the id of its picture |
| image 0x17dd610 | address | the profiles, 0x7b00 bytes each, player 0 first; null = none |
| profile + 0x0ecc | 0x80 bytes | the marks: mission m has bit m % 8 of byte m / 8. Only the ids below 0x400 have one |
| profile + 0x0f4c | u32 | progress of the active mission |
| profile + 0x1864 | u32 | id of the active mission |
| profile + 0x1868 | u32 | start time of the active mission |
| image 0x1b24bc8 | address | the pictures of the HUD, or null. +0x20 = address of the first table, +0x28 = address of the second table, each may be null |

A table of pictures: u16 at +2, how many entries; u64 at +8, the address of the entries (may be null). An entry has 0x28
bytes; u32 at +8 is the id of the picture.

### 9.4 Rules

"Marked before" means: the mission's bit was set when the function was called. An id from 0x400 on is never marked.

| Mission | Marked before | Its booster | HUD line | Money | Mark after |
|---|---|---|---|---|---|
| id below 0x100 | any | not looked at | money line | yes, every time | set |
| 0x100 to 0x3ff | no | known | booster line | no | set |
| 0x100 to 0x3ff | no | not known | none | no | set |
| 0x100 to 0x3ff | yes | known | none | no | still set |
| 0x100 to 0x3ff | yes | not known | none | no | still set |
| 0x400 or more | - | known | booster line | no | there is none |
| 0x400 or more | - | not known | none | no | there is none |

"Known" means that the booster table is there and has a record for the id.

- When the mission was not marked before and is the active one (profile + 0x1864), the three fields of the active mission
  become 0.
- A line that finds no room is lost. Money and mark do not depend on it.
- When the player is not 0 or 1, or there are no profiles, nothing happens except for the diagnostic words 0 and 4.
- `def` and the profile belong to the game thread; nothing that is called here changes them.
- No order has to be kept.

### 9.5 The lines

| | Money line | Booster line |
|---|---|---|
| text | text 0xc423e4f5 with the mission's name as `a`, the money written by "number as text" as `b`, null as `c` | text 0x065ba916, filled in by us (below) |
| `type` | 0 | 0x2e |
| `level` | 0 | L + 1 |
| `icon` | 0, 0, 0xffffffff | the booster's picture (below) |

The number needs up to 0x20 bytes with its 0 byte. A line has up to 0x80 bytes with its 0 byte.

The text 0x065ba916 has the marks `[A]`, `[B]` and `[TEXT]`, each at most once and in any order:

| Mark | What stands there instead |
|---|---|
| `[A]` | the number L + 2 in decimal, without separators, with a "-" when it is below 0 |
| `[B]` | `0` |
| `[TEXT]` | the booster's name. What the name contains is not looked at any more |

A mark that is not in the text is simply missing. A line that is handed over has at most 127 characters. The real lines are
far shorter. When the text `0x065ba916`, or the line with some or all of its marks filled in, is longer than 127
characters, the line is cut somewhere at its end; which of the last characters stay is open.

The booster's picture, three u32:

| Word | Value |
|---|---|
| 0 | the id of the picture |
| 1 | 1 when the second table has it, or when there are no HUD pictures at all (image 0x1b24bc8 is null); else 0 |
| 2 | the number of its first entry in the table that word 1 names, 0xffffffff when no table has it |

The second table comes first: a picture that both have is taken from the second one.

### 9.6 Diagnostic words

At `u3h_ext()` + 0x2da0:

| Word | At return |
|---|---|
| 0 | one higher |
| 1 | one higher when a money line was queued |
| 2 | one higher when a booster line was queued |
| 3 | one higher for ids below 0x400, except in the row "0x100 to 0x3ff, yes, known" of 9.4 |
| 4 | the mission's id |
| 5 | higher by the money that was paid |
| 6 | one higher in the row "0x100 to 0x3ff, yes, known" of 9.4 |

Words 3, 5 and 6 stay when nothing happens (no player, no profiles). `u3x_ms_hud` counts in word 7 by itself.

### 9.7 Examples

Player 0; the money is 1500 and "number as text" writes `1,500`; L = 3; text 0x065ba916 is `Level [A]: [TEXT] ([B])`; the
booster is known, its name is `Cloak`, its picture 0x77 is entry 2 of the second table.

| | Id | Marked before | Line queued | Money paid | Marks byte, before and after |
|---|---|---|---|---|---|
| A | 0x12 | no | money line: name, `1,500` | 1500 | profile + 0xece: 0x00, 0x04 |
| B | 0x12 | yes | the same | 1500 | 0x04, 0x04 |
| C | 0x103 | no | `Level 5: Cloak (0)`, type 0x2e, level 4, icon 0x77, 1, 2 | - | profile + 0xeec: 0x80, 0x88 |
| D | 0x103 | yes | - | - | 0x88, 0x88 |
| E | 0x103, booster not known | no | - | - | 0x80, 0x88 |
| F | 0x400 | - | as C | - | no byte changes |
| G | 0x3ff, player 1 | no | as C, for player 1 | - | profile of player 1 + 0xf4b: 0x00, 0x80 |
| H | 0x12, player 2 | - | - | - | no byte changes |

In A, when 0x12 was the active mission, the fields +0xf4c, +0x1864 and +0x1868 are 0 after it; in B they stay.

More pictures, id 0x77 again: only the first table has it, as entry 5: 0x77, 0, 5. No table has it: 0x77, 0, 0xffffffff.
There are no HUD pictures: 0x77, 1, 0xffffffff.

A booster with the name `[A]` and L = -5 gives `Level -3: [A] (0)`.

---

## 10. `u3x_elim_wait_text`: "waiting for new players"

### 10.1 Purpose

In Elimination a match can stop for a moment because somebody new is coming in. The players then read "waiting for new
players" on the HUD. The leader's PC decides about the pause and tells the others. This function takes that news in and
keeps the text up for as long as the pause lasts.

### 10.2 Interface

`extern "C" U3X_FN void u3x_elim_wait_text(uintptr_t base);`

It is called in the game thread, again and again during a match. What it may call:

| Function | What it does |
|---|---|
| `extern "C" volatile uint8_t *u3h_elim_received(void);` | the address of the flag "the leader has told us about the pause" |
| `extern "C" volatile uint8_t *u3h_elim_send(void);` | the address of the flag "we still have to tell the others" |
| `extern "C" void u3x_elim_wait_set(uintptr_t base);` | begins the pause on this PC (the pause flag, 10.3, is set after it) and sets the flag "we still have to tell the others" |
| `extern "C" int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *first_bytes);` | query: does the game's code at this place begin with these 12 bytes (24 hex digits, a `U3X_RO` array)? |
| text, image 0xf32ae0: `const char *(void *texts, uint32_t id)` | query: the text of a text id, or null. `texts` = image 0x17026b8 |
| copy text, image 0x139c740: `char *(char *to, const char *from, uint64_t size)` | the C library's `strncpy` |

The last two are only called when `u3h_mp_code_is` agrees for both of them:

| Function | First bytes |
|---|---|
| image 0xf32ae0 | `554889e541565389f34989fe` |
| image 0x139c740 | `ff25826c3400681a000000e9` |

### 10.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17b4ba4 | u32 | the game clock |
| image 0x17cb3b4 | u8 | the pause flag; not 0 = the match waits for new players |
| image 0x1805fa0 | object | the HUD |
| image 0x18061d8 | address | the HUD's block of elements; null = the HUD is not there |
| image 0x1806480 and image 0x1b24bd8 | two addresses | "the HUD that is worked on"; the game sets both before it fills in a HUD message |
| image 0x17026c8 | address | the text the game takes when a text id has no text; may be null |
| `u3h_ext()` + 0x4450 | u32 | switches; bit 2 (value 4) set = this function does nothing |
| `u3h_ext()` + 0x44bc | u32 | diagnostic word: how many times the text was put up |

The message lies in the block of elements, at +0x25f0:

| Offset in the message | Type | Meaning | A new message |
|---|---|---|---|
| +0x00 | 0x80 bytes | the text with its 0 byte; a first byte of 0 = no message is up | the text; cut after 127 characters |
| +0x80 | u32 | the clock at which it came up | the game clock |
| +0x84 | u32 | the colour | 0xffffffff |
| +0x88 | u32 | - | 0 |
| +0x8c | u32 | - | 0 |
| +0x90 | u8 | - | 0 |

The game takes the message away by itself after a while.

### 10.4 Rules

With the switch nothing happens at all. Without it:

**The news.** When the leader has told us about the pause, the flag "told us" becomes 0, the pause begins here
(`u3x_elim_wait_set`, once), and the flag "we still have to tell the others" is 0 afterwards: only the leader tells. A pause
that begins in this call already counts for the text.

**The text.** A new message is put up exactly when all of this holds:

- there is a text: the one of the id 0x02277bd7, or else the game's replacement;
- no message is up;
- both functions have the first bytes from 10.2;
- the match waits for new players;
- the HUD's block of elements is there.

Then the message has the values from 10.3, both addresses "the HUD that is worked on" are the address of the HUD, and the
diagnostic word is one higher. Otherwise none of these changes. No order has to be kept, except that the news comes
before the text.

### 10.5 Examples

The text of the id is `Waiting for new players`, the replacement is `?`, the clock is 90000. "Told" and "tell" are the two
flags.

| | Before | Message after | Told, tell after | Diagnostic word |
|---|---|---|---|---|
| A | pause, no message up | the text, 90000, 0xffffffff, 0, 0, 0 | 0, 0 | +1 |
| B | pause, a message is up | the old one | 0, 0 | +0 |
| C | no pause | none | 0, 0 | +0 |
| D | no pause, told 1 | the text | 0, 0 | +1 |
| E | no pause, told 1, no block of elements | - | 0, 0; the pause flag is set | +0 |
| F | no pause, tell 1 | none | 0, 1 | +0 |
| G | pause, the id has no text | `?` | 0, 0 | +1 |
| H | pause, neither text nor replacement | none | 0, 0 | +0 |
| I | pause, other code at one of the two places | none | 0, 0 | +0 |
| J | pause, told 1, the switch is set | none | 1, 0 | +0 |
| K | pause, a text of 200 characters | its first 127 characters and a 0 byte | 0, 0 | +1 |

Where no new message is put up (B, C, E, F, H, I, J), the two addresses "the HUD that is worked on" stay as they were.

---

## 11. `u3x_hud_spotted`: the picture "you are spotted"

### 11.1 Purpose

A player who is spotted by the other team shows up on their radar. A small picture on the HUD tells the player so. This
function draws it.

### 11.2 Interface

`extern "C" U3X_FN void u3x_hud_spotted(uintptr_t base);`

It is called in the drawing thread, once for every HUD that is drawn (two in split screen). What it may call:

| Function | What it does |
|---|---|
| script data, image 0x11f2e30: `const uint8_t *(uint32_t symbol)` | query: the data of a script symbol, or null |
| `extern "C" uint8_t u3h_spot_flag(uintptr_t base, uint8_t *player);` | query: not 0 = this player is spotted. `player` is not null |
| draw picture, image 0x11b8dd0, through a `GameCall` block and `extern "C" uint64_t u3x_k26_call(void *block);` | draws a picture (11.4) |

### 11.3 Fields

| Place | Type | Meaning |
|---|---|---|
| script symbol 0x9353ed16 | record | the settings of the HUD; the address at +0x78 (may be null) leads to its elements |
| elements + 0x158 | address | the element for "spotted" (11.4); may be null |
| image 0x1806480 | address | the HUD that is being drawn; may be null. s32 at +0x1d0: its screen, 0 or 1; any other number: no screen |
| image 0x17cb3d0 + 8 k | address | the player of screen k; null = nobody |
| image 0x1b24bc8 | address | the pictures of the HUD; may be null. The address at +0x20 is their table (may be null) |
| `u3h_ext()` + 0x2fe0 + 4 n | u32 | diagnostic word n |

The table of pictures: u16 at +2, how many entries; the address at +8 leads to the entries (may be null). An entry has
0x28 bytes; the u32 at +8 is the id of its picture.

### 11.4 Rules

The picture is drawn, with one call, when the element is there and the player of the screen that is being drawn is
spotted. When anything on the way to one of the two is missing (null, or no such screen), nothing is drawn.

The block for "draw picture"; every slot that is not named is 0:

| Slot | Value |
|---|---|
| fn | `base` + 0x11b8dd0 |
| i[1] | the id of the picture: u32 at element + 0x04 |
| i[2] | as a u32: the number of the first entry with this id in the table of pictures; 0xffffffff when there is none, or no table. The picture is drawn in this case, too |
| i[3] | the address of the colour: four floats, 16-byte aligned, a copy of element + 0x30 to + 0x3f. Must be valid during the call |
| i[4] | 1 when the s32 at element + 0x24 is not 0 (the place means the middle of the picture), else 0 |
| i[5] | 1 |
| x[0] | element + 0x1c, two floats: the place x (lower half) and y (upper half) |
| x[1] | element + 0x14, two floats: width (lower half) and height (upper half) |
| x[2] | element + 0x28, two floats: the direction |
| x[4] | 1.0 in both halves |

The floats are handed on as they are, bit for bit.

| Diagnostic word | At return |
|---|---|
| 0 | one higher, in every case |
| 1 | one higher when the picture was drawn |
| 2, 3 | when it was drawn: i[1] and i[2]; else as before |

### 11.5 Examples

The element: picture 0x4321, width and height 32 and 24, place 640 and 90, +0x24 = 1, direction (0, 1), colour
(1, 1, 1, 0.5). In the table of pictures 0x4321 is entry 3.

| | Different | Drawn | Word 1, 2, 3 |
|---|---|---|---|
| A | - | i[1] 0x4321, i[2] 3, i[4] 1, x[0] 0x42b4000044200000, x[1] 0x41c0000042000000, x[2] 0x3f80000000000000 | +1, 0x4321, 3 |
| B | the player is not spotted | - | as before |
| C | screen 1, only its player is spotted | as A | +1, 0x4321, 3 |
| D | screen 2 | - | as before |
| E | the picture is not in the table | as A, but i[2] is 0xffffffff | +1, 0x4321, 0xffffffff |
| F | image 0x1b24bc8 is null | as E | as E |
| G | +0x24 is 0 | as A, but i[4] is 0 | +1, 0x4321, 3 |
| H | no settings, no elements, no element, no HUD, or no player (each alone) | - | as before |

---

## 12. `u3x_native_disable_zipline`: a script switches ziplines off for a player

### 12.1 Purpose

The scripts of a level can call functions of the game by name. The game has no script function "player-disable-zipline", so
the helper adds it. The player whom the script names cannot use ziplines for a short time.

### 12.2 Interface

`extern "C" U3X_FN int64_t u3x_native_disable_zipline(int32_t argc, uint64_t *argv);`

`argc` is the number of arguments of the script, `argv` leads to them (8 bytes each; may be null). The result is always 0.
It runs in the game thread. There is no `base` here: the load address of the game image is the u64 at `u3h_ext()` + 0x21b0,
which is 0 as long as the game is not known yet.

It may only call the game function "queue a change", image 0x12284e0, through a `GameCall` block and
`extern "C" uint64_t u3x_k26_call(void *block);`.

### 12.3 The game's queue of changes

A script does not change such a setting itself. It puts a change into a queue, and the game carries out what is due. A
change that is still waiting can be cancelled by queueing a "cancel" for the same setting.

The block for "queue a change"; every slot that is not named is 0:

| Slot | Meaning |
|---|---|
| fn | image 0x12284e0 |
| i[0] | the kind: 0x309861e2 = cancel what is waiting, 0x4d95edb1 = set the value |
| i[1] | the address of the setting |
| i[2] | the address of the value; read during the call only |
| i[3] | the size of the value in bytes |
| i[4] | the address of the game function that reads the setting; image 0x12284c0 for one byte |
| i[5] | the address of the game function that writes it: image 0x12284d0 for "set the value" with one byte. For a "cancel" the game names image 0x1228ca0 whatever the size is, and it has to be the same here |
| x[0] | the weight, a float: the u32 at image 0x14481f0, handed on bit for bit |

The result is the address of the new entry in the queue, or 0 when the queue is full. The caller completes the entry:

| Offset | Type | Meaning |
|---|---|---|
| +0x10 | u32 | when it is due, in game ticks |
| +0x28 | u32 | its priority |
| +0x49 | u8 | flags. "Cancel" needs 0x08 set. "Set the value" needs 0x04 set, and 0x20 clear |

### 12.4 Rules

The setting "no ziplines" of player k is the byte at image 0x17fad0f + 0x20 k. k is the first argument of the script, its
lower 32 bits as a signed number, or 0 when there is no argument (`argc` is 0 or less, or `argv` is null). It is taken as
it is; no limit is checked.

Two changes are queued, in this order (the cancel would otherwise remove the new change, too):

| | First | Second |
|---|---|---|
| kind | cancel | set the value |
| value, 1 byte | 0 | 1 |
| priority | 0 | 101 |
| due | is not touched | 9 ticks from now. "Now" is the u32 at +0x94 of the clock object, whose address stands at image 0x1b24b98; 0 when that address is null |
| flags | 0x08 is set; the others stay | 0x04 is set, 0x20 is cleared; the others stay |

- Both are asked for in every case. When the queue has no entry for one of them, that one is lost and the other one is
  completed as usual.
- When the load address is still 0, nothing is queued.

| Diagnostic word, u3h_ext() + 0x2218 + 4 n | At return |
|---|---|
| 3 | one higher, in every case |
| 4 | the player k, when the load address is known |
| 5 | one higher when the second change got its entry |

### 12.5 Examples

The clock object's tick is 1000. The flags of a new entry are 0xff.

| | Call | Setting | First entry | Second entry |
|---|---|---|---|---|
| A | one argument, 0 | image 0x17fad0f | priority 0, flags 0xff | priority 101, due 1009, flags 0xdf |
| B | one argument, 1; the new entries have the flags 0x20 | image 0x17fad2f | priority 0, flags 0x28 | priority 101, due 1009, flags 0x04 |
| C | no argument | image 0x17fad0f | as A | as A |
| D | one argument, 0xffffffff00000001 | image 0x17fad2f | as A | as A |
| E | one argument, -1 | image 0x17facef | as A | as A |
| F | one argument, 0, no clock object | image 0x17fad0f | as A | priority 101, due 9, flags 0xdf |
| G | one argument, 0, the queue is full | image 0x17fad0f | none | none; word 5 stays |
| H | load address 0 | - | nothing is asked for | nothing is asked for; only word 3 changes |

## 13. Details

- **Chapters 11 and 12, slot `al`** and both `s` slots of the call block are 0 in all three calls: the game functions have a
  fixed list of arguments and do not look at the count, and `u3x_k26_call` hands over all five float registers anyway.
- **Chapter 11**: "draw picture" writes the alpha it has used back into the colour it was given, so it gets a copy. The
  element's own colour must not change.
- **Chapter 5**: "there was a countdown" and "its clock" may be two words. "Less than 9000 steps ago" is counted from the clock at
  which the countdown began. What happens after a countdown that began at clock 0 is free.
- **Chapter 10**: only a missing text (null) leads to the replacement, or to nothing. An empty text is a text: the message gets
  its clock, its colour and the other values, the two addresses are set and the diagnostic word goes up. As the message
  then still begins with a 0 byte, the next call does the same again.
- **Chapter 9**: `u3x_ms_text` gives the address of a text inside the game's own text table. No call changes it, so any number of
  them can be held at the same time. Levels are small numbers: what the line and `level` show for a level within 2 of the
  largest 32-bit number is free, as is the end of a line that is too long.
- **Chapter 8**: for angles from 0 to 4000 the sine and the cosine of the helper are never more than 0.0000002 off. The memory for
  `context` of "draw piece" has to be writable: the game copies the four words of `picture` into its words 2 to 5. Words 0
  and 1 have to be 0 at every call. One block for all pieces is right.
- **Chapter 2, second player, team number 0**: there is no team that could be swapped. Bits 8 to 15 are 0xff and the colour is
  0x80000000, unless the PC's player has a team in the match, which decides as always.
