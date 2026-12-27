/* libA5sSafari: a small tweak for MobileSafari on top of Skeuse's page view (SkeuWebHostView in libSkeuSECompat).
 * Its pan handler keeps the scroll position itself and stops at 0 and at the end it knows, so it fights with a page that rolls on by itself or was changed by a link.
 * Second: Safari takes the progress bar away only once its own page view has drawn something ("hasDrawnTiles"); it never does when the engine draws, so the bar stayed half way.
 * Third: when the engine dies, a request for a new tab that was on its way is never sent again and the tab stays empty for good; here it is asked for again and the page loads again (at most 3 times a minute).
 * Fourth: our view lies on Safari's own (empty) page and grew with it, to 1024 points; the lower part of the picture was then out of sight. It is kept as high as the window onto the page.
 * Here every pan starts from a fresh number far from both ends (n * 2^20); the engine (build_web.py) takes the difference and does the rest: inertia, ends, straight lines. */
#include <stdint.h>
#include <string.h>
#include <dlfcn.h>
#include <pthread.h>
#include <objc/runtime.h>
#include <objc/message.h>

#include <mach-o/dyld.h>
#include "slot.h"                 /* struct safari_tab_slot, PAN_OFF, SLOTS_OFF: build_safari.py */
static struct safari_tab_slot *g_slots; static void (*o_pan)(id, SEL, id); static int g_n;
static void pan(id self, SEL c, id gr) {
    long st = ((long (*)(id, SEL))objc_msgSend)(gr, sel_registerName("state"));
    for (int i = 0; i < 8; i++) if (g_slots[i].in_use && g_slots[i].host_view == (void *)self) {
        if (st == 1) { g_n = g_n % 1000 + 1; g_slots[i].scroll_x = g_slots[i].scroll_y = g_n << 20; }
        g_slots[i].content_h = 0x7fffffff;
    }
    o_pan(self, c, gr);
}
static signed char (*o_drawn)(id, SEL);
static signed char drawn(id self, SEL c) {
    for (int i = 0; i < 8; i++) if (g_slots[i].in_use && g_slots[i].tab_id && g_slots[i].browser_view == (void *)self) return 1;
    return o_drawn(self, c);
}
/* and the reload button comes back only when the address field is told to look again */
static void (*o_prog)(id, SEL, float, signed char);
static void prog(id self, SEL c, float p, signed char force) { o_prog(self, c, p, force || p <= 0 || p >= 1); }
extern void dispatch_after_f(uint64_t, void *, void *, void (*)(void *)); extern uint64_t dispatch_time(uint64_t, int64_t); extern struct { char c; } _dispatch_main_q;
static pthread_mutex_t *g_lock;
static void heal(void *n) {
    static int lost[8], tries[8]; static unsigned tick; tick++;
    dispatch_after_f(dispatch_time(0, 1000000000), &_dispatch_main_q, 0, heal);
    for (int i = 0; i < 8; i++) {
        struct safari_tab_slot *s = &g_slots[i]; id doc = NULL; char u[SKEUSE_WEB_MAX_URL + 1]; u[0] = 0;
        if (tick % 60 == 0) tries[i] = 0;
        pthread_mutex_lock(g_lock);
        if (!s->in_use || !s->host_view || s->tab_id) lost[i] = 0;
        else if (++lost[i] >= 4 && tries[i] < 3) {                 /* 4 s without an answer */
            lost[i] = 0; tries[i]++; s->awaiting_create = 0; strlcpy(u, s->pending_url[0] ? s->pending_url : s->url, sizeof u);
            if (u[0]) doc = ((id (*)(id, SEL))objc_msgSend)((id)s->tab_doc, sel_registerName("retain"));
        }
        pthread_mutex_unlock(g_lock);
        if (!doc) continue;
        id str = ((id (*)(id, SEL, const char *))objc_msgSend)((id)objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), u);
        id url = ((id (*)(id, SEL, id))objc_msgSend)((id)objc_getClass("NSURL"), sel_registerName("URLWithString:"), str);
        if (url) ((void (*)(id, SEL, id, signed char))objc_msgSend)(doc, sel_registerName("loadURL:userDriven:"), url, 0);
        ((void (*)(id, SEL))objc_msgSend)(doc, sel_registerName("release"));
    }
}
struct rect { float x, y, w, h; };
static void (*o_frame)(id, SEL, struct rect);
static void frame(id self, SEL c, struct rect r) {
    SEL up = sel_registerName("superview"); id page = ((id (*)(id, SEL))objc_msgSend)(self, up), win = page ? ((id (*)(id, SEL))objc_msgSend)(page, up) : NULL;
    if (win && ((signed char (*)(id, SEL, Class))objc_msgSend)(win, sel_registerName("isKindOfClass:"), objc_getClass("UIScrollView"))) {
        struct rect b; ((void (*)(struct rect *, id, SEL))objc_msgSend_stret)(&b, win, sel_registerName("bounds"));
        if (b.h >= 100 && r.h > b.h) r.h = b.h;
    }
    o_frame(self, c, r);
}
static void look(const struct mach_header *mh, intptr_t sl) {
    if (o_pan) return;
    Class k = objc_getClass("SkeuWebHostView"); Method m = k ? class_getInstanceMethod(k, sel_registerName("skeuHandlePan:")) : NULL; Dl_info d;
    if (!m) return;
    uintptr_t f = (uintptr_t)method_getImplementation(m);
    if (!dladdr((void *)f, &d) || (f & ~1u) - (uintptr_t)d.dli_fbase != PAN_OFF) return;      /* another build of the library: hands off */
    g_slots = (void *)((uintptr_t)d.dli_fbase + SLOTS_OFF); o_pan = (void *)f; method_setImplementation(m, (IMP)pan);
    g_lock = (void *)((uintptr_t)d.dli_fbase + LOCK_OFF); heal(0);
    o_frame = (void *)class_getMethodImplementation(objc_getClass("UIView"), sel_registerName("setFrame:")); class_addMethod(k, sel_registerName("setFrame:"), (IMP)frame, "v@:{CGRect={CGPoint=ff}{CGSize=ff}}");
    k = objc_getClass("UIWebBrowserView"); m = k ? class_getInstanceMethod(k, sel_registerName("hasDrawnTiles")) : NULL;
    if (m) { o_drawn = (void *)method_getImplementation(m); method_setImplementation(m, (IMP)drawn); }
    k = objc_getClass("AddressView"); m = k ? class_getInstanceMethod(k, sel_registerName("setProgress:forceUpdate:")) : NULL;
    if (m) { o_prog = (void *)method_getImplementation(m); method_setImplementation(m, (IMP)prog); }
}
static void later(void *n) { look(0, 0); if (!o_pan && (uintptr_t)n < 50) dispatch_after_f(dispatch_time(0, 200000000), &_dispatch_main_q, (void *)((uintptr_t)n + 1), later); }
__attribute__((constructor)) static void start(void) { later(0); }
