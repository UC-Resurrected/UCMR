// round-board: the board between rounds, and the fade of the film HUD.
//   u3x_r19_tick     which boards of a screen are open, and how far they have faded in or out
//   u3x_r19_draw     draws the visible board over the running game
//   u3x_rp_hud_fade  hands the wanted fade of the HUD to the game (scope view in film playback)
// Appended to the helper's C++ part: the tools of CONVENTIONS.h are in scope. Floats are 32-bit patterns (no SSE).

extern "C" int32_t u3h_pm_type(uintptr_t base, void *s);
extern "C" int u3h_pm_coop(uintptr_t base, void *s);
extern "C" int u3x_rp_dead(const uint8_t *record);
extern "C" uint8_t *u3x_rp_h(const uint8_t *handle);
extern "C" uint32_t u3h_crc_sid(const char *name);

namespace round_board {

// ---- shared by the tick and the drawing

// One menu page that can lie over the running game.
struct Slot {
    uint8_t open;
    uint32_t visibility;   // float: 0 = not to be seen, 1 = fully there
    uint32_t speed;        // float
    uint8_t darkens;       // the background gets darker behind this page
    uint32_t page;         // id of the menu page
    int32_t opened_at;     // the game's own
};
static_assert(sizeof(Slot) == 24 && __builtin_offsetof(Slot, darkens) == 0x0c && __builtin_offsetof(Slot, page) == 0x10);

enum : uint32_t { SCOREBOARD, UNUSED, RESULTS, ELIMINATION, SLOTS };

// The board object of one screen.
struct Board {
    uint8_t dead;
    alignas(8) Slot slot[SLOTS];
    int32_t last_state;
    uint8_t results_ready;
};
static_assert(__builtin_offsetof(Board, slot) == 0x08 && __builtin_offsetof(Board, last_state) == 0x68 &&
              __builtin_offsetof(Board, results_ready) == 0x6c);

// Clears a block of whole 8-byte words. Volatile, so that the compiler does not turn it into a call to memset.
[[gnu::always_inline]] inline void clear(void *block, uint32_t bytes) {
    volatile uint64_t *word = static_cast<volatile uint64_t *>(block);
    for (uint32_t i = 0; i < bytes / 8; ++i) word[i] = 0;
}

// The game's record of a pad, or null when there is no pad object.
[[gnu::always_inline]] inline uint8_t *pad_record(uintptr_t base, uint32_t pad) {
    uint8_t *pads = at<uint8_t *>(base + 0x16e2fa0);
    return ptr_ok(pads) ? pads + 0x7e0 + 0x1d8 * pad : nullptr;
}

// ---- 1. the tick

enum : int32_t { TYPE_ELIMINATION = 10, TYPE_TWELVE = 12 };
enum : int32_t { ROUND_RUNS = 2, ROUND_OVER = 3, AFTER_ROUND = 4, LAST_STAGE = 5 };

// What the boards of one screen depend on in this frame.
struct Round {
    uint8_t *net_game;   // the process that runs the net game, or null
    int32_t type, state, last_state;
    bool coop, film;
    bool ready;       // the round is over and its results are ready
    bool rewinding;   // the match goes back to its start
    bool leaving;     // the player is on the way out of the match
    bool last_step;   // the step word is 3
};

// The answer of a game process to a question.
struct Answer {
    bool given;
    uint64_t value;
    [[gnu::always_inline]] bool yes() const { return given && (value & 0xff) != 0; }
};

enum : uint32_t { WATCHED_PLAYER = 0x8a87d1da, FREE_CAMERA = 0xe68ae001, HUD_SHOWN = 0xf498c2b5 };

U3X_FN Answer ask(uintptr_t base, uint8_t *process, uint32_t question) {
    struct alignas(16) Value { uint64_t word[3]; } value[5];   // the result and four empty arguments
    clear(value, sizeof value);
    game_call<void>(base + 0x1197380, value[0].word, static_cast<void *>(nullptr), question, process, value[1].word,
                    value[2].word, value[3].word, value[4].word);
    return {value[0].word[2] != 0, value[0].word[0]};
}

// The id of the state a process is in; 0 when it has none.
U3X_FN uint32_t state_id(const uint8_t *process) {
    if (!ptr_ok(process)) return 0;
    const uint8_t *p = rd<const uint8_t *>(process, 0x80);
    if (!ptr_ok(p)) return 0;
    p = rd<const uint8_t *>(p, 0);
    if (!ptr_ok(p)) return 0;
    p = rd<const uint8_t *>(p, 0x10);
    return ptr_ok(p) ? rd<uint32_t>(p, 0x18) : 0;
}

U3X_FN void look_at_round(Round &r, uintptr_t base, void *s, const Board &board) {
    uint8_t *process = u3x_rp_h(reinterpret_cast<const uint8_t *>(base + 0x1b3ee38));
    r.net_game = ptr_ok(process) ? process : nullptr;
    r.type = u3h_pm_type(base, s);
    r.coop = u3h_pm_coop(base, s) != 0;
    r.state = at<int32_t>(base + 0x17d1868);
    r.last_state = board.last_state;
    r.film = at<uint8_t>(base + 0x17d1a84) != 0;
    r.ready = r.state == ROUND_OVER && board.results_ready != 0;
    r.last_step = at<int32_t>(base + 0x17d1870) == 3;
    const uint32_t id = state_id(r.net_game);
    const int32_t mode = at<int32_t>(base + 0x17d186c);
    r.rewinding = id == 0x1f574fac;
    r.leaving = id == 0x9f514949 && (mode == 3 || mode == 8);
}

// Opens and closes the pages of one screen.
struct Pages {
    uintptr_t base;
    Board *board;
    bool only_scoreboard;   // setting: the results and the Elimination scoreboard never open

