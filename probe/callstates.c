/* callstates NUMBER SECONDS: dials, prints every state change iOS 6 is told about, and ends the call after SECONDS the way the End button does (CTCallDisconnect).
   callstates - SECONDS: only listens (for incoming calls). Run with DYLD_INSERT_LIBRARIES=A5sCTCalls.dylib. */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
static CFAbsoluteTime t0; static CFTypeRef call; static int (*st)(CFTypeRef); static void (*hang)(CFTypeRef); static CFArrayRef (*cur)(CFAllocatorRef); static int (*start)(CFTypeRef, double *);
static double now(void) { return CFAbsoluteTimeGetCurrent() - t0; }
static void ev(CFNotificationCenterRef c, void *o, CFStringRef n, const void *obj, CFDictionaryRef i) {
    char b[120] = ""; CFStringGetCString(n, b, 120, kCFStringEncodingUTF8); int v = -1; CFNumberRef s = i ? CFDictionaryGetValue(i, CFSTR("kCTCallStatus")) : 0; if (s && CFGetTypeID(s) == CFNumberGetTypeID()) CFNumberGetValue(s, kCFNumberIntType, &v);
    CFTypeRef k = i ? CFDictionaryGetValue(i, CFSTR("kCTCall")) : 0; double s0 = 0; if (k) start(k, &s0); printf("%.1f %s status %d object %d same %d started %.1f\n", now(), b, v, k ? st(k) : -1, k == call, s0 ? s0 - t0 : 0); }
static void end(CFRunLoopTimerRef t, void *x) { if (call) { printf("%.1f END, status %d\n", now(), st(call)); hang(call); } }
int main(int c, char **v) {
    setvbuf(stdout, 0, _IONBF, 0); if (c < 3) return 1; void *h = dlopen("/System/Library/Frameworks/CoreTelephony.framework/CoreTelephony", RTLD_NOW);
    CFTypeRef (*dial)(CFStringRef) = dlsym(h, "CTCallDial"); void *(*ctr)(void) = dlsym(h, "CTTelephonyCenterGetDefault"); void (*obs)(void *, void *, CFNotificationCallback, CFStringRef, void *, int) = dlsym(h, "CTTelephonyCenterAddObserver");
    st = dlsym(h, "CTCallGetStatus"); hang = dlsym(h, "CTCallDisconnect"); cur = dlsym(h, "CTCopyCurrentCalls"); start = dlsym(h, "CTCallGetStartTime"); t0 = CFAbsoluteTimeGetCurrent();
    CFStringRef *name = dlsym(h, "kCTCallStatusChangeNotification"); obs(ctr(), 0, ev, *name, 0, 4);
    if (v[1][0] != '-') { call = dial(CFStringCreateWithCString(0, v[1], kCFStringEncodingUTF8)); printf("%.1f dialled, status %d\n", now(), call ? st(call) : -1);
        CFRunLoopAddTimer(CFRunLoopGetCurrent(), CFRunLoopTimerCreate(0, t0 + atoi(v[2]), 0, 0, 0, (void *)end, 0), kCFRunLoopDefaultMode); }
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, atoi(v[2]) + 4, 0); CFArrayRef a = cur(0); printf("%.1f calls left %d\n", now(), a ? (int)CFArrayGetCount(a) : 0); return 0;
}
