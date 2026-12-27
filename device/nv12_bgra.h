/* NV12 -> BGRA, 16 pixels at a time; gives exactly what Skeuse's convert_nv12_to_bgra does without scaling, a lot faster. w: a multiple of 16 */
#include <arm_neon.h>
static inline int16x8_t mul8(int16x8_t a, int16_t k) { return vcombine_s16(vshrn_n_s32(vmull_n_s16(vget_low_s16(a), k), 8), vshrn_n_s32(vmull_n_s16(vget_high_s16(a), k), 8)); }
static void nv12_row(const uint8_t *y, const uint8_t *uv, uint8_t *d, uint32_t w) {
    const uint8x8_t c = vdup_n_u8(128);
    for (uint32_t x = 0; x < w; x += 16, y += 16, uv += 16, d += 64) {
        __builtin_prefetch(y + 128); __builtin_prefetch(uv + 128);
        uint8x16_t yy = vld1q_u8(y); uint8x8x2_t q = vld2_u8(uv); int16x8_t u = vreinterpretq_s16_u16(vsubl_u8(q.val[0], c)), v = vreinterpretq_s16_u16(vsubl_u8(q.val[1], c));
        int16x8_t r = mul8(v, 359), b = mul8(u, 454);
        int32x4_t gl = vmlal_n_s16(vmull_n_s16(vget_low_s16(u), -88), vget_low_s16(v), -183), gh = vmlal_n_s16(vmull_n_s16(vget_high_s16(u), -88), vget_high_s16(v), -183);
        int16x8_t g = vcombine_s16(vshrn_n_s32(gl, 8), vshrn_n_s32(gh, 8)); int16x8x2_t R = vzipq_s16(r, r), G = vzipq_s16(g, g), U = vzipq_s16(b, b);
        int16x8_t y0 = vreinterpretq_s16_u16(vmovl_u8(vget_low_u8(yy))), y1 = vreinterpretq_s16_u16(vmovl_u8(vget_high_u8(yy))); uint8x16x4_t o;
        o.val[0] = vcombine_u8(vqmovun_s16(vaddq_s16(y0, U.val[0])), vqmovun_s16(vaddq_s16(y1, U.val[1]))); o.val[1] = vcombine_u8(vqmovun_s16(vaddq_s16(y0, G.val[0])), vqmovun_s16(vaddq_s16(y1, G.val[1])));
        o.val[2] = vcombine_u8(vqmovun_s16(vaddq_s16(y0, R.val[0])), vqmovun_s16(vaddq_s16(y1, R.val[1]))); o.val[3] = vdupq_n_u8(255); vst4q_u8(d, o);
    }
}
