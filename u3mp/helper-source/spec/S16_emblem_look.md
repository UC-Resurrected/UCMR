# S16. Emblems, hats, taunts and the lobby character's kit

The code: `../reimpl2/S16/part.cpp` (the block `emblem-look`), written from this text only; `plan_layer` belongs to the
compositor (`G57_emblem_compositor.md`), chapters 1 and 2 to `G58_emblem_manager.md`, 5 to `G53_player_info_hats.md`, 6 to
`G54_taunt_kit_packages.md`, 7 to `G59_lobby_scene.md`. Each chapter stands alone: it can be taken out and used without the
others. Chapter 2 holds four functions that work on the same data.

| Chapter | Functions | What the player gets from it |
|---|---|---|
| 1 | `u3x_emblem_look` | characters and the lobby banner show the right emblem |
| 2 | `u3x_emblem_players`, `u3x_emblem_editor`, `u3x_emblem_update`, `u3x_emblem_netinit` | the emblems of all players and of the emblem editor get painted, one after the other |
| 3 | `u3x_emb_layer_uv`, `u3x_emb_drip_quad` | every picture of an emblem has its right place, size and angle |
| 4 | `plan_layer` | every layer of an emblem has its right picture, colour, size and angle |
| 5 | `u3x_hat_mods`, `u3x_hat_icon` | a hat changes the player's values and shows it on the player card |
| 6 | `u3x_taunt_want` | a player's taunt is loaded before it is played |
| 7 | `u3x_h01_redress` | the character in the lobby wears the kit the player has chosen |

Rules are outcomes. Any code with these outcomes is right, whatever its shape and however it is split into private
functions. Reading memory and calling a function marked "query" may happen as often as you like and in any order. Where
an order matters, the chapter says so and why; everything else is free.

---

## 1. `u3x_emblem_look`: the emblem pictures on a character

### 1.1 Purpose

A character has up to eight render tables, one for each part of the model with a changeable picture. The emblem is such
a picture. When the game refreshes the look of a character or of some map objects, it asks this function first. The
function puts the pictures of the right emblem into the tables.

### 1.2 Interface

`extern "C" U3X_FN int u3x_emblem_look(uintptr_t b, const uint64_t *regs);`

| Parameter | Meaning |
|---|---|
| `b` | load address of the game image; "image 0x..." below means `b + 0x...` |
| `regs` | the arguments of the game's own function. `regs[5]` is the address of the object whose look is refreshed; it can be 0. The others do not matter |

Result: 1 = done, the game's own function is not run any more; 0 = the game's own function runs.

