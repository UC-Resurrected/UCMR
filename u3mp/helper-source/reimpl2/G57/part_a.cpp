// G57 part A: the emblem compositor (written from spec G57_emblem_compositor.md, sections 4.1, 4.2 and 4.5).
// u3x_emb_render draws the four layers of the manager's current emblem into a pixel buffer and makes it
// the texture of one emblem record; u3x_emb_pass runs it for the two record slots.

// ---- other groups and the C part (spec 2.2)
extern "C" void *u3h_emb_alloc(uintptr_t b, uint64_t n);
extern "C" void u3h_emb_free(uintptr_t b, void *p);
extern "C" int u3h_emb_dds(uintptr_t b, const char *name, void *dds);
extern "C" void u3h_emb_quad(uint8_t *pix, uint32_t size, const void *dds, const uint32_t *uv, const void *mask_dds, const uint32_t *c16);
extern "C" void u3h_emb_decal(uint8_t *pix, uint32_t size, const void *dds, const uint32_t *q, const uint32_t *c16);
extern "C" int u3h_emb_texcreate(uintptr_t b, void *rec, const uint8_t *pix, uint32_t size);
extern "C" uint32_t u3h_sincos(uint32_t x, uint32_t cosine);
extern "C" uint32_t u3h_h16q16(uint32_t f);
extern "C" int u3h_emb_is_record(uint64_t p);
extern "C" uint8_t *u3h_emb_records(uint8_t **flag);
extern "C" uint8_t *u3x_emb_rec_slot(uintptr_t b, uint32_t sl);
extern "C" uint32_t u3x_emb_size(uintptr_t b);

// ---- delivered here
extern "C" void u3x_emb_render(uintptr_t b, void *s, uint32_t sl, void *rec, uint32_t size);
extern "C" void u3x_emb_pass(uintptr_t b, void *s);
extern "C" void u3x_emb_layer_uv(uint32_t *uv, uint32_t s, uint32_t cs, uint32_t sn);
extern "C" void u3x_emb_drip_quad(uint32_t *q, const uint8_t *point, uint32_t grid, uint32_t s, uint32_t cs, uint32_t sn, uint32_t half);

namespace g57a {

constexpr uintptr_t MANAGER = 0x17c3440;        // the emblem manager

constexpr uint32_t F_SIXTEENTH = 0x3d800000u;

constexpr int KEY_BYTES = 40;

// G56's decoded-texture block (88 bytes); only the file pointer is ours to look at
struct Decoded {
    void *file;
    uint64_t rest[10];
};

// what planning keeps of one layer
struct Layer {
    uint32_t red, green, blue;   // palette entry, f32 patterns
    uint32_t scale, angle;       // f32 patterns
    const uint8_t *data;         // where this layer's 8 bytes were read (chosen once, at the start of its planning)
    uint8_t *texture;            // texture info block of the layer's icon, or null
    const uint8_t *decals;       // the icon's decal set, or null
    uint32_t plan;               // 0 not drawn, 1 drawn, 3 drawn with drips
};

[[gnu::always_inline]] inline uint32_t *ec() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450); }

U3X_FN void plan_layer(uintptr_t b, void *s, uint32_t sl, uint32_t n, Layer &l, uint8_t *&mask_info, uint8_t *&drips_info);   // block emblem-look

// spec 4.2 "Layers": one planned layer into the pixels; false when one of its files could not be loaded
U3X_FN bool draw_layer(uintptr_t b, uint32_t sl, uint8_t *pix, uint32_t size, const Layer &l, Decoded &mask, Decoded &drips,
                       const uint8_t *mask_info, const uint8_t *drips_info) {
    Decoded t;
    t.file = nullptr;
    if (!u3h_emb_dds(b, reinterpret_cast<const char *>(l.texture + 0x20), &t)) return false;
    if (sl == 1 && !mask.file && !u3h_emb_dds(b, reinterpret_cast<const char *>(mask_info + 0x20), &mask)) {
        u3h_emb_free(b, t.file);
        return false;
    }

    const uint32_t cs = u3h_sincos(l.angle, 1);
    const uint32_t sn = u3h_sincos(l.angle, 0);
    uint32_t uv[8];
    u3x_emb_layer_uv(uv, l.scale, cs, sn);
    uint32_t c16[3];
    c16[0] = u3h_h16q16(l.blue);
    c16[1] = u3h_h16q16(l.green);
    c16[2] = u3h_h16q16(l.red);
    u3h_emb_quad(pix, size, &t, uv, sl == 1 ? &mask : nullptr, c16);
    u3h_emb_free(b, t.file);

    if (!(l.plan & 2)) return true;
    if (!drips.file && !u3h_emb_dds(b, reinterpret_cast<const char *>(drips_info + 0x20), &drips)) return false;
    const int32_t count = rd<int32_t>(l.decals, 4);
    const uint8_t *points = rd<const uint8_t *>(l.decals, 8);
    const uint32_t grid = f_from_int(rd<int32_t>(l.decals, 0));
    const uint32_t half = f_madd(l.scale, F_SIXTEENTH, F_SIXTEENTH);
    if (points) {
        for (int32_t k = 0; k < count; ++k) {
            uint32_t q[8];
            u3x_emb_drip_quad(q, points + static_cast<int64_t>(k) * 12, grid, l.scale, cs, sn, half);
            u3h_emb_decal(pix, size, &drips, q, c16);
        }
    }
    return true;
}

