#include "gcn_audio_dma.h"
#include <stdint.h>
int mkdd_audio_dma_submit(mkdd_gcn_memory *memory, uint32_t address, size_t frames,
                          MkddAudioSink sink, void *opaque) {
    if (!sink || !frames || frames>SIZE_MAX/4) return 0;
    const uint8_t *pcm=mkdd_gcn_memory_resolve(memory,address,frames*4);
    return pcm && sink(opaque,pcm,frames);
}
