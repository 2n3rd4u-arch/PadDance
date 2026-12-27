/* sensors [SECONDS]: what iOS 6 apps get from the motion sensors (CoreMotion), and every sensor event of the HID system (light, proximity, compass...). */
#import <Foundation/Foundation.h>
#import <CoreMotion/CoreMotion.h>
#include <dlfcn.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <mach/mach_time.h>
static int seen[64]; static double last[64][3];
static double (*fv)(void *, int); static int (*ty)(void *);
static void ev(void *t, void *r, void *s, void *e) { int k = ty(e); if (k < 0 || k > 63) return; seen[k]++; for (int i = 0; i < 3; i++) last[k][i] = fv(e, k << 16 | i); }
int main(int c, char **v) { @autoreleasepool {
    double sec = c > 1 ? atof(v[1]) : 3; void *io = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", 1); if (!io) io = dlopen("/System/Library/Frameworks/IOKit.framework/Versions/A/IOKit", 1);
    void *(*mk)(void *) = dlsym(io, "IOHIDEventSystemClientCreate"); void (*sch)(void *, CFRunLoopRef, CFStringRef) = dlsym(io, "IOHIDEventSystemClientScheduleWithRunLoop"), (*reg)(void *, void *, void *, void *) = dlsym(io, "IOHIDEventSystemClientRegisterEventCallback");
    CFArrayRef (*svcs)(void *) = dlsym(io, "IOHIDEventSystemClientCopyServices"); CFTypeRef (*pr)(const void *, CFStringRef) = dlsym(io, "IOHIDServiceClientCopyProperty"); int (*sp)(const void *, CFStringRef, CFTypeRef) = dlsym(io, "IOHIDServiceClientSetProperty");
    fv = dlsym(io, "IOHIDEventGetFloatValue"); ty = dlsym(io, "IOHIDEventGetType"); printf("hid client: %d %d %d %d\n", !!mk, !!reg, !!svcs, !!fv);
    void *q = mk ? mk(0) : 0; if (q && reg) { reg(q, ev, 0, 0); sch(q, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode); }
    if (q && svcs && !(c > 2 && !strcmp(v[2], "watch"))) { CFArrayRef a = svcs(q); for (int i = 0; a && i < CFArrayGetCount(a); i++) { const void *s = CFArrayGetValueAtIndex(a, i); id p = (id)pr(s, CFSTR("PrimaryUsagePage")), u = (id)pr(s, CFSTR("PrimaryUsage")), n = (id)pr(s, CFSTR("Product")), k = (id)pr(s, CFSTR("IOClass")); printf("service page %s usage %s %s %s\n", [[p description] UTF8String] ?: "-", [[u description] UTF8String] ?: "-", [[k description] UTF8String] ?: "", [[n description] UTF8String] ?: ""); } }
    if (c > 2 && !strcmp(v[2], "light")) {   /* the light sensor by itself, with and without iOS 6's automatic brightness */
        void *bk = dlopen("/System/Library/PrivateFrameworks/BackBoardServices.framework/BackBoardServices", 1); int (*ex)(void) = dlsym(bk, "BKSHIDServicesAmbientLightSensorExists"); void (*en)(int) = dlsym(bk, "BKSHIDServicesAmbientLightSensorEnableAutoBrightness");
        CFTypeRef (*ce)(const void *, int64_t, int32_t, int64_t) = dlsym(io, "IOHIDServiceClientCopyEvent"); long (*iv)(CFTypeRef, int) = dlsym(io, "IOHIDEventGetIntegerValue"); printf("light sensor exists: %d, enable function %d, copy event %d\n", ex ? ex() : -1, !!en, !!ce);
        const void *als = 0; CFArrayRef a = svcs(q); for (int i = 0; a && i < CFArrayGetCount(a); i++) { const void *s = CFArrayGetValueAtIndex(a, i); if ([(id)pr(s, CFSTR("PrimaryUsagePage")) intValue] == 0xff00 && [(id)pr(s, CFSTR("PrimaryUsage")) intValue] == 4) als = s; }
        if (!als) return puts("no light sensor service"), 1; if (c > 3 && en) { en(atoi(v[3])); printf("automatic brightness: %s\n", v[3]); } else printf("set interval: %d\n", sp(als, CFSTR("ReportInterval"), (CFTypeRef)@200000));
        int (*ssp)(void *, CFStringRef, CFTypeRef) = dlsym(io, "IOHIDEventSystemClientSetProperty"); if (c > 4) printf("log mask: %d\n", ssp(q, CFSTR("AutoBrightnessLogMask"), (CFTypeRef)[NSNumber numberWithInt:strtoul(v[4], 0, 0)]));
        for (double t = 0; t < sec; t += .5) { CFRunLoopRunInMode(kCFRunLoopDefaultMode, .5, 0); CFTypeRef e = ce(als, 12, 0, 0); printf("%s interval %s level %ld channels %ld %ld\n", e ? "event" : "no event", [[(id)pr(als, CFSTR("ReportInterval")) description] UTF8String] ?: "-", e ? iv(e, 12 << 16) : -1, e ? iv(e, 12 << 16 | 1) : -1, e ? iv(e, 12 << 16 | 2) : -1); }
        return 0; }
    if (c > 2 && !strcmp(v[2], "watch")) {   /* for tests by hand: proximity on as in a call, prints which side is up, near/far and light when they change */
        void *bk = dlopen("/System/Library/PrivateFrameworks/BackBoardServices.framework/BackBoardServices", 1); void (*en)(int) = dlsym(bk, "BKSHIDServicesRequestProximityDetectionMode"); if (en) en(3);
        int (*nr)(const char *, int *) = dlsym(RTLD_DEFAULT, "notify_register_check"), (*ng)(int, uint64_t *) = dlsym(RTLD_DEFAULT, "notify_get_state"), (*nc)(int, int *) = dlsym(RTLD_DEFAULT, "notify_check"); int tk = 0, was = -1, sp0 = 0, sl0 = 0; nr("com.apple.backboard.proximity.changed", &tk);
        CMMotionManager *w = [CMMotionManager new]; w.accelerometerUpdateInterval = .05; [w startAccelerometerUpdates]; CFAbsoluteTime end = CFAbsoluteTimeGetCurrent() + sec; setvbuf(stdout, 0, _IOLBF, 0);
        while (CFAbsoluteTimeGetCurrent() < end) @autoreleasepool { CFRunLoopRunInMode(kCFRunLoopDefaultMode, .1, 0); CMAcceleration g = w.accelerometerData.acceleration; int side = fabs(g.z) > .8 ? g.z < 0 ? 1 : 2 : fabs(g.y) > .8 ? g.y < 0 ? 3 : 4 : fabs(g.x) > .8 ? g.x < 0 ? 5 : 6 : was, ch = 0; uint64_t st = 0; time_t t = time(0); char h[16]; strftime(h, sizeof h, "%T", localtime(&t));
            if (side != was) { was = side; const char *n[] = {"face up", "face down", "upright", "upside down", "on the left side", "on the right side"}; if (side > 0) printf("%s %s\n", h, n[side - 1]); }
            nc(tk, &ch); if (ch) { ng(tk, &st); printf("%s proximity notice, state %llu\n", h, st); } if (seen[14] != sp0) sp0 = seen[14], printf("%s proximity event %.1f %.1f\n", h, last[14][0], last[14][1]); if (seen[12] != sl0) sl0 = seen[12], printf("%s light event %.1f\n", h, last[12][0]); }
        if (en) en(0); return 0; }
    if (c > 2 && !strcmp(v[2], "near")) {   /* proximity: "near 1" asks backboardd for it, as an app in a call does */
        void *bk = dlopen("/System/Library/PrivateFrameworks/BackBoardServices.framework/BackBoardServices", 1); void (*en)(int) = dlsym(bk, "BKSHIDServicesRequestProximityDetectionMode"); printf("function %d\n", !!en); if (en) en(c > 3 ? atoi(v[3]) : 1);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, sec, 0); if (en) en(0); printf("proximity events: %d, last %.1f %.1f\n", seen[14], last[14][0], last[14][1]); return 0; }
    CMMotionManager *m = [CMMotionManager new]; printf("available: accelerometer %d gyro %d magnetometer %d device motion %d\n", m.accelerometerAvailable, m.gyroAvailable, m.magnetometerAvailable, m.deviceMotionAvailable);
    __block int na = 0, ng = 0, nm = 0, nd = 0; __block CMAcceleration A; __block CMRotationRate G; __block CMMagneticField M; __block CMAcceleration V; NSOperationQueue *Q = [NSOperationQueue mainQueue];
    m.accelerometerUpdateInterval = m.gyroUpdateInterval = m.magnetometerUpdateInterval = m.deviceMotionUpdateInterval = .02;
    [m startAccelerometerUpdatesToQueue:Q withHandler:^(CMAccelerometerData *d, NSError *e) { na++; A = d.acceleration; }]; [m startGyroUpdatesToQueue:Q withHandler:^(CMGyroData *d, NSError *e) { ng++; G = d.rotationRate; }];
    [m startMagnetometerUpdatesToQueue:Q withHandler:^(CMMagnetometerData *d, NSError *e) { nm++; M = d.magneticField; }]; [m startDeviceMotionUpdatesToQueue:Q withHandler:^(CMDeviceMotion *d, NSError *e) { nd++; V = d.gravity; }];
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, sec, 0);
    printf("accelerometer %4d: %.3f %.3f %.3f g\ngyro          %4d: %.4f %.4f %.4f rad/s\nmagnetometer  %4d: %.1f %.1f %.1f uT\ngravity       %4d: %.3f %.3f %.3f\n", na, A.x, A.y, A.z, ng, G.x, G.y, G.z, nm, M.x, M.y, M.z, nd, V.x, V.y, V.z);
    for (int i = 0; i < 64; i++) if (seen[i]) printf("hid event type %d: %d, last %.3f %.3f %.3f\n", i, seen[i], last[i][0], last[i][1], last[i][2]);
} return 0; }
