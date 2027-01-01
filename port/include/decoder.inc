static int info(unsigned fmt,unsigned *w,unsigned *h,unsigned *bytes) {
    switch(fmt) {
    case 0:case 8:case 14:*w=8;*h=8;*bytes=32;return 1;
    case 1:case 2:case 9:*w=8;*h=4;*bytes=32;return 1;
    case 3:case 4:case 5:*w=4;*h=4;*bytes=32;return 1;
    case 10:*w=4;*h=4;*bytes=32;return 1;
    case 6:*w=4;*h=4;*bytes=64;return 1;
    default:return 0;
    }
}
size_t mkdd_gx_texture_size(unsigned fmt,unsigned width,unsigned height) {
    unsigned bw,bh,bytes;if (!width || !height || !info(fmt,&bw,&bh,&bytes)) return 0;
    size_t x=((size_t)width+bw-1)/bw,y=((size_t)height+bh-1)/bh;
    if (x>SIZE_MAX/y || x*y>SIZE_MAX/bytes) return 0;
    return x*y*bytes;
}
static void decode_rgb5a3(unsigned v,unsigned *r,unsigned *g,unsigned *b,unsigned *a) {
    if (v&0x8000) { *r=(v>>10)&31;*g=(v>>5)&31;*b=v&31;*r=(*r<<3)|(*r>>2);*g=(*g<<3)|(*g>>2);*b=(*b<<3)|(*b>>2);*a=255; }
    else { *a=(v>>12)&7;*a=(*a<<5)|(*a<<2)|(*a>>1);*r=((v>>8)&15)*17;*g=((v>>4)&15)*17;*b=(v&15)*17; }
}
static void decode_palette_color(const uint8_t *p,unsigned fmt,unsigned *r,unsigned *g,unsigned *b,unsigned *a) {
    unsigned v=(unsigned)p[0]<<8|p[1];
    if (fmt==0) { *a=v>>8;*r=*g=*b=v&255; }
    else if (fmt==1) { *r=(v>>11)&31;*g=(v>>5)&63;*b=v&31;*r=(*r<<3)|(*r>>2);*g=(*g<<2)|(*g>>4);*b=(*b<<3)|(*b>>2);*a=255; }
    else decode_rgb5a3(v,r,g,b,a);
}
static void cmpr_palette(const uint8_t *block,uint8_t palette[4][4]) {
    unsigned c0=(unsigned)block[0]<<8|block[1];
    unsigned c1=(unsigned)block[2]<<8|block[3];
    unsigned r,g,b,a;
    decode_palette_color(block,1,&r,&g,&b,&a);
    palette[0][0]=r;palette[0][1]=g;palette[0][2]=b;palette[0][3]=255;
    decode_palette_color(block+2,1,&r,&g,&b,&a);
    palette[1][0]=r;palette[1][1]=g;palette[1][2]=b;palette[1][3]=255;
    for (unsigned k=0;k<3;k++) {
        unsigned first=palette[0][k],second=palette[1][k];
        /* GX CMPR opaque selectors are 5:3 and 3:5, not PC DXT thirds. */
        palette[2][k]=c0>c1?((5*first+3*second)>>3):(first+second)/2;
        palette[3][k]=c0>c1?((3*first+5*second)>>3):palette[2][k];
    }
    palette[2][3]=255;
    palette[3][3]=c0>c1?255:0;
}

/* Complete GX CMPR tiles only. Each source 4x4 block is a contiguous
 * quadrant of one PICA tile after swapping top and bottom quadrants.
 * Reuse the game's palette rounding, including RGB on transparent texels. */
