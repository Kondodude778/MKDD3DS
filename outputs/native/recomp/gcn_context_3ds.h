#pragma once
#include "recomp.h"
#include "gcn_memory_3ds.h"
#include <stdbool.h>
/* GameCube OSContext memory layout. These routines serialize CPU state only;
   they do not create host stacks or switch threads. */
bool mkdd_context_save_exception(mkdd_gcn_memory *memory, uint32_t address, const CPU *cpu, uint32_t srr0);
bool mkdd_context_restore(mkdd_gcn_memory *memory, uint32_t address, CPU *cpu);
