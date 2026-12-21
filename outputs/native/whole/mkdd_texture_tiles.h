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

/* Walk PICA in contiguous 2x2 Morton groups, flipping Y while selecting
 * the corresponding GX block. GX I4/I8 supply both luminance and alpha. */
static inline void dd_pack_tiles(uint8_t *out,const uint8_t *src,unsigned w,unsigned h,unsigned fmt){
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
