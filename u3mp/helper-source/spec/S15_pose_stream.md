# S15. The animations of a network pose, sending and receiving

The code: `../reimpl2/S15/part.cpp` (the block `pose-stream`), written from this text only: `send_animations` for group
G49 and `u3x_decode_anim` for group G50. Rules are outcomes. Structure,
helper split, names, order of work and how often the data is looked at are free. Only two orders matter, because the
other side sees them: the order of the bits in the stream (section 4) and the order of the visitor calls (6.2).

Numbers with 0x are hexadecimal; bits of the stream are written as digits in backticks (`11 010`). u8 / u16 /
u32 are unsigned, s32 is signed. All values in memory are little-endian. A "float" in memory or in a parameter is
always its 32-bit pattern in a u32 (`0x3f800000` = 1.0). A "name id" is the u32 by which the game names things.

## 1. Purpose

In an online match the pose of every character is sent as a small stream of bits, many times a second: where the
character is, and which animations its body shows and how they are mixed. The receiving game rebuilds the pose from
it, so the other players see the character walk, aim and reload as it does on its own PC.

This group is about the animations:

- **Sending**: the game has made a list of commands that pose the character on this PC. `send_animations` writes from
  it the *animation part* of the stream.
- **Receiving**: `u3x_decode_anim` reads one received pose and tells a *visitor* what it says. Visitors are existing
  code: one poses the skeleton, one collects the animations that have effects, one works out where a joint is.

The format is fixed. Older versions of the helper and the PS3 game read and write the same bits; one wrong bit gives
another pose, or the receiver drops the pose and the character stops moving for that player.

## 2. What the new code must provide

| Declaration | Place | Called by |
|---|---|---|
| `U3X_FN bool send_animations(uintptr_t base, uint8_t *bs, const uint8_t *words, uint32_t count, uint8_t **tabs, int32_t player, int32_t limit, bool wide);` | inside `namespace r2_G49::g49c { }` | the pose packing function, right after the fields it writes itself (4.1) |
| `extern "C" U3X_FN void u3x_decode_anim(void *visitor, uint8_t *bits, uint32_t nbytes, uint32_t flags, uint8_t **tabs, int32_t a4, int32_t a5, int32_t a6, int32_t a7);` | global | the existing readers of received poses |

Everything else you write goes into a namespace of your own (for `send_animations` a nested one), so that no name
clashes with code around it.

Parameters of `send_animations`:

| Parameter | Meaning |
|---|---|
| `base` | image base of the game; only handed on |
| `bs` | the stream being written; only handed to the writing functions (3.1) |
| `words`, `count` | the command list and its length in 32-bit words (5.1) |
| `tabs` | the eight animation groups of the character, each a pointer or null |
| `player` | not 0: the character is a player; 0: any other character |
| `limit` | how many states of a layer are sent (5.2): 3 for a player, 2 for others |
| `wide` | the form of the stream (4.1); already written by the caller, true while a PS3 player is in the session |

Result: true = the animation part is in the stream; false = this pose cannot be sent (5.6).

Parameters of `u3x_decode_anim`:

| Parameter | Meaning |
|---|---|
| `visitor` | the record of 6.1; the image base is in it |
| `bits`, `nbytes` | the received stream, 32-bit words; its length in bytes |
| `flags` | bit 0: the stream carries a camera (4.1). Other bits mean nothing here |
| `tabs` | the eight animation groups of the character that is shown |
| `a4`, `a5` | two numbers for the visitor (6.1) |
| `a6` | position of the character's default animation in group `tabs[0]` |
| `a7` | the character's skeleton; only handed to `u3x_v_mark` |

## 3. Existing functions the new code may call

All of them, and the type `Notes` (5.4), are declared where the code is placed; a stand-alone test build repeats the
declarations. A *query* changes nothing: how often and in which order queries are asked is free. You need not use all
of these functions.

### 3.1 Sending

| Declaration | What it does |
|---|---|
| `void u3x_bsw(uint8_t *bs, uint32_t val, uint32_t n);` | appends the low `n` bits of `val` (n 0..32), highest bit first. When the stream is full it marks that instead; the caller then drops the pose, so nothing you do after that matters |
| `void write_table(uint8_t *bs, const Notes *t);` | appends the whole animation table (4.2, fields T1 to T5) of a filled `Notes` record (5.4) |
| `void write_group_code(uint8_t *bs, uint32_t code);` | appends one group code (4.2); `write_table` uses it |
| `bool u3x_shared_animation_notes(uintptr_t base, Notes &t, uint8_t **tabs, uint32_t neutral);` | wide form only (5.4): exchanges table entries that a PS3 game does not have. false = the pose cannot be sent |
| `int u3x_layer_replicated(uintptr_t base, uint32_t layer);` | query: 0 = a layer that is never sent |
| `uint8_t *u3x_stream_root(uintptr_t base, uint8_t *anim, uint32_t *phase);` | query: when `anim` is a piece of a streamed animation (a long one that the game loads in pieces): the whole animation, and in `*phase` the float 0..1 that says how far it is played. Null for every other animation |
| `int u3x_anim_lookup(uintptr_t base, uint32_t *group, int32_t *position, uint32_t id, uint8_t *anim, uint8_t **tabs);` | query: where the animation `anim` with the name id `id` is. 1 = found, with its group code and its position in the table of that group. 0 = not found |
| `uint8_t *u3x_art_tab(uint8_t *group);` | query: the animation table of a group; null when it has none or `group` is null |
| `int32_t u3x_tab_find(uint8_t *table, uint32_t id);` | query: position of a name id in a table (not null); -1 = not there |
| `uint8_t *u3x_anim_by_index(uint8_t *group, int32_t position);` | query: the animation at a position; null when there is none |
| `uint32_t u3x_v_frames(const uint8_t *anim);` | query: number of frames of an animation (not null) |
| `uint32_t u3x_ppc_ctiwz(uint32_t f);` | query: whole part of a float as a signed number; not-a-number gives 0x80000000, too large 0x7fffffff |
| `bool not_found(uint32_t id);` | notes a missing animation (5.6) and gives false |

