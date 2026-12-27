/* vetest IN.nv12 W H FRAMES BITRATE OUT.h264: encodes raw pictures (the file is repeated as needed) through iOS 6's VideoToolbox and says how fast */
#include <CoreFoundation/CoreFoundation.h>
#include <CoreMedia/CoreMedia.h>
#include <CoreVideo/CoreVideo.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
static FILE *o; static int got, bad, keys; static size_t bytes;
static double now(void) { struct timeval t; gettimeofday(&t, 0); return t.tv_sec * 1e3 + t.tv_usec / 1e3; }
static void nal(const uint8_t *p, size_t n) { fwrite("\0\0\0\1", 1, 4, o); fwrite(p, 1, n, o); }
static void out(void *rc, void *fr, OSStatus st, uint32_t flags, CMSampleBufferRef s) {
    if (st || !s) { if (bad++ < 5) printf("picture failed: %d flags %u\n", (int)st, (unsigned)flags); return; }
    if (!got++) {   /* avcC: one SPS, one PPS */
        CFDictionaryRef a = CMFormatDescriptionGetExtension(CMSampleBufferGetFormatDescription(s), CFSTR("SampleDescriptionExtensionAtoms")); CFDataRef d = a ? CFDictionaryGetValue(a, CFSTR("avcC")) : 0;
        if (!d) { puts("no avcC"); return; }
        const uint8_t *p = CFDataGetBytePtr(d); int n = p[6] << 8 | p[7]; nal(p + 8, n); const uint8_t *q = p + 8 + n + 1; nal(q + 2, q[0] << 8 | q[1]); printf("profile %d level %d\n", p[1], p[3]);
    }
    CMBlockBufferRef b = CMSampleBufferGetDataBuffer(s); size_t n = CMBlockBufferGetDataLength(b), i = 0; uint8_t *x = malloc(n); CMBlockBufferCopyDataBytes(b, 0, n, x); bytes += n;
    while (i + 4 < n) { size_t l = x[i] << 24 | x[i+1] << 16 | x[i+2] << 8 | x[i+3]; if ((x[i+4] & 31) == 5) keys++; nal(x + i + 4, l); i += 4 + l; }
    free(x);
}
int main(int c, char **v) {
    int W = atoi(v[2]), H = atoi(v[3]), N = atoi(v[4]), rate = atoi(v[5]); size_t z = W * H * 3 / 2; FILE *f = fopen(v[1], "rb"); fseek(f, 0, 2); int K = ftell(f) / z; rewind(f); o = fopen(v[6], "wb"); setvbuf(stdout, 0, _IOLBF, 0);
    void *vt = dlopen("/System/Library/PrivateFrameworks/VideoToolbox.framework/VideoToolbox", 1); if (!vt) vt = dlopen("/System/Library/Frameworks/VideoToolbox.framework/VideoToolbox", 1);
    int (*create)(void *, int, int, uint32_t, void *, void *, void *, void *, void *, void **) = dlsym(vt, "VTCompressionSessionCreate"); int (*set)(void *, CFStringRef, CFTypeRef) = dlsym(vt, "VTSessionSetProperty");
    int (*enc)(void *, CVImageBufferRef, CMTime, CMTime, void *, void *, uint32_t *) = dlsym(vt, "VTCompressionSessionEncodeFrame"); int (*done)(void *, CMTime) = dlsym(vt, "VTCompressionSessionCompleteFrames"); void (*inval)(void *) = dlsym(vt, "VTCompressionSessionInvalidate");
    void *s = 0; printf("session %d\n", create(0, W, H, 'avc1', 0, 0, 0, out, 0, &s)); CFNumberRef r = CFNumberCreate(0, kCFNumberIntType, &rate); printf("bit rate %d\n", set(s, CFSTR("AverageBitRate"), r));
    CFDictionaryRef e = CFDictionaryCreate(0, 0, 0, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks); CFStringRef k = kCVPixelBufferIOSurfacePropertiesKey; CFDictionaryRef a = CFDictionaryCreate(0, (void *)&k, (void *)&e, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CVPixelBufferRef pb[16]; if (K > 16) K = 16; if (K > N) K = N;
    for (int i = 0; i < K; i++) { if (CVPixelBufferCreate(0, W, H, '420v', a, &pb[i])) return puts("no buffer"); CVPixelBufferLockBaseAddress(pb[i], 0);
        for (int p = 0; p < 2; p++) for (int y = 0; y < (p ? H / 2 : H); y++) fread((uint8_t *)CVPixelBufferGetBaseAddressOfPlane(pb[i], p) + y * CVPixelBufferGetBytesPerRowOfPlane(pb[i], p), 1, W, f);
        CVPixelBufferUnlockBaseAddress(pb[i], 0); }
    double t = now(); for (int i = 0; i < N; i++) { uint32_t fl = 0; int q = i % (2 * K); int x = enc(s, pb[q < K ? q : 2 * K - 1 - q], CMTimeMake(i, 30), CMTimeMake(1, 30), 0, 0, &fl); if (x) { printf("encode %d: %d\n", i, x); break; } }
    int x = done(s, kCMTimeInvalid); t = now() - t; fclose(o); printf("complete %d: in %d out %d bad %d key %d, %zu bytes, %.0f ms, %.1f pictures/s\n", x, N, got, bad, keys, bytes, t, got * 1e3 / t); inval(s); return bad || got != N;
}
