#include "gcn_si_3ds.h"
#include <assert.h>
#include <stdio.h>
static void irq(void *p,int asserted) { *(int *)p=asserted; }
int main(void) {
    MkddSi s;int pending=0;uint32_t v;mkdd_si_init(&s,irq,&pending);
    assert(mkdd_si_write(&s,0x30,0x80));mkdd_si_poll(&s);
    assert(mkdd_si_read(&s,0x38,&v) && (v&0x20000000));
    assert(mkdd_si_read(&s,4,&v) && v==0x00808080);
    assert(mkdd_si_read(&s,8,&v) && v==0x80800000);
    assert(mkdd_si_write(&s,0x80,0));assert(mkdd_si_write(&s,0x34,0x40030001));
    assert(pending && mkdd_si_read(&s,0x80,&v) && v==0x09000000);
    assert(mkdd_si_write(&s,0x34,0xc0000000));assert(!pending);
    assert(!mkdd_si_read(&s,0x100,&v));puts("Serial interface polling and controller query passed");return 0;
}
