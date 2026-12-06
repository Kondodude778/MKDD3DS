#pragma once
#include <stdint.h>
/* Experimental PAL video-register timing; no framebuffer presentation. */
typedef struct {
    uint16_t regs[128];
    uint64_t frame_start,field_ticks;
    uint32_t retraces,xfb;
    int field;
    void (*irq)(void *,int);
    void *opaque;
} MkddVi;
void mkdd_vi_init(MkddVi *vi,void (*interrupt)(void *,int),void *opaque,uint64_t field_ticks);
uint16_t mkdd_vi_read16(MkddVi *vi,uint32_t reg,uint64_t now);
void mkdd_vi_write16(MkddVi *vi,uint32_t reg,uint16_t value);
void mkdd_vi_retrace(MkddVi *vi,uint64_t now);
