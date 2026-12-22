// film-bar: the bar under a running film (picture buttons, time line, times, speed, name of the film).
// Section numbers: spec/G04_film_bar.md. One entry point, u3x_k26_draw, draws the whole bar once per HUD draw.

#ifndef R2_HAVE_FILMBARLAYOUT
#define R2_HAVE_FILMBARLAYOUT 1
struct FilmBarLayout { uint32_t width, left, baseline, top; };   // four float patterns
#endif

extern "C" {
int u3x_k26_callees(uintptr_t base);
uint32_t u3x_k26_col(const uint32_t colour[4]);
void u3x_k26_cursor(uintptr_t base, const uint8_t *fields, const FilmBarLayout *layout, uint32_t opacity);
uint64_t u3x_k26_f2d(uint32_t value);
void u3x_k26_quad(uintptr_t base, uint64_t context, uint64_t texture, uint32_t left, uint32_t top, uint32_t right,
                  uint32_t bottom, const uint32_t colour[4]);
void u3x_k26_sprite(uintptr_t base, uint64_t image, uint32_t index, const uint32_t colour[4], uint32_t x, uint32_t y,
                    uint32_t w, uint32_t h, uint32_t centred, uint32_t hud_flag);
const char *u3x_k26_str(uintptr_t base, uint32_t id);
uint64_t u3x_k26_tex(uintptr_t base, uint32_t id);
void u3x_k26_text(uintptr_t base, uint32_t *block, const char *text);
void u3x_k26_time(uintptr_t base, char *buffer, int32_t seconds);
void u3x_k26_tp(uint32_t *block);
int u3x_k29_eok(const void *record);
volatile uint32_t *u3h_i03_d(void);
}

namespace {
namespace film_strip {

#define FILM_STRIP_INLINE [[gnu::always_inline]] inline

// ---- numbers: a float kept as its bit pattern, so that no float register is needed

struct Num { uint32_t bits; };

consteval Num num(double value) { return {__builtin_bit_cast(uint32_t, static_cast<float>(value))}; }
FILM_STRIP_INLINE Num whole(int32_t value) { return {f_from_int(value)}; }

FILM_STRIP_INLINE Num operator+(Num a, Num b) { return {f_add(a.bits, b.bits)}; }
FILM_STRIP_INLINE Num operator-(Num a, Num b) { return {f_sub(a.bits, b.bits)}; }
FILM_STRIP_INLINE Num operator*(Num a, Num b) { return {f_mul(a.bits, b.bits)}; }
FILM_STRIP_INLINE Num operator/(Num a, Num b) { return {f_div(a.bits, b.bits)}; }
FILM_STRIP_INLINE bool operator<(Num a, Num b) { return f_less(a.bits, b.bits); }
FILM_STRIP_INLINE Num larger(Num a, Num b) { return a < b ? b : a; }
FILM_STRIP_INLINE Num smaller(Num a, Num b) { return b < a ? b : a; }

struct alignas(16) Tint { uint32_t rgba[4]; };

// Word by word: a list of constants would become a table in a data section of its own.
FILM_STRIP_INLINE Tint tint(Num red, Num green, Num blue, Num opacity) {
    Tint made;
    made.rgba[0] = red.bits;
    made.rgba[1] = green.bits;
    made.rgba[2] = blue.bits;
    made.rgba[3] = opacity.bits;
    return made;
}
FILM_STRIP_INLINE Tint cream(Num opacity) { return tint(num(1), num(1), num(0.8), opacity); }

// ---- the game: where its things are, and one way to call its functions

namespace image {   // offsets in the game image
constexpr uintptr_t print = 0x139cab0, film_second = 0x6a2700, panel_prepare = 0x640ac0, panel_show = 0x63d6f0;
constexpr uintptr_t panel_owner = 0x17bd090, film = 0x17c3ba8;
constexpr uintptr_t chosen_speed = 0x16e716c, clock_speed = 0x17b4b1c, pause = 0x17c3571, screenshot = 0x1acab73;
}  // namespace image

FILM_STRIP_INLINE uint64_t slot(uint64_t value) { return value; }
FILM_STRIP_INLINE uint64_t slot(const void *address) { return reinterpret_cast<uintptr_t>(address); }

// A call of a game function: the integer arguments in their order, then what else it needs; the rest stays 0.
class Ask {
public:
    template <typename... Values> FILM_STRIP_INLINE explicit Ask(uintptr_t function, Values... values) {
        uint64_t *word = reinterpret_cast<uint64_t *>(&call_);
        for (unsigned k = 0; k < sizeof call_ / sizeof *word; ++k) word[k] = 0;
        call_.fn = function;
        unsigned next = 0;
        ((call_.i[next++] = slot(values)), ...);
    }
    FILM_STRIP_INLINE Ask &real(uint64_t bits, uint64_t registers) {
        call_.x[0] = bits;
        call_.al = registers;
        return *this;
    }
    FILM_STRIP_INLINE Ask &stack(uint64_t first, uint64_t second) {
        call_.s[0] = first;
        call_.s[1] = second;
        return *this;
    }
    FILM_STRIP_INLINE uint64_t send() { return u3x_k26_call(&call_); }

private:
    GameCall call_;
};

// ---- places

// The row of buttons as it is in this draw: the measures of the canvas, and what the choice does to each button.
class Row {
public:
    static constexpr int32_t most = 14, step = 72, button = 64;

