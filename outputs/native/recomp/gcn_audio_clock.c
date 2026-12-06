#include "gcn_audio_clock.h"
#include <stdint.h>
enum { GUEST_TICKS_PER_SECOND=40500000 };
static int start(MkddAudioClock *c, MkddDsp *d, uint64_t start_tick, uint32_t rate) {
    uint32_t frames=(d->audio_control&0x7fffu)*8u;
    if (!frames || (rate!=32000 && rate!=48000)) return 0;
    if (c->rate!=rate) c->remainder=0;
    uint64_t numerator=(uint64_t)frames*GUEST_TICKS_PER_SECOND+c->remainder;
    uint64_t duration=numerator/rate;
    if (UINT64_MAX-start_tick<duration) return 0;
    c->rate=rate; c->remainder=numerator%rate; c->due=start_tick+duration;
    c->address=d->audio_address; c->frames=frames; c->running=1;
    mkdd_dsp_audio_started(d);
    return 1;
}
int mkdd_audio_clock_step(MkddAudioClock *c, MkddDsp *d, uint64_t ticks, uint32_t rate) {
    if (!c || !d) return -1;
    if (!c->running) {
        if (!(d->audio_control&0x8000)) return 0;
        return start(c,d,ticks,rate) ? 0 : -1;
    }
    if (ticks<c->due) return 0;
    if (!mkdd_audio_dma_submit(d->memory,c->address,c->frames,d->audio_sink,d->audio_opaque)) return -1;
    uint64_t previous_due=c->due; c->running=0;
    if ((d->audio_control&0x8000) && rate==c->rate) {
        if (!start(c,d,previous_due,rate)) return -1;
    }
    return 1;
}
