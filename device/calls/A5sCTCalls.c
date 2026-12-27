/* Call states for iOS 6 programs when the modem service is the one from iOS 10.
 *
 * 1. iOS 10 added a call state (3, "ringing at the other side"), so every later number moved by one. iOS 6 took an outgoing call for an
 *    incoming one, and "End" went out as "send to voicemail". The low four bits of kCallFlags are put back to iOS 6's numbers here.
 * 2. iOS 10 announces a change of state as kNotificationEvent 1 with a kCTCallProcessing dictionary. iOS 6 drops that, so its screen
 *    never learned that a call was answered or had ended. The message is rewritten to the form iOS 6 reads (kNotificationFlag + kArgs).
 *
 * 3. iOS 6 programs subscribe to "all events" (-1). iOS 10 refuses that ("not permitted to register for event kCTEventAll"), so nothing
 *    arrived at all. The call state event is asked for by its number in addition.
 *
 * Only CoreTelephony's own pointers to three xpc functions are changed, in the memory of the processes named in the plist. */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <stdlib.h>
#include <string.h>
typedef void *xo;
typedef void (^handler_t)(xo);
#define FUNCS(F) \
    F(xo, xpc_dictionary_create, const char *const *, const xo *, size_t) F(xo, xpc_dictionary_get_value, xo, const char *) F(void, xpc_dictionary_set_value, xo, const char *, xo) \
    F(int64_t, xpc_dictionary_get_int64, xo, const char *) F(void, xpc_dictionary_set_int64, xo, const char *, int64_t) F(const char *, xpc_dictionary_get_string, xo, const char *) \
    F(void, xpc_dictionary_set_string, xo, const char *, const char *) F(void, xpc_dictionary_set_bool, xo, const char *, bool) F(void, xpc_dictionary_set_data, xo, const char *, const void *, size_t) \
    F(xo, xpc_array_create, const xo *, size_t) F(void, xpc_array_append_value, xo, xo) F(xo, xpc_int64_create, int64_t) F(void, xpc_release, xo) F(xo, xpc_get_type, xo) \
    F(void, xpc_connection_send_message, xo, xo) F(void, xpc_connection_set_event_handler, xo, handler_t) F(xo, xpc_connection_send_message_with_reply_sync, xo, xo)
#define DECL(r, n, ...) static r (*p_##n)(__VA_ARGS__);
FUNCS(DECL)
static xo type_dict, type_int;

static int64_t old_flags(int64_t f) { int s = f & 15; return s >= 3 && s <= 7 ? f - 1 : f; }

static xo get(xo d, const char *k, xo type) { xo v = p_xpc_dictionary_get_value(d, k); return v && p_xpc_get_type(v) == type ? v : NULL; }

/* The iOS 6 form of a call state message, or NULL if this is some other message. */
static xo translate(xo m) {
    if (p_xpc_get_type(m) != type_dict || p_xpc_dictionary_get_int64(m, "kNotificationEvent") != 1) return NULL;
    xo add = get(m, "kNotificationAdditional", type_dict), c = add ? get(add, "kCTCallProcessing", type_dict) : NULL;
    if (!c || !get(c, "kCallFlags", type_int)) return NULL;
    const char *u = p_xpc_dictionary_get_string(c, "kUuid"), *num = p_xpc_dictionary_get_string(c, "kPhoneNumber"), *name = p_xpc_dictionary_get_string(c, "kCallName"), *src = p_xpc_dictionary_get_string(c, "kSource");
    CFStringRef us = u ? CFStringCreateWithCString(NULL, u, kCFStringEncodingUTF8) : NULL; if (!us) return NULL;
    CFUUIDRef id = CFUUIDCreateFromString(NULL, us); CFRelease(us); if (!id) return NULL;
    CFUUIDBytes b = CFUUIDGetUUIDBytes(id); CFRelease(id);
    int64_t flags = old_flags(p_xpc_dictionary_get_int64(c, "kCallFlags")), ended = (flags & 15) == 4;
    /* start, length, history record, flags, contact, -, start of the session; the length is only filled in once the call is over */
    int64_t a[7] = { p_xpc_dictionary_get_int64(c, "kCallStartTime"), ended ? p_xpc_dictionary_get_int64(c, "kCallDuration") : 0, -1, flags,
                     get(c, "kExternalId", type_int) ? p_xpc_dictionary_get_int64(c, "kExternalId") : -1, 0, p_xpc_dictionary_get_int64(c, "kCallSessionStart") };
    xo args = p_xpc_array_create(NULL, 0), r = p_xpc_dictionary_create(NULL, NULL, 0);
    for (int i = 0; i < 7; i++) { xo n = p_xpc_int64_create((int32_t)a[i]); p_xpc_array_append_value(args, n); p_xpc_release(n); }
    p_xpc_dictionary_set_bool(r, "kNotificationFlag", true); p_xpc_dictionary_set_int64(r, "kEvent", 1); p_xpc_dictionary_set_data(r, "kUuid", &b, sizeof b); p_xpc_dictionary_set_value(r, "kArgs", args); p_xpc_release(args);
    /* iOS 6 copies these into fixed buffers of 256 bytes */
    if (num && *num && strlen(num) < 255) p_xpc_dictionary_set_string(r, "kStr1", num);
    if (name && *name && strlen(name) < 255) p_xpc_dictionary_set_string(r, "kStr2", name);
    if (src && *src && strlen(src) < 255) p_xpc_dictionary_set_string(r, "kLStr", src);
    return r;
}

