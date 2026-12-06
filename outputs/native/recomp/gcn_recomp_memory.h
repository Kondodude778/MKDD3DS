#pragma once
#include "gcn_memory_3ds.h"
#include <stddef.h>
#include <stdint.h>
/* A page-table translator returns a physical address or reports failure. */
typedef int (*MkddTranslateAddress)(uint32_t address, int write, uint32_t *physical);
void mkdd_recomp_bind_memory(mkdd_gcn_memory *memory, MkddTranslateAddress translate);
/* Guest faults are offered to the current guest thread's DSI handler before abort. */
uint8_t *mkdd_recomp_host(uint32_t address, size_t size, int write);

/* Translated loads and stores most often access one of the three MEM1
   aliases. Keep the checked slow path for MMU, locked cache and faults. */
extern uint8_t *mkdd_recomp_mem1;
static inline __attribute__((always_inline))
uint8_t *mkdd_recomp_host_fast(uint32_t address, size_t size, int write) {
    uint32_t segment=address>>30;
    uint32_t offset=address&0x3fffffffu;
    if (segment!=1 && size && size<=MKDD_GCN_RAM_BYTES &&
        offset<=MKDD_GCN_RAM_BYTES-size && mkdd_recomp_mem1)
        return mkdd_recomp_mem1+offset;
    return mkdd_recomp_host(address,size,write);
}
