#!/usr/bin/env python3
"""device/build_web.py OUT: Safari's page engine (skeuse_webd2) and its HTTPS helper (skeuse_tlsd) from Skeuse's sources, with these faults fixed:
- the engine painted into the picture that was on the screen, starting with a white fill: white flashes while scrolling. Now three pictures take turns.
- the helper hung up on every connection above eight, the engine opens twelve: missing styles and pictures. Now they wait.
- requests carried no headers or cookies and replies lost theirs (web_tls3.h). Only GET worked.
- the page always jumped back to its top; no inertia.
- a change that arrived while a frame was being drawn was forgotten; pages were not redrawn once loaded; every step of a scroll was drawn even when late."""
import glob, os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
OUT = os.path.abspath(sys.argv[1]); here = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = here + "/third_party/Skeuse/tools/ondevice"
TH = os.environ.get("THEOS", os.path.expanduser("~/theos")); B = TH + "/toolchain/linux/iphone/bin/"; SDK = sorted(glob.glob(TH + "/sdks/iPhoneOS*.sdk"))[0]; os.makedirs(OUT, exist_ok=True)
def load(p):
    global s; s = open(f"{T}/{p}").read()
def sub(a, c, n=1):
    global s
    assert s.count(a) == n, (s.count(a), a); s = s.replace(a, c)
def body(head, new):                      # replace one whole function
    global s
    i = s.index(head); j = s.index("\n}\n", i) + 3; s = s[:i] + new + s[j:]

# ---- skeuse_tlsd
load("skeuse_tlsd.c")
sub("#define MAX_URL   2048u", "#define MAX_URL   8192u"); sub("#define MAX_BODY  (4u << 20)", "#define MAX_BODY  (16u << 20)")
sub("#define MAX_HDR   16384u", "#define MAX_HDR   65536u"); sub("#define MAX_CONC  8", "#define MAX_CONC  24")
sub("struct resp { int status; vec_t body; char location[MAX_URL + 1]; };", """struct resp { int status; vec_t body; char location[MAX_URL + 1]; const char *xm, *xh; const uint8_t *xb; size_t xbn; vec_t hdr; int old; };
/* TLS sessions of the last hosts: the next connection skips the certificate and the key exchange */
static struct { char host[256]; br_ssl_session_parameters p; } g_ses[64]; static unsigned g_sesn; static pthread_mutex_t g_sesl = PTHREAD_MUTEX_INITIALIZER;
static int ses_get(const char *h, br_ssl_session_parameters *p) {
    int f = 0; pthread_mutex_lock(&g_sesl);
    for (int i = 0; i < 64 && !f; i++) if (!strcmp(g_ses[i].host, h)) { *p = g_ses[i].p; f = 1; }
    pthread_mutex_unlock(&g_sesl); return f;
}
static void ses_put(const char *h, const br_ssl_session_parameters *p) {
    int i; pthread_mutex_lock(&g_sesl);
    for (i = 0; i < 64 && strcmp(g_ses[i].host, h); i++);
    if (i == 64) i = g_sesn++ % 64;
    strlcpy(g_ses[i].host, h, sizeof g_ses[i].host); g_ses[i].p = *p; pthread_mutex_unlock(&g_sesl);
}""")
sub("    br_ssl_client_init_full(sc, xc, g_ta, g_ta_n);", """    br_ssl_client_init_full(sc, xc, g_ta, g_ta_n);
    /* what browsers offer today: no 3DES, no CBC-SHA1, no RSA key exchange, and the protocol by name. Wikipedia refuses (429) the library's full old list. */
    static const uint16_t suites[] = { BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, BR_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,
        BR_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384, BR_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256, BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256 };
    static const char *alpn[] = { "http/1.1" };
    if (!r->old) { br_ssl_engine_set_suites(&sc->eng, suites, sizeof suites / sizeof *suites); br_ssl_engine_set_versions(&sc->eng, BR_TLS12, BR_TLS12); }
    br_ssl_engine_set_protocol_names(&sc->eng, alpn, 1);""")
sub("    if (!br_ssl_client_reset(sc, u->host, 0)) goto out;", """    br_ssl_session_parameters sp; int res = ses_get(u->host, &sp);
    if (res) br_ssl_engine_set_session_parameters(&sc->eng, &sp);
    if (!br_ssl_client_reset(sc, u->host, res)) goto out;""")
