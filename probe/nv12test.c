/* nv12test [N: only the clock, N times]: the fast picture conversion against the plain one (same bytes? how fast?), and the processor's real clock */
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../device/nv12_bgra.h"
static int cl(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static void plain(const uint8_t *y, const uint8_t *uv, uint8_t *d, uint32_t w) { uint32_t *o = (void *)d;
    for (uint32_t x = 0; x < w; x++) { int u = uv[x & ~1] - 128, v = uv[x | 1] - 128, r = (359 * v) >> 8, g = (-88 * u - 183 * v) >> 8, b = (454 * u) >> 8; o[x] = 0xff000000u | cl(y[x] + r) << 16 | cl(y[x] + g) << 8 | cl(y[x] + b); } }
static double ms(void) { static mach_timebase_info_data_t t; if (!t.denom) mach_timebase_info(&t); return mach_absolute_time() * (double)t.numer / t.denom / 1e6; }
static double mhz(int n) { double t = ms(); int k = n; __asm__ volatile("1: subs %0, %0, #1\n add r12,r12,#1\n add r12,r12,#1\n add r12,r12,#1\n add r12,r12,#1\n add r12,r12,#1\n add r12,r12,#1\n add r12,r12,#1\n bne 1b" : "+r"(k) :: "r12", "cc"); return n * 7. / (ms() - t) / 1e3; }
int main(int c, char **v) {
    enum { W = 1280, H = 720 }; uint8_t *s = malloc(W * H * 3 / 2), *a = malloc(W * H * 4), *b = malloc(W * H * 4); for (int i = 0; i < W * H * 3 / 2; i++) s[i] = arc4random();
    if (c > 1) { for (int i = 0; i < atoi(v[1]); i++) printf(" %.0f", mhz(10000000)); puts(" MHz"); return 0; }
    printf("clock:"); for (int i = 0; i < 12; i++) { printf(" %.0f", mhz(1000000)); usleep(250000); } puts(" MHz (after a pause each)");
    printf("clock, busy:"); for (int i = 0; i < 12; i++) printf(" %.0f", mhz(20000000)); puts(" MHz");
    double t = ms(); for (int k = 0; k < 10; k++) for (int y = 0; y < H; y++) plain(s + y * W, s + W * H + y / 2 * W, a + y * W * 4, W); double p = ms() - t;
    t = ms(); for (int k = 0; k < 10; k++) for (int y = 0; y < H; y++) nv12_row(s + y * W, s + W * H + y / 2 * W, b + y * W * 4, W); double q = ms() - t;
    printf("plain %.1f ms, fast %.1f ms a picture, %s\n", p / 10, q / 10, memcmp(a, b, W * H * 4) ? "DIFFERENT" : "same bytes"); return 0;
}
