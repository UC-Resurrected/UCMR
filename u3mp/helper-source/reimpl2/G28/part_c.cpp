// G28 part C: stat bars, the viewed-profile object, deleting a LAN profile.
// Written from spec G28_medals_records.md (sections 3.7 to 3.13, 4.12 to 4.15).

extern "C" {
uint8_t *u3x_sym_table(void *s, uint32_t id);
uint8_t *u3h_player_profile(uintptr_t base);
void u3h_show_dialog(uintptr_t base, void *s, uint32_t body, uint32_t title, uint32_t action, int32_t buttons,
                     uint32_t extra, uint32_t close);
uint32_t u3h_active_page(uintptr_t base);
int u3h_show(uintptr_t base, void *s, uint32_t page, int silent);
uint8_t *u3h_lg_rec(uintptr_t base, void *s, uint8_t *p);
void *u3h_i05_state(void);
int u3x_same_player(const uint8_t *selected, const uint8_t *id);
void u3x_remove_name(uint8_t *names, uint32_t count, uint32_t index, uint32_t bytes);
unsigned u3_mp_path(char *out, uint32_t slot, int coop, int tmp);
int u3h_profiles_save(void *s, const void *store);
void u3h_ol_profile_deleted(void *s, uint32_t index, uint32_t count);
void u3h_j01_filled(int own);

int u3x_i02_bar(uintptr_t base, const uint64_t *r, uint32_t *counters);
void u3x_stats_defaults(uintptr_t base, void *s, uint8_t *object);
void u3x_view_stats(uintptr_t base, void *s, uint8_t *object, uint32_t *counters);
void u3x_lan_delete_profile(uintptr_t base, void *s, uint32_t action);
}

namespace g28c {

// image offsets
constexpr uintptr_t IMG_RECORD_DEFAULTS = 0x662812; // 8 entries of 12 bytes inside the game's code
constexpr uintptr_t IMG_VIEWED_PROFILE = 0x17c3568;
constexpr uintptr_t IMG_SELECTED_ID = 0x17c3871;
constexpr uintptr_t IMG_OWN_ID = 0x17d6010;
constexpr uintptr_t IMG_LAN_ROW = 0x1b6a400;

constexpr uint32_t PAGE_CARD = 0x83f24f04u;
constexpr uint32_t ACTION_ASK = 0x6d6ad418u;

constexpr uint32_t RECORD_AT = 0x248;     // the multiplayer record inside a profile object
constexpr uint32_t RECORD_BYTES = 0x2828;
constexpr uint32_t LOAD_STATE_AT = 0x7ae8;
constexpr uint32_t STORE_AT = 0x78;       // the LAN profile store inside the state object
constexpr uint32_t STORE_BYTES = 0x210;

struct [[gnu::packed]] Word { uint32_t v; };   // a 32-bit word at any alignment

struct alignas(16) Quad { uint32_t f[4]; };    // four float patterns for the rectangle draw

template <typename T> [[gnu::always_inline]] inline T &field(void *p, uintptr_t off) {
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(p) + off);
}

U3X_FN void copy_bytes(uint8_t *to, const uint8_t *from, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        to[i] = from[i];
        __asm__ volatile("");   // keeps this a plain loop (no library call)
    }
}

U3X_FN void clear_bytes(uint8_t *to, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        to[i] = 0;
        __asm__ volatile("");
    }
}

// "empty the file of slot": open for writing with truncation, close again
U3X_FN void empty_file(void *s, uint32_t slot, int coop) {
    char path[64];
    u3_mp_path(path, slot, coop, 0);
    const auto open = rd<int64_t (*)(const char *, int, int)>(s, 32);
    const int64_t handle = open(path, 0x601, 0x180);
    if (handle >= 0) rd<int64_t (*)(int)>(s, 56)(static_cast<int>(handle));
}

// the files of one kind move down one slot over the deleted one; n = profiles left
U3X_FN void shift_files(void *s, uint32_t index, uint32_t n, int coop) {
    for (uint32_t slot = index + 1; slot <= n; slot++) {
        empty_file(s, slot, coop);
        char from[64], to[64];
        u3_mp_path(from, slot + 1, coop, 0);
        u3_mp_path(to, slot, coop, 0);
        rd<int64_t (*)(const char *, const char *)>(s, 64)(from, to);
    }
    empty_file(s, n + 1, coop);
}

}  // namespace g28c


