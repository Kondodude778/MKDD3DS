#pragma once
/* Direct PAL J3D packet setup. Retain the material load callback, both
   kinds of display lists, draw order, matrix callbacks and guest IRQ polls. */
#define J3D_SYS_PAL (0x803b0000u+28080u)
extern int mkdd_direct_shape(unsigned position,unsigned normal,unsigned color,int use_normal,
                             unsigned pos_mtx,unsigned nrm_mtx);
static inline int mkdd_setup_shape_arrays(CPU *c,uint32_t sh) {
    uint32_t sys=J3D_SYS_PAL;
    unsigned view=LD32(LD32(sh+96))*4;
    uint32_t pos=LD32(LD32(sh+88)+view),nrm=LD32(LD32(sh+92)+view);
    uint32_t gx=LD32(c->r[2]-29688);
    if(gx-0x80000000u>MKDD_GCN_RAM_BYTES-160)return 0;
    if(!mkdd_direct_shape(LD32(sys+268),LD32(sys+272),LD32(sys+276),!LD8(sh+52),pos,nrm))return 0;
    ST32(c->r[13]-26176,(LD32(sh+12)&28)>>2);
    ST32(sys+260,pos);ST32(sys+264,nrm);
    ST32(gx+136,pos&0x3fffffff);ST32(gx+140,nrm&0x3fffffff);
    ST32(gx+152,48);ST32(gx+156,36);
    return 1;
}
static int mkdd_packet_draw(CPU *c) {
    uint32_t pkt=c->r[3],sp=c->r[1],lr=c->lr,sda=c->r[13];
    if(!mkdd_recomp_mem1 || pkt-0x80000000u>MKDD_GCN_RAM_BYTES-60)return 0;
    uint32_t sh=LD32(pkt+40);
    if(!sh || (LD32(pkt+16)&16))return 1;
    uint32_t model=LD32(pkt+56),mtx=LD32(pkt+44);
    if(sh-0x80000000u>MKDD_GCN_RAM_BYTES-104 ||
       model-0x80000000u>MKDD_GCN_RAM_BYTES-140 || mtx-0x80000000u>MKDD_GCN_RAM_BYTES-52)return 0;
    ST32(sp-16,sp);ST32(sp+4,lr);c->r[1]=sp-16;
    c->r[3]=model+136;c->lr=0x800507dc;fn_8004ECFC(c);
    ST32(J3D_SYS_PAL+56,model);ST32(J3D_SYS_PAL+64,pkt);
    unsigned flags=LD32(model+8),shape_flags=LD32(sh+12);
    ST8(sda-26167,(flags&16)!=0);
    ST32(sh+12,(shape_flags&~12u)|(flags&4)|((shape_flags&256)?0:flags&8));
    ST32(sh+96,mtx+48);ST32(sh+84,LD32(mtx+4));ST32(sh+88,LD32(mtx+24));
    ST32(sh+92,LD8(sh+52)?LD32(LD32(mtx+40)+4*LD32(sh+100)):LD32(mtx+32));
    c->r[3]=LD32(model+4);c->lr=0x80050914;fn_80074D34(c);
    uint32_t anim=LD32(pkt+36);
    if(anim) {
        ST32(sda-26152,LD32(LD32(sh+4)+40));
        ST32(sda-26148,anim);
    } else ST32(sda-26152,0);
    c->r[3]=sh;c->ctr=c->r[12]=LD32(LD32(sh)+12);
    c->lr=0x80050958;call_indirect(c,c->ctr);
    c->lr=lr;c->r[1]=sp;
    return 1;
}
static int mkdd_material_draw(CPU *c) {
    const uint32_t pkt=c->r[3],lr=c->lr,sp=c->r[1];
    if(!mkdd_recomp_mem1 || pkt-0x80000000u>MKDD_GCN_RAM_BYTES-52)return 0;
    ST32(sp-16,sp);ST32(sp+4,lr);c->r[1]=sp-16;
    c->r[3]=LD32(pkt+48);c->ctr=c->r[12]=LD32(LD32(c->r[3])+24);
    c->lr=0x800500a0;call_indirect(c,c->ctr);
    uint32_t list=LD32(pkt+32);
    c->r[3]=LD32(list);c->r[4]=LD32(list+8);c->lr=0x800500b0;fn_800C1EFC(c);
    uint32_t shape=LD32(pkt+44);
    c->r[3]=LD32(shape+40);c->lr=0x800500c0;fn_80050ED0(c);
    while(shape) {
        IRQ_CHECK();
        list=LD32(shape+32);
        if(list) {
            c->r[3]=LD32(list);c->r[4]=LD32(list+8);c->lr=0x800500dc;fn_800C1EFC(c);
        }
        c->r[3]=shape;c->lr=0x800500e4;fn_800507A0(c);
        shape=LD32(shape+4);
    }
    ST32(c->r[13]-26224,0);c->lr=lr;c->r[1]=sp;
    return 1;
}
