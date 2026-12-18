#pragma once
/* Callers validate aligned RAM and unquantized GQR0 before entering. */
static inline void arm_load3(float v[3],uint32_t addr) {
    const uint8_t *p=mkdd_recomp_mem1+(addr&0x3fffffffu);
    for(unsigned i=0;i<3;i++){
        uint32_t u; memcpy(&u,p+4*i,4);u=GCN_BSWAP32(u);memcpy(v+i,&u,4);
    }
}
static inline void arm_store3(uint32_t addr,const float v[3]) {
    uint8_t *p=mkdd_recomp_mem1+(addr&0x3fffffffu);
    for(unsigned i=0;i<3;i++){
        uint32_t u;memcpy(&u,v+i,4);u=GCN_BSWAP32(u);memcpy(p+4*i,&u,4);
    }
}
/* Preserve the different paired-single summation orders for points and directions. */
static inline void arm_transform3(float out[3],const float m[12],const float x[3],int point) {
    for(unsigned i=0;i<3;i++,m+=4){
        float a=m[0]*x[0],b=m[1]*x[1];
        if(point) out[i]=(float)((double)m[2]*x[2]+a)+(b+m[3]);
        else out[i]=(float)((double)m[2]*x[2]+(a+b));
    }
}