    FILM_STRIP_INLINE Row(const uint8_t *fields, int32_t count)
        : fields_(fields), choice_{rd<uint32_t>(fields, 0x004)}, count(count), width(step * count - (step - button)),
          left(640 - width / 2), right(640 + width / 2),   // the width is always even
          visible{rd<uint32_t>(fields, 0x1d4)}, middle(num(650) - num(100) * visible) {}

    FILM_STRIP_INLINE Num x(int32_t from_left) const { return whole(left + from_left); }
    FILM_STRIP_INLINE Num y(Num from_middle) const { return middle + from_middle; }

    // The record of button i, or null when it cannot be used.
    FILM_STRIP_INLINE const uint8_t *record(int32_t i) const {
        const uint8_t *found = rd<const uint8_t *>(fields_, 0x160 + 8 * static_cast<uintptr_t>(i));
        return u3x_k29_eok(found) ? found : nullptr;
    }
    // How much button i is chosen: 1 with the choice on it, 0 from one button away.
    FILM_STRIP_INLINE Num chosen(int32_t i) const {
        const Num distance = {(choice_ - whole(i)).bits & 0x7fffffffu};
        return larger(num(0), num(1) - distance);
    }

private:
    const uint8_t *fields_;
    Num choice_;

public:
    int32_t count, width, left, right;   // N, W, L, R
    Num visible, middle;                 // A, B
};

// The time line starts 80 right of the row's left end and ends 80 left of its right end.
struct TimeLine {
    Num begin;
    int32_t extent, total;

    FILM_STRIP_INLINE Num place(Num second) const {
        if (total <= 0) return begin + num(1);
        return begin + larger(num(1), whole(extent) * second / whole(total));
    }
};

// ---- rectangles

// Where they go, and the line their upper and lower edges are counted from.
struct Sheet {
    uintptr_t base;
    uint64_t context;
    Num middle;

    U3X_FN void fill(uint64_t picture, Num from, Num to, Num upper, Num lower, const Tint &with) const {
        u3x_k26_quad(base, context, picture, from.bits, (middle + upper).bits, to.bits, (middle + lower).bits, with.rgba);
    }
    // The picture of a mark, centred on a place of the time line.
    FILM_STRIP_INLINE void mark(uint64_t picture, Num place, Num reach, const Tint &with) const {
        fill(picture, place - reach, place + reach, num(-53), num(-29), with);
    }
};

// How a text sits in its box, and what else the game may do with it; the values add up.
namespace text_flag {
constexpr uint32_t middle = 1, right_end = 2, measure = 4, film_name = 8;
}

// The one pen that writes all texts of a draw. It keeps a single block of words for the game: the defaults go in once,
// size and ink stay until they are changed, but the place is used up by every text (the game changes it).
class Pen {
public:
    FILM_STRIP_INLINE explicit Pen(uintptr_t game) : base(game) { u3x_k26_tp(words()); }

