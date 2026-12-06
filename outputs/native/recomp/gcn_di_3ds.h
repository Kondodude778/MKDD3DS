#pragma once
#include "gcn_disc_3ds.h"
#include "gcn_memory_3ds.h"
#include "gcn_dtk_3ds.h"
#include <stdint.h>

/* Synchronous, partial DVD-interface model. No audio stream or timing model. */
typedef struct {
    GcnDisc *disc;
    MkddDtk *dtk;
    mkdd_gcn_memory *memory;
    uint32_t status, cover, command[3], address, length, control, immediate, config;
    uint32_t error;
    void (*interrupt)(void *opaque, int asserted);
    void *opaque;
} MkddDi;
void mkdd_di_init(MkddDi *di, GcnDisc *disc, mkdd_gcn_memory *memory,
                  void (*interrupt)(void *, int), void *opaque);
uint32_t mkdd_di_read(const MkddDi *di, uint32_t reg);
void mkdd_di_write(MkddDi *di, uint32_t reg, uint32_t value);
