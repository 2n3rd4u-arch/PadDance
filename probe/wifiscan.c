/* wifiscan PREFIX: what the access points whose name starts with PREFIX announce (security, channel, all of the driver's fields). Only listens; does not join. armv7s, iOS 6, root. */
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#include <CoreFoundation/CoreFoundation.h>
int main(int c, char **v) {
    void *h = dlopen("/System/Library/SystemConfiguration/IPConfiguration.bundle/IPConfiguration", RTLD_NOW); const char *L[] = { "/System/Library/PrivateFrameworks/MobileWiFi.framework/MobileWiFi", "/System/Library/PrivateFrameworks/Apple80211.framework/Apple80211", "/usr/lib/libApple80211.dylib", 0 };
    void *f = dlsym(RTLD_DEFAULT, "Apple80211Open"); for (int i = 0; !f && L[i]; i++) if ((h = dlopen(L[i], RTLD_NOW))) f = dlsym(h, "Apple80211Open");
    if (!f) f = h ? dlsym(h, "Apple80211Open") : 0;
    if (!f) { puts("no Apple80211 here"); return 1; }
    int (*op)(void **) = f, (*bi)(void *, CFStringRef) = dlsym(h, "Apple80211BindToInterface"), (*sc)(void *, CFArrayRef *, CFDictionaryRef) = dlsym(h, "Apple80211Scan");
    void *r = 0; int a = op(&r), b = bi(r, CFSTR("en0")); CFArrayRef l = 0; CFDictionaryRef q = CFDictionaryCreateMutable(0, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    int s = sc(r, &l, q); printf("open %d bind %d scan %d, %ld networks\n", a, b, s, l ? CFArrayGetCount(l) : 0L);
    CFStringRef p = CFStringCreateWithCString(0, c > 1 ? v[1] : "", kCFStringEncodingUTF8);
    for (CFIndex i = 0; l && i < CFArrayGetCount(l); i++) {
        CFDictionaryRef d = CFArrayGetValueAtIndex(l, i); CFStringRef n = CFDictionaryGetValue(d, CFSTR("SSID_STR"));
        if (!n || !CFStringHasPrefix(n, p)) continue;
        CFDataRef x = CFPropertyListCreateXMLData(0, d); fwrite(CFDataGetBytePtr(x), 1, CFDataGetLength(x), stdout); puts("====");
    }
    return 0;
}
