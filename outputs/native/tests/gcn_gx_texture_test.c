#include "gcn_gx_texture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    uint8_t src[128]={0},out[512];
    for (unsigned i=0;i<128;i++) src[i]=(uint8_t)(i*73u);
    assert(mkdd_gx_texture_decode(2,16,8,src,sizeof src,out,sizeof out));
    for (unsigned y=0;y<8;y++) for (unsigned x=0;x<16;x++) {
        unsigned value=src[((y/4)*2+x/8)*32+(y%4)*8+x%8];
        size_t pixel=(y*16+x)*4;
        assert(out[pixel]==(value&15u)*17u && out[pixel+1]==out[pixel] &&
               out[pixel+2]==out[pixel] && out[pixel+3]==(value>>4)*17u);
    }
    for (unsigned i=0;i<128;i++) src[i]=(uint8_t)i;
    assert(mkdd_gx_texture_decode(1,16,8,src,sizeof src,out,sizeof out));
    for (unsigned y=0;y<8;y++) for (unsigned x=0;x<16;x++) {
        unsigned expected=((y/4)*2+x/8)*32+(y%4)*8+x%8;
        for (unsigned c=0;c<4;c++) assert(out[(y*16+x)*4+c]==expected);
    }
    if (argc==2 && !strcmp(argv[1],"--i8")) {
        puts("I8 tile layout and channels verified");
        return 0;
    }
    memset(src,0,sizeof src);
    assert(mkdd_gx_texture_size(0,9,8)==64);
    src[0]=0xf1;src[32]=0x20;memset(out,0,sizeof out);
    assert(mkdd_gx_texture_decode(0,9,8,src,64,out,sizeof out));
    assert(out[0]==255 && out[3]==255 && out[4]==17 && out[8*4]==34);
    memset(src,0,sizeof src);src[0]=0xf8;src[1]=0;
    assert(mkdd_gx_texture_decode(4,4,4,src,32,out,sizeof out));
    assert(out[0]==255 && out[1]==0 && out[2]==0 && out[3]==255);
    memset(src,0,sizeof src);src[0]=0x80;src[1]=0x12;src[32]=0x34;src[33]=0x56;
    assert(mkdd_gx_texture_decode(6,4,4,src,64,out,sizeof out));
    assert(out[0]==0x12 && out[1]==0x34 && out[2]==0x56 && out[3]==0x80);
    assert(!mkdd_gx_texture_decode(6,4,4,src,63,out,sizeof out));
    assert(!mkdd_gx_texture_decode(6,4,4,src,64,out,63));
    memset(src,0,sizeof src);src[0]=0xf8;src[1]=0;src[2]=0x07;src[3]=0xe0;src[4]=0x1b;
    assert(mkdd_gx_texture_size(14,8,8)==32 && mkdd_gx_texture_decode(14,8,8,src,32,out,sizeof out));
    assert(out[0]==255 && out[1]==0 && out[4]==0 && out[5]==255 && out[8]==170 && out[9]==85);
    memset(src,0,sizeof src);src[2]=0xff;src[3]=0xff;src[4]=0xc0;
    assert(mkdd_gx_texture_decode(14,8,8,src,32,out,sizeof out) && out[3]==0);
    memset(src,0,sizeof src);src[0]=0x80;src[1]=0x12;src[32]=0x34;src[33]=0x56;
    mkdd_gcn_memory memory;assert(mkdd_gcn_memory_init(&memory));MkddGxFifo fifo={0};fifo.memory=&memory;
    fifo.bp[0x88]=(6u<<20)|(3u<<10)|3u;fifo.bp[0x94]=0x100>>5;
    memcpy(memory.ram+0x100,src,64);unsigned w=0,h=0;
    uint8_t *decoded=mkdd_gx_texture_from_state(&fifo,0,&w,&h);
    assert(decoded && w==4 && h==4 && decoded[0]==0x12 && decoded[3]==0x80);free(decoded);
    assert(!mkdd_gx_texture_from_state(&fifo,8,&w,&h));mkdd_gcn_memory_free(&memory);
    puts("GX tiled texture decoding passed");return 0;
}
