// film-play: a saved film plays in the Cinema, up and down go to the next player of the film, all PCs of a match go by
// the host's time, and the other players' characters move the way they really do. Four chapters that stand alone.

// ==== 1. One frame of a film in the Cinema ====

extern "C" {
uint8_t *u3x_rp_trk(uintptr_t base, uint32_t i);
uint8_t *u3x_rp_self(uint8_t *own);
uint32_t *u3x_rp_pad(uintptr_t base);
int u3x_rp_enter_cross(uintptr_t base);
int u3x_rp_menu_up(uintptr_t base);
uint8_t *u3x_rp_cammgr(uintptr_t base);
void u3x_rp_cycle_player(uintptr_t base, uint8_t *own, int32_t dir, const uint8_t *cur);
void u3x_rp_send(uintptr_t base, uint32_t msg, uint8_t *target);
void u3x_ovr_scale(uintptr_t base, uint8_t *addr, const void *val);
void u3x_render_defaults(uintptr_t base);
void u3x_clock_reset(uint8_t *clock, uint32_t game_time, int32_t t);
uint32_t u3x_stream_read(uintptr_t base, uint8_t *stream, uint32_t n);
void u3x_stream_write(uintptr_t base, uint8_t *stream, uint32_t value, uint32_t n);
void u3x_bookmark_create(uintptr_t base, uint8_t *bookmark, int32_t t);
void u3x_bookmark_move(uint8_t *to, const uint8_t *from);
int u3x_rp_screenshot_step(uintptr_t base, uint8_t *st, uint8_t *own);
void u3h_rp_cam_mode12(uintptr_t base, uint8_t *st, uint8_t *own);
void u3h_rp_render_vars(uintptr_t base, uint8_t *own);
void u3h_rp_cam_target(uintptr_t base, uint8_t *own);
}

