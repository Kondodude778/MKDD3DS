#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Output sink for already mixed GameCube stereo PCM, not a DSP emulator.
   The caller must initialize NDSP first and reserve channel 0 for this sink.
   Only one instance may be open, and calls must be made from one thread.
   A full queue returns false; it does not discard or retain caller data. */
typedef struct MkddAudio MkddAudio;
MkddAudio *mkdd_audio_open(unsigned rate);
bool mkdd_audio_submit(MkddAudio *audio, const uint8_t *big_endian_pcm, size_t frames);
/* Waits for all submitted buffers to finish before changing channel rate. */
bool mkdd_audio_set_rate(MkddAudio *audio, unsigned rate);
int mkdd_audio_dma_sink(void *audio, const uint8_t *big_endian_pcm, size_t frames);
void mkdd_audio_close(MkddAudio *audio);