void mkdd_cmpr_tiles(uint8_t *dst,const uint8_t *src,unsigned width,unsigned height) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // The GPU page pool is word aligned. Keep the unaligned/general decoder untouched.
    if(!((uintptr_t)dst & 3)){
        uint32_t *base=(uint32_t *)__builtin_assume_aligned(dst,4);
        for(unsigned top=height;top;top-=8) {
            uint32_t *tile=base+(top-8)*width;
            for(unsigned x=0;x<width;x+=8,tile+=64)for(unsigned b=0;b<4;b++,src+=8) {
                unsigned e0=(unsigned)src[0]<<8|src[1],e1=(unsigned)src[2]<<8|src[3];
                // Keep red and blue in independent 16-bit lanes: 8*255 fits.
                uint32_t rb0=((e0&0xf800u)<<8)|((e0&31u)<<3),rb1=((e1&0xf800u)<<8)|((e1&31u)<<3);
                rb0|=(rb0>>5)&0x00070007u; rb1|=(rb1>>5)&0x00070007u;
                unsigned g0=(e0>>3)&252u,g1=(e1>>3)&252u; g0|=g0>>6;g1|=g1>>6;
                uint32_t pal[4]={(rb0<<8)|(g0<<16)|255u,(rb1<<8)|(g1<<16)|255u};
                if(e0>e1){
                    uint32_t srb=3*(rb0+rb1);unsigned sg=3*(g0+g1);
                    pal[2]=((((srb+2*rb0)>>3)&0xff00ffu)<<8)|(((sg+2*g0)>>3)<<16)|255u;
                    pal[3]=((((srb+2*rb1)>>3)&0xff00ffu)<<8)|(((sg+2*g1)>>3)<<16)|255u;
                }else{
                    pal[3]=((((rb0+rb1)>>1)&0xff00ffu)<<8)|(((g0+g1)>>1)<<16);pal[2]=pal[3]|255u;
                }
                uint32_t *q=tile+16*(b^2);
#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_ARCH_6K__)
                // A GX selector row maps to words 0,1,4,5. Keep palette
                // addressing in one register and the four Y offsets constant.
                unsigned bits122,a122,b122;
#define DD_CMPR_ROW122(srcOff,d0,d1,d2,d3) \
                "ldrb %0, [%3, #" #srcOff "]\n" \
                "and %1, %0, #192\n" "and %2, %0, #48\n" \
                "ldr %1, [%4, %1, lsr #4]\n" "ldr %2, [%4, %2, lsr #2]\n" \
                "str %1, [%5, #" #d0 "]\n" "str %2, [%5, #" #d1 "]\n" \
                "and %1, %0, #12\n" "and %2, %0, #3\n" \
                "ldr %1, [%4, %1]\n" "ldr %2, [%4, %2, lsl #2]\n" \
                "str %1, [%5, #" #d2 "]\n" "str %2, [%5, #" #d3 "]\n"
                for(unsigned pair122=0;pair122<2;pair122++)__asm__ volatile(
                    DD_CMPR_ROW122(3,0,4,16,20)
                    DD_CMPR_ROW122(2,8,12,24,28)
                    : "=&r"(bits122),"=&r"(a122),"=&r"(b122)
                    : "r"(src+4-2*pair122),"r"(pal),"r"(q+8*pair122) : "memory");
#undef DD_CMPR_ROW122
#else
                for(unsigned j=0;j<4;j++){
                    unsigned z=src[7-j];uint32_t *row=q+2*(j&1)+8*(j>>1);
                    // memcpy against byte storage retains effective-type freedom.
                    __builtin_memcpy(row+0,pal+(z>>6),4);__builtin_memcpy(row+1,pal+((z>>4)&3),4);
                    __builtin_memcpy(row+4,pal+((z>>2)&3),4);__builtin_memcpy(row+5,pal+(z&3),4);
                }
#endif
            }
        }
        return;
    }
#endif
    for(unsigned top=height;top;top-=8) {
        uint8_t *tile=dst+4u*(top-8)*width;
        for(unsigned x=0;x<width;x+=8,tile+=256) {
            for(unsigned b=0;b<4;b++,src+=8) {
                uint8_t rgba[4][4];
                uint32_t abgr[4];
                cmpr_palette(src,rgba);
                for(unsigned i=0;i<4;i++){
                    uint32_t word;
                    memcpy(&word,rgba[i],4);
                    abgr[i]=__builtin_bswap32(word);
                }
                uint8_t *q=tile+64*(b^2);
                for(unsigned y=0;y<4;y++){
                    unsigned bits=src[7-y];
                    uint8_t *row=q+(y&1)*8+(y>>1)*32;
                    memcpy(row,abgr+(bits>>6),4);
                    memcpy(row+4,abgr+((bits>>4)&3),4);
                    memcpy(row+16,abgr+((bits>>2)&3),4);
                    memcpy(row+20,abgr+(bits&3),4);
                }
            }
        }
    }
}

