#include "gcn_memory_3ds.h"
#include <stdlib.h>
#include <string.h>

bool mkdd_gcn_memory_init(mkdd_gcn_memory *memory) {
    if (!memory) return false;
    memset(memory,0,sizeof(*memory));
    memory->ram=calloc(1,MKDD_GCN_RAM_BYTES);
    memory->aram=calloc(1,MKDD_GCN_ARAM_BYTES);
    memory->locked_cache=calloc(1,MKDD_GCN_LOCKED_CACHE_BYTES);
    if (!memory->ram || !memory->aram || !memory->locked_cache) {
        mkdd_gcn_memory_free(memory);return false;
    }
    return true;
}
void mkdd_gcn_memory_free(mkdd_gcn_memory *memory) {
    if (!memory) return;
    free(memory->ram);free(memory->aram);free(memory->locked_cache);
    memset(memory,0,sizeof(*memory));
}
uint8_t *mkdd_gcn_memory_resolve(mkdd_gcn_memory *memory,uint32_t address,size_t length) {
    if (!memory || !length) return NULL;
    uint8_t *base=NULL;uint32_t offset=0;size_t limit=0;
    if (address<MKDD_GCN_RAM_BYTES) {
        base=memory->ram;offset=address;limit=MKDD_GCN_RAM_BYTES;
    } else if (address>=0x80000000u && address<0x80000000u+MKDD_GCN_RAM_BYTES) {
        base=memory->ram;offset=address-0x80000000u;limit=MKDD_GCN_RAM_BYTES;
    } else if (address>=0xC0000000u && address<0xC0000000u+MKDD_GCN_RAM_BYTES) {
        base=memory->ram;offset=address-0xC0000000u;limit=MKDD_GCN_RAM_BYTES;
    } else if (address>=0xE0000000u && address<0xE0000000u+MKDD_GCN_LOCKED_CACHE_BYTES) {
        base=memory->locked_cache;offset=address-0xE0000000u;limit=MKDD_GCN_LOCKED_CACHE_BYTES;
    }
    if (!base || offset>=limit || length>limit-offset) return NULL;
    return base+offset;
}
