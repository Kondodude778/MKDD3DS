#include "music_stream.h"
#include <3ds.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ndspWaveBuf *queued[8];
static int queue_count,clears;
FILE *mkdd_asset_open(const char *path) { return fopen(path,"rb"); }
void *linearAlloc(size_t n) { return malloc(n); }
void linearFree(void *p) { free(p); }
void DSP_FlushDataCache(const void *p,size_t n) { (void)p;(void)n; }
void ndspChnWaveBufClear(int c) { (void)c;clears++; }
void ndspChnWaveBufAdd(int c,ndspWaveBuf *b) { assert(c==1 && queue_count<8);b->status=1;queued[queue_count++]=b; }
void ndspChnReset(int c) { (void)c; }
void ndspChnSetInterp(int c,int v) { (void)c;(void)v; }
void ndspChnSetRate(int c,float v) { (void)c;assert(v==32000); }
void ndspChnSetFormat(int c,int v) { (void)c;(void)v; }
void ndspChnSetMix(int c,const float *v) { (void)c;(void)v; }

int main(void) {
    const char *path="work/music-test.mk3s";
    FILE *f=fopen(path,"wb");assert(f);
    uint32_t header[]={1,32000,2,5,2,5};int16_t pcm[]={0,10,1,11,2,12,3,13,4,14};
    assert(fwrite("MK3S",1,4,f)==4 && fwrite(header,4,6,f)==6 && fwrite(pcm,2,10,f)==10);fclose(f);
    assert(mkdd_music_start(path) && mkdd_music_is_active() && queue_count==2);
    int expected[]={0,1,2,3,4,2,3,4,2,3};
    for (int i=0;i<10;i++) { assert(queued[0]->data_pcm16[i*2]==expected[i]);assert(queued[0]->data_pcm16[i*2+1]==expected[i]+10); }
    queued[0]->status=NDSP_WBUF_DONE;mkdd_music_update();assert(queue_count==3);
    mkdd_music_stop();assert(!mkdd_music_is_active() && clears==1);
    mkdd_music_shutdown();remove(path);
    puts("music stream: stereo channel order, looping, queue refill and stop passed");
    return 0;
}
