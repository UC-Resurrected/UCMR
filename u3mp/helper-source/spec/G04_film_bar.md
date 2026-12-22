# G04. The bar under a running film

The code: `../reimpl2/G04/redone_bar.cpp` (the block `film-bar`), written from this text only. The film actions and the drawing
tools it uses are in `G04_film_hud.md`. This text says what the code must achieve, not how.

## 1. Purpose

While a saved film (a recorded multiplayer match) plays in the Cinema, the HUD shows a bar near the lower edge of the
screen:

- a row of picture buttons, with the caption of the chosen one below it and a highlight behind it;
- above the buttons a time line: how far the film has got, the marks of the chosen clip, the time now at its
  left end and the total time at its right end;
- above the time line, right over the place the film is at, its speed ("x2.0");
- at the top of the screen the name of the film.

This group is one function that draws all of it once. It runs once per HUD draw. Other code decides which buttons
there are, which one is chosen, how visible the bar is and what the film does; this function only reads that, draws,
and keeps a few diagnostic words for the maintainers. It changes nothing in the film or in the bar.

## 2. Interface

### 2.1 Function to provide

```cpp
extern "C" U3X_FN int u3x_k26_draw(uintptr_t base, uint8_t *fields, uint8_t *hud_frame);
```

| Parameter | Meaning |
|---|---|
| `base` | load address of the game image; "image offset X" below means the address `base + X` |
| `fields` | the fields of the bar, an element of the HUD object (3.1); always a usable address |
| `hud_frame` | an address in the HUD draw that is under way; it may be unusable (5.1). Only one value is read from there (3.4) |
| result | always 0 |

Everything else in the new part is private to it: names, namespaces and structure are free.

### 2.2 The code around it

The helper's C part calls the function once per HUD draw while the bar is there, directly after the bar's fields were
brought up to date. It ignores the result. Nothing the function reads changes while it runs.

### 2.3 Helper functions to call

They exist already, declared `extern "C"` as follows. Floats are passed as their 32-bit patterns.

```cpp
int         u3x_k26_callees(uintptr_t base);
uint32_t    u3x_k26_col(const uint32_t colour[4]);
void        u3x_k26_cursor(uintptr_t base, const uint8_t *fields, const FilmBarLayout *layout, uint32_t opacity);
uint64_t    u3x_k26_f2d(uint32_t value);
void        u3x_k26_quad(uintptr_t base, uint64_t context, uint64_t texture, uint32_t left, uint32_t top,
                         uint32_t right, uint32_t bottom, const uint32_t colour[4]);
void        u3x_k26_sprite(uintptr_t base, uint64_t image, uint32_t index, const uint32_t colour[4], uint32_t x,
                           uint32_t y, uint32_t w, uint32_t h, uint32_t centred, uint32_t hud_flag);
const char *u3x_k26_str(uintptr_t base, uint32_t id);
uint64_t    u3x_k26_tex(uintptr_t base, uint32_t id);
void        u3x_k26_text(uintptr_t base, uint32_t *block, const char *text);
void        u3x_k26_time(uintptr_t base, char *buffer, int32_t seconds);
void        u3x_k26_tp(uint32_t *block);
int         u3x_k29_eok(const void *record);
volatile uint32_t *u3h_i03_d(void);
```

