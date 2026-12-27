/* mictest: listens to the microphone for 2 seconds and prints how loud it was; keeps no sound */
#include <AudioToolbox/AudioToolbox.h>
#include <math.h>
#include <stdio.h>
static double sum; static long n; static int peak, bufs;
static void in(void *u, AudioQueueRef q, AudioQueueBufferRef b, const AudioTimeStamp *t, UInt32 np, const AudioStreamPacketDescription *d) {
    short *s = b->mAudioData; for (UInt32 i = 0; i < b->mAudioDataByteSize / 2; i++) { int v = s[i] < 0 ? -s[i] : s[i]; if (v > peak) peak = v; sum += (double)v * v; n++; }
    bufs++; AudioQueueEnqueueBuffer(q, b, 0, 0);
}
int main(void) {
    UInt32 z = 4, has = 9, cat = 'plar'; printf("session %d\n", (int)AudioSessionInitialize(0, 0, 0, 0)); printf("category %d\n", (int)AudioSessionSetProperty('acat', 4, &cat));
    printf("active %d\n", (int)AudioSessionSetActive(1)); int e = AudioSessionGetProperty('aiav', &z, &has); printf("input available %d (%d)\n", (int)has, e);
    AudioStreamBasicDescription f = { 44100, kAudioFormatLinearPCM, 12, 2, 1, 2, 1, 16, 0 }; AudioQueueRef q = 0; printf("queue %d\n", (int)AudioQueueNewInput(&f, in, 0, 0, 0, 0, &q)); if (!q) return 1;
    for (int i = 0; i < 3; i++) { AudioQueueBufferRef b; AudioQueueAllocateBuffer(q, 8820, &b); AudioQueueEnqueueBuffer(q, b, 0, 0); }
    printf("start %d\n", (int)AudioQueueStart(q, 0)); sleep(2); AudioQueueStop(q, 1);
    printf("buffers %d samples %ld level %.1f dB peak %.1f dB\n", bufs, n, n ? 10 * log10(sum / n / 1073741824. + 1e-12) : -999, 20 * log10(peak / 32768. + 1e-6)); return 0;
}
