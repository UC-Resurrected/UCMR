# S18. Ten small functions from different places

The code: `../reimpl2/S18/part.cpp` (the nine blocks `small-rest`), written from this text only. The functions stand where
they always stood: chapter 1 in `G08_lan_room_client.md` and `G13_online_backend_in.md`, 2 in `G55_hat_stat_lines_box_quads.md`, 3 in
`G52_anim_visitors.md`, 4 in `G32_menu_actions.md`, 5 in `film_helpers.md`, 6 in `G06_cinema_rows.md`, 7 in
`G56_emblem_raster.md`, 8 in `G41_out_of_bounds.md`, 9 in `G20_invites.md`. The chapters have nothing to do with each other. Each one stands alone:
it can be taken out and used without the others. Chapter 1 has two functions, because they do a common job.

| Chapter | Function | What the player gets from it |
|---|---|---|
| 1 | `u3x_lan_netinit`, `u3x_online_netinit` | multiplayer starts: a LAN party or an online party can be made |
| 2 | `u3x_box_item` | the shaded box behind each tab of a menu's tab strip |
| 3 | `u3x_v_push` | sounds and other effects of another player's animations |
| 4 | `u3x_start_match_catch` | "Start Match" in a party's lobby |
| 5 | `u3x_rp_screenshot_step` | nothing useful: it only ends a request that cannot be fulfilled here |
| 6 | `u3x_k23_rep` | a held button moves the tab cursor again and again |
| 7 | `u3x_sincos119`, `u3x_sincos_bind` | emblems look the same in every player's game |
| 8 | `u3x_vis_axis` | the game knows when somebody leaves the playable area |
| 9 | `u3x_invite_accept` | "Accept" on an invite in the Friends page |

Words used in all chapters:

- `base` is the load address of the game image; "image 0x..." means `base + 0x...`. Offsets of fields are in bytes.
- Rules are outcomes. Any code with these outcomes is right, whatever its shape. Reading memory and calling a function
  marked "query" may happen as often as you like and in any order. Where an order matters, the chapter says so and why;
  everything else is free. Tables list their rows by address, by number or by letter, not in an order of work.
- "Word n of eb" is `ext_eb()[n]`, "word n of ea" is `ext_ea()[n]` (CONVENTIONS.h). "Word n of ec" is the u32 at
  `u3h_ext() + 0x4450 + 4 * n`. They are diagnostic words and switches of the helper.
- All functions run in the game's own thread (chapter 2: in the game's drawing), one call at a time.
- There is no C library: `memcpy`, `memset`, `memmove` and `memcmp` do not exist. The compiler can still put calls to them
  in, for copied or zero-filled blocks above all. The finished object file may want only the functions that the chapter
  names and `u3h_ext`; look at its list of undefined symbols.

---

## 1. `u3x_lan_netinit` and `u3x_online_netinit`: the network part of the multiplayer start

### 1.1 Purpose

When multiplayer starts, the helper makes a "backend", the object through which the game's sessions talk to the network.
One kind serves LAN play, the other online play. The start then gives the player a new, empty party, connects the match
session and the party session to the backend and opens the network. Exactly one of the two functions runs per start.

### 1.2 Interface

`extern "C" U3X_FN void u3x_lan_netinit(uintptr_t base, void *s);`
`extern "C" U3X_FN int u3x_online_netinit(uintptr_t base, void *s);`

`s` is the helper's state object. The online function gives 0 = started, -1 = failed.

What they may call:

| Function | Used by | Meaning |
|---|---|---|
| game function image 0x7a2360, `void (void *session)` | both | empties a session: no members, no room, and no backend (it clears the link at +8). It does not touch the seven fields of 1.4 or the pool number at +0x14 |
| `extern "C" int32_t u3h_gt_open(uintptr_t base);` | both | opens the game's network sockets; 0 = open, anything else = not possible. It does not look at the sessions |
| `extern "C" void *u3h_lnb_setup(uintptr_t base, void *s);` | LAN | makes the LAN backend and registers it with the game; result = the object, never null |
| `extern "C" void u3h_cm_init_lan(uintptr_t base);` | LAN | gives the game's connection table its start values for LAN play |
| `extern "C" void *u3x_onb_setup(uintptr_t base);` | online | makes the online backend and registers it with the game; result = the object, never null |
| `extern "C" void u3x_cm_reset_entry(uint8_t *entry);` | online | empties one entry of the connection table |
| `extern "C" void u3h_pl_open(uintptr_t base);` | online | opens the direct link to other players |

### 1.3 The backend

The object starts with a pointer to its function table (8-byte entries). Each function gets the object first and gives an
s64.

| Entry | Further arguments | Meaning |
|---|---|---|
| 0 | none | start the backend; 0 = it works |
| 3 | a session | attach the session: from now on the backend serves it. The session's link at +8 then points to the backend. A backend serves its sessions in the order in which they were attached |
| 8 | a session, an s32 | 1 = other players may come into the session's room. The online backend refuses this for a session that is not attached to it. The LAN backend does nothing here |

### 1.4 "A new party"

Both functions use this rule. The match session is at image 0x17d6420, the party session at image 0x17dc298. A new party
means, when the function returns:

- the party session has been emptied by the game function of 1.2, once. The match session has not (the caller did that);
- the match session and the party session are attached to the new backend, each once, the match session first, so that
  the backend serves it first;
- these fields of the party session have these values, and the bytes between them are untouched:

| Offset | Type | Meaning | Value |
|---|---|---|---|
| +0x1334 | u8 | the player wants to leave the party's room | 0 |
| +0x1338 | u32 | state of the party | see 1.5 and 1.6 |
| +0x1340 | u64 | a room that waits to be joined | 0 |
| +0x1348 | u8 | the game is making a party for somebody who wants to join | 0 |
| +0x1370 | u32 | part of the party's state, meaning not known | 0 |
| +0x1374 | u8 | belongs to the waiting room | 0 |
| +0x1375 | u8 | part of the party's state, meaning not known | 0 |

The party has to be emptied before it is attached, because emptying takes the link to the backend away. Apart from this
and the order of the two attachments, everything in this rule may happen in any order.

### 1.5 `u3x_lan_netinit`: rules

"Solo play is off" = bit 1 (value 2) of word 0 of eb is set. Normally it is clear: a player without a working network can
still play alone.

