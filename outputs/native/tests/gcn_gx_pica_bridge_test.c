#include "gcn_gx_pica_bridge.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static MkddClipVertex captured[6]; static unsigned calls; static size_t captured_count;
static unsigned texture_calls;
bool mkdd_pica_draw_textured(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t n,const uint8_t *rgba,unsigned w,unsigned h) {
    assert(r && primitive==0x90 && n==3 && w==4 && h==4 && rgba[0]==0x12 && rgba[3]==0x80);
    assert(v[0].u==0.5f && v[0].v==0.25f);texture_calls++;return true;
}
bool mkdd_pica_draw_clip(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t n,const float color[4]) {
    assert(r && primitive==0x90 && n<=6 && color[0]==1); memcpy(captured,v,n*sizeof(*v)); captured_count=n;calls++; return true;
}
static uint32_t fb(float f) { uint32_t u; memcpy(&u,&f,4); return u; }
int main(void) {
    MkddGxFifo f={0}; mkdd_gcn_memory memory; assert(mkdd_gcn_memory_init(&memory));f.memory=&memory;
    f.cp[0x50]=1u<<9; f.cp[0x70]=1u|(3u<<1)|(1u<<4); /* direct XYZ signed 16, /2 */
    f.xf_memory[0]=fb(1);f.xf_memory[5]=fb(1);f.xf_memory[10]=fb(1);
    f.xf_registers[0x20]=fb(1);f.xf_registers[0x22]=fb(1);f.xf_registers[0x24]=fb(1);f.xf_registers[0x26]=1;
    MkddGxPicaBridge *bridge=mkdd_gx_pica_attach(&f,&memory,(MkddPicaFrames *)(uintptr_t)1);assert(bridge);
    const uint8_t command[]={0x90,0,3, 0,2,0,4,0xff,0xfe, 0,4,0,6,0xff,0xfc, 0,6,0,8,0xff,0xfa};
    for (size_t i=0;i<sizeof command;i++) assert(mkdd_gx_fifo_feed(&f,command+i,1));
    assert(calls==1 && captured[0].x==1 && captured[0].y==2 && captured[0].z==-1 && captured[0].w==1);
    assert(captured[2].x==3 && captured[2].z==-3);
    f.cp[0x50]=2u<<9; f.cp[0xa0]=0x100; f.cp[0xb0]=6;
    memcpy(memory.ram+0x100,command+3,18);
    f.xf_registers[0x26]=0;
    const uint8_t indexed[]={0x90,0,3,0,1,2};
    assert(mkdd_gx_fifo_feed(&f,indexed,sizeof indexed));
    assert(calls==2 && captured[0].x==1 && captured[0].y==2 && captured[0].z==-1 && captured[0].w==1);
    assert(captured[2].x==3 && captured[2].w==3);
    const uint8_t quad[]={0x80,0,4,0,1,2,0};
    assert(mkdd_gx_fifo_feed(&f,quad,sizeof quad));
    assert(calls==3 && captured_count==6 && captured[0].x==1 && captured[1].x==2 && captured[2].x==3 && captured[3].x==1 && captured[4].x==3 && captured[5].x==1);
    f.cp[0x50]=1u<<9;f.cp[0x60]=1;f.cp[0x70]=1u|(3u<<1)|(1u<<4)|(1u<<21)|(4u<<22);
    f.bp[0x88]=(6u<<20)|(3u<<10)|3u;f.bp[0x94]=0x200>>5;
    memory.ram[0x200]=0x80;memory.ram[0x201]=0x12;
    const uint8_t textured[]={0x90,0,3,
        0,2,0,4,0xff,0xfe,0x3f,0,0,0,0x3e,0x80,0,0,
        0,2,0,4,0xff,0xfe,0x3f,0,0,0,0x3e,0x80,0,0,
        0,2,0,4,0xff,0xfe,0x3f,0,0,0,0x3e,0x80,0,0};
    assert(mkdd_gx_fifo_feed(&f,textured,sizeof textured));assert(texture_calls==1);
    f.cp[0x50]=2u<<9;f.cp[0x60]=0;
    f.cp[0xa0]=MKDD_GCN_RAM_BYTES-2;
    assert(!mkdd_gx_fifo_feed(&f,indexed,sizeof indexed));
    mkdd_gx_pica_detach(bridge); mkdd_gcn_memory_free(&memory);
    puts("GX FIFO to PICA bridge: direct position test passed"); return 0;
}