// 4.13: makes the multiplayer record inside the object a fresh one (the load state is not touched).
extern "C" U3X_FN void u3x_stats_defaults(uintptr_t base, void *s, uint8_t *object) {
    using namespace g28c;
    clear_bytes(object + RECORD_AT + 4, RECORD_BYTES - 4);
    if (const uint8_t *value = u3x_sym_table(s, 0xc27df04cu)) field<uint32_t>(object, 0x74c) = rd<uint32_t>(value, 0);
    field<uint32_t>(object, RECORD_AT) = 0x56;
    // the eight default words, as the game's own code holds them: 4 code bytes, s32 offset, u32 value
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(base + IMG_RECORD_DEFAULTS);
    for (int k = 0; k < 8; k++, entry += 12) {
        const int32_t offset = static_cast<int32_t>(rd<Word>(entry, 4).v);
        reinterpret_cast<Word *>(object + offset)->v = rd<Word>(entry, 8).v;
    }
}

// 4.14: installs the helper's profile object as the viewed profile, shows the player card and fills the object.
extern "C" U3X_FN void u3x_view_stats(uintptr_t base, void *s, uint8_t *object, uint32_t *counters) {
    using namespace g28c;
    if (ext_eb()[1] & 0x80000u) {
        u3h_show(base, s, PAGE_CARD, 0);
        return;
    }
    uint8_t *&viewed = at<uint8_t *>(base + IMG_VIEWED_PROFILE);
    if (!viewed) {
        viewed = object;
        counters[0] += 1;
    }

    // whose card the party list click meant; void when the selection changed since
    uint8_t *mark = static_cast<uint8_t *>(u3h_i05_state());
    const uint8_t *selected = reinterpret_cast<const uint8_t *>(base + IMG_SELECTED_ID);
    uint32_t who = mark[0];
    mark[0] = 0;
    for (uint32_t i = 0; i < 0x24; i++)
        if (selected[i] != mark[1 + i]) { who = 0; break; }

    u3h_show(base, s, PAGE_CARD, 0);
    if (viewed != object) {   // the game shows another object: nothing to fill
        counters[3] += 1;
        return;
    }

    uint8_t *profile = u3h_player_profile(base);
    bool own = who == 1;
    if (who == 0)
        own = u3x_same_player(selected, reinterpret_cast<const uint8_t *>(base + IMG_OWN_ID)) != 0 ||
              (profile && u3x_same_player(selected, profile + 0x7ac0) != 0);
    const bool copied = own && profile;
    if (copied) {
        copy_bytes(object + RECORD_AT, u3h_lg_rec(base, s, profile), RECORD_BYTES);
        counters[1] += 1;
    } else {
        u3x_stats_defaults(base, s, object);
        counters[2] += 1;
    }
    field<uint32_t>(object, LOAD_STATE_AT) = 3;
    u3h_j01_filled(copied ? 1 : 0);
}

// 4.15: the Delete Profile question and the removal of the selected LAN profile with its files.
extern "C" U3X_FN void u3x_lan_delete_profile(uintptr_t base, void *s, uint32_t action) {
    using namespace g28c;
    uint32_t *ea = ext_ea();
    if (ea[0] & 2u) return;
    uint32_t &row = at<uint32_t>(base + IMG_LAN_ROW);
    if (action == ACTION_ASK) {
        if (row) {
            u3h_show_dialog(base, s, 0x1e01f666u, 0x0260a263u, 0xda18d7d3u, 0x075bc82d, 0xf99fbf09u, 0);
            ea[8] += 1;
        }
        return;
    }
    if (!row) return;
    const uint32_t picked = row;
    const uint32_t index = picked - 1;
    uint8_t *store = static_cast<uint8_t *>(s) + STORE_AT;
    const uint32_t count = rd<uint32_t>(store, 8);
    if (index < count) {
        uint8_t copy[STORE_BYTES];
        copy_bytes(copy, store, STORE_BYTES);
        u3x_remove_name(copy + 0x10, count, index, 64);
        const uint32_t left = count - 1;
        field<uint32_t>(copy, 8) = left;
        field<uint32_t>(copy, 0xc) = 0;
        if (!u3h_profiles_save(s, copy)) {
            field<uint32_t>(s, 0x50) = 4;
            return;
        }
        copy_bytes(store, copy, STORE_BYTES);
        shift_files(s, index, left, 0);
        shift_files(s, index, left, 1);
        u3h_ol_profile_deleted(s, index, left);
        ea[9] += 1;
        ea[10] = picked;
    }
    row = 0;
}