The name id of an animation is the u32 at +0x18 of its record, the name id of a group the u32 at +0x18 of the group.

Two more functions write fields in front of the animation part. The caller has called them already:
`void pack_actor_frame(uintptr_t base, uint8_t *bs, uint8_t *actor)` (attachment and place) and
`bool pack_camera(uintptr_t base, uint8_t *bs, uint8_t *actor)` (camera).

### 3.2 Receiving

| Declaration | What it does |
|---|---|
| `void u3x_bits_init(void *reader, uint8_t *buf, uint32_t nbytes);` | starts a reader. `reader` = your own record of 0x20 bytes, 8-byte aligned. In it: u32 +8 = position in bits, u32 +0x18 = not 0 after a read past the end |
| `uint32_t u3x_bits_read(void *reader, uint32_t n);` | the next `n` bits (0..32) as a number. Past the end: gives 0, marks the reader, does not move it; every later read gives 0 too |
| `void u3x_frame_fresh(uint8_t *f);` | makes a place record (0x60 bytes, 16-byte aligned) neutral; needed before `u3x_bits_frame` fills it |
| `void u3x_bits_frame(uintptr_t base, void *reader, uint8_t *f);` | reads a place from the stream. It takes as many bits as it needs |
| `void u3x_bits_vector(uintptr_t base, void *reader, uint8_t *v);` | reads a vector (16 bytes, 16-byte aligned) |
| `uint8_t *u3x_art_group_sid(uintptr_t base, uint32_t id);` | query: a loaded group by its name id; null when it is not loaded |
| `uint8_t *u3x_anim_by_index(uint8_t *group, int32_t position);` | as in 3.1 |
| `uint8_t *u3x_anim_by_sid(uint8_t *group, uint32_t id);` | query: the animation of a group by its name id; null when it is not there |
| `int u3x_xp_ps3_present(void);` | query: not 0 while a PS3 player is in the session |
| `int32_t u3x_ps3_anim_index(uint8_t *group, uint32_t position);` | query: which position in this PC's table is the animation that a PS3 game has at `position` |
| `uint32_t u3x_v_frames(const uint8_t *anim);` | as in 3.1 |
| `uint8_t *u3x_stream_record(uintptr_t base, uint32_t id);` | query: the running record of the streamed animation with this name id; null when it is not running. Its float at +0x20 = how far it is played, 0..1 |
| game function at image 0xfd4c60: `uint8_t *(uint8_t *anim, uint32_t id, uint32_t *phase)` | gives the piece of a running streamed animation that is played at `*phase`, or null, and changes `*phase` to the phase inside that piece. It also stores the phase it was given in the running record, so call it once for one command, not to try things out |

The visitor functions are in 6.2, `u3x_v_error` in 6.4.

### 3.3 Diagnostic words

`e[i]` is the u32 at `u3h_ext() + 0x4450 + 4 * i`. This group changes `e[70]`, `e[75]`, `e[76]` (5.6) and `e[101]`
(6.5). `u3x_v_error` keeps two more by itself.

## 4. The stream format

Bits are taken from 32-bit words, the highest bit of a word first. A field of n bits holds an unsigned number, highest
bit first. Fields follow each other without gaps.

There are two forms. The **narrow** form names an animation by its place in a table; both sides must have the same
table. The **wide** form is used while a PS3 player is in the session: it names animations and groups by name id.

### 4.1 The whole pose

| Field | Width | Present | Meaning |
|---|---|---|---|
| P1 form | 1 | always | 0 = narrow, 1 = wide |
| P2 attached | 1 | always | 1 = the character is attached to an object |
| P3 object | 13 | P2 is 1 | number of that object |
| P4 place | varies | always | what `u3x_bits_frame` reads: position and direction |
| P5 camera place | varies | `flags` bit 0 | as P4 |
| P6 camera zoom | 8 | `flags` bit 0 | |
| P7 camera aim | varies | `flags` bit 0 | what `u3x_bits_vector` reads |
| animation part | 4.2 and 4.3 | always | the table, the commands, the end command |

P1 to P7 are written by existing code; `send_animations` starts with T1. The receiver has no use for P5 to P7, but the
animation part starts behind them. Behind the end command there may be up to 31 zero bits that fill the last word.

### 4.2 The animation table

E = number of entries. An *animation command* is a command that names an animation (`10` and `11 101`, see 4.3).

| Field | Width | Meaning | Limits |
|---|---|---|---|
| T1 entries | 5 | E | 0..31 |
| T2 in order | 1 | 1 = the first animation command uses entry 0, the second entry 1, and so on; no command carries an entry number. 0 = every animation command carries one | 1 exactly when E equals the number of animation commands |
| T3 names | E times 12 (narrow) or 32 (wide) | narrow: position of the animation in the table of its group. wide: name id of the animation | the value 0xfff means "the default animation of the character" |
| T4 one group | 1 | 1 = T5 stands once and is the group of all entries | the sender writes 1 when all are equal, also for E = 0 and E = 1 |
| T5 groups | one group code, or E of them | the group of each entry | for E = 0 the sender writes one code 0 |

Group code:

| Bits | Group |
|---|---|
| `000` to `110` (0..6) | that one of the character's own groups (`tabs[0]` to `tabs[6]`) |
| `111` and 32 bits | the group with this name id |

### 4.3 The commands

