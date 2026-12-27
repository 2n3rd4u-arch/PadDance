/* web_tls3.h: the page engine (webkit10_webd2.c) asks skeuse_tlsd for one request at a time, with everything a browser sends and gets back: method, all headers, body, cookies,
 * response headers, redirects. Upstream's exchange carried only the address and the user agent, so sites saw a robot and scripts, fonts and logins that need headers failed.
 * request: u32 magic, method, url, headers, body lengths; then those bytes. reply: u32 magic, status, error, headers, body lengths; then those bytes. */
#define A5S_Q3 0x51334c54u
#define A5S_R3 0x52334c54u
#define A5S_MAX_HDR 65536u
#define A5S_MAX_BODY (16u << 20)
struct a5s_resp { int status, err; char *hdr; uint8_t *body; uint32_t body_len; };

static int a5s_fetch(const char *sock, const char *method, const char *url, const char *hdr, const uint8_t *body, uint32_t blen, struct a5s_resp *r) {
    memset(r, 0, sizeof *r); r->status = -1; r->err = WK10_TLSD_SOCK_ERR;
    int fd = webkit10_tlsd_connect(sock, 60000u);
    if (fd < 0) return -1;
    uint32_t q[5] = { A5S_Q3, (uint32_t)strlen(method), (uint32_t)strlen(url), (uint32_t)strlen(hdr), blen }, a[5]; int ok = 0;
    r->err = WK10_TLSD_EOF;
    if (skeuse_web_write_full(fd, q, sizeof q) < 0 || skeuse_web_write_full(fd, method, q[1]) < 0 || skeuse_web_write_full(fd, url, q[2]) < 0 ||
        (q[3] && skeuse_web_write_full(fd, hdr, q[3]) < 0) || (blen && skeuse_web_write_full(fd, body, blen) < 0) ||
        skeuse_web_read_full(fd, a, sizeof a) < 0) goto out;
    if (a[0] != A5S_R3 || a[3] > A5S_MAX_HDR || a[4] > A5S_MAX_BODY) { r->err = WK10_TLSD_PROTO; goto out; }
    r->hdr = calloc(1, a[3] + 1); r->body = malloc(a[4] + 1);
    if (!r->hdr || !r->body || (a[3] && skeuse_web_read_full(fd, r->hdr, a[3]) < 0) || (a[4] && skeuse_web_read_full(fd, r->body, a[4]) < 0)) { r->err = WK10_TLSD_IO; goto out; }
    r->status = (int)a[1]; r->err = (int)a[2]; r->body_len = a[4]; ok = r->err == 0 && r->status > 0;
out:
    close(fd); return ok ? 0 : -1;
}

struct a5s_str { char *p; size_t n, cap; };
static void a5s_add(struct a5s_str *s, const char *t) {
    size_t l = strlen(t);
    if (s->n + l + 1 > s->cap) { size_t c = (s->n + l + 1) * 2; char *p = realloc(s->p, c); if (!p) return; s->p = p; s->cap = c; }
    memcpy(s->p + s->n, t, l + 1); s->n += l;
}
static char *a5s_utf8(CFTypeRef v) {                       /* any length; control characters dropped, so no header can be smuggled in */
    if (!v || CFGetTypeID(v) != CFStringGetTypeID()) return NULL;
    CFIndex m = CFStringGetMaximumSizeForEncoding(CFStringGetLength((CFStringRef)v), kCFStringEncodingUTF8) + 1; char *b = malloc((size_t)m), *o = b;
    if (!b || !CFStringGetCString((CFStringRef)v, b, m, kCFStringEncodingUTF8)) { free(b); return NULL; }
    for (char *i = b; *i; i++) if ((unsigned char)*i >= 0x20) *o++ = *i;
    *o = 0; return b;
}
static void a5s_header(struct a5s_str *s, CFTypeRef k, CFTypeRef v) {
    char *a = a5s_utf8(k), *b = a5s_utf8(v);
    if (a && b) { a5s_add(s, a); a5s_add(s, ": "); a5s_add(s, b); a5s_add(s, "\r\n"); }
    free(a); free(b);
}
static int a5s_has(const char *hdr, const char *name) {
    size_t n = strlen(name);
    for (const char *p = hdr; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : NULL) if (!strncasecmp(p, name, n) && p[n] == ':') return 1;
    return 0;
}
static id a5s_cookie_store(void) { Class c = g_wk.getClass("NSHTTPCookieStorage"); return c ? WK_MSG0(id, (id)c, "sharedHTTPCookieStorage") : NULL; }

