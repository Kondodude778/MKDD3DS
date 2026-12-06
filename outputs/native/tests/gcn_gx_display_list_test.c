#include "gcn_gx_fifo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    mkdd_gcn_memory memory;assert(mkdd_gcn_memory_init(&memory));
    MkddGxFifo f={0};f.memory=&memory;
    /* The list loads a CP register then an indexed XF value from RAM. */
    const uint8_t list[]={0x08,0xac,0,0,2,0, 0x08,0xbc,0,0,0,4, 0x20,0,1,0,7};
    memcpy(memory.ram+0x100,list,sizeof list);
    const uint8_t value[]={0x3f,0x80,0,0};memcpy(memory.ram+0x204,value,4);
    const uint8_t call[]={0x40,0,0,1,0,0,0,0,sizeof list};
    for (unsigned i=0;i<sizeof call;i++) assert(mkdd_gx_fifo_feed(&f,call+i,1));
    assert(f.cp[0xac]==0x200 && f.xf_memory[7]==0x3f800000 && !f.pending_size);
    const uint8_t bp[]={0x61,0x42,0x12,0x34,0x56, 0x61,0xfe,0x00,0xff,0x00, 0x61,0x42,0xab,0xcd,0xef, 0x61,0x43,0x12,0x34,0x56};
    assert(mkdd_gx_fifo_feed(&f,bp,sizeof bp));assert(f.bp[0x42]==0x12cd56 && f.bp[0x43]==0x123456);
    const uint8_t recurse[]={0x40,0,0,3,0,0,0,0,9};memcpy(memory.ram+0x300,recurse,9);
    assert(!mkdd_gx_fifo_feed(&f,recurse,sizeof recurse));
    mkdd_gcn_memory_free(&memory);puts("GX display lists and indexed XF loads passed");return 0;
}
