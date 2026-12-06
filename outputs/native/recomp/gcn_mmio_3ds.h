#pragma once
#include "gcn_di_3ds.h"
#include "gcn_gx_fifo.h"
#include "gcn_dsp_3ds.h"
#include "gcn_ai_3ds.h"
#include "gcn_vi_3ds.h"
#include "gcn_exi_3ds.h"
#include "gcn_si_3ds.h"
#include "gcn_pe_3ds.h"
#include <stdint.h>
/* Partial MMIO dispatcher: only PI interrupt registers and DI are implemented.
   Unsupported device accesses terminate instead of returning fabricated data. */
typedef struct {
    MkddDi *di;
    MkddGxFifo *gx;
    MkddDsp *dsp;
    MkddAi *ai;
    MkddVi *vi;
    MkddExi *exi;
    MkddSi *si;
    MkddPe *pe;
    /* MI register readback only; protection faults are not yet emulated. */
    uint16_t mi_regs[128];
    /* CP is used while the game brings up its GX FIFO.  The actual FIFO
       command stream is consumed by g_gp_buf below; these are its hardware
       register latches. */
    uint16_t cp_regs[32];
    uint32_t pi_status, pi_mask, fifo_base, fifo_end, fifo_write;
    void (*interrupt)(void *opaque, int asserted);
    void *opaque;
} MkddMmio;
void mkdd_mmio_bind(MkddMmio *mmio, MkddDi *di, void (*interrupt)(void *, int), void *opaque);
/* Persist runtime-owned device bindings separately from register state.  A
   guest reset may clear register latches, but it must never detach devices. */
void mkdd_mmio_set_devices(MkddMmio *mmio,MkddGxFifo *gx,MkddDsp *dsp,MkddAi *ai,
                           MkddVi *vi,MkddExi *exi,MkddSi *si,MkddPe *pe);
void mkdd_mmio_di_interrupt(void *opaque, int asserted);
void mkdd_mmio_dsp_interrupt(void *opaque, int asserted);
void mkdd_mmio_ai_interrupt(void *opaque, int asserted);
void mkdd_mmio_vi_interrupt(void *opaque, int asserted);
void mkdd_mmio_exi_interrupt(void *opaque, int asserted);
void mkdd_mmio_si_interrupt(void *opaque, int asserted);
void mkdd_mmio_pe_interrupt(void *opaque,int token,int finish);
