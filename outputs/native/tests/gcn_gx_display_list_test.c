#include "gcn_gx_fifo.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned epochs[6],seen;
static int begin(void *ctx,const MkddGxFifo *f,uint8_t primitive,uint8_t vat,uint16_t count,size_t stride) {
    assert(f->display_list_depth==1 && seen<6 && stride==4);
    epochs[seen++]=f->transform_epoch;
    return 1;
}
static int vertex(void *ctx,const uint8_t *v,size_t size){return size==4;}
static int end(void *ctx){return 1;}
static unsigned runs;
static int bulk(void *ctx,const uint8_t *v,size_t stride,size_t count) {
    assert(stride==4 && count==1 && !memcmp(v,"\1\2\3\4",4));
    ++runs;return 1;
}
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
    const uint8_t mixed[]={0x10,0,1,0,8, 0x3f,0x80,0,0, 0x40,0,0,0,
                           0x61,0x42,0x12,0x34,0x56};
    for (size_t split=1;split<sizeof mixed;++split) {
        MkddGxFifo fragmented={0};
        assert(mkdd_gx_fifo_feed(&fragmented,mixed,split));
        assert(mkdd_gx_fifo_feed(&fragmented,mixed+split,sizeof mixed-split));
        assert(fragmented.xf_memory[8]==0x3f800000 &&
               fragmented.xf_memory[9]==0x40000000 &&
               fragmented.bp[0x42]==0x123456 && !fragmented.pending_size);
    }
    const uint8_t bp[]={0x61,0x42,0x12,0x34,0x56, 0x61,0xfe,0x00,0xff,0x00, 0x61,0x42,0xab,0xcd,0xef, 0x61,0x43,0x12,0x34,0x56};
    assert(mkdd_gx_fifo_feed(&f,bp,sizeof bp));assert(f.bp[0x42]==0x12cd56 && f.bp[0x43]==0x123456);
    const MkddGxDrawCallbacks callbacks={begin,vertex,end};
    mkdd_gx_set_draw_callbacks(&f,&callbacks,NULL);
    f.cp[0x50]=1u<<9;f.cp[0x70]=4;
    const uint8_t draws[]={0xb8,0,1,1,2,3,4,0xb8,0,1,1,2,3,4,
        0x10,0,0,0,8,0,0,0,0,0xb8,0,1,1,2,3,4};
    memcpy(memory.ram+0x400,draws,sizeof draws);
    const uint8_t batch[]={0x40,0,0,4,0,0,0,0,sizeof draws};
    for(int i=0;i<2;i++) assert(mkdd_gx_fifo_feed(&f,batch,sizeof batch));
    assert(seen==6 && epochs[0]==epochs[1] && epochs[1]!=epochs[2] &&
           epochs[2]!=epochs[3] && epochs[3]==epochs[4] && epochs[4]!=epochs[5]);
    unsigned prior=epochs[5];
    seen=0;f.run_vertices=bulk;
    assert(mkdd_gx_run_list(&f,0x80000400,sizeof draws));
    assert(seen==3 && runs==3 && epochs[0]>prior && epochs[0]==epochs[1] && epochs[2]!=epochs[1]);
    assert(!f.display_list_depth && !f.vertices_remaining);
    assert(mkdd_gx_fifo_feed(&f,batch,4));
    assert(!mkdd_gx_run_list(&f,0x400,sizeof draws) && f.pending_size==4);
    assert(mkdd_gx_fifo_feed(&f,batch+4,sizeof batch-4));
    assert(seen==6 && runs==6);
    const uint8_t recurse[]={0x40,0,0,3,0,0,0,0,9};memcpy(memory.ram+0x300,recurse,9);
    assert(!mkdd_gx_fifo_feed(&f,recurse,sizeof recurse));
    mkdd_gcn_memory_free(&memory);puts("GX display lists and indexed XF loads passed");return 0;
}