    [[gnu::always_inline]] void turn(uint32_t slot, uint32_t open, uint32_t sound) {
        game_call<void>(base + 0x796640, reinterpret_cast<uint8_t *>(board), slot, open, sound);
    }
    [[gnu::always_inline]] void open(uint32_t slot) {
        if (only_scoreboard && slot >= RESULTS) ++ext_eb()[188];
        else turn(slot, 1, 0);
    }
    [[gnu::always_inline]] void close(uint32_t slot) { turn(slot, 0, 0); }
    // Without the game's own closing: a popup over the menu stays, no sound.
    [[gnu::always_inline]] void close_quietly(uint32_t slot) { board->slot[slot].open = 0; }
};

// Did the player of this screen press Select, and may Select show the scoreboard now?
U3X_FN bool select_pressed(uintptr_t base, uint32_t screen, bool film) {
    const uint8_t *pad = pad_record(base, screen);
    if (!pad || !(rd<uint32_t>(pad, 0x94) & 0x100000) || (rd<uint32_t>(pad, 0x9c) & 2)) return false;
    const uint8_t *menu = reinterpret_cast<const uint8_t *>(base + (screen ? 0x17bfa10 : 0x17bd080));
    const bool page_open = rd<uint32_t>(menu, 0x08) != 0 && rd<uint32_t>(menu, 0x0c) == 1;
    const bool off_in_film = film && at<uint8_t>(base + 0x17c5b70) != 0;
    return !page_open && !off_in_film && at<uint64_t>(base + 0x17b4a68) == 0 && at<uint8_t>(base + 0x17d7ab4) == 0;
}

// The scoreboard: the player's own while the round runs, shown by itself at the end of the match.
U3X_FN void run_scoreboard(const Round &r, Pages &pages, uint32_t screen) {
    if (r.type == TYPE_TWELVE) {
        pages.close_quietly(SCOREBOARD);
    } else if (r.state == ROUND_RUNS) {
        if (r.last_state == LAST_STAGE) pages.close(SCOREBOARD);   // a new round starts without the board of the last one
        if (select_pressed(pages.base, screen, r.film)) {
            Slot &board = pages.board->slot[SCOREBOARD];
            pages.turn(SCOREBOARD, board.open ? 0 : 1, 1);
            board.speed = 0x40000000;   // 2.0: a board the player asked for comes and goes quickly
            ++ext_eb()[185];
        }
    } else if (r.state == LAST_STAGE) {
        if (r.rewinding) pages.close(SCOREBOARD);
        else if (r.coop) pages.close_quietly(SCOREBOARD);
        else if (!r.last_step) pages.open(SCOREBOARD);
    } else if (!r.leaving) {
        pages.close(SCOREBOARD);
    } else {
        // Somebody who leaves sees the scoreboard, unless another board has its turn.
        pages.open(SCOREBOARD);
        if (r.ready || (r.state == AFTER_ROUND && r.type != TYPE_ELIMINATION)) pages.close_quietly(SCOREBOARD);
    }
}

// The results of the round: there as soon as they are ready, until the next stage begins.
U3X_FN void run_results(const Round &r, Pages &pages) {
    if (r.type == TYPE_TWELVE) pages.close_quietly(RESULTS);   // laid out anew in every frame
    if (r.ready) pages.open(RESULTS);
    else if (r.type != TYPE_TWELVE) pages.close(RESULTS);
}

// The scoreboard of Elimination: after the results of a round.
U3X_FN void run_elimination(const Round &r, Pages &pages) {
    const bool elimination = r.type == TYPE_ELIMINATION;
    if (elimination && r.state == AFTER_ROUND) {
        pages.open(ELIMINATION);
        return;
    }
    // At the last step the page is laid out once more in every frame while it fades out.
    if (elimination && r.state == LAST_STAGE && r.last_step && !r.rewinding) pages.open(ELIMINATION);

    const bool quietly = r.type == TYPE_TWELVE || r.ready || r.state == AFTER_ROUND || (r.coop && r.state == LAST_STAGE);
    if (quietly) pages.close_quietly(ELIMINATION);
    else pages.close(ELIMINATION);
}

// Does the player of this screen (in a film: the watched player) count as dead?
U3X_FN bool counts_as_dead(const Round &r, uintptr_t base, uint32_t screen) {
    const uint8_t *own = at<const uint8_t *>(base + 0x17cb3d0 + 8 * screen);
    const bool present = ptr_ok(own);
    // A co-op hunter who has picked the next enemy to play is only between two lives.
    if (r.coop && present && rd<int32_t>(own, 0x21c) == 1 && rd<int32_t>(own, 0x600) != 0) return false;
    if (!r.film) return !present || u3x_rp_dead(own) != 0;

    if (r.rewinding || !ask(base, r.net_game, HUD_SHOWN).yes()) return false;
    const Answer watched = ask(base, r.net_game, WATCHED_PLAYER);
    const uint32_t player = static_cast<uint32_t>(watched.value);
    return watched.given && player < 10 &&
           u3x_rp_dead(reinterpret_cast<const uint8_t *>(base + 0x17cb3f0 + uintptr_t{0x9c0} * player)) != 0;
}

// One frame of fading: towards 1 while the page is open, towards 0 while it is closed.
U3X_FN void fade(Slot &slot, uint32_t frame_seconds) {
    const uint32_t step = f_mul(f_mul(0x40800000, slot.speed), frame_seconds);   // 4.0 * speed * time
    const uint32_t v = slot.open ? f_add(slot.visibility, step) : f_sub(slot.visibility, step);
    slot.visibility = !f_less(0, v) ? 0 : f_less(v, F_ONE) ? v : F_ONE;
}

// ---- 2. the drawing

// How a page stands on the screen while it comes or goes.
struct Motion {
    uint32_t opacity, strength, shift;   // floats; shift = down the screen
};

// An opening page comes quickly from above and settles gently, a closing one moves off downwards.
[[gnu::always_inline]] inline Motion motion_of(const Slot &slot) {
    const uint32_t v = slot.visibility;
    if (!slot.open) {
        const uint32_t strength = f_mul(v, v);
        return {v, strength, f_mul(0x41a00000, f_sub(F_ONE, strength))};   // 20.0
    }
    const uint32_t rest = f_sub(F_ONE, v), missing = f_mul(rest, rest);
    return {v, f_sub(F_ONE, missing), f_mul(0xc1a00000, missing)};   // -20.0
}

// What the game's drawing functions want to know about where and how to draw.
struct alignas(16) Context {
    uint64_t menu_part;
    uint32_t colour[4], opacity;
    uint32_t zero[2];
    uint32_t size, shift_x, shift_y;
    uint32_t screen[4];
    uint32_t seconds;
    uint32_t off;
    uint32_t menu_word;
    uint32_t rest;
};
static_assert(sizeof(Context) == 0x50 && __builtin_offsetof(Context, colour) == 0x08 &&
              __builtin_offsetof(Context, size) == 0x24 && __builtin_offsetof(Context, screen) == 0x30 &&
              __builtin_offsetof(Context, menu_word) == 0x48);

U3X_FN void fill_context(Context &c, uintptr_t base, uint8_t *menu, const Motion &motion) {
    clear(&c, sizeof c);
    c.menu_part = reinterpret_cast<uint64_t>(menu + 0x10);
    for (uint32_t &part : c.colour) part = F_ONE;
    c.opacity = motion.opacity;
    c.size = F_ONE;
    c.shift_y = motion.shift;
    c.screen[2] = 0x44a00000;   // 1280.0
    c.screen[3] = 0x44340000;   // 720.0
    c.seconds = f_div(f_from_int(at<int32_t>(base + 0x17b4ba4)), 0x43960000);   // 300.0 ticks per second
    c.menu_word = rd<uint32_t>(menu, 0x13fc);
}

// A function from the table of a page or a child; 0 when it is missing.
U3X_FN uintptr_t own_function(const uint8_t *object, uint32_t offset) {
    const uint8_t *table = rd<const uint8_t *>(object, 0);
    if (!ptr_ok(table)) return 0;
    const void *function = rd<const void *>(table, offset);
    return ptr_ok(function) ? reinterpret_cast<uintptr_t>(function) : 0;
}

U3X_FN uint8_t *find_page(const uint8_t *menu, uint32_t id) {
    for (uint32_t i = 0; i < 160; ++i) {
        uint8_t *page = rd<uint8_t *>(menu, 0x390 + 8 * i);
        if (!page) break;
        if (ptr_ok(page) && rd<uint32_t>(page, 0x10) == id) return page;
    }
    return nullptr;
}

// What the player cannot do while a board is drawn.
U3X_RO const char blocked_commands[][24] = {"buddy-up",     "look",              "look-press",           "medal-streak",
                                            "melee-attack", "melee-attack-hold", "melee-attack-release", "melee-attack-repeat"};

U3X_FN void block_commands(uintptr_t base, uint32_t user) {
    const uint32_t pad = user == 0 ? 2 : 3;
    uint8_t *record = pad_record(base, pad);
    if (!record) return;
    uint32_t ids[9], count = 0;
    for (const char *name : blocked_commands) ids[count++] = u3h_crc_sid(name);
    ids[count++] = 0xc1e54d53;   // one more command, its name is not known
    game_call<void>(base + 0x10dda70, record, pad, uint32_t{2}, static_cast<const uint32_t *>(ids), count);
}

U3X_FN void draw_child(uint8_t *child, Context &context) {
    if (!ptr_ok(child)) return;
    if (const uintptr_t draw = own_function(child, 0x18))
        game_call<void>(draw, child, static_cast<void *>(nullptr), static_cast<void *>(&context));
}

// The parts of the page. The one with the focus lies on top, parted from the others by a layer of full strength.
// It is drawn only there, also when the list names it more than once.
U3X_FN void draw_children(uintptr_t base, const uint8_t *page, Context &context) {
    const int32_t count = rd<int32_t>(page, 0xac);
    uint8_t *const *children = rd<uint8_t *const *>(page, 0xb0);
    if (count > 64 || (count > 0 && !ptr_ok(children))) {
        ++ext_eb()[183];
        return;
    }

    int32_t focused = 0;
    while (focused < count && !(ptr_ok(children[focused]) && children[focused][8] != 0)) ++focused;

    const uint8_t *const on_top = focused < count ? children[focused] : nullptr;
    for (int32_t i = 0; i < count; ++i)
        if (children[i] != on_top) draw_child(children[i], context);

    // Read only now: the children drawn so far may have changed it, and what they leave there is kept.
    uint32_t &layer_strength = at<uint32_t>(base + 0x16e8110);
    const uint32_t before = layer_strength;
    layer_strength = F_ONE;
    game_call<void>(base + 0x63c430, static_cast<void *>(nullptr), static_cast<void *>(nullptr));
    if (focused < count) draw_child(children[focused], context);
    layer_strength = before;
}

// What a page wants to know in its update.
struct alignas(16) Update {
    uint64_t menu;
    int32_t input;
    uint32_t frame_seconds;
};

// The menu input as a page understands it.
[[gnu::always_inline]] inline int32_t page_input(int32_t menu_input) {
    return menu_input == 1 || menu_input == 2 ? menu_input : menu_input == 8 ? 5 : 0;
}

// Draws the menu page with this id over the game; false when it cannot be drawn now.
U3X_FN bool draw_page(uintptr_t base, uint8_t *menu, uint32_t id, const Motion &motion) {
    if (rd<uint32_t>(menu, 0x08) != 0) return false;   // a real menu page is up
    uint8_t *page = find_page(menu, id);
    if (!page) return false;
    const uintptr_t update_page = own_function(page, 0x10), switch_page = own_function(page, 0x30);
    if (!update_page || !switch_page) return false;

    // The game functions below look up the user in these two places.
    const uint32_t user = rd<uint8_t>(menu, 0xdf5);
    at<uint32_t>(base + 0x17c23a0) = user;
    *reinterpret_cast<uint32_t *>(menu + 0x2694) = user;

    block_commands(base, user);   // before the page is on: it finds the commands blocked from its first frame
    Update update;
    update.menu = reinterpret_cast<uint64_t>(menu);
    update.input = page_input(game_call<int32_t>(base + 0x658050, menu, uint64_t{0}, uint64_t{0}));
    update.frame_seconds = at<uint32_t>(base + 0x17b4bac);

    Context context;
    fill_context(context, base, menu, motion);
    alignas(16) uint8_t layout[0x320];   // starts with the rectangle of the page
    clear(layout, sizeof layout);

    game_call<void>(switch_page, page, int32_t{1});
    game_call<void>(update_page, page, static_cast<void *>(&update));
    game_call<void>(base + 0x624500, page, static_cast<void *>(&context), static_cast<uint8_t *>(layout));
    game_call<void>(base + 0x627520, page, static_cast<void *>(nullptr), static_cast<void *>(&context),
                    static_cast<void *>(context.colour), static_cast<void *>(layout));
    draw_children(base, page, context);
    return true;
}

}  // namespace round_board

