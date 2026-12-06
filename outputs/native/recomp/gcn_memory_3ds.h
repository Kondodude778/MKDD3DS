#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Standalone memory foundation; not yet connected to gcn-recomp's MMU or IO. */
enum { MKDD_GCN_RAM_BYTES=0x01800000, MKDD_GCN_ARAM_BYTES=0x01000000,
       MKDD_GCN_LOCKED_CACHE_BYTES=0x00040000 };
typedef struct { uint8_t *ram,*aram,*locked_cache; } mkdd_gcn_memory;
bool mkdd_gcn_memory_init(mkdd_gcn_memory *memory);
void mkdd_gcn_memory_free(mkdd_gcn_memory *memory);
/* Resolves physical, cached and uncached RAM aliases and the locked cache.
 * Unsupported addresses, MMIO and ranges crossing a region return NULL. */
uint8_t *mkdd_gcn_memory_resolve(mkdd_gcn_memory *memory,uint32_t address,size_t length);
