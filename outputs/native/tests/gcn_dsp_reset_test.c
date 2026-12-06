#include "gcn_dsp_3ds.h"
#include <assert.h>
#include <stdio.h>
static int reset(void *opaque) { return mkdd_dsp_send_mail((MkddDsp *)opaque,0x8071feedu,0); }
int main(void) {
    MkddDsp d;uint16_t hi,lo;mkdd_dsp_init(&d,NULL,NULL,NULL);
    mkdd_dsp_set_mail_handler(&d,NULL,&d);mkdd_dsp_set_reset_handler(&d,reset);
    assert(mkdd_dsp_write16(&d,0x0a,0x08ac));assert(mkdd_dsp_write16(&d,0x0a,0x0805));
    assert(mkdd_dsp_read16(&d,0x0a,&hi) && !(hi&1));
    assert(mkdd_dsp_read16(&d,4,&hi) && mkdd_dsp_read16(&d,6,&lo));
    assert(hi==0x8071 && lo==0xfeed);
    assert(mkdd_dsp_write16(&d,0x0a,0));assert(mkdd_dsp_read16(&d,4,&hi) && mkdd_dsp_read16(&d,6,&lo));
    assert(hi==0x8054 && lo==0x4348);puts("DSP reset and initialization mailbox passed");return 0;
}
