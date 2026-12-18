#pragma once
/* Match the paired-single rounding order, including negation after rounding. */
static inline void arm_cross3(float *v,const float *a,const float *b) {
    v[0]=(float)((double)a[1]*b[2]-b[1]*a[2]);
    v[1]=-(float)((double)a[0]*b[2]-b[0]*a[2]);
    v[2]=-(float)((double)a[1]*b[0]-b[1]*a[0]);
}
static inline void arm_accumulate3(uint32_t addr,const float *delta) {
    float sum[3];arm_load3(sum,addr);
    for(unsigned i=0;i<3;i++)sum[i]+=delta[i];
    arm_store3(addr,sum);
}
