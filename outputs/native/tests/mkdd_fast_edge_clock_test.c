#include "recomp.h"
#include "gcn_guest_clock.h"
#include <assert.h>
#include <stdio.h>
static unsigned callbacks;
static uint64_t callback_tick;
static void hit(void *data,uint64_t tick) {(void)data;++callbacks;callback_tick=tick;}
static void edges(CPU *c,unsigned n) {while(n--){IRQ_CHECK();}}
int main(void) {
    CPU cpu={0};
    mkdd_guest_clock_reset();
    edges(&cpu,10);assert(mkdd_guest_clock_ticks()==20);
    mkdd_guest_clock_schedule(40,hit,NULL);
    edges(&cpu,9);assert(callbacks==0 && mkdd_guest_clock_ticks()==38);
    edges(&cpu,1);assert(callbacks==1 && callback_tick==40);
    edges(&cpu,3);assert(mkdd_guest_clock_ticks()==46);
    mkdd_guest_irq_set(1);edges(&cpu,5);
    assert(mkdd_guest_clock_ticks()==56);
    mkdd_guest_irq_set(0);
    mkdd_guest_advance_edges(0xffffffe0u);
    assert(mkdd_guest_edge_count()==0xfffffffcu);
    edges(&cpu,8);assert(mkdd_guest_edge_count()==0x100000004ull);
    mkdd_guest_clock_schedule(mkdd_guest_clock_ticks()+100,hit,NULL);
    extern void mkdd_guest_idle_until_event(CPU *);
    mkdd_guest_idle_until_event(&cpu);
    assert(callbacks==2 && callback_tick==0x20000006cull);
    puts("Exact countdown, pending interrupts, wrap, bulk advance and idle jump passed");
    return 0;
}