It runs in the game thread. What it may call (all are queries):

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3x_emblem_object_player(uintptr_t b, const uint8_t *object);` | the record of the net player this object belongs to, or null |
| `extern "C" uint8_t *u3x_emblem_team_player(uintptr_t b, int32_t team);` | the record of the net player whose emblem this team uses, or null |
| `extern "C" int u3x_emblem_tag(uintptr_t b, const uint8_t *spawner, uint32_t tag);` | 1 = this spawner has the tag. `spawner` may be null (0) |
| `extern "C" int u3h_emb_is_record(uint64_t address);` | non-zero = this is the address of an emblem record |
| `extern "C" uint8_t *u3h_ext(void);` | the helper's own data. "Ec word n" below is the u32 at `u3h_ext()` + 0x4450 + 4n. "+1" means: one higher at return than at the call. An ec word that no rule names stays as it is |
| image 0x737eb0: `int32_t (uintptr_t image_0x17cb060)` | the local player's team; the argument is the address of image 0x17cb060 |
| image 0xe48ea0: `const uint8_t *(const uint8_t *mesh)` | a mesh's info block, or null. Only for ec word 144 |
| the object's own function (1.3): `int32_t (const uint8_t *object)` | the number of render tables, at most 8. A number below 0 counts as 0 |

### 1.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17bcf10 | pointer | null, or the address of a pointer to the character that stands in the menu scene |
| image 0x17c34a8 | u64 | the editor's emblem record 0 (address, 0 = none) |
| image 0x17c34b0 | u64 | the editor's emblem record 1 |
| image 0x17c34b8 | u64 | the default emblem record: an empty picture |
| image 0x17d1868 | s32 | 2 = a match is running |
| net player +0x7e8 | u64 | the player's emblem record 0 |
| net player +0x7f0 | u64 | the player's emblem record 1 |
| emblem record +0 | u64 | the picture; 0 = none |
| object +0 | pointer | the object's function table. The entry at table +0x2c0 is the number of render tables |
| object +0x30 | u32 | kind of object |
| object +0x38 | pointer | the object's spawner, or null |
| object +0x130 | pointer | drawing data, or null: +0x18 u32 number of parts, +0x10 pointer to the first part (can be null). A part: +0 pointer to its mesh (can be null), +0x60 u8, 0 = not ready |
| object +0x240 + 8i | pointer | render table i, i = 0..7, or null |
| object +0x258 | u32 | only for the two map kinds of 1.4: how many changeable pictures get drawn. The game sets it to 0 before this call and uses it after the call. (These objects have at most three tables, so the place is not a table) |
| render table +8 | u64 | the picture this table shows |

### 1.4 Rules

| Situation | Result | Effect |
|---|---|---|
| a match is running and the object is of kind 0xb95beddb or 0x2db62a42 (an object of the map that carries an emblem) | 1 | the number at +0x258 is one higher, if table 0 exists and shows a picture. Nothing else, no ec word. Another part of the helper fills the tables of these objects |
| emblems are switched off: bit 0x4000 of ec word 0 | 0 | none. This goes before all other rows |
| no object (address 0) | 1 | none |
| every other case, the two map kinds outside a match too | 1 | the tables and ec words as below |

**Which emblem.** Each table has an entry, the address of an emblem record or 0:

| Situation | Entry of table 0 | Entry of table 1 |
|---|---|---|
| no match, the object's spawner has the tag 0x32f2d823 (the board in the emblem editor) | the editor's record 0 | the editor's record 1 |
| no match, any other object | the editor's record 1 | the editor's record 1 |
| match, the object belongs to a net player | this player's record 0 | this player's record 1 |
| match, it belongs to nobody, but the local player's team uses the emblem of a net player | record 0 of that player | record 1 of that player |
| match, neither | the default record | the default record |

Table 2 always has the default record as its entry, the tables 3 to 7 have the entry 0. A table whose entry is 0 is
given the default record instead.

**What a table shows.** Its picture (+8) becomes the picture of its record, if the table exists, `u3h_emb_is_record`
says yes to the record and the record's picture is not 0. In every other case the table keeps what it shows.

**Ec words** in this last case. N is the number of tables. "Written" means: the table got a picture by the rule above,
even if it showed the same one before.

| Word | At return |
|---|---|
| 118, 133 | +1 |
| 119 | higher by the number of tables written |
| 134 | N; unchanged when N is 0 |
| 135 | +1 in a match |
| 136 | higher by the number of tables 0..N-1 that do not exist although their record passes `u3h_emb_is_record` |
| 137 | higher by the number of tables written, if this object is the character in the menu scene |
| 138, 139 | the lower and the upper half of the picture given to the last (highest) table written; unchanged when none was |
| 140 | higher by the number of tables written that showed a picture before |
| 141 | the kind of object |
| 142 | higher by the number of tables 0..N-1 whose entry is 0 |
| 143 | the lower half of the object's address |
| 144 | the u32 at +0xd4 of the info block of the first part's mesh; unchanged when there is no part, the first one is not ready, or it has no mesh or no info block |
| 145 | about the entry of the last table, N-1: 3 = it is 0, 2 = it is one of the editor's two records, 1 = any other. Unchanged when N is 0 |

### 1.5 Examples

D, E0, E1 = the default record and the editor's records, with the pictures d, e0, e1. P0, P1 = the records of the
player the object belongs to, T0, T1 = those of the player whose emblem the team uses; pictures p0, p1, t0, t1.
All tables exist and show 0 before, if the row says nothing else.

| # | Match | Object | N | Tables show at return |
|---|---|---|---|---|
| 1 | yes | belongs to a player | 3 | p0, p1, d |
| 2 | yes | belongs to a player whose record 0 is 0 | 2 | d, p1 |
| 3 | yes | belongs to nobody, there is a team emblem | 2 | t0, t1 |
| 4 | yes | belongs to nobody, no team emblem | 2 | d, d |
| 5 | yes | belongs to a player, table 1 does not exist | 3 | p0, -, d |
| 6 | yes | belongs to a player whose record 1 is an address outside the store | 2 | p0, 0 |
| 7 | no | tagged as the editor's board | 3 | e0, e1, d |
| 8 | no | not tagged | 3 | e1, e1, d |
| 9 | no | not tagged, the editor's record 1 is 0 | 2 | d, d |
| 10 | no | of kind 0x2db62a42, not tagged | 1 | e1 |
| 11 | yes | belongs to a player | 8 | p0, p1, d, d, d, d, d, d |
| 12 | yes | belongs to a player | 0 | nothing |

Ec words, all 0 before the call:

| After row | 118 | 119 | 133 | 134 | 135 | 136 | 140 | 142 | 145 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 1 | 3 | 1 | 3 | 1 | 0 | 0 | 0 | 1 |
| 5 | 1 | 2 | 1 | 3 | 1 | 1 | 0 | 0 | 1 |
| 7 | 1 | 3 | 1 | 3 | 0 | 0 | 0 | 0 | 1 |
| 9 | 1 | 2 | 1 | 2 | 0 | 0 | 0 | 2 | 3 |
| 10 | 1 | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 2 |
| 11 | 1 | 8 | 1 | 8 | 1 | 0 | 0 | 5 | 3 |
| 12 | 1 | 0 | 1 | 0 | 1 | 0 | 0 | 0 | 0 |

In row 1 the words 138 and 139 are the halves of d. A second call like row 1 straight after the first one makes word 140
three higher.

| Other cases | Result | Effect |
|---|---|---|
| match, kind 0xb95beddb, table 0 shows a picture, +0x258 is 0 | 1 | +0x258 is 1 |
| match, kind 0xb95beddb, table 0 shows 0 | 1 | none |
| ec word 0 is 0x4000, object 0 | 0 | none |
| object 0 | 1 | none |

### 1.6 Building

There is no C library, and the compiler may still put calls to `memcpy` or `memset` in. The finished object file may want
only the functions named in 1.2 and `u3h_ext`; look at its list of undefined symbols.

---

## 2. The emblem manager: who gets painted next

### 2.1 Purpose

An emblem is made of four layers. Before it can be shown, another function, the painter, paints it into two emblem
records: record 0 for boards, record 1 for clothes and walls. The painter handles one emblem per frame. The four
functions of this chapter decide whose emblem it is, get the records for it and give the finished ones away:

| Function | When it is called |
|---|---|
| `u3x_emblem_update` | once per frame while multiplayer is active, straight before the painter |
| `u3x_emblem_players` | by `u3x_emblem_update` in a match: the emblems of the net players |
| `u3x_emblem_editor` | when the emblem of the menu user has to be painted (again): a page of the emblem editor asks, or a match gets set up |
| `u3x_emblem_netinit` | once when multiplayer starts |

### 2.2 Interface

```cpp
extern "C" U3X_FN void u3x_emblem_players(uintptr_t b, void *s);
extern "C" U3X_FN void u3x_emblem_editor(uintptr_t b, void *s);
extern "C" U3X_FN void u3x_emblem_update(uintptr_t b, void *s);
extern "C" U3X_FN int u3x_emblem_netinit(uintptr_t b, void *s);
```

`b` is the load address of the game image; "image 0x..." below means `b + 0x...`. `s` is the helper's own state;
it is only handed on. All four run in the game thread.

Result of `u3x_emblem_netinit`: 1 = the helper's emblems have started; 0 = they are switched off, and the caller starts
the game's own ones.

What they may call, besides each other. The first seven are queries:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3h_ext(void);` | the helper's own data. "Ec word n" below is the u32 at `u3h_ext()` + 0x4450 + 4n. "+1" means: one higher at return than at the call. An ec word that no rule names stays as it is |
| `extern "C" uint8_t *u3h_emb_np(uintptr_t b, uint32_t index);` | net player record `index`. Null when multiplayer is not active or `index` is not 0..9 |
| `extern "C" int u3x_emb_valid(const uint8_t *player);` | 1 = this net player takes part, 0 = the place is free or the player is leaving. `player` must not be null |
| `extern "C" uint32_t u3x_emb_local(uintptr_t b);` | the menu user: 0 or 1 |
| `extern "C" uint8_t *u3h_emb_profile(uintptr_t b, uint32_t user);` | the 32 bytes of the emblem in this user's profile; null while there are no profiles |
| `extern "C" int u3h_emb_is_record(uint64_t address);` | non-zero = this is the address of an emblem record |
| `extern "C" uint8_t *u3h_emb_records(uint8_t **flag);` | puts the address of the paint flag (2.3) into `*flag`. `flag` must not be null; the result is not needed here |
| `extern "C" void u3h_emb_new_records(uintptr_t b, uint32_t place, uint32_t size);` | `place` = 0x50 or 0x68, the offset of a pair of records in the manager. Each of the two that is 0 gets a new pinned record for a picture of `size` x `size`; it stays 0 when no record is free. A record that is there stays |
| `extern "C" void u3h_emb_set_record(uintptr_t b, uint8_t *player, int32_t k, uint64_t record);` | makes `record` (0 is allowed) the player's emblem record `k` and frees the one the player had |
| `extern "C" void u3h_emb_free_record(uintptr_t b, uint64_t record);` | unpins and frees a record. 0 is allowed: nothing happens |
| `extern "C" uint64_t u3h_emb_alloc_default(uintptr_t b);` | makes the empty picture and gives its record, pinned; 0 when no record is free |
| `extern "C" void u3h_emb_bind(uintptr_t b, void *s);` | looks up the game's lists of layer pictures, sizes and colours again. More than one call does no harm |
| image 0x66c190: `void (uint8_t *manager)` | writes the editor's layers (manager +0x08) into the profile of the user at manager +0x4c. The profiles must exist |
| `extern "C" void u3h_cg_log(const char *text, int32_t value);` | writes one log line |

### 2.3 Fields

The manager is at image 0x17c3440:

| Offset | Type | Meaning |
|---|---|---|
| +0x00 | u8 | mode: 0 = match, the net players' emblems; other = menus, the editor's emblem |
| +0x01 | u8 | turn. It makes painting happen in every second frame at most |
| +0x02 | u8 | failed: not 0 = the painter could not finish, because a picture is not loaded yet. The painter sets it, and puts it back to 0 each time it starts with an emblem |
| +0x04 | s32 | number of layers of the editor's emblem |
| +0x08 | 32 bytes | the editor's layers |
| +0x28 | s32 | number of layers of the net player's emblem |
| +0x2c | 32 bytes | the net player's layers |
| +0x4c | u32 | the user whose emblem the editor's layers are |
| +0x50, +0x58 | u64 | the player pair: records 0 and 1 being painted for a net player, 0 = none |
| +0x60 | s32 | index of the net player in work, 0..9; -1 = nobody |
| +0x68, +0x70 | u64 | the editor pair: the editor's records 0 and 1, 0 = none |
| +0x78 | u64 | the default record, 0 = none |
| +0x84 | s32 | countdown of the editor's request, 0..4; 0 = no request runs. No other value occurs |

| Place | Type | Meaning |
|---|---|---|
| the paint flag | u8 | 1 = the painter works in this frame, 0 = it does not. Other code in this thread does not look at it before these functions return |
| emblem record +0x24 | u16 | pin: 1 = in use by the painter or the editor, 0 = not. "Pinned" and "unpinned" below mean these two values |
| net player +0x7e8, +0x7f0 | u64 | the player's emblem records 0 and 1, 0 = none |
| net player +0x980 | 32 bytes | the player's layers |
| image 0x1b37530 | pointer | null, or the game's texture loader; its u64 at +0x20 is not 0 while a texture is being loaded |
| `emb_notes_left` | u32 | a variable of the file, in the namespace `r2_G58`: how many log lines of 2.6 may still come. Other code sets it to 4 when the mode changes |
| ec words 0, 120, 121, 127, 146 | u32 | the switch (bit 0x4000 = emblems off) and four counters |

