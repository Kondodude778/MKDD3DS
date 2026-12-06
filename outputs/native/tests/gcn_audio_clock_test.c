#include "gcn_audio_clock.h"
#include <assert.h>
#include <stdio.h>
typedef struct { unsigned calls; uint8_t first; int accept; } Sink;
static int sink(void *opaque, const uint8_t *pcm, size_t frames) {
    Sink *s=opaque; assert(frames==8); if (!s->accept) return 0;
    s->calls++; s->first=pcm[0]; return 1;
}
static void irq(void *opaque, int asserted) { *(int *)opaque=asserted; }
int main(void) {
    mkdd_gcn_memory m; MkddDsp d; MkddAudioClock c={0}; Sink s={0,0,1}; int pending=0;
    assert(mkdd_gcn_memory_init(&m)); mkdd_dsp_init(&d,&m,irq,&pending);
    mkdd_dsp_set_audio_sink(&d,sink,&s); m.ram[0x1000]=0x12; m.ram[0x2000]=0x34;
    assert(mkdd_dsp_write16(&d,0x0a,0x10));
    assert(mkdd_dsp_write16(&d,0x32,0x1000)); assert(mkdd_dsp_write16(&d,0x36,0x8001));
    assert(mkdd_audio_clock_step(&c,&d,1000,32000)==0 && pending);
    assert(mkdd_dsp_write16(&d,0x0a,0x18) && !pending);
    assert(mkdd_dsp_write16(&d,0x32,0x2000));
    assert(mkdd_audio_clock_step(&c,&d,11124,32000)==0);
    assert(mkdd_audio_clock_step(&c,&d,11125,32000)==1 && s.calls==1 && s.first==0x12 && pending);
    assert(mkdd_dsp_write16(&d,0x0a,0x18) && !pending);
    s.accept=0; assert(mkdd_audio_clock_step(&c,&d,21250,32000)==-1 && s.calls==1);
    s.accept=1; assert(mkdd_audio_clock_step(&c,&d,21250,32000)==1 && s.calls==2 && s.first==0x34);
    assert(mkdd_dsp_write16(&d,0x36,0));
    assert(mkdd_audio_clock_step(&c,&d,31375,32000)==1);
    assert(mkdd_audio_clock_step(&c,&d,40000,32000)==0);
    assert(mkdd_dsp_write16(&d,0x36,0x8001));
    assert(mkdd_audio_clock_step(&c,&d,50000,32000)==0);
    assert(mkdd_audio_clock_step(&c,&d,60125,48000)==1 && !c.running);
    assert(mkdd_audio_clock_step(&c,&d,61000,48000)==0 && c.running && c.rate==48000);
    assert(mkdd_audio_clock_step(&c,&d,67750,48000)==1);
    mkdd_gcn_memory_free(&m); puts("DMA timing, latched buffers, backpressure and interrupt checks passed");
}
