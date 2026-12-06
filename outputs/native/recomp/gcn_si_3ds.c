#include "gcn_si_3ds.h"
#include <string.h>
enum { RDST_MASK=1u<<27,RDST_INT=1u<<28,COMERR=1u<<29,TC_MASK=1u<<30,TC_INT=1u<<31 };
static void update(MkddSi *s) {
    if (s->status&0x20202020u) s->csr|=RDST_INT;else s->csr&=~RDST_INT;
    if (s->irq) s->irq(s->opaque,!!(((s->csr&TC_INT)&&(s->csr&TC_MASK))||((s->csr&RDST_INT)&&(s->csr&RDST_MASK))));
}
void mkdd_si_init(MkddSi *s,void (*irq)(void *,int),void *opaque) {
    memset(s,0,sizeof(*s));s->irq=irq;s->opaque=opaque;s->connected=1;
    s->stick_x=s->stick_y=s->c_x=s->c_y=128;
}
static void response(MkddSi *s,unsigned ch,uint32_t *hi,uint32_t *lo) {
    if (ch || !s->connected) { *hi=0x80000000u;*lo=0;return; }
    *hi=((uint32_t)(s->buttons&0x1f7f)<<16)|0x00800000u|((uint32_t)s->stick_x<<8)|s->stick_y;
    unsigned mode=(s->output[ch]>>8)&7;
    switch(mode) {
    case 3:*lo=(uint32_t)s->c_x<<24|(uint32_t)s->c_y<<16|(uint32_t)s->trig_l<<8|s->trig_r;break;
    case 1:*lo=(uint32_t)(s->c_x&0xf0)<<24|(uint32_t)(s->c_y&0xf0)<<20|(uint32_t)s->trig_l<<8|s->trig_r;break;
    case 2:*lo=(uint32_t)(s->c_x&0xf0)<<24|(uint32_t)(s->c_y&0xf0)<<20|(uint32_t)(s->trig_l&0xf0)<<12|(uint32_t)(s->trig_r&0xf0)<<8;break;
    case 4:*lo=(uint32_t)s->c_x<<24|(uint32_t)s->c_y<<16;break;
    default:*lo=(uint32_t)s->c_x<<24|(uint32_t)s->c_y<<16|(uint32_t)(s->trig_l&0xf0)<<8|(uint32_t)(s->trig_r&0xf0)<<4;
    }
}
void mkdd_si_poll(MkddSi *s) {
    for (unsigned ch=0;ch<4;ch++) if ((s->poll>>4)&(8u>>ch)) {
        unsigned shift=24-8*ch;if (!ch && s->connected) { s->status|=0x20u<<shift;s->status&=~(0x08u<<shift); }
        else s->status|=0x08u<<shift;
    } update(s);
}
int mkdd_si_read(MkddSi *s,uint32_t off,uint32_t *v) {
    if (!s || !v || (off&3) || off>=0x100) return 0;
    if (off>=0x80) { unsigned i=off-0x80;*v=(uint32_t)s->buffer[i]<<24|(uint32_t)s->buffer[i+1]<<16|(uint32_t)s->buffer[i+2]<<8|s->buffer[i+3];return 1; }
    if (off<0x30) { unsigned ch=off/12,reg=(off%12)/4;uint32_t hi,lo;
        if (!reg) { *v=s->output[ch];return 1; }response(s,ch,&hi,&lo);
        if (reg==1) *v=hi;else { *v=lo;s->status&=~(0x20u<<(24-8*ch));update(s); }return 1;
    }
    switch(off) { case 0x30:*v=s->poll;return 1;case 0x34:*v=s->csr;return 1;case 0x38:*v=s->status;return 1;case 0x3c:*v=s->exilk;return 1;default:return 0; }
}
int mkdd_si_write(MkddSi *s,uint32_t off,uint32_t v) {
    if (!s || (off&3) || off>=0x100) return 0;
    if (off>=0x80) { unsigned i=off-0x80;s->buffer[i]=v>>24;s->buffer[i+1]=v>>16;s->buffer[i+2]=v>>8;s->buffer[i+3]=v;return 1; }
    if (off<0x30) { if (!(off%12)) s->output[off/12]=v;return 1; }
    switch(off) {
    case 0x30:s->poll=v;return 1;
    case 0x34: {
        uint32_t keep=s->csr&(TC_INT|RDST_INT|COMERR);if (v&TC_INT) keep&=~TC_INT;
        s->csr=(v&~(TC_INT|RDST_INT|COMERR))|keep;
        if (v&1) {
            unsigned ch=(v>>1)&3,inlen=(v>>8)&0x7f;if (!inlen) inlen=128;
            uint8_t cmd=s->buffer[0],out[128]={0};s->csr=(s->csr&~1u)|TC_INT;
            if (ch || !s->connected) { s->csr|=COMERR;s->status|=0x08u<<(24-8*ch); }
            else {
                s->csr&=~COMERR;
                if (cmd==0 || cmd==0xff) out[0]=9;
                else if (cmd==0x41 || cmd==0x42) { out[1]=0x80;for (unsigned i=2;i<=5;i++) out[i]=0x80; }
                else if (cmd==0x40) { uint32_t hi,lo;response(s,ch,&hi,&lo);for (unsigned i=0;i<4;i++) { out[i]=hi>>(24-8*i);out[4+i]=lo>>(24-8*i); } }
                memcpy(s->buffer,out,inlen);
            }
        }
        update(s);return 1;
    }
    case 0x38:s->status&=~(v&0x0f0f0f0fu);return 1;case 0x3c:s->exilk=v;return 1;default:return 0;
    }
}