The rules give states at return. The order of the changes inside a call is free, with one exception in 2.6. A record
that is 0 cannot be pinned; "pinned" and "unpinned" are about the records that are there.

### 2.4 `u3x_emblem_players`

A net player **waits** when `u3x_emb_valid` gives 1 for the record and at least one of the two emblem records is 0.

| At the call | At return |
|---|---|
| nobody is in work (-1), and no player waits or a texture is being loaded | the paint flag is 0. Nothing else changes |
| nobody is in work, no texture is being loaded, players wait | the waiting player with the lowest index is in work, see below; the paint flag is 1 |
| a player is in work, turn is not 0 | turn is 0, the paint flag is 0. Nothing else changes |
| a player is in work, turn is 0, failed is 0, the player's record can be had (`u3h_emb_np` is not null) | the player has the pair: emblem record k is what the player pair had as record k, 0 included, and the records are unpinned. Nobody is in work, the player pair is 0 and 0, the paint flag is 0, ec word 121 is two higher |
| a player is in work, turn is 0, failed is not 0 or the player's record cannot be had | both records of the player pair are freed. Nobody is in work, the player pair is 0 and 0, the paint flag is 0. The player still waits and gets another try later |

What the record of a player who has come into work holds (values, no order of work): failed 0; the player's layers from
+0x2c on; turn 1; the index at +0x60; 4 at +0x28. The player pair has two records for a size of 0x80. A record that was still there stays; a missing one is new.

A player gets the pair even if leaving in the meantime.

### 2.5 `u3x_emblem_editor`: a request

| Mode | Countdown at the call | At return |
|---|---|---|
| 0 | any | nothing has changed |
| not 0 | 1..4 | countdown 4, ec word 120 +1. Nothing else changes |
| not 0 | 0 | ec word 120 +1, and a **new request** as in the next table |

| Field | After a new request |
|---|---|
| countdown | 4 |
| the paint flag | 1 |
| turn | 1 |
| +0x4c | the menu user |
| the editor's layers | the 32 bytes from this user's profile; unchanged while there are no profiles |
| +0x04 | 4 |
| +0x60 | -1. The player pair stays as it is |
| the editor pair | two records for a size of 0x100. A record that was still there stays, a missing one is new and pinned |
| the game's lists | looked up again (`u3h_emb_bind`) |

"Failed" stays as it is.

### 2.6 `u3x_emblem_update`

**Mode 0.** The editor pair is unpinned, and everything of 2.4 has happened once.

**Other modes, the menu user is the one at +0x4c:**

| Editor record 0 | Failed | Countdown at the call | Countdown | Turn | Paint flag | Editor pair |
|---|---|---|---|---|---|---|
| there | 0 | 0 or 1 | 0 | same | 0 | unpinned |
| there | 0 | 2 | 1 | same | 0 | unchanged |
| there | 0 | 3 or 4 | one lower | changed | 1 if turn is now 1, else 0 | pinned |
| there | not 0 | any | 4 | changed | 1 if turn is now 1, else 0 | pinned |
| 0 | any | any | a new request (the table of 2.5), whatever the countdown was; ec word 120 +1; the log line | | | |

"Changed" means: 0 has become 1, anything else has become 0.

The last row happens after a match: the match has taken the editor's records away, and no page asks for new ones.

**Other modes, the menu user is another one.** In every case the old user's profile has the layers that the editor had
(image 0x66c190, called once), +0x4c is the new user, +0x08 has the 32 bytes of the new user's profile and +0x04 is 4.
Besides:

| Countdown at the call | Editor record 0 | At return |
|---|---|---|
| 1..4 | there | countdown 3, or 4 when failed is not 0; turn changed; the paint flag is 1 if turn is now 1, else 0; the editor pair is pinned; ec word 120 +1; +0x60 stays |
| 0 | there, or 0 and a record is free | a new request has been made (the table of 2.5) and ec word 120 is one higher, but turn and the paint flag are 0 and the countdown is 3, or 4 when failed is not 0; the editor pair is pinned. Painting starts in the next frame |
| 1..4 | 0, whether a record is free or not | a new request with all values of the table in 2.5; ec word 120 two higher; the log line |
| 0 | 0, and no record is free | a new request with all values of the table in 2.5; ec word 120 two higher; the log line |

**The one order.** Image 0x66c190 reads the manager. It must see the old user at +0x4c and the old layers at +0x08,
otherwise the old user's emblem is lost. While there are no profiles it must not be called; the layers stay as they are
in that case.

**The log line** is `u3h_cg_log` with the text `emblem: menus without the editor emblem, asked again ` (with the space
at the end) and the value 0. It comes only while `emb_notes_left` is above 0, and makes it one lower.

### 2.7 `u3x_emblem_netinit`

| Emblems switched off (bit 0x4000 of ec word 0) | Result | Effect |
|---|---|---|
| yes | 0 | none |
| no | 1 | as below |

| What | At return |
|---|---|
| the default record, +0x78 | the one that was there; if it was 0, the one from `u3h_emb_alloc_default` (0 when no record is free). It is unpinned |
| the game's lists | looked up again |
| ec word 127 | +1 |
| mode not 0 | a request as in 2.5 has been made, and ec word 146 is one higher |

### 2.8 Examples

**A. A match.** Mode 0, nobody in work, turn 0. Player 4 is the only one who waits. `u3x_emblem_update` once per frame,
and the painter can paint everything:

| Frame | In work | Turn | Paint flag | Player pair | Player 4's records | Ec word 121 |
|---|---|---|---|---|---|---|
| 1 | 4 | 1 | 1 | A, B (new, pinned) | 0, 0 | 0 |
| 2 | 4 | 0 | 0 | A, B | 0, 0 | 0 |
| 3 | -1 | 0 | 0 | 0, 0 | A, B (unpinned) | 2 |
| 4 | -1 | 0 | 0 | 0, 0 | A, B | 2 |

If the painter sets failed to 1 after frame 1, frame 3 frees A and B, and player 4 still has 0 and 0. In frame 4 the
player is in work again with turn 1, paint flag 1, failed 0 and two new records.

**B. A request in the menus.** Mode 1, countdown 0, turn 0, failed 0, the editor pair is there and unpinned.
`u3x_emblem_editor` once, and `u3x_emblem_update` once per frame:

| Step | Countdown | Turn | Paint flag | Editor pair |
|---|---|---|---|---|
| request | 4 | 1 | 1 | as before |
| frame 1 | 3 | 0 | 0 | pinned |
| frame 2 | 2 | 1 | 1 | pinned |
| frame 3 | 1 | 1 | 0 | pinned |
| frame 4 | 0 | 1 | 0 | unpinned |
| frame 5 | 0 | 1 | 0 | unpinned |

If the painter sets failed to 1 after frame 2 and back to 0 after frame 4, the frames 3 to 8 give:

| Frame | Countdown | Turn | Paint flag |
|---|---|---|---|
| 3 | 4 | 0 | 0 |
| 4 | 4 | 1 | 1 |
| 5 | 3 | 0 | 0 |
| 6 | 2 | 1 | 1 |
| 7 | 1 | 1 | 0 |
| 8 | 0 | 1 | 0 |

**C. One call of `u3x_emblem_update`, mode 1, another menu user.** The menu user is 1, +0x4c is 0, +0x60 is 3:

| Countdown, turn, failed | Editor pair | Countdown, turn, paint flag | +0x60 | Ec word 120 | Log lines |
|---|---|---|---|---|---|
| 0, 0, 0 | there | 3, 0, 0 | -1 | 1 | 0 |
| 0, 1, 1 | there | 4, 0, 0 | -1 | 1 | 0 |
| 0, 0, 0 | 0, 0 | 3, 0, 0 | -1 | 1 | 0 |
| 1, 0, 0 | there | 3, 1, 1 | 3 | 1 | 0 |
| 2, 1, 0 | there | 3, 0, 0 | 3 | 1 | 0 |
| 4, 0, 1 | there | 4, 1, 1 | 3 | 1 | 0 |
| 2, 0, 0 | 0, 0 | 4, 1, 1 | -1 | 2 | 1 |
| 0, 0, 0 | 0, 0, and no record is free | 4, 1, 1 | -1 | 2 | 1 |