sub("strlen(ua) + 200;", "strlen(ua) + 200 + (r->xm ? strlen(r->xm) + strlen(r->xh) : 0);")
sub("    if (n <= 0 || (size_t)n >= rl || br_sslio_write_all(ioc, req, (size_t)n) < 0 ||", """    if (r->xm) {
        char cl[48] = ""; if (r->xbn || !strcmp(r->xm, "POST") || !strcmp(r->xm, "PUT")) snprintf(cl, sizeof cl, "Content-Length: %zu\\r\\n", r->xbn);
        int dp = strcmp(u->port, "443");
        n = snprintf(req, rl, "%s %s HTTP/1.1\\r\\nHost: %s%s%s\\r\\n%s%sAccept-Encoding: identity\\r\\nConnection: close\\r\\n\\r\\n", r->xm, u->path, u->host, dp ? ":" : "", dp ? u->port : "", r->xh, cl);
    }
    if (n <= 0 || (size_t)n >= rl || br_sslio_write_all(ioc, req, (size_t)n) < 0 || (r->xbn && br_sslio_write_all(ioc, r->xb, r->xbn) < 0) ||""")
sub("    if (!raw.n) {", "    if (raw.n) { br_ssl_engine_get_session_parameters(&sc->eng, &sp); ses_put(u->host, &sp); }\n    if (!raw.n) {")
sub("    r->status = atoi(h + 9);\n", "    r->status = atoi(h + 9);\n    if (r->xm && vec_add(&r->hdr, h, he)) { rc = E_IO; goto out; }\n    if (r->xm && !strcmp(r->xm, \"HEAD\")) { rc = 0; goto out; }\n")
sub("static void *conn_thread(void *arg) {", """/* web_tls3.h: one request of the page engine, redirects left to it */
static void serve3(int fd, uint32_t first) {
    uint32_t q[5] = { first }, a[5] = { 0x52334c54u, (uint32_t)-1, 0, 0, 0 }; char *m = NULL, *url = NULL, *h = NULL; uint8_t *b = NULL;
    struct purl *u = calloc(1, sizeof *u); struct resp *r = calloc(1, sizeof *r); int err = E_POLICY;
    if (!u || !r || rd_full(fd, q + 1, 16) != 0 || !q[1] || q[1] > 16 || !q[2] || q[2] > MAX_URL || q[3] > MAX_HDR || q[4] > MAX_BODY) goto done;
    m = calloc(1, q[1] + 1); url = calloc(1, q[2] + 1); h = calloc(1, q[3] + 1); b = malloc(q[4] + 1);
    if (!m || !url || !h || !b || rd_full(fd, m, q[1]) || rd_full(fd, url, q[2]) || rd_full(fd, h, q[3]) || rd_full(fd, b, q[4])) goto done;
    int ok = strlen(url) == q[2] && strlen(h) == q[3];
    for (char *p = m; *p; p++) if (*p < 'A' || *p > 'Z') ok = 0;
    if (ok && parse_url(url, u)) {
        struct timeval t0, t1; gettimeofday(&t0, NULL); r->xm = m; r->xh = h; r->xb = b; r->xbn = q[4];
        for (int t = 0; t < 2; t++) {                     /* a server may drop the first connection; only a GET may be asked twice */
            err = fetch_once(u, "", r);
            if (!err || strcmp(m, "GET") || (err != E_TLS && err != E_IO && err != E_CONNECT)) break;
            pthread_mutex_lock(&g_sesl); for (int i = 0; i < 64; i++) if (!strcmp(g_ses[i].host, u->host)) g_ses[i].host[0] = 0; pthread_mutex_unlock(&g_sesl);
            r->body.n = r->hdr.n = 0; r->old = 1;              /* the second time with everything the library knows, for old servers */
        }
        gettimeofday(&t1, NULL);
        fprintf(stderr, "web %s host=%s status=%d err=%d len=%zu %ld ms\\n", m, u->host, r->status, err, r->body.n, (t1.tv_sec - t0.tv_sec) * 1000l + (t1.tv_usec - t0.tv_usec) / 1000);
    }
    a[2] = (uint32_t)err;
    if (!err) { a[1] = (uint32_t)r->status; a[3] = (uint32_t)r->hdr.n; a[4] = (uint32_t)r->body.n; }
    if (wr_full(fd, a, sizeof a) == 0 && a[3] && wr_full(fd, r->hdr.p, a[3]) == 0 && a[4]) wr_full(fd, r->body.p, a[4]);
done:
    if (r) { free(r->body.p); free(r->hdr.p); } free(r); free(u); free(m); free(url); free(h); free(b);
}

static void *conn_thread(void *arg) {""")
sub("    if (rd_full(fd, h, sizeof h) != 0 || h[0] != MAGIC_Q ||", """    if (rd_full(fd, h, 4) != 0) goto done;
    if (!is_tcp && h[0] == 0x51334c54u) { serve3(fd, h[0]); goto done; }
    if (rd_full(fd, h + 1, 12) != 0 || h[0] != MAGIC_Q ||""")