| The backend's start | Solo play | The sockets | New party | Connection table |
|---|---|---|---|---|
| gives 0 | any | open | yes | set for LAN |
| gives 0 | on | not possible | yes | set for LAN |
| gives 0 | off | not possible | yes | not touched |
| gives another number | on | open or not | yes | set for LAN |
| gives another number | off | not asked for | no, both sessions stay as they are | not touched |

- The backend is made once and started once. The sockets are asked for at most once.
- Word 66 of eb = the low 32 bits of what the backend's start gave, in every case.
- The state of a new party is 1 when the LAN byte (u8 at image 0x17d5c60) is not 0, else 0.
- Entry 8 need not be called for LAN play. One call of it for the party with the value 1 does no harm.

### 1.6 `u3x_online_netinit`: rules

| The backend's start | The sockets | New party | Pool number | Connection table | Direct link | Word 150 of eb | Result |
|---|---|---|---|---|---|---|---|
| gives 0 | open | yes | yes | yes | opened once | 6 | 0 |
| gives 0 | not possible | yes | yes | not touched | not opened | 5 | -1 |
| gives another number | not asked for | no, both sessions stay as they are | not touched | not touched | not opened | 4 | -1 |

- The backend is made once and started once. Word 130 of eb = the low 32 bits of what the backend's start gave.
- The state of a new party is 0.
- Other players may come into the new party's room: entry 8 is called once for the party with the value 1, after the party
  was attached (see 1.3).

**Pool number.** The u32 at +0x14 of the party session is sent along when the party makes a room. The game's scripts
have a list of numbers that are allowed here. The party gets one of them by chance, so that the parties of all players
spread over the list: each number is about equally likely, and two starts can give different ones. How chance is made is
free (the game clock, s32 at image 0x17b4ba4, 300 ticks per second, is one source).

The list is found through the lookup function whose address is the pointer at `s` + 656 (null = there is none; query):
`const void *const *(uint32_t id)` with the id 0x8653fbe2. The result, when not null, points to a pointer to the list. The
list is: u32 how many numbers at +0, pointer to the u32 numbers at +8. When the function, the result, the pointer to the
list, the pointer to the numbers or the numbers themselves are missing (null, or how many = 0), the pool number stays as
it is and the start goes on.

**Connection table**, at image 0x17f31b0. After a successful start:

| Offset | Type | Meaning | Value |
|---|---|---|---|
| +0 | s32 | number for the next connection | 0x1234 |
| +8 + 0x220 * i, i = 0 .. 31 | entry | one connection | emptied by `u3x_cm_reset_entry`, each once |
| +0x4408 | u32 | how many names are blocked | 0 |
| +0x4d90 | 0x24 bytes | the player's own network name | the 0x24 bytes at image 0x17d6010 |
| +0x4db4 | u8 | 1 = LAN, 0 = online | 0 |

No other byte of the table changes. The table, the direct link, the pool number and the diagnostic words may be done in any
order; only what 1.4 and the table above say about order and about "not opened" has to hold.

### 1.7 Examples

`u3x_lan_netinit`, with fields 0xaa in the party before the call:

| Start gives | Word 0 of eb | LAN byte | Sockets | Word 66 | Party state after | Attached | Connection table |
|---|---|---|---|---|---|---|---|
| 0 | 0x11 | 1 | open | 0 | 1 | match, party | set |
| 0 | 0x11 | 0 | open | 0 | 0 | match, party | set |
| 0 | 0x13 | 0xff | open | 0 | 1 | match, party | set |
| 0 | 0x13 | 1 | -1 | 0 | 1 | match, party | not touched |
| 0 | 0x11 | 1 | -1 | 0 | 1 | match, party | set |
| -1 | 0x11 | 1 | open | 0xffffffff | 1 | match, party | set |
| -1 | 0x13 | 1 | not asked | 0xffffffff | 0xaaaaaaaa | none | not touched |
| 0x100000000 | 0x13 | 1 | not asked | 0 | 0xaaaaaaaa | none | not touched |

`u3x_online_netinit`, with 0x55555555 as pool number before the call:

| Start gives | List | Sockets | Result | Word 130 | Word 150 | Pool number after |
|---|---|---|---|---|---|---|
| 0 | 7 numbers | open | 0 | 0 | 6 | one of the 7 |
| 0 | 1 number | open | 0 | 0 | 6 | that number |
| 0 | 0 numbers | open | 0 | 0 | 6 | 0x55555555 |
| 0 | pointer to the numbers is null | open | 0 | 0 | 6 | 0x55555555 |
| 0 | pointer to the list is null | open | 0 | 0 | 6 | 0x55555555 |
| 0 | lookup gives null | open | 0 | 0 | 6 | 0x55555555 |
| 0 | no lookup function | open | 0 | 0 | 6 | 0x55555555 |
| 0 | 7 numbers | -1 | -1 | 0 | 5 | one of the 7 |
| -1 | 7 numbers | not asked | -1 | 0xffffffff | 4 | 0x55555555 |
| 5 | 7 numbers | not asked | -1 | 5 | 4 | 0x55555555 |

Over many starts at different clock values every number of the list turns up, none much more often than the others.

---

## 2. `u3x_box_item`: the shaded box behind a tab

### 2.1 Purpose

A menu page can have a strip of tabs, and behind each tab belongs a softly shaded box, with a shadow if the page wants one.
The game lays these boxes out but does not draw them. The helper looks at each menu item just before the game draws it; this
function draws the item when it is such a box.

### 2.2 Interface

`extern "C" U3X_FN int u3x_box_item(uintptr_t base, const uint64_t *r);`

Result: 1 = the item is dealt with, the game does not draw it. 0 = not ours, the game goes on as usual.

`r` points to 13 quadwords, what the game's drawing function was called with. Only these matter:

| Quadword | Meaning |
|---|---|
| r[2] | horizontal place of the item in its area: the low 32 bits, signed |
| r[3] | address of the area: four floats x, y, width, height |
| r[5] | the drawing context, handed on as it is |
| r[6] | address of the style: ten floats, see below |
| r[7] | address of the item |
| r[11] | vertical place of the item in its area: the low 32 bits, signed |

