#include "recomp.h"
#include <math.h>
#include <string.h>

/* Gekko paired-single quantized memory operations, using checked guest loads. */
static int scale6(uint32_t n) { n&=63; return n&32 ? (int)n-64 : (int)n; }
/* GQR scales lie within [-32, 31]. Both the scale and its inverse are
   exactly representable as normal IEEE-754 single precision powers of two. */
static float scale_factor(int exponent) {
    uint32_t bits=(uint32_t)(127+exponent)<<23;
    float factor;
    memcpy(&factor,&bits,sizeof(factor));
    return factor;
}
static double read_value(uint32_t type,float factor,uint32_t a,int i) {
    switch(type) {
    case 4:return (float)(uint8_t)LD8(a+i)*factor;
    case 5:return (float)(uint16_t)LD16(a+i*2)*factor;
    case 6:return (float)(int8_t)LD8(a+i)*factor;
    case 7:return (float)(int16_t)LD16(a+i*2)*factor;
    default:return LDF32(a+i*4);
    }
}
void psq_load_quantised(CPU *c,uint32_t a,int fr,int w,int gqr) {
    uint32_t g=c->gqr[gqr],type=(g>>16)&7; int scale=scale6(g>>24);
    float factor=scale_factor(-scale);
    c->f[fr].d=read_value(type,factor,a,0);
    c->ps1[fr]=w?1.0:read_value(type,factor,a,1);
}
static int32_t clamp_value(float v,int32_t lo,int32_t hi) {
    if (isnan(v)) return 0;
    if (v<lo) return lo;
    if (v>hi) return hi;
    return (int32_t)v;
}
static void write_value(uint32_t type,float factor,uint32_t a,int i,double v) {
    if (type<4) {
        STF32(a+i*4,v);
        return;
    }
    float f=(float)v*factor;
    switch(type) {
    case 4:ST8(a+i,(uint8_t)clamp_value(f,0,255));break;
    case 5:ST16(a+i*2,(uint16_t)clamp_value(f,0,65535));break;
    case 6:ST8(a+i,(uint8_t)(int8_t)clamp_value(f,-128,127));break;
    case 7:ST16(a+i*2,(uint16_t)(int16_t)clamp_value(f,-32768,32767));break;
    }
}
void psq_store_quantised(CPU *c,uint32_t a,int fr,int w,int gqr) {
    uint32_t g=c->gqr[gqr],type=g&7;int scale=scale6(g>>8);
    float factor=scale_factor(scale);
    write_value(type,factor,a,0,c->f[fr].d);
    if (!w) write_value(type,factor,a,1,c->ps1[fr]);
}
