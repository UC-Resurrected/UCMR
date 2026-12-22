// G50: the entry points of the anim state decoder (written from spec/G50_anim_decoder.md).

extern "C" {
uint8_t *u3h_ext(void);
void u3h_decode(void *visitor, uint8_t *snapshot, uint8_t *generator, int32_t a4, int32_t a5);
int32_t u3h_pick_snapshot(uintptr_t base, uint8_t *generator, uint32_t *blend);
uint64_t u3h_call_f32(uintptr_t fn, uint32_t f0, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3);
uint32_t u3h_anim_pack(uintptr_t base, uint8_t *msg, uint8_t *stream, uint8_t *actor, uint8_t **tabs);
uint32_t *u3h_repl_error(void);
void u3h_repl_loop(uintptr_t base, uint8_t *actor, uint8_t **tabs, uint8_t *msg, uint32_t bits);
uint32_t u3x_v_frames(const uint8_t *anim);
void u3x_v_push(void *visitor, uint32_t phase, uint8_t *anim);
void u3x_v_pose(void *visitor, uint32_t frame, uint8_t *anim, uint32_t index);
void u3x_v_bind(void *visitor, uint32_t index);
void u3x_v_sample(void *visitor, uint32_t phase, uint8_t *anim, uint32_t depth);

void u3x_apply_decode(uintptr_t base, const uint64_t *regs);
int u3x_blended_locator(uintptr_t base, uint64_t *regs);
void u3x_npc_bits(uintptr_t base, const uint64_t *regs);
void u3x_v_error(void *visitor, int code);
void u3x_v_anim(void *visitor, uint32_t phase, uint8_t *anim, uint32_t depth);
void u3x_v_sub3(void *visitor, uint32_t depth);
}

namespace g50 {

// the shared visitor record (spec 3.2)
struct alignas(16) Visitor {
    uint8_t frame[0x60];
    uint8_t locators[4][0x30];   // each: scale, rotation, translation (16 bytes each)
    uint64_t base;
    uint8_t *entries;
    uint8_t *commands;
    int32_t instance_base;
    int32_t depth_base;
    uint32_t attach_id;
    uint32_t key;
    uint32_t channel;
    uint8_t abort;
    uint8_t active;
    int32_t kind;
    int32_t error;
};
static_assert(sizeof(Visitor) == 0x160);
static_assert(__builtin_offsetof(Visitor, base) == 0x120);
static_assert(__builtin_offsetof(Visitor, channel) == 0x148);
static_assert(__builtin_offsetof(Visitor, abort) == 0x14c);
static_assert(__builtin_offsetof(Visitor, kind) == 0x150);
static_assert(__builtin_offsetof(Visitor, error) == 0x154);

// the bit stream block the packer writes through
struct alignas(16) PackBlock {
    uint8_t *buffer;
    uint32_t position;
    uint32_t capacity;
};

struct alignas(16) Locator {
    uint8_t b[0x30];   // position, rotation, 16 zero bytes
};

constexpr uint32_t SNAPSHOT_SIZE = 0x3f0, SNAPSHOT_COUNT = 6, SNAPSHOTS_AT = 0xb0;
constexpr uint32_t ENTRY_AREA_AT = 0x10, ENTRY_AREA_SIZE = 0x214;
constexpr uint32_t TABS_AT = 0x68;

inline uint32_t *ec() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450); }

// frame of a phase: phase * (frames - 1), the subtraction first
inline uint32_t frame_of_phase(uint32_t phase, const uint8_t *anim) {
    return f_mul(phase, f_sub(f_from_int(static_cast<int32_t>(u3x_v_frames(anim))), F_ONE));
}

inline void zero_bytes(uint8_t *p, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) p[i] = 0;
}

// the visitor's first locator as {position, rotation, zero}
inline void take_first_locator(const Visitor *v, Locator *out) {
    const uint8_t *rotation = v->locators[0] + 0x10, *translation = v->locators[0] + 0x20;
    for (uint32_t i = 0; i < 0x10; ++i) {
        out->b[i] = translation[i];
        out->b[0x10 + i] = rotation[i];
        out->b[0x20 + i] = 0;
    }
}

inline void start_visitor(Visitor *v, uintptr_t base, int32_t kind, uint8_t *entries, uint32_t channel) {
    v->base = base;
    v->kind = kind;
    v->error = 0;
    v->entries = entries;
    v->commands = nullptr;
    v->channel = channel;
}

}  // namespace g50

extern "C" U3X_FN void u3x_v_error(void *visitor, int code) {
    g50::Visitor *v = static_cast<g50::Visitor *>(visitor);
    if (v->error) return;   // only the first error counts
    v->error = code;
    if (code == 12) g50::ec()[104] += 1;
    else g50::ec()[82] = static_cast<uint32_t>(code);
}

