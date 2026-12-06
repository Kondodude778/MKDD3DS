#include "recomp.h"
#include "gcn_mmu_3ds.h"
#include <stdlib.h>

static MkddMmu *active_mmu;
void mkdd_mmu_bind_hooks(MkddMmu *mmu) { active_mmu = mmu; }
int mkdd_mmu_set_bound_sdr1(uint32_t value) {
    if (!active_mmu) return 0;
    mkdd_mmu_set_sdr1(active_mmu,value);return 1;
}
void hle_mtsr(CPU *cpu, uint32_t segment, uint32_t value) {
    (void)cpu;
    if (!active_mmu) abort();
    mkdd_mmu_set_segment(active_mmu, segment & 15, value);
}
uint32_t hle_mfsr(CPU *cpu, uint32_t segment) {
    (void)cpu;
    if (!active_mmu) abort();
    return active_mmu->segment[segment & 15];
}
void hle_tlbie(CPU *cpu, uint32_t ea) {
    (void)cpu; (void)ea;
    if (!active_mmu) abort();
    /* The current walker has no cached translations to invalidate. */
}