    FILM_STRIP_INLINE Pen &size(Num scale) {
        block_.across = block_.down = scale.bits;
        return *this;
    }
    FILM_STRIP_INLINE Pen &ink(Num opacity) {
        const Tint colour = cream(opacity);
        block_.colour = u3x_k26_col(colour.rgba);
        return *this;
    }
    FILM_STRIP_INLINE Pen &at(Num x, Num y, Num width) {
        block_.x = x.bits;
        block_.y = y.bits;
        block_.width = width.bits;
        return *this;
    }
    FILM_STRIP_INLINE void write(const char *text, uint32_t flags) {
        block_.flags = flags;
        u3x_k26_text(base, words(), text);
    }
    // How wide a text gets in the size that is set. Nothing appears.
    FILM_STRIP_INLINE Num measure(const char *text) {
        at(num(0), num(0), num(1000)).write(text, text_flag::middle | text_flag::measure);
        return {rd<uint32_t>(words(), __builtin_offsetof(Block, width))};
    }

    const uintptr_t base;

private:
    struct alignas(16) Block {   // 48 words; the unnamed ones are the game's defaults
        uint32_t x, y, rest_08[6], across, down, colour, rest_2c[2], flags, rest_38[23], width, rest_98[10];
    };
    static_assert(sizeof(Block) == 48 * 4 && __builtin_offsetof(Block, across) == 0x20 &&
                  __builtin_offsetof(Block, colour) == 0x28 && __builtin_offsetof(Block, flags) == 0x34 &&
                  __builtin_offsetof(Block, width) == 0x94);

    FILM_STRIP_INLINE uint32_t *words() { return reinterpret_cast<uint32_t *>(&block_); }

