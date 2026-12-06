#pragma once
#include <stddef.h>
#include <stdint.h>
/* GameCube DSP output is interleaved signed 16-bit big-endian stereo. */
void mkdd_gcn_pcm16_convert(int16_t *dst, const uint8_t *src, size_t frames);