In all rows user 0's profile gets the 32 bytes that were at +0x08, and +0x08 gets user 1's.

**D. Other single calls**

| Call | State at the call | At return |
|---|---|---|
| `u3x_emblem_players` | nobody in work, the texture loader's +0x20 is 1, a player waits | nobody in work, paint flag 0, the player pair still 0 and 0 |
| `u3x_emblem_players` | nobody in work; player 1 is leaving, player 3 has record 0 but not record 1, player 4 has none | player 3 is in work |
| `u3x_emblem_players` | nobody in work, a player waits, one record is free | paint flag 1, the player pair is one new record and 0 |
| `u3x_emblem_players` | player 3 in work, turn 0, failed 0, the player pair is A and 0; the player has the records C and 0 | the player has A and 0, C is free, ec word 121 is 2 |
| `u3x_emblem_players` | player 3 in work, turn 0, failed 0, multiplayer is not active | A and B are free, nobody in work |
| `u3x_emblem_editor` | mode 1, countdown 2, turn 0 | countdown 4, turn 0, the paint flag as before, ec word 120 +1 |
| `u3x_emblem_editor` | mode 1, countdown 0, no profiles | the editor's layers as before, everything else of a new request |
| `u3x_emblem_update` | mode 1, same user, the editor pair is 0 and 0, countdown 3, `emb_notes_left` 1 | a new request, one log line, `emb_notes_left` 0 |
| `u3x_emblem_update` | the same, `emb_notes_left` 0 | a new request, no log line |
| `u3x_emblem_netinit` | mode 1, no default record, countdown 0 | result 1; the default record is there and unpinned; a new request; ec words 127 and 146 are 1 |
| `u3x_emblem_netinit` | mode 0, the default record is there and pinned | result 1; the same default record, unpinned; ec word 127 is 1, 146 is 0 |
| `u3x_emblem_netinit` | bit 0x4000 of ec word 0 | result 0, no change |

### 2.9 Building

- There is no C library, and the compiler may still put calls to `memcpy` or `memset` in, for the 32 bytes of a player's
  layers above all. The finished object file may want only the functions named in 2.2, `u3h_ext` and the variable
  `emb_notes_left`; look at its list of undefined symbols.
- The text of the log line is a `U3X_RO` array.

---

## 3. `u3x_emb_layer_uv`, `u3x_emb_drip_quad`: where the pictures of an emblem lie

### 3.1 Purpose

An emblem is painted onto a square, the target. Each layer is one square picture. It lies with its centre on the centre
of the target, is `s` times as big as the target and is turned clockwise by an angle. A sprayed layer can also have
drips: small pictures that sit at given points of the layer and move, grow and turn along with it, but stay upright
themselves.

The two functions work out the numbers for the painter. They only compute: no other memory, no calls.

### 3.2 Interface

```cpp
extern "C" U3X_FN void u3x_emb_layer_uv(uint32_t *uv, uint32_t s, uint32_t cs, uint32_t sn);
extern "C" U3X_FN void u3x_emb_drip_quad(uint32_t *q, const uint8_t *point, uint32_t grid, uint32_t s, uint32_t cs,
                                         uint32_t sn, uint32_t half);
```

| Parameter | Type | Meaning |
|---|---|---|
| `cs`, `sn` | f32 | cosine and sine of the angle |
| `grid` | f32 | the points of the layer are counted on a square grid of this many units per side; above 0 |
| `half` | f32 | half the side of the drip on the target, in target sides |
| `point` | 12 bytes | u32 +0 number of the drip picture, 0..15; s32 +4 x; s32 +8 y |
| `s` | f32 | size of the layer's picture in target sides; above 0 |
| `uv`, `q` | 8 x f32 | the results |

All coordinates of this chapter count from the left and the top edge, and a whole side is 1. That holds for the target
as well as for a picture. The point (x, y) of the grid lies at (x / `grid`, y / `grid`) of the layer's picture.

Results must be within 0.00001 of the exact value, or within 0.00001 times 0.5 / `s` where that is more. Nobody
compares them bit by bit. For `s` = 0 or `grid` = 0 the results do not matter; the function must only return. (These
values do not occur, and neither does a picture number above 15.)

### 3.3 `u3x_emb_layer_uv`

For each corner of the target: which point of the layer's picture lies there. It can lie outside of 0..1; the painter
paints nothing there.

| Index | Corner of the target |
|---|---|
| `uv[0]`, `uv[1]` | bottom left: across, down |
| `uv[2]`, `uv[3]` | top left |
| `uv[4]`, `uv[5]` | top right |
| `uv[6]`, `uv[7]` | bottom right |

If a corner lies `X` to the right of the target's centre and `Y` below it (each of them is +0.5 or -0.5), the point is

- across: 0.5 + (`X` · cos + `Y` · sin) / `s`
- down: 0.5 + (`Y` · cos - `X` · sin) / `s`

| `s` | cos, sin | uv 0, 1 | uv 2, 3 | uv 4, 5 | uv 6, 7 |
|---|---|---|---|---|---|
| 1 | 1, 0 | 0, 1 | 0, 0 | 1, 0 | 1, 1 |
| 0.5 | 1, 0 | -0.5, 1.5 | -0.5, -0.5 | 1.5, -0.5 | 1.5, 1.5 |
| 1 | 0, 1 | 1, 1 | 0, 1 | 0, 0 | 1, 0 |
| 0.8 | 0.6, 0.8 | 0.625, 1.375 | -0.375, 0.625 | 0.375, -0.375 | 1.375, 0.375 |
| 2 | 0.8, -0.6 | 0.15, 0.55 | 0.45, 0.15 | 0.85, 0.45 | 0.55, 0.85 |

### 3.4 `u3x_emb_drip_quad`

| Index | Meaning |
|---|---|
| `q[0]`, `q[1]` | left and right edge of the drip on the target |
| `q[2]`, `q[3]` | its top and bottom edge |
| `q[4]`, `q[5]` | left and right edge of its picture on the sheet |
| `q[6]`, `q[7]` | top and bottom edge of its picture on the sheet |

The sheet holds 16 pictures in 4 rows of 4. Number 0 is the top left one, number 1 is right of it, number 4 is below it.
Each picture is 0.25 wide and high. These four values are exact.

The drip is a square with the half side `half` around its middle. The middle is where the layer's point lies on the
target. With `P` = x / `grid` - 0.5 and `Q` = y / `grid` - 0.5 that is

- across: 0.5 + `s` · (`P` · cos - `Q` · sin)
- down: 0.5 + `s` · (`P` · sin + `Q` · cos)

(3.3 goes the other way, from the target to the picture; both describe the same turn.)

| Picture, x, y | `grid` | `s` | cos, sin | `half` | q 0, 1 | q 2, 3 | q 4, 5 | q 6, 7 |
|---|---|---|---|---|---|---|---|---|
| 0, 8, 8 | 16 | 1 | 1, 0 | 0.125 | 0.375, 0.625 | 0.375, 0.625 | 0, 0.25 | 0, 0.25 |
| 6, 12, 4 | 16 | 0.8 | 0.6, 0.8 | 0.1 | 0.68, 0.88 | 0.44, 0.64 | 0.5, 0.75 | 0.25, 0.5 |
| 15, 0, 0 | 10 | 1 | 0, 1 | 0.25 | 0.75, 1.25 | -0.25, 0.25 | 0.75, 1 | 0.75, 1 |
| 3, 16, 0 | 16 | 0.5 | 1, 0 | 0.0625 | 0.6875, 0.8125 | 0.1875, 0.3125 | 0.75, 1 | 0, 0.25 |
| 8, -4, 20 | 16 | 1 | 1, 0 | 0.1 | -0.35, -0.15 | 1.15, 1.35 | 0, 0.25 | 0.5, 0.75 |

