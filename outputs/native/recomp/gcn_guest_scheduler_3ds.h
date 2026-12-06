#pragma once
#include "gcn_memory_3ds.h"
#include "recomp.h"
#include <stddef.h>
#include <stdint.h>
/* Experimental single-instance guest scheduler. Stop only after boot entry
   returns; do not destroy guest memory while workers are running. */
int mkdd_guest_scheduler_start(mkdd_gcn_memory *memory,uint32_t entry,size_t host_stack_bytes,int priority);
int mkdd_guest_scheduler_join_boot(uint64_t timeout_ns);
int mkdd_guest_scheduler_stop(uint64_t timeout_ns);
/* Deliver a guest DSI to the worker that made the failed memory access. */
int mkdd_guest_handle_dsi(uint32_t address,uint32_t dsisr);
void hle_OSSaveContext(CPU *cpu);
void hle_OSLoadContext(CPU *cpu);
