#pragma once
#include "recomp.h"

/* PAL J3D transform tracks use independent lengths for each of the nine
   channels. Keep value bits intact, including the signed rotation values. */
static inline const uint8_t *j3d_span(uint32_t a,unsigned n) {
    unsigned off=a-0x80000000u;
    if(!mkdd_recomp_mem1 || n>MKDD_GCN_RAM_BYTES || off>MKDD_GCN_RAM_BYTES-n)return NULL;
    return mkdd_recomp_mem1+off;
}
static inline unsigned j3d_u16(const uint8_t *p) {
    uint16_t v; memcpy(&v,p,2); return GCN_BSWAP16(v);
}
static inline unsigned j3d_u32(const uint8_t *p) {
    uint32_t v; memcpy(&v,p,4); return GCN_BSWAP32(v);
}
static inline int j3d_full_transform(CPU *c) {
    const uint8_t *obj=j3d_span(c->r[3],36);
    uint32_t dst=c->r[5];
    if(!obj || !j3d_span(dst,32))return 0;
    unsigned idx=(c->r[4]*3)&65535u;
    const uint8_t *table=j3d_span(j3d_u32(obj+32)+idx*12,36);
    if(!table)return 0;
    float time=(float)LDF32(c->r[3]+8);
    int early=time<(float)LDF32(c->r[2]-31244u);
    unsigned frame=early?0u:(unsigned)FCTIWZ((double)(float)(time+(float)LDF32(c->r[2]-31224u)));
    unsigned bases[]={j3d_u32(obj+12),j3d_u32(obj+16),j3d_u32(obj+20)};
    uint8_t out[32];
    for(unsigned axis=0;axis<3;axis++){
        for(unsigned track=0;track<3;track++){
            const uint8_t *entry=table+12*axis+4*track;
            unsigned len=j3d_u16(entry);
            if(!len && !early)return 0;
            unsigned sample=j3d_u16(entry+2)+(early || frame<len?frame:len-1);
            unsigned bytes=track==1?2:4;
            unsigned offset=(track==0?0:track==1?12:20)+axis*bytes;
            const uint8_t *src=j3d_span(bases[track]+sample*bytes,bytes);
            if(!src)return 0;
            if(bytes==2)memcpy(out+offset,src,2);else memcpy(out+offset,src,4);
        }
    }
    uint8_t *p=mkdd_recomp_mem1+(dst-0x80000000u);
    memcpy(p,out,18);memcpy(p+20,out+20,12);
    return 1;
}

/* J3DMtxProjConcat multiplies a 3x4 by a 4x4. Round after each paired
   multiply-add, matching the existing single-precision instruction path. */
static inline int j3d_projection_concat(CPU *c) {
    if(c->gqr[0] || !j3d_span(c->r[3],48) || !j3d_span(c->r[4],64) ||
       !j3d_span(c->r[5],48))return 0;
    float a[12],b[16],out[12];
    for(unsigned i=0;i<12;i++)a[i]=(float)LDF32(c->r[3]+i*4);
    for(unsigned i=0;i<16;i++)b[i]=(float)LDF32(c->r[4]+i*4);
    for(unsigned i=0;i<12;i+=4){
        for(unsigned j=0;j<4;j++){
            float x=a[i]*b[j];
            x=(float)((double)a[i+1]*b[4+j]+x);
            x=(float)((double)a[i+2]*b[8+j]+x);
            out[i+j]=(float)((double)a[i+3]*b[12+j]+x);
        }
    }
    for(unsigned i=0;i<12;i++)STF32(c->r[5]+4*i,out[i]);
    return 1;
}
