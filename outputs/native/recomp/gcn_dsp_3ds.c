#include "gcn_dsp_3ds.h"
#include <string.h>
enum { AID_INT=0x08, AID_MASK=0x10, ARAM_INT=0x20, ARAM_MASK=0x40, DSP_INT=0x80, DSP_MASK=0x100, INT_BITS=0xa8, DMA_BUSY=0x200 };
static void update(MkddDsp *d) { if (d->irq) d->irq(d->opaque,!!(((d->control & AID_INT) && (d->control & AID_MASK)) || ((d->control & ARAM_INT) && (d->control & ARAM_MASK)) || ((d->control & DSP_INT) && (d->control & DSP_MASK)))); }
void mkdd_dsp_init(MkddDsp *d, mkdd_gcn_memory *memory, void (*irq)(void *, int), void *opaque) {
    memset(d,0,sizeof(*d)); d->memory=memory; d->irq=irq; d->opaque=opaque; d->mode=1;
}
void mkdd_dsp_set_mail_handler(MkddDsp *d, int (*handler)(void *, uint32_t), void *opaque) {
    if (d) { d->on_mail=handler; d->mail_opaque=opaque; }
}
void mkdd_dsp_set_reset_handler(MkddDsp *d,int (*handler)(void *)) { if (d) d->on_reset=handler; }
int mkdd_dsp_send_mail(MkddDsp *d, uint32_t value, int interrupt) {
    if (!d || d->mail_count==16) return 0;
    unsigned index=(d->mail_head+d->mail_count)&15;
    d->mail_out[index]=value; d->mail_interrupt[index]=!!interrupt; ++d->mail_count;
    if (d->mail_count==1 && interrupt) { d->control |= DSP_INT; update(d); }
    return 1;
}
void mkdd_dsp_set_audio_sink(MkddDsp *d, MkddAudioSink sink, void *opaque) {
    if (d) { d->audio_sink=sink; d->audio_opaque=opaque; }
}
void mkdd_dsp_audio_started(MkddDsp *d) { if (d) { d->control |= AID_INT; update(d); } }
int mkdd_dsp_audio_pump(MkddDsp *d) {
    if (!d || !(d->audio_control&0x8000)) return 0;
    size_t frames=(size_t)(d->audio_control&0x7fff)*8;
    if (!frames || !mkdd_audio_dma_submit(d->memory,d->audio_address,frames,d->audio_sink,d->audio_opaque)) return 0;
    d->control |= AID_INT; update(d); return 1;
}
static int transfer(MkddDsp *d) {
    uint32_t len=d->count & 0x7fffffffu, address=d->main_addr & 0x01ffffffu;
    if (!d->memory || !d->memory->aram) return 0;
    if (!len) { d->count &= 0x80000000u; d->control |= ARAM_INT; update(d); return 1; }
    uint8_t *main=mkdd_gcn_memory_resolve(d->memory,address,len);
    if (!main) return 0;
    uint32_t valid=d->aram_addr < MKDD_GCN_ARAM_BYTES ? MKDD_GCN_ARAM_BYTES-d->aram_addr : 0;
    if (valid>len) valid=len;
    if (d->count & 0x80000000u) {
        if (valid) memcpy(main,d->memory->aram+d->aram_addr,valid);
        if (valid<len) memset(main+valid,0,len-valid);
    } else if (valid) memcpy(d->memory->aram+d->aram_addr,main,valid);
    d->count &= 0x80000000u; d->control |= ARAM_INT; update(d); return 1;
}
int mkdd_dsp_read16(MkddDsp *d, uint32_t r, uint16_t *v) {
    if (!d || !v) return 0;
    switch(r) {
    case 0x00:*v=d->mail_in_high;break; case 0x02:*v=d->mail_in_low;break;
    case 0x04:*v=d->mail_count ? (uint16_t)(d->mail_out[d->mail_head]>>16)|0x8000 : 0;break;
    case 0x06:
        *v=d->mail_count ? (uint16_t)d->mail_out[d->mail_head] : 0;
        if (d->mail_count) {
            d->mail_head=(d->mail_head+1)&15; --d->mail_count;
            if (d->mail_count && d->mail_interrupt[d->mail_head]) { d->control |= DSP_INT; update(d); }
        }
        break;
    case 0x0a:*v=d->control;break; case 0x12:*v=d->size;break; case 0x16:*v=d->mode;break; case 0x1a:*v=d->refresh;break;
    case 0x20:*v=d->main_addr>>16;break; case 0x22:*v=d->main_addr;break;
    case 0x24:*v=d->aram_addr>>16;break; case 0x26:*v=d->aram_addr;break;
    case 0x28:*v=d->count>>16;break; case 0x2a:*v=d->count;break; default:return 0;
    case 0x30:*v=d->audio_address>>16;break; case 0x32:*v=d->audio_address;break;
    case 0x36:*v=d->audio_control;break;
    } return 1;
}
int mkdd_dsp_write16(MkddDsp *d, uint32_t r, uint16_t v) {
    if (!d) return 0;
    switch(r) {
    case 0x00:d->mail_in_high=v;return 1;
    case 0x02:
        if (!d->on_mail) return 0;
        {
            uint32_t mail=((uint32_t)d->mail_in_high<<16)|v;
            d->mail_in_low=v; d->mail_in_high &= 0x7fff;
            return d->on_mail(d->mail_opaque,mail);
        }
    case 0x0a:
        d->control=(uint16_t)(((d->control & (INT_BITS|DMA_BUSY)) & ~(v&INT_BITS)) | (v & ~(INT_BITS|DMA_BUSY|1)));
        if (v&1) {
            d->mail_head=d->mail_count=0;d->mail_in_high=d->mail_in_low=0;
            if (d->on_reset && !d->on_reset(d->mail_opaque)) return 0;
        }
        if (!(v&0x800)) {
            d->control&=(uint16_t)~0x400;d->mail_head=d->mail_count=0;
            if (!mkdd_dsp_send_mail(d,0x80544348u,0)) return 0;
        }
        d->control&=(uint16_t)~2u;
        update(d); return 1;
    case 0x12:d->size=v;return 1;case 0x16:d->mode=v;return 1;case 0x1a:d->refresh=v;return 1;
    case 0x20:d->main_addr=(d->main_addr&0xffff)|((uint32_t)v<<16);return 1;
    case 0x22:d->main_addr=(d->main_addr&0xffff0000u)|(v&~31u);return 1;
    case 0x24:d->aram_addr=(d->aram_addr&0xffff)|((uint32_t)v<<16);return 1;
    case 0x26:d->aram_addr=(d->aram_addr&0xffff0000u)|(v&~31u);return 1;
    case 0x28:d->count=(d->count&0xffff)|((uint32_t)v<<16);return 1;
    case 0x2a:d->count=(d->count&0xffff0000u)|(v&~31u);return transfer(d);
    case 0x30:d->audio_address=(d->audio_address&0xffff)|((uint32_t)(v&0x3ff)<<16);return 1;
    case 0x32:d->audio_address=(d->audio_address&0xffff0000u)|(v&~31u);return 1;
    case 0x36:d->audio_control=v;return 1;
    default:return 0;
    }
}