| Item | Type | Meaning |
|---|---|---|
| +0 | u32 | kind of item; 0x2d = the box behind a tab |
| +0x3c, +0x40 | float | width, height |

| Style | Meaning | Style | Meaning |
|---|---|---|---|
| [0] | scale | [5] | distance of the shadow in pixels, 0 = no shadow |
| [1], [2], [3] | red, green, blue, 0 to 1 | [6], [7] | not used |
| [4] | opacity, 0 to 1 | [8], [9] | shift to the right, shift down, in pixels |

What it may call (all of them exist and stay as they are):

| Function | Meaning |
|---|---|
| `extern "C" uint64_t u3x_gradient_texture(uintptr_t base);` | the picture of the shading; 0 = it is not loaded. Query |
| `extern "C" void u3x_box_quad(uintptr_t base, uint64_t context, uint64_t texture, const uint8_t *item, uint32_t x, uint32_t y, uint32_t argb);` | draws the picture in the item's size with its top left corner at `x`, `y` (float patterns) in the colour `argb` (opacity in bits 24 to 31, red 16 to 23, green 8 to 15, blue 0 to 7). It mixes in the item's own tint |
| `extern "C" uint32_t u3h_h13_mode(void);` | a test switch, 0 to 3. Only the value 1 matters here. Query |
| `extern "C" uint32_t *u3h_w03_diag(void);` | eight diagnostic words d[0..7] |

### 2.3 What happens to an item

An address is usable when it is at least 0x10000, below 2^47 and a multiple of 4. The game's two drawing functions are as
expected when the u32 at image 0xe42310 and the u32 at image 0x11b89b0 are both 0xe5894855.

| Case | Condition | Result | Drawn | Counters that go up by one |
|---|---|---|---|---|
| A | the item's address is not usable, or its kind is not 0x2d | 0 | nothing | none |
| B | a box, but bit 2 (value 4) of word 240 of ea is clear | 0 | nothing | d[0], d[1] |
| C | a box, switch on; the address of the area or of the style is not usable, or a drawing function is not as expected | 0 | nothing | d[0], d[2] |
| D | a box, none of B and C, but it cannot be seen: its opacity is below 1/255, or its scale is below 0.001 | 1 | nothing | d[0] |
| E | a box that can be seen, but there is no picture | 1 | nothing | d[0], d[4] |
| F | a box that can be seen, with a picture | 1 | the shadow if it has one, and the box | d[0] |

Each counter d[k] has a twin, word 164 + k of ec, that goes up with it. (`u3x_box_quad` looks after d[3], d[5], d[6] and
d[7] and their twins itself.)

### 2.4 The drawing (case F)

- The box is drawn over its shadow, so the shadow comes first.
- Both get the picture of `u3x_gradient_texture` and the same context: r[5], or 0 when the test switch is 1. Word 175 of ec
  is 1 when that context is not 0, else 0.
- **Place of the box**, in each direction by itself. The place value 0 = at the start of the area (left, top); 2 = its far
  side touches the area's far side; every other value, negative ones too = in the middle of the area. The style's shift is
  added.
- **Colour of the box**: the style's colour and opacity, each as a byte: 255 times the value, without the fraction.
- **There is a shadow** when the style's distance is more than 0.001.
- **Place of the shadow**: straight below the box's place, by the distance rounded to whole pixels (2.4 gives 2, 2.5
  gives 3).
- **Colour of the shadow**: black. Its opacity as a byte is 255 * (opacity of the box) * H * D without the fraction. H is a
  quarter of the distance, but not more than 0.5. D is 0.5 for a dark box (red, green and blue all below 0.15), else 1.
- Exactness: a place may be off by 0.01 pixel. A byte may be off by 1 where the exact product lies next to a whole number.
- Colour values and opacities outside 0 to 1, and floats that are no number, do not occur.

### 2.5 Examples

All with an item of 100 x 40, an area at (10, 20) of 300 x 60, scale 1, switch on, test switch 2 unless the row says
otherwise. "Place" = horizontal, vertical.

| Place | Red, green, blue | Opacity | Shadow distance | Shift | Result | Drawn, in this order: x, y, colour |
|---|---|---|---|---|---|---|
| 0, 0 | 1, 0.5, 0.25 | 1 | 0 | 0, 0 | 1 | 10, 20, 0xffff7f3f |
| 2, 2 | 1, 0.5, 0.25 | 1 | 0 | 0, 0 | 1 | 210, 40, 0xffff7f3f |
| 1, 1 | 1, 0.5, 0.25 | 0.5 | 0 | 3, -2 | 1 | 113, 28, 0x7fff7f3f |
| -1, 7 | 1, 0.5, 0.25 | 1 | 0 | 0, 0 | 1 | 110, 30, 0xffff7f3f |
| 0, 0 | 1, 0.5, 0.25 | 1 | 1 | 0, 0 | 1 | 10, 21, 0x3f000000; 10, 20, 0xffff7f3f |
| 0, 0 | 1, 0.5, 0.25 | 1 | 4 | 0, 0 | 1 | 10, 24, 0x7f000000; 10, 20, 0xffff7f3f |
| 0, 0 | 0.1, 0.1, 0.1 | 0.5 | 2.4 | 0, 0 | 1 | 10, 22, 0x1f000000; 10, 20, 0x7f191919 |
| 0, 0 | 0.1, 0.1, 0.15 | 1 | 2.5 | 0, 0 | 1 | 10, 23, 0x7f000000; 10, 20, 0xff191926 |
| 0, 0 | 1, 1, 1 | 1 | 0.001 | 0, 0 | 1 | 10, 20, 0xffffffff |
| 0, 0 | 1, 1, 1 | 0.003 | 3 | 0, 0 | 1 | nothing |

(0.15 as a float is not below 0.15, so the eighth box is not dark.)

| Change to a plain white box at 0, 0 | Result | Drawn | Counters |
|---|---|---|---|
| scale 0, distance 3 | 1 | nothing | d[0] |
| no picture | 1 | nothing | d[0], d[4] |
| test switch 1 | 1 | 10, 20, 0xffffffff with the context 0; word 175 of ec = 0 | d[0] |
| bit 2 of word 240 of ea clear, all other bits set | 0 | nothing | d[0], d[1] |
| kind 0x2c | 0 | nothing | none |
| address of the item 0, or not a multiple of 4 | 0 | nothing | none |
| address of the area 0, or not a multiple of 4 | 0 | nothing | d[0], d[2] |
| address of the style 0xfffc, or 2^47 | 0 | nothing | d[0], d[2] |
| the u32 at image 0xe42310 is 0, or the one at image 0x11b89b0 is 0x90909090 | 0 | nothing | d[0], d[2] |