### 3.5 Building

The helper is built without SSE, so C++ `float` arithmetic is not possible. Use the `f_...` functions of CONVENTIONS.h on
the bit patterns. Both functions want no other symbol, `memcpy` and `memset` included; look at the object file's list of
undefined symbols.

---

## 4. `plan_layer`: what one layer of an emblem consists of

### 4.1 Purpose

An emblem has four layers. The function works out for one of them which picture it shows, in which colour, how big and
at what angle, and whether everything for it is loaded. The painter calls it for the layers 0, 1, 2, 3 of an emblem
before it paints. An emblem is painted twice: as record 0, flat, for boards, and as record 1, sprayed, for clothes and
walls. Sprayed means that a spray picture lies over each layer as a mask, and that some layer pictures have drips.

### 4.2 Interface

```cpp
namespace r2_G57 { namespace g57a {
U3X_FN void plan_layer(uintptr_t b, void *s, uint32_t sl, uint32_t n, Layer &l, uint8_t *&mask_info,
                       uint8_t *&drips_info);
} }
```

| Parameter | Meaning |
|---|---|
| `b` | load address of the game image; "image 0x..." below means `b + 0x...` |
| `s` | the helper's own state; it is only handed on |
| `sl` | 0 = flat, 1 = sprayed |
| `n` | the layer, 0..3 |
| `l` | the result, see 4.4. The memory is not cleared before |
| `mask_info` | the texture block of the spray picture. The painter gives the same variable to the calls for all four layers; it is null before the first one |
| `drips_info` | the same for the sheet with the drips |

`Layer` is a struct of the file, in the same namespace, and stays as it is. Its fields and their types are in 4.4.

An f32 is handled as its 32-bit pattern in a `uint32_t`. The function runs in the game thread. What it may call; all are
queries, and asking for a picture also starts loading it:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3h_emb_h(uintptr_t b, void *s, uintptr_t place);` | one of the game's lists (4.3) by its image offset; null = not there |
| `extern "C" uint8_t *u3h_emb_cache(uintptr_t b, const char *name);` | the texture block of a picture by its name; can be null |
| image 0x66bc30: `uint8_t *(uint8_t *manager, int32_t layer)` | the texture block of the picture that this layer shows; can be null. `manager` is the address of image 0x17c3440 |

The spray picture has the name `emblems/spray-01`, the sheet with the drips `emblems/emblem-16-drips`.

### 4.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17c3442 | u8 | failed: 1 makes the helper paint this emblem again later |
| image 0x17c3448 + 8n | 8 bytes | layer n of the emblem in the editor |
| image 0x17c346c + 8n | 8 bytes | layer n of the net player in work |
| image 0x17c34a0 | s32 | the net player in work; below 0 = nobody, the editor's emblem is painted |

The 8 bytes of a layer: byte 0 the picture, byte 1 the angle, byte 2 the size, byte 4 the colour. The others mean
nothing here.

| List, `place` for `u3h_emb_h` | Content |
|---|---|
| 0x1b67e60 + 0x18n: the pictures for layer n | s32 +0 number of entries; pointer +8 to the entries, can be null. An entry has 0x18 bytes; the pointer at +0x10 is its set of drip points, null = no drips |
| 0x1b67ec0: the colours | s32 +0 number of entries; pointer +8 to the entries, can be null. An entry is three f32: red, green, blue |
| 0x1b67ee0 + 0x18n: the sizes for layer n | f32 +0 smallest, f32 +4 largest |

A texture block is **loaded** when its address is not null and its u8 at +0x10 is not 0.

### 4.4 Rules

The layer's bytes are those of the net player in work, or those of the editor when nobody is in work. An entry of a list
is chosen by a byte modulo the number of entries; it is entry 0 when the list is missing or has no entries. Entry 0 of
the picture lists means "no picture".

**The plan:**

| `sl` | Chosen picture | Its texture | Spray picture | Its drip points | Drips sheet | `plan` | Failed |
|---|---|---|---|---|---|---|---|
| 1 | not 0 | loaded | loaded | there | loaded | 3 | stays |
| 1 | not 0 | loaded | loaded | there | not loaded | 1 | 1 |
| 1 | not 0 | loaded | loaded | none | does not matter | 1 | stays |
| 1 | not 0 | loaded | not loaded | does not matter | does not matter | 0 | 1 |
| 0 | not 0 | loaded | does not matter | does not matter | does not matter | 1 | stays |
| 0 or 1 | not 0 | not loaded | does not matter | does not matter | does not matter | 0 | 1 |
| 0 or 1 | 0 | does not matter | does not matter | does not matter | does not matter | 0 | stays |

`plan` 0 = the layer is not painted, 1 = it is painted, 3 = it is painted with drips. "Stays" means that a 1 from an
earlier layer is kept.

**The fields of `l`:**

| Field | Type | Needed when | Value |
|---|---|---|---|
| `angle` | `uint32_t` | `plan` is not 0 | f32: byte 1 as a part of a full turn, 0 = 0 and 255 = 2 pi |
| `data` | `const uint8_t *` | always | the address of the layer's 8 bytes in the manager |
| `decals` | `const uint8_t *` | `plan` is 3 | the set of drip points of the chosen picture |
| `plan` | `uint32_t` | always | see above |
| `red`, `green`, `blue` | `uint32_t` each | `plan` is not 0 | the bit patterns of the chosen colour; 0, 0, 0 when the list or its entries are missing |
| `scale` | `uint32_t` | `plan` is not 0 | f32: from the smallest size at byte 2 = 0 to the largest at 255, evenly. Without a list it is 0 |
| `texture` | `uint8_t *` | `plan` is not 0 | the texture block of the chosen picture |

A field that is not needed may have any value. `angle` and `scale` must be within a millionth part (relative) of the
exact value.

**The shared pictures.** At return `mask_info` must be the loaded block of the spray picture when `sl` is 1 and `plan`
is not 0, and `drips_info` the loaded block of the drips sheet when `plan` is 3. Otherwise their values do not matter
for this layer. The painter reads both after the call for layer 3, for all layers. So a block that an earlier layer
needs must still be there in the end. When the two pictures have to be asked for: 4.7.

### 4.5 Examples

The picture list of layer 1 has 5 entries, entry 2 has drip points G, entry 3 has none. The colours are 4, entry 1 is
(0.25, 0.5, 1). The sizes go from 0.2 to 1.2. Everything is loaded and failed is 0, if the row says nothing else.
Bytes = byte 0, 1, 2, 4 of layer 1.

| `sl` | In work | Bytes | Besides | `plan` | Other fields | Failed |
|---|---|---|---|---|---|---|
| 1 | 6 | 7, 0, 0, 5 | - | 3 | `data` image 0x17c3474, `decals` G, colour 0.25, 0.5, 1, `scale` 0.2, `angle` 0 | 0 |
| 1 | -1 | 3, 51, 255, 1 | - | 1 | `data` image 0x17c3450, colour 0.25, 0.5, 1, `scale` 1.2, `angle` 1.2566371 | 0 |
| 1 | 0 | 2, 255, 102, 0 | the drips sheet is not loaded | 1 | `scale` 0.6, `angle` 6.2831853 | 1 |
| 1 | 0 | 2, 0, 0, 0 | the spray picture is not loaded | 0 | - | 1 |
| 0 | 0 | 2, 0, 0, 0 | neither shared picture is loaded | 1 | - | 0 |
| 0 | 0 | 2, 0, 0, 0 | the layer's texture block is null | 0 | - | 1 |
| 1 | 0 | 5, 9, 9, 9 | nothing is loaded | 0 | `data` image 0x17c3474 | 0 |
| 1 | 0 | 2, 0, 0, 0 | no picture list | 0 | - | 0 |
| 1 | 0 | 3, 0, 255, 1 | no colours, no sizes | 1 | colour 0, 0, 0, `scale` 0 | 0 |
| 1 | 0 | 0, 0, 0, 0 | failed is 1 | 0 | - | 1 |

**The shared pictures over several calls**, `sl` 1, the same two variables each time, everything loaded. Layer 1 gets the
bytes 2, 0, 0, 0 for the first call (plan 3), 3, 0, 0, 0 for the second (plan 1) and 0, 0, 0, 0 for the third (plan 0).
After each call `mask_info` is the block of the spray picture and `drips_info` the block of the drips sheet.

### 4.6 Building

- There is no C library, and the compiler may still put calls to `memcpy` or `memset` in, for a colour that is copied or
  zeroed for example. The finished object file may want only the functions named in 4.2; look at its list of undefined
  symbols.
- The two names are `U3X_RO` arrays.
- The helper is built without SSE, so C++ `float` arithmetic is not possible. Use the `f_...` functions of CONVENTIONS.h
  on the bit patterns.

---

## 5. `u3x_hat_mods`, `u3x_hat_icon`: what a hat does and how the card shows it

### 5.1 Purpose

A character's look has five parts that the player can choose: the hat is part 0, the others are parts 1 to 4. An item
for such a part can come with modifiers. A modifier is a pair of a stat and a value, for example "reload, 1.1".

The game keeps a list of modifiers for each net player and builds it anew when something changes. Straight after that it
calls `u3x_hat_mods`, which adds what the worn parts bring. `u3x_hat_icon` gives the icon for one modifier of the
worn hat; the player card in a match shows the first two.

### 5.2 Interface

```cpp
extern "C" U3X_FN void u3x_hat_mods(uintptr_t base, void *s, uint8_t *player);
extern "C" U3X_FN uint8_t *u3x_hat_icon(uintptr_t base, void *s, uint8_t *player, int32_t i);
```

`base` is the load address of the game image; "image 0x..." below means `base + 0x...`. `s` is the helper's own state; it
is only handed on. Both functions run in the game thread.

`player` is a net player's record, or null. `i` is the number of the modifier, 0 or more. Result of `u3x_hat_icon`: the
icon's texture, or null for "no icon".

What they may call. All but the last are queries:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3h_ext(void);` | the helper's own data. "Ec word n" below is the u32 at `u3h_ext()` + 0x4450 + 4n. "+1" means: one higher at return than at the call. An ec word that no rule names stays as it is |
| `extern "C" uint8_t *u3h_np119(void);` | the notes about the ten net players (5.3) |
| `extern "C" uint8_t *u3x_netgame_cur(uintptr_t base, void *s);` | the record of the current kind of game, or null |
| `extern "C" uint8_t *u3x_stat_icon(uintptr_t base, void *s, uint32_t stat, uint32_t value);` | the icon for a modifier, or null |
| `extern "C" uint8_t *u3x_sym_table(void *s, uint32_t id);` | one of the game's tables, or null. Id 0xb8a3581b = the table of modifiers (5.3) |
| image 0x73fbc0: `uint8_t (uintptr_t image_0x17cb060)` | not 0 = this game allows boosters and hats. The argument is the address of image 0x17cb060. Call it only while multiplayer is active: outside it can reset player 1's profile |
| image 0x784b20: `const uint8_t *(uint8_t *player, uint32_t zero)` | the look of this player's character, or null |
| image 0x9952a0: `const uint8_t *(uint64_t zero, uint32_t look_0, uint32_t look_1, uint32_t part, uint32_t choice)` | the item for a choice, or null = no item. `look_0`, `look_1` = the first two bytes of the look, `part` = 0..4, `choice` = this part's byte of the look |

