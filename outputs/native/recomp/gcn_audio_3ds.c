#include "gcn_audio_3ds.h"
#include "gcn_pcm.h"
#include <3ds.h>
#include <stdlib.h>
#include <string.h>

enum { CHANNEL = 0, SLOTS = 4, MAX_FRAMES = 2048 };
struct MkddAudio { ndspWaveBuf wave[SLOTS]; int16_t *pcm[SLOTS]; unsigned next; };

MkddAudio *mkdd_audio_open(unsigned rate) {
    if (rate != 32000 && rate != 48000) return NULL;
    MkddAudio *a = calloc(1, sizeof(*a));
    if (!a) return NULL;
    for (unsigned i = 0; i < SLOTS; ++i) {
        a->pcm[i] = linearAlloc(MAX_FRAMES * 2 * sizeof(int16_t));
        if (!a->pcm[i]) {
            for (unsigned j = 0; j < i; ++j) linearFree(a->pcm[j]);
            free(a); return NULL;
        }
    }
    ndspChnReset(CHANNEL);
    ndspChnSetInterp(CHANNEL, NDSP_INTERP_LINEAR);
    ndspChnSetRate(CHANNEL, (float)rate);
    ndspChnSetFormat(CHANNEL, NDSP_FORMAT_STEREO_PCM16);
    float mix[12] = {0}; mix[0] = 1.0f; mix[1] = 1.0f; ndspChnSetMix(CHANNEL, mix);
    return a;
}
bool mkdd_audio_submit(MkddAudio *a, const uint8_t *pcm, size_t frames) {
    if (!a || !pcm || !frames || frames > MAX_FRAMES) return false;
    unsigned slot = a->next;
    if (a->wave[slot].status != NDSP_WBUF_FREE && a->wave[slot].status != NDSP_WBUF_DONE) return false;
    mkdd_gcn_pcm16_convert(a->pcm[slot], pcm, frames);
    DSP_FlushDataCache(a->pcm[slot], (u32)(frames * 2 * sizeof(int16_t)));
    memset(&a->wave[slot], 0, sizeof(a->wave[slot]));
    a->wave[slot].data_pcm16 = a->pcm[slot]; a->wave[slot].nsamples = (u32)frames;
    ndspChnWaveBufAdd(CHANNEL, &a->wave[slot]);
    a->next = (slot + 1) % SLOTS;
    return true;
}
bool mkdd_audio_set_rate(MkddAudio *a, unsigned rate) {
    if (!a || (rate!=32000 && rate!=48000)) return false;
    for (unsigned i=0;i<SLOTS;i++)
        if (a->wave[i].status!=NDSP_WBUF_FREE && a->wave[i].status!=NDSP_WBUF_DONE) return false;
    ndspChnSetRate(CHANNEL,(float)rate); return true;
}
void mkdd_audio_close(MkddAudio *a) {
    if (!a) return;
    ndspChnWaveBufClear(CHANNEL);
    for (unsigned i = 0; i < SLOTS; ++i) if (a->pcm[i]) linearFree(a->pcm[i]);
    free(a);
}
int mkdd_audio_dma_sink(void *a, const uint8_t *pcm, size_t frames) {
    if (!a || !pcm || !frames) return 0;
    /* Host queue saturation must not stop the guest DMA clock. */
    while (frames) {
        size_t chunk = frames > MAX_FRAMES ? MAX_FRAMES : frames;
        if (!mkdd_audio_submit(a, pcm, chunk)) break;
        pcm += chunk * 4;
        frames -= chunk;
    }
    return 1;
}
