/* libA5sVideo.dylib: what iOS 10's H.264 and MPEG-4 decoder plug-ins call and iOS 6 does not have. device/build_video.py */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#define X __attribute__((visibility("default")))
X const CFStringRef kCMSampleAttachmentKey_BytesOfClearDataCount = CFSTR("BytesOfClearDataCount");
X const CFStringRef kCMSampleAttachmentKey_CryptorInitializationVector = CFSTR("CryptorInitializationVector");
X const CFStringRef kVTDecompressionPropertyKey_EnableIOFenceDecode = CFSTR("EnableIOFenceDecode");
X int FigSignalErrorAt2(int err) { return err; }
/* only encrypted streams get here: refused */
X int FigH264Bridge_CreateHLSfMP4ParsingInfoFromAVCCData(void) { return -12911; }
X int FigH264Bridge_LocateSliceHeaderForHLSfMP4EncryptableNAL(void) { return -12911; }
X void FigH264Bridge_HLSfMP4ParsingInfoDestroy(void *p) {}
X void *voucher_copy(void) { return 0; }
X void *voucher_adopt(void *v) { return 0; }
X void os_release(void *o) { if (o) CFRelease(o); }
/* The encoder (H264H4.videoencoder): iOS 10's colour name and its two-pass encoding, which nothing in iOS 6 asks for */
#define K(n, v) X const CFStringRef n = CFSTR(v)
K(kCMFormatDescriptionColorPrimaries_P3_D65, "P3_D65");
K(kVTCompressionPropertyKey_AverageNonDroppableFrameRate, "AverageNonDroppableFrameRate");
K(kVTCompressionPropertyKey_MultiPassStorage, "MultiPassStorage");
K(kVTCompressionProperty_SoftMinH264QuantizationParameter, "SoftMinH264QuantizationParameter");
K(kVTMultiPassStorageStep_GetFirstTimeStamp, "GetFirstTimeStamp");
K(kVTMultiPassStorageStep_GetLastTimeStamp, "GetLastTimeStamp");
K(kVTMultiPassStorageStep_GetNextTimeStamp, "GetNextTimeStamp");
X CFTypeID VTMultiPassStorageGetTypeID(void) { return (CFTypeID)-1; }   /* no object is ever one */
X int VTMultiPassStorageGetTimeStamp(void) { return -12900; }
X int VTMultiPassStorageCopyDataAtTimeStamp(void) { return -12900; }
X int VTMultiPassStorageSetDataAtTimeStamp(void) { return -12900; }
X int VTMultiPassStorageSetIdentifier(void) { return -12900; }
X int VTEncoderSessionSetTimeRangesForNextPass(void) { return -12900; }
/* The kernel's AppleVXE380 only knows the 64-bit form of three calls: iOS 10 never ran this 32-bit plug-in against it. Differences: 64-bit fields are
 * aligned to 8 (to 4 here), and the list of output buffers has 6 places (4 here). The rate control block is the only part of the settings with either. */
static void rate_control(uint8_t *o, const uint8_t *i) {   /* 0x2a0 -> 0x2c8 bytes */
    static const uint16_t m[][3] = { {0, 0, 0xac}, {0xac, 0xb0, 12}, {0xb8, 0xbc, 16}, {0xc8, 0xd8, 32}, {0xe8, 0x108, 12}, {0xf4, 0x118, 8}, {0xfc, 0x120, 0x1c},
        {0x118, 0x13c, 0x80}, {0x198, 0x1c0, 0x108} };
    for (unsigned k = 0; k < sizeof m / sizeof *m; k++) memcpy(o + m[k][1], i + m[k][0], m[k][2]);
}
/* The encoder reads whole blocks of 16 lines. A 1080-line picture whose memory ends at line 1080 sends it past the end, and the phone hangs: refuse it. */
static int too_short(uint32_t id) {
    static void *h; static void *(*lookup)(uint32_t), *(*base)(void *, size_t); static size_t (*all)(void *), (*row)(void *, size_t), (*rows)(void *, size_t), (*planes)(void *);
    if (!h) {
        h = dlopen("/System/Library/PrivateFrameworks/IOSurface.framework/IOSurface", RTLD_LAZY); lookup = dlsym(h, "IOSurfaceLookup"); base = dlsym(h, "IOSurfaceGetBaseAddressOfPlane"); all = dlsym(h, "IOSurfaceGetAllocSize");
        row = dlsym(h, "IOSurfaceGetBytesPerRowOfPlane"); rows = dlsym(h, "IOSurfaceGetHeightOfPlane"); planes = dlsym(h, "IOSurfaceGetPlaneCount");
    }
    void *s = lookup(id); if (!s) return 1;
    size_t n = planes(s), end = (all(s) + 4095) & ~4095u, luma = rows(s, 0); int bad = 0; void *(*b0)(void *) = dlsym(h, "IOSurfaceGetBaseAddress");
    for (size_t p = 0; p < (n ? n : 1); p++) {
        size_t lines = (luma + 15) & ~15u; if (p) lines = lines * rows(s, p) / luma + (lines * rows(s, p) % luma != 0);
        if ((size_t)((char *)base(s, p) - (char *)b0(s)) + row(s, p) * lines > end) bad = 1;
    }
    CFRelease(s); return bad;
}
typedef int (*call_t)(uint32_t, uint32_t, const void *, size_t, void *, size_t *);
X int IOConnectCallStructMethod(uint32_t c, uint32_t sel, const void *in, size_t n, void *out, size_t *on) {
    static call_t real; Dl_info d; const uint8_t *i = in; uint8_t b[1632] = {0}, r[304]; size_t rn = sizeof r;
    if (!real) real = (call_t)dlsym(dlopen("/System/Library/Frameworks/IOKit.framework/Versions/A/IOKit", RTLD_LAZY), "IOConnectCallStructMethod");
    if (!((sel == 3 && n == 1592) || (sel == 6 && n == 16) || (sel == 7 && n == 1576)) || !dladdr(__builtin_return_address(0), &d) || !strstr(d.dli_fname, "/VideoEncoders/"))
        return real(c, sel, in, n, out, on);
    if (sel == 3) { memcpy(b, i, 0xa8); rate_control(b + 0xa8, i + 0xa8); memcpy(b + 0x370, i + 0x348, 0x2f0); return real(c, 3, b, 1632, out, on); }   /* session settings */
    if (sel == 6 && too_short(*(const uint32_t *)in)) return 0xe00002c2;
    if (sel == 6) { memcpy(b, i, 4); memcpy(b + 8, i + 4, 8); memcpy(b + 16, i + 12, 4); return real(c, 6, b, 24, out, on); }                             /* encode a picture */
    memcpy(b, i, 0x278); rate_control(b + 0x278, i + 0x278); memcpy(b + 0x540, i + 0x518, 0x110);                                                        /* early start: gives the buffers' addresses back */
    int e = real(c, 7, b, 1616, r, &rn); if (!e && out && on) { if (*on > 0x120) *on = 0x120; memcpy(out, r, *on); }
    return e;
}
