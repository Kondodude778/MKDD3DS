#pragma once
#include "gcn_memory_3ds.h"
#include <stddef.h>
#include <stdint.h>
/* For a future DSP/AI device: submit one already mixed stereo PCM buffer. */
typedef int (*MkddAudioSink)(void *opaque, const uint8_t *pcm, size_t frames);
int mkdd_audio_dma_submit(mkdd_gcn_memory *memory, uint32_t address, size_t frames,
                          MkddAudioSink sink, void *opaque);