    Block block_;
};

// ---- the backdrop

// The maintainers' switches in eb[1] that matter here.
namespace maintainer_switch {
constexpr uint32_t frame_context = 1u << 18, always_rectangle = 1u << 5;
}

// The game's own panel in place of the rectangle. Everything the game wants an address of lies in one zeroed stack
// area, so only what is not 0 has to be named. `heard` receives three words of the game's answer.
U3X_FN void game_panel(const Sheet &sheet, Num left, Num top, Num width, Num height, uint32_t *heard) {
    struct Papers {
        alignas(16) uint32_t request[12];
        alignas(16) uint32_t extent[2];
        alignas(16) uint32_t zeros[4];
        alignas(16) uint32_t answer[0x200 / 4];
        alignas(16) uint32_t look[10];
        alignas(16) uint32_t area[4];
    } papers;
    uint64_t *const all = reinterpret_cast<uint64_t *>(&papers);
    for (unsigned k = 0; k != sizeof papers / sizeof *all; ++k) all[k] = 0;

    constexpr uint32_t unset = 0xffffffffu;
    papers.request[0] = 24;
    papers.request[7] = unset;
    papers.request[9] = unset;
    papers.request[10] = F_ONE;
    papers.extent[0] = width.bits;
    papers.extent[1] = height.bits;
    Ask(sheet.base + image::panel_prepare, papers.answer, papers.request, 0, papers.extent, papers.zeros, unset)
        .real(F_ONE, 0)
        .send();

    // Now, because the block belongs to the game again in the second call.
    heard[0] = papers.answer[0x00 / 4];
    heard[1] = papers.answer[0x3c / 4];
    heard[2] = papers.answer[0x40 / 4];

    papers.look[0] = F_ONE;
    papers.look[4] = num(128.0 / 255.0).bits;
    papers.look[7] = F_ONE;
    papers.area[0] = left.bits;
    papers.area[1] = top.bits;
    papers.area[2] = width.bits;
    papers.area[3] = height.bits;
    Ask(sheet.base + image::panel_show, sheet.base + image::panel_owner, sheet.context, papers.look, papers.answer,
        papers.area, 1)
        .stack(1, unset)
        .send();
}

// What lies behind the whole bar, 10 wider than the row on both sides: one choice, and the words that tell of it.
U3X_FN void lay_backdrop(const Sheet &sheet, const Row &row, uint32_t *words) {
    constexpr int32_t margin = 10, above = 61, below = 31;
    const Num left = row.x(-margin), upper = num(-above);
    words[47] = left.bits;
    words[63] = row.y(upper).bits;

    const uint32_t switches = words[1];
    const bool rectangle = !(switches & maintainer_switch::frame_context) || (switches & maintainer_switch::always_rectangle);
    if (rectangle) {
        sheet.fill(0, left, row.x(row.width + margin), upper, num(below), tint(num(0), num(0), num(0), num(128.0 / 255.0)));
        words[46] += 1;
    } else {
        game_panel(sheet, left, row.y(upper), whole(row.width + 2 * margin), num(above + below), words + 244);
        words[243] += 1;
    }
}

// ---- the steps; those that can show several things return how many they showed

U3X_FN void light_choice(uintptr_t base, const uint8_t *fields, const Row &row) {
    alignas(16) FilmBarLayout layout;
    layout.width = whole(row.width).bits;
    layout.left = row.x(0).bits;
    layout.baseline = row.middle.bits;
    layout.top = row.y(num(-51)).bits;
    u3x_k26_cursor(base, fields, &layout, row.visible.bits);
}

// The marks of the clip that is shown, each over the ones before it. `odd` rises for a clip that cannot be right.
U3X_FN uint32_t stamp_clip(const Sheet &sheet, const TimeLine &line, const uint8_t *film, uint64_t picture,
                           uint32_t &odd) {
    const int32_t shown = rd<int32_t>(film, 0x1e8c);
    if (shown > 9) odd += 1;
    if (shown < 0 || shown > 9) return 0;

    const uint8_t *clip = film + 0x3c8 + 0x2a8 * static_cast<uintptr_t>(shown);
    uint32_t marks = clip[0];
    if (marks > 64) {
        marks = 64;
        odd += 1;
    }
    const uint32_t start = rd<uint32_t>(film, 0x1dbc);
    for (uint32_t j = 0; j < marks; ++j) {
        const uint8_t *mark = clip + 4 + 8 * j;
        const int32_t stamps = static_cast<int32_t>(rd<uint32_t>(mark, 4) - start);   // right across an overflow
        Tint with = tint(num(1), num(1), num(1), num(1));
        const int32_t code = rd<int16_t>(mark, 0);
        if (code == -1) with = tint(num(1), num(0), num(0), num(1));
        if (code == -2) with = tint(num(0.3), num(0.3), num(0.3), num(1));
        sheet.mark(picture, line.place(whole(stamps) / num(300)), num(2.5), with);   // 300 stamps are a second
    }
    return marks;
}

// Returns the number of buttons that stay empty because their record is not usable.
U3X_FN uint32_t show_pictures(uintptr_t base, const Row &row) {
    uint32_t empty = 0;
    const Num top = row.y(num(-16));
    for (int32_t i = 0; i < row.count; ++i) {
        if (const uint8_t *record = row.record(i)) {
            const uint64_t low = rd<uint32_t>(record, 0x08), high = rd<uint32_t>(record, 0x0c);   // may lie at 4 mod 8
            const Tint with = cream(row.visible * (num(0.3) + num(0.5) * row.chosen(i)));
            u3x_k26_sprite(base, high << 32 | low, rd<uint32_t>(record, 0x10), with.rgba, row.x(Row::step * i).bits,
                           top.bits, num(Row::button).bits, num(32).bits, 0, 0);
        } else {
            ++empty;
        }
    }
    return empty;
}

// The captions of the buttons, each over the ones before it. Returns how many there are.
U3X_FN uint32_t name_choice(Pen &pen, const Row &row) {
    const Num row_start = row.x(0), row_end = row.x(row.width), y = row.y(num(26));
    uint32_t captions = 0;
    pen.size(num(0.7));
    for (int32_t i = 0; i < row.count; ++i) {
        const Num strength = row.chosen(i);
        if (strength < num(0.001)) continue;   // nobody could see it
        const uint8_t *record = row.record(i);
        if (!record) continue;
        const char *caption = u3x_k26_str(pen.base, rd<uint32_t>(record, 0x14));
        const Num width = pen.measure(caption) + num(1);
        const Num centred = row.x(Row::step * i + Row::button / 2) - width / num(2);
        // Inside the row; when there is no room for that, its right end is the one that stays inside.
        const Num x = smaller(larger(centred, row_start), row_end - width);
        pen.ink(row.visible * strength).at(x, y, width).write(caption, text_flag::middle);
        ++captions;
    }
    return captions;
}

// The numbers of the time line: now at its left end, the length of the film at its right end, and over the place the
// film is at its speed, when it is not the normal one. Later ones cover earlier ones. Returns whether the speed is there.
U3X_FN bool write_numbers(Pen &pen, const Row &row, int32_t now, int32_t total, Num here) {
    U3X_RO static const char speed_format[] = {'x', '%', '.', '1', 'f', '\0'};
    alignas(16) char number[64];
    const Num y = row.y(num(-51));
    pen.size(num(0.5)).ink(num(0.9));

    u3x_k26_time(pen.base, number, now);
    pen.at(row.x(4), y, num(80)).write(number, 0);
    u3x_k26_time(pen.base, number, total);
    pen.at(row.x(row.width - 84), y, num(80)).write(number, text_flag::right_end);

    if (at<uint32_t>(pen.base + image::chosen_speed) == F_ONE) return false;
    if (at<uint8_t>(pen.base + image::pause) == 0) return false;
    Ask(pen.base + image::print, number, sizeof number, speed_format)
        .real(u3x_k26_f2d(at<uint32_t>(pen.base + image::clock_speed)), 1)
        .send();
    pen.at(here - num(50), row.y(num(-73)), num(100)).write(number, text_flag::middle);
    return true;
}

U3X_FN void write_film_name(Pen &pen, const uint8_t *film) {
    pen.size(num(1)).ink(num(0.9)).at(num(440), num(150), num(400));
    pen.write(reinterpret_cast<const char *>(film + 0x1e6c), text_flag::middle | text_flag::film_name);
}

// ---- one draw

enum class Situation { drawn, odd_count, refused, screenshot };

FILM_STRIP_INLINE Situation situation(uintptr_t base, int32_t count, const uint8_t *hud_frame) {
    if (at<uint8_t>(base + image::screenshot) != 0) return Situation::screenshot;
    if (!u3x_k26_callees(base) || !ptr_ok(hud_frame)) return Situation::refused;
    return count < 0 || count > Row::most ? Situation::odd_count : Situation::drawn;
}

// The diagnostic words that depend on the situation alone.
FILM_STRIP_INLINE void note(Situation found, int32_t count, uint32_t *words) {
    words[220] += 1;
    if (found == Situation::screenshot) words[229] += 1;
    if (found == Situation::refused || found == Situation::odd_count) words[221] += 1;
    if (found == Situation::drawn || found == Situation::odd_count) {
        words[222] = static_cast<uint32_t>(count);
        volatile uint32_t *more = u3h_i03_d();
        if (!(words[1] & maintainer_switch::frame_context)) more[0] = more[0] + 1;
    }
}

// Everything, from the lowest layer to the highest.
U3X_FN void show(uintptr_t base, const uint8_t *fields, const uint8_t *hud_frame, int32_t count, uint32_t *words) {
    const uint8_t *film = reinterpret_cast<const uint8_t *>(base + image::film);
    const Row row(fields, count);
    const int32_t total = rd<int32_t>(film, 0x158);
    const int32_t now = static_cast<int32_t>(Ask(base + image::film_second, film).send());
    const TimeLine line = {row.x(80), row.width - 160, total};
    const Num here = line.place(whole(now));
    words[223] = static_cast<uint32_t>(now);
    words[224] = static_cast<uint32_t>(total);

    const bool direct = (words[1] & maintainer_switch::frame_context) != 0;
    const Sheet sheet = {base, direct ? rd<uint64_t>(hud_frame - 0x11f8, 0) : 0, row.middle};
    lay_backdrop(sheet, row, words);
    light_choice(base, fields, row);

    const uint64_t picture = u3x_k26_tex(base, 0xeae7862au);
    sheet.fill(0, row.x(0), row.x(row.width), num(-51), num(-31), cream(num(0.2)));   // the rail
    sheet.fill(0, line.begin, here, num(-47), num(-35), cream(num(0.5)));             // the progress
    sheet.mark(picture, here, num(12), cream(num(1)));
    words[226] += stamp_clip(sheet, line, film, picture, words[227]);

    words[221] += show_pictures(base, row);
    Pen pen(base);
    words[225] += name_choice(pen, row);
    words[228] += write_numbers(pen, row, now, total, here);
    write_film_name(pen, film);
}

#undef FILM_STRIP_INLINE

}  // namespace film_strip
}  // namespace

extern "C" U3X_FN int u3x_k26_draw(uintptr_t base, uint8_t *fields, uint8_t *hud_frame) {
    const int32_t count = rd<int32_t>(fields, 0x1d0);
    const film_strip::Situation found = film_strip::situation(base, count, hud_frame);
    uint32_t *words = ext_eb();
    film_strip::note(found, count, words);
    if (found == film_strip::Situation::drawn) film_strip::show(base, fields, hud_frame, count, words);
    return 0;
}