sub("            if (!(pf[k].revents & POLLIN)) continue;\n", "            if (!(pf[k].revents & POLLIN)) continue;\n            while (g_conc >= MAX_CONC) usleep(2000);          /* wait for a free place */\n")
sub("listen(ls, 16)", "listen(ls, 128)")
open(OUT + "/tlsd.c", "w").write(s)

# ---- skeuse_webd2
load("webkit10_webd2.c")
sub('#include "webkit10_helpers.h"', '#include "webkit10_helpers.h"\n#undef WK10_TLSD_MAX_URL\n#define WK10_TLSD_MAX_URL 8192u\nstatic volatile double g_a5s_busy;   /* when the pages last did something */')
sub("#define TLS_SLOT_CAP 64", "#define TLS_SLOT_CAP 256"); sub("#define TLS_MAX_INFLIGHT 12", "#define TLS_MAX_INFLIGHT 16")
sub("    int  is_head;\n    id   proto;", "    int  is_head;\n    char method[17]; char *hdr; uint8_t *body; uint32_t blen;\n    id   proto;")
i = s.index("static void *tls_worker_thread("); s = s[:i] + open(here + "/device/web_tls3.h").read() + "\n" + s[i:]
body("static void *tls_worker_thread(", """static void *tls_worker_thread(void *arg) {
    struct tls_req_slot *slot = arg; void *pool = g_wk.poolPush ? g_wk.poolPush() : NULL; id proto = slot->proto; struct a5s_resp r; memset(&r, 0, sizeof r);
    pthread_mutex_lock(&g_tls_lock);
    while (g_tls_inflight >= TLS_MAX_INFLIGHT && !slot->cancelled) pthread_cond_wait(&g_tls_cond, &g_tls_lock);
    int off = slot->cancelled; if (!off) g_tls_inflight++;
    pthread_mutex_unlock(&g_tls_lock);
    if (!off) {
        int rc = a5s_fetch(g_tlsd_sock_path, slot->method, slot->url, slot->hdr, slot->body, slot->blen, &r);
        pthread_mutex_lock(&g_tls_lock); g_tls_inflight--; pthread_cond_broadcast(&g_tls_cond); pthread_mutex_unlock(&g_tls_lock);
        if (!tls_slot_is_cancelled(slot)) a5s_deliver(slot, proto, rc, &r);
    }
    free(r.hdr); free(r.body);
    pthread_mutex_lock(&g_tls_lock); free(slot->hdr); free(slot->body); slot->hdr = NULL; slot->body = NULL; slot->in_use = 0; slot->proto = NULL; slot->cancelled = 0; pthread_mutex_unlock(&g_tls_lock);
    WK_MSG0(void, proto, "release");
    if (pool && g_wk.poolPop) g_wk.poolPop(pool);
    return NULL;
}
""")
i = s.index("    /* Only intercept GET and HEAD (skeuse_tlsd is GET-only) */"); j = s.index('    id abs_s = WK_MSG0(id, url, "absoluteString");', i); s = s[:i] + s[j:]
i = s.index("    /* Extract User-Agent header or fall back"); j = s.index('    WK_MSG0(id, self, "retain");\n', i)
s = s[:i] + """    copy_cfstring_utf8((CFStringRef)WK_MSG0(id, req, "HTTPMethod"), slot->method, sizeof(slot->method));
    if (!slot->method[0]) strcpy(slot->method, "GET");
    slot->is_head = !strcmp(slot->method, "HEAD"); slot->hdr = a5s_request_headers(req, url); slot->body = a5s_request_body(req, &slot->blen);
""" + s[j:]
# Any page with sound asks AVSystemController for the media server of iOS 10, which is not here: it sleeps and retries, 7 to 20 s each time, on the page's thread and on the main one. Nothing
# loads or scrolls meanwhile (Google's results page). No controller is a case its callers know.
sub("    install_ios10_compat_hooks();\n\n", "    install_ios10_compat_hooks();\n    a5s_no_volume();\n\n")
sub("static int load_webkit10(void) {", """static id a5s_nil(id self, SEL _cmd) { (void)self; (void)_cmd; return NULL; }
static void a5s_no_volume(void) {
    void *h = dlopen("/System/Library/PrivateFrameworks/Celestial.framework/Celestial", RTLD_NOW);
    Class c = ((Class (*)(const char *))dlsym(RTLD_DEFAULT, "objc_getClass"))("AVSystemController"); SEL n = ((SEL (*)(const char *))dlsym(RTLD_DEFAULT, "sel_registerName"))("sharedAVSystemController");
    void *m = c ? ((void *(*)(Class, SEL))dlsym(RTLD_DEFAULT, "class_getClassMethod"))(c, n) : NULL;
    if (m) ((IMP (*)(void *, IMP))dlsym(RTLD_DEFAULT, "method_setImplementation"))(m, (IMP)a5s_nil);
    LOG("volume controller off: %d (%d)", m != NULL, h != NULL);
}

static int load_webkit10(void) {""")
# a page that loads at once: Safari's progress bar stays half way when the end follows the start within its animation
sub("    int          meta_dirty;\n", "    int          meta_dirty, told_loading; double told_at;\n")
sub("        if (t->meta_dirty) {\n            if (push_meta_update(cfd, t, t->progress_x1000, t->loading, t->has_error) < 0) return -1;", "        if (t->meta_dirty && (t->loading || !t->told_loading || CFAbsoluteTimeGetCurrent() - t->told_at > 0.6)) {\n            if (push_meta_update(cfd, t, t->progress_x1000, t->loading, t->has_error) < 0) return -1;")
sub("    m->has_error = has_error;\n", "    m->has_error = has_error;\n    t->told_loading = loading != 0; if (loading) t->told_at = CFAbsoluteTimeGetCurrent();\n")
# three pictures in turn
sub("    IOSurfaceRef surface;\n    uint32_t     surface_id;\n", "    IOSurfaceRef surface;\n    uint32_t     surface_id;\n    IOSurfaceRef spare[2];         /* shown before; the older one is drawn next */\n")
sub("static void tab_release_surface(struct web_tab *t) {\n", """static void tab_release_surface(struct web_tab *t) {
    for (int i = 0; i < 2; i++) if (t->spare[i]) {
        CFRelease((CFTypeRef)t->spare[i]); t->spare[i] = NULL; g_surface_count--;
        g_total_surface_bytes -= g_total_surface_bytes >= t->surface_bytes ? t->surface_bytes : g_total_surface_bytes;
    }
""")
sub("/* Caller holds WebThreadLock (outer) + g_tab_lock (inner) */\nstatic int webkit10_composite_frame(struct web_tab *t) {\n    if (!t->surface && tab_alloc_surface(t, t->width, t->height) < 0) return -1;\n", """/* Never draw into the picture Safari is showing. */
static void tab_next_surface(struct web_tab *t) {
    IOSurfaceRef shown = t->surface, sp0 = t->spare[0], sp1 = t->spare[1]; uint32_t id0 = t->surface_id, by = t->surface_bytes;
    if (!shown) return;
    if (sp1) t->surface = sp1;
    else {
        t->surface = NULL; t->spare[0] = NULL;
        if (tab_alloc_surface(t, t->width, t->height) < 0) { t->surface = shown; t->surface_id = id0; t->surface_bytes = by; t->spare[0] = sp0; return; }
    }
    t->surface_id = g_ios.GetID(t->surface); t->spare[1] = sp0; t->spare[0] = shown;
}
static int webkit10_composite_frame(struct web_tab *t) {
    if (!t->surface && tab_alloc_surface(t, t->width, t->height) < 0) return -1;
    t->frame_dirty = 0;                       /* before drawing: a change made meanwhile asks for one more frame */
    tab_next_surface(t);
""")
sub("    g_ios.Unlock(t->surface, 0, &seed);\n    t->generation++;\n    t->frame_dirty = 0;\n    return 0;\n}\n\n/* ---------- Wire", "    g_ios.Unlock(t->surface, 0, &seed);\n    t->generation++;\n    return 0;\n}\n\n/* ---------- Wire")
sub("    uint32_t ulen = (uint32_t)strlen(t->url);\n", "    t->meta_dirty = 0;\n    uint32_t ulen = (uint32_t)strlen(t->url);\n"); sub("    free(buf);\n    t->meta_dirty = 0;\n", "    free(buf);\n    if (!loading) LOG(\"tab %u: told Safari it is loaded\", t->tab_id);\n")
# go on redrawing for a while after something happened
sub("t->loading && (tick % 10u) == 0u", "(t->loading || CFAbsoluteTimeGetCurrent() - g_a5s_busy < 4.0) && (tick % 10u) == 0u", 2)
sub("            sync_webview_nav_meta(t);\n            t->meta_dirty = 1;\n            t->frame_dirty = 1;\n        }\n        if (t->frame_dirty) {", "            if (t->loading) { sync_webview_nav_meta(t); t->meta_dirty = 1; }\n            t->frame_dirty = 1;\n        }\n        if (t->frame_dirty) {")
sub("        struct wt_cmd_arg ca = { cfd, hdr, payload };\n", """        if (hdr.type == WEB_CMD_SCROLL && hdr.payload_len == sizeof(struct skeuse_web_scroll)) {      /* several steps waiting: only the last counts */
            struct { struct skeuse_web_hdr h; struct skeuse_web_scroll s; } nx;
            while (recv(cfd, &nx, sizeof(nx), MSG_PEEK | MSG_DONTWAIT) == (ssize_t)sizeof(nx) && !memcmp(&nx.h, &hdr, sizeof(hdr))) {
                if (skeuse_web_read_full(cfd, &nx, sizeof(nx)) < 0) break;
                memcpy(payload, &nx.s, sizeof(nx.s));
            }
        }
        g_a5s_busy = CFAbsoluteTimeGetCurrent();
        struct wt_cmd_arg ca = { cfd, hdr, payload };
""")
# ---- scrolling. setActualScrollPosition: takes two integers here, upstream gave it two doubles: every scroll went back to the top.
body("static void webkit10_apply_scroll(", """static void a5s_scroll_view(struct web_tab *t) {
    if (!g_wk.ready || !t->web_view) return;
    double scale = tab_scale(t); CGPoint64 pt = { (double)t->scroll_x / scale, (double)t->scroll_y / scale };
    id mf = WK_MSG0(id, t->web_view, "mainFrame"), fv = mf ? WK_MSG0(id, mf, "frameView") : NULL, sv = fv ? WK_MSG0(id, fv, "_scrollView") : NULL;
    if (!sv) return;
    uint64_t ip = (uint32_t)(int32_t)pt.x | (uint64_t)(uint32_t)(int32_t)pt.y << 32;
    ((void (*)(id, SEL, uint64_t))g_wk.msg)(sv, WK_SEL("setActualScrollPosition:"), ip);
    ((void (*)(id, SEL, CGPoint64))g_wk.msg)(sv, WK_SEL("scrollPoint:"), pt);
}
/* 1 when it stopped at an end */
static int a5s_scroll_to(struct web_tab *t, double x, double y) {
    double mx = t->content_w > t->width ? t->content_w - t->width : 0, my = t->content_h > t->height ? t->content_h - t->height : 0; int end = y < 0 || y > my;
    t->fx = x < 0 ? 0 : x > mx ? mx : x; t->fy = y < 0 ? 0 : y > my ? my : y;
    t->scroll_x = (int32_t)t->fx; t->scroll_y = (int32_t)t->fy; a5s_scroll_view(t); return end;
}
/* From a5s_safari.c: n * 2^20 + the way the finger went. Smaller numbers are a plain position. */
static void webkit10_apply_scroll(struct web_tab *t, int32_t ox, int32_t oy) {
    double now = CFAbsoluteTimeGetCurrent(); int n = (oy + (1 << 19)) >> 20;
    if (!n) { t->pan = 0; t->vx = t->vy = 0; a5s_scroll_to(t, ox, oy); return; }
    int dx = ox - (n << 20), dy = oy - (n << 20);
    if (n != t->pan) { t->pan = n; t->bx = t->fx; t->by = t->fy; t->line = 0; t->lx = t->ly = 0; t->vx = t->vy = 0; t->pan_at = now - 0.016; }
    if (!t->line && (dx > 12 || dx < -12 || dy > 12 || dy < -12)) t->line = abs(dy) * 3 > abs(dx) * 2 ? 1 : 2;       /* mostly up or down: straight; else free */
    if (t->line != 2) dx = 0;
    double dt = now - t->pan_at; if (dt < 0.004) dt = 0.004;
    double k = dt > 0.1 ? 1 : 0.45; t->vx += k * ((dx - t->lx) / dt - t->vx); t->vy += k * ((dy - t->ly) / dt - t->vy);
    t->lx = dx; t->ly = dy; t->pan_at = now; a5s_scroll_to(t, t->bx + dx, t->by + dy);
}
/* the finger has left and the page was moving: UIScrollView's slowing down, 0.998 per millisecond */
static int a5s_rolling(const struct web_tab *t) { return t->in_use && t->active && t->pan && t->vx * t->vx + t->vy * t->vy > 60.0 * 60.0; }
static void a5s_roll(struct web_tab *t) {
    double now = CFAbsoluteTimeGetCurrent(), dt = now - t->pan_at;
    if (dt < 0.05 && !t->roll) return;
    if (!t->roll) { t->roll = 1; dt = 0.016; if (t->vy > 9000) t->vy = 9000; if (t->vy < -9000) t->vy = -9000; }
    if (dt > 0.1) dt = 0.1;
    double x = t->fx + t->vx * dt, y = t->fy + t->vy * dt, f = __builtin_exp(-2.002 * dt); t->pan_at = now; t->vx *= f; t->vy *= f;
    if (a5s_scroll_to(t, x, y)) t->vx = t->vy = 0;
}
""")
sub("    int32_t      scroll_x;\n    int32_t      scroll_y;\n    int32_t      last_tap_x;", "    int32_t      scroll_x;\n    int32_t      scroll_y;\n    double       fx, fy, bx, by, vx, vy, pan_at; int pan, line, lx, ly, roll;   /* the finger and the roll after it */\n    int32_t      last_tap_x;")
sub("            webkit10_apply_scroll(t, req.offset_x, req.offset_y);\n", "            t->roll = 0; webkit10_apply_scroll(t, req.offset_x, req.offset_y);\n")
sub("            t->last_tap_x = req.x_px;\n", "            t->last_tap_x = req.x_px;\n            if (req.phase == WEB_TOUCH_BEGAN) { if (t->roll && a5s_rolling(t)) t->caught = CFAbsoluteTimeGetCurrent(); t->vx = t->vy = 0; t->roll = 0; }   /* a touch stops the page */\n            if (req.phase == WEB_TOUCH_ENDED && CFAbsoluteTimeGetCurrent() - t->caught < 0.6) break;                    /* and opens nothing */\n")
sub("int pan, line, lx, ly, roll;", "int pan, line, lx, ly, roll; double caught;")
# a new page starts at its top, also when a link opened it
sub("            t->loading = 1;\n            sync_webview_nav_meta(t);\n            if (t->progress_x1000 < 500)", "            t->loading = 1; t->scroll_x = t->scroll_y = 0; t->fx = t->fy = t->bx = t->by = t->vx = t->vy = 0; t->pan = t->roll = 0;\n            sync_webview_nav_meta(t);\n            if (t->progress_x1000 < 500)")
sub("static void wt_do_flush(void *ctx) {\n", """static int a5s_any_rolling(void) { for (uint32_t i = 0; i < SKEUSE_WEB_MAX_TABS; i++) if (a5s_rolling(&g_tabs[i])) return 1; return 0; }
static void wt_do_roll(void *ctx) {
    struct wt_flush_arg *a = ctx;
    for (uint32_t i = 0; i < SKEUSE_WEB_MAX_TABS; i++) if (a5s_rolling(&g_tabs[i])) { struct web_tab *t = &g_tabs[i]; a5s_roll(t); if (t->roll && render_tab(t) == 0 && push_frame_ready(a->cfd, t) < 0) a->rc = -1; }
}

static void wt_do_flush(void *ctx) {
""")
sub("        int pr = poll(&pfd, 1, (g_mode == MODE_WEBKIT10) ? 25 : 250);\n", """        int rolling = a5s_any_rolling(), pr = poll(&pfd, 1, rolling ? 4 : (g_mode == MODE_WEBKIT10) ? 25 : 250);
        if (pr == 0 && rolling) { struct wt_flush_arg ra = { cfd, tick, 0 }; run_on_webthread_sync(wt_do_roll, &ra); if (ra.rc < 0) break; g_a5s_busy = CFAbsoluteTimeGetCurrent(); continue; }
""")
# ---- crash reports. A signal handler never ran for some crashes (YouTube), so a thread of our own takes the Mach exception and writes the stack down.
body("static void install_crash_handlers(", """extern kern_return_t mach_vm_read_overwrite(mach_port_t, uint64_t, uint64_t, uint64_t, uint64_t *);
static void *a5s_crash_thread(void *x) {
    mach_port_t port = (mach_port_t)(uintptr_t)x; union { mach_msg_header_t h; uint8_t b[1024]; } m; memset(&m, 0, sizeof m);
    if (mach_msg(&m.h, MACH_RCV_MSG, 0, sizeof m, port, 0, 0)) return NULL;
    uint32_t th, ex; uint64_t code[2] = { 0, 0 }, s[34]; mach_msg_type_number_t n = 68; memcpy(&th, m.b + 28, 4); memcpy(&ex, m.b + 60, 4); memcpy(code, m.b + 68, 16);
    if (thread_get_state(th, 6, (thread_state_t)s, &n)) { write_str("\\nCRASH without state\\n"); _exit(140); }
    write_str("\\nCRASH exception="); write_hex64(ex); write_str(" code="); write_hex64(code[0]); write_str(" at="); write_hex64(code[1]); write_str(" sp="); write_hex64(s[31]);
    write_str("\\n lr="); write_hex64(s[32] + 4); write_str("\\n lr="); write_hex64(s[30]); write_str("\\n");
    uint64_t f = s[29], w[2], g, low = f; int i = 0;
    for (; f && !mach_vm_read_overwrite(mach_task_self(), f, 16, (uint64_t)w, &g); i++) { if (i < 50) { write_str(" lr="); write_hex64(w[1]); write_str("\\n"); } if (w[0] <= f) break; f = w[0]; }
    write_str("webkit10 frames="); write_hex64(i); write_str(" stack used="); write_hex64(f - low); write_str("\\n"); _exit(139);
}
static void install_crash_handlers(void) {
    mach_port_t p = 0; pthread_t t; mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &p); mach_port_insert_right(mach_task_self(), p, p, MACH_MSG_TYPE_MAKE_SEND);
    if (!pthread_create(&t, NULL, a5s_crash_thread, (void *)(uintptr_t)p))
        task_set_exception_ports(mach_task_self(), EXC_MASK_BAD_ACCESS | EXC_MASK_BAD_INSTRUCTION | EXC_MASK_BREAKPOINT | EXC_MASK_ARITHMETIC, p, EXCEPTION_DEFAULT | MACH_EXCEPTION_CODES, 6);
    signal(SIGABRT, a5s_abort);
}
""")
sub("static void crash_handler(int sig, siginfo_t *si, void *uctx) {", """static void a5s_abort(int sig) {
    (void)sig; write_str("\\nCRASH abort\\n"); uint64_t *f = __builtin_frame_address(0), *n;
    for (int i = 0; i < 40 && f && !((uint64_t)f & 7); i++, f = n) { write_str(" lr="); write_hex64(f[1]); write_str("\\n"); n = (uint64_t *)f[0]; if (n <= f) break; }
    write_str("webkit10\\n"); _exit(134);
}
static void crash_handler(int sig, siginfo_t *si, void *uctx) {""")
sub('    write_str("webkit10 frames=");', '    { Dl_info d; if (dladdr((void *)s[32], &d)) { write_str("in "); write_str(d.dli_fname ? d.dli_fname : "?"); write_str(" "); write_str(d.dli_sname ? d.dli_sname : "?"); write_str(" image+"); write_hex64(s[32] - (uint64_t)d.dli_fbase); write_str("\\n"); } }\n    write_str("webkit10 frames=");')
# New variable fonts (Google's Roboto, so YouTube and many others) name their default style with name id 2. CoreGraphics of iOS 10 then calls _add_sorted_names_with_name_id(2) from itself without end
# and the engine dies. Three instructions are changed in this process's own copy: ids 0-2 are not looked up again. (Calls inside the shared cache do not go through a table, so no hook.)
sub("static void install_ios10_compat_hooks(void) {\n", """extern void sys_icache_invalidate(void *, size_t);
static void a5s_font_names(void) {
    static const uint32_t was[3] = { 0xb9402268, 0x34000c28, 0x12003d01 }, now[3] = { 0x79404261, 0x7100083f, 0x54000c09 };     /* ldr w8,[x19,#32]; cbz w8,skip; and w1,w8,#0xffff -> ldrh w1,[x19,#32]; cmp w1,#2; b.ls skip */
    Dl_info d; void *f = dlsym(RTLD_DEFAULT, "CGFontCopyFullName"); const char *r = "other CoreGraphics, left alone";
    if (f && dladdr(f, &d)) {
        uint32_t *c = (uint32_t *)((char *)d.dli_fbase + 0x3587fc); vm_address_t pg = (vm_address_t)c & ~(vm_address_t)0x3fff;
        if (!memcmp(c, was, 12)) {
            kern_return_t k = vm_protect(mach_task_self(), pg, 0x4000, 0, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
            if (!k) { memcpy(c, now, 12); k = vm_protect(mach_task_self(), pg, 0x4000, 0, VM_PROT_READ | VM_PROT_EXECUTE); sys_icache_invalidate(c, 12); }
            r = k ? "refused" : "repaired";
        }
    }
    LOG("font names in CoreGraphics: %s", r);
}
static void install_ios10_compat_hooks(void) {
    a5s_font_names();
""")
open(OUT + "/webd2.c", "w").write(s)

