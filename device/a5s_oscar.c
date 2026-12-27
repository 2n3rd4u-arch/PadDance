/* a5s_oscar [IMAGE]: gives the M7 motion coprocessor ("Oscar") its firmware, as iOS 10's oscard does: without it accelerometer, gyroscope, compass and
 * step counter stay silent. The image is Apple's, from the 5s's own iOS 10.2.1. Stays running: the driver asks again after an Oscar restart.
 * Status without loading anything: a5s_oscar -s. Restart the M7: a5s_oscar -r. Built by device/build.sh, started by device/com.a5s.oscar.plist. */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <mach/mach.h>
#define IMAGE "/usr/standalone/firmware/oscar/CoreMotionOscarFirmware.image"
static int (*root)(int), (*iter)(int, const char *, int, int *), (*next)(int), (*rel)(int), (*cls)(int, char *), (*sopen)(int, int, int, int *), (*sclose)(int), (*eid)(int, uint64_t *);
static int (*call)(int, int, const void *, size_t, void *, size_t *);
static CFTypeRef (*prop)(int, CFStringRef, CFAllocatorRef, int);
static int find(const char *want) {   /* iOS 10 refuses iOS 6's IOServiceGetMatchingService, so look through the registry */
    int it = 0, o; char b[128]; if (iter(root(0), "IOService", 1, &it)) return 0;
    while ((o = next(it))) { b[0] = 0; cls(o, b); if (!strcmp(b, want)) break; rel(o); }
    rel(it); return o;
}
static int count(int o) { int n = 0; CFTypeRef c = o ? prop(o, CFSTR("panic-count"), 0, 0) : 0; if (c) { if (CFGetTypeID(c) == CFNumberGetTypeID()) CFNumberGetValue(c, kCFNumberIntType, &n); CFRelease(c); } return n; }
static int started(int o) { char b[8] = ""; CFTypeRef c = prop(o, CFSTR("started"), 0, 0); if (!c) return 0; if (CFGetTypeID(c) == CFStringGetTypeID()) CFStringGetCString(c, b, sizeof b, kCFStringEncodingUTF8); int r = CFGetTypeID(c) == CFBooleanGetTypeID() ? CFBooleanGetValue(c) : !strcmp(b, "yes"); CFRelease(c); return r; }
static int (*setp)(int, CFStringRef, CFTypeRef);
static void restart(void) {   /* the driver's own test switch: the M7 crashes on request, then asks for its firmware again */
    const char *in[] = {"AppleOscarCMA", "AppleOscarAccelerometer", "AppleOscarProcessor"}; int one = 1; CFNumberRef n = CFNumberCreate(0, kCFNumberIntType, &one);
    int p = find("AppleOscarProcessor"), was = count(p);
    for (int i = 0; i < 3; i++) { int o = find(in[i]), e; if (!o) continue; e = setp(o, CFSTR("PanicOscar"), n); rel(o); for (int t = 0; t < 20 && count(p) == was; t++) usleep(100000); printf("restart through %s: %x, crashes %d -> %d\n", in[i], e, was, count(p)); if (count(p) != was) break; }
}
static void message(void) { char b[256] = "none"; int o = find("AppleOscarProcessor"); if (!o) { puts("no AppleOscarProcessor"); return; } CFTypeRef m = prop(o, CFSTR("boot-message"), 0, 0); if (m && CFGetTypeID(m) == CFStringGetTypeID()) CFStringGetCString(m, b, sizeof b, kCFStringEncodingUTF8); printf("boot-message: %s\n", b); rel(o); }
int main(int c, char **v) {
    setvbuf(stdout, 0, _IOLBF, 0); void *h = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", 1); if (!h) h = dlopen("/System/Library/Frameworks/IOKit.framework/Versions/A/IOKit", 1); if (!h) return puts("no IOKit"), 1;
#define F(x, n) if (!(*(void **)&x = dlsym(h, n))) return puts("missing " n), 1
    F(root, "IORegistryGetRootEntry"); F(iter, "IORegistryEntryCreateIterator"); F(next, "IOIteratorNext"); F(rel, "IOObjectRelease"); F(cls, "IOObjectGetClass"); F(sopen, "IOServiceOpen"); F(sclose, "IOServiceClose");
    F(call, "IOConnectCallStructMethod"); F(prop, "IORegistryEntryCreateCFProperty"); F(eid, "IORegistryEntryGetRegistryEntryID");
    F(setp, "IORegistryEntrySetCFProperty"); message(); if (c > 1 && !strcmp(v[1], "-s")) return 0; if (c > 1 && !strcmp(v[1], "-r")) return restart(), 0;
    const char *f = c > 1 ? v[1] : IMAGE; struct stat s; int fd = open(f, O_RDONLY); if (fd < 0 || fstat(fd, &s)) return perror(f), 1;
    void *p = mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, fd, 0); if (p == MAP_FAILED) return perror("mmap"), 1;
    int m7 = 0, crashes = 0, idle = 0;   /* a full look through the registry costs 26 ms, so between them only its state and crash counter are read (every 2 s; full look once a minute) */
    for (uint64_t done = 0;; sleep(2)) {   /* a new AppleOscarFirmware object = a new request */
        if (!m7) m7 = find("AppleOscarProcessor"); int n = count(m7); if (done && m7 && n == crashes && started(m7) && ++idle < 30) continue;
        uint64_t id = 0; int o = find("AppleOscarFirmware"), q = 0, e; idle = 0;
        if (!o) { if (n == crashes && m7 && started(m7)) done = done ? done : 1; continue; }   /* loaded already, by an earlier run */
        eid(o, &id);
        if (id != done) { e = sopen(o, mach_task_self(), 0, &q); if (!e) { e = call(q, 0, p, s.st_size, 0, 0); sclose(q); } time_t t = time(0); printf("%.19s firmware (%lld bytes): %x, crashes %d\n", ctime(&t), (long long)s.st_size, e, n); if (!e) done = id, crashes = n; sleep(1); message(); }
        else crashes = n;
        rel(o);
    }
}
