#pragma once
/* PAL J3D's private loaders bypass GXLoadPosMtxImm. The bridge drains
 * prior commands before accepting these. A rejected call must fall through. */
extern int mkdd_direct_xf(const uint8_t *,unsigned,unsigned,unsigned);
extern int mkdd_direct_array(unsigned,uint32_t,unsigned);
extern int mkdd_submit_list(uint32_t,uint32_t);
static inline int mkdd_shape_xf(CPU *c,unsigned cols,unsigned stride) {
    unsigned off=c->r[3]-0x80000000u, id=c->r[4];
    if(!mkdd_recomp_mem1 || off>MKDD_GCN_RAM_BYTES-48 || id>=64)return 0;
    unsigned row=cols==3?1024+id*3:id*4;
    const uint8_t *src=mkdd_recomp_mem1+off;
    uint8_t padded[48]={0};
    if(stride!=4){
        for(unsigned j=0;j<3;j++) memcpy(padded+16*j,src+12*j,12);
        src=padded;
    }
    if(!mkdd_direct_xf(src,row,cols,3))return 0;
    c->r[0]=LD32(c->r[3]+8*stride+4*(cols-1));
    if(cols==3)c->r[4]=id*3;
    c->r[5]=cols*3-1;
    c->r[6]=0xCC010000u;
    return 1;
}
static inline int mkdd_shape_array(CPU *c) {
    unsigned attr=c->r[3]==25?10:c->r[3],i=attr-9;
    uint32_t addr=c->r[4]&0x3fffffff, stride=c->r[5]&255;
    if(i>=16 || !mkdd_direct_array(i,addr,stride))return 0;
    c->r[6]=i;c->r[4]=stride;c->r[3]=0xCC010000u;
    c->r[0]=i-12;c->xer_ca=i>=12;
    if(i>=12) {
        c->cr[0]=CMPS((int32_t)c->r[0],4);
        c->r[0]*=4;
        c->r[3]=LD32(c->r[2]-29688)+c->r[0];
        ST32(c->r[3]+136,addr);
        ST32(c->r[3]+152,stride);
    } else {SET_CR0(c->r[0]);}
    return 1;
}
static inline int mkdd_clean_list(CPU *c) {
    uint32_t gx=LD32(c->r[2]-29688);
    if(gx-0x80000000u>MKDD_GCN_RAM_BYTES-1456 || LD32(gx+1452) || !LD32(gx))return 0;
    uint32_t packet=c->r[3];
    if(packet-0x80000000u>MKDD_GCN_RAM_BYTES-12)return 0;
    return mkdd_submit_list(LD32(packet+8),LD32(packet+4));
}
