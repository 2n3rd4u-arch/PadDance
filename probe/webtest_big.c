/* webtest SOCKET URL [WAIT_S] [OUT.raw]: plays Safari for skeuse_webd2: opens URL, scrolls 120 steps, and all the while looks at the picture that would be on the screen.
 * PRE=url: that page first, scrolled down. STAY=1: end the scroll half way, not back at the top.
 * Prints how often it was blank (white flashes) and how long a step took. Run as mobile or root. armv7s. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <pthread.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "../third_party/Skeuse/tools/ondevice/skeuse_web_ipc.h"
static void *(*lookup)(unsigned); static unsigned char *(*base)(void *); static size_t (*bpr)(void *); static void (*rel)(void *);
static volatile unsigned g_id; static volatile int g_on, g_stop; static unsigned looks, blank, W, H, CH, g_ids[16], g_nids; static int fd, loaded, began; static uint8_t pl[SKEUSE_WEB_MAX_PAYLOAD];
static double now(void) { struct timeval t; gettimeofday(&t, 0); return t.tv_sec + t.tv_usec / 1e6; }
static int white(unsigned id) {
    void *s = lookup(id); if (!s) return -1;
    unsigned char *b = base(s); size_t r = bpr(s); int w = 1;
    for (unsigned y = 20; w && b && y < H; y += 24) for (unsigned x = 8; x < W; x += 6) if ((*(unsigned *)(b + y * r + x * 4) & 0xffffff) != 0xffffff) { w = 0; break; }
    rel(s); return w;
}
static void *watch(void *a) { while (!g_stop) { if (g_on && g_id) { int w = white(g_id); if (w >= 0) { looks++; blank += w; } } usleep(300); } return 0; }
static int cmd(uint32_t type, uint32_t tab, const void *p, uint32_t n) { struct skeuse_web_hdr h = { SKEUSE_WEB_MAGIC_CMD, SKEUSE_WEB_PROTO_VER, type, tab, n }; return skeuse_web_write_full(fd, &h, sizeof h) < 0 || (n && skeuse_web_write_full(fd, p, n) < 0); }
static int ev(int ms, uint32_t *tab) {                /* one event; its type, 0 when none came */
    struct pollfd p = { fd, POLLIN, 0 }; struct skeuse_web_hdr h;
    if (poll(&p, 1, ms) <= 0) return 0;
    if (skeuse_web_read_full(fd, &h, sizeof h) < 0 || h.payload_len > sizeof pl || skeuse_web_read_full(fd, pl, h.payload_len) < 0) { puts("engine gone"); exit(2); }
    if (tab) *tab = h.tab_id;
    if (h.type == WEB_EVT_FRAME_READY) { struct skeuse_web_frame_ready *f = (void *)pl; unsigned i; W = f->width; H = f->height; CH = f->content_h; g_id = f->iosurface_id;
        for (i = 0; i < g_nids && g_ids[i] != g_id; i++); if (i == g_nids && i < 16) g_ids[g_nids++] = g_id; }
    if (h.type == WEB_EVT_META_UPDATE) { int l = ((struct skeuse_web_meta_update *)pl)->loading; began |= l; loaded = began && !l; }
    return h.type;
}
static void fling(uint32_t tab, int px, int ms) {       /* what the tweak sends for a finger going up by px */
    static int n; struct skeuse_web_touch d = { WEB_TOUCH_BEGAN, 1, 320, 700 }; n++; cmd(WEB_CMD_TOUCH, tab, &d, sizeof d);
    for (int i = 1, k = ms / 16; i <= k; i++) { struct skeuse_web_scroll s = { n << 20, (n << 20) + px * i / k, 1000 }; cmd(WEB_CMD_SCROLL, tab, &s, sizeof s); usleep(16000); while (ev(0, 0)); }
    double e = now() + 1.2; int f = 0; while (now() < e) f += ev(20, 0) == WEB_EVT_FRAME_READY; printf("fling %d: %d frames after it, blank %d\n", px, f, white(g_id));
}
int main(int c, char **v) {
    void *l = dlopen("/System/Library/PrivateFrameworks/IOSurface.framework/IOSurface", 1); lookup = dlsym(l, "IOSurfaceLookup"); base = dlsym(l, "IOSurfaceGetBaseAddress"); bpr = dlsym(l, "IOSurfaceGetBytesPerRow");
    rel = dlsym(dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", 1), "CFRelease");
    struct sockaddr_un a = { 0 }; a.sun_family = AF_UNIX; strcpy(a.sun_path, v[1]); fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (connect(fd, (void *)&a, sizeof a)) { perror("connect"); return 1; }
    struct skeuse_web_create_tab ct = { 1536, 2008, 200 }; uint32_t tab = 0; cmd(WEB_CMD_CREATE_TAB, 0, &ct, sizeof ct);
    while (ev(5000, &tab) != WEB_EVT_TAB_CREATED);
    if (getenv("PRE")) {
        double e = now() + 9; cmd(WEB_CMD_LOAD_URL, tab, getenv("PRE"), strlen(getenv("PRE"))); loaded = began = 0; while (now() < e && !loaded) ev(200, 0); while (ev(600, 0));
        if (getenv("FLING")) for (int i = 0; i < 6; i++) fling(tab, 780, 110);
        else for (int i = 1; i <= 40; i++) { struct skeuse_web_scroll s = { 0, i * 100, 1000 }; cmd(WEB_CMD_SCROLL, tab, &s, sizeof s); while (ev(2000, 0) != WEB_EVT_FRAME_READY); }
        printf("first page %u px high, blank %d\n", CH, white(g_id));
    }
    double t = now(), w = c > 3 ? atof(v[3]) : 15, done = 0; cmd(WEB_CMD_LOAD_URL, tab, v[2], strlen(v[2])); loaded = began = 0;
    while (now() - t < w) { ev(200, 0); if (loaded && !done) done = now() - t; if (done && now() - t > done + 3) break; }
    printf("load %.1f s, page %u px high, blank %d\n", done, CH, white(g_id));
    if (getenv("FLING")) { fling(tab, 200, 200); fling(tab, -300, 200); fling(tab, 900, 110); goto end; }
    pthread_t th; pthread_create(&th, 0, watch, 0); unsigned max = CH > H ? CH - H : 0, step = max / 60 > 24 ? 24 : max / 60, n = 0; g_on = 1; t = now();
    for (int i = 1; i <= 120; i++) {
        struct skeuse_web_scroll s = { 0, (i <= 60 ? i : getenv("STAY") ? 60 : 120 - i) * step, 1000 }; cmd(WEB_CMD_SCROLL, tab, &s, sizeof s);
        while (ev(2000, 0) != WEB_EVT_FRAME_READY); n++;
    }
    t = now() - t; g_on = 0; g_stop = 1; pthread_join(th, 0);
    printf("scroll: %u frames, %.1f ms each; %u looks at the screen, %u blank (%.1f%%); pictures in use %u\n", n, t / n * 1000, looks, blank, looks ? 100.0 * blank / looks : 0, g_nids);
end:
    printf("at the end blank %d\n", white(g_id));
    if (c > 4) { void *s = lookup(g_id); FILE *f = fopen(v[4], "w"); if (s && f) for (unsigned y = 0; y < H; y++) fwrite(base(s) + y * bpr(s), 4, W, f); if (f) fclose(f); }
    cmd(WEB_CMD_DESTROY_TAB, tab, 0, 0); ev(300, 0); return 0;
}
