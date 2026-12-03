// Uncharted 3 1.02, 3 Dec 2026 (diagnostic): every script "animate" call in our log, with its object and animation.
//
// Two co-op Monastery problems need to know which animations the level's scripts start: the church windows that the
// shield enemies break play their glass sound from the first frame of their 'shatter animation (no sound on PC), and in
// the final cutscene the wounded Drake is to play 'mon-courtyard-finale-npc beside the helicopter (he stays behind on
// PC). Today only a failed call leaves a line ("animate FAILED ..."). The script functions animate and wait-animate
// share one routine; right after it has read its object and animation arguments, a stub prints them: the function, the
// object's name and the animation's name id, with the time. A call is printed when its object's animation (or function)
// differs from the last one printed for that object, so a state that repeats one animation prints it once while a
// change, such as the finale taking over, always shows; at most 20000 lines in all. Nothing else changes. Found by its
// bytes.
#include "u3fix.h"
#include "u3fix_hook.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <mutex>

namespace u3fix {

namespace {

constexpr unsigned kObjects = 4096;
struct Last {
    uint64_t object;   // hash of the object's name (0: free)
    uint64_t call;     // animation and function last printed for it
};
Last g_last[kObjects];
unsigned g_lines = 0;
std::mutex g_lock;
const auto g_start = std::chrono::steady_clock::now();

__attribute__((sysv_abi)) void animate_called(const char *object, uint32_t anim, uint32_t function) {
    char name[81];
    guest_text(object, name, 80);
    uint64_t h = 1469598103934665603ull;
    for (const char *c = name; *c; c++) h = (h ^ static_cast<unsigned char>(*c)) * 1099511628211ull;
    if (!h) h = 1;
    const uint64_t call = uint64_t(anim) << 32 | function;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        if (g_lines >= 20000) return;
        for (unsigned k = 0; k < kObjects; k++) {   // the object's entry (or a free one): print only a change
            Last &e = g_last[(h + k) % kObjects];
            if (e.object && e.object != h) continue;
            if (e.object == h && e.call == call) return;
            e = {h, call};
            break;
        }
        ++g_lines;
    }
    const long long ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - g_start).count();
    std::printf("Uncharted 3 animate: t %lld.%03lld %s object '%s' anim #%08x\n", ms / 1000, ms % 1000,
                function == 0 ? "animate" : function == 1 ? "wait-animate" : "(other)", name, anim);
    std::fflush(stdout);
}

// test rbx,rbx; lea rax,[rbx+8]; lea rcx,["<null>"]; cmovne rcx,rax; mov [rbp-0x1d8],rcx
// (rbx: the object or null; rcx: its name; r15d: the animation's name id; r14d: 0 animate, 1 wait-animate)
constexpr unsigned char kSite[] = {0x48, 0x85, 0xdb, 0x48, 0x8d, 0x43, 0x08, 0x48, 0x8d, 0x0d, 0x00, 0x33, 0x4f,
                                   0x00, 0x48, 0x0f, 0x45, 0xc8, 0x48, 0x89, 0x8d, 0x28, 0xfe, 0xff, 0xff};
constexpr unsigned kStore = 0x12;   // mov [rbp-0x1d8],rcx: 7 bytes, moved into the stub (no rip-relative operand)
constexpr unsigned kStoreLength = 7;

}  // namespace

bool install_animate_log(unsigned char *image, uint64_t size) {
    const uint64_t at = find_unique(image, size, kSite, sizeof kSite);
    if (at == kNotFound) return false;
    unsigned char *stub = stub_page_near(image, size);
    if (!stub) return false;
    unsigned n = 0;
    auto put = [&](std::initializer_list<unsigned char> b) { for (unsigned char ch : b) stub[n++] = ch; };
    // inside the routine the stack is 16-byte aligned; 9 pushes and 0x108 bytes keep it aligned for the call
    put({0x50, 0x57, 0x56, 0x52, 0x51, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53});   // push rax..r11 (9)
    put({0x48, 0x81, 0xec, 0x08, 0x01, 0x00, 0x00});                                     // sub rsp,0x108
    auto xmm = [&](unsigned char op, unsigned x) {   // movdqu [rsp+16x],xmmx (op 0x7f) or back (op 0x6f)
        stub[n++] = 0xf3;
        if (x >= 8) stub[n++] = 0x44;
        put({0x0f, op, static_cast<unsigned char>(0x84 | ((x & 7) << 3)), 0x24});
        const uint32_t disp = 16 * x;
        std::memcpy(stub + n, &disp, 4);
        n += 4;
    };
    for (unsigned x = 0; x < 16; x++) xmm(0x7f, x);
    put({0x48, 0x89, 0xcf});   // mov rdi,rcx (the object's name)
    put({0x44, 0x89, 0xfe});   // mov esi,r15d (the animation)
    put({0x44, 0x89, 0xf2});   // mov edx,r14d (animate or wait-animate)
    put({0x48, 0xb8});         // mov rax, handler
    const uint64_t handler = reinterpret_cast<uint64_t>(&animate_called);
    std::memcpy(stub + n, &handler, 8);
    n += 8;
    put({0xff, 0xd0});         // call rax
    for (unsigned x = 0; x < 16; x++) xmm(0x6f, x);
    put({0x48, 0x81, 0xc4, 0x08, 0x01, 0x00, 0x00});                                     // add rsp,0x108
    put({0x41, 0x5b, 0x41, 0x5a, 0x41, 0x59, 0x41, 0x58, 0x59, 0x5a, 0x5e, 0x5f, 0x58});   // pop r11..rax
    std::memcpy(stub + n, image + at + kStore, kStoreLength);                            // the moved store
    n += kStoreLength;
    put({0xff, 0x25, 0, 0, 0, 0});                                                       // jmp [rip]: back
    const uint64_t back = reinterpret_cast<uint64_t>(image + at + kStore + kStoreLength);
    std::memcpy(stub + n, &back, 8);
    if (!finish_stub(stub) || !jump_to(image, at + kStore, kStoreLength, stub)) return false;
    std::printf("Uncharted 3: script animate calls go to the log (%#llx)\n", static_cast<unsigned long long>(at + kStore));
    std::fflush(stdout);
    return true;
}

}  // namespace u3fix