| Bits | Command | Fields behind it |
|---|---|---|
| `00` | blend with a weight | order 1, target 1, mode 2, weight 8 |
| `01` | blend with full weight (1.0) | order 1, target 1, mode 2 |
| `10` | pose | entry number (only when T2 is 0), phase |
| `11 000` | mirror | back 2 |
| `11 001` | end: the last command of every stream | none |
| `11 010` | edge of the base layer | none |
| `11 011` | empty pose | none |
| `11 100` | drop the lower slot; only PS3 games send it | none |
| `11 101` | pose made for another skeleton | entry number (only when T2 is 0), phase |
| `11 110`, `11 111` | no meaning; the receiver does nothing | none |

| Field | Width | Meaning | Limits |
|---|---|---|---|
| entry number | by E: 1 for E up to 2, 2 up to 4, 3 up to 8, 4 up to 16, 5 up to 31 | which table entry, from 0 | below E |
| phase | wide: 16. narrow, by the number of frames F of the animation: 4 for F up to 8, 8 for F 9 to 64, 16 for F 65 and more | how far the animation is played: 0 = first frame, all ones = last frame | 0..M, with M = 15, 255 or 65535 |
| order | 1 | 0 = the lower of the two slots is the first input, 1 = the upper one | |
| target | 1 | 1 = the result goes to the slot of the first input, 0 = to the slot of the second | |
| mode | 2 | 0 = mode 1 (normal), 1 = mode 2, 2 = mode 6, 3 = as 0 (never sent) | |
| weight | 8 | 0..255 stands for 0.0..1.0 | |
| back | 2 | which slot: 0 = the top one, 1 = the one below it, and so on | |

### 4.4 The slots of the receiver

The receiver keeps poses in numbered slots that are filled from 0 upwards. n = number of slots in use before a command;
it is 0 at the start.

| Command | Needs | What happens | In use afterwards |
|---|---|---|---|
| pose, pose for another skeleton, empty pose | | slot n gets the pose | n + 1 |
| blend, order 0, target 0 | n at least 2 | slots n-2 (first) and n-1 (second) are mixed into slot n-1 | n |
| blend, order 0, target 1 | n at least 2 | slots n-2 (first) and n-1 (second) are mixed into slot n-2 | n - 1 |
| blend, order 1, target 0 | n at least 2 | slots n-1 (first) and n-2 (second) are mixed into slot n-2 | n - 1 |
| blend, order 1, target 1 | n at least 2 | slots n-1 (first) and n-2 (second) are mixed into slot n-1 | n |
| mirror, back b | b below n | the pose in slot n-1-b is flipped left to right | n |
| drop the lower slot | n at least 1 | the visitor is told; with two slots in use slot 0 gets the pose of slot 1 | n - 1 |

## 5. Sending

### 5.1 The command list

The first four bytes of a command are its kind (u16) and its size (u16, counted in 32-bit words, these four bytes
included); the next command follows directly. Fields may be unaligned. The list of the pose ends in front of the first
command of kind 4, in front of a command of size 0, or after `count` words, whichever comes first.

| Kind | Name used here | Fields |
|---|---|---|
| 4 | end of the pose | |
| 8 | pose | pointer +4 animation, s32 +0xc slot, float +0x10 frame number |
| 9 | blend | u32 +4 slot A, u32 +8 slot B, u32 +0xc result slot, u32 +0x10 mode, float +0x14 weight |
| 0xa | mirror | s32 +4 slot |
| 0xc | ready pose: a pose that exists only in the memory of this PC | s32 +4 slot |
| 0xd | empty pose | s32 +4 slot |
| 0x19 | layer mark: a new layer starts | u32 +4 layer id |
| 0x1a | state mark: one state of the layer is complete | |
| 0x1b | pose made for another skeleton | as kind 8 |

Every other kind is no part of the stream and is skipped.

What the game guarantees, so no rule is needed for anything else:

- there are at most 36 layers, and in front of the first layer mark stands at most an empty pose (a character without any
  layer has nothing else);
- animation pointers are not null; F is at least 1 and a frame number lies between 0 and F - 1;
- in a blend A and B differ, the result slot is A or B, and the weight lies between 0.0 and 1.0;
- a mirror stands behind a pose of the same state.

### 5.2 Which commands are sent

A *layer* is a layer mark with the commands up to the next one. Commands in front of the first layer mark count as a
layer that is not silent. For a command in a layer:

- the layer is **silent** when `u3x_layer_replicated` gives 0 for its id;
- the command is **late** when at least `limit` state marks of this layer stand in front of it. (Every state costs
  bits; the first ones matter most for how the character looks.)
- **D** = the number of slots the receiver has in use when the stream has been read up to this command. It follows from
  4.4 and the commands sent so far: one more for each sent pose of any sort, one less for each sent blend whose result
  slot is the lower one of A and B.

| Kind | Is sent when | As |
|---|---|---|
| 8 | not silent, not late | `10` |
| 9 | not silent, D at least 2, and one of: not late; no state mark of its layer stands behind it | `01` for the weight 0x3f800000, else `00` |
| 0xa | not silent, not late, and the receiver has the slot (5.3) | `11 000` |
| 0xc | not silent, not late | `10` |
| 0xd | not silent, not late | `11 011` |
| 0x19 | this layer or the one in front of it is the base layer (layer id 0x7339d08c), silent or not | `11 010` |
| 0x1a | never | |
| 0x1b | not silent, not late | `11 101` |

The exception for a blend keeps the one that mixes the finished layer into the body: without it all sent states of the
layer would be lost.

The sent commands stand in the stream in the order of the list, behind the table; the end command `11 001` closes the
stream. A list without any sent command gives a stream too: an empty table and the end command. The slot of a pose is not
in the stream: the receiver takes its next free slot (4.4).

### 5.3 The fields of a blend and of a mirror

| Field | Value |
|---|---|
| order | 0 when A is lower than B, 1 when B is lower |
| target | 1 when the result slot is A, 0 when it is B |
| mode | 1 for mode 2, 2 for mode 6, 0 for every other mode |
| weight | whole part of weight times 255 (accuracy as in 5.5) |

