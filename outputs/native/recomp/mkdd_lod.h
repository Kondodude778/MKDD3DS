#pragma once
#include "mkdd_bounds.h"
#include <float.h>
#include <stdint.h>
#include <string.h>

typedef struct { float x,y,z,u,v; uint32_t palette_slot; } MkddDriverVertex;
typedef struct {
    MkddBounds local[10];
    unsigned mask,first,count;
} MkddPacketDetail;

static inline void mkdd_extend(MkddBounds *box,float x,float y,float z,int first) {
    float p[]={x,y,z};
    for(unsigned i=0;i<3;i++) {
        if(first || p[i]<box->lo[i])box->lo[i]=p[i];
        if(first || p[i]>box->hi[i])box->hi[i]=p[i];
    }
}

/* Project a conservative enclosure of the transformed box. Use the nearest
   depth for the footprint. Anything crossing the eye stays at full detail. */
static inline float mkdd_extent_pixels(const MkddBounds *box,const float *m,const float *p) {
    float c[3],r[3];
    for(unsigned i=0;i<3;i++) {
        c[i]=m[4*i+3];r[i]=0;
        for(unsigned j=0;j<3;j++) {
            float k=m[4*i+j]*.5f;
            c[i]+=k*(box->hi[j]+box->lo[j]);
            r[i]+=fabsf(k)*(box->hi[j]-box->lo[j]);
        }
        if(!isfinite(c[i]) || !isfinite(r[i]))return FLT_MAX;
    }
    float w=-c[2],close=w-r[2];
    if(w+r[2]<-1.f)return 0;
    if(!(close>1.f))return FLT_MAX;
    float diameter=0;
    for(unsigned i=0;i<2;i++) {
        float a=p[2*i],b=p[2*i+1];
        if(!isfinite(a) || !isfinite(b) || fabsf(a)<.001f)return FLT_MAX;
        if(fabsf(a*c[i]-b*w)>1.18f*(w+r[2])+fabsf(a)*r[i]+fabsf(b)*r[2])return 0;
        float d=(i?240.f:400.f)*fabsf(a)*(r[i]+fabsf(c[i])*r[2]/w)/close;
        if(d>diameter)diameter=d;
    }
    return diameter;
}

/* A triangle can cross the screen even if every one of its bones is
   individually outside it. Enclose all active bones in view space before
   culling or selecting a reduced mesh. Never reduce a near-plane crossing. */
static inline float mkdd_joint_extent(const MkddPacketDetail *detail,const float rows[10][12],
                                      const float proj[6]) {
    unsigned mask=detail->mask;
    if(!mask || mask>>10)return FLT_MAX;
    if(!(mask&(mask-1))) {
        unsigned k=__builtin_ctz(mask);
        return mkdd_extent_pixels(detail->local+k,rows[k],proj);
    }
    MkddBounds joined={{FLT_MAX,FLT_MAX,FLT_MAX},{-FLT_MAX,-FLT_MAX,-FLT_MAX}};
    for(;mask;mask&=mask-1) {
        unsigned k=__builtin_ctz(mask);
        const MkddBounds *b=detail->local+k;
        for(unsigned i=0;i<3;i++) {
            const float *m=rows[k]+4*i;
            float lo=m[3],hi=m[3];
            for(unsigned j=0;j<3;j++) {
                float l=m[j]*b->lo[j],h=m[j]*b->hi[j];
                lo+=(l<h?l:h);hi+=(l<h?h:l);
            }
            if(!isfinite(lo)||!isfinite(hi))return FLT_MAX;
            if(lo<joined.lo[i])joined.lo[i]=lo;
            if(hi>joined.hi[i])joined.hi[i]=hi;
        }
    }
    static const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    return mkdd_extent_pixels(&joined,identity,proj);
}

/* Collapse only within one rigid matrix slot. Keep authored UVs on either
   side of seams. Build once, never reprocess the mesh during submission. */
static inline unsigned mkdd_cluster(MkddPacketDetail *d,const MkddDriverVertex *src,
        unsigned count,MkddDriverVertex *out,unsigned *grid) {
    d->mask=d->first=d->count=0;
    for(unsigned i=0;i<count;i++){
        unsigned slot=src[i].palette_slot;
        mkdd_extend(&d->local[slot],src[i].x,src[i].y,src[i].z,!(d->mask&(1u<<slot)));
        d->mask|=1u<<slot;
    }
    if(!grid || !out || count<60)return 0;
    for(unsigned k=0;k<10;k++)if(d->mask&(1u<<k))memset(grid+512*k,0,512*sizeof(unsigned));
    unsigned n=0;
    for(unsigned i=0;i<count;i+=3) {
        unsigned rep[3];
        for(unsigned j=0;j<3;j++) {
            const MkddDriverVertex *v=src+i+j;
            unsigned k=v->palette_slot;
            const MkddBounds *bounds=d->local+k;
            float p[]={v->x,v->y,v->z};
            for(unsigned axis=0;axis<3;axis++) {
                float delta=bounds->hi[axis]-bounds->lo[axis];
                float t=delta>0 ? 7.999f*(p[axis]-bounds->lo[axis])/delta:0;
                k=k*8+(t>=0 && t<8?(unsigned)t:0);
            }
            if(!grid[k])grid[k]=i+j+1;
            rep[j]=grid[k]-1;
        }
        if(rep[0]==rep[1] || rep[1]==rep[2] || rep[2]==rep[0])continue;
        for(unsigned j=0;j<3;j++) {
            const MkddDriverVertex *v=&src[rep[j]];
            out[n]=src[i+j];out[n].x=v->x;out[n].y=v->y;out[n].z=v->z;
            ++n;
        }
    }
    return n>=count/4 && n*10<=count*9 ? n:0;
}
