#pragma once
#include <math.h>
/* Native axis rotation for J2D/J3D. Preserve the guest fallback on unknown axes. */
static inline int mkdd_rotate_axis(CPU *c) {
    unsigned axis=(c->r[4]&255u)|32u;
    if(axis<'x' || axis>'z' || !mkdd_recomp_mem1 || c->gqr[0] || !matrix34_ram(c->r[3]))return 0;
    float a=(float)c->f[1].d;
    float sn=a?sinf(a):0.f, cs=a?cosf(a):1.f;
    float m[12]={0};
    unsigned u=axis-'x',v=(u+1)%3,w=(u+2)%3;
    m[u*5]=1.f;
    m[v*5]=m[w*5]=cs;
    m[4*v+w]=-sn;
    m[4*w+v]=sn;
    store34(c->r[3],m);
    return 1;
}