namespace {
namespace film_frame {

// Places in the game image.
constexpr uintptr_t kSpeed = 0x16e716c;
constexpr uintptr_t kLeaveWanted = 0x16e7170;
constexpr uintptr_t kClocksPaused = 0x17b4a5d;
constexpr uintptr_t kClocksHeld = 0x17b4a68;
constexpr uintptr_t kClockScale = 0x17b4adc;        // of the first world clock, the second is kClockSize further on
constexpr uintptr_t kClockPauses = 0x17b4af4;       // the same
constexpr uintptr_t kClockSize = 0x40;
constexpr uintptr_t kToldPause = 0x17c3570;
constexpr uintptr_t kPause = 0x17c3571;
constexpr uintptr_t kNextPause = 0x17c3572;
constexpr uintptr_t kFilmClock = 0x17c3580;
constexpr uintptr_t kFilmEvents = 0x17c3838;
constexpr uintptr_t kCopyEvents = 0x17c3850;
constexpr uintptr_t kFilmFile = 0x17c3ba8;
constexpr uintptr_t kCameraMode = 0x17c5a10;
constexpr uintptr_t kFollowedPlayer = 0x17c5a34;
constexpr uintptr_t kExport = 0x17c5b70;
constexpr uintptr_t kCopyFile = 0x17c5cf8;
constexpr uintptr_t kNetGame = 0x17cb060;
constexpr uintptr_t kNoCamera = 0x17d1d10;
constexpr uintptr_t kNoFreeCamera = 0x17d1d11;
constexpr uintptr_t kHudParts = 0x1805fa8;
constexpr uintptr_t kNoneCameraType = 0x1ae95e0;
constexpr uintptr_t kGameClocks = 0x1b24b98;
constexpr uintptr_t kSpeedListener = 0x1b377d8;
constexpr uintptr_t kFilmHeapName = 0x13ac250;

// Functions of the game.
constexpr uintptr_t kTellPause = 0x560280;
constexpr uintptr_t kSecondsRun = 0x6a2700;
constexpr uintptr_t kFileWork = 0x6a28c0;
constexpr uintptr_t kCloseCopy = 0x6a3130;
constexpr uintptr_t kEventObject = 0x6c2b50;
constexpr uintptr_t kNetGameWork = 0x7230f0;
constexpr uintptr_t kHeapBegin = 0xda1590;
constexpr uintptr_t kHeapEnd = 0xda18b0;
constexpr uintptr_t kMoveCameras = 0x1019550;
constexpr uintptr_t kSetCamera = 0x101b530;
constexpr uintptr_t kRecordWork = 0x125c770;

// The film player's record.
constexpr uintptr_t kOwnCameraChange1 = 0x198;
constexpr uintptr_t kOwnCameraChange2 = 0x19c;
constexpr uintptr_t kOwnShowsPlayer = 0x1b0;
constexpr uintptr_t kOwnOnePicture = 0x1b1;
constexpr uintptr_t kOwnScreenshot = 0x1b2;
constexpr uintptr_t kOwnPlayer = 0x1b8;
constexpr uintptr_t kOwnHelp = 0x1bc;
constexpr uintptr_t kOwnHud = 0x1bd;
constexpr uintptr_t kOwnPauseWanted = 0x1be;
constexpr uintptr_t kOwnTookPicture = 0x1bf;
constexpr uintptr_t kOwnWaitStart = 0x1c4;
constexpr uintptr_t kOwnWaits = 0x1c8;
constexpr uintptr_t kOwnBookmarks = 0x1f8;
constexpr uintptr_t kOwnBookmarkCount = 0x6a8;
constexpr uintptr_t kOwnLastBookmarkTime = 0x6ac;
constexpr uintptr_t kOwnLastBookmarkPlace = 0x6b0;
constexpr uintptr_t kOwnJumpDue = 0x6b4;

// Functions that an object brings along: byte offsets in its table.
constexpr uintptr_t kOwnWaitOver = 0x1c0;
constexpr uintptr_t kOwnJump = 0x1c8;
constexpr uintptr_t kOwnLeave = 0x1d8;
constexpr uintptr_t kEventRelease = 0x08;
constexpr uintptr_t kEventRead = 0x10;
constexpr uintptr_t kEventWrite = 0x18;
constexpr uintptr_t kEventCarryOut = 0x20;

// Other fields.
constexpr uintptr_t kStreamPosition = 0x08;
constexpr uintptr_t kEventType = 0x08;
constexpr uintptr_t kEventUsers = 0x0a;
constexpr uintptr_t kFileLength = 0x158;            // seconds
constexpr uintptr_t kFileStart = 0x1dbc;
constexpr uintptr_t kFileBookmarkCount = 0x1fc4;
constexpr uintptr_t kFileRecording = 0x08;

constexpr uint32_t kKeyUp = 0x10, kKeyDown = 0x40, kKeyR2 = 0x200, kKeyTriangle = 0x1000, kKeyCircle = 0x2000,
                   kKeyCross = 0x4000, kKeySquare = 0x8000;

constexpr uint32_t kMsgGoOn = 0x953b8f2a, kMsgPause = 0x43348860, kMsgCameraAround = 0x887c7d6e,
                   kMsgCameraFree = 0x806c9824, kMsgCameraOnPlayer = 0xff502160;

constexpr int32_t kModeOnPlayer = 0, kModeFree = 1, kModeAround = 2;

constexpr uint32_t kHudFilm = 0x72800, kHudHelp = 0x80000;
constexpr uint32_t kThree = 0x40400000;             // 3.0
constexpr int32_t kTicksPerSecond = 300;
constexpr uint32_t kCopyRoomBits = 0x1fc00 * 8;
constexpr int32_t kBookmarkPlaces = 25, kBookmarksKept = 12, kBookmarkEvery = 3000;
constexpr uintptr_t kBookmarkSize = 0x30;
constexpr int32_t kWaitingTime = 750;

// What stays the same during one frame.
struct Frame {
    uintptr_t base;
    uint8_t *own;
    uint32_t keys;       // pressed in this frame
    bool keys_work;      // the player has the keys: no menu over the film, no video being saved
    bool stopped;        // a menu lies over the film or the game holds its clocks
};

template <typename T> [[gnu::always_inline]] inline T &field(uint8_t *record, uintptr_t offset) {
    return *reinterpret_cast<T *>(record + offset);
}
[[gnu::always_inline]] inline uint8_t *record_at(uintptr_t address) { return reinterpret_cast<uint8_t *>(address); }

// Calls a function that the object itself brings along.
template <typename... A> [[gnu::always_inline]] inline void call_own(uint8_t *object, uintptr_t slot, A... args) {
    const uintptr_t table = rd<uintptr_t>(object, 0);
    game_call<void>(at<uintptr_t>(table + slot), object, args...);
}

[[gnu::always_inline]] inline int32_t film_time(uintptr_t base) {
    return rd<int32_t>(at<uint8_t *>(base + kFilmClock), 0xc);
}
[[gnu::always_inline]] inline void send(const Frame &f, uint32_t message) {
    u3x_rp_send(f.base, message, u3x_rp_self(f.own));
}
[[gnu::always_inline]] inline void pause_film(uintptr_t base) {
    at<uint8_t>(base + kPause) = 1;
    at<uint8_t>(base + kNextPause) = 1;
}
[[gnu::always_inline]] inline uint8_t *bookmark(uint8_t *own, int32_t number) {
    return own + kOwnBookmarks + static_cast<uintptr_t>(number) * kBookmarkSize;
}

// The triangle key goes round: on a player, around a player, free (where the free camera is allowed).
[[gnu::always_inline]] inline uint32_t next_camera(uintptr_t base) {
    const int32_t mode = at<int32_t>(base + kCameraMode);
    if (mode == kModeOnPlayer) return kMsgCameraAround;
    if (mode == kModeAround && !at<uint8_t>(base + kNoFreeCamera)) return kMsgCameraFree;
    return kMsgCameraOnPlayer;
}

// The player switches the HUD and the help on and off, pauses the film and changes the camera.
U3X_FN void use_keys(const Frame &f) {
    uint8_t &help = field<uint8_t>(f.own, kOwnHelp);
    if (f.keys_work) {
        const bool cross_enters = u3x_rp_enter_cross(f.base) != 0;
        const uint32_t enter = cross_enters ? kKeyCross : kKeyCircle;
        const uint32_t back = cross_enters ? kKeyCircle : kKeyCross;
        if (f.keys & back) field<uint8_t>(f.own, kOwnHud) ^= 1;
        if (f.keys & kKeySquare) help ^= 1;
        if (!help) {
            if (f.keys & enter) send(f, at<uint8_t>(f.base + kPause) ? kMsgGoOn : kMsgPause);
            if (f.keys & kKeyTriangle) send(f, next_camera(f.base));
        }
    } else if (!field<uint8_t>(f.own, kOwnTookPicture)) {
        // the film's picture settings start as those of the game
        u3x_render_defaults(f.base);
        field<uint8_t>(f.own, kOwnTookPicture) = 1;
    }
    // where the free camera is not allowed, it goes back to the player
    if (at<int32_t>(f.base + kCameraMode) == kModeFree && at<uint8_t>(f.base + kNoFreeCamera)) send(f, kMsgCameraOnPlayer);
}

// The film's HUD and the help with the keys are on the screen when the player has them switched on.
[[gnu::always_inline]] inline void show_hud(const Frame &f) {
    uint32_t parts = at<uint32_t>(f.base + kHudParts) & ~(kHudFilm | kHudHelp);
    if (field<uint8_t>(f.own, kOwnHud)) parts |= kHudFilm;
    if (field<uint8_t>(f.own, kOwnHelp) && !at<uint8_t>(f.base + kExport)) parts |= kHudHelp;
    at<uint32_t>(f.base + kHudParts) = parts;
}

// Up and down go to another player; a player who is gone or must not be shown is left by itself.
U3X_FN void choose_player(const Frame &f) {
    if (!field<uint8_t>(f.own, kOwnShowsPlayer) || at<uint8_t>(f.base + kNoCamera)) return;
    const uint8_t *player = u3x_rp_trk(f.base, field<uint32_t>(f.own, kOwnPlayer));
    const bool good = player && rd<uint8_t>(player, 0xe1) && !rd<uint8_t>(player, 0x5e4);
    int32_t direction = 0;
    if (!good) direction = 1;
    else if (f.keys_work && (f.keys & kKeyDown)) direction = -1;
    else if (f.keys_work && (f.keys & kKeyUp)) direction = 1;
    if (direction) u3x_rp_cycle_player(f.base, f.own, direction, player);
}

// The whole part of speed x 20, from the exact product (a product rounded to a float can reach the next number).
[[gnu::always_inline]] inline int32_t speed_in_twentieths(uint32_t speed) {
    const uint64_t product = static_cast<uint64_t>((speed & 0x7fffff) | 0x800000) * 20;
    const uint32_t below_one = 150 - ((speed >> 23) & 0xff);      // so many bits of the product stand behind the point
    return below_one < 64 ? static_cast<int32_t>(product >> below_one) : 0;
}

// The match runs as fast as the film: fast or slow, but not faster than the match allows.
U3X_FN void set_speed(const Frame &f) {
    uint32_t speed = at<uint32_t>(f.base + kSpeed);
    field<int32_t>(at<uint8_t *>(f.base + kSpeedListener), 0x90) = speed_in_twentieths(speed) + 20;
    if (at<uint8_t>(f.base + kNoCamera)) {
        if (f_less(F_ONE, speed)) speed = F_ONE;
    } else if (at<uint8_t>(f.base + kNoFreeCamera) && f_less(kThree, speed)) {
        speed = kThree;
        at<uint32_t>(f.base + kSpeed) = speed;
    }
    for (uintptr_t clock = 0; clock < 2; ++clock) {
        u3x_ovr_scale(f.base, record_at(f.base + kClockScale + clock * kClockSize), &speed);
    }
}

// Pause and go on. R2 (or a request) shows one more picture of a paused film; under a menu the film stands still.
U3X_FN void set_pause(const Frame &f) {
    uint8_t &pause = at<uint8_t>(f.base + kPause);
    uint8_t &one_picture = field<uint8_t>(f.own, kOwnOnePicture);
    if (f.stopped) {
        pause_film(f.base);
    } else {
        if (pause) {
            if (one_picture || (f.keys & kKeyR2)) {
                pause = 0;
                at<uint8_t>(f.base + kNextPause) = 1;
            }
            one_picture = 0;
        }
        // the pad does not shake with the shots of the film
        rp_rumble_off(f.base, 2);
        rp_rumble_off(f.base, 0);
    }

    // the game hears of a change once, and its two world clocks stop or go on
    const uint8_t now = pause;
    if (now == at<uint8_t>(f.base + kToldPause)) return;
    game_call<void>(f.base + kTellPause, uint64_t{0}, int{now});
    at<uint8_t>(f.base + kToldPause) = now;
    at<uint8_t>(f.base + kClocksPaused) = now;
    for (uintptr_t clock = 0; clock < 2; ++clock) {
        uint16_t &pauses = at<uint16_t>(f.base + kClockPauses + clock * kClockSize);
        if (now) ++pauses;
        else if (pauses) --pauses;
    }
}

// The film does not run past its last moment.
U3X_FN void stop_at_end(const Frame &f) {
    uint8_t *file = record_at(f.base + kFilmFile);
    const int32_t length = field<int32_t>(file, kFileLength);
    if (game_call<int32_t>(f.base + kSecondsRun, file) <= length) return;
    const uint32_t last = field<uint32_t>(file, kFileStart) + static_cast<uint32_t>(length) * kTicksPerSecond;
    u3x_clock_reset(at<uint8_t *>(f.base + kFilmClock), field<uint32_t>(at<uint8_t *>(f.base + kGameClocks), 0x20),
                    static_cast<int32_t>(last));
}

// Puts an event into the film that the player records from this one. False: that film is full.
[[gnu::always_inline]] inline bool copy_event(const Frame &f, uint8_t *event, uint32_t time) {
    uint8_t *copy = record_at(f.base + kCopyEvents);
    if (field<uint32_t>(copy, kStreamPosition) > kCopyRoomBits) return false;
    u3x_stream_write(f.base, copy, time, 32);
    u3x_stream_write(f.base, copy, field<uint8_t>(event, kEventType), 8);
    call_own(event, kEventWrite, copy);
    return true;
}

enum class Events { go_on, film_over, copy_full };

// The match goes on: everything that has happened up to `now` is carried out in the order of the film.
U3X_FN Events play_events(const Frame &f, int32_t now) {
    uint8_t *film = record_at(f.base + kFilmEvents);
    for (;;) {
        const uint32_t start = field<uint32_t>(film, kStreamPosition);
        const uint32_t time = u3x_stream_read(f.base, film, 32);
        if (time == 0 || static_cast<int32_t>(time) > now) {
            field<uint32_t>(film, kStreamPosition) = start;       // the next frame looks at this time again
            return time ? Events::go_on : Events::film_over;
        }
        uint8_t *event = game_call<uint8_t *>(f.base + kEventObject, u3x_stream_read(f.base, film, 8));
        call_own(event, kEventRead, film);
        call_own(event, kEventCarryOut, 0);
        if (at<uint32_t>(f.base + kCopyFile + kFileRecording) && !copy_event(f, event, time)) return Events::copy_full;
        if (--field<uint8_t>(event, kEventUsers) == 0) call_own(event, kEventRelease);
    }
}

// All places are used: from the first half of the film every second bookmark stays, then six in a row; the rest goes.
[[gnu::always_inline]] inline void thin_out_bookmarks(uint8_t *own) {
    // a bookmark never moves up, so going upwards nothing is written over before it has moved
    for (int32_t to = 1; to < kBookmarksKept; ++to) {
        const int32_t from = to < 6 ? to * 2 : to + 7;
        u3x_bookmark_move(bookmark(own, to), bookmark(own, from));
    }
    for (int32_t number = kBookmarksKept; number < kBookmarkPlaces; ++number) {
        uint8_t *empty = bookmark(own, number);
        field<uint32_t>(empty, 0x08) = 0;
        field<uint32_t>(empty, 0x10) = 0;
        field<uint32_t>(empty, 0x18) = 0;
        field<uint32_t>(empty, 0x1c) = 0;
        field<uint64_t>(empty, 0x28) = 0;
    }
}

// Every ten seconds of film there is a new place to jump back to.
U3X_FN void keep_bookmark(const Frame &f, int32_t now) {
    if (at<uint8_t>(f.base + kNoCamera)) return;
    const uint32_t since_last = static_cast<uint32_t>(now) - field<uint32_t>(f.own, kOwnLastBookmarkTime);
    if (static_cast<int32_t>(since_last) <= kBookmarkEvery) return;
    int32_t number = field<int32_t>(f.own, kOwnBookmarkCount);
    if (number >= kBookmarkPlaces) {
        thin_out_bookmarks(f.own);
        number = kBookmarksKept;
    }
    u3x_bookmark_create(f.base, bookmark(f.own, number), film_time(f.base));
    field<int32_t>(f.own, kOwnBookmarkCount) = number + 1;
    at<int32_t>(f.base + kFilmFile + kFileBookmarkCount) = number + 1;
    field<int32_t>(f.own, kOwnLastBookmarkTime) = now;
    field<int32_t>(f.own, kOwnLastBookmarkPlace) = number;
    ++ext_eb()[42];
}

// The camera goes to the player who is shown, or away where the match allows no camera.
U3X_FN void point_camera(const Frame &f) {
    int32_t &followed = at<int32_t>(f.base + kFollowedPlayer);
    followed = -1;
    if (!at<uint8_t>(f.base + kNoCamera)) {
        u3h_rp_cam_target(f.base, f.own);
        return;
    }
    uint64_t type = f.base + kNoneCameraType, zero = 0;
    game_call<uint8_t *>(f.base + kSetCamera, u3x_rp_cammgr(f.base), &type, &zero, static_cast<void *>(nullptr));
    followed = -1;
    field<uint32_t>(f.own, kOwnCameraChange1) = F_ONE;
}

// What the player chose in a menu: pause, leave the film, or jump to a bookmark. Also ends the waiting time.
U3X_FN void carry_out_requests(const Frame &f) {
    uint8_t *own = f.own;
    if (field<uint8_t>(own, kOwnPauseWanted)) {
        pause_film(f.base);
        field<uint8_t>(own, kOwnPauseWanted) = 0;
    }
    const uint32_t waited = static_cast<uint32_t>(film_time(f.base)) - field<uint32_t>(own, kOwnWaitStart);
    const int32_t jump_due = field<int32_t>(own, kOwnJumpDue);
    if (at<uint8_t>(f.base + kLeaveWanted)) {
        call_own(own, kOwnLeave);
    } else if (field<uint8_t>(own, kOwnWaits) && static_cast<int32_t>(waited) > kWaitingTime) {
        field<uint32_t>(own, kOwnCameraChange1) = F_ONE;
        field<uint32_t>(own, kOwnCameraChange2) = F_ONE;
        call_own(own, kOwnWaitOver);
    } else if (jump_due > 0 && jump_due <= field<int32_t>(at<uint8_t *>(f.base + kGameClocks), 0x114)) {
        call_own(own, kOwnJump);
    }
}

// The part of the frame whose objects lie in the film's heap: the events and everything that goes by them.
U3X_FN void play_match(const Frame &f, uint8_t *st) {
    stop_at_end(f);
    const int32_t now = film_time(f.base);
    const Events result = play_events(f, now);
    if (result == Events::copy_full) {
        ++ext_eb()[41];
        return;
    }
    const bool video_done = result == Events::film_over && at<uint8_t>(f.base + kExport);
    if (result == Events::film_over && !video_done) {
        pause_film(f.base);
        game_call<void>(f.base + kCloseCopy, record_at(f.base + kCopyFile));
    }
    keep_bookmark(f, now);
    point_camera(f);
    if (video_done) call_own(f.own, kOwnLeave);      // before the requests: the first call in a frame counts
    carry_out_requests(f);
    game_call<void>(f.base + kRecordWork, st);
}

}  // namespace film_frame
}  // namespace

