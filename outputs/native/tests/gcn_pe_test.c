#include "gcn_pe_3ds.h"
#include <assert.h>
#include <stdio.h>
typedef struct { int token,finish; } Irq;
static void irq(void *opaque,int token,int finish) { Irq *i=opaque;i->token=token;i->finish=finish; }
int main(void) {
    MkddPe pe;Irq pending={0};uint16_t v;mkdd_pe_init(&pe,irq,&pending);
    assert(mkdd_pe_write16(&pe,0x0a,3));mkdd_pe_signal_token(&pe,0x1234,1);mkdd_pe_signal_finish(&pe);
    assert(pending.token && pending.finish);
    assert(mkdd_pe_read16(&pe,0x0a,&v) && v==3);
    assert(mkdd_pe_read16(&pe,0x0e,&v) && v==0x1234);
    assert(mkdd_pe_write16(&pe,0x0a,7));assert(!pending.token && pending.finish);
    assert(mkdd_pe_write16(&pe,0x0a,11));assert(!pending.token && !pending.finish);
    assert(!mkdd_pe_read16(&pe,0x40,&v));puts("PE token and finish interrupt registers passed");return 0;
}