// Once per frame and screen: opens and closes the boards, notes whether the player is dead, and fades the boards.
extern "C" U3X_FN void u3x_r19_tick(uintptr_t base, void *s, uint8_t *obj, int scr) {
    using namespace round_board;
    const bool two_players = at<uint8_t>(base + 0x17d7b06) != 0 || at<int32_t>(base + 0x17f2fc0) == 3;
    if (scr == 1 && !two_players) return;

    const uint32_t screen = scr == 1;
    Board &board = *reinterpret_cast<Board *>(obj);
    uint32_t *words = ext_eb();
    Round round;
    look_at_round(round, base, s, board);
    Pages pages{base, &board, (words[0] & 0x80) != 0};

    run_scoreboard(round, pages, screen);
    run_results(round, pages);
    run_elimination(round, pages);
    if (at<uint8_t>(base + 0x17d7aa4) != 0) {   // test setting: always show the results
        for (uint32_t slot = 0; slot < SLOTS; ++slot)
            if (slot != RESULTS) pages.close_quietly(slot);
        pages.open(RESULTS);
    }
    if (ask(base, round.net_game, FREE_CAMERA).yes())   // nothing may stand in the way of the free camera
        for (uint32_t slot = 0; slot < SLOTS; ++slot) pages.close_quietly(slot);

    if (round.state == ROUND_RUNS && round.type != TYPE_TWELVE) board.dead = counts_as_dead(round, base, screen);

    const uint32_t frame_seconds = at<uint32_t>(base + 0x17b4bac);
    for (Slot &slot : board.slot) fade(slot, frame_seconds);

    board.last_state = round.state;
    ++words[181];
    words[190] = board.slot[SCOREBOARD].visibility;
}

