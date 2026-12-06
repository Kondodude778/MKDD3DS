#include "gcn_dtk_3ds.h"
#include <limits.h>
#include <string.h>
static int32_t clamp(int32_t v,int32_t lo,int32_t hi) { return v<lo?lo:v>hi?hi:v; }
/* Arithmetic floor shift, defined for negative inputs. */
static int32_t floor_shift(int32_t x,unsigned n) {
    if (!n) return x;
    return x>=0 ? x/(1<<n) : -(int32_t)(((int64_t)-x+((1<<n)-1))/(1<<n));
}
static int16_t decode(unsigned bits,unsigned q,int32_t h[2]) {
    int32_t hist=0;
    switch(q>>4) {
    case 1:hist=h[0]*0x3c;break; case 2:hist=h[0]*0x73-h[1]*0x34;break;
    case 3:hist=h[0]*0x62-h[1]*0x37;break;
    }
    hist=clamp(floor_shift(hist+0x20,6),-0x200000,0x1fffff);
    int32_t nibble=bits<8?(int32_t)bits:(int32_t)bits-16;
    int32_t cur=floor_shift(nibble*4096,q&15)*64+hist;
    h[1]=h[0]; h[0]=cur;
    return (int16_t)clamp(floor_shift(cur,6),-32768,32767);
}
void mkdd_dtk_init(MkddDtk *d,GcnDisc *disc) { memset(d,0,sizeof(*d));d->disc=disc; }
int mkdd_dtk_queue(MkddDtk *d,uint32_t offset,uint32_t length) {
    if (!d || !d->disc || (length && ((offset&31) || (length&31) || (uint64_t)offset+length>UINT32_MAX))) return 0;
    if (!length) { d->stop_at_end=1; return 1; }
    if (!d->playing) {
        ++d->generation;
        d->start=d->cursor=offset;d->length=length;d->playing=1;
        memset(d->history,0,sizeof(d->history));
    }
    d->next_start=offset; d->next_length=length; d->stop_at_end=0; return 1;
}
void mkdd_dtk_cancel(MkddDtk *d) { if (d) { d->playing=0;d->length=0; } }
int mkdd_dtk_decode(MkddDtk *d,int16_t output[56]) {
    if (!d || !output || !d->playing || !d->length) return 0;
    if ((uint64_t)d->cursor >= (uint64_t)d->start+d->length) {
        if (d->stop_at_end || !d->next_length) { d->playing=0;return 0; }
        d->start=d->cursor=d->next_start;d->length=d->next_length;
    }
    uint8_t block[32];
    if (!gcn_disc_read(d->disc,d->cursor,block,sizeof(block))) { d->playing=0;return 0; }
    d->cursor+=32;
    for (unsigned i=0;i<28;i++) {
        output[2*i]=decode(block[4+i]&15,block[0],d->history[0]);
        output[2*i+1]=decode(block[4+i]>>4,block[1],d->history[1]);
    }
    return 1;
}
