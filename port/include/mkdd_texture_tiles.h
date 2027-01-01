#pragma once
#include <stdint.h>
#include <stddef.h>

/* Unpaletted GX formats which map exactly to PICA channel widths. Return
 * zero for padded pages and unsupported layouts. No source overread. */
static inline unsigned dd_tile_bytes(unsigned fmt,unsigned w,unsigned h,size_t size){
    if(w<8 || h<8 || w>1024 || h>1024 || (w&(w-1)) || (h&(h-1)))return 0;
    unsigned pixels=w*h;
    switch(fmt){
    case 14:return size==pixels/2 ? 4:0;
    case 0:return size==pixels/2 ? 1:0;
    case 1:return size==pixels ? 2:0;
    case 2:return size==pixels ? 1:0;
    case 3:case 4:return size==pixels*2 ? 2:0;
    case 6:return size==pixels*4 ? 4:0;
    default:return 0;
    }
}

void mkdd_cmpr_tiles(uint8_t *,const uint8_t *,unsigned,unsigned);

#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_FEATURE_SIMD32) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
// One source pair: AR0 AR1 / GB0 GB1. After REV16 the two parallel
// 16-bit lanes are RA / BG. Pack [B,G,R,A], then rotate to [A,B,G,R].
static inline __attribute__((always_inline)) void ddPair148(uint32_t *out,const uint8_t *a){
 uint32_t ar,gb,p0,p1;__builtin_memcpy(&ar,a,4);__builtin_memcpy(&gb,a+32,4);
 __asm__("rev16 %0,%0\n\trev16 %1,%1\n\tpkhbt %2,%1,%0,lsl #16\n\tpkhtb %3,%0,%1,asr #16"
   : "+&r"(ar),"+&r"(gb),"=&r"(p0),"=r"(p1));
 out[0]=(p0<<8)|(p0>>24);out[1]=(p1<<8)|(p1>>24);
}
static inline __attribute__((always_inline)) void ddQuad148(uint32_t *d,const uint8_t *b){
 ddPair148(d+0,b+24);ddPair148(d+2,b+16);ddPair148(d+4,b+28);ddPair148(d+6,b+20);
 ddPair148(d+8,b+8);ddPair148(d+10,b+0);ddPair148(d+12,b+12);ddPair148(d+14,b+4);
}
static __attribute__((noinline)) void ddGXRGBA148(uint32_t *__restrict out,const uint8_t *__restrict src,unsigned w,unsigned h){
 for(unsigned y=h;y;y-=8){
  const uint8_t *top=src+(y-8u)*w*4u,*low=top+w*16u;
  for(unsigned x=0;x<w;x+=8,out+=64,low+=128,top+=128){
    ddQuad148(out,low);ddQuad148(out+16,low+64);ddQuad148(out+32,top);ddQuad148(out+48,top+64);
  }
 }
}
#endif
/* Walk PICA in contiguous 2x2 Morton groups, flipping Y while selecting
 * the corresponding GX block. GX I4/I8 supply both luminance and alpha. */
static inline void dd_pack_tiles(uint8_t *out,const uint8_t *src,unsigned w,unsigned h,unsigned fmt){
#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_FEATURE_SIMD32) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(fmt==6&&w>=8&&h>=8&&w<=1024&&h<=1024&&!(w&(w-1))&&!(h&(h-1))){
        uintptr_t d=(uintptr_t)out,b=(uintptr_t)src;size_t bytes=(size_t)w*h*4;
        if(b&&d&&!((b|d)&3u)&&b<=UINTPTR_MAX-bytes&&d<=UINTPTR_MAX-bytes&&(b+bytes<=d||d+bytes<=b)){
            ddGXRGBA148((uint32_t*)__builtin_assume_aligned(out,4),__builtin_assume_aligned(src,4),w,h);return;
        }
    }
#endif
    if(fmt==14){mkdd_cmpr_tiles(out,src,w,h);return;}
    const unsigned block=fmt==6?64:32;
    const unsigned cols=fmt<3?w/8:w/4;
    for(unsigned ty=h;ty;ty-=8)for(unsigned tx=0;tx<w;tx+=8){
        for(unsigned i=0;i<16;i++){
            unsigned x=tx+2*(i&1)+(i&4);
            unsigned y=ty-1-(i&2)-((i&8)>>1);
            unsigned bx=fmt<3?x/8:x/4,by=fmt==0?y/8:y/4;
            const uint8_t *b=src+block*(by*cols+bx);
            if(fmt==0){
                b+=4*(y&7)+(x&7)/2;
                for(int k=0;k<2;k++,out+=2){
                    unsigned pair=b[-4*k];
                    out[0]=(pair>>4)*17;out[1]=(pair&15)*17;
                }
            }else if(fmt<3){
                b+=8*(y&3)+(x&7);
                for(int k=0;k<2;k++){
                    const uint8_t *a=b-8*k;
                    if(fmt==1){
                        out[0]=out[1]=a[0];out[2]=out[3]=a[1];out+=4;
                    }else{
                        out[0]=(a[0]<<4)|(a[0]>>4);
                        out[1]=(a[1]<<4)|(a[1]>>4);out+=2;
                    }
                }
            }else{
                b+=8*(y&3)+2*(x&3);
                for(int k=0;k<2;k++){
                    const uint8_t *a=b-8*k;
                    if(fmt==6){
                        for(unsigned j=0;j<4;j+=2,out+=4){
                            out[0]=a[j];out[1]=a[33+j];out[2]=a[32+j];out[3]=a[1+j];
                        }
                    }else if(fmt==4){
                        out[0]=a[1];out[1]=a[0];out[2]=a[3];out[3]=a[2];out+=4;
                    }else{
                        out[0]=a[0];out[1]=a[1];out[2]=a[2];out[3]=a[3];out+=4;
                    }
                }
            }
        }
    }
}
