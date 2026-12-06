#pragma once
#include "gcn_dsp_3ds.h"
#include <stdint.h>
/* Guest-clock scheduling, single-threaded. Call at guest event boundaries.
   1 = buffer submitted, 0 = waiting/disabled, -1 = invalid or sink busy.
   The caller supplies monotonic 40.5 MHz guest time, and owns pacing. */
typedef struct {
    uint64_t due, remainder;
    uint32_t address, frames, rate;
    int running;
} MkddAudioClock;
int mkdd_audio_clock_step(MkddAudioClock *clock, MkddDsp *dsp, uint64_t ticks, uint32_t rate);
