#include "gcn_vi_3ds.h"
#include <string.h>
static void update(MkddVi *v) {
    int pending=0;
    for (int i=0;i<4;i++) { uint16_t h=v->regs[(0x30+4*i)/2];if ((h&0x9000)==0x9000) pending=1; }
    if (v->irq) v->irq(v->opaque,pending);
}
void mkdd_vi_init(MkddVi *v,void (*interrupt)(void *,int),void *opaque,uint64_t ticks) {
    memset(v,0,sizeof(*v));v->irq=interrupt;v->opaque=opaque;v->field_ticks=ticks;
}
void mkdd_vi_retrace(MkddVi *v,uint64_t now) {
    if (!v) return;
    v->frame_start=now;v->field=(v->regs[1]&4)?0:v->field^1;v->retraces++;
    uint32_t fb=(uint32_t)v->regs[0x1c/2]<<16|v->regs[0x1e/2];
    v->xfb=(fb&0x10000000u)?(fb&0xffffffu)<<5:fb&0xffffffu;
    for (int i=0;i<2;i++) if (v->regs[(0x30+4*i)/2]&0x1000) v->regs[(0x30+4*i)/2]|=0x8000;
    update(v);
}
uint16_t mkdd_vi_read16(MkddVi *v,uint32_t reg,uint64_t now) {
    reg&=0xff;if (!v || (reg&1)) return 0;
    if (reg==0x2c || reg==0x2e) {
        uint32_t hlw=v->regs[0x06/2]&0x1ff;if (!hlw) hlw=429;
        int progressive=!!(v->regs[1]&4);uint64_t per=(uint64_t)(progressive?524:525)*hlw;
        uint64_t elapsed=now>=v->frame_start?now-v->frame_start:0;
        if (!v->field_ticks) return 0;
        if (elapsed>=v->field_ticks) elapsed=v->field_ticks-1;
        uint64_t pos=(uint64_t)v->field*per+elapsed*per/v->field_ticks;
        return reg==0x2c?(uint16_t)(pos/(2*hlw)+1):(uint16_t)(pos%(2*hlw)+1);
    }
    if (reg==0x6e) return 0;
    return v->regs[reg/2];
}
void mkdd_vi_write16(MkddVi *v,uint32_t reg,uint16_t value) {
    reg&=0xff;if (!v || (reg&1)) return;
    v->regs[reg/2]=value;
    if (reg>=0x30 && reg<0x40) update(v);
}