static int texture_decode(unsigned fmt,unsigned width,unsigned height,const uint8_t *src,size_t srcsize,uint8_t *out,size_t outsize,const uint8_t *tlut,unsigned tlut_fmt,unsigned paletteCount) {
    unsigned bw,bh,bytes;size_t needed=mkdd_gx_texture_size(fmt,width,height);
    if (!needed || !src || !out || srcsize<needed || !info(fmt,&bw,&bh,&bytes) || (size_t)width>SIZE_MAX/(size_t)height/4 || outsize<(size_t)width*height*4) return 0;
    size_t bxcount=((size_t)width+bw-1)/bw,bycount=((size_t)height+bh-1)/bh;
    if (fmt==1 && !(width&7u) && !(height&3u)) {
        /* I8 uses the intensity for all four channels in this backend.
           Complete 8x4 tiles need neither a format branch nor edge checks. */
        size_t row_bytes=(size_t)width*4u;
        for (size_t by=0;by<bycount;by++) for (size_t bx=0;bx<bxcount;bx++,src+=32) {
            uint8_t *row=out+by*4u*row_bytes+bx*32u;
            for (unsigned y=0;y<4;y++,row+=row_bytes) {
                for (unsigned x=0;x<8;x++) {
                    uint32_t rgba=src[y*8u+x]*UINT32_C(0x01010101);
                    memcpy(row+x*4u,&rgba,4);
                }
            }
        }
        return 1;
    }
    if (fmt==2 && !(width&7u) && !(height&3u)) {
        uint32_t palette[256];
        for (unsigned i=0;i<256;i++) {
            uint32_t intensity=(i&15u)*17u;
            uint32_t alpha=(i>>4)*17u;
            uint8_t color[4]={intensity,intensity,intensity,alpha};
            memcpy(&palette[i],color,4);
        }
        size_t row_bytes=(size_t)width*4u;
        for (size_t by=0;by<bycount;by++) for (size_t bx=0;bx<bxcount;bx++,src+=32) {
            uint8_t *row=out+by*4u*row_bytes+bx*32u;
            for (unsigned y=0;y<4;y++,row+=row_bytes) {
                for (unsigned x=0;x<8;x++)
                    memcpy(row+4u*x,&palette[src[y*8u+x]],4);
            }
        }
        return 1;
    }
    if (fmt==14 && !(width&7u) && !(height&7u)) {
        for (size_t by=0;by<bycount;by++) for (size_t bx=0;bx<bxcount;bx++,src+=32) {
            uint8_t *tile=out+4u*(by*8u*width+bx*8u);
            for (unsigned block=0;block<4;block++) {
                const uint8_t *compressed=src+block*8u;
                uint8_t palette[4][4];
                cmpr_palette(compressed,palette);
                uint8_t *row=tile+16u*((block/2u)*width+(block&1u));
                for (unsigned y=0;y<4;y++,row+=4u*width) {
                    unsigned indices=compressed[4+y];
                    memcpy(row,palette[indices>>6],4);
                    memcpy(row+4,palette[(indices>>4)&3u],4);
                    memcpy(row+8,palette[(indices>>2)&3u],4);
                    memcpy(row+12,palette[indices&3u],4);
                }
            }
        }
        return 1;
    }
    for (size_t by=0;by<bycount;by++) for (size_t bx=0;bx<bxcount;bx++,src+=bytes) {
        uint8_t cmpr[4][4][4];
        if (fmt==14) {
            for (unsigned block=0;block<4;block++)
                cmpr_palette(src+8*block,cmpr[block]);
        }
        for (unsigned y=0;y<bh;y++) for (unsigned x=0;x<bw;x++) {
            size_t px=bx*bw+x,py=by*bh+y;if (px>=width || py>=height) continue;
            unsigned i=y*bw+x,r=0,g=0,b=0,a=255,v;
            if (fmt==14) {
                unsigned block=(y/4)*2+x/4;
                unsigned index=(src[8*block+4+(y&3)]>>(6-2*(x&3)))&3;
                memcpy(out+4*(py*(size_t)width+px),cmpr[block][index],4);
                continue;
            }
            else if (fmt==8 || fmt==9 || fmt==10) {
                unsigned index;
                if (fmt==8) index=(src[i/2]>>(i%2?0:4))&15;
                else if (fmt==9) index=src[i];
                else index=((unsigned)src[2*i]<<8|src[2*i+1])&0x3fff;
                if (!tlut || index>=paletteCount) return 0;
                decode_palette_color(tlut+index*2,tlut_fmt,&r,&g,&b,&a);
            }
            else if (fmt==0) { v=(src[i/2]>>(i%2?0:4))&15;r=g=b=a=v*17; }
            else if (fmt==1) r=g=b=a=src[i];
            else if (fmt==2) { v=src[i];r=g=b=(v&15)*17;a=(v>>4)*17; }
            else if (fmt==3) { a=src[2*i];r=g=b=src[2*i+1]; }
            else if (fmt==6) { a=src[2*i];r=src[2*i+1];g=src[32+2*i];b=src[33+2*i]; }
            else {
                v=(unsigned)src[2*i]<<8|src[2*i+1];
                if (fmt==4) { r=(v>>11)&31;g=(v>>5)&63;b=v&31;r=(r<<3)|(r>>2);g=(g<<2)|(g>>4);b=(b<<3)|(b>>2); }
                else decode_rgb5a3(v,&r,&g,&b,&a);
            }
            uint8_t *p=out+4*(py*(size_t)width+px);p[0]=r;p[1]=g;p[2]=b;p[3]=a;
        }
    }
    return 1;
}
