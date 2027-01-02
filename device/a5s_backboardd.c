/* a5s_backboardd: launch wrapper for backboardd (PadDance j85m).
 * Reads the GPU settings pane pref "gpu" (com.skeuse.enhancements, Settings > GPU settings)
 *   gpu on (default):  CA_NO_ACCEL=0 CA_ENABLE_OGL=1   (GPU compositing; rotations split, see docs/STATUS.md)
 *   gpu off:           CA_NO_ACCEL=1 CA_ENABLE_OGL=0   (software compositing; rotation works, UI slow)
 * Absent pref = on, so a fresh install behaves exactly as before this wrapper existed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <syslog.h>
#include <CoreFoundation/CoreFoundation.h>

#define PREF_PATH "/var/mobile/Library/Preferences/com.skeuse.enhancements.plist"
#define REAL_BB "/usr/libexec/backboardd"

static int gpu_enabled(void) {
    FILE *f = fopen(PREF_PATH, "rb");
    if (!f) return 1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > (1 << 20)) { fclose(f); return 1; }
    uint8_t *buf = malloc(n);
    if (!buf || fread(buf, 1, n, f) != (size_t)n) { free(buf); fclose(f); return 1; }
    fclose(f);
    CFDataRef data = CFDataCreate(kCFAllocatorDefault, buf, n);
    free(buf);
    if (!data) return 1;
    CFPropertyListRef pl = CFPropertyListCreateWithData(kCFAllocatorDefault, data, 0, NULL, NULL);
    CFRelease(data);
    if (!pl || CFGetTypeID(pl) != CFDictionaryGetTypeID()) return 1;
    CFStringRef key = CFStringCreateWithCString(kCFAllocatorDefault, "gpu", kCFStringEncodingUTF8);
    const void *v = key ? CFDictionaryGetValue(pl, key) : NULL;
    int on = 1;
    if (v && CFGetTypeID(v) == CFBooleanGetTypeID()) on = CFBooleanGetValue(v);
    if (key) CFRelease(key);
    CFRelease(pl);
    return on;
}

int main(void) {
    openlog("a5s_backboardd", LOG_PID, LOG_DAEMON);
    if (gpu_enabled()) {
        setenv("CA_NO_ACCEL", "0", 1);
        setenv("CA_ENABLE_OGL", "1", 1);
        syslog(LOG_ERR, "a5s_backboardd: GPU compositing on (com.skeuse.enhancements gpu=on/absent)");
    } else {
        setenv("CA_NO_ACCEL", "1", 1);
        setenv("CA_ENABLE_OGL", "0", 1);
        syslog(LOG_ERR, "a5s_backboardd: GPU compositing OFF (software; Settings > Skeuse > GPU Rendering)");
    }
    closelog();
    char *argv[] = { REAL_BB, NULL };
    execv(REAL_BB, argv);
    _exit(1);
}
