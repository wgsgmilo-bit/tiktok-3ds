// Small synthesiser: the app has no audio assets, it builds its sounds at boot.
#include "sound.h"
#include <3ds.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SR 22050
#define CH_BOOT 0
#define CH_CLICK 1
#define CH_SWIPE 2
#define CH_WARN 3
#define CH_COUNT 4

static ndspWaveBuf wav[CH_COUNT];
static s16 *data[CH_COUNT];
static int ready;

static float env_ad(float t, float attack, float decay) {
    float a = t < attack ? t / attack : 1.0f;
    return a * expf(-t * decay);
}

static s16 *alloc_samples(int n) {
    s16 *p = (s16 *)linearAlloc((size_t)n * sizeof(s16));
    if (p) memset(p, 0, (size_t)n * sizeof(s16));
    return p;
}

static void make_boot(void) {
    int n = (int)(SR * 1.7f);
    data[CH_BOOT] = alloc_samples(n);
    if (!data[CH_BOOT]) return;
    const float notes[] = { 783.99f, 1046.50f, 1318.51f };
    for (int k = 0; k < 3; k++) {
        int off = (int)(SR * (0.02f + k * 0.15f));
        for (int i = 0; i < (int)(SR * 1.2f) && off + i < n; i++) {
            float t = (float)i / SR;
            float e = env_ad(t, 0.004f, 6.5f);
            float v = sinf(6.2831853f * notes[k] * t) * 0.75f
                    + sinf(6.2831853f * notes[k] * 2.0f * t) * 0.2f
                    + sinf(6.2831853f * notes[k] * 3.0f * t) * 0.08f;
            data[CH_BOOT][off + i] = (s16)(v * e * 7000.0f);
        }
    }
    // soft low pad
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float e = fminf(1.0f, t * 10.0f) * expf(-t * 2.4f);
        data[CH_BOOT][i] += (s16)(sinf(6.2831853f * 261.63f * t) * e * 2200.0f);
    }
}

static void make_click(void) {
    int n = (int)(SR * 0.09f);
    data[CH_CLICK] = alloc_samples(n);
    if (!data[CH_CLICK]) return;
    unsigned seed = 1234567;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float e = expf(-t * 70.0f);
        seed = seed * 1103515245u + 12345u;
        float noise = ((float)((seed >> 16) & 0x7fff) / 16384.0f) - 1.0f;
        float v = sinf(6.2831853f * 1400.0f * t) * 0.6f + noise * 0.25f;
        data[CH_CLICK][i] = (s16)(v * e * 6000.0f);
    }
}

static void make_swipe(void) {
    int n = (int)(SR * 0.26f);
    data[CH_SWIPE] = alloc_samples(n);
    if (!data[CH_SWIPE]) return;
    unsigned seed = 98765;
    float lp = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float k = t / 0.26f;
        float e = sinf(3.14159f * k);
        seed = seed * 1103515245u + 12345u;
        float noise = ((float)((seed >> 16) & 0x7fff) / 16384.0f) - 1.0f;
        lp += (noise - lp) * (0.02f + 0.25f * k);   // sweeping low pass
        data[CH_SWIPE][i] = (s16)(lp * e * 9000.0f);
    }
}

static void make_warn(void) {
    int n = (int)(SR * 0.34f);
    data[CH_WARN] = alloc_samples(n);
    if (!data[CH_WARN]) return;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float e = env_ad(t, 0.005f, 9.0f);
        float f = t < 0.12f ? 660.0f : 520.0f;
        data[CH_WARN][i] = (s16)(sinf(6.2831853f * f * t) * e * 5200.0f);
    }
}

static void prep(int ch) {
    if (!data[ch]) return;
    wav[ch].data_vaddr = data[ch];
    wav[ch].nsamples = 0;   // set by caller
    wav[ch].status = NDSP_WBUF_FREE;
}

static void play(int ch, int nsamples, int volume) {
    if (!ready || !data[ch]) return;
    ndspChnWaveBufClear(ch);
    wav[ch].nsamples = (u32)nsamples;
    wav[ch].looping = false;
    DSP_FlushDataCache(data[ch], (u32)nsamples * sizeof(s16));
    float mix[12] = { 0 };
    mix[0] = mix[1] = (float)volume / 100.0f;
    ndspChnSetMix(ch, mix);
    ndspChnWaveBufAdd(ch, &wav[ch]);
}

int sound_init(void) {
    // the service is only there if the app is allowed to use it
    Handle probe;
    if (R_FAILED(srvGetServiceHandle(&probe, "ndsp:"))) return 0;
    svcCloseHandle(probe);
    if (R_FAILED(ndspInit())) return 0;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    static const float mix[12] = { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    for (int ch = 0; ch < CH_COUNT; ch++) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, (float)SR);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetMix(ch, (float *)mix);
    }
    make_boot();
    make_click();
    make_swipe();
    make_warn();
    for (int ch = 0; ch < CH_COUNT; ch++) prep(ch);
    ready = 1;
    return 1;
}

int sound_ready(void) {
    return ready;
}

void sound_exit(void) {
    if (ready) {
        ndspChnWaveBufClear(CH_BOOT);
        ndspExit();
        ready = 0;
    }
    for (int ch = 0; ch < CH_COUNT; ch++) {
        if (data[ch]) { linearFree(data[ch]); data[ch] = NULL; }
    }
}

void sound_boot_chime(void) { play(CH_BOOT, (int)(SR * 1.7f), 70); }
void sound_click(void) { play(CH_CLICK, (int)(SR * 0.09f), 45); }
void sound_swipe(void) { play(CH_SWIPE, (int)(SR * 0.26f), 55); }
void sound_warn(void) { play(CH_WARN, (int)(SR * 0.34f), 50); }
