#pragma once
#include <math.h>
/* J2DPane::makeMatrix. Fuse Ry * Rz * Rx * S * T(-anchor) and
   the final screen translation without any guest matrix temporaries. */
static inline int mkdd_pane_matrix(CPU *c) {
    uint32_t p=c->r[3];
    if(!mkdd_recomp_mem1 || c->gqr[0] || p-0x80000000u>MKDD_GCN_RAM_BYTES-212 || (p&3))return 0;
    float ax=(float)(LDF32(p+196)-c->f[3].d);
    float ay=(float)(LDF32(p+200)-c->f[4].d);
    float tx=(float)(c->f[1].d+ax),ty=(float)(c->f[2].d+ay);
    float sx=LDF32(p+204),sy=LDF32(p+208);
    float x=LDF32(p+184),y=LDF32(p+188),z=-LDF32(p+192);
    float m[12]={sx,0,0,tx-sx*ax,0,sy,0,ty-sy*ay,0,0,1,0};
    if(x!=0 || y!=0 || z!=0) {
        float d=LDF32(c->r[2]-31820);
        float cx=x?cosf(x*d):1,cy=y?cosf(y*d):1,cz=z?cosf(z*d):1;
        float ix=x?sinf(x*d):0,iy=y?sinf(y*d):0,iz=z?sinf(z*d):0;
        const float rot[9]={cy*cz,iy*ix-cy*iz*cx,iy*cx+cy*iz*ix,
                            iz,cz*cx,-cz*ix,
                            -iy*cz,cy*ix+iy*iz*cx,cy*cx-iy*iz*ix};
        for(unsigned i=0;i<3;i++) {
            m[4*i]=rot[3*i]*sx;
            m[4*i+1]=rot[3*i+1]*sy;
            m[4*i+2]=rot[3*i+2];
            m[4*i+3]=(i==0?tx:i==1?ty:0.f)-(m[4*i]*ax+m[4*i+1]*ay);
        }
    }
    store34(p+80,m);
    return 1;
}