extern "C" U3X_FN int u3x_rp_update(uintptr_t base, uint8_t *st) {
    using namespace film_frame;
    uint8_t *own = rd<uint8_t *>(st, 8);
    ++ext_eb()[40];

    // camera and picture as the last frame left them
    const int32_t mode = at<int32_t>(base + kCameraMode);
    if (mode == kModeFree || mode == kModeAround) u3h_rp_cam_mode12(base, st, own);
    u3h_rp_render_vars(base, own);
    if (field<uint8_t>(own, kOwnScreenshot)) return u3x_rp_screenshot_step(base, st, own);

    // the net game first: players, limits, pad and menu are up to date after it
    game_call<void>(base + kNetGameWork, record_at(base + kNetGame), own, 0);
    const bool menu = u3x_rp_menu_up(base) != 0;
    Frame f;
    f.base = base;
    f.own = own;
    f.keys = *u3x_rp_pad(base);
    f.keys_work = !menu && !at<uint8_t>(base + kExport);
    const bool clocks_held = at<uint64_t>(base + kClocksHeld) != 0;
    f.stopped = menu || clocks_held;

    // what the player wants counts in this frame already
    use_keys(f);
    show_hud(f);
    choose_player(f);
    set_speed(f);
    set_pause(f);
    if (!clocks_held) game_call<void>(base + kMoveCameras, u3x_rp_cammgr(base));
    game_call<void>(base + kFileWork, record_at(base + kFilmFile));
    game_call<void>(base + kFileWork, record_at(base + kCopyFile));

    const uint32_t film_heap = 0x14;
    uint8_t *heap_name = record_at(base + kFilmHeapName);
    game_call<void>(base + kHeapBegin, &film_heap, heap_name, uint64_t{0}, heap_name);
    play_match(f, st);
    game_call<void>(base + kHeapEnd);
    return 1;
}