static char *a5s_request_headers(id req, id url) {
    static const char *skip[] = { "host", "connection", "content-length", "accept-encoding", "transfer-encoding", "expect" };
    struct a5s_str s = { 0, 0, 0 }; a5s_add(&s, "");
    CFDictionaryRef d = (CFDictionaryRef)WK_MSG0(id, req, "allHTTPHeaderFields"); CFIndex n = d ? CFDictionaryGetCount(d) : 0;
    if (n > 0 && n < 200) {
        const void *k[200], *v[200]; CFDictionaryGetKeysAndValues(d, k, v);
        for (CFIndex i = 0; i < n; i++) {
            char *a = a5s_utf8(k[i]); int no = !a;
            for (unsigned j = 0; a && j < sizeof skip / sizeof *skip; j++) no |= !strcasecmp(a, skip[j]);
            free(a); if (!no) a5s_header(&s, k[i], v[i]);
        }
    }
    if (!a5s_has(s.p, "Cookie") && WK_MSG0(BOOL_, req, "HTTPShouldHandleCookies")) {
        id st = a5s_cookie_store(), list = st ? WK_MSG1(id, st, "cookiesForURL:", id, url) : NULL; Class c = g_wk.getClass("NSHTTPCookie");
        CFDictionaryRef f = list && c && CFArrayGetCount((CFArrayRef)list) ? (CFDictionaryRef)WK_MSG1(id, (id)c, "requestHeaderFieldsWithCookies:", id, list) : NULL;
        CFTypeRef v = f ? CFDictionaryGetValue(f, CFSTR("Cookie")) : NULL;
        if (v) a5s_header(&s, CFSTR("Cookie"), v);
    }
    if (!a5s_has(s.p, "Accept")) a5s_add(&s, "Accept: */*\r\n");
    if (!a5s_has(s.p, "Accept-Language")) {
        CFArrayRef l = CFLocaleCopyPreferredLanguages(); char *a = l && CFArrayGetCount(l) ? a5s_utf8(CFArrayGetValueAtIndex(l, 0)) : NULL;
        a5s_add(&s, "Accept-Language: "); if (a && strncmp(a, "en", 2)) { a5s_add(&s, a); a5s_add(&s, ",en;q=0.8\r\n"); } else a5s_add(&s, "en-US,en;q=0.9\r\n");
        free(a); if (l) CFRelease(l);
    }
    return s.p;
}
static uint8_t *a5s_request_body(id req, uint32_t *len) {
    id d = WK_MSG0(id, req, "HTTPBody"); *len = 0;
    if (d) {
        CFIndex n = CFDataGetLength((CFDataRef)d); uint8_t *b = n > 0 && n <= (CFIndex)A5S_MAX_BODY ? malloc((size_t)n) : NULL;
        if (b) { memcpy(b, CFDataGetBytePtr((CFDataRef)d), (size_t)n); *len = (uint32_t)n; }
        return b;
    }
    id st = WK_MSG0(id, req, "HTTPBodyStream"); uint8_t *b = NULL; size_t n = 0, cap = 0;
    if (!st) return NULL;
    WK_MSG0(void, st, "open");
    for (;;) {
        if (cap - n < 65536) { uint8_t *p = cap < A5S_MAX_BODY ? realloc(b, cap = cap * 2 + 131072) : NULL; if (!p) break; b = p; }
        long g = WK_MSG2(long, st, "read:maxLength:", uint8_t *, b + n, unsigned long, 65536ul);
        if (g <= 0) break;
        n += (size_t)g;
    }
    WK_MSG0(void, st, "close"); *len = (uint32_t)n; return b;
}
/* the reply's header lines as a dictionary; repeated ones joined, as Foundation does */
static CFMutableDictionaryRef a5s_header_dict(char *h) {
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (char *l = strchr(h, '\n'), *e; d && l && *++l; l = e) {
        e = strchr(l, '\n'); size_t n = e ? (size_t)(e - l) : strlen(l); char *c = memchr(l, ':', n);
        if (!c || c == l) continue;
        char *v = c + 1, *end = l + n;
        while (v < end && (*v == ' ' || *v == '\t')) v++;
        while (end > v && (end[-1] == '\r' || end[-1] == ' ')) end--;
        CFStringRef ks = CFStringCreateWithBytes(NULL, (UInt8 *)l, c - l, kCFStringEncodingISOLatin1, false), vs = CFStringCreateWithBytes(NULL, (UInt8 *)v, end - v, kCFStringEncodingUTF8, false);
        if (!vs) vs = CFStringCreateWithBytes(NULL, (UInt8 *)v, end - v, kCFStringEncodingISOLatin1, false);
        if (ks && vs) {
            CFMutableStringRef k = CFStringCreateMutableCopy(NULL, 0, ks); CFStringCapitalize(k, NULL);    /* "content-type" -> "Content-Type" */
            CFStringRef old = CFDictionaryGetValue(d, k), j = old ? CFStringCreateWithFormat(NULL, NULL, CFSTR("%@, %@"), old, vs) : NULL;
            CFDictionarySetValue(d, k, j ? j : vs); if (j) CFRelease(j); CFRelease(k);
        }
        if (ks) CFRelease(ks); if (vs) CFRelease(vs);
    }
    return d;
}