static void my_set_event_handler(xo conn, handler_t h) {
    if (!h) { p_xpc_connection_set_event_handler(conn, h); return; }
    p_xpc_connection_set_event_handler(conn, ^(xo m) { xo t = translate(m); h(t ? t : m); if (t) p_xpc_release(t); });
}

static xo my_send_sync(xo conn, xo m) {
    xo r = p_xpc_connection_send_message_with_reply_sync(conn, m);
    if (r && p_xpc_get_type(r) == type_dict && get(r, "kCallFlags", type_int)) p_xpc_dictionary_set_int64(r, "kCallFlags", old_flags(p_xpc_dictionary_get_int64(r, "kCallFlags")));
    return r;
}

static void my_send(xo conn, xo m) {
    p_xpc_connection_send_message(conn, m);
    if (p_xpc_get_type(m) != type_dict || p_xpc_dictionary_get_int64(m, "kEvent") != -1) return;
    const char *q = p_xpc_dictionary_get_string(m, "kRequest"); if (!q || (strcmp(q, "kRegisterNotification") && strcmp(q, "kUnregisterNotification"))) return;
    xo n = p_xpc_dictionary_create(NULL, NULL, 0); p_xpc_dictionary_set_string(n, "kRequest", q); p_xpc_dictionary_set_int64(n, "kEvent", 1); p_xpc_connection_send_message(conn, n); p_xpc_release(n);
}

static int rebind(const struct mach_header *mh, const char *sym, void *to) {
    const struct load_command *c = (const void *)(mh + 1); const struct symtab_command *st = NULL; const struct dysymtab_command *dy = NULL; const struct segment_command *le = NULL, *tx = NULL; int n = 0;
    for (uint32_t i = 0; i < mh->ncmds; i++, c = (const void *)((const char *)c + c->cmdsize)) {
        const struct segment_command *s = (const void *)c;
        if (c->cmd == LC_SYMTAB) st = (const void *)c; else if (c->cmd == LC_DYSYMTAB) dy = (const void *)c;
        else if (c->cmd == LC_SEGMENT && !strcmp(s->segname, "__LINKEDIT")) le = s; else if (c->cmd == LC_SEGMENT && !strcmp(s->segname, "__TEXT")) tx = s;
    }
    if (!st || !dy || !le || !tx) return 0;
    uintptr_t slide = (uintptr_t)mh - tx->vmaddr, base = le->vmaddr + slide - le->fileoff;
    const uint32_t *ind = (const void *)(base + dy->indirectsymoff); const struct nlist *nl = (const void *)(base + st->symoff); const char *str = (const char *)(base + st->stroff);
    c = (const void *)(mh + 1);
    for (uint32_t i = 0; i < mh->ncmds; i++, c = (const void *)((const char *)c + c->cmdsize)) {
        if (c->cmd != LC_SEGMENT) continue;
        const struct segment_command *s = (const void *)c; const struct section *x = (const void *)(s + 1);
        for (uint32_t k = 0; k < s->nsects; k++, x++) {
            uint32_t t = x->flags & SECTION_TYPE; if (t != S_LAZY_SYMBOL_POINTERS && t != S_NON_LAZY_SYMBOL_POINTERS) continue;
            void **slot = (void **)(x->addr + slide);
            for (uint32_t j = 0; j < x->size / 4; j++) { uint32_t q = ind[x->reserved1 + j]; if (!(q & (INDIRECT_SYMBOL_LOCAL | INDIRECT_SYMBOL_ABS)) && q < st->nsyms && !strcmp(str + nl[q].n_un.n_strx, sym)) { slot[j] = to; n++; } }
        }
    }
    return n;
}

__attribute__((constructor)) static void start(void) {
    if (kCFCoreFoundationVersionNumber >= 800) return; /* iOS 6 only */
    void *ct = dlopen("/System/Library/Frameworks/CoreTelephony.framework/CoreTelephony", RTLD_NOW), *sys = dlopen("/usr/lib/libSystem.B.dylib", RTLD_NOW), *f = ct ? dlsym(ct, "CTCallDial") : NULL; Dl_info in;
    if (!f || !sys || !dladdr(f, &in)) return;
#define LOAD(r, n, ...) if (!(p_##n = dlsym(sys, #n))) return;
    FUNCS(LOAD)
    if (!(type_dict = dlsym(sys, "_xpc_type_dictionary")) || !(type_int = dlsym(sys, "_xpc_type_int64"))) return;
    rebind(in.dli_fbase, "_xpc_connection_set_event_handler", my_set_event_handler); rebind(in.dli_fbase, "_xpc_connection_send_message", my_send); rebind(in.dli_fbase, "_xpc_connection_send_message_with_reply_sync", my_send_sync);
}