extern "C" U3X_FN void u3x_v_anim(void *visitor, uint32_t phase, uint8_t *anim, uint32_t depth) {
    g50::Visitor *v = static_cast<g50::Visitor *>(visitor);
    if (v->kind == 0) {
        u3x_v_push(v, phase, anim);
    } else if (v->kind == 1) {
        if (depth + static_cast<uint32_t>(v->depth_base) > 6) { u3x_v_error(v, 6); return; }
        const uint32_t index = depth + static_cast<uint32_t>(v->instance_base);
        if (!anim) u3x_v_bind(v, index);
        else u3x_v_pose(v, g50::frame_of_phase(phase, anim), anim, index);
    } else {
        u3x_v_sample(v, phase, anim, depth);
    }
}

extern "C" U3X_FN void u3x_v_sub3(void *visitor, uint32_t depth) {
    g50::Visitor *v = static_cast<g50::Visitor *>(visitor);
    if (v->kind != 1) return;
    if (depth + static_cast<uint32_t>(v->depth_base) > 6) u3x_v_error(v, 6);
    else u3x_v_bind(v, depth + static_cast<uint32_t>(v->instance_base));
}

extern "C" U3X_FN void u3x_apply_decode(uintptr_t base, const uint64_t *regs) {
    using namespace g50;
    if (ec()[0] & 0x200) return;
    uint8_t *generator = reinterpret_cast<uint8_t *>(regs[4]);
    const uint64_t offset = regs[3];
    if (!generator || offset >= SNAPSHOT_COUNT * SNAPSHOT_SIZE) return;
    uint8_t *snapshot = generator + SNAPSHOTS_AT + offset;
    ec()[80] += 1;

    Visitor v;
    start_visitor(&v, base, 0, snapshot + ENTRY_AREA_AT, 0);
    u3h_decode(&v, snapshot, generator, 0, 0);
    if (v.error) {
        if (v.error != 12) ec()[81] += 1;
        zero_bytes(snapshot + ENTRY_AREA_AT, ENTRY_AREA_SIZE);
    }
    ec()[83] = rd<uint32_t>(snapshot, 0x220);
}

extern "C" U3X_FN int u3x_blended_locator(uintptr_t base, uint64_t *regs) {
    using namespace g50;
    if (ec()[0] & 0x200) return 0;
    uint8_t *out = reinterpret_cast<uint8_t *>(regs[4]);
    uint8_t *generator = reinterpret_cast<uint8_t *>(regs[5]);
    const uint32_t channel = static_cast<uint32_t>(regs[6]);
    if (!out || !generator) return 0;
    ec()[86] += 1;

    uint32_t blend;
    const int32_t index = u3h_pick_snapshot(base, generator, &blend);
    if (index == -1) {   // nothing to blend: zero position, identity rotation
        uint32_t *words = reinterpret_cast<uint32_t *>(out);
        for (int i = 0; i < 7; ++i) words[i] = 0;
        words[7] = F_ONE;
        regs[8] = reinterpret_cast<uint64_t>(out);
        return 1;
    }
    uint8_t *first = generator + SNAPSHOTS_AT + static_cast<int64_t>(index) * static_cast<int64_t>(SNAPSHOT_SIZE);
    uint8_t *second = first + SNAPSHOT_SIZE;

    Visitor v;
    Locator a, b, result;
    start_visitor(&v, base, 2, nullptr, channel);
    u3h_decode(&v, first, generator, 0, 0);
    take_first_locator(&v, &a);
    if (!v.error) u3h_decode(&v, second, generator, 1, 1);
    if (v.error) {
        ec()[87] += 1;
        if (v.error != 12) ec()[81] += 1;
        return 0;
    }
    take_first_locator(&v, &b);
    u3h_call_f32(base + 0xfd3c60, blend, reinterpret_cast<uint64_t>(&result), reinterpret_cast<uint64_t>(&a),
                 reinterpret_cast<uint64_t>(&b), 0);
    for (uint32_t i = 0; i < 0x20; ++i) out[i] = result.b[i];
    regs[8] = reinterpret_cast<uint64_t>(out);
    return 1;
}

extern "C" U3X_FN void u3x_npc_bits(uintptr_t base, const uint64_t *regs) {
    using namespace g50;
    uint8_t *message = reinterpret_cast<uint8_t *>(regs[4]);
    uint8_t *npc = reinterpret_cast<uint8_t *>(regs[0]);
    uint8_t *holder = reinterpret_cast<uint8_t *>(regs[13]);
    if (!message) return;
    uint32_t bits = 0;
    if (!(ec()[0] & 0x800) && npc && holder) {
        uint8_t **tabs = reinterpret_cast<uint8_t **>(holder + TABS_AT);
        ec()[90] += 1;
        zero_bytes(message + 0x18, 300);
        PackBlock block;
        block.buffer = message + 0x18;
        block.position = 0;
        block.capacity = 300 * 8;
        *u3h_repl_error() = 0;
        bits = u3h_anim_pack(base, message, reinterpret_cast<uint8_t *>(&block), npc, tabs);
        if (*u3h_repl_error()) {
            ec()[92] += 1;
            bits = 0;
        }
        ec()[91] = bits;
        u3h_repl_loop(base, npc, tabs, message, bits);
    }
    *reinterpret_cast<uint32_t *>(message + 0x144) = bits;   // the word the replaced instruction stored
}
