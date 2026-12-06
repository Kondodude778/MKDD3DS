#include "gcn_audio_dma.h"
#include "gcn_gx_fifo.h"
#include "gcn_pcm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int sink(void *opaque, const uint8_t *pcm, size_t frames) {
    int16_t *out=opaque; mkdd_gcn_pcm16_convert(out,pcm,frames); return 1;
}
int main(void) {
    MkddGxFifo gx={0};
    const uint8_t commands[]={0x08,0x50,0x12,0x34,0x56,0x78,0x61,0x42,0xaa,0xbb,0xcc,
                              0x10,0x00,0x01,0x10,0x20,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88};
    for (size_t i=0;i<sizeof(commands);i++) assert(mkdd_gx_fifo_feed(&gx,commands+i,1));
    assert(gx.cp[0x50]==0x12345678 && gx.bp[0x42]==0xaabbcc);
    assert(gx.xf_registers[0x20]==0x11223344 && gx.xf_registers[0x21]==0x55667788);
    const uint8_t draw[]={0x90,0,1}; assert(!mkdd_gx_fifo_feed(&gx,draw,sizeof(draw)));
    mkdd_gcn_memory memory; assert(mkdd_gcn_memory_init(&memory));
    const uint8_t samples[]={0x7f,0xff,0x80,0}; memcpy(memory.ram+0x100,samples,sizeof(samples));
    int16_t result[2]={0};
    assert(mkdd_audio_dma_submit(&memory,0x80000100,1,sink,result));
    assert(result[0]==32767 && result[1]==-32768);
    assert(!mkdd_audio_dma_submit(&memory,0x817ffffe,1,sink,result));
    mkdd_gcn_memory_free(&memory);
    puts("GX register stream and guest PCM output bridge passed"); return 0;
}
