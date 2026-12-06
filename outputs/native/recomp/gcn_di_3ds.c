#include <stdio.h>
#include "gcn_boot_log.h"
#include "gcn_di_3ds.h"
#include <string.h>

static void update_irq(MkddDi *d) {
    int asserted = ((d->status & 0x10) && (d->status & 0x08)) ||
                   ((d->status & 0x04) && (d->status & 0x02)) ||
                   ((d->status & 0x40) && (d->status & 0x20)) ||
                   ((d->cover & 0x04) && (d->cover & 0x02));
    if (d->interrupt) d->interrupt(d->opaque, asserted);
}
void mkdd_di_init(MkddDi *d, GcnDisc *disc, mkdd_gcn_memory *memory,
                  void (*interrupt)(void *, int), void *opaque) {
    memset(d, 0, sizeof(*d)); d->disc = disc; d->memory = memory;
    d->interrupt = interrupt; d->opaque = opaque;
}
static void execute(MkddDi *d) {
    uint32_t cmd = d->command[0] >> 24;
    int success = 1;
    if (cmd == 0xa8) {
        uint32_t sub = (d->command[0] >> 16) & 0xff;
        uint64_t offset = sub == 0x40 ? 0 : (uint64_t)d->command[1] << 2;
        uint8_t *dst = mkdd_gcn_memory_resolve(d->memory, d->address, d->length);
        if ((sub != 0 && sub != 0x40) || offset > UINT32_MAX ||
            (d->length && (!dst || !gcn_disc_read(d->disc, (uint32_t)offset, dst, d->length)))) success = 0;
        if (success) { d->address += d->length; d->length = 0; }
    } else if (cmd == 0x12) {
        /* DVDLowInquiry expects a 32-byte drive information DMA reply. */
        static const uint8_t inquiry[32] = {0,0,0,2,0x20,0x06,0x05,0x26,0x41};
        uint8_t *dst=mkdd_gcn_memory_resolve(d->memory,d->address,sizeof inquiry);
        if (!dst || d->length!=sizeof inquiry) success=0;
        else {
            memcpy(dst,inquiry,sizeof inquiry);
            d->address+=sizeof inquiry;
            d->length=0;
        }
    } else if (cmd == 0xe0) {
        d->immediate = d->error; d->error = 0;
    } else if (cmd == 0xe1 && d->dtk) {
        uint32_t sub=(d->command[0]>>16)&0xff;
        uint64_t offset=(uint64_t)d->command[1]<<2;
        if (sub==0 && offset<=UINT32_MAX) success=mkdd_dtk_queue(d->dtk,(uint32_t)offset,d->command[2]);
        else if (sub==1) mkdd_dtk_cancel(d->dtk);
        else success=0;
    } else if (cmd == 0xe2 && d->dtk) {
        switch ((d->command[0]>>16)&0xff) {
        case 0:d->immediate=d->dtk->playing;break;
        case 1:d->immediate=(d->dtk->cursor & ~0x7fffu)>>2;break;
        case 2:d->immediate=d->dtk->start>>2;break;
        case 3:d->immediate=d->dtk->length;break;
        default:success=0;break;
        }
    } else if (cmd == 0xe4) {
        /* DVDLowAudioBufferConfig runs during disc initialization. The SD
           backend streams through DTK and has no drive buffer to resize. */
        d->immediate = 0;
    } else if (cmd == 0xab || cmd == 0xe3) {
        /* Seek and stop motor do not transfer data. */
    } else {
        success = 0;
    }
    d->control &= ~1u;
    if (success) d->status |= 0x10; /* Transfer complete. */
    else {
#ifdef __3DS__
        static unsigned reported;
        if (reported++<16) {
            char line[128];
            snprintf(line,sizeof line,"DI failed: command=%08lX arg=%08lX length=%08lX dma=%08lX",
                (unsigned long)d->command[0],(unsigned long)d->command[1],
                (unsigned long)d->length,(unsigned long)d->address);
            mkdd_boot_log(line);
        }
#endif
        d->error = 0x052000; d->status |= 0x04;
    }
    update_irq(d);
}
uint32_t mkdd_di_read(const MkddDi *d, uint32_t reg) {
    switch (reg) {
    case 0x00: return d->status; case 0x04: return d->cover;
    case 0x08: return d->command[0]; case 0x0c: return d->command[1]; case 0x10: return d->command[2];
    case 0x14: return d->address; case 0x18: return d->length; case 0x1c: return d->control;
    case 0x20: return d->immediate; case 0x24: return d->config; default: return 0;
    }
}
void mkdd_di_write(MkddDi *d, uint32_t reg, uint32_t v) {
    switch (reg) {
    case 0x00:
        d->status = (d->status & ~0x2au) | (v & 0x2a); d->status &= ~(v & 0x54);
        if (v & 1) d->status |= 0x40;
        update_irq(d); break;
    case 0x04: d->cover = (d->cover & ~2u) | (v & 2); d->cover &= ~(v & 4); update_irq(d); break;
    case 0x08: d->command[0] = v; break; case 0x0c: d->command[1] = v; break;
    case 0x10: d->command[2] = v; break; case 0x14: d->address = v & 0x03ffffe0; break;
    case 0x18: d->length = v & ~0x1fu; break;
    case 0x1c: d->control = v & 7; if (v & 1) execute(d); break;
    case 0x20: d->immediate = v; break; case 0x24: d->config = v; break;
    }
}
