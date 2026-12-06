#pragma once
#include "gcn_disc_3ds.h"
#include <stddef.h>
#include <stdint.h>
typedef struct {
    GcnDisc *disc;
    uint32_t start, length, cursor, next_start, next_length;
    uint32_t generation;
    int32_t history[2][2];
    int playing, stop_at_end;
} MkddDtk;
void mkdd_dtk_init(MkddDtk *dtk, GcnDisc *disc);
int mkdd_dtk_queue(MkddDtk *dtk, uint32_t offset, uint32_t length);
void mkdd_dtk_cancel(MkddDtk *dtk);
/* Decodes one 32-byte DTK block into 28 signed interleaved stereo frames. */
int mkdd_dtk_decode(MkddDtk *dtk, int16_t output[56]);
