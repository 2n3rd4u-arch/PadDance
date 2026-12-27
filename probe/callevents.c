/* callevents SECONDS: prints the raw call events the modem service sends (event number, fields). Long digit strings are masked. Never dials. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dlfcn.h>
#include <sys/time.h>
#include <CoreFoundation/CoreFoundation.h>
typedef void *xo; static double t0;
static double now(void) { struct timeval t; gettimeofday(&t, 0); return t.tv_sec + t.tv_usec / 1e6; }
int main(int c, char **v) {
    setvbuf(stdout, 0, _IONBF, 0); t0 = now(); void *L = dlopen("/usr/lib/libSystem.B.dylib", RTLD_NOW);
#define F(r, n, ...) r (*n)(__VA_ARGS__) = dlsym(L, #n)
    F(xo, xpc_connection_create_mach_service, const char *, void *, uint64_t); F(void, xpc_connection_set_event_handler, xo, void *); F(void, xpc_connection_resume, xo); F(xo, xpc_dictionary_create, void *, void *, size_t);
    F(void, xpc_dictionary_set_string, xo, const char *, const char *); F(void, xpc_dictionary_set_int64, xo, const char *, int64_t); F(char *, xpc_copy_description, xo); F(void, xpc_connection_send_message, xo, xo);
    xo k = xpc_connection_create_mach_service("com.apple.commcenter.xpc", 0, 0);
    xpc_connection_set_event_handler(k, ^(xo e) {
        char *s = xpc_copy_description(e); for (char *p = s; *p;) { if (isdigit(*p)) { char *q = p; while (isdigit(*q)) q++; if (q - p >= 7) memset(p, '#', q - p); p = q; } else p++; } printf("[%.2f] %s\n", now() - t0, s); free(s); });
    xpc_connection_resume(k); static const int ev[] = { 1, 2, 3, 116, 122, 174 };
    for (int i = 0; i < 6; i++) { xo m = xpc_dictionary_create(0, 0, 0); xpc_dictionary_set_string(m, "kRequest", "kRegisterNotification"); xpc_dictionary_set_int64(m, "kEvent", ev[i]); xpc_connection_send_message(k, m); }
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, atoi(v[1]), 0); sleep(atoi(v[1])); return 0;
}
