#pragma once
#include <stdint.h>
/* Timing advances explicitly using monotonic guest ticks. */
typedef struct {
    uint32_t control, volume, count, target;
    uint64_t ticks, fraction;
    void (*interrupt)(void *, int);
    void *opaque;
} MkddAi;
void mkdd_ai_init(MkddAi *ai, void (*interrupt)(void *, int), void *opaque);
int mkdd_ai_advance(MkddAi *ai, uint64_t guest_ticks);
uint32_t mkdd_ai_dma_rate(const MkddAi *ai);
int mkdd_ai_read(const MkddAi *ai, uint32_t reg, uint32_t *value);
int mkdd_ai_write(MkddAi *ai, uint32_t reg, uint32_t value);