---

## 3. `u3x_v_push`: an animation goes into the list of a pose snapshot

### 3.1 Purpose

The pose of another player's character arrives as a small stream of animations. For animations that have effects of their
own (a step sound, for example) the helper keeps a list, so that the game can play these effects. This function gets one
animation of the stream and puts it into the list if it has effects.

### 3.2 Interface

`extern "C" U3X_FN void u3x_v_push(void *visitor, uint32_t phase, uint8_t *anim);`

`phase` is how far the animation has got (a float pattern, only stored). `anim` is the animation; it may be null.

| Record | Offset | Type | Meaning |
|---|---|---|---|
| visitor | +0x120 | u64 | load address of the game image |
| visitor | +0x128 | pointer | the list |
| visitor | +0x144 | u32 | key of the animation that this function saw last, 0 = it had no effects. A later part of the stream can refer back to the animation with it |
| animation | +0x28 | pointer | its movement data, null = it has none |
| animation | +0x48 | pointer | its effects, null = none: u32 key at +0, u32 how many effects at +4 |
| list | +0 | 22 entries of 0x18 bytes | see 3.3 |
| list | +0x210 | u32 | how many entries are in use |

What it may call:
`extern "C" uint8_t *u3h_stream_root(uintptr_t base, uint8_t *anim, uint32_t *phase);` Long animations are stored in
pieces. For a piece it gives the whole animation, for everything else null. It writes a number to `*phase`, which has to
point to a u32 and is of no use here. Query.

### 3.3 Rules

An animation counts when it is not null, has movement data, and has an effects record that says at least 1 effect.

| The animation | Entries in use before | Key in the visitor after | List after |
|---|---|---|---|
| does not count | any | 0 | as before |
| counts | 0 .. 21 | the key of its effects | one entry more, behind the others |
| counts | 22 or more | the key of its effects | as before; word 102 of ec is one higher |

The new entry:

| Offset | Type | Value |
|---|---|---|
| +0 | u32 | the key of the effects |
| +8 | pointer | the whole animation when `anim` is a piece of one, else `anim` |
| +0x10 | u32 | `phase`, also for a piece |
| +0x14 | u8 | 1 (the entry is valid) |
| +0x15 | u8 | 0 (nothing has referred back to it yet) |

The other bytes of the entry and all other entries keep what they had. No order has to be kept.

### 3.4 Examples

With the key 0xabc123 and `phase` 0x3f200000:

| Animation | Entries before | Key after | Entries after | New entry |
|---|---|---|---|---|
| null | 3 | 0 | 3 | none |
| no effects record | 3 | 0 | 3 | none |
| effects record with 0 effects | 3 | 0 | 3 | none |
| 1 effect, no movement data | 3 | 0 | 3 | none |
| 1 effect | 0 | 0xabc123 | 1 | entry 0: 0xabc123, the animation, 0x3f200000, 1, 0 |
| 5 effects, a piece of W | 21 | 0xabc123 | 22 | entry 21: 0xabc123, W, 0x3f200000, 1, 0 |
| 1 effect | 22 | 0xabc123 | 22 | none, word 102 of ec one higher |
| 1 effect, a piece of W | 23 | 0xabc123 | 23 | none, word 102 of ec one higher |

---

## 4. `u3x_start_match_catch`: Start Match in a party's lobby

### 4.1 Purpose

The lobby of a party has the entry "Start Match". For the player who leads the party it starts the search for a match, and
the other members are told to come along. For a member it means: leave this party. In both cases the player first leaves the
match room he may still be in.

### 4.2 Interface

`extern "C" U3X_FN int u3x_start_match_catch(uintptr_t base, void *s, uint32_t id);`

`s` is the helper's state object, `id` the menu action. Result: 1 = the action was this one and is done, 0 = another action.

| Place | Type | Meaning |
|---|---|---|
| image 0x17b4ba4 | s32 | game clock |
| image 0x17bd080 | object | the menu |
| image 0x17d6420 | object | the match session |
| image 0x17dc298 | object | the party session |
| image 0x1b68810 | u32 | state of the game's network play; 20 = "look for a match now" |
| image 0x1b68814 | s32 | game clock at the moment this state began |
| session +8 | pointer | the session's backend, null = none. A backend starts with a pointer to its function table (8-byte entries), which can be null too |
| session +0x18 | u64 | id of the room the session is in, 0 = none |
| session +0xc8 | u8 | 0 = the session is just leaving its room |
| session +0x12e4, +0x12e8 | u32 | our own member number, the member number of the room's host |
| session +0x1334 (party only) | u8 | 1 = the player wants to leave the party's room |
| `s` + 648 | pointer | the game's "show page" function, null = pages cannot be shown |

What it may call:

| Function | Meaning |
|---|---|
| `extern "C" int u3h_party_send(uintptr_t base, uint32_t message, const void *data, uint32_t length);` | sends a message to all members of the party; reads `data` during the call. Its result does not matter |
| `extern "C" int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);` | shows a menu page; only allowed when pages can be shown. `silent` 0 = with the menu sound |
| game function image 0x652200, `void (void *menu, int32_t)` | one page back in the menu; the number is 0 |
| game function image 0x751aa0, `void (uint32_t page, uint32_t tab)` | makes a tab the chosen one of a page |
| entry 7 of the backend's function table, `int64_t (void *backend, void *session)` | the session leaves its room, and its room id is gone |

### 4.3 Rules

For every `id` except 0xa0448333 the result is 0 and nothing happens. For 0xa0448333 the result is 1, word 169 of eb is one
higher, and:

| | The player leads the party | The player is a member |
|---|---|---|
| Party session | unchanged | +0x1334 = 1 |
| Menu | when pages can be shown: page 0xe35f0f1a, with sound. In every case tab 0xea2119f2 is the chosen one of that page | one page back |
| Told to the party | message 0x118 with 8 bytes: the id of the match room (u64), or 0 when the match session is just leaving its room | nothing |
| Who | the party session is in no room, or our own member number is the host's | everybody else |
| Network play | state 20, begun now | unchanged |