Mirror: let N be the slot of the newest sent result in front of it, that is, the slot of a sent pose (kinds 8, 0xc, 0xd,
0x1b) or the result slot of a sent blend. `back` = N minus the slot of the mirror, modulo 4. The receiver has the slot
when `back` is below D; otherwise the mirror is not sent.

### 5.4 The animation table

| Sent kind | Animation it names | Phase |
|---|---|---|
| 8, 0x1b, a piece of a streamed animation | the whole streamed animation | the one that `u3x_stream_root` gives |
| 8, 0x1b, all others | the animation of the command | frame number / (F - 1) |
| 0xc | the stand-in for the ready pose: the animation in group `tabs[0]` with the name id 0x86dfee10 (`player` not 0) or 0x1a1c52d3 (`player` 0) | 0 |

Every sent command of these kinds is one *use*. Two uses share an entry exactly when group code and position are equal.
Entries are numbered in the order in which the stream first uses them.

The kept type `Notes` holds the table for `write_table` and `u3x_shared_animation_notes`. Fill these members (their
order in the type is not promised):

| Member | Value |
|---|---|
| `bool wide` | the parameter |
| `uint32_t entries` | E |
| `uint32_t uses` | number of uses |
| `uint32_t index[64]` | position of entry i in the table of its group |
| `uint32_t group[64]` | its group code as `u3x_anim_lookup` gives it: 0..7 for `tabs[0]` to `tabs[7]`, else the name id of the group; 0 for the ready pose |
| `uint32_t sid[64]` | name id of the animation |
| `uint32_t gsid[64]` | name id of the group |

Wide form: before the table is written, `u3x_shared_animation_notes(base, notes, tabs, neutral)` must get it, with the
name id of the stand-in of the table above as `neutral`. It exchanges animations a PS3 does not have. It can change
`index`, `group`, `sid` and `gsid` of an entry, and two entries can become equal; that is right so. The number of
entries, the number of uses and the entry number and phase of every use stay what they were.

### 5.5 Phase and weight as bits

- Width and M follow from 4.3, with F of the animation that the command names (5.4).
- The field is the whole part of phase times M. An animation with one frame has the phase 0.
- Accuracy: single precision is enough and the order of the operations is free. When the exact value is nearer to a
  whole number than one part in 4,000,000 of its size, the neighbour on the other side is right too. So the last frame
  gives all ones or one less; the first frame gives exactly 0.

### 5.6 When the pose is not sent

The function gives false; what it has written by then does not matter.

| Case | Diagnostic words afterwards |
|---|---|
| the animation of a sent command is not found, or its position is above 0xfff; for a sent ready pose, `tabs[0]` is null or has no stand-in | `e[75]` one higher, `e[76]` = the name id of that animation or stand-in (of the first such command in the list) |
| more than 31 entries or more than 63 uses | `e[70]` one higher |
| `u3x_shared_animation_notes` gives false | nothing more to do; it notes the reason itself |

When several rows apply, only the upper one counts, and only its words change. The arrays of `Notes` have 64 places; a
list can hold more than that. Commands that are not sent cannot make a pose fail.

## 6. Receiving

### 6.1 The visitor record

0x160 bytes, 16-byte aligned, prepared by the caller. This function deals only with:

| Offset | Type | Meaning |
|---|---|---|
| 0 | 0x60 bytes | the place of the character: P4 goes here (it is neutral after `u3x_v_begin`) |
| +0x120 | pointer | image base, for every function that wants `base` |
| +0x138 | s32 | must be `a4` before the first call of 6.2 |
| +0x13c | s32 | must be `a5` before the first call of 6.2 |
| +0x140 | u32 | gets P3, or 0 when P2 is 0 |
| +0x14c | u8 | not 0 = the visitor is **done**: it needs nothing more of this stream |
| +0x154 | s32 | error: 0 when the function is called; only `u3x_v_error` changes it |

`void u3x_v_begin(void *visitor)` prepares the visitor. Call it exactly once, before everything else.

### 6.2 What the visitor is told

Every command gives at most one call. The calls come in the order of the commands. "slot" and "n" are those of 4.4.

| Command | Call |
|---|---|
| blend | `void u3x_v_blend(void *visitor, uint32_t weight, uint32_t first, uint32_t second, uint32_t into, uint32_t mode)`: the slots of 4.4; `mode` is 1, 2 or 6; `weight` is a float: 1.0 for `01`, field / 255 for `00` |
| pose | `void u3x_v_anim(void *visitor, uint32_t phase, uint8_t *anim, uint32_t slot)`: 6.3; slot = n |
| pose for another skeleton | `void u3x_v_mark(void *visitor, uint32_t phase, uint8_t *anim, uint32_t slot, int32_t a7)`: 6.3; slot = n |
| mirror | `void u3x_v_sub0(void *visitor, uint32_t slot)`: slot = n - 1 - back. No call when there is no such slot; the command is then skipped, not an error |
| edge of the base layer | `void u3x_v_sub2(void *visitor)` |
| empty pose | `void u3x_v_sub3(void *visitor, uint32_t slot)`: slot = n |
| drop the lower slot | `void u3x_v_sub4(void *visitor)` |
| end, `11 110`, `11 111` | none |

The slot numbers start at 0 here; the visitor itself adds `a4`.

### 6.3 Which animation and which phase

The group of an entry is found by its group code (4.2). The animation:

| Name (T3) | Form | A PS3 player is in the session | Animation |
|---|---|---|---|
| 0xfff | both | any | position `a6` in group `tabs[0]` |
| any other | wide | any | the one with this name id in the group |
| any other | narrow | no | the one at this position in the group |
| any other | narrow | yes | PCs send the wide form then, so this pose comes from a PS3 game, whose tables count differently: position `u3x_ps3_anim_index(group, name)` in the group |

The phase field has the width of 4.3, with F of this animation. An animation is *streamed* when bit 2 (value 4) of the
u32 at +0x24 of its record is set; its running record is found with its name id.