// ==== 2. The film goes on to another player ====

extern "C" {
uint8_t *u3x_rp_trk(uintptr_t base, uint32_t i);
int u3x_rp_trk_live(uint8_t *t);
uint8_t *u3x_rp_h(const uint8_t *handle);
}

extern "C" U3X_FN void u3x_rp_cycle_player(uintptr_t base, uint8_t *own, int32_t dir, const uint8_t *cur) {
    constexpr int32_t kPlayers = 10;
    int32_t &shown = *reinterpret_cast<int32_t *>(own + 0x1b8);

    // once around the ring of players, the one who is shown now last
    int32_t number = shown;
    uint8_t *player = nullptr;
    for (int32_t step = 0; step < kPlayers && !player; ++step) {
        number = (number + dir + kPlayers) % kPlayers;
        uint8_t *next = u3x_rp_trk(base, static_cast<uint32_t>(number));
        if (next && u3x_rp_trk_live(next)) player = next;
    }
    if (!player) return;
    shown = number;
    if (player == cur) return;

    // another player gets a new camera: the one of the player before goes away
    if (uint8_t *camera = u3x_rp_h(own + 0x1a0)) {
        const uint32_t zero = 0;
        game_call<void>(at<uintptr_t>(rd<uintptr_t>(camera, 0) + 0x160), camera, &zero, int32_t{2});
    }
    *reinterpret_cast<uint64_t *>(own + 0x1a0) = 0;
    *reinterpret_cast<uint32_t *>(own + 0x1a8) = 0;
}