In both cases the match session leaves its room through its backend, if it has a backend with a function table.

The table is no order of work: its rows are sorted by nothing. Order: the leader's message to the party goes out before the
match session leaves its room, because members of the party may be reached over the connections of the match, and because the
message names the room that the session was in. The tab is chosen after the page was asked for, because the page may choose
one of its own. Everything else is free.

### 4.4 Examples

`id` is 0xa0448333 except in the first row; the game clock is 0x12345.

| Situation | Result | Message 0x118 | State, begun at | Menu | Party +0x1334 | Match room left |
|---|---|---|---|---|---|---|
| `id` 0xa0448332 | 0 | none | unchanged | nothing | unchanged | no |
| no party room, member numbers 1 and 2, match session leaving | 1 | 0 | 20, 0x12345 | page, tab | unchanged | yes |
| party room, host, match room 0x1122334455667788 | 1 | 0x1122334455667788 | 20, 0x12345 | page, tab | unchanged | yes |
| party room, host, match session just leaving room 77 | 1 | 0 | 20, 0x12345 | page, tab | unchanged | yes |
| party room, not the host, match room 77 | 1 | none | unchanged | one page back | 1 | yes |
| no party room, match room 77, pages cannot be shown | 1 | 77 | 20, 0x12345 | tab only | unchanged | yes |
| no party room, match room 77, no backend | 1 | 77 | 20, 0x12345 | page, tab | unchanged | no |
| party room, not the host, backend without function table | 1 | none | unchanged | one page back | 1 | no |

---

## 5. `u3x_rp_screenshot_step`: a request for a picture in the film player

### 5.1 Purpose

The film player has a bar with tabs. Its "Screenshot" tab, which the game shows on some displays only, asks for a picture
of the paused film. This version of the game has nothing that takes or saves such a picture, so the request cannot be
fulfilled. The function does nothing useful for the player. What has to stay is that the request ends, so that the film
player goes on working, and that the film stands still meanwhile.

### 5.2 Interface

`extern "C" U3X_FN int u3x_rp_screenshot_step(uintptr_t base, uint8_t *st, uint8_t *own);`

It is called once per frame, in place of the film player's other work for that frame, as long as the u8 at `own` + 0x1b2 is
not 0. `st` is not needed. The result is always 1 = this frame is dealt with.

| Place | Type | Meaning |
|---|---|---|
| `own` + 0x1b2 | u8 | 1 = a picture is asked for |
| `own` + 0x1b4 | s32 | how far the request has got; the game sets it to 0 with every request. Nothing else reads it |
| `own` + 0x1bc | u8 | 1 = the film player's help lines are shown |
| image 0x17c3571 and 0x17c3572 | u8 each | 1 = the film is to be paused. Both are 1 already when the request comes |
| image 0x17b4adc and 0x17b4b1c | float each | the speed of the game's two clocks in this frame |

| Function it may call | Meaning |
|---|---|
| `extern "C" void u3x_ovr_scale(uintptr_t base, uint8_t *address, const void *value);` | sets the speed of a clock for this frame; `address` = one of the two places above, `value` points to a float |
| `extern "C" uint32_t *u3x_rp_pad(uintptr_t base);` | where the word with the buttons pressed in this frame is. Query |

### 5.3 Rules

- The request ends: `own` + 0x1b2 becomes 0 in this call. (Ending in the second or third call of a request is right too, if
  every call until then keeps the other rules.) It ends whatever `own` + 0x1b4 says; the value there afterwards does not
  matter.
- In every call: both clocks have the speed 0 for the frame, set through `u3x_ovr_scale`; the word with the pressed buttons
  is 0, so a press does not do something else as well; the help lines are off.
- The film stays paused: both pause bytes are 1 afterwards. The player goes on with the play button as after every pause.
- Nothing else changes, and nothing is told to the player. No order has to be kept.

### 5.4 Examples

| Before | Calls until the request has ended | After each call |
|---|---|---|
| request 1, progress 0, help lines on, pause bytes 1, buttons 0x4000 | 1, 2 or 3 | result 1, both clocks set to 0, buttons 0, help lines off, pause bytes 1 |
| the same with progress 2, 11, 15 or -1 (does not occur) | 1, 2 or 3 | the same |

---

## 6. `u3x_k23_rep`: a held button moves the tab cursor again and again

### 6.1 Purpose

In the film player's bar, left and right move the cursor from tab to tab. A short press moves it once. A held button moves it
again after a short wait, and then faster and faster.

### 6.2 Interface

`extern "C" U3X_FN int u3x_k23_rep(uintptr_t base, uint8_t *pad, uint32_t mask);`

It is called once per frame for left (`mask` 0x80) and once for right (0x20). Result: 1 = move now, 0 = do not. It calls
nothing and changes nothing.

| Place | Type | Meaning |
|---|---|---|
| `pad` + 0x94 | u32 | buttons that went down in this frame |
| `pad` + 0x9c | u32 | buttons that are down |
| `pad` + 0xa8 | s32 | number n of the clock that the times of this pad belong to |
| `pad` + 0xbc + 4 * b | float | when button b went down, in seconds of that clock; b = 0 .. 21 is the bit number |
| image 0x1b24b98 | pointer | the clocks, 64 bytes each |
| clock n + 0x54 | s32 | its time in this frame, 300 ticks per second |
| clock n + 0x70 | s32 | its time in the frame before |

### 6.3 Rules

| The button | Result |
|---|---|
| went down in this frame | 1 |
| is not down (and did not go down in this frame) | 0 |
| is down since an earlier frame, but the pointer to the clocks is not a good one (`ptr_ok`) | 0 |
| is down since an earlier frame | 1 when a border was passed since the frame before, else 0 |

The borders, as time since the button went down:

| From | To | One border every |
|---|---|---|
| 0.2 s | 2 s | 0.1 s: 0.2, 0.3, 0.4 ... 1.9, 2.0 |
| 2 s | 4 s | 0.05 s: 2.05, 2.1 ... 3.95, 4.0 |
| 4 s | no end | 0.025 s: 4.025, 4.05 ... |

