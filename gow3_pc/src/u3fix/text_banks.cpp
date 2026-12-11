// Uncharted 3 1.02, 11 Dec 2026: a text bank the multiplayer sync changed (build/main/text1/ps4/<n>.networking, the
// server's networking text: Lab map names, playlists) is loaded again in the running game, as PS3 reads the server's
// text once it is online, instead of asking for a restart.
//
// The game keeps three text databases (objects at 0x17026b8, 0x16ff5a0 and 0x16ff538; its language switch at 0xf31d8d
// loads all three for the new language). A database holds one bank: its extension (char * at +0x20: "networking",
// "common", "subtitles"), the language it has loaded (s32 +0x28, -1 none), its file buffer (+0x18) and that buffer's
// size (s32 +0x34, from the memory settings at boot), a count of readers (+0x40) and its file root (+0x48). Its load
// (0xf32840, (database, language)) returns at once when the language is the one loaded, else reads
// "<root>/build/main/text1/ps4/<n>.<extension>" (n: the language table at 0x1acd198, 0x38 bytes per language, s32 at
// +0x14) whole into the buffer (a file not smaller than the buffer stops the game) and sets +0x28. Its unload
// (0xf32ab0) waits for no readers and sets +0x28 to -1. The reloader runs both on the game's thread that asks for the
// sync's result (the Connecting page), only for the database that holds the changed file, and only when the new file
// fits its buffer and nothing reads the bank right now; otherwise nothing is changed and the sync asks for a restart
// as before. Text a page took from the bank before keeps pointing into the same buffer: as after the game's own
// language switch, pages made afterwards show the new text. Found by the exact bytes at each address (the 1.02 image
// only). UNCHARTED_U3_TEXT_RELOAD=0 leaves the banks alone (a restart reads them).
#include "u3fix.h"
#include "u3fix_hook.h"

#include "../runtime_level_sync.h"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace u3fix {

namespace {

constexpr uint64_t kLoad = 0xf32840;     // (database, language) -> bool
constexpr uint64_t kUnload = 0xf32ab0;   // (database)
constexpr uint64_t kDatabases[] = {0x17026b8, 0x16ff5a0, 0x16ff538};
constexpr uint64_t kLanguages = 0x1acd198;   // 0x38 bytes per language, the file's number at +0x14
constexpr uint64_t kLanguageSize = 0x38, kFileNumber = 0x14;
constexpr int32_t kMostLanguages = 21;   // the language list (+0x4a0 of the same object) ends before entry 21
constexpr uint64_t kExtension = 0x20, kLoaded = 0x28, kBufferSize = 0x34, kReaders = 0x40, kRoot = 0x48;
constexpr char kFolder[] = "build/main/text1/ps4/";

using Load = __attribute__((sysv_abi)) bool (*)(void *, uint32_t);
using Unload = __attribute__((sysv_abi)) void (*)(void *);

struct Site {
    uint64_t at;
    const unsigned char *bytes;
    size_t length;
};
// the load: its frame, the root check, "the language loaded already" (cmp [rbx+0x28], esi), +0x28 = -1, +0x30 = language
constexpr unsigned char kLoadStart[] = {
    0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xe4, 0xe0, 0xff, 0xff, 0xff,
    0x48, 0x81, 0xec, 0xa0, 0x05, 0x00, 0x00, 0x48, 0x89, 0xfb, 0x4c, 0x8d, 0x2d, 0xc3, 0x48, 0x7b, 0x00, 0x49, 0x8b, 0x45,
    0x00, 0x48, 0x89, 0x84, 0x24, 0x80, 0x05, 0x00, 0x00, 0x48, 0x8b, 0x4b, 0x48, 0x48, 0x85, 0xc9, 0x74, 0x28, 0x89, 0x73,
    0x2c, 0x41, 0xb6, 0x01, 0x39, 0x73, 0x28, 0x0f, 0x84, 0xf2, 0x01, 0x00, 0x00, 0xc7, 0x43, 0x28, 0xff, 0xff, 0xff, 0xff,
    0x89, 0x73, 0x30, 0x80, 0x7b, 0x60, 0x00, 0x74};
// the path's parts: the file number [0x1acd198 + language * 0x38 + 0x14], the extension [+0x20], format and folder
constexpr unsigned char kLoadPath[] = {0x89, 0xf0, 0x48, 0x6b, 0xc0, 0x38, 0x48, 0x8d, 0x15, 0xda, 0xa8, 0xb9, 0x00, 0x44,
                                       0x8b, 0x4c, 0x02, 0x14, 0x48, 0x8b, 0x43, 0x20, 0x48, 0x89, 0x04, 0x24, 0x48, 0x8d,
                                       0x15, 0xe0, 0x45, 0x56, 0x00, 0x4c, 0x8d, 0x05, 0xe4, 0x45, 0x56, 0x00};
// the size check: file size against the s32 buffer size at +0x34
constexpr unsigned char kLoadSize[] = {0x48, 0x63, 0x43, 0x34, 0x49, 0x39, 0xc7};
// loaded: +0x28 = +0x30
constexpr unsigned char kLoadDone[] = {0x8b, 0x43, 0x30, 0x89, 0x43, 0x28};
// the unload: wait (1 ms sleeps) while +0x40 is not 0, then +0x28 = -1
constexpr unsigned char kUnloadAll[] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x89, 0xfb, 0xeb, 0x0f, 0x0f,
                                        0x1f, 0x44, 0x00, 0x00, 0xbf, 0xe8, 0x03, 0x00, 0x00, 0xe8, 0x36, 0x9f,
                                        0x46, 0x00, 0x48, 0x83, 0x7b, 0x40, 0x00, 0x75, 0xef, 0xc7, 0x43, 0x28,
                                        0xff, 0xff, 0xff, 0xff, 0x48, 0x83, 0xc4, 0x08, 0x5b, 0x5d, 0xc3};
