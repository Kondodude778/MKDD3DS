#include "recomp.h"
#include "gcn_recomp_memory.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void hle_OSReport(CPU *cpu);
int main(void) {
    CPU cpu={0};mkdd_gcn_memory memory;assert(mkdd_gcn_memory_init(&memory));
    mkdd_recomp_bind_memory(&memory,NULL);memcpy(memory.ram+0x100,"guest report\n",14);
    cpu.r[3]=0x80000100;hle_OSReport(&cpu);
    cpu.r[5]=12;cpu.r[6]=7;
    /* tw: trap if equal, with different operands; twi: signed less-than, false. */
    hle_trap(&cpu,0,(4u<<21)|(5u<<16)|(6u<<11));
    hle_trap(&cpu,0,(3u<<26)|(16u<<21)|(5u<<16)|7u);
    hle_sc(&cpu,0);
    mkdd_recomp_bind_memory(NULL,NULL);mkdd_gcn_memory_free(&memory);
    puts("Guest reporting and non-triggering trap conditions passed");return 0;
}
