// G47 Part C: the mission-complete message and the HUD line queue (written from spec G47_hud.md, Part C).

extern "C" {
const char *u3x_ms_text(uintptr_t base, uint32_t id);
int u3x_ms_len(const char *a);
int u3x_ms_hud(uintptr_t base, int user, const char *txt, uint32_t type, int32_t level, const uint32_t *ic);
void u3x_mission_done(uintptr_t base, const uint8_t *trk, const int32_t *def);
}

namespace g47c {

// game functions (image offsets)
constexpr uintptr_t FN_TEXT = 0xf32ae0;          // (text system, text id) -> localized text or null

// game data (image offsets)
constexpr uintptr_t TEXT_SYSTEM = 0x17026b8;
constexpr uintptr_t MENU_USER0 = 0x17bd080;
constexpr uintptr_t MENU_USER1 = 0x17bfa10;
constexpr uintptr_t GAME_CLOCK = 0x17b4a90 + 0x114;   // s32, ticks of 1/300 s

// HUD message queue of a menu
constexpr int SLOTS = 4;
constexpr int SLOT_TEXT_SIZE = 0x80;
constexpr uintptr_t QUEUE_START_TIME = 0x26a4;
constexpr uintptr_t QUEUE_TEXTS = 0x26a8;
constexpr uintptr_t QUEUE_PARAMETERS = 0x28a8;
constexpr uintptr_t PARAMETER_SIZE = 0x30;

constexpr uint32_t F_300 = 0x43960000u;

// diagnostic words ms[0..7]
enum { MS_CALLS, MS_CASH_LINES, MS_REWARD_LINES, MS_MARKED, MS_LAST_ID, MS_CASH_PAID, MS_ALREADY_DONE, MS_NOT_QUEUED };

[[gnu::always_inline]] inline uint32_t *ms_words() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x2da0); }

template <typename T> [[gnu::always_inline]] inline void put(uint8_t *p, uintptr_t off, T value) {
    *reinterpret_cast<T *>(p + off) = value;
}

}  // namespace g47c

// the localized text of an id, or the game's fallback text
extern "C" U3X_FN const char *u3x_ms_text(uintptr_t base, uint32_t id) {
    using namespace g47c;
    const uintptr_t text_system = base + TEXT_SYSTEM;
    const char *text = game_call<const char *>(base + FN_TEXT, text_system, id);
    return text ? text : at<const char *>(text_system + 0x10);
}

extern "C" U3X_FN int u3x_ms_len(const char *a) {
    int n = 0;
    while (a[n]) n++;
    return n;
}

// puts a line into the first free slot of the user's HUD message queue; 1 = queued
extern "C" U3X_FN int u3x_ms_hud(uintptr_t base, int user, const char *txt, uint32_t type, int32_t level, const uint32_t *ic) {
    using namespace g47c;
    uint8_t *menu = reinterpret_cast<uint8_t *>(base + (user ? MENU_USER1 : MENU_USER0));
    uint32_t *ms = ms_words();

    const int length = u3x_ms_len(txt);
    int slot = 0;
    if (length < SLOT_TEXT_SIZE)
        while (slot < SLOTS && menu[QUEUE_TEXTS + static_cast<uintptr_t>(SLOT_TEXT_SIZE * slot)]) slot++;
    if (length >= SLOT_TEXT_SIZE || slot == SLOTS) {
        ms[MS_NOT_QUEUED] += 1;
        return 0;
    }

    char *text = reinterpret_cast<char *>(menu + QUEUE_TEXTS + static_cast<uintptr_t>(SLOT_TEXT_SIZE * slot));
    for (int k = 0; k <= length; k++) text[k] = txt[k];

    uint8_t *par = menu + QUEUE_PARAMETERS + PARAMETER_SIZE * static_cast<uintptr_t>(slot);
    put<uint32_t>(par, 0x00, type);
    put<uint64_t>(par, 0x08, 0);
    put<int32_t>(par, 0x10, level);
    put<uint32_t>(par, 0x14, ic[0]);
    put<uint32_t>(par, 0x18, ic[1]);
    put<uint32_t>(par, 0x1c, ic[2]);
    put<uint32_t>(par, 0x20, 0);
    put<uint32_t>(par, 0x24, 0xffffffffu);
    put<uint32_t>(par, 0x28, F_ONE);

    // the first slot starts showing now
    if (slot == 0) put<uint32_t>(menu, QUEUE_START_TIME, f_div(f_from_int(at<int32_t>(base + GAME_CLOCK)), F_300));
    return 1;
}

