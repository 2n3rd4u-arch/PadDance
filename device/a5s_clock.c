/* a5s_clock: lets the processor speed up while something moves on the screen.
 * Above 25 pictures/s the governor of iOS 10's kernel (AppleCLPC) stops looking at the load and waits for hints that only iOS 10's graphics give:
 * the A7 stayed near 300 MHz of its 1300, whatever the load. With the limit at 120 it always goes by the load. Lasts until the next boot. */
#include <CoreFoundation/CoreFoundation.h>
typedef unsigned io_object_t;   /* the SDK hides these calls on iOS */
io_object_t IORegistryGetRootEntry(unsigned), IOIteratorNext(io_object_t);
int IORegistryEntryCreateIterator(io_object_t, const char *, unsigned, io_object_t *), IOObjectGetClass(io_object_t, char *), IOObjectRelease(io_object_t), IORegistryEntrySetCFProperties(io_object_t, CFTypeRef);
#include <stdio.h>
#include <string.h>
int main(void) {
    io_object_t it = 0, o; int fps = 120 << 16, r = 1; CFNumberRef n = CFNumberCreate(0, kCFNumberIntType, &fps);
    CFStringRef k = CFSTR("UIRunningThresholdFPS"); CFDictionaryRef d = CFDictionaryCreate(0, (void *)&k, (void *)&n, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    IORegistryEntryCreateIterator(IORegistryGetRootEntry(0), "IOService", 1, &it);   /* iOS 10 refuses iOS 6's IOServiceGetMatchingServices */
    while (r && (o = IOIteratorNext(it))) { char c[128] = ""; IOObjectGetClass(o, c); if (!strcmp(c, "AppleS5L8960XCLPC")) r = IORegistryEntrySetCFProperties(o, d); IOObjectRelease(o); }
    return r != 0;
}
