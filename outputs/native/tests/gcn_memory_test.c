#include "gcn_memory_3ds.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    mkdd_gcn_memory memory={0};assert(mkdd_gcn_memory_init(&memory));
    uint8_t *physical=mkdd_gcn_memory_resolve(&memory,0x1234,4);
    uint8_t *cached=mkdd_gcn_memory_resolve(&memory,0x80001234,4);
    uint8_t *uncached=mkdd_gcn_memory_resolve(&memory,0xC0001234,4);
    assert(physical && physical==cached && cached==uncached && *physical==0);
    *physical=0x5a;assert(*cached==0x5a && *uncached==0x5a);
    assert(mkdd_gcn_memory_resolve(&memory,0xE0000000,1)==memory.locked_cache);
    assert(mkdd_gcn_memory_resolve(&memory,0xE003FFFF,1));
    assert(!mkdd_gcn_memory_resolve(&memory,0xE003FFFF,2));
    assert(mkdd_gcn_memory_resolve(&memory,0x817FFFFF,1));
    assert(!mkdd_gcn_memory_resolve(&memory,0x817FFFFF,2));
    assert(!mkdd_gcn_memory_resolve(&memory,0xCC008000,4));
    assert(!mkdd_gcn_memory_resolve(&memory,0x20000000,4));
    assert(!mkdd_gcn_memory_resolve(&memory,0x80000000,0));
    assert(memory.aram && memory.aram[0]==0);
    mkdd_gcn_memory_free(&memory);assert(!memory.ram && !memory.aram && !memory.locked_cache);
    puts("GameCube memory: aliases, cache, boundaries and unsupported addresses passed");return 0;
}