- A border was passed when the held time was smaller than it in the frame before and is not smaller now. Several borders in
  one frame give one 1, not more.
- Exactness: a border may lie up to one tick (1/300 s) beside its place, so that a move can come one frame early or late.
  But each border has one fixed place for all frames of a press: none is lost and none counts twice.
- A mask with several buttons does not occur, nor does one without any of the buttons 0 to 21.

### 6.4 Examples

`mask` 0x20 (button 5), the button is down since the time T and did not go down in this frame. The same for T = 0, 10 and
1234.5 s and for the clocks 0, 1 and 2. "Before" and "now" are the held times in the two frames, in seconds.

| Before | Now | Result | Before | Now | Result |
|---|---|---|---|---|---|
| 0.10 | 0.15 | 0 | 2.01 | 2.04 | 0 |
| 0.17 | 0.19 | 0 | 2.04 | 2.06 | 1 |
| 0.19 | 0.21 | 1 | 3.96 | 3.99 | 0 |
| 0.21 | 0.29 | 0 | 3.99 | 4.01 | 1 |
| 0.29 | 0.31 | 1 | 4.01 | 4.02 | 0 |
| 0.31 | 0.39 | 0 | 4.02 | 4.03 | 1 |
| 0.25 | 0.55 | 1 | 4.03 | 4.045 | 0 |
| 1.89 | 1.91 | 1 | 4.045 | 4.055 | 1 |
| 1.91 | 1.99 | 0 | -0.5 | -0.4 | 0 |
| 1.99 | 2.01 | 1 | -0.4 | 0.3 | 1 |

| Other cases (`mask` 0x80) | Result |
|---|---|
| +0x94 = 0x80, +0x9c = 0x80 | 1 |
| +0x94 = 0x80, +0x9c = 0 | 1 |
| +0x94 = 0x20, +0x9c = 0x20 | 0 |
| +0x94 = 0, +0x9c = 0 | 0 |
| +0x94 = 0, +0x9c = 0x80, pointer to the clocks null | 0 |
| +0x94 = 0x80, pointer to the clocks null | 1 |

A press of 6 s with a frame every 5 ticks at any moment, with a frame every 10 ticks up to 4 s: the number of moves is within one of the number of borders
passed.

---

## 7. `u3x_sincos119` and `u3x_sincos_bind`: sine and cosine

### 7.1 Purpose

