#pragma once
#include "gcn_di_3ds.h"
#include "gcn_dol_loader.h"
#include "gcn_mmio_3ds.h"
#include "gcn_mmu_3ds.h"
#include <stdbool.h>
/* Experimental single-instance runtime. It is not a playable game. */
typedef struct {
    mkdd_gcn_memory memory;
    GcnDisc *disc;
    MkddDi di;
    MkddDtk dtk;
    MkddMmio mmio;
    MkddGxFifo gx;
    MkddDsp dsp;
    MkddAi ai;
    MkddVi vi;
    MkddExi exi;
    MkddSi si;
    MkddPe pe;
    MkddMmu mmu;
    mkdd_dol_info dol;
    void (*interrupt)(void *, int);
    void *interrupt_opaque;
    bool initialized;
    bool audio_active, audio_failed;
    unsigned guest_state;
    void *graphics;
} MkddRuntime;
bool mkdd_runtime_init(MkddRuntime *runtime, void (*interrupt)(void *, int), void *opaque);
/* Reassert host-only device links after guest-side state changes. */
void mkdd_runtime_repair_mmio(MkddMmio *mmio);
/* Returns false if guest entry is unknown or a worker cannot start. */
bool mkdd_runtime_start_guest(MkddRuntime *runtime,size_t stack_bytes,int priority);
/* Joins a returned boot worker, then stops parked workers. Timeout preserves
   the runtime and can be retried; it cannot stop a running boot worker. */
bool mkdd_runtime_finish_guest(MkddRuntime *runtime,uint64_t timeout_ns);
void mkdd_runtime_destroy(MkddRuntime *runtime);