// the language switch loads the three databases: lea rdi, 0x17026b8 / 0x16ff5a0 / 0x16ff538; mov esi, r15d; call load
constexpr unsigned char kSwitch[] = {0x48, 0x8d, 0x3d, 0x24, 0x09, 0x7d, 0x00, 0x44, 0x89, 0xfe, 0xe8, 0xa4, 0x0a, 0x00, 0x00,
                                     0x48, 0x8d, 0x3d, 0xfd, 0xd7, 0x7c, 0x00, 0x44, 0x89, 0xfe, 0xe8, 0x95, 0x0a, 0x00, 0x00,
                                     0x48, 0x8d, 0x3d, 0x86, 0xd7, 0x7c, 0x00, 0x44, 0x89, 0xfe, 0xe8, 0x86, 0x0a, 0x00, 0x00};
const Site kSites[] = {
    {kLoad, kLoadStart, sizeof kLoadStart},  {0xf328b1, kLoadPath, sizeof kLoadPath}, {0xf329a9, kLoadSize, sizeof kLoadSize},
    {0xf32a75, kLoadDone, sizeof kLoadDone}, {kUnload, kUnloadAll, sizeof kUnloadAll}, {0xf31d8d, kSwitch, sizeof kSwitch},
};

unsigned char *g_image = nullptr;
std::string g_unavailable = "not installed";

template <typename T> T &at(unsigned char *base, uint64_t offset) { return *reinterpret_cast<T *>(base + offset); }

std::string lower(std::string s) {
    for (char &c : s) c = c == '\\' ? '/' : (char)std::tolower((unsigned char)c);
    return s;
}

