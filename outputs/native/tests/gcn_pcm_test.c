#include "gcn_pcm.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    const uint8_t src[] = {0,0, 0x7f,0xff, 0x80,0, 0xff,0xff, 0x12,0x34, 0xed,0xcc};
    int16_t dst[6] = {0};
    mkdd_gcn_pcm16_convert(dst, src, 3);
    assert(dst[0] == 0 && dst[1] == 32767 && dst[2] == -32768 &&
           dst[3] == -1 && dst[4] == 4660 && dst[5] == -4660);
    puts("GameCube PCM endian and signed samples passed");
    return 0;
}