// the test aid: exchange row y with row size - 1 - y
U3X_FN void flip_rows(uint8_t *pix, uint32_t size) {
    const uint64_t row = static_cast<uint64_t>(size) * 4;
    for (uint32_t y = 0; y < size / 2; ++y) {
        uint8_t *top = pix + y * row;
        uint8_t *bottom = pix + (size - 1 - y) * row;
        for (uint64_t i = 0; i < row; ++i) {
            const uint8_t keep = top[i];
            top[i] = bottom[i];
            bottom[i] = keep;
        }
    }
}

}  // namespace g57a

// spec 4.1 and 4.2
extern "C" U3X_FN void u3x_emb_render(uintptr_t b, void *s, uint32_t sl, void *rec, uint32_t size) {
    using namespace g57a;
    uint8_t *m = reinterpret_cast<uint8_t *>(b + MANAGER);
    uint8_t *record = static_cast<uint8_t *>(rec);
    if (sl == 0) m[2] = 0;

    Layer layers[4];
    uint8_t *mask_info = nullptr, *drips_info = nullptr;
    for (uint32_t n = 0; n < 4; ++n) plan_layer(b, s, sl, n, layers[n], mask_info, drips_info);

    // the key: what this composite is made of
    uint8_t key[KEY_BYTES];
    for (uint32_t n = 0; n < 4; ++n) {
        const uint8_t *d = layers[n].data;
        for (int i = 0; i < 8; ++i) key[n * 8 + i] = d[i];
    }
    key[32] = static_cast<uint8_t>(sl);
    key[33] = static_cast<uint8_t>(size >> 8);
    key[34] = static_cast<uint8_t>(layers[0].plan | layers[1].plan << 2 | layers[2].plan << 4 | layers[3].plan << 6);
    key[35] = 1;
    key[36] = key[37] = key[38] = key[39] = 0;

    if (rd<uint64_t>(record, 8) != 0) {
        bool same = true;
        for (int i = 0; i < KEY_BYTES; ++i) same = same && record[0x28 + i] == key[i];
        if (same) {
            ec()[124] += 1;
            return;
        }
    }

    const uint64_t bytes = static_cast<uint64_t>(size) * size * 4;
    uint8_t *pix = static_cast<uint8_t *>(u3h_emb_alloc(b, bytes));
    if (!pix) {
        ec()[122] = 4;
        m[2] = 1;
        return;
    }
    for (uint64_t i = 0; i < bytes; ++i) pix[i] = 0;

    Decoded mask, drips;
    mask.file = nullptr;
    drips.file = nullptr;
    bool complete = true;
    for (uint32_t n = 0; n < 4; ++n) {
        if (!(layers[n].plan & 1)) continue;
        if (!draw_layer(b, sl, pix, size, layers[n], mask, drips, mask_info, drips_info)) {
            m[2] = 1;
            complete = false;
        }
    }
    if (mask.file) u3h_emb_free(b, mask.file);
    if (drips.file) u3h_emb_free(b, drips.file);

    if (ec()[0] & 0x8000u) flip_rows(pix, size);

    uint32_t covered = 0;
    for (uint64_t i = 3; i < bytes; i += 4) covered += pix[i] != 0;
    ec()[149 + (sl & 1)] = covered;

    if (u3h_emb_texcreate(b, record, pix, size)) {
        for (int i = 0; i < KEY_BYTES; ++i) record[0x28 + i] = complete ? key[i] : 0;
        ec()[113] += 1;
        ec()[125] = size;
    } else {
        m[2] = 1;
    }
    u3h_emb_free(b, pix);
}

// spec 4.5: both record slots, while a render is wanted
extern "C" U3X_FN void u3x_emb_pass(uintptr_t b, void *s) {
    using namespace g57a;
    uint8_t *flag = nullptr;
    u3h_emb_records(&flag);
    if (!*flag) return;
    for (uint32_t sl = 0; sl < 2; ++sl) {
        uint8_t *r = u3x_emb_rec_slot(b, sl);
        if (!r || !u3h_emb_is_record(reinterpret_cast<uint64_t>(r))) continue;
        const uint32_t n = u3x_emb_size(b);
        if (n == 0) continue;
        u3x_emb_render(b, s, sl, r, n);
        if (rd<uint8_t>(reinterpret_cast<const uint8_t *>(b + MANAGER), 2) != 0) ec()[114] += 1;
    }
}
