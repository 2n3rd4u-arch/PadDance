/* iodump: the classes of all driver objects. iodump CLASS [NAME=NUMBER...] ...: the properties of the objects of these classes, after setting the given ones */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void show(CFTypeRef x, int d) {   /* the system's own printer dies on some drivers' numbers */
    CFTypeID t = CFGetTypeID(x); char b[512];
    if (t == CFDictionaryGetTypeID()) { int n = CFDictionaryGetCount(x); const void **k = malloc(n * 8 + 8), **v = k + n; CFDictionaryGetKeysAndValues(x, k, v); puts("{"); for (int i = 0; i < n; i++) { printf("%*s", d * 2 + 2, ""); show(k[i], d + 1); printf(" = "); show(v[i], d + 1); puts(""); } printf("%*s}", d * 2, ""); free(k); }
    else if (t == CFArrayGetTypeID()) { printf("["); for (int i = 0; i < CFArrayGetCount(x) && i < 40; i++) { show(CFArrayGetValueAtIndex(x, i), d + 1); printf(", "); } printf("]"); }
    else if (t == CFStringGetTypeID()) { CFStringGetCString(x, b, sizeof b, kCFStringEncodingUTF8); printf("%s", b); }
    else if (t == CFNumberGetTypeID()) { long long q = 0; CFNumberGetValue(x, kCFNumberSInt64Type, &q); printf("%lld", q); }
    else if (t == CFBooleanGetTypeID()) printf(CFBooleanGetValue(x) ? "yes" : "no");
    else if (t == CFDataGetTypeID()) { int n = CFDataGetLength(x); const unsigned char *q = CFDataGetBytePtr(x); printf("<"); for (int i = 0; i < n && i < 64; i++) printf("%02x", q[i]); printf(n > 64 ? "... %d>" : ">", n); }
    else printf("?");
}
int main(int c, char **v) {
    setvbuf(stdout, 0, _IONBF, 0); void *h = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", 1); if (!h) h = dlopen("/System/Library/Frameworks/IOKit.framework/Versions/A/IOKit", 1); if (!h) return puts(dlerror());
    int (*root)(int) = dlsym(h, "IORegistryGetRootEntry"), (*iter)(int, const char *, int, int *) = dlsym(h, "IORegistryEntryCreateIterator"), (*next)(int) = dlsym(h, "IOIteratorNext"), (*rel)(int) = dlsym(h, "IOObjectRelease");
    int (*props)(int, CFMutableDictionaryRef *, CFAllocatorRef, int) = dlsym(h, "IORegistryEntryCreateCFProperties"), (*name)(int, char *) = dlsym(h, "IOObjectGetClass"), (*set)(int, CFStringRef, CFTypeRef) = dlsym(h, "IORegistryEntrySetCFProperty");
    int it = 0, o, e = iter(root(0), "IOService", 1, &it); if (e) return printf("no iterator %x\n", e);   /* iOS 10 refuses iOS 6's IOServiceGetMatchingServices */
    while ((o = next(it))) { char b[128] = ""; name(o, b);
        for (int i = 1; i < c; i++) { char *q = strchr(v[i], '='), k[128] = ""; int n; 
            if (q) continue; if (strcmp(b, v[i])) continue;
            for (int j = i + 1; j < c && (q = strchr(v[j], '=')); j++) { memcpy(k, v[j], q - v[j]); k[q - v[j]] = 0; n = atoi(q + 1); printf("set %s %s=%d: %x\n", b, k, n, set(o, CFStringCreateWithCString(0, k, kCFStringEncodingUTF8), CFNumberCreate(0, kCFNumberIntType, &n))); }
            CFMutableDictionaryRef d = 0; e = props(o, &d, 0, 0); printf("=== %s %x\n", b, e); if (d) show(d, 0); puts(""); }
        if (c == 1) puts(b); rel(o); }
    return 0;
}