| Function | What it does |
|---|---|
| `u3x_k26_callees` | Not 0: this is the game version whose functions we know. 0: no game function may be called at all |
| `u3x_k26_col` | Packs a colour (r, g, b, a as floats 0..1) into the one word a text block wants: one byte each, r lowest, a highest |
| `u3x_k26_cursor` | Draws the highlight behind the chosen button. It takes the place from `fields` and `layout` and lets the highlight pulse by itself |
| `u3x_k26_f2d` | The bits of the double with the value of a float |
| `u3x_k26_quad` | Draws a rectangle from (left, top) to (right, bottom) in one colour (r, g, b, a). `texture` 0: plain, else the picture of that handle, stretched to the rectangle. `context`: see 5.5 |
| `u3x_k26_sprite` | Draws picture `index` of `image` with its upper left corner at (x, y), w wide and h high, tinted with the colour. The last two values are 0 here |
| `u3x_k26_str` | The text of a text id in the player's language. Only looks it up; always returns a text |
| `u3x_k26_tex` | The handle of a picture of the user interface. Only looks it up |
| `u3x_k26_text` | Draws a text, or only measures it (3.5) |
| `u3x_k26_time` | Writes a number of seconds as text into a buffer of 64 bytes: "m:ss", from one hour on "h:mm:ss" |
| `u3x_k26_tp` | Fills a text block (48 words) with the defaults |
| `u3x_k29_eok` | 1: the address can be a button record, 0: it cannot (null and other impossible addresses) |
| `u3h_i03_d` | Eight more diagnostic words of the helper |

`FilmBarLayout` is defined already, too. So that the part also compiles alone, repeat it with its guard:

```cpp
#ifndef R2_HAVE_FILMBARLAYOUT
#define R2_HAVE_FILMBARLAYOUT 1
struct FilmBarLayout { uint32_t width, left, baseline, top; };   // four float patterns
#endif
```

### 2.4 Game functions

They are called with `u3x_k26_call` and a `GameCall` (both in the conventions header). Every slot that is not named
is 0.

| Image offset | What it does | Slots | Result |
|---|---|---|---|
| 0x139cab0 | prints into a buffer like `snprintf` | i[0] buffer, i[1] its size, i[2] address of the format text (a `U3X_RO` array of the new part), x[0] all 64 bits of the double to print (`u3x_k26_f2d`), al = 1 | not needed |
| 0x6a2700 | says which second the running film is at; changes nothing | i[0] address of the film state (3.3) | the low 32 bits, signed |
| 0x63d6f0, 0x640ac0 | the game's own panel | see 5.5 | none |

Every block whose address reaches the game (text blocks, colours, the blocks of 5.5) starts at a multiple of 16.
Texts, buffers and blocks are used up when the call returns; they may be reused or go away then.

## 3. Fields and records (all only read)

### 3.1 The fields of the bar, `fields`

| Offset | Type | Meaning |
|---|---|---|
| +0x004 | float | **C**, the place of the choice, counted in buttons. It glides from button to button (2.5 = half way from button 2 to button 3); -1 to 13; -1 = no button is chosen |
| +0x160 + 8 i | address | the record of button i (3.2), i = 0 to 13 |
| +0x1d0 | s32 | **N**, how many buttons are shown (8 in a normal playback) |
| +0x1d4 | float | **A**, how visible the bar is: 0 (hidden, for example behind an open menu) to 1; it glides, too |

### 3.2 Button record (starts at a multiple of 4, not always of 8)

| Offset | Type | Meaning |
|---|---|---|
| +0x08 | u64 | `image` for `u3x_k26_sprite`; not always at a multiple of 8 |
| +0x10 | u32 | `index` for `u3x_k26_sprite` |
| +0x14 | u32 | text id of the caption |

### 3.3 The film state, at image offset 0x17c3ba8

| Offset | Type | Meaning |
|---|---|---|
| +0x0158 | s32 | **T**, the length of the film in seconds; 0 while it is not known |
| +0x03c8 + 0x2a8 k | record | clip k, k = 0 to 9 |
| +0x1dbc | s32 | time stamp of the film's start. Time stamps count 300 per second |
| +0x1e6c | text | the name of the film, ends with a 0 byte; often empty |
| +0x1e8c | s32 | the number k of the clip whose marks are shown; negative: none |

A clip:

| Offset | Type | Meaning |
|---|---|---|
| +0x00 | u8 | how many marks it has |
| +0x04 + 8 j | s16 | code of mark j (its colour, 5.2) |
| +0x08 + 8 j | s32 | time stamp of mark j |

### 3.4 Single values