A player's emblem is made of layers, and each layer can be turned. Every other game in the match draws the same emblem from
the same few numbers for its own screen. The other users (a ring in the menu, the glow in the film player's bar) only draw on
the player's own screen. Nothing sends or compares the results.

### 7.2 Interface

`extern "C" U3X_FN uint32_t u3x_sincos119(uint32_t x, uint32_t cosine);`

`x` is an angle in radians; `cosine` 0 = sine, 1 = cosine, other values do not occur. `x` and the result are float patterns.
It calls nothing.

`extern "C" U3X_FN void u3x_sincos_bind(uintptr_t base);`

It is called once at the start, before the first angle, with the load address of the game image. It is the chance to fetch
the six numbers of 7.3 from the image. Fetching them there or not using them at all are both right, so the function may be
empty. What `u3x_sincos119` gives before this call does not matter.

### 7.3 Required results

**Emblem angles.** An emblem angle is k * s with k = 0 .. 255. The step s is 2 pi / 255 as the float 0x3cc9d9b5, so k = 255 is
a full turn, and the product is rounded to a float. Each of the 512 results may be off by one float step from the formula
below, worked out in double precision and rounded once at its end: that moves a corner of the picture by far less than a
thousandth of a pixel. No table of results.

**All angles** up to 3e7, positive and negative. n is the whole number nearest to x * 2 / pi, and r = x - n * pi / 2 is
what is left. Two functions of r:

- S(r) = r + c3 r^3 + c5 r^5 + c7 r^7
- C(r) = 1 + c2 r^2 + c4 r^4 + c6 r^6

| Number | Value | Place of its float in the game image |
|---|---|---|
| c2 | -0.4999990225 | 0x13f07a0 |
| c3 | -0.1666665247 | 0x13f07b0 |
| c4 | 0.0416566950 | 0x13f0770 |
| c5 | 0.0083320758 | 0x13f0790 |
| c6 | -0.0013602249 | 0x13f0760 |
| c7 | -0.0001950727 | 0x13f0780 |

| Remainder of n divided by 4 (0 .. 3, for negative n too) | Sine | Cosine |
|---|---|---|
| 0 | S(r) | C(r) |
| 1 | C(r) | -S(r) |
| 2 | -S(r) | -C(r) |
| 3 | -C(r) | S(r) |

The result is this value as a float. How far it may be off:

| Size of x | The result may differ from the formula by |
|---|---|
| up to 1,000,000 | 0.0000002 |
| up to 10,000,000 | 0.000002 |
| up to 30,000,000 | 0.1 (only the glow gets there, after weeks) |

S and C are so close to the true sine and cosine that a true sine and cosine is inside these limits too.

**Special values.**

| x | Sine | Cosine |
|---|---|---|
| 0 | 0 | 1 |
| -0 (0x80000000) | -0 | 1 |
| smaller than 2^-12 in size, not 0 | x itself, to the last bit | 1, to the last bit |
| infinite or no number (does not occur) | any pattern that is no finite number, 0x7fc00000 for example | the same |
| larger than 3e7 in size (does not occur) | anything | anything |

### 7.4 Examples over the whole range

Patterns, with the angle as a decimal number for the reader. The first nine rows are exact; for the others the limits of
7.3 hold.

| x | Sine | Cosine | Angle |
|---|---|---|---|
| 0x00000000 | 0x00000000 | 0x3f800000 | 0 |
| 0x80000000 | 0x80000000 | 0x3f800000 | -0 |
| 0x00000001 | 0x00000001 | 0x3f800000 | 1.40129846e-45 |
| 0x80000001 | 0x80000001 | 0x3f800000 | -1.40129846e-45 |
| 0x007fffff | 0x007fffff | 0x3f800000 | 1.17549421e-38 |
| 0x2edbe6ff | 0x2edbe6ff | 0x3f800000 | 1.00000001e-10 |
| 0xb727c5ac | 0xb727c5ac | 0x3f800000 | -9.99999975e-06 |
| 0xb951b717 | 0xb951b717 | 0x3f800000 | -0.000199999995 |
| 0x397fffff | 0x397fffff | 0x3f800000 | 0.00024414061 |
| 0x39800000 | 0x39800000 | 0x3f800000 | 0.000244140625 |
| 0x39800001 | 0x39800001 | 0x3f800000 | 0.000244140654 |
| 0x3a83126f | 0x3a83126e | 0x3f7ffff8 | 0.00100000005 |
| 0x3c23d70a | 0x3c23d657 | 0x3f7ffcb9 | 0.00999999978 |
| 0xbd4ccccd | 0xbd4cb6f5 | 0x3f7fae19 | -0.0500000007 |
| 0x3dcccccd | 0x3dcc7577 | 0x3f7eb898 | 0.100000001 |
| 0x3e800000 | 0x3e7d5777 | 0x3f780aa5 | 0.25 |
| 0x3f000000 | 0x3ef57744 | 0x3f60a940 | 0.5 |
| 0xbf000000 | 0xbef57744 | 0x3f60a940 | -0.5 |
| 0x3f400000 | 0x3f2e7fe1 | 0x3f3b4ff7 | 0.75 |
| 0x3f490fda | 0x3f3504f2 | 0x3f3504f3 | 0.785398126 |
| 0x3f490fdb | 0x3f3504f3 | 0x3f3504f3 | 0.785398185 |
| 0x3f490fdc | 0x3f3504f4 | 0x3f3504f2 | 0.785398245 |
| 0x3f666666 | 0x3f48881d | 0x3f1f21d5 | 0.899999976 |
| 0x3f800000 | 0x3f576aa4 | 0x3f0a5140 | 1 |
| 0xbf800000 | 0xbf576aa4 | 0x3f0a5140 | -1 |
| 0x3fa00000 | 0x3f72f0a8 | 0x3ea171ef | 1.25 |
| 0x3fc00000 | 0x3f7f5bd5 | 0x3d90deaa | 1.5 |
| 0x3fc90fda | 0x3f800000 | 0x33a22169 | 1.57079625 |
| 0x3fc90fdb | 0x3f800000 | 0xb33bbd2e | 1.57079637 |
| 0x3fc90fdc | 0x3f800000 | 0xb42eef4c | 1.57079649 |
| 0x3fe00000 | 0x3f7be681 | 0xbe368622 | 1.75 |
| 0x40000000 | 0x3f68c7b7 | 0xbed51132 | 2 |
| 0xc0000000 | 0xbf68c7b7 | 0xbed51132 | -2 |
| 0x40200000 | 0x3f193579 | 0xbf4d17bf | 2.5 |
| 0x40400000 | 0x3e1081c3 | 0xbf7d7026 | 3 |
| 0x40490fda | 0x34222169 | 0xbf800000 | 3.1415925 |
| 0x40490fdb | 0xb3bbbd2e | 0xbf800000 | 3.14159274 |
| 0x40600000 | 0xbeb399dc | 0xbf6fbba0 | 3.5 |
| 0x40800000 | 0xbf41bdcf | 0xbf275530 | 4 |
| 0x4096cbe4 | 0xbf800000 | 0x324cde28 | 4.71238899 |
| 0x40a00000 | 0xbf757c10 | 0x3e913c2b | 5 |
| 0xc0a00000 | 0x3f757c10 | 0x3e913c2b | -5 |
| 0x40c00000 | 0xbe8f0f8c | 0x3f75cdb9 | 6 |
| 0x40c90fdb | 0x343bbd2e | 0x3f800000 | 6.28318548 |
| 0x40e00000 | 0x3f283046 | 0x3f40ffbd | 7 |
| 0x40f00000 | 0x3f7020c4 | 0x3eb17a30 | 7.5 |
| 0x40fb53d1 | 0x3f800000 | 0x34155386 | 7.85398149 |
| 0x41200000 | 0xbf0b44f7 | 0xbf56cd64 | 10 |
| 0xc1a00000 | 0xbf69b6c8 | 0x3ed0f022 | -20 |
| 0x42c80000 | 0xbf01a12e | 0x3f5cc0ed | 100 |
| 0x447a0000 | 0x3f53ae60 | 0x3f0ff813 | 1000 |
| 0xc640e6b6 | 0x3f344b08 | 0x3f35be1f | -12345.6777 |
| 0x47c35000 | 0x3d126d55 | 0xbf7fd61c | 100000 |
| 0x49742400 | 0xbeb3325a | 0x3f6fcefd | 1000000 |
| 0x4bd59f80 | 0x3f0b48a6 | 0xbf5deea5 | 28000000 |

---

## 8. `u3x_vis_axis`: between which grid cells a place lies

### 8.1 Purpose

A map has a grid of cells that says where a player may be. To test a place, the helper looks at the eight cells around it.
This function gives, for one direction, the two cells next to the place.

### 8.2 Interface

`extern "C" U3X_FN void u3x_vis_axis(uint32_t p, uint32_t sc, uint32_t o, int64_t out[2]);`

All three numbers are float patterns: `p` the place, `o` where the grid starts, `sc` cells per unit of length. The function
calls nothing and writes only `out`.

### 8.3 Rules

With v = (p - o) * sc, the place counted in cells:

| Result | Value |
|---|---|
| out[0] | the largest whole number that is not above v |
| out[1] | the smallest whole number that is not below v |

- v may be rounded to a float or kept more exactly. Both are right.
- When v is no number, or lies outside the range of an s32, any numbers outside the range of an s32 are right: the caller
  takes such cells as "not in the grid".
- All maps of the game have `sc` = 1, and `o` = 0 or a number close to it, or 200 in one case. Other scales do not occur;
  they would follow the same rule.

### 8.4 Examples

| p | sc | o | out[0] | out[1] |
|---|---|---|---|---|
| 0 | 1 | 0 | 0 | 0 |
| -0 | 1 | 0 | 0 | 0 |
| 0.25 | 1 | 0 | 0 | 1 |
| -0.25 | 1 | 0 | -1 | 0 |
| 7 | 1 | 0 | 7 | 7 |
| -7 | 1 | 0 | -7 | -7 |
| 7.5 | 1 | 0 | 7 | 8 |
| -7.5 | 1 | 0 | -8 | -7 |
| 93.99999 | 1 | 0 | 93 | 94 |
| 200 | 1 | 200 | 0 | 0 |
| 131.5 | 1 | 200 | -69 | -68 |
| 294.25 | 1 | 200 | 94 | 95 |
| 12.375 | 2 | 0 | 24 | 25 |
| 12.5 | 2 | 0 | 25 | 25 |
| -3.1 | 4 | 8 | -45 | -44 |
| 1000000000 | 1 | 0 | 1000000000 | 1000000000 |
| 1e30 | 1 | 0 | outside the s32 range | outside the s32 range |
| no number | 1 | 0 | outside the s32 range | outside the s32 range |

---

## 9. `u3x_invite_accept`: Accept on an invite

### 9.1 Purpose

The Friends page lists the invites that other players sent. "Accept" on one of them asks the inviter to let us into his
party, and the invite goes away.

### 9.2 Interface

`extern "C" U3X_FN void u3x_invite_accept(uintptr_t base, void *s, uintptr_t callback);`

`s` is the helper's state object. `callback` is only handed on.

| Place | Type | Meaning |
|---|---|---|
| image 0x17caeb0 | u32 | how many friends there are |
| image 0x17caf78 | u64 | not 0 = the list of friends is just being loaded and must not be read |
| image 0x17d603c | u32 | not 0 = the network menu is in a lobby already |
| image 0x17d6088 | u32 | how many invites there are |
| image 0x17d6090 + 0x28 * row | record | one invite: u32 key at +0; u64 id of the inviter's party at +8; his name at +0x10, up to 0x14 letters, ending with a 0 byte when it is shorter |

What it may call:

| Function | Meaning |
|---|---|
| `extern "C" int32_t u3h_fi_selected(void);` | the row the player has chosen, -1 = none. Query |
| `extern "C" int u3h_key_ok(uintptr_t base, uint32_t key);` | not 0 = the invite's key fits our game version. Query |
| `extern "C" uint8_t *u3h_fr_ent(uintptr_t base, uint32_t i);` | friend i. His network id (0x24 bytes, starting with his name) is at +1; a first byte of 0 there = no id. Query |
| `extern "C" int u3h_fr_strcmp(uintptr_t base, const void *a, const void *b);` | 0 = two texts are equal; both must end with a 0 byte. Query |
| `extern "C" int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);` | shows a menu page; `silent` 0 = with the menu sound |
| `extern "C" void u3x_send_join(uintptr_t base, const uint8_t *id, uint64_t party, uintptr_t callback);` | asks the player with this network id (0x24 bytes) to let us into his party. It opens a message on the screen and reads `id` during the call |
| `extern "C" void u3h_fi_delete(uintptr_t base, int32_t row);` | takes the invite off the list for good; the rows behind it move up |

### 9.3 Rules

Nothing happens when there are no invites or no row is chosen (a negative row). A row at or beyond the number of invites
is a rare case (the list was loaded again while the menu was open): doing nothing and going on as below are both right.
Otherwise:

| | Key fits, inviter has a name | Key does not fit, or the name is empty |
|---|---|---|
| Lobby page 0xb99a3235, with sound | when the network menu is in a lobby | when the network menu is in a lobby |
| `u3x_send_join` | once, with the inviter's network id, the party id of the invite and `callback` | not called |
| `u3h_fi_delete` | once, for the row | once, for the row |
| Word 112 of ea | one higher | one higher |

**The inviter's network id.** When a friend has exactly the inviter's name, it is that friend's id with all its 0x24 bytes;
the first such friend counts. When there is none, or the list of friends is being loaded, it is the name followed by 0 bytes
up to 0x24 bytes.

Order: the page comes before the join, because the join's message must lie on top of it. The invite is taken off the list
only after its key, name and party id were used, because its row then holds another invite. The rest is free.

### 9.4 Examples

Five friends: "Zed", one without an id, "Ann", "Anna", "abcdefghijklmnopqrst"; each id has the bytes "xyz" at +0x1c. Three
invites; the chosen one has a key that fits and the party id 0xfeed0000beef. "+ zeros" = filled with 0 bytes to 0x24.

| Situation | Page shown | Join asked with | Invite deleted, word 112 one higher |
|---|---|---|---|
| no invites, row 0 | no | not asked | no |
| row -1 | no | not asked | no |
| row 1 from "Anna", not in a lobby | no | the id of the friend "Anna", "xyz" at +0x1c included | row 1 |
| the same, in a lobby | yes, before the join | the same | row 1 |
| row 2 from "Boris" | no | "Boris" + zeros | row 2 |
| row 1 from "Anna", friends being loaded | no | "Anna" + zeros | row 1 |
| row 1 from "ABCDEFGHIJKLMNOPQRST" (20 letters, no 0 byte behind) | no | the 20 letters + zeros | row 1 |
| row 1 from "abcdefghijklmnopqrst" | no | the id of that friend | row 1 |
| row 1 from "Anna", key does not fit, in a lobby | yes | not asked | row 1 |
| row 1, empty name | no | not asked | row 1 |

## 10. Details

- **Chapter 6, clocks**: the clocks are 64 bytes apart, and both times are counted from the start of the clock, although they
  lie behind its first 64 bytes: clock n has its time in this frame at pointer + 64 * n + 0x54 and its time in the frame
  before at pointer + 64 * n + 0x70, for every n. A clock that runs backwards between two frames gives 0.
- **Chapter 6, long frames**: several borders in one frame give one move. After 4 s every frame of 10 ticks gives a move.

  | A frame every | Moves up to 4 s | Moves up to 6 s | Borders passed up to 4 s and 6 s |
  |---|---|---|---|
  | 5 or 6 ticks | 59 | 139 | 59 and 139 |
  | 8 ticks | 59 | 134 | the same |
  | 10 ticks | 59 | 119 | the same |
  | 15 ticks | 51 to 59, by the clock | 91 to 99, by the clock | the same |

- **Chapter 2, the style's scale** only decides whether the box can be seen. The scales 0.5, 1 and 2 give the same place, size
  and shadow.
- **Chapter 9**: `u3h_fr_ent` gives the start of the friends' list plus a fixed distance for each friend and never null. A row
  the invite list does not have is ignored.
- **Chapter 8**: a grid origin that is a real fraction does not occur.
