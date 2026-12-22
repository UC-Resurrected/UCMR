// G55 part A: the gradient box behind a tab (menu item type 0x2d), written from spec G55 part A.

extern "C" uint32_t u3h_h13_mode(void);
extern "C" uint32_t *u3h_w03_diag(void);

extern "C" uint64_t u3x_gradient_texture(uintptr_t base);
extern "C" void u3x_box_quad(uintptr_t base, uint64_t context, uint64_t texture, const uint8_t *item, uint32_t x,
                             uint32_t y, uint32_t argb);
extern "C" int u3x_box_item(uintptr_t base, const uint64_t *r);

namespace g55a {

constexpr uintptr_t IMAGE_DIRECTORY = 0x1b24bc8;   // pointer to the UI image directory
constexpr uintptr_t FN_TEXTURE = 0x11b89b0;        // (key, index) -> texture handle
constexpr uintptr_t FN_QUAD = 0xe42310;            // quad draw
constexpr uint32_t GRADIENT_IMAGE = 0x6e9d9193u;

constexpr uint32_t F_INV255 = 0x3b808081u, 
                   F_HALF = 0x3f000000u;

// diagnostic slots: d[k] and ec[164 + k]
enum { SEEN, OFF, REFUSED, QUADS, NO_TEXTURE, LAST_COLOUR, LAST_POSITION, LAST_FLAGS };

[[gnu::always_inline]] inline uint32_t *ec() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450); }
[[gnu::always_inline]] inline void count(int k) {
    u3h_w03_diag()[k] += 1;
    ec()[164 + k] += 1;
}
[[gnu::always_inline]] inline void note(int k, uint32_t v) {
    u3h_w03_diag()[k] = v;
    ec()[164 + k] = v;
}

// a game function with up to three integer arguments, through the call block
U3X_FN uint64_t call(uintptr_t fn, uint64_t a, uint64_t b, uint64_t c) {
    GameCall g;
    uint64_t *q = reinterpret_cast<uint64_t *>(&g);
    for (uint32_t k = 0; k < sizeof(g) / 8; ++k) q[k] = 0;
    g.fn = fn;
    g.i[0] = a;
    g.i[1] = b;
    g.i[2] = c;
    return u3x_k26_call(&g);
}

// index of the gradient image in the class-0 image table, 0xffffffff when it cannot be found
U3X_FN uint32_t gradient_index(uintptr_t base) {
    const void *directory = at<const void *>(base + IMAGE_DIRECTORY);
    if (!ptr_ok(directory)) return 0xffffffffu;
    const void *table = rd<const void *>(directory, 0x20);
    if (!ptr_ok(table)) return 0xffffffffu;
    const uint32_t n = rd<uint16_t>(table, 2);
    if (n < 1 || n > 4095) return 0xffffffffu;
    const void *entries = rd<const void *>(table, 8);
    if (!ptr_ok(entries)) return 0xffffffffu;
    for (uint32_t k = 0; k < n; ++k)
        if (rd<uint32_t>(entries, k * 0x28 + 8) == GRADIENT_IMAGE) return k;
    return 0xffffffffu;
}

// one colour byte as a 0..1 float word
[[gnu::always_inline]] inline uint32_t unit(uint32_t colour, int shift) {
    return f_mul(f_from_int(static_cast<int32_t>((colour >> shift) & 0xff)), F_INV255);
}

// where an item of size `size` goes in a span, by alignment (0 start, 2 end, else centre)
[[gnu::always_inline]] inline uint32_t place(int32_t align, uint32_t start, uint32_t span, uint32_t size) {
    if (align == 2) return f_sub(f_add(start, span), size);
    if (align == 0) return start;
    return f_add(f_mul(f_sub(span, size), F_HALF), start);
}

}  // namespace g55a

U3X_FN uint64_t u3x_gradient_texture(uintptr_t base) {
    using namespace g55a;
    return call(base + FN_TEXTURE, GRADIENT_IMAGE, gradient_index(base), 0);
}

U3X_FN void u3x_box_quad(uintptr_t base, uint64_t context, uint64_t texture, const uint8_t *item, uint32_t x,
                         uint32_t y, uint32_t argb) {
    using namespace g55a;
    const uint32_t flags = rd<uint32_t>(item, 0x10);
    const uint32_t tint = rd<uint32_t>(item, 0x24);

    // the colour times the item colour, byte by byte (product >> 8)
    uint32_t colour = 0;
    for (int shift = 0; shift < 32; shift += 8)
        colour |= ((((argb >> shift) & 0xff) * ((tint >> shift) & 0xff)) >> 8) << shift;
    uint32_t rgba[4] = {unit(colour, 16), unit(colour, 8), unit(colour, 0), unit(colour, 24)};

    const uint32_t x1 = f_add(x, rd<uint32_t>(item, 0x3c));
    const uint32_t y1 = f_add(y, rd<uint32_t>(item, 0x40));
    const uint32_t turn = (flags | (flags >> 24)) & 3;

    alignas(16) uint64_t context_block[6];
    alignas(16) uint64_t texture_block[4];
    alignas(16) uint32_t vertices[68];
    for (int k = 0; k < 6; ++k) context_block[k] = 0;
    for (int k = 0; k < 4; ++k) texture_block[k] = 0;
    for (int k = 0; k < 68; ++k) vertices[k] = 0;
    context_block[0] = context;
    texture_block[0] = texture;

    if (u3h_h13_mode() == 3) {   // experiment: opaque magenta, no texture
        rgba[0] = F_ONE;
        rgba[1] = 0;
        rgba[2] = F_ONE;
        rgba[3] = F_ONE;
        texture_block[0] = 0;
    }

    // corners clockwise from the top left; the texture's unit square in the same order, turned by `turn`
    for (uint32_t k = 0; k < 4; ++k) {
        uint32_t *v = vertices + 16 * k;
        const uint32_t t = (turn + k) & 3;
        v[0] = ((k + 1) & 2) ? x1 : x;
        v[1] = (k & 2) ? y1 : y;
        v[3] = ((t + 1) & 2) ? F_ONE : 0;
        v[4] = (t & 2) ? F_ONE : 0;
        for (int c = 0; c < 4; ++c) {
            v[8 + c] = rgba[c];
            v[12 + c] = F_ONE;
        }
    }

    call(base + FN_QUAD, reinterpret_cast<uint64_t>(context_block), reinterpret_cast<uint64_t>(texture_block),
         reinterpret_cast<uint64_t>(vertices));

    count(QUADS);
    note(LAST_COLOUR, colour);
    note(LAST_POSITION, (static_cast<uint32_t>(f_to_int(x)) & 0xffff) | (static_cast<uint32_t>(f_to_int(y)) << 16));
    note(LAST_FLAGS, flags);
}

