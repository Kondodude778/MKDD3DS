#include "recomp.h"
#include "gcn_guest_clock.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    CPU cpu={0};mkdd_guest_clock_reset();
    assert(mkdd_guest_clock_read_spr(268)==0);
    g_vcount=10;assert(mkdd_guest_clock_read_spr(268)==20);
    assert(mkdd_guest_clock_write_spr(285,0x12345678));
    assert(mkdd_guest_clock_write_spr(284,0xfffffff0));
    assert(mkdd_guest_clock_read_spr(269)==0x12345678 && mkdd_guest_clock_read_spr(268)==0xfffffff0);
    g_vcount=20;assert(mkdd_guest_clock_read_spr(269)==0x12345679 && mkdd_guest_clock_read_spr(268)==4);
    assert(mkdd_guest_clock_write_spr(22,9));assert(g_vlimit==25);
    g_vcount=24;assert(mkdd_guest_clock_read_spr(22)==1);irq_poll(&cpu);
    g_vcount=25;assert(mkdd_guest_clock_read_spr(22)==0xffffffffu);irq_poll(&cpu);
    assert(mkdd_guest_clock_write_spr(22,0xffffffffu));assert(g_vlimit==UINT64_MAX);
    mkdd_guest_clock_reset();mkdd_guest_irq_set(1);assert(g_vlimit==0);irq_poll(&cpu);
    mkdd_guest_irq_set(0);assert(g_vlimit==UINT64_MAX);
    puts("Guest timebase, decrementer, and interrupt pending checks passed");return 0;
}