static void a5s_fail(id client, id proto, long code) {
    Class c = g_wk.getClass("NSError"); id e = c ? WK_MSG3(id, (id)c, "errorWithDomain:code:userInfo:", id, (id)CFSTR("NSURLErrorDomain"), long, code, id, NULL) : NULL;
    if (e) WK_MSG2(void, client, "URLProtocol:didFailWithError:", id, proto, id, e);
}
/* <meta name="referrer" content="origin-when-cross-origin"> and the strict- names are younger than this WebKit; it takes them for "never" and then the picture servers of Wikipedia refuse.
 * "origin" is the nearest it knows. Same length, padded behind the quote. */
static void a5s_referrer(uint8_t *b, size_t n) {
    static const char *w[] = { "strict-origin-when-cross-origin", "origin-when-cross-origin", "strict-origin" };
    for (uint8_t *p = b, *e; p && (p = memchr(p, '<', n - (size_t)(p - b))); p++) {
        size_t r = n - (size_t)(p - b);
        if (r < 6 || strncasecmp((char *)p, "<meta", 5) || !(e = memchr(p, '>', r > 400 ? 400 : r)) || !memmem(p, (size_t)(e - p), "referrer", 8)) continue;
        for (unsigned i = 0; i < 3; i++) {
            size_t l = strlen(w[i]); uint8_t *q = memmem(p, (size_t)(e - p), w[i], l);
            if (q && (q[-1] == '"' || q[-1] == '\'') && q[l] == q[-1]) { uint8_t c = q[-1]; memset(q, ' ', l + 1); memcpy(q, "origin", 6); q[6] = c; break; }
        }
    }
}
/* hands one finished request to the page engine */
static void a5s_deliver(struct tls_req_slot *slot, id proto, int rc, struct a5s_resp *r) {
    id client = WK_MSG0(id, proto, "client"), req = WK_MSG0(id, proto, "request"), url = req ? WK_MSG0(id, req, "URL") : NULL;
    if (!client || !url) return;
    if (rc) { LOG("request failed: %.120s err=%d", slot->url, r->err); a5s_fail(client, proto, webkit10_tlsd_err_to_nsurl(r->err)); return; }
    CFMutableDictionaryRef h = a5s_header_dict(r->hdr);
    if (!h) { a5s_fail(client, proto, -1000); return; }
    CFDictionaryRemoveValue(h, CFSTR("Transfer-Encoding"));
    id st = a5s_cookie_store(); Class cc = g_wk.getClass("NSHTTPCookie");
    if (st && cc && CFDictionaryContainsKey(h, CFSTR("Set-Cookie")) && WK_MSG0(BOOL_, req, "HTTPShouldHandleCookies")) {
        id list = WK_MSG2(id, (id)cc, "cookiesWithResponseHeaderFields:forURL:", id, (id)h, id, url);
        if (list) WK_MSG3(void, st, "setCookies:forURL:mainDocumentURL:", id, list, id, url, id, WK_MSG0(id, req, "mainDocumentURL"));
    }
    int redir = r->status == 301 || r->status == 302 || r->status == 303 || r->status == 307 || r->status == 308; CFStringRef loc = CFDictionaryGetValue(h, CFSTR("Location"));
    if (!redir && r->body_len && !CFDictionaryContainsKey(h, CFSTR("Content-Type"))) {
        CFStringRef m = CFStringCreateWithCString(NULL, webkit10_guess_mime(slot->url, r->body, r->body_len), kCFStringEncodingUTF8);
        if (m) { CFDictionarySetValue(h, CFSTR("Content-Type"), m); CFRelease(m); }
    }
    CFStringRef ty = CFDictionaryGetValue(h, CFSTR("Content-Type"));
    if (ty && CFStringHasPrefix(ty, CFSTR("text/html"))) a5s_referrer(r->body, r->body_len);
    CFStringRef cl = CFStringCreateWithFormat(NULL, NULL, CFSTR("%u"), r->body_len);
    if (!slot->is_head) CFDictionarySetValue(h, CFSTR("Content-Length"), cl);
    CFRelease(cl);
    id rsp = WK_MSG4(id, WK_MSG0(id, (id)g_wk.getClass("NSHTTPURLResponse"), "alloc"), "initWithURL:statusCode:HTTPVersion:headerFields:",
                     id, url, long, (long)r->status, id, (id)CFSTR("HTTP/1.1"), id, (id)h);
    id next = redir && loc ? WK_MSG2(id, (id)g_wk.getClass("NSURL"), "URLWithString:relativeToURL:", id, (id)loc, id, url) : NULL;
    LOG("%s %d %.100s %u bytes", slot->method, r->status, slot->url, r->body_len);
    if (!rsp) a5s_fail(client, proto, -1011);
    else if (next && !tls_slot_is_cancelled(slot)) {
        id q = WK_MSG0(id, req, "mutableCopy"); WK_MSG1(void, q, "setURL:", id, WK_MSG0(id, next, "absoluteURL"));
        WK_MSG2(void, q, "setValue:forHTTPHeaderField:", id, NULL, id, (id)CFSTR("Cookie"));
        if (strcmp(slot->method, "HEAD") && (r->status == 303 || (r->status < 303 && !strcmp(slot->method, "POST")))) {
            WK_MSG1(void, q, "setHTTPMethod:", id, (id)CFSTR("GET")); WK_MSG1(void, q, "setHTTPBody:", id, NULL);
            WK_MSG2(void, q, "setValue:forHTTPHeaderField:", id, NULL, id, (id)CFSTR("Content-Type"));
        }
        WK_MSG3(void, client, "URLProtocol:wasRedirectedToRequest:redirectResponse:", id, proto, id, q, id, rsp);
        a5s_fail(client, proto, -999);                       /* this request is over; the loader starts the next one itself */
        WK_MSG0(void, q, "release");
    } else if (!tls_slot_is_cancelled(slot)) {
        WK_MSG3(void, client, "URLProtocol:didReceiveResponse:cacheStoragePolicy:", id, proto, id, rsp, unsigned long, 1ul);
        CFDataRef data = !slot->is_head && r->body_len ? CFDataCreate(NULL, r->body, (CFIndex)r->body_len) : NULL;
        if (data && !tls_slot_is_cancelled(slot)) WK_MSG2(void, client, "URLProtocol:didLoadData:", id, proto, id, (id)data);
        if (data) CFRelease(data);
        if (!tls_slot_is_cancelled(slot)) WK_MSG1(void, client, "URLProtocolDidFinishLoading:", id, proto);
    }
    if (rsp) WK_MSG0(void, rsp, "release");
    CFRelease(h); g_a5s_busy = CFAbsoluteTimeGetCurrent();
}
