/* swipe X1 Y1 X2 Y2 MS: a finger on the glass, in points (320x568). The same point twice is a tap. For tests without a hand. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <mach/mach_time.h>
typedef const void *R; extern R IOHIDEventSystemClientCreate(R), kCFAllocatorDefault; extern void IOHIDEventSystemClientDispatchEvent(R, R), IOHIDEventSetIntegerValue(R, uint32_t, int), IOHIDEventAppendEvent(R, R), CFRelease(R);
extern R IOHIDEventCreateDigitizerEvent(R, uint64_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, float, float, float, float, float, char, char, uint32_t);
extern R IOHIDEventCreateDigitizerFingerEvent(R, uint64_t, uint32_t, uint32_t, uint32_t, float, float, float, float, float, char, char, uint32_t);
static R c;
static void put(float x, float y, int on, uint32_t mask) {
    uint64_t t = mach_absolute_time(); x /= 320; y /= 568;
    R h = IOHIDEventCreateDigitizerEvent(kCFAllocatorDefault, t, 3, 0, 0, mask, 0, x, y, 0, 0, 0, 0, on, 0), f = IOHIDEventCreateDigitizerFingerEvent(kCFAllocatorDefault, t, 1, 2, mask, x, y, 0, on ? 0.4f : 0, 0, on, on, 0);
    IOHIDEventSetIntegerValue(h, 0xb0019, 1); IOHIDEventSetIntegerValue(f, 0xb0019, 1); IOHIDEventAppendEvent(h, f); IOHIDEventSystemClientDispatchEvent(c, h); CFRelease(f); CFRelease(h);
}
int main(int n, char **v) {
    if (n < 6) return 2;
    float a = atof(v[1]), b = atof(v[2]), d = atof(v[3]), e = atof(v[4]); int k = atoi(v[5]) / 16; if (k < 2) k = 2;
    if (!(c = IOHIDEventSystemClientCreate(kCFAllocatorDefault))) { puts("no client"); return 1; }
    put(a, b, 1, 3); for (int i = 1; i <= k; i++) { usleep(16000); put(a + (d - a) * i / k, b + (e - b) * i / k, 1, 4); }
    usleep(16000); put(d, e, 0, 3); usleep(50000); return 0;
}
