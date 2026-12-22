# G46. Bookkeeping of one multiplayer kill

The code: `../reimpl2/G46/redone.cpp`, written from this text only. Chapter 12 describes the one function of the group that
stayed (`../reimpl2/G46/part_b.cpp`). This text says what the code must achieve. Any shape (other branches,
other helpers, other order of work) is fine as long as every rule, the effect order of section 7 and every example
holds. Offsets are hexadecimal when written with 0x; "image X" means the address `base + X`; values are
little-endian; s8 / s16 / s32 / u8 / u16 / u32 are signed or unsigned integers of that width; "++" on a field means
"add 1, wrapping in the field's width".

## 1. Purpose

On the PS3 the game's score manager handled every multiplayer kill itself; the PS4 game lost that code and the helper
restores it. For each kill the game is about to process, `u3x_kr_port` writes the kill into the score manager's kill
log, counts kills, deaths, suicides and assists, gives player and team score, hands out kill points (popup,
cash / XP award), sends stat **reports** (the game's stat system turns them into medals, missions and statistics),
and runs the medal routines of other groups.

It is called once per kill on the game thread (the helper hooks the entry of the kill handler at image 0x7350c0 and calls it via
the C wrapper `kr_port` of `kr_port.inc`, which only calls when `base` and `info` are not null). No locking, no timing,
no state of its own kept between calls.

## 2. What the new code must provide

One function with external C linkage, marked `U3X_FN`, name and signature exactly:

`extern "C" void u3x_kr_port(uintptr_t base, uint8_t *info, void *s);`

- `base`: game image base. `info`: the kill message from the game (4.3), never null. `s`: the helper's opaque context; only its
  switch word (4.1) is read, and it is passed on to the functions of section 3.
- Returns nothing.

Internal helpers are free (any number, any names) in a namespace of a new name. `u3x_kr_weapon_group` is an existing function
(chapter 12): call it, do not define it.

## 3. Existing project functions and game functions

Declare the project functions `extern "C"` exactly as written. They stay as they are.

### 3.1 Queries (no side effect)

| Declaration | Outcome |
|---|---|
| `uint8_t *u3h_ext(void);` | The helper extension block (4.2). Declared in CONVENTIONS.h. |
| `uint8_t *u3h_kr_np_by_id(uintptr_t base, uint32_t id);` | The net player with player id `id` (full 32 bits), or null (also for id 0). |
| `uint8_t *u3h_kr_prec(uint8_t *S, uint8_t *np);` | The player score record (0x130 bytes, 4.5) of `np` in the score manager, or a shared writable spare record when `np` is null or unknown to the score manager. Never null. |
| `int u3h_kr_30feec(uintptr_t base);` | Non-zero in a **co-op-style mode**. |
| `int32_t u3h_kr_mode_type(uintptr_t base);` | The current mode type (4.7), −1 without a mode record. |
| `int u3x_kr_friendly(uintptr_t base, const uint8_t *a, const uint8_t *b);` | **Friendly**: non-zero when `a` and `b` are the same pointer; otherwise 0 in mode type 0xe; otherwise non-zero exactly when both are non-null and their teams are equal. |
| `int u3x_kr_34fc04(uintptr_t base);` | Non-zero exactly in mode type 0xf. |
| `int32_t u3x_kr_37c984(uintptr_t base);` | **Alt score** value. |
| `int32_t u3x_kr_37c914(uintptr_t base);` | **Extra score** value. |
| `int32_t u3x_kr_37c9f4(uintptr_t base);` | The game's **standard kill value**. |
| `int32_t u3x_kill_points(uintptr_t base, uint32_t fn, uint8_t *np);` | The points of one of the game's point getters (fn = image offset, 4.9) for player `np`. |
| `int u3x_double_points(uintptr_t base, const uint8_t *np);` | Non-zero while the double-points event applies to `np` (null allowed). |
| `int u3x_kr_30ffa8(uintptr_t base, const uint8_t *np, int b);` | The assist multiplier (0 or 1). |
| `int32_t u3x_ai_kill_points(uintptr_t base, uint32_t w, uint32_t id, uint8_t *knp, int b);` | Points for an AI of kind `id` killed with weapon `w`. |
| `uint32_t u3x_kr_sid_cat(uintptr_t base, uint32_t h, const char *text);` | String id `h` continued over `text`. |
| `uint32_t u3h_crc_sid(const char *name);` | The string id of `name` ("net-kill-stealth" gives 0xc58ae515). |
| `int u3x_score_member(const uint8_t *S, uint32_t id);` | The score manager's member index of player id `id` (full 32 bits), or −1. |
| `uint32_t u3x_weapon_stat_number(const uint32_t *fixed, const uint32_t *extra, uint32_t weapon);` | The weapon's statistics number (0 when unknown; `extra` may be null). |
| `uint8_t *u3x_handle_obj(uint8_t *h);` | The object a game handle still names, or null. |
| `int u3x_has_tag(const uint8_t *bucket_head, const uint8_t *tags, uint32_t id);` | Non-zero when the tag set `tags` holds tag `id`, given the bucket head for that tag. |
| `int u3x_kr_weapon_group(uintptr_t base, uint32_t weapon);` | The weapon's group: 6 (close combat), 4 (thrown explosives) or 0. Called **group(w)** below. |

Game queries, called as `game_call<R>(base + offset, args...)`:

| Image offset | Arguments | Result |
|---|---|---|
| 0x721050 | (NGM) | pointer to the current mode record, or null; s32 at +0xc = mode type |
| 0x722670 | (NGM) | u8; non-zero = the **AI-mode flag** (modes with AI enemies) |
| 0x7270f0 | (NGM) | u8; non-zero = online game |
| 0x729b10 | (NGM) | u8; non-zero = a **kill-score mode** |
| 0x77c880 | (image 0x17dc230, player P, player Q) | u8; the **pair rule** of mode type 0xf for P's kill of / assist on Q (Q may be null) |
| 0x11f2bf0 | (u32 symbol id) | pointer to a symbol slot, or null; the pointer stored in the slot is the symbol's data |

NGM = the network game object at image 0x17cb060. All queries are free in count and order: call them as often and
whenever you like.

### 3.2 Effect calls

Each of these is a visible effect; section 7 gives their order.

| Declaration / game call | Outcome |
|---|---|
| `void u3h_kr_stat(uintptr_t base, void *s, uint32_t id, uint32_t amount, uint8_t *np);` | One **report** (id, amount, player). "Report (id, amount)" without a player means the player is KP (section 5). |
| `void u3x_add_score(uintptr_t base, void *s, uint8_t *S, uint8_t *np, int32_t pts);` | **Score**(P, pts): player score. |
| `void u3x_team_score(uintptr_t base, void *s, uint8_t *S, uint32_t team, int32_t pts);` | **TeamScore**(t, pts): team score; only the lowest bit of `team` is used. |
| `void u3x_award(uintptr_t base, void *s, uint8_t *S, uint8_t *np, int32_t pts, uint32_t type, uint32_t flag);` | **Award**(P, pts): always with type 0, flag 0. |
| `void u3x_kill_popup(uintptr_t base, void *s, uint8_t *np, uint8_t *other, const uint8_t *info, int32_t pts, uint32_t type, uint32_t dbl);` | **Popup**(P, other, pts, type, dbl); `info` is always the kill message. |
| `void u3x_kr_prof_add(uintptr_t base, const uint8_t *np, uint32_t n, uint32_t amount);` | **Profile**(P, n): profile counter n of P's user + 1 (amount 1). |
| `void u3x_booster_kill(uintptr_t base, void *s, uint8_t *knp, uint32_t flags, uint32_t w);` | **BoosterKill**: always (base, s, KP, MF, W). |
| `void u3x_weapon_boosters(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | **WeaponBoosters**(KP). |
| `void u3x_category_medals(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, const uint8_t *info, int team_mode);` | **CategoryMedals**; `team_mode` = the AI-mode flag as 0 / 1. |
| `void u3x_three_of_each(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | **ThreeOfEach**. |
| `void u3x_kr_379c18(uintptr_t base, void *s, uint8_t *knp, uint8_t *info);` | medal routine |
| `void u3x_kr_37952c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_3817b8(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info, int team_mode);` | medal routine; `team_mode` = AI-mode flag as 0 / 1 |
| `void u3x_kr_37992c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);` | medal routine |
| `void u3x_kr_37ab00(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);` | medal routine |
| `void u3x_kr_37a4bc(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_379ed8(uintptr_t base, void *s, uint8_t *S);` | medal routine |
| `void u3x_kr_379ff0(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_379430(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_3791ec(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *vnp, uint8_t *info);` | medal routine |
| `void u3x_kr_37a914(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_37a16c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp);` | medal routine |
| `void u3x_kr_37a32c(uintptr_t base, void *s, uint8_t *S, uint8_t *knp, uint8_t *info);` | medal routine |
| game 0x7aa560 (S) | **Standings**: the game recomputes the places |
| game 0x773b50 (image 0x17da200 + 0x1018·U, u32 W, u32 1, u32 0, u32 W, u32 B) | **TrackerCall**: the mission tracker of local user U notes a kill with weapon W |
| game 0x661ca0 (image 0x17c3404, u32 B, pointer to an s32) | **EnemyDownCall**: the game's note that an AI enemy went down; the s32 pointed to is a copy of the message time (a local copy, never the message itself) |

Medal routines get `base`, `s`, SM (`S`), KP (`knp`), VP (`vnp`) and the message (`info`) as their parameters name them.

From CONVENTIONS.h: `game_call`, `at`, `rd`, `f_add`, `f_sub`, `f_mul`, `f_to_int`, `f_less`, `u3h_ext`, `U3X_FN`,
`U3X_RO`.

## 4. Records and layouts

### 4.1 State object `s`: the switch word (u32 at `s` + 0x3d78)

| Bit | Meaning when set |
|---|---|
| 0x200 | **off**: the whole kill record is skipped |
| 0x400 | **no log**: the log is not moved and entry 0 not written (6.2) |
| 0x800 | **tallies off**: no kill / death / suicide / team-kill / assist / per-weapon / entity-victim tallies (the rules say "with tallies on") |
| 0x2000 | **checks off**: no medal routine calls, no CategoryMedals, no ThreeOfEach ("with checks on") |
| 0x4000 | no EnemyDownCall (6.11) |
| 0x8000000 | no character look-up in the AI-enemy step (6.11) |
| 0x10000000 | no exempt mark from the victim handle's character (6.4) |

### 4.2 The helper extension block (`u3h_ext()`), u32 words

Diagnostics; only their final values matter (any time within the call).

| Offset | Rule |
|---|---|
| 0x2bc0 | +1 on every call |
| 0x2bc4 | +1 when the mode record exists |
| 0x2bd0 | = N after the log step (only when that step runs) |
| 0x2bd4 | +1 per counted death (6.5) |
| 0x2bd8 | +1 per scored kill (6.9) |
| 0x2bdc, 0x2be0, 0x2be8 | = MF, KID, VID (when the mode record exists) |
| 0x2bec | +1 when the medal routines of 6.10 run |
| 0x2bf0 | +1 when the medal routines of 6.12 run |
| 0x2bf4 | +1 when the medal routines of 6.13 run |
| 0x2bf8 | +1 per counted assist (6.14) |
| 0x2bfc | +1 when the call is off |
| 0x31e0 | +1 per AI-enemy step that found a character |
| 0x31e4 | lower half +1 (wrapping inside its 16 bits, upper half kept) per ignored character (6.11) |
| 0x31e8 | +1 per report of 6.11 steps 5 and 6 |
| 0x31ec | = the id of the last report of 6.11 steps 5 and 6 |
| 0x4490 | +1 per doubling in mode type 10 (6.8) |
| 0x4450 | read: bit 0 set = no doubling in mode type 10 |
| 0x4824 | read: bit 0 set = cash display switch |

### 4.3 Kill message `info`

| Offset | Type | Meaning |
|---|---|---|
| 0 | s32 | **MT**, the kill's clock time (300 ticks per second) |
| 0x10, 0x14, 0x18 | float bit patterns | killer position x, y, z |
| 0x20, 0x24, 0x28 | float bit patterns | victim position x, y, z |
| 0x30 | u32 | **KID**, the killer's player id |
| 0x34 | u32 | **VID**, the victim's id (a player id, or an entity id) |
| 0x38 | u32 | **W**, the weapon id |
| 0x3c | u32 | its low byte is the B of TrackerCall |
| 0x40 + 4·i, i = 0..7 | u32 | ids of up to eight assisting players (0 = none) |
| 0x60 | u32 | **MF**, the flag word (bit meanings in the rules) |
| 0x64 | u8 | the B of EnemyDownCall |
| 0x68 | u32 | kind id of a killed AI (for `u3x_ai_kill_points`) |
| 0x6c | s32 | copied into entry 0 |
| 0x70 | u32 | string id of the victim's kind |

### 4.4 Score manager SM (image 0x17dd780)

| Offset | Type | Meaning |
|---|---|---|
| 0xe0 | u32 | **N**, the number of log entries (used as stored, also above 0x200) |
| 0xe4 + 0x28·i | 0x28 bytes | log entry i; entry 0 (**e0**) is the most recent |
| 0x60cc + 0x130·m | 0x130 bytes | the player score record of member m |

### 4.5 Log entry (0x28 bytes) and player score record (0x130 bytes)

Log entry:

| Offset | Type | Meaning |
|---|---|---|
| 0 | u8 | kind |
| 2 | u16 | killer id field |
| 4 | u16 | victim id field |
| 6 | s8 | killer side (team) |
| 7 | s8 | victim side |
| 8 | s32 | time |
| 0xc | u8 | weapon statistics number |
| 0xe, 0x10, 0x12 | u16 | killer position x, y, z in sixteenths |
| 0x14, 0x16, 0x18 | u16 | victim position x, y, z in sixteenths |
| 0x1c | s32 | copy of message +0x6c |
| 0x21 | u8 | MF bit 0x80000 as 0 / 1 |
| 0x22 | u8 | MF bit 0x100000 as 0 / 1 |
| 0x23 | u8 | MF bit 0x8000000 as 0 / 1 |
| 0x24 | u8 | MF bit 0x2000 as 0 / 1 |
| 0x25 | u8 | non-zero = **exempt** (the kill does not count for statistics) |

Player score record fields this group changes (all by "++"):

| Offset | Type | Meaning |
|---|---|---|
| 8 | s16 | kills |
| 0xa | s16 | kills of entity victims |
| 0xc | s16 | deaths |
| 0xe | u16 | assists |
| 0x10 | s16 | suicides |
| 0x12 | s16 | team kills (suicides included) |
| 0x48 | u16 | kills with MF bit 4 |
| 0x4e | u16 | kills with MF bit 0x40 |
| 0x54 | u16 | opponent kills with MF bit 0x80 |
| 0x56 | u8 | kills with MF bit 0x100 |
| 0x57 | u8 | alt-score kills |
| 0x58 | u16 | kills with MF bit 0x200 |
| 0x64 | u8 | kind-2 AI kills with weapon 0xb934b2b2 |
| 0x65 | u8 | kills with MF bit 0x2000000 |
| 0x6a | u8 | opponent kills with MF bit 8 |
| 0x6c | s16 | kills by a team-1 player in a running match with the AI-mode flag |
| 0xee + 2·j, j = 0..0x1a | s16 | kills per weapon slot j (j = 0: unlisted weapon) |

### 4.6 Net players, network game object, characters, image data

| Where | Type | Meaning |
|---|---|---|
| net player + 0x1e8 | u32 | local user number (the U of TrackerCall) |
| net player + 0x21c | s32 | **Team** |
| net player + 0x9a0 | s32 | clock value until which the last attacker counts |
| net player + 0x9a4 | u32 | player id of the last attacker |
| NGM + 0x31d | u8 | **opening byte**: 0 until the first scored stat reports of the match |
| NGM + 0x370, NGM + 0x378 | pointers | local player pointers; **local** P = P equals one of them |
| NGM + 0x6520 | pointer | entity table: `size` + 1 node pointers (index `size` = the end marker) |
| NGM + 0x655c | u32 | entity table `size` |
| entity node + 0, + 0x10, + 0x18 | pointer, u32, 16 bytes | next node of the bucket, entity id, game handle |
| image 0x17c3580 | pointer | clock object pointer (may be null); **Now** = its u32 at +0xc, 0 when the pointer is null |
| image 0x17d5c61 | u8 | **match-active byte**: non-zero during a match |
| image 0x1b3efd8 | u8 | non-zero once the tag index is built; the bucket head for tag 0xfd2c9c09 is at image 0x1b3efd8 + 0x9e8 |
| character + 0x38 | pointer | its tag set (may be null) |
| character + 0x708 | u64 | bit 48 = **ignored**, bit 49 = marked enemy |
| character + 0xbf8 | pointer | may be null; a non-zero u32 at +4 of it = under a special state |
| character + 0xc60 | s32 | AI kind |

### 4.7 Mode types, weapon tables, ids

- Mode types: 0xe = every player for himself (**solo mode**); 0xf, 10 (decimal) and 0x12 have special rules.
- **F** = the u32 table at image 0x13a6170 (statistics weapons); pass `base + 0x13a6170` as `fixed`.
- **WS** = the u32 table at image 0x13a66d0; indices 1 to 0x1a give the slot numbers used by the per-weapon tallies.
- **Extra list** = the data of symbol 0x9e354807 (null when the lookup gives null or the slot holds null); pass it as
  `extra`.
- Single weapon ids: 0x3d2f108b, 0xb934b2b2, and the stealth weapon = `u3h_crc_sid("net-kill-stealth")` (0xc58ae515;
  computing it or writing the constant are both fine). Read the tables from the running image; never copy their
  values into the code.
- Profile counters: 0x17b (AI enemies killed), 0x17c (group-6 kills), 0x17d (stealth kills).

### 4.8 Report ids

| Id | Report |
|---|---|
| 0x5c494554 | kill total |
| 0xb477093d | alt-score kills |
| 0x5258a989 | team mate revenge |
| 0x83daf02c | assists |
| 0x15fd6bcd | MF 0x2000000 count |
| 0x1e8153a6 | MF 0x40000000 |
| 0xd4f91f9a | entries with byte 0x23 |
| 0xbb000af1 | MF 0x8000000, group 6 |
| 0x5398047b | MF 0x8000000, group 4 |
| 0xc2b00a95 | weapon 0x3d2f108b |
| 0x78573763 | MF 0x4000000 |
| 0xd323c81d | MF 0x10000000 |
| 0xdc380255 | MF 0x20000000 |
| 0x76f0c8c8 | MF 0x100 count |
| 0x77240247 | MF 0x200 count |
| 0xcff265ed, 0x87cbf9cb, 0x3838b544, 0x68774d94 | MF 0x400, 0x8000, 0x800, 0x1000 |
| 0xb4210460, 0x6685348e, 0x0b854093, 0xcd644ff7 | MF 0x20000, 0x400000, 0x800000, 0x1000000 |
| 0xa622ff01 | own entries with byte 0x24 |
| 0xe5ad0b24 | MF 0x10000 |
| 0xd294ccd1 | far kill |
| 0x1bdbd578 | opening kill of the match |
| 0x0c65fecd, 0x9c498eb3, 0x35cfda1f, 0x38771768 | AI enemy: marked, special state, kind 2, kind 4 |
| 0x744a942b, 0xb759f1c7, 0xaa22db16, 0x5cff7436 | MF 0x80 (opponent kill), 4, 0x40, 0x10 |
| 0xffc1c7b5 | team kill with MF 0x100000 |
| 0x89c96ded | MF 8, opponent kill |
| 0x58b0d53d | killer run |
| 0x6f593a9b | victim run |

## 5. Terms

- **KP** = `u3h_kr_np_by_id(base, KID)` when MF has 0x1, else none. **VP** = `u3h_kr_np_by_id(base, VID)` when MF
  has 0x2, else none. **KR** = `u3h_kr_prec(SM, KP)` (the spare record when KP is none); **VR** likewise for
  VP.
- **Kill class**, exactly one row applies:

  | KP | VP | Class |
  |---|---|---|
  | none | anything | world kill |
  | a player | the same pointer as KP | suicide |
  | a player | none (MF 0x2 clear, or the look-up failed) | entity victim |
  | a player | another player, friendly(KP, VP) non-zero | team kill |
  | a player | another player, friendly(KP, VP) zero | opponent kill |

  In solo mode two different players are never friendly, so every kill of another player is an opponent kill.
- **solo mode** = mode type 0xe. **tallies on** / **checks on** = switch 0x800 / switch 0x2000 clear. **AI mode** = the AI-mode flag is set.
- **paid** = game 0x7270f0 non-zero, or bit 0 of ext 0x4824 set.
- **traitor flag** = MF bit 0x80000. **alt-score kill** = MF bit 0x4000. **preset score** = MF bit 0x200000.
- **BKV** (base kill value) = (preset score: 0 when `u3x_kr_34fc04` is non-zero, else 3; otherwise `u3x_kr_37c9f4`).
- **KK** = KID cut to its lower 16 bits; **VV** = VID cut likewise.
- "Doubled" = multiplied by 2 in 32 bits, wrapping (0x40000000 doubled twice gives 0).
- e0's exemption, sides and bytes 0x21 / 0x22 are their values after 6.3 (nothing later changes them).

## 6. Rules

### 6.1 Early exits

| Condition | Outcome |
|---|---|
| switch 0x200 clear and a mode record exists | ext 0x2bc0 and 0x2bc4 +1, ext 0x2bdc / 0x2be0 / 0x2be8 = MF / KID / VID; the rest of section 6 |
| switch 0x200 clear, no mode record (game 0x721050 gives null) | ext 0x2bc0 +1; no other effect or store |
| switch 0x200 set | ext 0x2bfc and 0x2bc0 +1; no other effect or store |

### 6.2 The log step (switch 0x400 clear)

- Entries move one place older: afterwards entry i + 1 holds the old entry i's bytes 0 .. 0x25 for every i from 0 up
  to min(N − 1, 0x1fd) (nothing for N = 0). Bytes 0x26 and 0x27 of every entry and the whole entry 0x1ff are never
  written by the move.
- Entry 0 then gets the fields below and those of 6.3; its bytes 1, 0xd, 0x1a, 0x1b, 0x20, 0x26 and 0x27 keep what
  they held:

  | Offset | Value |
  |---|---|
  | 0x24, 0x23 | MF 0x2000, MF 0x8000000, as 0 / 1 |
  | 0x1c | the s32 at message + 0x6c |
  | 0x14 .. 0x18, 0xe .. 0x12 | victim and killer position in sixteenths (below) |
  | 0xc | low 8 bits of `u3x_weapon_stat_number(F, extra list, W)` |
  | 8 | MT |
  | 4 | VV when MF has 0x2, else 0 |
  | 2 | KK when MF has 0x1, else 0 |
  | 0 | the kind of the table below |

  | MF 0x20 | MF 4 | MF 0x40 | Kind |
  |---|---|---|---|
  | clear | clear | clear | 0 |
  | clear | clear | set | 2 |
  | clear | set | any | 1 |
  | set | any | any | 6 |

- Position in sixteenths of a coordinate c: the lower 16 bits of c × 16 truncated toward zero, when −2^31 ≤ c × 16 <
  2^31; 0 for NaN, infinities and every value outside that range (examples 9.10 H14 / H15).
- N: when the stored N is below 0x200 it becomes N + 1 (stored); otherwise it stays. Ext 0x2bd0 = the resulting N.
- With switch 0x400 set: no move, entry 0 keeps its old content except for 6.3, N is unchanged, ext 0x2bd0 is not
  written; everything later uses the entries and N as they are.

### 6.3 Entry-0 bytes set in every call past 6.1 (final values)

"Solo, not suicide" = the mode is solo mode and the class is not suicide.

| Byte | Condition | Final value |
|---|---|---|
| 0x22 | always | MF 0x100000 as 0 / 1 |
| 0x21 | always | MF 0x80000 as 0 / 1 |
| 7 (victim side) | solo, not suicide | 1 |
| 7 | not that, VP exists | low 8 bits of Team(VP) |
| 7 | not that, no VP, log step ran | −1 |
| 7 | not that, no VP, switch 0x400 | unchanged |
| 6 (killer side) | solo, not suicide | 0 |
| 6 | not that, KP exists | low 8 bits of Team(KP) |
| 6 | not that, no KP, log step ran | −1 |
| 6 | not that, no KP, switch 0x400 | unchanged |
| 0x25 (exempt) | MF has no 0x200 and `u3h_kr_30feec` is non-zero, or the victim handle's character is ignored (6.4) | 1 |
| 0x25 | neither, log step ran | 0 |
| 0x25 | neither, switch 0x400 | unchanged |

### 6.4 The victim handle (only when MF has no 0x2, whatever the class)

- The victim handle is found in the entity table: h = 32-bit FNV-1a of the four bytes of VID, lowest byte first
  (start 0x811c9dc5, prime 0x01000193). When `size` is not 0 and the table pointer is not null, the first node of the
  chain starting at table[h mod size] (following the next pointers to null) whose id equals VID is the match. A
  match whose address equals table[size] counts as no match. **Victim handle** = match + 0x18, else none.
- The character is **ignored** for 6.3 when its bit 48 is set, it exists (`u3x_handle_obj(handle)` not null), switch
  0x10000000 is clear and there is a victim handle.

### 6.5 Deaths, suicides, team kills (tallies on only)

| Class | Stores |
|---|---|
| world kill without VP; entity victim | none |
| world kill, VP exists | VR deaths ++, ext 0x2bd4 +1 |
| opponent kill | VR deaths ++, ext 0x2bd4 +1 |
| team kill | KR team kills ++, VR deaths ++, ext 0x2bd4 +1 |
| suicide | KR team kills ++, KR suicides ++, VR deaths ++ (VR and KR are the same record), ext 0x2bd4 +1 |

### 6.6 Traitor credit (suicide or team kill with the traitor flag)

Credit for the kill passes to whoever last hit the killer. Attacker id = the u32 at KP + 0x9a4 when the s32 at
KP + 0x9a0 is greater than Now taken as s32 (a plain signed comparison), else 0. **H** = `u3h_kr_np_by_id(base,
attacker id)`. HR = `u3h_kr_prec(SM, H)`.

| H | Alt-score kill | `u3x_kr_34fc04` | Effects |
|---|---|---|---|
| exists, Team(H) ≠ Team(KP) | yes | any | with tallies on HR kills ++; HR alt-score kills ++; Score(H, alt score); report (0xb477093d, HR alt-score kills, H) |
| exists, Team(H) ≠ Team(KP) | no | any | with tallies on HR kills ++; Score(H, BKV) |
| exists, Team(H) = Team(KP) | any | any | none |
| none | yes | non-zero | none |
| none | yes | 0 | TeamScore(1 − Team(KP), alt score) |
| none | no | any | TeamScore(1 − Team(KP), BKV) |

The team argument is 1 − Team(KP) as u32 (only its lowest bit matters to TeamScore). Ext 0x2bd8 is not changed here.

### 6.7 Team score of a suicide or team kill without the traitor flag

u = 0 when Team(VP) is not 0, else 1.

| Alt-score kill | Preset score | Effect |
|---|---|---|
| no | no | none |
| no | yes | TeamScore(u, 0 when `u3x_kr_34fc04` is non-zero, else 3) (made also for 0) |
| yes | any | TeamScore(u, alt score) |

### 6.8 Opponent kill: score and points

Alt-score kill: Score(KP, alt score); KR alt-score kills ++; report (0xb477093d, KR alt-score kills). No points.

Not an alt-score kill: score effects and the points P follow this table (T = mode type, g = game 0x729b10; exactly one
row applies):

| g | T | paid | AI mode | Score effects | P |
|---|---|---|---|---|---|
| non-zero | any | no | any | S1 | no award |
| non-zero | not 0xf | yes | any | S1 | kp(0x6621a0) |
| non-zero | 0xf | yes | any | S1 | pair rule (KP, VP) non-zero: kp(0x6622a0), else kp(0x662320) |
| 0 | not 10, not 0xe | no | any | none | no award |
| 0 | not 10, not 0xe | yes | yes | none | no award |
| 0 | not 10, not 0xe | yes | no | none | kp(0x662220) |
| 0 | 0xe | no | any | Score(KP, 1) | no award |
| 0 | 0xe | yes | any | Score(KP, 1) | kp(0x6621a0) |
| 0 | 10 | no | any | none | no award |
| 0 | 10 | yes | any | none | kp(0x6621a0), doubled unless bit 0 of ext 0x4450 is set (when doubled: ext 0x4490 +1). This doubling is part of P and does not count for d below |

kp(fn) = `u3x_kill_points(base, fn, KP)`. S1 = Score(KP, BKV), then, when MF has 0x40000: Score(KP, extra score),
KR alt-score kills ++, report (0xb477093d, KR alt-score kills).

When there is a P and P is not 0: k = the number of these that hold: the traitor flag is set; `u3x_double_points(base,
KP)` is non-zero. P' = P × 2^k in 32 bits (wrapping); d = 1 when k ≥ 1, else 0. Then Popup(KP, VP, P', 0, d) when KP is
local, and Award(KP, P') (also when P' wrapped to 0).

**Team mate revenge** (not in solo mode; alt-score kill or not): report (0x5258a989, 1), once, when some entry of the
**revenge window** has all of: victim side (sign-extended) = Team(KP); victim field ≠ KK; killer field = VV; victim
side ≠ killer side. The revenge window = the older entries (index 1 up to N − 1) that come before (are newer than) the
first older entry whose time lies more than 750 ticks before MT ((MT − time) as wrapping s32 > 750). Exempt entries
take part.

### 6.9 Scored kill (opponent kill and entity victim)

- With tallies on: KR kills ++ and ext 0x2bd8 +1; KR 0x6c ++ when Team(KP) = 1, the AI-mode flag is set and the
  match-active byte (image 0x17d5c61) is non-zero; m = `u3x_score_member(SM, KID)`: when m ≥ 0, the per-weapon tally of
  slot j in member m's record ++, where j = the lowest of 1 .. 0x1a with WS[j] = W, or 0 when none.
- Report (0x5c494554, KR kills as u16) (also with tallies off).
- KP local: TrackerCall(U = the u32 at KP + 0x1e8, W, 1, 0, W, low byte of message + 0x3c).
- e0 not exempt: the stat reports (6.10).
- BoosterKill.
- With tallies on and a victim handle (6.4): KR 0xa ++.
- AI mode: the AI-enemy step (6.11) (also for an opponent kill, where there is no handle).

### 6.10 Stat reports (scored kill, e0 not exempt)

Reports in exactly this order (each row independent unless it says otherwise; the counter fields are KR's):

| # | Condition | Store, then report |
|---|---|---|
| 1 | MF 0x2000000 | 0x65 ++; (0x15fd6bcd, new 0x65) |
| 2 | MF 0x40000000 | (0x1e8153a6, 1) |
| 3 | MF 0x8000000 | (0xd4f91f9a, number of entries 0 .. N − 1 whose byte 0x23 is non-zero, any killer); then group(W) = 6: (0xbb000af1, 1); group(W) = 4: (0x5398047b, 1) |
| 4 | W = 0x3d2f108b, except when group(W) is neither 6 nor 4 and MF has 0x8000000 | (0xc2b00a95, 1) |
| 5 | MF 0x4000000; MF 0x10000000; MF 0x20000000 | (0x78573763, 1); (0xd323c81d, 1); (0xdc380255, 1), each for its own bit, in this order |
| 6 | MF 0x100 | 0x56 ++; (0x76f0c8c8, new 0x56) |
| 7 | MF 0x200 | 0x58 ++; (0x77240247, new 0x58) |
| 8 | MF 0x400, 0x8000, 0x800, 0x1000, 0x20000, 0x400000, 0x800000, 0x1000000 | one (id, 1) per set bit, in this bit order, ids of 4.8 |
| 9 | always | (`u3x_kr_sid_cat(base, message + 0x70, "-killed")`, 1) |
| 10 | MF 0x2000 | (0xa622ff01, number of entries 0 .. N − 1 with killer side ≠ victim side, killer field = KK and byte 0x24 non-zero) |
| 11 | MF 0x10000 and not MF 0x2000 | (0xe5ad0b24, 1) |
| 12 | the far-kill test holds and group(W) = 4 | (0xd294ccd1, 1) |
| 13 | opening byte 0 | (0x1bdbd578, 1); the byte becomes 1 |
| 14 | checks on | `u3x_kr_379c18`, then `u3x_kr_37952c`; ext 0x2bec +1 |

**Far-kill test (exact)**: dx, dy, dz = killer − victim coordinate (message floats); D = dx² + dy² + dz² computed in
single precision (round to nearest). The test holds when D ≥ 900.0; never when D is NaN. Examples 9.9 pin the exact
single-precision result at the boundary (the exact real sum and other ways of rounding give other answers there).

### 6.11 AI-enemy step (scored kill with the AI-mode flag)

- **Character** = `u3x_handle_obj(victim handle)` when there is a handle and switch 0x8000000 is clear; else none.
- Character exists: ext 0x31e0 +1. Its bit 48 set: the lower half of ext 0x31e4 +1 and no other effect or store of
  this step.
- Otherwise, P = `u3x_ai_kill_points(base, W, message u32 + 0x68, KP, MF 0x200 as 0 / 1)`, and these effects in this
  order:
  1. EnemyDownCall(B = message byte + 0x64, pointer to a copy of MT), unless switch 0x4000 is set.
  2. KP local and paid: Popup(KP, null, P, 0, 0).
  3. KP local: Profile(KP, 0x17b) (paid or not).
  4. Paid: Award(KP, P).
  5. With a character whose bit 49 is set: report (0x0c65fecd, 1).
  6. With a character, exactly one row of this table (after the report of step 5):

     | Condition | Effect |
     |---|---|
     | special state (the pointer at +0xbf8 is not null and its u32 at +4 is non-zero) | report (0x9c498eb3, 1) |
     | no special state, tagged (`u3x_has_tag(image 0x1b3efd8 + 0x9e8, tag set, 0xfd2c9c09)` non-zero, with a tag set present and the tag index built) | none |
     | no special state, not tagged, kind 4 | report (0x38771768, 1) |
     | no special state, not tagged, kind 2, W = 0xb934b2b2 | KR 0x64 ++; report (0x35cfda1f, new 0x64) |
     | no special state, not tagged, any other kind / weapon | none |

  Ext 0x31e8 / 0x31ec count the reports of steps 5 and 6 (4.2).

### 6.12 Follow-up (every class with a player killer)

When e0 is not exempt, in this order:

| # | Condition | Effect |
|---|---|---|
| 1 | MF 0x80 and opponent kill | KR 0x54 ++; report (0x744a942b, new 0x54) |
| 2 | MF 4 and not suicide | KR 0x48 ++; report (0xb759f1c7, new 0x48) |
| 3 | MF 0x40 and not suicide | KR 0x4e ++; report (0xaa22db16, new 0x4e) |
| 4 | MF 0x10 | report (0x5cff7436, 1) |
| 5 | checks on | `u3x_kr_3817b8` |
| 6 | group(W) = 6 | KP local: Profile(KP, 0x17c), then, when W is the stealth weapon, Profile(KP, 0x17d); with checks on `u3x_kr_37992c` |
| 7 | group(W) ≠ 6, checks on | CategoryMedals |
| 8 | checks on | `u3x_kr_37ab00`, `u3x_kr_37a4bc`, `u3x_kr_379ed8`, `u3x_kr_379ff0`, `u3x_kr_379430` in this order; ext 0x2bf0 +1 |
| 9 | not suicide, e0's two sides equal, e0 byte 0x21 clear, e0 byte 0x22 set | report (0xffc1c7b5, 1) |
| 10 | VP exists | the runs (6.13) |

Then, exempt or not: WeaponBoosters(KP) when KP is local.

### 6.13 Runs (follow-up with a victim player)

K0 = e0's killer side. In both walks entries 0 .. N − 1 are taken newest first and exempt entries are ignored
entirely.

- **Kw**: the end entry is the first non-exempt entry (going back from e0) that has killer field = KK with victim side = K0, or has victim
  field = KK. Kw = the number of non-exempt entries newer than the end entry (all of them when there is none) whose
  killer field is KK.
- **Dw**: the end entry is the first non-exempt entry (going back from e0) that has victim field = VV with victim side = K0, or has killer
  field = VV. Dw = the number of non-exempt entries newer than the end entry whose victim field is VV.

In this order:

| # | Condition | Effect |
|---|---|---|
| 1 | MF 8 and e0's sides differ | report (0x89c96ded, 1); then KR 0x6a ++ |
| 2 | always | report (0x58b0d53d, Kw) |
| 3 | checks on | `u3x_kr_37a32c` |
| 4 | always | report (0x6f593a9b, Dw, VP) |
| 5 | checks on | `u3x_kr_3791ec`, `u3x_kr_37a914`, ThreeOfEach, `u3x_kr_37a16c` in this order; ext 0x2bf4 +1 |

### 6.14 Assists (every class; not in solo mode)

SK = e0's killer side (sign-extended), except SK = 1 when the mode type is 0x12 and that side is −1. The eight message
ids are taken in rising index order; for each, the assister **A** = `u3h_kr_np_by_id(base, id)` (none for id 0). The
id is skipped when Team(A) ≠ SK, when Team(A) equals e0's victim side (sign-extended), or when there is no A.
Otherwise, with R = `u3h_kr_prec(SM, A)`:

- With tallies on: R assists ++; ext 0x2bf8 +1.
- When paid: points Q = (mode type 0xf: pair rule (A, VP) non-zero gives `u3x_kill_points(base, 0x6624a0, A)`,
  zero gives `u3x_kill_points(base, 0x662520, A)`; any other mode type: `u3x_kill_points(base, 0x6623a0, A)` ×
  `u3x_kr_30ffa8(base, KP, MF 0x200 as 0 / 1)` in 32 bits); doubled when `u3x_double_points(base, KP)` is
  non-zero (asked for the killer, also when KP is none). Then Popup(A, VP, Q, 1, 0) when A is local, and Award(A, Q)
  (also for Q = 0).
- Always: report (0x83daf02c, R assists as u16, A).

The same player listed twice is handled twice. The killer listed as an assister is handled like anyone else.

### 6.15 Standings

Every call past 6.1 ends with Standings.

## 7. Effect order

The effect calls of 3.2 must happen in this order (the stat system, the helper's diagnostics ring, the game's score,
standings and award state and the medal routines see each call as it arrives, and the medal routines read the log and
the score records, so the order and the memory each call sees are observable):

1. Player-kill scoring: for a suicide or team kill the effects of 6.6 (traitor flag) or 6.7 (no traitor flag); for an
   opponent kill those of 6.8 (score, alt-score report, Popup, Award, then the team mate revenge report).
2. Scored kill (6.9): kill-total report, TrackerCall, the reports of 6.10 in their order, BoosterKill, then the
   AI-enemy step (EnemyDownCall, Popup, Profile, Award, its reports).
3. Follow-up (6.12, with 6.13 inside its row 10), then WeaponBoosters.
4. Assists (6.14): per assister Popup, Award, report.
5. Standings.

Classes skip the phases that do not apply (world kill: only 4 and 5; suicide and team kill: 1, 3, 4, 5; entity
victim: 2, 3, 4, 5; opponent kill: all).

Memory each call sees:

- The log step, the bytes of 6.3 and the stores of 6.5 are in place before the first effect call.
- A counter that a report carries is increased before that report (the amount is the new value).
- HR kills / alt-score kills are increased before Score(H, ..); KR kills, 0x6c and the per-weapon tally before the
  kill-total report; KR 0xa before the first effect call of the AI-enemy step (or, without that step, before the
  follow-up); KR 0x6a after the report of 6.13 row 1; an assister's assists before its Popup / Award; the opening
  byte no earlier than its report and before `u3x_kr_379c18`.
- Ext diagnostics words: final values only.

## 8. Edge cases

| Case | Outcome |
|---|---|
| MF 0x1 set but KID unknown (or 0) | class "world kill"; e0's killer field is still KK, killer side stays −1 (9.2 H17) |
| MF 0x2 set but VID unknown | class "entity victim" with no entity look-up and no handle; e0's victim field is VV; no death counted |
| MF 0x1 and 0x2 clear | entity look-up for VID; world kill: only assists and Standings |
| world kill in solo mode | e0 sides become 0 / 1; no assists; only Standings |
| world kill, not solo mode, mode type 3 | SK = −1, so only an assister with Team −1 counts |
| suicide in solo mode | sides are both Team(KP) (no 0 / 1 override) |
| N = 0 | no move; e0 written; N becomes 1 |
| N = 0x1fe / 0x1ff | the move fills entries 1 .. 0x1fe; entry 0x1ff not written; N becomes 0x1ff / 0x200 |
| N = 0x200 or more | the move fills entries 1 .. 0x1fe; N unchanged; walks run over the stored N |
| switch 0x400 and N = 0 | walks see no entries (Kw = Dw = 0); e0 still gets the bytes of 6.3 |
| entity table size 0 or null table | no handle |
| the matching node is the end marker | no handle (even when a later node of the chain also matches) |
| stale handle (`u3x_handle_obj` null) | handle kept (KR 0xa still counts), no exempt mark, no character in 6.11 |
| Now pointer null | Now = 0 |
| attacker timer: until 0x7fffffff, Now 0x80000000 | attacker looked up (signed compare) |
| attacker timer: until 0x80000000, Now 0x7fffffff | no attacker |
| P = 0 in 6.8 | no Popup, no Award |
| P = 0x40000000, double points and traitor flag | Popup(.., 0, 0, 1) and Award(KP, 0) |
| P = −7 with double points | −14 |
| u8 / u16 counters at their maximum | wrap to 0; the report carries 0 |
| e0 exempt (co-op-style mode without MF 0x200, or an ignored AI) | no 6.10, no 6.12 rows; the scored-kill counts, kill-total report, TrackerCall, BoosterKill, AI-enemy step, WeaponBoosters and assists still run |
| ext 0x31e4 = 0xabcdffff and an ignored character | becomes 0xabcd0000 |

## 9. Examples

Every row was computed by running the v7.284 helper code in a test harness. Players: A = id 0x101, team 0, local,
member 0; B = 0x102, team 1, remote, member 1; C = 0x103, team 0, local (user 0), member 2; D = 0x104, team 1,
remote, member 3. Harness values: BKV source `u3x_kr_37c9f4` = 10, alt score 3, extra score 0, Now = 5000; point
getters 0x6621a0 → 100, 0x662220 → 50, 0x6622a0 → 150, 0x662320 → 75, 0x6623a0 → 20, 0x6624a0 → 30, 0x662520 → 15;
`u3x_ai_kill_points` = 285 (+1 with MF 0x200). Default message: A kills B, MF = 3, W = F[3], MT = 10000, killer at
(1, 2, 3), victim at (1.5, −2.25, 0.03), message + 0x3c = 0x1ff, + 0x64 = 7, + 0x6c = 0x7777, + 0x70 = H; mode type 3,
paid, kill-score mode, not AI mode, tallies and checks on, N = 0, opening byte 0. Weapon tables in the harness:
F[k] = 0xa000 + k except F[6] = 0xb934b2b2 and F[13] = 0xc58ae515; WS[j] = 0xb000 + j except WS[21] = 0x3d2f108b;
group 6 = F[1, 6..9, 13], group 4 = WS[20..23]. Notation: R(id, amount[, player]) = report (player KP when not
written; K = the "-killed" id of H); G1 = `u3x_kr_379c18`, `u3x_kr_37952c`; G2 = `u3x_kr_37ab00`, `u3x_kr_37a4bc`,
`u3x_kr_379ed8`, `u3x_kr_379ff0`, `u3x_kr_379430`; G3 = `u3x_kr_3791ec`, `u3x_kr_37a914`, ThreeOfEach,
`u3x_kr_37a16c`. "…" = the remaining effects of the default sequence.

### 9.1 The default opponent kill (complete effect sequence)

Score(A, 10); Popup(A, B, 100, 0, 0); Award(A, 100); R(0x5c494554, 1); TrackerCall(U 0, F[3], 1, 0, F[3], 0xff);
R(K, 1); R(0x1bdbd578, 1); G1; BoosterKill(A, 3, F[3]); `u3x_kr_3817b8`(team_mode 0); CategoryMedals(team_mode 0); G2;
R(0x58b0d53d, 1); `u3x_kr_37a32c`; R(0x6f593a9b, 1, B); G3; WeaponBoosters(A); Standings.

Stores: A kills 1, A per-weapon slot 0 = 1, B deaths 1, N = 1, opening byte 1; entry 0 bytes (hex, offset 0
first): `00 00 01 01 02 01 00 01 10 27 00 00 03 00 10 00 20 00 30 00 18 00 dc ff 00 00 00 00 77 77 00 00 00 00 00 00
00 00 00 00`; ext 0x2bc0, 0x2bc4, 0x2bd0, 0x2bd4, 0x2bd8, 0x2bec, 0x2bf0, 0x2bf4 = 1; 0x2bdc / 0x2be0 / 0x2be8 =
3 / 0x101 / 0x102.

### 9.2 Classes and frame

| Case | Effects | Stores (besides the log) |
|---|---|---|
| F1 switch 0x200 | none | ext 0x2bc0 = 1, 0x2bfc = 1 |
| F2 no mode record | none | ext 0x2bc0 = 1 |
| N1 MF = 2 (no killer), victim B | Standings | B deaths 1; e0 sides −1 / 1, killer field 0 |
| N2 same in solo mode | Standings | e0 sides 0 / 1 |
| H17 MF = 3, KID 0x999 unknown | Standings | e0 killer field 0x999, sides −1 / 1; B deaths 1 |
| N4 MF = 2, victim C, assister B, mode type 0x12 | Award(B, 20); R(0x83daf02c, 1, B); Standings | C deaths 1; B assists 1 |
| N3 MF = 2, victim C, assister B, mode type 3 | Standings | C deaths 1 |
| H18 VID 0x999 unknown (MF 3) | R(0x5c494554, 1); TrackerCall; R(K, 1); R(0x1bdbd578, 1); G1; BoosterKill; `u3x_kr_3817b8`; CategoryMedals; G2; WeaponBoosters(A); Standings | A kills 1; e0 victim field 0x999, victim side −1 |
| E1 MF = 1, VID 0x5000 in the entity table, character not ignored | as H18 | A kills 1, A 0xa = 1; e0 victim field 0 |
| E2 same, character bit 48 | R(0x5c494554, 1); TrackerCall; BoosterKill; WeaponBoosters(A); Standings | A kills 1, A 0xa = 1; e0 exempt |
| E3 same with switch 0x10000000 | as E1 | e0 not exempt |
| E4 the matching node is the end marker | as E1 | A 0xa unchanged |
| E7 co-op-style mode, MF 3 | Score(A, 10); Popup(A, B, 100, 0, 0); Award(A, 100); R(0x5c494554, 1); TrackerCall; BoosterKill; WeaponBoosters(A); Standings | e0 exempt |
| E8 co-op-style mode, MF 0x203 | default sequence with R(0x77240247, 1) right after TrackerCall | e0 not exempt; A 0x58 = 1 |

### 9.3 Suicide and team kills

| Case | Effects (before the follow-up) | Follow-up and rest | Stores |
|---|---|---|---|
| S1 A kills A | none | `u3x_kr_3817b8`; CategoryMedals; G2; R(0x58b0d53d, 0); `u3x_kr_37a32c`; R(0x6f593a9b, 0, A); G3; WeaponBoosters(A); Standings | A deaths, suicides, team-kill 1 |
| S2 A kills A, preset score, mode type 3 | TeamScore(1, 3) | as S1 | as S1 |
| S3 same, mode type 0xf | TeamScore(1, 0) | as S1 | as S1 |
| S4 A kills A, alt-score kill, alt score 4 | TeamScore(1, 4) | as S1 | as S1 |
| S5 B kills B, preset score | TeamScore(0, 3) | as S1 for B, no WeaponBoosters | B deaths, suicides, team-kill 1 |
| S7 A kills A, traitor flag, A + 0x9a0 = 6000, attacker B | Score(B, 10) | as S1 | as S1; B kills 1 |
| O1 A kills C | none | as S1 with R(0x6f593a9b, 0, C) and G3 with C | A team-kill 1, C deaths 1 |
| O2 A kills C, preset score | TeamScore(1, 3) | as O1 | as O1 |
| O2b B kills D, alt-score kill | TeamScore(0, 3) | for B, no WeaponBoosters | B team-kill 1, D deaths 1 |
| O3 A kills C, traitor flag, until 5000 = Now | TeamScore(1, 10) | as O1 | as O1 |
| O4 traitor flag, until 5001, attacker id 0x999 unknown | TeamScore(1, 10) | as O1 | as O1 |
| O5 traitor flag, attacker C (team 0) | none | as O1 | as O1 |
| O6 traitor flag, attacker B, preset score | Score(B, 3) | as O1 | as O1; B kills 1 |
| O7 traitor flag, attacker B, alt-score kill | Score(B, 3); R(0xb477093d, 1, B) | as O1 | as O1; B kills 1, B 0x57 = 1 |
| O8 traitor flag, no attacker, alt-score kill, mode type 3 | TeamScore(1, 3) | as O1 | as O1 |
| O9 same, mode type 0xf | none | as O1 | as O1 |
| O10 B kills D, traitor flag, no attacker | TeamScore(0, 10) | for B | B team-kill 1, D deaths 1 |
| O11 traitor flag, until 0x7fffffff, Now 0x80000000, attacker B | Score(B, 10) | as O1 | B kills 1 |
| O12 traitor flag, until 0x80000000, Now 0x7fffffff | TeamScore(1, 10) | as O1 | |
| O13 traitor flag, clock pointer null, until 1, attacker B | Score(B, 10) | as O1 | B kills 1 |
| O14 A kills C, MF 0x100003 | none | R(0xffc1c7b5, 1) right after G2 | |
| O15 A kills C, MF 0x180003 | TeamScore(1, 10) | no R(0xffc1c7b5) | |
| M11 A kills C, MF 0x100003, switch 0x400, N = 1, old e0 = C→D sides 3 / 4 | none | R(0xffc1c7b5, 1) (sides now 0 / 0) | e0 sides 0 / 0; N stays 1 |

### 9.4 Opponent kill points (A kills B unless said)

| Case | Effects up to the kill-total report | Other stores |
|---|---|---|
| K1 g = 0, mode type 10 | Popup(A, B, 200, 0, 0); Award(A, 200) | ext 0x4490 = 1 |
| K2 same, ext 0x4450 bit 0 | Popup(A, B, 100, 0, 0); Award(A, 100) | |
| K3 g = 0, mode type 10, unpaid | none | |
| K4 g = 0, solo mode | Score(A, 1); Popup(A, B, 100, 0, 0); Award(A, 100) | |
| K5 g = 0, solo mode, unpaid | Score(A, 1) | |
| K6 g = 0, mode type 3 | Popup(A, B, 50, 0, 0); Award(A, 50) | |
| K7 g = 0, mode type 3, AI mode | none (then the AI-enemy step: EnemyDownCall(7, 10000); Popup(A, null, 285, 0, 0); Profile(A, 0x17b); Award(A, 285)) | |
| K9 MF 0x40003, extra score 2 | Score(A, 10); Score(A, 2); R(0xb477093d, 1); Popup(A, B, 100, 0, 0); Award(A, 100) | A 0x57 = 1 |
| K10 mode type 0xf, pair rule 1 | Score(A, 10); Popup(A, B, 150, 0, 0); Award(A, 150) | |
| K11 mode type 0xf, pair rule 0, preset score | Score(A, 0); Popup(A, B, 75, 0, 0); Award(A, 75) | |
| K12 preset score, mode type 3 | Score(A, 3); Popup(A, B, 100, 0, 0); Award(A, 100) | |
| K13 unpaid | Score(A, 10) | |
| K14 double points | Score(A, 10); Popup(A, B, 200, 0, 1); Award(A, 200) | |
| K15 double points and traitor flag | Score(A, 10); Popup(A, B, 400, 0, 1); Award(A, 400) | |
| K16 traitor flag | Score(A, 10); Popup(A, B, 200, 0, 1); Award(A, 200) | |
| K17 B kills A (B remote) | Score(B, 10); Award(B, 100) | |
| K18 P = 0, double points | Score(A, 10) | |
| K19 P = 0x40000000, double points, traitor flag | Score(A, 10); Popup(A, B, 0, 0, 1); Award(A, 0) | |
| K20 P = −7, double points | Score(A, 10); Popup(A, B, −14, 0, 1); Award(A, −14) | |
| K21 alt-score kill, alt score 5 | Score(A, 5); R(0xb477093d, 1) | A 0x57 = 1 |
| K23 g = 0, mode type 10, double points | Popup(A, B, 400, 0, 1); Award(A, 400) | ext 0x4490 = 1 |

### 9.5 Team mate revenge (A kills B at MT 10000; older entries listed newest first)

| Older entries | R(0x5258a989, 1) after Award |
|---|---|
| B→C (1/0) @9800 | yes |
| B→C @9250 | yes |
| B→C @9249 | no |
| B→A @9800 | no |
| D→C @9900, B→C @9800, B→C @9000 | yes (once) |
| D→C @9000, B→C @9800 | no (the run ends at 9000) |
| B→C (1/1) @9800 | no |
| B→C @10100 | yes |
| B→C (1/−1) @9800 | no |
| B→C @9800 exempt | yes |
| B→C @9800, solo mode | no |

### 9.6 Assists (A kills B unless said; effects after WeaponBoosters, before Standings)

| Assister ids | Effects | Stores |
|---|---|---|
| C, D, 0x999, 0, A, C | Popup(C, B, 20, 1, 0); Award(C, 20); R(0x83daf02c, 1, C); Popup(A, B, 20, 1, 0); Award(A, 20); R(0x83daf02c, 1, A); Popup(C, B, 20, 1, 0); Award(C, 20); R(0x83daf02c, 2, C) | C assists 2, A assists 1, ext 0x2bf8 = 3 |
| C; mode type 0xf, pair rule 0 | Popup(C, B, 15, 1, 0); Award(C, 15); R(0x83daf02c, 1, C) | |
| C; unpaid | R(0x83daf02c, 1, C) | C assists 1 |
| C; co-op-style mode, MF 3 | Popup(C, B, 0, 1, 0); Award(C, 0); R(0x83daf02c, 1, C) | |
| C; co-op-style mode, MF 0x203 | Popup(C, B, 20, 1, 0); Award(C, 20); R(0x83daf02c, 1, C) | |
| C; double points | Popup(C, B, 40, 1, 0); Award(C, 40); R(0x83daf02c, 1, C) | |
| E (id 0x105, remote, not a member) | Award(E, 20); R(0x83daf02c, 1, E) | spare record assists 1 |
| C; tallies off | Popup(C, B, 20, 1, 0); Award(C, 20); R(0x83daf02c, 0, C) | |
| C; solo mode | none | |
| C; A kills A | none (C is on the victim side 0) | |
| C; entity victim (MF 1) | Popup(C, null, 20, 1, 0); Award(C, 20); R(0x83daf02c, 1, C) | |
| B; MF 2, victim C, mode type 0x12, double points | Award(B, 40); R(0x83daf02c, 1, B) | |
| C with Team −1; MF 2, victim B | Popup(C, B, 20, 1, 0); Award(C, 20); R(0x83daf02c, 1, C) | |

### 9.7 Scored kill

| Case | Differences from 9.1 |
|---|---|
| C1 B kills A, match byte 1, AI mode | Score(B, 10); Award(B, 100); no TrackerCall; AI-enemy step EnemyDownCall; Award(B, 285); team_mode 1 for `u3x_kr_3817b8` / CategoryMedals; no WeaponBoosters; B 0x6c = 1 |
| C2 same with match byte 0 | B 0x6c unchanged |
| C3 W = WS[5] | per-weapon slot 5 (record + 0xf8) |
| C4 W = WS[0x1a] | slot 0x1a (record + 0x122) |
| C5 W = WS[0x1b] | slot 0 |
| C6 killer E (not a member) | spare record kills 1; no per-weapon count; E is remote |
| C7 tallies off | R(0x5c494554, 0); no count, no ext 0x2bd4 / 0x2bd8 |
| C8 killer C with user 3 | TrackerCall tracker at image 0x17da200 + 0x1018·3 |
| C21 opening byte 1 | no R(0x1bdbd578) |
| C22 checks off | no medal routine, CategoryMedals or ThreeOfEach; ext 0x2bec / 0x2bf0 / 0x2bf4 unchanged |

### 9.8 Stat reports

| Case | Reports between TrackerCall and G1 (in order) |
|---|---|
| default | R(K, 1); R(0x1bdbd578, 1) |
| C9: MF = 3 + 0x2000000 + 0x40000000 + 0x8000000 + 0x4000000 + 0x10000000 + 0x20000000 + 0x100 + 0x200 + 0x400 + 0x8000 + 0x800 + 0x1000 + 0x20000 + 0x400000 + 0x800000 + 0x1000000 + 0x2000 + 0x10000, W = F[1], older entries (all with bytes 0x23 and 0x24 set) A→D (0/1), A→C (0/0), C→D (0/1) | R(0x15fd6bcd, 1); R(0x1e8153a6, 1); R(0xd4f91f9a, 4); R(0xbb000af1, 1); R(0x78573763, 1); R(0xd323c81d, 1); R(0xdc380255, 1); R(0x76f0c8c8, 1); R(0x77240247, 1); R(0xcff265ed, 1); R(0x87cbf9cb, 1); R(0x3838b544, 1); R(0x68774d94, 1); R(0xb4210460, 1); R(0x6685348e, 1); R(0x0b854093, 1); R(0xcd644ff7, 1); R(K, 1); R(0xa622ff01, 2); R(0x1bdbd578, 1) — and later Profile(A, 0x17c), `u3x_kr_37992c`, R(0x58b0d53d, 2) |
| C10 MF 0x10003 | R(K, 1); R(0xe5ad0b24, 1); R(0x1bdbd578, 1) |
| C11 MF 0x8000003, W = 0x3d2f108b (group 4) | R(0xd4f91f9a, 1); R(0x5398047b, 1); R(0xc2b00a95, 1); R(K, 1); R(0x1bdbd578, 1) |
| C12 same, 0x3d2f108b in no group | R(0xd4f91f9a, 1); R(K, 1); R(0x1bdbd578, 1) |
| C13 MF 3, W = 0x3d2f108b in no group | R(0xc2b00a95, 1); R(K, 1); R(0x1bdbd578, 1) |
| C23 MF 0x2000303, A 0x65 = 255, 0x56 = 255, 0x58 = 0xffff | R(0x15fd6bcd, 0); R(0x76f0c8c8, 0); R(0x77240247, 0); R(K, 1); R(0x1bdbd578, 1) |

### 9.9 Far kill (W = WS[20], group 4; victim at the origin unless said)

| Killer position | R(0xd294ccd1, 1) |
|---|---|
| (30, 0, 0) | yes |
| (29.999998, 0, 0) | no |
| (10, 20, 10), victim (−7.320508, 0, 0) | no |
| (NaN, 2, 3), victim default | no |
| (+inf, 2, 3), victim default | yes |
| (+inf, 2, 3), victim (+inf, −2.25, 0.03) | no (inf − inf is NaN) |
| (5, −25, 0), victim (5, 5, 0) | yes |
| (−0x1.531d46p+4, −0x1.fab58cp+3, 0x1.c49afap+3) | yes |
| (0x1.15b54cp+4, −0x1.0ac2acp+4, 0x1.1e8f88p+4) | no |
| (0x1.c964c0p−1, 0x1.18b51cp+4, 0x1.8519aap+4) | no |
| W = F[1] (group 6), killer (0, 0, 0), victim (31, 0, 0) | no |

### 9.10 Log and entry 0

| Case | Result |
|---|---|
| H1 N = 0x1fd, entries i hold killer field i | entries 1 .. 0x1fd = old 0 .. 0x1fc; N = 0x1fe; ext 0x2bd0 = 0x1fe |
| H3 N = 0x1ff | entries 1 .. 0x1fe = old 0 .. 0x1fd; entry 0x1ff unchanged; N = 0x200 |
| H4 N = 0x200 | entries 1 .. 0x1fe = old 0 .. 0x1fd; entry 0x1ff unchanged; N stays 0x200; ext 0x2bd0 = 0x200 |
| H19 N = 0x201 | the same move; N stays 0x201; ext 0x2bd0 = 0x201 |
| H5 N = 1, old e0 bytes 1, 0xd, 0x1a, 0x1b, 0x20, 0x26, 0x27 = 0xee, old entry 1 bytes 0x26 / 0x27 = 0x11 / 0x22 | new e0 keeps 0xee in all seven bytes; new entry 1 has 0xee in bytes 1, 0xd, 0x1a, 0x1b, 0x20 and 0x11 / 0x22 in 0x26 / 0x27 |
| H6 switch 0x400, N = 1, old e0 = C→D exempt | e0 unchanged except 6.3; e0 stays exempt: no 6.10 / 6.12 rows |
| H6b switch 0x400, MF = 2, old e0 sides 5 / 6 | e0 sides 5 / 1 |
| H7 MF 3 + 0x20 + 4 + 0x40 | kind 6 |
| H8 MF 3 + 4 + 0x40 | kind 1 |
| H9 MF 3 + 0x40 | kind 2 |
| H10 MF 3 + 0x8000000 + 0x2000 + 0x80000 + 0x100000 (A kills C) | bytes 0x21 .. 0x25 = 1, 1, 1, 1, 0 |
| H11 W = extra list entry 1 | weapon number 0x14 |
| H12 W unknown | weapon number 0 |
| H13 W = extra list entry 1, symbol missing | weapon number 0 |
| H14 positions killer (−1.9, 4095.97, 5000), victim (2^27, NaN, −inf) | 0xffe2, 0xffff, 0x3880, 0, 0, 0 |
| H15 positions killer (−2048, 2047.99, −2^27), victim (bits 0x00000010, −0.0625, −0.06) | 0x8000, 0x7fff, 0, 0, 0xffff, 0 |
| H16 KID 0x10101 (= A), VID 0x20102 (= B) | killer field 0x101, victim field 0x102; ext 0x2be0 = 0x10101 |

### 9.11 AI-enemy step (AI mode flag set; MF 1, VID 0x5000 in the entity table, killer A unless said)

| Character / setup | Effects from EnemyDownCall on (before `u3x_kr_3817b8`) | Stores |
|---|---|---|
| kind 4 | EnemyDownCall(7, 10000); Popup(A, null, 285, 0, 0); Profile(A, 0x17b); Award(A, 285); R(0x38771768, 1) | ext 0x31e0 1, 0x31e8 1, 0x31ec 0x38771768 |
| bit 48 | none (and e0 exempt: no 6.10 / 6.12) | ext 0x31e0 1, 0x31e4 lower half +1 |
| bit 48, switch 0x8000000 | EnemyDownCall; Popup; Profile; Award (no reports) | e0 exempt |
| kind 2, W = 0xb934b2b2, bit 49 | EnemyDownCall; Popup; Profile; Award; R(0x0c65fecd, 1); R(0x35cfda1f, 1) | A 0x64 = 1; ext 0x31e8 = 2 |
| kind 2, other weapon | EnemyDownCall; Popup; Profile; Award | |
| bit 49 and special state | EnemyDownCall; Popup; Profile; Award; R(0x0c65fecd, 1); R(0x9c498eb3, 1) | |
| special pointer with 0 at +4, kind 4 | … R(0x38771768, 1) | |
| tagged, kind 4 | EnemyDownCall; Popup; Profile; Award | |
| tag set but table byte 0, kind 4 | … R(0x38771768, 1) | |
| switch 0x4000, killer B (remote), unpaid, kind 4 | R(0x38771768, 1, B) only | |
| local A, unpaid, kind 4 | EnemyDownCall; Profile(A, 0x17b); R(0x38771768, 1) | |
| player victim (A kills B) | EnemyDownCall; Popup(A, null, 285, 0, 0); Profile; Award(A, 285) | |
| no entity, MF 0x201 | EnemyDownCall; Popup(A, null, 286, 0, 0); Profile; Award(A, 286) | |
| kind 2, W = 0xb934b2b2, A 0x64 = 255 | … R(0x35cfda1f, 0) | A 0x64 = 0 |

### 9.12 Follow-up and runs

| Case | Follow-up effects (in order, before WeaponBoosters) |
|---|---|
| M1 W = F[1] | `u3x_kr_3817b8`; Profile(A, 0x17c); `u3x_kr_37992c`; G2; runs |
| M2 W = stealth weapon | `u3x_kr_3817b8`; Profile(A, 0x17c); Profile(A, 0x17d); `u3x_kr_37992c`; G2; runs |
| M3 B kills A, W = F[1], checks off | R(0x58b0d53d, 1, B); R(0x6f593a9b, 1, A) only |
| M4 MF 3 + 0x80 + 4 + 0x40 + 0x10 | R(0x744a942b, 1); R(0xb759f1c7, 1); R(0xaa22db16, 1); R(0x5cff7436, 1); `u3x_kr_3817b8`; … |
| M5 same, A kills C | R(0xb759f1c7, 1); R(0xaa22db16, 1); R(0x5cff7436, 1); … |
| M6 same, A kills A | R(0x5cff7436, 1); … |
| M7 MF 1 + 0x80 + 4, entity victim | R(0xb759f1c7, 1); `u3x_kr_3817b8`; CategoryMedals; G2 (no runs) |
| M8 MF 0x83, A kills C in solo mode (opponent kill) | R(0x744a942b, 1); … |
| M9 MF 0x100003 (A kills B) | no R(0xffc1c7b5) |
| M10 MF 0x100003, A kills A | no R(0xffc1c7b5) |
| M13 co-op-style mode (e0 exempt), B kills A | none (no WeaponBoosters either: B is remote) |
| T1 MF 0xb | … G2; R(0x89c96ded, 1); R(0x58b0d53d, 1); … (A 0x6a = 1) |
| T2 MF 0xb, A kills C | no R(0x89c96ded); R(0x58b0d53d, 0) |

Run walks (A kills B; older entries newest first; "x" = exempt):

| Older entries | Kw | Dw (to B) |
|---|---|---|
| A→D, A→B, B→A x, A→D, D→A, A→B | 4 | 3 |
| C→B, A→C (0/0), D→B (0/0), B→C | 1 | 2 |
| A→A (0/0), A→D | 1 | 1 |
| B→B (1/1), C→B | 1 | 1 |
| C→B (0/1), D→B (1/0), C→B (0/1) | 1 | 2 |
| solo mode, A kills C: A→D (0/1), A→B (0/0) | 2 | 1 (to C) |
| KID 0x10101 (= A), A→D | 2 | 1 |
| A kills A: A→D | 0 | 0 (to A) |
| A kills C: A→D | 0 | 0 (to C) |
| switch 0x400, N = 0 | 0 | 0 |

## 10. Build constraints

- Built with the CONVENTIONS.h flags: freestanding, no library (no `memset` / `memcpy` calls; zero-filling or copying
  a local array or a 0x26-byte block can make the compiler emit one, so copy with an explicit loop of small units the
  compiler will not turn into a call, or check the object file), no exceptions, no RTTI, no jump tables, no SSE code
  generation (float values only as 32-bit patterns through the CONVENTIONS.h tools), no float or double passed or
  returned by value between non-inlined functions, no static tables of game values.
- String literals only in `U3X_RO` arrays ("-killed", "net-kill-stealth").
- Weapon tables and the extra list come from the running image at call time.
- The game's image is not patched by this group.

## 11. Details

- Queries without an effect (the game's point getters, 0x7a8150) are free in count and order.
- **Stealth weapon (6.12, row 6)**: both Profile calls need a local KP. A remote killer gets neither; the rest of the row does
  not depend on it.
  - B (remote) kills A with the stealth weapon, checks on: no Profile call; `u3x_kr_3817b8`, then `u3x_kr_37992c`.
  - A (local) kills B with it: Profile(A, 0x17c), Profile(A, 0x17d), then `u3x_kr_37992c`.
- **Last attacker (6.6)**: HR alt-score kills ++ happens with tallies on and off. Only HR kills ++ needs tallies on. Example
  9.3 O7 with switch 0x800, B's alt-score kills 4 before: Score(B, 3) with that count already at 5; report
  (0xb477093d, 5, B); B's kills do not change.
- **Alt-score kill (6.8) and the MF 0x40000 part of S1**: KR alt-score kills ++ comes after the Score call and before the
  report. Every Score(KP, ..) sees the old count, the report carries the new one. Only for H (6.6) the count is up before
  the Score call. Tallies do not matter here either.
  - A kills B, MF 0x4003, A's alt-score kills 5 before: Score(A, 3) sees 5; report (0xb477093d, 6).
  - Kill-score mode, MF 0x40003, extra score 2, 5 before: Score(A, 10) and Score(A, 2) both see 5; report (0xb477093d, 6).
- **Far-kill test (6.10)**: D = (dx·dx + dy·dy) + dz·dz, every product and every sum rounded to single precision on its own,
  no fused step.

## 12. Kept function

`int u3x_kr_weapon_group(uintptr_t base, uint32_t weapon)` tells the group of a kill weapon: 6 (close combat and stealth) when
`weapon` is one of the entries 1, 6 to 9 and 13 of the u32 list at image 0x13a6170; otherwise 4 (thrown explosives) when it is
one of the entries 20 to 23 of the u32 list at image 0x13a66d0; otherwise 0. It only reads the image.
