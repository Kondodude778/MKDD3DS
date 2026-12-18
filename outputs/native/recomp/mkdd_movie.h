#pragma once
#include <stdint.h>
/* THP stores each Y, U and V image as GameCube I8 blocks (8x4).
   Sample the 2x2 luma footprint once per chroma pair. */
static inline unsigned mkdd_i8_offset(unsigned x,unsigned y,unsigned width){
    return (y>>2)*width*4+(x>>3)*32+(y&3)*8+(x&7);
}
static inline unsigned mkdd_clip_component(int n){
    return n<0?0:n>255?255:(unsigned)n;
}
static inline uint16_t mkdd_yuv565(unsigned y,int u,int v){
    int c=298*((int)y-16)+128;
    u-=128; v-=128;
    unsigned red=mkdd_clip_component((c+409*v)>>8);
    unsigned green=mkdd_clip_component((c-100*u-208*v)>>8);
    unsigned blue=mkdd_clip_component((c+516*u)>>8);
    return (uint16_t)(((red&248)<<8)|((green&252)<<3)|(blue>>3));
}
static inline uint16_t mkdd_movie_sample(const uint8_t *l,const uint8_t *u,const uint8_t *v,
                                        unsigned x,unsigned y,unsigned width) {
    unsigned uv=mkdd_i8_offset(x,y,width);
    const uint8_t *p=l+mkdd_i8_offset(2*x,2*y,2*width);
    return mkdd_yuv565((p[0]+p[1]+p[8]+p[9]+2)>>2,u[uv],v[uv]);
}