// The reloader (runtime_level_sync.h, TextReloader): every check first, then the game's unload and load.
bool reload(int game, const std::string &rel, uint64_t size, std::string &why) {
    if (game != 3 || !g_image) {
        why = "not Uncharted 3";
        return false;
    }
    // <...>/build/main/text1/ps4/<n>.<extension>
    const std::string k = lower(rel);
    const size_t folder = k.rfind(kFolder);
    const size_t dot = k.find_last_of('.');
    if (folder == std::string::npos || dot == std::string::npos || dot <= folder + sizeof kFolder - 1) {
        why = "not a file of the game's text folder";
        return false;
    }
    const std::string number = k.substr(folder + sizeof kFolder - 1, dot - folder - (sizeof kFolder - 1));
    const std::string extension = k.substr(dot + 1);
    if (number.empty() || number.size() > 4 || number.find_first_not_of("0123456789") != std::string::npos) {
        why = "not a language's text bank";
        return false;
    }
    const int32_t file = std::stoi(number);
    bool known = false;
    for (uint64_t d : kDatabases) {
        unsigned char *db = g_image + d;
        const char *ext = at<const char *>(db, kExtension);
        if (!ext || lower(ext) != extension) continue;
        known = true;
        const int32_t language = at<int32_t>(db, kLoaded);
        if (language < 0) continue;   // nothing loaded: its next load reads the new file
        if (language >= kMostLanguages) {
            why = "the " + extension + " text database holds an unknown language";
            return false;
        }
        if (at<int32_t>(g_image, kLanguages + uint64_t(language) * kLanguageSize + kFileNumber) != file) continue;   // another
        const int32_t buffer = at<int32_t>(db, kBufferSize);
        if (size == 0 || buffer <= 0 || size >= uint64_t(buffer)) {
            why = "the new bank (" + std::to_string(size) + " bytes) does not fit the game's buffer (" + std::to_string(buffer) +
                  " bytes)";
            return false;
        }
        if (!at<void *>(db, kRoot)) {
            why = "the " + extension + " text database has no file root";
            return false;
        }
        if (at<uint64_t>(db, kReaders) != 0) {
            why = "the " + extension + " text bank is being read";
            return false;
        }
        reinterpret_cast<Unload>(g_image + kUnload)(db);
        reinterpret_cast<Load>(g_image + kLoad)(db, uint32_t(language));
        if (at<int32_t>(db, kLoaded) != language) {
            why = "the game's text database did not load it again";
            return false;
        }
        std::printf("Uncharted 3: text bank %s.%s loaded again from the sync's new file (%llu bytes)\n", number.c_str(),
                    extension.c_str(), static_cast<unsigned long long>(size));
        std::fflush(stdout);
    }
    if (!known) {
        why = "no text database of the game holds ." + extension + " banks";
        return false;
    }
    return true;
}

}  // namespace

bool install_text_banks(unsigned char *image, uint64_t size) {
    g_image = nullptr;
    g_unavailable = "not the Uncharted 3 1.02 image";
    if (!image || size < kLanguages + kMostLanguages * kLanguageSize) return false;
    uint64_t differ = kNotFound;
    unsigned same = 0;
    for (const Site &s : kSites) {
        if (s.at + s.length <= size && std::memcmp(image + s.at, s.bytes, s.length) == 0) ++same;
        else if (differ == kNotFound) differ = s.at;
    }
    if (!same) return false;   // another game's image: no line
    auto refuse = [](const std::string &why) {
        g_unavailable = why;
        std::printf("Uncharted 3: the level sync's text bank reload is off: %s\n", why.c_str());
        std::fflush(stdout);
        return false;
    };
    if (differ != kNotFound) {
        char where[24];
        std::snprintf(where, sizeof where, "%#llx", static_cast<unsigned long long>(differ));
        return refuse(std::string("the game's bytes at ") + where + " differ from the expected ones");
    }
    if (switched_off("UNCHARTED_U3_TEXT_RELOAD")) return refuse("UNCHARTED_U3_TEXT_RELOAD=0");
    g_image = image;
    g_unavailable.clear();
    std::printf("Uncharted 3: a text bank the multiplayer sync changes is loaded again in the running game\n");
    std::fflush(stdout);
    return true;
}

TextBankReloader text_bank_reloader() { return g_image ? reload : nullptr; }
const char *text_bank_unavailable() { return g_unavailable.c_str(); }

void text_banks_sites(void (*each)(uint64_t at, const unsigned char *bytes, size_t length)) {
    for (const Site &site : kSites) each(site.at, site.bytes, site.length);
}

}  // namespace u3fix
