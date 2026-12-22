// film_maths: the film player's vector, quaternion and bound-frame maths and the film's render settings. The code
// is in the next block (film-maths/part.cpp); this block keeps only the declarations.

extern "C" {
void u3x_frame_parent(uintptr_t base, uint8_t *frame);   // refreshes frame +0x20..+0x3f from the bound body
uint8_t *u3x_rp_rs(uintptr_t base);                      // the render-settings structure
void u3x_ovr_blend(uintptr_t base, uint32_t t, uint8_t *addr, const void *val, int32_t frames, uint8_t *owner);
void u3x_ovr_release(uintptr_t base, uint8_t *addr, uint8_t *owner);
}
