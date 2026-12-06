extern "C" {
#include "gcn_guest_scheduler_3ds.h"
#include "gcn_recomp_memory.h"
#include "gcn_guest_clock.h"
}
#include <atomic>
#include <cassert>
#include <cstdio>
static mkdd_gcn_memory *game_memory;
static std::atomic<int> phase{0};
static void put32(uint8_t *p,uint32_t v) { p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }
extern "C" void orig_OSSaveContext(CPU *cpu) {
    uint8_t *p=mkdd_gcn_memory_resolve(game_memory,cpu->r[3],0x2c8);assert(p);
    put32(p+4,cpu->r[1]);put32(p+0x198,cpu->lr);cpu->r[3]=0;
}
extern "C" void call_indirect(CPU *cpu,uint32_t address) {
    if (address==0x80003154) {
        cpu->msr|=MSR_EE;cpu->r[6]=0xabc;
        mkdd_guest_irq_set(1);irq_poll(cpu);assert(cpu->r[6]==0xabc && (cpu->msr&MSR_EE));
        assert(mkdd_guest_clock_write_spr(22,0));++g_vcount;irq_poll(cpu);
        assert(cpu->r[6]==0xabc && (cpu->msr&MSR_EE));
        cpu->r[1]=0x81700000;cpu->lr=0x80004000;cpu->r[3]=0x80010000;
        if (setjmp(*hle_context_jmpbuf(cpu))==0) {
            hle_OSSaveContext(cpu);assert(cpu->r[3]==0);phase=1;
            cpu->r[3]=0x80011000;hle_OSLoadContext(cpu);assert(false);
        } else {
            assert(cpu->r[3]==1 && phase==2);phase=3;
            cpu->r[3]=0x80010000;cpu->lr=0x80004004;
            if (setjmp(*hle_context_jmpbuf(cpu))==0) {
                hle_OSSaveContext(cpu);
                put32(game_memory->ram+0x11000+0x198,0x80012344);
                cpu->r[3]=0x80011000;hle_OSLoadContext(cpu);assert(false);
            } else { assert(cpu->r[3]==1 && phase==4);phase=5;return; }
        }
    }
    if (address==0x80012340) {
        assert(phase==1);phase=2;cpu->lr=0x80004010;cpu->r[1]=0x81710000;cpu->r[3]=0x80011000;
        if (setjmp(*hle_context_jmpbuf(cpu))==0) {
            hle_OSSaveContext(cpu);cpu->r[3]=0x80010000;hle_OSLoadContext(cpu);assert(false);
        }
        assert(false); /* Retired worker must never resume its old stack. */
    }
    if (address==0x80012344) {
        assert(phase==3);phase=4;cpu->r[3]=0x80010000;
        hle_OSLoadContext(cpu);assert(false);
    }
    if (address==0x80012348) {
        assert((cpu->r[3]==4 || cpu->r[3]==8) && cpu->r[4]==0x80012000 && !(cpu->msr&MSR_EE));
        assert(game_memory->ram[0x12000+0x1a3]&2);
        if (cpu->r[3]==4) mkdd_guest_irq_set(0);
        cpu->r[3]=cpu->r[4];hle_OSLoadContext(cpu);assert(false);
    }
    assert(false);
}
int main() {
    mkdd_gcn_memory memory;assert(mkdd_gcn_memory_init(&memory));game_memory=&memory;
    mkdd_guest_clock_reset();
    put32(memory.ram+0xd4,0x80012000);put32(memory.ram+0x3010,0x80012348);
    put32(memory.ram+0x3020,0x80012348);
    put32(memory.ram+0x11000+0x198,0x80012340);
    assert(mkdd_guest_scheduler_start(&memory,0x80003154,65536,0x30));
    assert(mkdd_guest_scheduler_join_boot(5000000000));assert(phase==5);
    assert(mkdd_guest_scheduler_stop(5000000000));mkdd_gcn_memory_free(&memory);
    std::puts("Guest external/decrementer interrupts, context switches and retirement passed with simulated host threads");
}
