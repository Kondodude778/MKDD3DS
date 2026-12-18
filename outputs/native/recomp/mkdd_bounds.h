#pragma once
#include "gcn_native_mesh.h"
#include <math.h>
typedef struct { float lo[3],hi[3]; } MkddBounds;
static inline MkddBounds mkdd_bounds(const MkddNativeVertex *v,unsigned n) {
    MkddBounds b={{v->x,v->y,v->z},{v->x,v->y,v->z}};
    for(unsigned i=1;i<n;i++){
        float p[3]={v[i].x,v[i].y,v[i].z};
        for(unsigned j=0;j<3;j++){
            if(p[j]<b.lo[j]) b.lo[j]=p[j];
            if(p[j]>b.hi[j]) b.hi[j]=p[j];
        }
    }
    return b;
}
/* Side planes of the GX perspective volume. Rotating the LCD swaps
   the axes but preserves the intersection. Leave depth clipping to PICA. */
static inline bool mkdd_outside(const MkddBounds *b,const float *v,const float *p) {
    for(unsigned k=0;k<4;k++){
        unsigned axis=k>>1;
        float sign=k&1 ? 1.f:-1.f;
        float a=sign*p[axis*2], z=-1.f+sign*p[axis*2+1];
        float maxval=a*v[axis*4+3]+z*v[11];
        for(unsigned j=0;j<3;j++){
            float coeff=a*v[axis*4+j]+z*v[8+j];
            maxval+=coeff*(coeff>0 ? b->hi[j]:b->lo[j]);
        }
        if(isfinite(maxval) && maxval < -1.f) return true;
    }
    return false;
}
