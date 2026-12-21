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
        palette[2][k]=c0>c1?(2*first+second)/3:(first+second)/2;
        palette[3][k]=c0>c1?(first+2*second)/3:palette[2][k];
    }
    palette[2][3]=255;
    palette[3][3]=c0>c1?255:0;
}

/* Complete GX CMPR tiles only. Each source 4x4 block is a contiguous
 * quadrant of one PICA tile after swapping top and bottom quadrants.
 * Reuse the game's palette rounding, including RGB on transparent texels. */
void mkdd_cmpr_tiles(uint8_t *dst,const uint8_t *src,unsigned width,unsigned height) {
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

static int texture_decode(unsigned fmt,unsigned width,unsigned height,const uint8_t *src,size_t srcsize,uint8_t *out,size_t outsize,const uint8_t *tlut,unsigned tlut_fmt) {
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
                if (!tlut || index>=0x4000) return 0;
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
