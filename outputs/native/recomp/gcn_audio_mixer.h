#pragma once
#include "gcn_ai_3ds.h"
#include "gcn_audio_dma.h"
#include "gcn_dtk_3ds.h"
enum { MKDD_MIX_MAX_FRAMES=2048 };
typedef struct {
    MkddAi *ai; MkddDtk *dtk; MkddAudioSink sink; void *opaque;
    uint32_t output_rate, phase, sample_index, generation;
    int16_t decoded[56];
    uint8_t output[MKDD_MIX_MAX_FRAMES*4];
} MkddAudioMixer;
void mkdd_audio_mixer_init(MkddAudioMixer *m, MkddAi *ai, MkddDtk *dtk, MkddAudioSink sink, void *opaque, uint32_t rate);
int mkdd_audio_mixer_sink(void *mixer, const uint8_t *pcm, size_t frames);