| Animation | Running record | `phase` for the visitor | `anim` for the visitor |
|---|---|---|---|
| not streamed | | field / M | the animation |
| streamed | there | what the game function 0xfd4c60 makes of the phase at +0x20 of the record | the result of that function; it can be null |
| streamed | none | 0 | null |

A streamed animation is played by the clock of its own record, so the value of the phase field is not used, but the
field is in the stream and must be read past.

field / M and field / 255 are single-precision floats; one unit in the last place is free. 0 gives exactly 0 and all
ones give exactly 1.0.

### 6.4 How the reading ends

| End | Result |
|---|---|
| the end command | the pose is good |
| the visitor is done (+0x14c not 0 after a call) | the pose is good. No call may follow, whatever the rest of the stream holds |
| a visitor function has set an error (+0x154 not 0 after a call) | no call may follow; the error stays as it is |
| the stream has a defect (table below) | the defect is reported with `void u3x_v_error(void *visitor, int code)` |

| Code | Defect |
|---|---|
| 1 | the stream ends before the end command, wherever that happens |
| 2 | a blend while fewer than two slots are in use |
| 3 | an animation command names an entry whose group is not there (also when the name is 0xfff) |
| 4 | an animation command names an entry whose animation is not there or has no data (pointer at +0x28 of its record is null) |
| 11 | an animation command names an entry number that is not below E; with T2 = 1: there are more animation commands than entries |
| 12 | `nbytes` is 0 |

- An entry that no command names is never a defect.
- With several defects the first one in the stream counts. When one command has several, any of their codes is right.
  When the stream ends inside a command, 1 is right, and so is a code the command would have with zeros for its missing
  bits.
- After an error the caller throws the pose away. So it is free which visitor calls and calls of the game function are
  made for the commands up to the defect.
- Received bits can be anything. No stream may make the function write outside its own memory or run for ever.

### 6.5 The reader position

When the function returns, `e[101]` holds the reader position in bits. A log line about a bad stream shows it.

| End | Position |
|---|---|
| the end command | right behind the end command |
| a defect | inside the command (or the part in front of the commands) with the defect, or right behind it; up to 5 bits further is fine |
| `nbytes` is 0 | `e[101]` stays as it was |
| the visitor stopped the reading | right behind the last command it was told; up to 5 bits further is fine |

## 7. Examples: sending

The characters of the examples have two groups: `tabs[0]` (name id 0x0a0a0a0a) and `tabs[2]` (0x0b0b0b0b). A third group
(0xc0c0c0c0) is loaded, but is not one of the eight.

| Name | Group | Position | Name id | F |
|---|---|---|---|---|
| walk | `tabs[0]` | 12 | 0x11111111 | 40 |
| aim | `tabs[0]` | 300 | 0x22222222 | 5 |
| reload | `tabs[2]` | 7 | 0x33333333 | 120 |
| dance | 0xc0c0c0c0 | 3 | 0x44444444 | 200 |
| ride (streamed) | `tabs[0]` | 30 | 0x55555555 | 900 |
| standplayer (stand-in for players) | `tabs[0]` | 20 | 0x86dfee10 | 30 |
| standother (stand-in for others) | `tabs[0]` | 21 | 0x1a1c52d3 | 1 |
| piece | a piece of ride; `u3x_stream_root` gives ride and 0.25 for it | | 0x55550001 | 30 |
| lost | `u3x_anim_lookup` does not find it | | 0x66666666 | 30 |

A list is written as `layer(id)`, `pose(animation, slot, frame)`, `blend(A, B, result, mode, weight)`, `mirror(slot)`,
`ready(slot)`, `empty(slot)`, `state` (a state mark) and `other(animation, slot, frame)` (kind 0x1b). The layer id `base` is
0x7339d08c; `L1` = 0x5001 is a layer that is sent; `L2` = 0x5002 is silent. Unless a column says something else, the
character is a player (`player` 1, `limit` 3) and the form is narrow. Spaces only separate the fields.

**S1. One pose**

List: `layer(base) pose(walk, 0, 19.5) state`

| Bits | Meaning |
|---|---|
| `00001 1 000000001100 1 000` | one entry, in order, position 12, one group: 0 |
| `11 010` | edge of the base layer |
| `10 01111111` | walk, phase 127 |
| `11 001` | end; 42 bits in all |

**S2. Two layers**

List: `layer(base) pose(walk, 0, 19.5) pose(aim, 1, 2) blend(0, 1, 0, 1, 0.25) state layer(L1) pose(reload, 1, 60) blend(0, 1, 1, 2, 1.0) state blend(0, 1, 0, 1, 0.5)`

| Bits | Meaning |
|---|---|
| `00011 1` | three entries, in order |
| `000000001100 000100101100 000000000111` | positions 12, 300, 7 |
| `0 000 000 010` | groups 0, 0, 2 |
| `11 010` | the base layer starts |
| `10 01111111` | walk |
| `10 0111` | aim: 4 bits for 5 frames |
| `00 0 1 00 00111111` | blend, weight 63, result in the lower slot |
| `11 010` | the base layer ends |
| `10 1000000100010010` | reload: 16 bits for 120 frames |
| `01 0 0 01` | blend at full weight, mode 2, result in the upper slot |
| `00 0 1 00 01111111` | the blend of the finished layer |
| `11 001` | 135 bits in all |

The same list; `u3x_shared_animation_notes` exchanges nothing:

| Bits, wide form | Meaning |
|---|---|
| `00011 1` | |
| `00010001000100010001000100010001` | 0x11111111 |
| `00100010001000100010001000100010` | 0x22222222 |
| `00110011001100110011001100110011` | 0x33333333 |
| `0` | not one group |
| `111 00001010000010100000101000001010` | 0x0a0a0a0a |
| `111 00001010000010100000101000001010` | 0x0a0a0a0a |
| `111 00001011000010110000101100001011` | 0x0b0b0b0b |
| `11 010` | |
| `10 0111111111111111` | walk: every phase has 16 bits |
| `10 0111111111111111` | aim |
| `00 0 1 00 00111111` | |
| `11 010` | |
| `10 1000000100010010` | reload |
| `01 0 0 01` | |
| `00 0 1 00 01111111` | |
| `11 001` | 311 bits in all |