The last two image functions are only known in one version of the game. They may be called only if their first 12 bytes
are these:

| Function | First 12 bytes |
|---|---|
| image 0x784b20 | 55 48 89 e5 41 56 53 48 89 fb 40 0f |
| image 0x9952a0 | 55 48 89 e5 41 57 41 56 41 55 41 54 |

### 5.3 Fields

| Place | Type | Meaning |
|---|---|---|
| image 0x17cb3f0 | 10 records of 0x9c0 bytes | the net players |
| image 0x17d1868 | u32 | state of the match, 0 = there is none |
| image 0x17d5c61 | u8 | not 0 = multiplayer is active |
| ec word 0 | u32 | bit 0x40 = the hats' modifiers are switched off |
| ec words 47, 48, 49 | u32 | three counters |
| item +0 | u32 | id of the item |
| kind of game +0x6c | u32 | not 0 = no boosters and hats in this kind of game |
| look +0, +1 | u8 each | which character |
| look +2 .. +6 | u8 each | the choices for the parts 0 .. 4 |
| net player +0x84c | u32 | number of modifiers in the list, at most 16 |
| net player +0x850 | 16 entries of 16 bytes | the list |
| notes +8k+5 | u8 | not 0 = net player k has switched the hats' modifiers off |

A player whose record is not one of the ten has no note and counts as "not switched off".

The table of modifiers: s32 +0 number of rows, pointer +8 to the rows (can be null). A row has 16 bytes: u32 +0 id of
an item, s32 +4 number of pairs, pointer +8 to the pairs (can be null). A pair has 8 bytes: u32 +0 stat, u32 +4 value.
An item can have more than one row.

### 5.4 `u3x_hat_mods`

Modifiers are added only if all of this holds; otherwise nothing changes, not even a counter:

| About | Condition |
|---|---|
| the game version | both functions of 5.2 have the right first bytes |
| the kind of game | there is no record for it, or the record's +0x6c is 0 |
| the match | there is one, and image 0x73fbc0 allows boosters and hats |
| the player | not null, and has not switched the hats' modifiers off |
| the switch | bit 0x40 of ec word 0 is 0 |
| the table of modifiers | is there |
| multiplayer | is active |

If it holds, ec word 48 is one higher, even when nothing gets added.

The list gets one more entry for every pair of every row that has the id of a worn item. The entries stand in this
order: by part, 0 to 4; for one part by row of the table; for one row by pair. That order can be seen, because the list
has only 16 places: what does not fit is left out. If at least one pair found no place, ec word 49 is one higher (once
per call).

| Offset in the entry | Type | Value |
|---|---|---|
| +0x0 | u32 | stat of the pair |
| +0x4 | u32 | value of the pair |
| +0x8 | u32 | part + 2 |
| +0xc | u8 | 4 |
| +0xd | u8 | 0 |
| +0xe | 2 bytes | not used, stay as they are |

Net player +0x84c is higher by the number of new entries, and so is ec word 47. The entries that the game has put into
the list stay.

### 5.5 `u3x_hat_icon`

The icon is `u3x_stat_icon` of pair `i` of the first row that has the id of the worn hat (part 0). Later rows with the
same id do not matter here.

The result is null when one of these is missing: the player, the right game version, the look, the table or its rows,
the hat, a row for it, its pairs, pair `i`. It is also null when the player has switched the hats' modifiers off, and
when `u3x_stat_icon` has none. Nothing else changes, no counter. The switch bit 0x40 and the state of the match do not
matter here.

### 5.6 Examples

The look is 1, 0, followed by the choices. Item 0x100 is the hat for choice 3, item 0x200 is part 2 for choice 1. All
other choices give no item. The table has these rows, in this order:

| Item | Pairs (stat, value) |
|---|---|
| 0x100 | (0xa1, 1.5), (0xa2, 0.5) |
| 0x200 | (0xb1, 2) |
| 0x300 | (0xc1, 1) |
| 0x100 | (0xa3, 3) |

Multiplayer is active, a match runs, the list has two entries of the game. The player is number 4.

