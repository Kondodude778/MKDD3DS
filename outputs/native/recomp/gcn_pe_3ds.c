#include "gcn_pe_3ds.h"
#include <string.h>
enum { TOKEN_EN=1, FINISH_EN=2, TOKEN_INT=4, FINISH_INT=8 };
static void update(MkddPe *p) {
    if (p->irq) p->irq(p->opaque,!!((p->control&TOKEN_EN)&&(p->control&TOKEN_INT)),
                       !!((p->control&FINISH_EN)&&(p->control&FINISH_INT)));
}
void mkdd_pe_init(MkddPe *p,void (*irq)(void *,int,int),void *opaque) { memset(p,0,sizeof(*p));p->irq=irq;p->opaque=opaque; }
int mkdd_pe_read16(MkddPe *p,uint32_t off,uint16_t *value) {
    if (!p || !value || (off&1) || off>=0x40) return 0;
    if (off==0x0a) *value=p->control&(TOKEN_EN|FINISH_EN);
    else if (off==0x0e) *value=p->token;
    else *value=p->regs[off/2];return 1;
}
int mkdd_pe_write16(MkddPe *p,uint32_t off,uint16_t value) {
    if (!p || (off&1) || off>=0x40) return 0;
    if (off==0x0a) { p->control=(p->control&(TOKEN_INT|FINISH_INT)&~value)|(value&(TOKEN_EN|FINISH_EN));update(p); }
    else if (off==0x0e) p->token=value;else p->regs[off/2]=value;
    return 1;
}
void mkdd_pe_signal_token(MkddPe *p,uint16_t value,int interrupt) { if (!p) return;p->token=value;if (interrupt) p->control|=TOKEN_INT;update(p); }
void mkdd_pe_signal_finish(MkddPe *p) { if (!p) return;p->control|=FINISH_INT;update(p); }
