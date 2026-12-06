#include "gcn_pcm.h"
void mkdd_gcn_pcm16_convert(int16_t *dst, const uint8_t *src, size_t frames) {
    for (size_t i = 0; i < frames * 2; ++i) {
        uint16_t sample = (uint16_t)((uint16_t)src[2*i] << 8 | src[2*i+1]);
        dst[i] = (int16_t)(sample < 0x8000 ? (int32_t)sample : (int32_t)sample - 65536);
    }
}