// Once per frame and screen, after the tick: draws the board that is to be seen, also while it fades out.
extern "C" U3X_FN void u3x_r19_draw(uintptr_t base, void *, uint8_t *obj, int scr) {
    using namespace round_board;
    const Board &board = *reinterpret_cast<const Board *>(obj);
    const Slot *slot = nullptr;
    for (const Slot &candidate : board.slot)
        if (candidate.visibility << 1) slot = &candidate;   // not 0.0, whatever its sign; the highest slot wins
    if (!slot || at<uint8_t>(base + 0x17b4a5f) != 0) return;

    uint32_t *words = ext_eb();
    if (scr == 1) {   // boards are drawn on screen 0 only
        ++words[186];
        return;
    }

    uint8_t *menu = reinterpret_cast<uint8_t *>(base + 0x17bd080);
    const Motion motion = motion_of(*slot);
    if (draw_page(base, menu, slot->page, motion)) {
        ++words[182];
        words[184] = slot->page;
    } else {
        ++words[183];
    }

    // The game darkens the background, unless somebody has asked for it in this frame already.
    if (slot->darkens && at<uint8_t>(base + 0x17d1d10) == 0 && menu[0xdd4] == 0) {
        *reinterpret_cast<uint32_t *>(menu + 0xdcc) = motion.strength;
        menu[0xdd4] = 1;
        ++words[187];
    }
}

// Film playback: hands the wanted fade of the HUD to the game, bit for bit.
extern "C" U3X_FN void u3x_rp_hud_fade(uintptr_t base, uint32_t a, uint32_t b, uint32_t c, uint32_t i, uint8_t by) {
    uint8_t *hud_fade = at<uint8_t *>(base + 0x18061c0);
    uint32_t *word = reinterpret_cast<uint32_t *>(hud_fade);
    word[1] = i;
    hud_fade[8] = by;
    word[3] = a;
    word[4] = b;
    word[5] = c;
}
