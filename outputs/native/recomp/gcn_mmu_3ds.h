#pragma once
#include "gcn_memory_3ds.h"
#include <stdint.h>
/* Partial Gekko hashed page table walker. No DSI exception delivery or TLB. */
typedef struct {
    mkdd_gcn_memory *memory;
    uint32_t sdr1, segment[16];
} MkddMmu;
void mkdd_mmu_init(MkddMmu *mmu, mkdd_gcn_memory *memory);
void mkdd_mmu_set_sdr1(MkddMmu *mmu, uint32_t value);
void mkdd_mmu_set_segment(MkddMmu *mmu, unsigned segment, uint32_t value);
/* 1 = translated, 0 = no valid PTE, -1 = protection fault. */
int mkdd_mmu_translate(MkddMmu *mmu, uint32_t ea, int write, uint32_t *physical);
void mkdd_mmu_bind_hooks(MkddMmu *mmu);
int mkdd_mmu_set_bound_sdr1(uint32_t value);