| Choices | Besides | New entries: stat, +0x8 | Number after | Ec words 47, 48, 49 |
|---|---|---|---|---|
| 3, 0, 1, 0, 0 | - | (0xa1, 2), (0xa2, 2), (0xa3, 2), (0xb1, 4) | 6 | 4, 1, 0 |
| 3, 0, 1, 0, 0 | the list had 14 | (0xa1, 2), (0xa2, 2) | 16 | 2, 1, 1 |
| 3, 0, 1, 0, 0 | the list had 12 | (0xa1, 2), (0xa2, 2), (0xa3, 2), (0xb1, 4) | 16 | 4, 1, 0 |
| 0, 0, 0, 0, 0 | the list had 16 | none | 16 | 0, 1, 0 |
| 3, 0, 0, 0, 0 | player 4 has switched them off | none | 2 | 0, 0, 0 |
| 3, 0, 0, 0, 0 | player 5 has switched them off | (0xa1, 2), (0xa2, 2), (0xa3, 2) | 5 | 3, 1, 0 |
| 3, 0, 0, 0, 0 | no look | none | 2 | 0, 1, 0 |
| 3, 0, 0, 0, 0 | no match, or no table, or kind of game +0x6c is 1, or image 0x73fbc0 gives 0, or another version, or the switch bit | none | 2 | 0, 0, 0 |

| `u3x_hat_icon`, `i` | Hat choice | Besides | Result |
|---|---|---|---|
| 0 | 3 | - | the icon for (0xa1, 1.5) |
| 1 | 3 | - | the icon for (0xa2, 0.5) |
| 2 | 3 | - | null, although a later row has a third pair |
| 0 | 2 | - | null |
| 0 | 3 | player 4 has switched them off | null |
| 0 | 3 | the switch bit is set, no match | the icon for (0xa1, 1.5) |
| 0 | 3 | the player is null, or no table, or no look, or another version | null |

### 5.7 Building

- There is no C library, and the compiler may still put calls to `memcpy`, `memset` or `memcmp` in. The finished object
  file may want only the functions named in 5.2 and `u3h_ext`; look at its list of undefined symbols.
- Constant data, such as the first bytes of 5.2, goes into `U3X_RO` arrays only.

---

## 6. `u3x_taunt_want`: load a taunt before it is played

### 6.1 Purpose

A taunt's animations lie in a package of their own, which the game loads only when somebody asks for it. This function
asks for the package of one taunt.

### 6.2 Interface

`extern "C" U3X_FN void u3x_taunt_want(uintptr_t base, uint32_t id);`

`base` is the load address of the game image; "image 0x..." below means `base + 0x...`. The function runs in the game
thread.

`id` is the taunt's id: the name id of the name of its package.

