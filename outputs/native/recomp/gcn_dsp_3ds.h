#pragma once
#include "gcn_memory_3ds.h"
#include "gcn_audio_dma.h"
#include <stdint.h>
/* Partial DSP register model: ARAM DMA only, no DSP program or audio mixer. */
typedef struct {
    mkdd_gcn_memory *memory;
    uint32_t main_addr, aram_addr, count;
    uint16_t control, size, mode, refresh;
    uint16_t mail_in_high, mail_in_low;
    uint32_t audio_address;
    uint16_t audio_control;
    MkddAudioSink audio_sink;
    void *audio_opaque;
    uint32_t mail_out[16];
    uint8_t mail_interrupt[16], mail_head, mail_count;
    int (*on_mail)(void *, uint32_t);
    int (*on_reset)(void *);
    void *mail_opaque;
    void (*irq)(void *, int);
    void *opaque;
} MkddDsp;
void mkdd_dsp_init(MkddDsp *d, mkdd_gcn_memory *memory, void (*irq)(void *, int), void *opaque);
int mkdd_dsp_read16(MkddDsp *d, uint32_t reg, uint16_t *value);
int mkdd_dsp_write16(MkddDsp *d, uint32_t reg, uint16_t value);
void mkdd_dsp_set_mail_handler(MkddDsp *d, int (*handler)(void *, uint32_t), void *opaque);
void mkdd_dsp_set_reset_handler(MkddDsp *d,int (*handler)(void *));
int mkdd_dsp_send_mail(MkddDsp *d, uint32_t value, int interrupt);
void mkdd_dsp_set_audio_sink(MkddDsp *d, MkddAudioSink sink, void *opaque);
/* Caller must pace this to the guest's audio clock; submits one buffer. */
int mkdd_dsp_audio_pump(MkddDsp *d);
void mkdd_dsp_audio_started(MkddDsp *d);