| Where | Type | Meaning |
|---|---|---|
| image 0x16e716c | float | the speed chosen for the film; 1.0 = normal |
| image 0x17b4b1c | float | the speed the game's clock runs at |
| image 0x17c3571 | u8 | the pause byte |
| image 0x1acab73 | u8 | not 0 while a screenshot is taken |
| `hud_frame` - 0x11f8 | u64 | the draw context of this HUD draw (5.5) |
| `ext_eb()[1]` | bits | switches of the maintainers (5.5) |

### 3.5 Text block (48 words, for `u3x_k26_text`)

| Word at | Type | Meaning |
|---|---|---|
| +0x00, +0x04 | float | x and y of the text's box |
| +0x20, +0x24 | float | scale across and down (always the same number here) |
| +0x28 | u32 | packed colour |
| +0x34 | u32 | flags, a sum: 1 = centred in the box, 2 = at the right end of the box, 4 = only measure, draw nothing. The film's name has 8 as well |
| +0x94 | float | in: width of the box. After measuring: width of the text |

The other words keep their defaults. The game changes the words +0x00, +0x04, +0x94 (only when measuring), +0x98 and
+0x9c of the block it is given; it never reads the last two.

## 4. Words and measures

The HUD is laid out on a canvas that is always 1280 wide and 720 high, whatever the size of the picture on the
screen. x goes to the right, y goes down. All places below are on this canvas.

| Word | Meaning |
|---|---|
| W | width of the button row: N buttons of 64, with gaps of 8 between them, so W = 72 * N - 8 |
| L, R | left and right end of the row; it is centred on the canvas, so L = 640 - W/2 and R = 640 + W/2 |
| B | y of the line the buttons are centred on: 550 when the bar is fully visible, 650 when it is hidden, evenly between: B = 650 - 100 * A |
| now | the second the film is at (2.4) |
| P(t) | place of second t on the time line. The line runs from x = L + 80 (start of the film) to x = R - 80 (its end), evenly. P(t) is never less than L + 81, and it is L + 81 for every t when T is 0. It does not stop at the right end: a second after the end of the film lies beyond R - 80, in the same proportion |
| s(i) | how much button i is chosen: 1 with C exactly on it, falling evenly to 0 one button away, and 0 further off. So s(i) = 1 - |C - i|, but never below 0 |
| cream | the colour r = 1, g = 1, b = 0.8 |

As a formula: P(t) = L + 80 + the greater of 1 and (W - 160) * t / T.

## 5. Rules

### 5.1 When the bar is drawn

Exactly one row holds:

| Situation | Holds when | What appears |
|---|---|---|
| drawn | none of the rows below holds | the whole bar, 5.2 to 5.5 |
| odd N | no screenshot, version and `hud_frame` good, but N is not in 0..14 | nothing |
| refused | no screenshot, but `u3x_k26_callees` gives 0, or `ptr_ok(hud_frame)` is false | nothing |
| screenshot | the screenshot byte is not 0 | nothing |

In the situations "refused" and "screenshot" no game function is called and nothing is read through `hud_frame`.

### 5.2 Rectangles and pictures

Edges in canvas units. All are drawn with `u3x_k26_quad`, except the buttons and the highlight.

| Thing | From x to x | From y to y | Picture | Colour | Opacity |
|---|---|---|---|---|---|
| backdrop | L - 10 to R + 10 | B - 61 to B + 31 | plain | black | 128/255 |
| position mark | P(now) - 12 to P(now) + 12 | B - 53 to B - 29 | 0xeae7862a | cream | 1 |
| clip mark, one per mark | P(t) - 2.5 to P(t) + 2.5 | B - 53 to B - 29 | 0xeae7862a | by its code, below | 1 |
| rail, the whole time line | L to R | B - 51 to B - 31 | plain | cream | 0.2 |
| progress | L + 80 to P(now) | B - 47 to B - 35 | plain | cream | 0.5 |
| button i, 0 <= i < N | L + 72 i to L + 72 i + 64 | B - 16 to B + 16 | image and index of its record, `u3x_k26_sprite` | cream | A * (0.3 + 0.5 * s(i)) |
| highlight | one call of `u3x_k26_cursor` with width W, left L, baseline B, top B - 51 and the opacity A, whatever N and C are | | | | |

