#include "gcn_audio_mixer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t image[32];
int gcn_disc_read(GcnDisc *d,uint32_t offset,void *dst,size_t n) {
    (void)d;if ((uint64_t)offset+n>sizeof(image)) return 0;memcpy(dst,image+offset,n);return 1;
}
typedef struct { int accept;uint8_t sample[4]; } Capture;
static int sink(void *opaque,const uint8_t *samples,size_t frames) {
    Capture *c=opaque;assert(frames==1);if (!c->accept)return 0;memcpy(c->sample,samples,4);return 1;
}
int main(void) {
    MkddDtk d; MkddAi ai; MkddAudioMixer mixer; Capture capture={0,{0}};
    mkdd_dtk_init(&d,(GcnDisc *)image);mkdd_ai_init(&ai,NULL,NULL);
    memset(image+4,0x11,28);assert(mkdd_dtk_queue(&d,0,32));
    assert(mkdd_ai_write(&ai,0,3) && mkdd_ai_write(&ai,4,0xffff));
    mkdd_audio_mixer_init(&mixer,&ai,&d,sink,&capture,48000);
    const uint8_t base[]={0x03,0xe8,0x03,0xe8};
    assert(!mkdd_audio_mixer_sink(&mixer,base,1) && d.cursor==0);
    capture.accept=1;assert(mkdd_audio_mixer_sink(&mixer,base,1));
    assert(capture.sample[0]==0x13 && capture.sample[1]==0xe8 && capture.sample[2]==0x13 && capture.sample[3]==0xe8);
    assert(d.cursor==32 && mixer.sample_index==1);
    mkdd_dtk_cancel(&d);assert(mkdd_dtk_queue(&d,0,32));
    assert(mkdd_audio_mixer_sink(&mixer,base,1) && mixer.sample_index==1);
    puts("DTK and PCM mixing, restart and queue backpressure passed");
}