// ==== 3. All PCs of a match go by the host's time ====

extern "C" {
int32_t u3x_net_clock(uintptr_t base);
uint32_t *u3h_time_sync(int which);
}

namespace {
namespace match_time {

constexpr int32_t kAnswersNeeded = 8, kAnswersUsed = 4;

// One answer of the host. The faster it came, the closer its offset is to the truth.
struct Answer {
    int32_t half;       // half the way there and back
    int32_t offset;     // how far this PC is behind the host
};

// Keeps the fastest answers, the best one first; of two that are as fast the earlier one stays in front. `kept` answers
// have come before this one.
[[gnu::always_inline]] inline void keep_answer(Answer *best, int32_t kept, int32_t half, int32_t offset) {
    const int32_t filled = kept < kAnswersUsed ? kept : kAnswersUsed;
    int32_t spot = filled;
    while (spot > 0 && half < best[spot - 1].half) --spot;
    if (spot == kAnswersUsed) return;                                           // four faster ones are there
    for (int32_t i = filled < kAnswersUsed ? filled : kAnswersUsed - 1; i > spot; --i) best[i] = best[i - 1];
    best[spot].half = half;
    best[spot].offset = offset;
}

}  // namespace match_time
}  // namespace

extern "C" U3X_FN void u3x_time_sample(uintptr_t base, int32_t t0, int32_t th) {
    using namespace match_time;
    int32_t &kept = *reinterpret_cast<int32_t *>(u3h_time_sync(0));
    if (kept >= kAnswersNeeded) return;

    // unsigned sums, because the clocks may wrap around
    const uint32_t now = static_cast<uint32_t>(u3x_net_clock(base));
    const int32_t trip = static_cast<int32_t>(now - static_cast<uint32_t>(t0));
    if (trip < 2) return;
    const int32_t half = trip / 2;
    const uint32_t offset = static_cast<uint32_t>(th) - now + static_cast<uint32_t>(half);

    Answer *best = reinterpret_cast<Answer *>(u3h_time_sync(1));
    keep_answer(best, kept, half, static_cast<int32_t>(offset));
    ++kept;
    ++ext_eb()[108];
    if (kept < kAnswersNeeded) return;

    // enough answers: the clock of this PC goes to the host's time
    uint32_t sum = 0;
    for (int32_t i = 0; i < kAnswersUsed; ++i) sum += static_cast<uint32_t>(best[i].offset);
    const uint32_t correction = static_cast<uint32_t>(static_cast<int32_t>(sum) / kAnswersUsed);
    at<uint32_t>(base + 0x17c3578) = now + correction;
    ext_eb()[110] = correction;
    ++ext_eb()[109];

    // the times at which players get their next state messages belong to the old clock: send as soon as possible
    for (uintptr_t player = base + 0x17cb3f0, i = 0; i < 10; ++i, player += 0x9c0) {
        if (!at<uint8_t>(player + 0xe1)) continue;
        at<uint32_t>(player + 0x5f0) = 0;
        at<uint32_t>(player + 0x5f4) = 0;
    }
}

