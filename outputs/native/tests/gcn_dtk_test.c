#include "gcn_dtk_3ds.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t image[64];
int gcn_disc_read(GcnDisc *disc,uint32_t offset,void *dst,size_t length) {
    (void)disc;
    if ((uint64_t)offset+length>sizeof(image)) return 0;
    memcpy(dst,image+offset,length);return 1;
}
int main(void) {
    MkddDtk d; int16_t samples[56];
    mkdd_dtk_init(&d,(GcnDisc *)image);
    memset(image+4,0x87,28);
    assert(!mkdd_dtk_queue(&d,1,32));
    assert(mkdd_dtk_queue(&d,0,32) && mkdd_dtk_decode(&d,samples));
    for (unsigned i=0;i<28;i++) assert(samples[i*2]==28672 && samples[i*2+1]==-32768);
    assert(mkdd_dtk_queue(&d,0,0) && !mkdd_dtk_decode(&d,samples) && !d.playing);
    assert(mkdd_dtk_queue(&d,0,32) && mkdd_dtk_queue(&d,32,32));
    assert(mkdd_dtk_decode(&d,samples) && mkdd_dtk_decode(&d,samples));
    assert(d.start==32 && d.cursor==64);mkdd_dtk_cancel(&d);assert(!d.playing);
    puts("DTK stereo decode, looping, stop and bounds checks passed");return 0;
}
