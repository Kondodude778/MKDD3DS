#include "gcn_ai_3ds.h"
#include <string.h>
enum { PSTAT=1, AISFR=2, INT_MASK=4, INT_STATUS=8, INT_INVALID=16, RESET_COUNT=32, DMA_RATE=64 };
enum { TICK_HZ=40500000 };
static uint32_t stream_rate(const MkddAi *a) { return (a->control&AISFR)?48000:32000; }
static void irq(MkddAi *a) { if (a->interrupt) a->interrupt(a->opaque,!!((a->control&INT_MASK)&&(a->control&INT_STATUS))); }
void mkdd_ai_init(MkddAi *a, void (*interrupt)(void *, int), void *opaque) {
    memset(a,0,sizeof(*a)); a->interrupt=interrupt; a->opaque=opaque;
}
uint32_t mkdd_ai_dma_rate(const MkddAi *a) { return a && (a->control&DMA_RATE) ? 32000 : 48000; }
int mkdd_ai_advance(MkddAi *a, uint64_t ticks) {
    if (!a || ticks<a->ticks) return 0;
    uint64_t elapsed=ticks-a->ticks; a->ticks=ticks;
    if (a->control&PSTAT) {
        uint32_t rate=stream_rate(a), before=a->count;
        uint64_t whole=elapsed/TICK_HZ, rem=elapsed%TICK_HZ;
        uint64_t samples=whole*rate+(rem*rate+a->fraction)/TICK_HZ;
        a->fraction=(rem*rate+a->fraction)%TICK_HZ;
        a->count+=(uint32_t)samples;
        uint32_t distance=a->target-before;
        if (!(a->control&INT_INVALID) && distance && samples>=distance) { a->control|=INT_STATUS; irq(a); }
    }
    return 1;
}
int mkdd_ai_read(const MkddAi *a, uint32_t reg, uint32_t *v) {
    if (!a || !v) return 0;
    switch(reg) { case 0:*v=a->control;return 1; case 4:*v=a->volume;return 1;
    case 8:*v=a->count;return 1; case 12:*v=a->target;return 1; default:return 0; }
}
int mkdd_ai_write(MkddAi *a, uint32_t reg, uint32_t v) {
    if (!a) return 0;
    switch(reg) {
    case 0:
        a->control=(v & ~(INT_STATUS|RESET_COUNT)) | ((a->control&INT_STATUS)&~v);
        if (v&RESET_COUNT) { a->count=0; a->fraction=0; }
        irq(a); return 1;
    case 4:a->volume=v;return 1;
    case 8:a->count=v;a->fraction=0;return 1;
    case 12:a->target=v;return 1;
    default:return 0;
    }
}