// ==== 4. The other players move the way they really do ====

extern "C" {
void u3h_decode(void *visitor, uint8_t *snapshot, uint8_t *generator, int32_t instance, int32_t depth);
void u3h_v_ice(void *visitor, uint16_t type, uint32_t instance, uint64_t p1, uint64_t p2, uint64_t p3);
void u3h_v_pose(void *visitor, uint32_t frame, uint8_t *animation, uint32_t instance);
void u3h_v_bind(void *visitor, uint32_t instance);
void u3h_v_error(void *visitor, int code);
int u3x_float_equal(uint32_t a, uint32_t b);
uint8_t *u3h_net_art_group(uintptr_t base, uint32_t row, uint32_t column);
uint8_t *u3h_anim_by_sid(uint8_t *group, uint32_t id);
int32_t u3h_skeleton(uint8_t *generator);
uint64_t u3h_call_f32(uintptr_t fn, uint32_t f, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);
}

namespace r2_G51 {
namespace g51 {
namespace remote_pose {

constexpr uint16_t kPlayPose = 0xc, kStorePose = 0xe;
constexpr uintptr_t kPoseMark = 0x18, kPoseTime = 0x1c;
constexpr int kNoStoredPoseFree = 9;

[[gnu::always_inline]] inline bool is_for(const uint8_t *stored, uint32_t time) {
    return u3x_float_equal(rd<uint32_t>(stored, kPoseTime), time) != 0;
}

// Adds the command that plays a stored pose or stores the pose `instance` in it.
[[gnu::always_inline]] inline void add_stored_pose(uint8_t *visitor, uint16_t type, uint32_t instance,
                                                    const uint8_t *stored) {
    u3h_v_ice(visitor, type, instance, rd<uint64_t>(stored, 0x08), rd<uint64_t>(stored, 0x10), rd<uint64_t>(stored, 0x00));
}

}  // namespace remote_pose

// Shows a received pose. It is worked out once and stored; until the other snapshot needs the place, it is played from there.
U3X_FN void snapshot_step(uint8_t *visitor, uint8_t *generator, uint8_t *snap, uint8_t *other, uint32_t instance,
                          int32_t depth, uint32_t group) {
    using namespace remote_pose;
    uint8_t *const a = generator + 0x08, *const b = generator + 0x28;
    const uint32_t time = rd<uint32_t>(snap, 0x04), other_time = rd<uint32_t>(other, 0x04);

    uint8_t *stored = is_for(a, time) ? a : is_for(b, time) ? b : nullptr;
    const bool known = stored != nullptr;
    if (known && !rd<uint8_t>(stored, kPoseMark)) {
        add_stored_pose(visitor, kPlayPose, instance, stored);
        return;
    }
    // a new pose must not take the place of the one that the character is blended with
    if (!known) stored = !is_for(a, other_time) ? a : !is_for(b, other_time) ? b : nullptr;

    u3h_decode(visitor, snap, generator, static_cast<int32_t>(instance), depth);
    if (rd<int32_t>(visitor, 0x154)) return;
    if (!stored) {
        u3h_v_error(visitor, kNoStoredPoseFree);
        return;
    }
    add_stored_pose(visitor, kStorePose, instance, stored);
    if (!known) {
        *reinterpret_cast<uint32_t *>(stored + kPoseTime) = time;
        stored[kPoseMark] = 1;
    } else if (group == 1) {
        stored[kPoseMark] = 0;       // both groups have stored it now: from the next picture on it is played
    }
}

// A character without snapshots stands in its standard animation, or in the resting pose when there is none for it.
U3X_FN void pose_commands(uintptr_t base, uint8_t *visitor, uint8_t *generator, uint32_t first) {
    uint8_t *animations = u3h_net_art_group(base, rd<uint32_t>(generator, 0x60), rd<uint32_t>(generator, 0x2178));
    uint8_t *animation = animations ? u3h_anim_by_sid(animations, rd<uint32_t>(generator, 0x217c)) : nullptr;
    if (animation) {
        const int32_t skeleton = u3h_skeleton(generator);
        if (rd<int32_t>(animation, 0x40) == skeleton) {
            u3h_v_pose(visitor, 0, animation, first);
            return;
        }
        // made for another skeleton: the game converts it to this one
        uint64_t joints = 0, valid = 0;
        const uint64_t converted =
            u3h_call_f32(base + 0xdc4240, 0, reinterpret_cast<uintptr_t>(animation), static_cast<uint32_t>(skeleton),
                         reinterpret_cast<uintptr_t>(&joints), reinterpret_cast<uintptr_t>(&valid));
        if (converted & 0xff) {
            ++ec()[103];
            u3h_v_ice(visitor, remote_pose::kPlayPose, first, joints, 0, valid);
            return;
        }
    }
    u3h_v_bind(visitor, first);
}

}  // namespace g51
}  // namespace r2_G51
