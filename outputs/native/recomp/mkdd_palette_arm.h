#pragma once
#include "mkdd_math34_guest.h"
extern int mkdd_palette_commit(const float *,unsigned,unsigned);
/* The PNGP path normally builds a guest stack matrix, invokes GX twice
   and routes through a virtual normal loader. Only fuse the two known
   loaders when the upper 3x3 is exactly the normal matrix. */
static int mkdd_palette_pair(CPU *c) {
    unsigned slot=c->r[4], bone=c->r[5]&65535u, sda=c->r[13];
    if(!mkdd_recomp_mem1 || c->gqr[0] || slot>=10 ||
       (sda-26172u)-0x80000000u>MKDD_GCN_RAM_BYTES-24 ||
       c->r[3]-0x80000000u>MKDD_GCN_RAM_BYTES-4) return 0;
    if(LD32(sda-26152) || LD8(sda-26168) || LD32(sda-26164)==0x2000) return 0;
    unsigned vt=LD32(c->r[3]);
    if(vt-0x80000000u>MKDD_GCN_RAM_BYTES-40) return 0;
    unsigned fn=LD32(vt+36);
    if(fn!=0x8007799cu && fn!=0x80077df8u) return 0;
    unsigned flags=LD32(sda-26172);
    if(flags-0x80000000u>=MKDD_GCN_RAM_BYTES-bone || LD8(flags+bone)!=1) return 0;
    unsigned instance=LD32(0x803b6db0u+64);
    if(instance-0x80000000u>MKDD_GCN_RAM_BYTES-52) return 0;
    unsigned view=LD32(instance+48), model=LD32(0x803b6db0u+260);
    if(model-0x80000000u>MKDD_GCN_RAM_BYTES-48*(bone+1) || !matrix34_ram(view))return 0;
    float a[12],b[12],m[12];
    load34(a,view);load34(b,model+48*bone);
    mkdd_concat34(m,a,b);
    unsigned norm=fn==0x8007799cu?0:slot;
    if(!mkdd_palette_commit(m,slot,norm))return 0;
    c->r[0]=c->lr;c->r[3]=c->r[1]-72;c->r[4]=norm*9;
    c->r[5]=8;c->r[6]=0xcc010000u;c->ctr=c->r[12]=fn;
    c->cr[0]=CMPU(0,0);
    return 1;
}