0xeae7862a is the id for `u3x_k26_tex`.

**Clip marks.** The clip number k (film state +0x1e8c) decides what is shown:

| k | Clip marks |
|---|---|
| 0 to 9 | the marks of clip k, at most its first 64 |
| anything else | none |

A mark stands at the second t = (its time stamp - the time stamp of the film's start) / 300, with its fraction. The
difference of the two stamps is taken in 32 bits, so it is right across an overflow. Its code gives the colour:

| Code | r, g, b |
|---|---|
| -2 | 0.3, 0.3, 0.3 (grey) |
| -1 | 1, 0, 0 (red: the film is cut here) |
| any other | 1, 1, 1 (white) |

**Buttons.** A button whose record is not usable (`u3x_k29_eok` gives 0) leaves its place empty: no picture and no
caption. The other buttons do not move.

### 5.3 Texts

| Text | What it says | Box from x to x | y | Scale | Flags | Opacity |
|---|---|---|---|---|---|---|
| film name | the name in the film state | 440 to 840 | 150 | 1.0 | 9 | 0.9 |
| speed | "x" and the speed of the game's clock with one digit after the point | P(now) - 50 to P(now) + 50 | B - 73 | 0.5 | 1 | 0.9 |
| time now | now, by `u3x_k26_time` | L + 4 to L + 84 | B - 51 | 0.5 | 0 | 0.9 |
| total time | T, by `u3x_k26_time` | R - 84 to R - 4 | B - 51 | 0.5 | 2 | 0.9 |
| caption of button i | the text of the record's text id | below | B + 26 | 0.7 | 1 | A * s(i) |

All texts are cream.

**Speed.** It is there only when both hold: the speed chosen for the film is not exactly 1.0, and the pause byte is
not 0. The digits are those the game's print function gives for one digit after the point (9.4).

**Captions.** Button i has a caption when s(i) is at least 0.001 (a weaker one could not be seen). While C glides from
one button to the next, both have one. The box is 1 wider than the text. The width of a text is measured with
`u3x_k26_text` and a block with scale 0.7, flags 5 and a box 1000 wide; place and colour do not matter for that. Where
the box is:

| The box | Place |
|---|---|
| centred on the button, on x = L + 72 i + 32, it stays between L and R | there |
| centred there it would reach out over L, but it is not wider than the row | from L to the right |
| centred there it would reach out over R, but it is not wider than the row | it ends at R |
| it is wider than the row | it ends at R and reaches out over L |

### 5.4 What lies on top

What is drawn later lies on top, in both ways of 5.5. Only things that can meet on the screen, and would look different
the other way round, have an order:

| On top | Below it | Why |
|---|---|---|
| speed | time now, total time, clip marks, position mark, progress, rail, backdrop | the numbers stay readable when a mark passes. Where two texts meet, the letters of the upper one cover the other |
| total time | time now, clip marks, position mark, progress, rail, highlight, backdrop | the same; the boxes of the two times meet when N is below 3 |
| time now | clip marks, position mark, progress, rail, highlight, backdrop | the same |
| clip mark | position mark, progress, rail, highlight, backdrop; clip marks with a lower number | the marks stay visible at the place the film is at; of marks at one place the one with the highest number shows |
| position mark | progress, rail, highlight, backdrop | it covers the end of the progress |
| progress | backdrop | it would be darkened |
| rail | highlight, backdrop | the highlight reaches a little over the lower edge of the rail and must not shine over it |
| caption | highlight, backdrop; captions of buttons with a lower number | the highlight reaches down to the captions. While C glides, two captions can meet; the letters of the upper one cover the other |
| button | highlight, backdrop | the highlight shines from behind |
| highlight | backdrop | it would be darkened |

Every other order is free: progress against rail (both plain and of the same colour, so there is no difference), and
everything that never meets: the buttons among each other, buttons and captions against the time line and its numbers,
the film's name against all the rest.

### 5.5 Two ways of drawing

Two bits of `ext_eb()[1]` choose the `context` for all `u3x_k26_quad` calls and which backdrop is drawn. In normal play
both are clear.

| Bit 0x40000 | Bit 0x20 | `context` | Backdrop |
|---|---|---|---|
| clear | any | 0: drawn with the rest of the HUD, in the order of the calls | the rectangle of 5.2 |
| set | set | the value at `hud_frame` - 0x11f8 | the rectangle of 5.2 |
| set | clear | the value at `hud_frame` - 0x11f8 | the game's own panel, at the same place |

The game's own panel takes two calls. 0x640ac0 prepares one of a given size:

| Slot | Value |
|---|---|
| i[0] | address of the answer: 0x200 bytes, all 0 before the call |
| i[1] | address of 12 words that say what it is: word 0 = 24, words 7 and 9 = 0xffffffff, word 10 = 1.0, the others 0 |
| i[3] | address of two floats: width and height of the backdrop |
| i[4] | address of four words 0 |
| i[5] | 0xffffffff |
| x[0] | 0x3f800000 (a float 1.0 in the low 32 bits) |
| al | 0 |

0x63d6f0 draws the prepared one:

| Slot | Value |
|---|---|
| i[0] | image offset 0x17bd090 |
| i[1] | the draw context |
| i[2] | address of 10 words with its look: words 0 and 7 = 1.0, word 4 = the opacity 128/255, the others 0 |
| i[3] | address of the answer of 0x640ac0 |
| i[4] | address of four floats: left, top, width and height of the backdrop |
| i[5] | 1 |
| s[0], s[1] | 1, 0xffffffff |
| al | 0 |

### 5.6 The diagnostic words at return

`eb` is `ext_eb()`. "Higher by" compares with the value at the call (the words wrap at 32 bits). A word that is not
named, or whose condition does not hold, keeps its value.

| Word | Situation (5.1) | Value at return |
|---|---|---|
| eb[46] | drawn | higher by 1 when the backdrop is the rectangle |
| eb[47], eb[63] | drawn | left edge and upper edge of the backdrop, as float patterns |
| eb[220] | every one | higher by 1 |
| eb[221] | drawn | higher by the number of unusable records among the buttons 0 to N - 1 |
| eb[221] | odd N, refused | higher by 1 |
| eb[222] | drawn, odd N | N |
| eb[223] | drawn | now |
| eb[224] | drawn | T |
| eb[225] | drawn | higher by the number of captions |
| eb[226] | drawn | higher by the number of clip marks drawn |
| eb[227] | drawn | higher by 1 when k is above 9; higher by 1 when the clip has more than 64 marks |
| eb[228] | drawn | higher by 1 when the speed is shown |
| eb[229] | screenshot | higher by 1 |
| eb[243] | drawn | higher by 1 when a panel was prepared (0x640ac0) |
| eb[244], eb[245], eb[246] | drawn | when a panel was prepared: the words at +0x00, +0x3c and +0x40 of the answer |
| `u3h_i03_d()`[0] | drawn, odd N | higher by 1 when bit 0x40000 of eb[1] is clear |

## 6. What is free

- How often and when the functions that only look something up, compute or measure are called: `u3x_k26_callees`,
  `_col`, `_f2d`, `_str`, `_tex`, `_time`, `_tp`, `u3x_k29_eok`, the game's 0x6a2700 and 0x139cab0, measuring texts. Only
  the last sentence of 5.1 binds them.
- One text block for all texts or a block for each; which of its words are set again, as long as each text is drawn
  with the complete values of 5.3 (the game changes some words, 3.5).
- The order in which the diagnostic words are written, and whether a word goes up in one step or in several.
- An empty text may be drawn or left out; it shows nothing.
- With the plain backdrop, preparing a panel all the same (and noting it in eb[243] to eb[246]) is right, too; it has no
  effect on the picture. It is simpler to leave it out.
- The way all places are computed, and the rounding on that way, within section 7.

## 7. Exactness

| What | How exact |
|---|---|
| edges of rectangles; x, y and width of text boxes; the values for the highlight; eb[47] and eb[63] | 0.01; for values above 1000 one part in 100,000 |
| scales of texts, whole numbers, flags, ids, contexts, words of a text, numbers of things | exact |
| colours and opacities given as floats | 0.001 |
| bytes of a packed text colour | plus or minus 1 |
| "at least 0.001" for s(i) | not judged when s(i) is within 0.00001 of 0.001 |
| "not exactly 1.0" for the speed | exact: 0.99 and 1.01 are not 1.0 |

What the game never delivers does not matter, as long as the function comes back and touches nothing it should not:
values that are not finite, A outside 0..1, C outside -1..13, a second or a length below 0 or of 8,388,608 and more.

## 8. Edge cases

| Case | Result |
|---|---|
| T = 0 | progress is 1 wide; position mark, clip marks and speed are centred on L + 81; total time "0:00" |
| now = 0, or so early that the progress would be narrower than 1 | the same place, L + 81 |
| now after T | the position mark is right of R - 80, in proportion (9.3) |
| N = 1 or 2 | the time line would end before it starts: P(t) is L + 81 for every t from 0 on |
| N = 0 | no buttons and no captions; everything else by the same rules (W = -8, L = 644, R = 636) |
| C = -1 | no caption, every button at 0.3 * A; the highlight call is made all the same |
| C = 2.5 | buttons 2 and 3 both half chosen, both with a caption |
| A = 0 | everything is still drawn, 100 lower; buttons and captions have the opacity 0, the time line keeps its own |
| k = -1 | no clip marks, eb[226] and eb[227] unchanged |
| k = 10 | no clip marks, eb[227] higher by 1 |
| a clip with 64 marks | all 64, eb[227] unchanged |
| a clip with 65 to 255 marks | the first 64, eb[226] higher by 64, eb[227] higher by 1 |
| a clip with 0 marks | none, eb[226] and eb[227] unchanged |
| a mark before the film's start | t is negative; with N of 3 and more the mark is centred on L + 81 |
| start stamp 0x7ffffff0, mark stamp 0x8000afb8 (a negative s32) | 45000 stamps apart: t = 150 |
| record of button 3 unusable, N = 8, C = 3 | 7 buttons, no caption, eb[221] higher by 1, eb[225] unchanged |
| screenshot byte 1 and N = 99 | "screenshot": only eb[220] and eb[229] change |
| `hud_frame` = 0, or not a multiple of 8 | "refused", in both ways of 5.5 |

## 9. Examples

The width of a caption is the width that measuring gives.

### 9.1 The row

| N | W | L | R |
|---|---|---|---|
| 0 | -8 | 644 | 636 |
| 1 | 64 | 608 | 672 |
| 2 | 136 | 572 | 708 |
| 3 | 208 | 536 | 744 |
| 8 | 568 | 356 | 924 |
| 13 | 928 | 176 | 1104 |
| 14 | 1000 | 140 | 1140 |

| A | B |
|---|---|
| 1 | 550 |
| 0.75 | 575 |
| 0.5 | 600 |
| 0 | 650 |

### 9.2 One whole draw

N = 8, A = 1, C = 2, T = 600, now = 150, start stamp 1000, k = 0 with the marks (-1, 46000), (5, 91000), (-2, 136000)
as (code, time stamp), name "Film", speed chosen 1.0, both switches clear. All captions 70 wide.

| Thing | x to x | y to y | Colour and opacity |
|---|---|---|---|
| backdrop | 346 to 934 | 489 to 581 | black 0.502 |
| rail | 356 to 924 | 499 to 519 | cream 0.2 |
| progress | 436 to 538 | 503 to 515 | cream 0.5 |
| position mark | 526 to 550 | 497 to 521 | cream 1 |
| clip mark 0 (150 s) | 535.5 to 540.5 | 497 to 521 | red 1 |
| clip mark 1 (300 s) | 637.5 to 642.5 | 497 to 521 | white 1 |
| clip mark 2 (450 s) | 739.5 to 744.5 | 497 to 521 | grey 1 |
| button 0 | 356 to 420 | 534 to 566 | cream 0.3 |
| button 1 | 428 to 492 | 534 to 566 | cream 0.3 |
| button 2 | 500 to 564 | 534 to 566 | cream 0.8 |
| button 7 | 860 to 924 | 534 to 566 | cream 0.3 |

| Text | x | y | Box width | Scale | Flags | Packed colour |
|---|---|---|---|---|---|---|
| "Film" | 440 | 150 | 400 | 1.0 | 9 | 0xe5ccffff |
| "2:30" | 360 | 499 | 80 | 0.5 | 0 | 0xe5ccffff |
| "10:00" | 840 | 499 | 80 | 0.5 | 2 | 0xe5ccffff |
| caption of button 2 | 496.5 | 576 | 71 | 0.7 | 1 | 0xffccffff |

Highlight: width 568, left 356, baseline 550, top 499, opacity 1. No speed.
Diagnostic words: eb[46] +1, eb[47] = 346.0, eb[63] = 489.0, eb[220] +1, eb[222] = 8, eb[223] = 150, eb[224] = 600,
eb[225] +1, eb[226] +3, `u3h_i03_d()`[0] +1.

The same with A = 0.5, C = 2.25, k = -1, speed chosen 2.0, clock speed 2.0 and pause byte 1. What differs:

| Thing | Value |
|---|---|
| B | 600, so every y of the bar is 50 more; the film's name stays at 150 |
| buttons 0, 1, 4, 5, 6, 7 | opacity 0.15 |
| button 2, button 3 | opacity 0.3375, 0.2125 |
| caption of button 2 | x 496.5, y 626, width 71, packed colour 0x5fccffff |
| caption of button 3 | x 568.5, y 626, width 71, packed colour 0x1fccffff |
| speed "x2.0" | x 488, y 527, width 100, scale 0.5, flags 1, packed colour 0xe5ccffff |
| highlight | baseline 600, top 549, opacity 0.5 |
| diagnostic words | eb[63] = 539.0, eb[225] +2, eb[226] unchanged, eb[228] +1 |

### 9.3 Places on the time line (A = 1)

| N | T | now | Progress from x to x | Position mark from x | Time now | Total time |
|---|---|---|---|---|---|---|
| 8 | 600 | 0 | 436 to 437 | 425 | 0:00 | 10:00 |
| 8 | 600 | 1 | 436 to 437 | 425 | 0:01 | 10:00 |
| 8 | 600 | 2 | 436 to 437.36 | 425.36 | 0:02 | 10:00 |
| 8 | 600 | 300 | 436 to 640 | 628 | 5:00 | 10:00 |
| 8 | 600 | 600 | 436 to 844 | 832 | 10:00 | 10:00 |
| 8 | 600 | 700 | 436 to 912 | 900 | 11:40 | 10:00 |
| 8 | 0 | 20 | 436 to 437 | 425 | 0:20 | 0:00 |
| 8 | 7 | 3 | 436 to 610.857 | 598.857 | 0:03 | 0:07 |
| 8 | 5400 | 3700 | 436 to 715.556 | 703.556 | 1:01:40 | 1:30:00 |
| 3 | 600 | 300 | 616 to 640 | 628 | 5:00 | 10:00 |
| 2 | 600 | 300 | 652 to 653 | 641 | 5:00 | 10:00 |
| 14 | 600 | 300 | 220 to 640 | 628 | 5:00 | 10:00 |

### 9.4 The speed

| Speed chosen | Pause byte | Clock speed | Speed text |
|---|---|---|---|
| 1.0 | 1 | 2.0 | none |
| 2.0 | 0 | 2.0 | none |
| 2.0 | 1 | 2.0 | "x2.0" |
| 0.5 | 1 | 0.5 | "x0.5" |
| 0.99 | 255 | 0 | "x0.0" |
| 4.0 | 1 | 0.3 | "x0.3" |
| 4.0 | 1 | 1.96 | "x2.0" |
| 16.0 | 1 | 16.0 | "x16.0" |

### 9.5 Captions (A = 1, y 576, box width = width + 1)

| N | C | Caption of button | Width | Box from x to x | Highest byte of the colour |
|---|---|---|---|---|---|
| 8 | 0 | 0 | 70 | 356 to 427 | 255 |
| 8 | 0 | 0 | 200 | 356 to 557 | 255 |
| 8 | 1 | 1 | 300 | 356 to 657 | 255 |
| 8 | 2 | 2 | 70 | 496.5 to 567.5 | 255 |
| 8 | 7 | 7 | 200 | 723 to 924 | 255 |
| 8 | -0.25 | 0 | 70 | 356 to 427 | 191 |
| 8 | 3.998 | 3 and 4 | 70 | 568.5 to 639.5 and 640.5 to 711.5 | 0 and 254 |
| 8 | 3.9995 | 4 | 70 | 640.5 to 711.5 | 254 |
| 8 | -1 | none | 70 | | |
| 1 | 0 | 0 | 40 | 619.5 to 660.5 | 255 |
| 1 | 0 | 0 | 100 | 571 to 672 | 255 |
| 2 | 0 | 0 | 100 | 572 to 673 | 255 |
| 2 | 1 | 1 | 135 | 572 to 708 | 255 |
| 2 | 0 | 0 | 136 | 571 to 708 | 255 |
| 2 | 1 | 1 | 200 | 507 to 708 | 255 |

### 9.6 Situations and switches

N = 8, C = 2, A = 1, T = 600, now = 150, k = -1, speed chosen 1.0, unless the row says something else.

| Input | Drawn | Words that change |
|---|---|---|
| both bits clear | plain backdrop, `context` 0 | eb[46] +1, eb[47] = 346.0, eb[63] = 489.0, eb[220] +1, eb[222] = 8, eb[223] = 150, eb[224] = 600, eb[225] +1, `u3h_i03_d()`[0] +1 |
| bit 0x20 | the same | the same |
| both bits | plain backdrop, the frame's context | as in the first row, but `u3h_i03_d()`[0] unchanged |
| bit 0x40000 | the game's panel, left 346, top 489, width 588, height 92; all quads with the frame's context | as in the first row, but eb[46] and `u3h_i03_d()`[0] unchanged; eb[243] +1, eb[244] to eb[246] from the answer |
| records of buttons 0 and 2 unusable | 6 buttons, no caption | as in the first row, but eb[221] +2 and eb[225] unchanged |
| k = 3, a clip with 65 marks | 64 clip marks | as in the first row, and eb[226] +64, eb[227] +1 |
| k = 10 | no clip marks | as in the first row, and eb[227] +1 |
| N = 15 | nothing | eb[220] +1, eb[221] +1, eb[222] = 15, `u3h_i03_d()`[0] +1 |
| N = -1, bit 0x40000 | nothing | eb[220] +1, eb[221] +1, eb[222] = 0xffffffff |
| `u3x_k26_callees` gives 0 | nothing | eb[220] +1, eb[221] +1 |
| `hud_frame` = 0 | nothing | eb[220] +1, eb[221] +1 |
| screenshot byte 1, also with a bad `hud_frame` | nothing | eb[220] +1, eb[229] +1 |

## Details

- **eb[244] to eb[246] (5.6)**: the words are those the answer holds after 0x640ac0. What 0x63d6f0 does with the same block
  afterwards does not show in them.
- **eb[225] (5.6)**: a caption whose text is empty counts like any other. C = 2 and the caption of button 2 is empty: eb[225] is
  higher by 1. C = 2.5, the caption of button 2 is empty and the one of button 3 is not: higher by 2.
- **Size for the speed text (2.4)**: a buffer of 64 bytes, and 64 as its size. The longest text a finite speed gives has 43
  letters, 44 bytes with the 0 at its end, so nothing is cut off.