**S3. An animation used twice**

List: `layer(base) pose(walk, 0, 0) pose(aim, 1, 4) blend(0, 1, 0, 1, 0.5) pose(walk, 1, 39) blend(0, 1, 0, 1, 0.5) state`

| Bits | Meaning |
|---|---|
| `00010 0 000000001100 000100101100 1 000` | two entries for three uses: not in order |
| `11 010` | |
| `10 0 00000000` | entry 0, first frame |
| `10 1 1111` | entry 1, last frame |
| `00 0 1 00 01111111` | |
| `10 0 11111111` | entry 0 again, last frame |
| `00 0 1 00 01111111` | |
| `11 001` | |

The same list; `u3x_shared_animation_notes` puts walk in the place of aim. The two entries are equal now, but the
commands keep their entry numbers and phases:

| Bits, wide form, aim exchanged | Meaning |
|---|---|
| `00010 0 00010001000100010001000100010001 00010001000100010001000100010001` | |
| `1 111 00001010000010100000101000001010` | |
| `11 010` | |
| `10 0 0000000000000000` | |
| `10 1 1111111111111111` | entry 1, the phase of aim |
| `00 0 1 00 01111111` | |
| `10 0 1111111111111111` | |
| `00 0 1 00 01111111` | |
| `11 001` | |

**S4. More states than the limit**

List: `layer(base) pose(walk, 0, 0) state layer(L1) pose(aim, 1, 0) state pose(reload, 2, 0) blend(1, 2, 1, 1, 0.5) state pose(walk, 2, 20) mirror(2) blend(1, 2, 1, 1, 0.75) state blend(0, 1, 0, 1, 1.0)`

| Bits, `player` 0, `limit` 2 | Bits, `player` 1, `limit` 3 | Meaning |
|---|---|---|
| `00011 1` | `00011 0` | with the limit 3 walk has a second use |
| `000000001100 000100101100 000000000111 0 000 000 010` | `000000001100 000100101100 000000000111 0 000 000 010` | |
| `11 010` | `11 010` | |
| `10 00000000` | `10 00 00000000` | walk |
| `11 010` | `11 010` | |
| `10 0000` | `10 01 0000` | aim |
| `10 0000000000000000` | `10 10 0000000000000000` | reload |
| `00 0 1 00 01111111` | `00 0 1 00 01111111` | |
| | `10 00 10000010` | walk in the third state of L1: late for the limit 2 |
| | `11 000 00` | its mirror |
| | `00 0 1 00 10111111` | its blend: a state mark follows |
| `01 0 1 00` | `01 0 1 00` | late for both, but no state mark follows |
| `11 001` | `11 001` | |

**S5. Silent layers**

List: `layer(L2) pose(reload, 0, 0) mirror(0) state layer(base) pose(aim, 0, 1) state layer(L2) pose(walk, 1, 0) state blend(0, 1, 0, 1, 1.0) layer(L1) empty(1) state blend(0, 1, 0, 1, 0.0)`

| Bits | Meaning |
|---|---|
| `00001 1 000100101100 1 000` | only aim is in the table |
| `11 010` | from `layer(base)`; the first `layer(L2)` gives none |
| `10 0011` | aim |
| `11 010` | from the second `layer(L2)`: the layer is silent, its edge is sent |
| `11 011` | the empty pose of L1 |
| `00 0 1 00 00000000` | |
| `11 001` | |

**S6. Mirrors**

List: `layer(base) pose(walk, 0, 0) mirror(0) pose(aim, 1, 0) mirror(0) blend(0, 1, 1, 2, 0.5) mirror(1) mirror(0) state`

| Bits | Meaning |
|---|---|
| `00010 1 000000001100 000100101100 1 000` | |
| `11 010` | |
| `10 00000000` | walk in slot 0 |
| `11 000 00` | slot 0 is the top one |
| `10 0000` | aim in slot 1 |
| `11 000 01` | slot 0 is one below the top |
| `00 0 0 01 01111111` | result in slot 1: both slots stay in use |
| `11 000 00` | slot 1 |
| `11 000 01` | slot 0 |
| `11 001` | |

**S7. A mirror the receiver cannot follow**

List: `layer(L2) pose(walk, 0, 0) state layer(L1) pose(aim, 1, 0) mirror(0) mirror(1) state`

| Bits | Meaning |
|---|---|
| `00001 1 000100101100 1 000` | |
| `10 0000` | aim is the only pose the receiver has |
| `11 000 00` | `mirror(1)`; `mirror(0)` has back 1 and is left out |
| `11 001` | |

**S8. Ready pose, empty pose, pose for another skeleton**

List: `layer(base) ready(0) empty(1) blend(0, 1, 1, 1, 0.5) other(reload, 2, 119) state`

| Bits, `player` 1, `limit` 3 | Bits, `player` 0, `limit` 2 | Meaning |
|---|---|---|
| `00010 1 000000010100 000000000111 0 000 010` | `00010 1 000000010101 000000000111 0 000 010` | the stand-in at position 20 or 21, and reload |
| `11 010` | `11 010` | |
| `10 00000000` | `10 0000` | phase 0 in the width of the stand-in: 30 frames or 1 frame |
| `11 011` | `11 011` | |
| `00 0 0 00 01111111` | `00 0 0 00 01111111` | |
| `11 101 1111111111111111` | `11 101 1111111111111111` | reload, last frame |
| `11 001` | `11 001` | |

**S9. Short lists**