What it may call. All but the last are queries:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3h_ext(void);` | the helper's own data. "Ec word n" below is the u32 at `u3h_ext()` + 0x4450 + 4n. "+1" means: one higher at return than at the call. An ec word that no rule names stays as it is |
| `extern "C" const char *u3h_taunt_row_name(uint32_t row);` | the name of the taunt in this row of the taunt table (6.3), or null = not known |
| `extern "C" int u3h_mp_code_is(uintptr_t base, uint32_t offset, const char *hex);` | 1 = the first 12 bytes of the function at this image offset are the 24 lower-case hex digits of `hex` |
| the pointer at image 0x1702720, can be null: `uint32_t (uint64_t zero, const char *name, uint64_t zero)` | the name id of a text |
| image 0x10e95b0: `uint64_t (const char *name)` | the hash of a package name |
| image 0x11f31b0: `const uint8_t *(uint32_t id, uint32_t module, uint32_t zero)` | one of the game's tables, or null. The taunt table has the id 0xb2b6e512 in the module 0x4240ef2e |
| image 0x10ebb90: `void (void *manager, const void *request)` | asks for a package. `manager` is the address of image 0x1afcf10. The request (6.3) is read during the call only |

The last three are only known in one version of the game. None of them may be called unless all three have the right
first bytes:

| Function | `hex` |
|---|---|
| image 0x10e95b0 | `554889e54157415641554154` |
| image 0x10ebb90 | `554889e54157415653504989` |
| image 0x11f31b0 | `554889e54156534883ec1049` |

### 6.3 Data

The taunt table: u32 +0 number of rows, pointer +8 to the rows. A row has 12 bytes, its u32 at +0 is the taunt's id. Row
0 stands for "no taunt"; its id is 0x0e69839d.

The request, 0x18 bytes, 8-byte aligned:

| Offset | Type | Value |
|---|---|---|
| +0x00 | u64 | hash of the package name |
| +0x08 | u32 | `id` |
| +0x0c | u16 | 0 |
| +0x0e | u8 | 1: load it soon |
| +0x0f | 9 bytes | 0 |

Ec words 32 and 34 are counters, 33 is a note.

### 6.4 Rules

The row that counts is the first one from row 1 on whose id is `id`; no later row is looked at. Its name is right when
it is known and its name id is `id`.

| Situation | Effect |
|---|---|
| the row is there and its name is right | the package is asked for, once. Ec word 32 +1, ec word 33 = `id` |
| the row is there, but its name is not known or has another name id, or the pointer at image 0x1702720 is null | ec word 34 +1 |
| no row counts, or there is no table | none |
| `id` is 0x0e69839d | none |
| another version of the game | none |

### 6.5 Examples

The table has the rows 0x0e69839d, X, Y, X. X is the name id of "taunt-a", Y that of "taunt-b". The names of the rows 1
to 3 are "taunt-a", "taunt-c", "taunt-a".

| `id` | Besides | Asked for | Ec words 32, 33, 34 |
|---|---|---|---|
| X | - | the hash of "taunt-a", X | 1, X, 0 |
| X | the name of row 1 is not known | nothing, although row 3 has a name | 0, 0, 1 |
| X | the pointer at image 0x1702720 is null | nothing | 0, 0, 1 |
| X | the number of rows is 1 | nothing | 0, 0, 0 |
| X | another version of the game | nothing | 0, 0, 0 |
| Y | - | nothing: "taunt-c" has another name id | 0, 0, 1 |
| 0x0e69839d | - | nothing | 0, 0, 0 |
| 0x12345678 | - | nothing | 0, 0, 0 |
| X | there is no table | nothing | 0, 0, 0 |

### 6.6 Building

- There is no C library, and the compiler may still put calls to `memset` in, for the zeros of the request above all. The
  finished object file may want only the functions named in 6.2 and `u3h_ext`; look at its list of undefined symbols.
- The three `hex` texts are `U3X_RO` arrays.

---

## 7. `u3x_h01_redress`: the lobby character puts on the chosen kit

### 7.1 Purpose

The lobby shows the player's own character. When the player chooses another hat, shirt or other part, the character
puts it on straight away. This function dresses the character that stands there in the parts the player has picked.

### 7.2 Interface

`extern "C" U3X_FN void u3x_h01_redress(uintptr_t base, uint8_t *cm);`

`base` is the load address of the game image; "image 0x..." below means `base + 0x...`. The function runs in the game
thread.
`cm` is the address of the kit manager (7.3). The caller is the helper's step for the lobby character, once per frame at
most, when the player has made another choice.

What it may call. The first five are queries:

| Function | Meaning |
|---|---|
| `extern "C" uint8_t *u3x_s16_char(uintptr_t base, uint8_t *cm);` | the character that stands in the lobby, or null |
| `extern "C" int u3x_h01_loaded(uintptr_t base, uint32_t id);` | 1 = the package with this name id is loaded, 0 = it is not |
| `extern "C" uint32_t u3h_crc_sid(const char *text);` | the name id of a text |
| image 0x995ec0: `int32_t (uint8_t *cm, int32_t user, int32_t side)` | the number of the character type this user has chosen for this side. `side` must be 0 or 1 |
| the character's own function: the entry at +0x1f8 of its function table, `void *(void *character)` | the object that moves the character's model, or null |
| that object's own function: the entry at +0x38 of its function table, `void (void *object, uint32_t message)` | gives it a message. 0x80e056d1 = "the model is a new one" |
| image 0x9964d0: `void (uint8_t *cm)` | stores the look the player has chosen (skin, colours) in the character |
| image 0x9965e0: `void (uint8_t *cm)` | paints the character in the colours of its stored look |
| image 0xbc8630: `void (uint8_t *character, const char *name, int32_t part)` | sets the name of one part of the character. The text is copied. An empty text takes the part off. The model does not change yet |
| image 0xbcb7c0: `void (uint8_t *character, const char *name, int32_t part)` | the same, and builds the model anew from the names of all eleven parts and the stored look. `name` must not be null |
| `extern "C" volatile uint32_t *u3h_s16_diag(void);` | sixteen u32 with notes for the log, "note n" below |
| `ext_eb()` (CONVENTIONS.h; it calls `u3h_ext`) | the helper's switch words. A query |

A function table is the pointer at +0 of an object.

### 7.3 Fields

| Place | Type | Meaning |
|---|---|---|
| `cm` +0x0 | s32 | side: 0 or 1, the two sides have a kit each |
| `cm` +0xe00 + 0x58 · side + 8k | pointer | the wanted name for part k = 0..10 of this side, NUL-terminated; it is also the name of the part's package. Can be null or any other number |
| `cm` +0x104c | u8 | 1 = somebody has asked for a new dressing |
| character +0x30 | u32 | kind of object; the name id of `Player` for a player's character |
| image 0x13ac250 | text | an empty text |
| image 0x17bde75 | u8 | not 0 = the menu belongs to user 1 |
| image 0x17bf714 | s32 | otherwise: the user the menu belongs to |

A wanted name is **there** when its pointer is at least 0x10000 and below 2^47 and its text is not empty. No alignment
is asked for.

### 7.4 When nothing gets dressed

| Situation | Effect besides 7.5's request byte |
|---|---|
| bit 0x08000000 of switch word 2 (`ext_eb()[2]`) is set, and the character type of the menu's user for this side is below 0 or above 63 | none |
| no character stands there, or it is not of the kind `Player` | note 7 is one higher |
| the side is not 0 or 1 | none |

If more than one row fits, "no character" goes before the others.

### 7.5 In every case: the request byte

`cm` +0x104c is 0 at return, with one exception: if somebody asks again while this function is at work (one of the
called game functions sets the byte to 1), that request must survive, so that the next frame serves it. So the byte
has to be cleared before the first call that changes something.

### 7.6 The dressing

At return, in all other cases:

| What | State |
|---|---|
| each part k = 0..10 | has the wanted name if this name is there and its package is loaded, else an empty one. Part 10 is set by image 0xbcb7c0, the others by image 0xbc8630, each exactly once |
| the model | has been built once, from all eleven names and the look the player has chosen |
| the object that moves the model | has got the message 0x80e056d1 once, if there is one. Its address counts only if it is one that `ptr_ok` (CONVENTIONS.h) accepts |
| the colours | have been painted once |
| note 3 | one higher |
| note 5 | the upper 16 bits: bit 16 + k is set for each part whose name is there but whose package is not loaded, all others are 0. The lower 16 bits stay |
| note 14 | bit 0x80000000 is set, the others stay |

The order that matters:

| First | Later | Why |
|---|---|---|
| image 0x9964d0 | image 0xbcb7c0 and image 0x9965e0 | both use the look that is stored in the character |
| all ten calls of image 0xbc8630 | image 0xbcb7c0 | the model is built from the names of all parts |
| image 0xbcb7c0 | asking for the object that moves the model, and its message | the object must find the new model when the message comes |
| image 0xbcb7c0 | image 0x9965e0 | the colours go onto the new model, and only if the character wears the wanted names |

The ten calls of image 0xbc8630 may come in any order, and so may the message and image 0x9965e0. The notes and the
queries have no order.

### 7.7 Examples

The character stands there, is a `Player`, and has an object that moves its model. The side is 0. Wanted: part 0
"hat-a", part 3 "shirt-b", part 10 "shoes-c", all others null. All three packages are loaded; note 5 is 0x12340005, all
other notes are 0, the request byte is 1.

| Besides | Names at return: part 0, 3, 10 | Notes 3, 5, 7, 14 | Request byte |
|---|---|---|---|
| - | hat-a, shirt-b, shoes-c | 1, 0x00000005, 0, 0x80000000 | 0 |
| "shirt-b" is not loaded | hat-a, empty, shoes-c | 1, 0x00080005, 0, 0x80000000 | 0 |
| "hat-a" and "shoes-c" are not loaded | empty, shirt-b, empty | 1, 0x04010005, 0, 0x80000000 | 0 |
| the pointer for part 0 is 0x1234, part 3 has an empty text | empty, empty, shoes-c | 1, 0x00000005, 0, 0x80000000 | 0 |
| the side is 1; there part 3 is "shirt-d", loaded, the rest null | empty, shirt-d, empty | 1, 0x00000005, 0, 0x80000000 | 0 |
| image 0xbcb7c0 sets the request byte to 1 | hat-a, shirt-b, shoes-c | 1, 0x00000005, 0, 0x80000000 | 1 |
| the character has no object that moves its model | hat-a, shirt-b, shoes-c; no message | 1, 0x00000005, 0, 0x80000000 | 0 |
| the switch bit is set, the character type is 63 | hat-a, shirt-b, shoes-c | 1, 0x00000005, 0, 0x80000000 | 0 |

In all these rows the parts 1, 2 and 4 to 9 are empty, the model is built once and painted once.

| Besides | Dressed | Notes 3, 5, 7, 14 | Request byte |
|---|---|---|---|
| the switch bit is set, the character type is 64 | no | 0, 0x12340005, 0, 0 | 0 |
| the switch bit is set, the character type is -1 | no | 0, 0x12340005, 0, 0 | 0 |
| no character | no | 0, 0x12340005, 1, 0 | 0 |
| the character is of another kind | no | 0, 0x12340005, 1, 0 | 0 |
| no character, and the side is 2 | no | 0, 0x12340005, 1, 0 | 0 |
| the side is 2 | no | 0, 0x12340005, 0, 0 | 0 |

### 7.8 Building

- There is no C library, and the compiler may still put calls to `memcpy` or `memset` in, for a list of eleven names
  above all. The finished object file may want only the functions named in 7.2 and `u3h_ext`; look at its list of
  undefined symbols.
- The text `Player` is a `U3X_RO` array.

### 4.7 When the spray picture and the drips sheet have to be asked for

The game's loader loads one picture at a time. A picture that is asked for while another one is loading is not remembered:
it has to be asked for again in a later painting. So the order in which missing pictures are asked for is the order in which
they arrive. A spray picture that is only asked for when the layers' own pictures are there comes last, and the clothes in
the menus then show their first sprayed picture later.

A **painting** is a set of four calls for the layers 0, 1, 2, 3 with the same `sl` and the same two variables, both null
before layer 0. An emblem is painted flat first and sprayed straight after it, in the same frame.

| Picture | When a call returns, the picture is loaded, or it has been asked for in this painting (in this call or in one for a lower layer) |
|---|---|
| spray picture | after every call: flat and sprayed, an empty layer too, the layer's own picture loaded or not |
| drips sheet | after every call that gives a `plan` other than 0: flat and sprayed, with and without drip points |

- A layer that is not empty asks for its own picture before the spray picture.
- Once per painting is enough. A picture that has been found loaded need not be asked for again in the same painting. An
  empty layer need not ask for its own picture.
- `plan` and "failed" follow the table in 4.4: a flat layer never waits for one of the two pictures, a layer without drip
  points never waits for the drips sheet, and asking for a picture that is not needed yet does not set "failed".
- `mask_info` and `drips_info` may be set in a flat call.

| Example: `sl`, layer 0 of a painting | Asked for |
|---|---|
| 0, own picture not loaded | own picture, then the spray picture |
| 0, own picture loaded, no drip points | own picture, spray picture, drips sheet |
| 0 or 1, empty layer | spray picture |
| 1, own picture loaded or not, spray picture not loaded | own picture, then the spray picture; `plan` 0, failed 1 |

## 8. Details

- 4.3: the order of the fields of `Layer` does not matter. A picture list with entries whose pointer at +8 is null: no
  picture has drip points, everything else as usual. A colour list with 0 entries has no entry to show: 0, 0, 0.
- Chapter 2: `u3h_emb_profile` gives null for every user while there are no profiles. The new user then stands at +0x4c, +0x04
  is 4 and the layers at +0x08 stay. The word 120 of the helper's own words rises by 1 with a new request and with one that is
  already running. `emb_notes_left` is an ordinary variable of the emblem manager's group with external linkage.
- Everywhere: a table without rows counts as empty.
