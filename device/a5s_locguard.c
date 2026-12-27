/* libA5sLocGuard.dylib, for locationd: once iOS 6's locationd knows the phone (N51) it talks to the modem for GPS and cells, and that crashes iOS 10's CommCenter.
 * Here it cannot find those services at all: positions come from Wi-Fi, the compass from the sensors. */
#include <mach/mach.h>
#include <string.h>
#include <syslog.h>
typedef void *xpc_connection_t;
extern kern_return_t bootstrap_look_up(mach_port_t, const char *, mach_port_t *), bootstrap_look_up2(mach_port_t, const char *, mach_port_t *, int, uint64_t);
extern xpc_connection_t xpc_connection_create_mach_service(const char *, void *, uint64_t);
static int modem(const char *n) {
    static unsigned said; if (!n || !(strcasestr(n, "commcenter") || strcasestr(n, "awdd") || strcasestr(n, "baseband") || strcasestr(n, "telephony"))) return 0;
    if (said++ < 12) syslog(LOG_NOTICE, "a5s_locguard: kept from %s", n); return 1;
}
static kern_return_t look(mach_port_t b, const char *n, mach_port_t *p) { return modem(n) ? 1102 : bootstrap_look_up(b, n, p); }
static kern_return_t look2(mach_port_t b, const char *n, mach_port_t *p, int t, uint64_t f) { return modem(n) ? 1102 : bootstrap_look_up2(b, n, p, t, f); }
static xpc_connection_t xpc(const char *n, void *q, uint64_t f) { return xpc_connection_create_mach_service(modem(n) ? "com.a5s.nobody" : n, q, f); }
__attribute__((used, section("__DATA,__interpose"))) static const struct { const void *a, *b; } i[] = {{look, bootstrap_look_up}, {look2, bootstrap_look_up2}, {xpc, xpc_connection_create_mach_service}};