def run(*c): subprocess.run(c, check=True)
def syms(*f): return {l.split()[-1] for l in subprocess.run([B + "nm", "-u", *f], capture_output=True, text=True, check=True).stdout.splitlines() if l.strip() and not l.endswith(":")}
CC = [B + "clang", "-target", "arm64-apple-ios10.0", "-isysroot", SDK, "-fno-stack-protector", "-fblocks", "-w", "-I" + T, "-c"]
def link(objs, out):
    run(B + "ld", "-arch", "arm64", "-ios_version_min", "10.0", "-syslibroot", SDK, "-bind_at_load", "-e", "_main", "-o", out, *objs, "-framework", "CoreFoundation", "-lSystem")
    b = bytearray(open(out, "rb").read()); off = 32
    for _ in range(struct.unpack_from("<I", b, 16)[0]):          # the iOS 10 loader has its own name here
        c, z = struct.unpack_from("<II", b, off)
        if c == 0xe: no = struct.unpack_from("<I", b, off + 8)[0]; assert b[off+no:off+no+14] == b"/usr/lib/dyld\0"; b[off+no:off+z] = b"/usr/lib/dyld64\0".ljust(z - no, b"\0")
        off += z
    open(out, "wb").write(b); os.chmod(out, 0o755); run(B + "ldid", "-S", out)
with tempfile.TemporaryDirectory() as D, ThreadPoolExecutor() as ex:
    src = [p for p in glob.glob(T + "/bearssl/src/**/*.c", recursive=True)]; obj = [f"{D}/{i}.o" for i in range(len(src))]
    list(ex.map(lambda x: run(*CC, "-O2", f"-I{T}/bearssl/src", f"-I{T}/bearssl/inc", x[0], "-o", x[1]), zip(src, obj)))
    run(*CC, "-O2", OUT + "/tlsd.c", "-o", D + "/t.o"); run(*CC, "-O2", OUT + "/webd2.c", "-o", D + "/w.o")
    link([D + "/t.o", *obj], OUT + "/skeuse_tlsd"); link([D + "/w.o"], OUT + "/skeuse_webd2")