| List | Bits | Remark |
|---|---|---|
| `layer(base) pose(dance, 0, 0) pose(walk, 1, 0) blend(0, 1, 0, 1, 1.0) state` | `00010 1 000000000011 000000001100 0 111 11000000110000001100000011000000 000 11 010 10 0000000000000000 10 00000000 01 0 1 00 11 001` | a group outside the eight goes by its name id |
| `layer(base) pose(piece, 0, 11) state` | `00001 1 000000011110 1 000 11 010 10 0011111111111111 11 001` | ride at the phase 0.25; the frame of the piece does not matter |
| `layer(L1) state blend(0, 1, 0, 1, 0.5)` | `00000 1 1 000 11 001` | the receiver has no slot to blend |
| `empty(0)` | `00000 1 1 000 11 011 11 001` | a character without any layer |
| `layer(base) layer(L1)` | `00000 1 1 000 11 010 11 010 11 001` | the wide form has the same bits |

**S10. Not sent** (result false)

| List | Remark | `e[70]` | `e[75]` | `e[76]` |
|---|---|---|---|---|
| `layer(base) pose(walk, 0, 0) pose(lost, 1, 0) state` | | same | +1 | 0x66666666 |
| `layer(base) ready(0) state` | `tabs[0]` has no standplayer | same | +1 | 0x86dfee10 |
| `layer(base)`, 32 poses with 32 different animations | with 31 it is sent | +1 | same | same |
| `layer(base)`, 64 poses, all walk | with 63 it is sent | +1 | same | same |
| the last two together with lost | | same | +1 | 0x66666666 |
| `layer(L2) pose(lost, 0, 0) state` | lost is not to be sent, so the result is true | same | same | same |

**Phase fields.** For the last frame one less is right too (5.5).

| F | Frame | Bits in the narrow form | Field, narrow | Field, wide |
|---|---|---|---|---|
| 1 | 0 | 4 | 0 | 0 |
| 5 | 2 | 4 | 7 | 32767 |
| 8 | 7 | 4 | 15 | 65535 |
| 9 | 3.5 | 8 | 111 | 28671 |
| 9 | 8 | 8 | 255 | 65535 |
| 40 | 19.5 | 8 | 127 | 32767 |
| 64 | 1 | 8 | 4 | 1040 |
| 65 | 1 | 16 | 1023 | 1023 |
| 120 | 60 | 16 | 33042 | 33042 |
| 260 | 259 | 16 | 65534 | 65534 |
| 900 | 224.75 | 16 | 16383 | 16383 |

**Weight fields.** 1.0 has none, its command is `01`.

| Weight | 0.0 | 0.003 | 0.004 | 0.25 | 0.3 | 0.5 | 0.75 | 0.999 |
|---|---|---|---|---|---|---|---|---|
| Field | 0 | 0 | 1 | 63 | 76 | 127 | 191 | 254 |

## 8. Examples: receiving

The same characters; `a6` is 40 and `a7` is 77 unless a row says something else. Only the animation part is shown;
in front of it stand P1 to P4, narrow form. The calls after `u3x_v_begin` are written as `anim(animation, phase, slot)`,
`mark(animation, phase, slot, skeleton)`, `blend(first, second, into, mode, weight)`, `sub0(slot)`, `sub2()`, `sub3(slot)`
and `sub4()`. A phase or weight one unit in the last place away is right too, except for 0 and 0x3f800000.

**R1. The streams of S2**

| Stream | Calls |
|---|---|
| S2, narrow form | `sub2() anim(walk, 0x3efeff00, 0) anim(aim, 0x3eeeeef0, 1) blend(0, 1, 0, 1, 0x3e7cfcfe) sub2() anim(reload, 0x3f011281, 1) blend(0, 1, 1, 2, 0x3f800000) blend(0, 1, 0, 1, 0x3efeff00)` |
| S2, wide form | `sub2() anim(walk, 0x3effff00, 0) anim(aim, 0x3effff00, 1) blend(0, 1, 0, 1, 0x3e7cfcfe) sub2() anim(reload, 0x3f011281, 1) blend(0, 1, 1, 2, 0x3f800000) blend(0, 1, 0, 1, 0x3efeff00)` |

A visitor that is done after the second `sub2()` gets no further call, and the pose is good.

**R2. Good streams**

