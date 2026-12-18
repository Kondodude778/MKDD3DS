#include "music_stream.h"
#include "config.h"
#include <3ds.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MUSIC_CHANNEL 1
#define BUFFER_FRAMES 4096
#define FRAME_BYTES 4
#define HEADER_BYTES 28
static FILE *music_file;
static uint32_t sample_count,loop_start,loop_end,position;
static ndspWaveBuf buffers[2];
static int16_t *samples[2];
static bool active;
bool mkdd_music_is_active(void) { return active; }

void mkdd_music_stop(void) {
    if (active) ndspChnWaveBufClear(MUSIC_CHANNEL);
    active=false;
    if (music_file) fclose(music_file);
    music_file=NULL;
}

void mkdd_music_shutdown(void) {
    for (unsigned i=0;i<2;i++) { if (samples[i]) linearFree(samples[i]);samples[i]=NULL; }
    memset(buffers,0,sizeof(buffers));
}

static bool fill(unsigned index) {
    uint32_t written=0;
    while (written<BUFFER_FRAMES) {
        if (position>=loop_end) {
            position=loop_start;
            if (fseek(music_file,(long)(HEADER_BYTES+(uint64_t)position*FRAME_BYTES),SEEK_SET)!=0) return false;
        }
        uint32_t chunk=loop_end-position;
        if (chunk>BUFFER_FRAMES-written) chunk=BUFFER_FRAMES-written;
        if (!chunk || fread(samples[index]+written*2,FRAME_BYTES,chunk,music_file)!=chunk) return false;
        written+=chunk;position+=chunk;
    }
    DSP_FlushDataCache(samples[index],BUFFER_FRAMES*FRAME_BYTES);
    buffers[index].data_pcm16=samples[index];buffers[index].nsamples=BUFFER_FRAMES;
    ndspChnWaveBufAdd(MUSIC_CHANNEL,&buffers[index]);
    return true;
}

bool mkdd_music_start(const char *asset_path) {
    mkdd_music_stop();
    if (!asset_path) return false;
    music_file=mkdd_asset_open(asset_path);
    if (!music_file) return false;
    char magic[4];uint32_t h[6];
    bool ok=fread(magic,1,4,music_file)==4 && !memcmp(magic,"MK3S",4) &&
        fread(h,sizeof(uint32_t),6,music_file)==6 && h[0]==1 && h[1]>=8000 && h[1]<=48000 &&
        h[2]==2 && h[3]>0 && h[4]<h[5] && h[5]<=h[3] && h[3]<(uint32_t)((0x7fffffff-HEADER_BYTES)/FRAME_BYTES);
    if (ok) {
        sample_count=h[3];loop_start=h[4];loop_end=h[5];position=0;
        ok=fseek(music_file,0,SEEK_END)==0 && ftell(music_file)==(long)(HEADER_BYTES+(uint64_t)sample_count*FRAME_BYTES) &&
           fseek(music_file,HEADER_BYTES,SEEK_SET)==0;
    }
    for (unsigned i=0;ok && i<2;i++) { if (!samples[i]) samples[i]=linearAlloc(BUFFER_FRAMES*FRAME_BYTES);if (!samples[i]) ok=false; }
    if (!ok) { mkdd_music_stop();return false; }
    ndspChnReset(MUSIC_CHANNEL);
    ndspChnSetInterp(MUSIC_CHANNEL,NDSP_INTERP_LINEAR);
    ndspChnSetRate(MUSIC_CHANNEL,(float)h[1]);
    ndspChnSetFormat(MUSIC_CHANNEL,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={0};mix[0]=0.7f;mix[1]=0.7f;ndspChnSetMix(MUSIC_CHANNEL,mix);
    active=true;
    memset(buffers,0,sizeof(buffers));
    if (!fill(0) || !fill(1)) { mkdd_music_stop();return false; }
    return true;
}

void mkdd_music_update(void) {
    if (!active) return;
    for (unsigned i=0;i<2;i++) {
        if (buffers[i].status==NDSP_WBUF_DONE && !fill(i)) { mkdd_music_stop();return; }
    }
}