| Animation part | Calls | Remark |
|---|---|---|
| `00010 1 000000001100 000100101100 1 000 10 00000000 10 0000 01 0 0 00 11 011 11 001` | `anim(walk, 0x00000000, 0) anim(aim, 0x00000000, 1) blend(0, 1, 1, 1, 0x3f800000) sub3(2)` | the four cases of order and target; the empty pose behind the blend shows how many slots are in use |
| `00010 1 000000001100 000100101100 1 000 10 00000000 10 0000 01 0 1 01 11 011 11 001` | `anim(walk, 0x00000000, 0) anim(aim, 0x00000000, 1) blend(0, 1, 0, 2, 0x3f800000) sub3(1)` | |
| `00010 1 000000001100 000100101100 1 000 10 00000000 10 0000 01 1 0 10 11 011 11 001` | `anim(walk, 0x00000000, 0) anim(aim, 0x00000000, 1) blend(1, 0, 0, 6, 0x3f800000) sub3(1)` | |
| `00010 1 000000001100 000100101100 1 000 10 00000000 10 0000 01 1 1 11 11 011 11 001` | `anim(walk, 0x00000000, 0) anim(aim, 0x00000000, 1) blend(1, 0, 1, 1, 0x3f800000) sub3(2)` | |
| `00010 1 000000001100 000100101100 1 000 10 00000000 10 0000 11 100 11 011 11 001` | `anim(walk, 0x00000000, 0) anim(aim, 0x00000000, 1) sub4() sub3(1)` | |
| `00001 1 000000001100 1 000 10 00000000 11 000 01 11 000 00 11 001` | `anim(walk, 0x00000000, 0) sub0(0)` | the first mirror means a slot that is not in use |
| `00001 1 000000001100 1 000 11 110 10 11111111 11 111 11 001` | `anim(walk, 0x3f800000, 0)` | commands without a meaning |
| `00010 1 000000010100 000000000111 0 000 010 11 010 10 00000000 11 011 00 0 0 00 01111111 11 101 1111111111111111 11 001` | `sub2() anim(standplayer, 0x00000000, 0) sub3(1) blend(0, 1, 1, 1, 0x3efeff00) mark(reload, 0x3f800000, 2, 77)` | the stream of S8 |
| `00001 1 111111111111 1 000 10 10000000 11 001` | `anim(walk, 0x3f008081, 0)` | `a6` = 12: the default animation is walk |
| `00001 1 000000000011 1 111 11000000110000001100000011000000 10 1000000000000000 11 001` | `anim(dance, 0x3f000080, 0)` | a group by its name id |
| `00001 1 000000001101 1 000 10 10000000 11 001` | `anim(walk, 0x3f008081, 0)` | with a PS3 player; `u3x_ps3_anim_index(tabs[0], 13)` = 12 |
| `00010 0 000000001100 000100101100 0 000 001 10 0 00000000 11 001` | `anim(walk, 0x00000000, 0)` | the group of entry 1 is not there, but no command names it |
| `00001 1 000000011110 1 000 10 1000000000000000 11 001` | `anim(null, 0x00000000, 0)` | ride, not running |
| `00001 1 000000011110 1 000 10 1000000000000000 11 001` | `anim(piece, 0x3e99999a, 0)` | ride, running at 0x3f19999a (0.6): the game function gets ride, 0x55555555 and this phase, gives piece and changes the phase to 0x3e99999a |
| `00001 1 000000011110 1 000 10 1000000000000000 11 001` | `anim(null, 0x3e99999a, 0)` | the same, but the game function gives null |
| `00000 1 1 000 11 001` | | nothing to show |

**R3. Streams with a defect**

| Animation part | Error | Remark |
|---|---|---|
| `00001 1 000000001100 1 000 10 00000000 11 001` | 12 | `nbytes` = 0 |
| `00001 1 000000001100 1 000 10 00000000` | 1 | the stream ends here, without the end command |
| `00001 1 000000000111 1 010 10 0000000` | 1 | the stream ends here, inside a phase of 16 bits |
| `00001 1 000000001100 1 000 10 00000000 01 0 0 00 11 001` | 2 | one slot in use |
| `00001 1 000000001100 1 001 10 00000000 11 001` | 3 | `tabs[1]` is null |
| `00001 1 000000000011 1 111 11000000110000001100000011000001 10 1000000000000000 11 001` | 3 | no such group is loaded |
| `00001 1 100000001100 1 000 10 00000000 11 001` | 4 | position 2060 is outside the table |
| `00001 1 111111111111 1 000 10 10000000 11 001` | 4 | `a6` = 1000: there is no default animation |
| `00001 1 000000001100 1 000 10 00000000 10 00000000 11 001` | 11 | two animation commands for one entry, in order |
| `00011 0 000000001100 000100101100 000000010100 1 000 10 11 00000000 11 001` | 11 | entry number 3 with three entries |
| `00001 1 000000001100 1 000 01 0 0 00 10 00000000 10 00000000 11 001` | 2 | the blend is the first of two defects |

## 9. Helper build constraints

- Compiled with `--target=x86_64-unknown-elf -std=c++20 -O2 -ffreestanding -fno-builtin -fPIC -fvisibility=hidden
  -mno-red-zone -mno-sse -fno-stack-protector -fno-exceptions -fno-rtti -fno-jump-tables -nostdlibinc`. No library:
  only `<stdint.h>` and the shared tools of `CONVENTIONS.h`.
- No `float` or `double` is passed, returned or kept; float arithmetic goes through the `f_...` tools on u32 patterns.
- Every function that is not inlined carries `U3X_FN`. Constant data, if any, carries `U3X_RO`. No text constants are
  needed.
- There is no `memset` or `memcpy`: fill records with loops, not with `= {}` or struct copies that the compiler can turn
  into such calls. The finished object must not ask for either.
- No state is kept between calls. A `Notes` record and the like on the stack are fine. Both functions run on the game's
  threads for many characters per frame: no waiting, no logging.
- The helper has little room left, so short code is welcome.

## 10. Details

- **The drop command (`11 100`)** counts whenever at least one slot is in use: the visitor is told with `u3x_v_sub4`, and
  one slot less is in use afterwards. With no slot in use the result is free, as long as nothing outside the function's own
  memory is written and the reading ends.

  | Slots in use before | Commands | Calls |
  |---|---|---|
  | 1 | `11 100 11 011` | `sub4() sub3(0)` |
  | 2 | `11 100 11 011` | `sub4() sub3(1)` |
  | 3 | `11 100 11 011` | `sub4() sub3(2)` |

- **Position 0xfff when sending, narrow form**: sent like any other; 0x1000 is the first that is refused.
- **A stand-in with a name id in the table of `tabs[0]` but without an animation at its position** is not missing: the pose
  is sent with the phase field 0 (`10 0000` narrow, `10` and 16 zeros wide). A ready pose counts as not found (5.6, first
  row) only when `tabs[0]` is null or has no table, the table does not have the name id, or the position is above 0xfff.
- A command that begins in front of `count` words but reaches behind them belongs to the list. Only its first word counts.
- The name 0xfff while `tabs[0]` is null gives code 4. `u3x_ps3_anim_index` always gives a position; one behind the end of
  the table has no animation, so code 4 too.
- `nbytes` that is not a multiple of 4 is handed on as it is: the stream ends after 8 times `nbytes` bits.
- **An animation with one frame has the phase 0 (5.5)**, a streamed one too, whatever phase `u3x_stream_root` gives for the
  piece. Its width follows from 4.3 as always.
