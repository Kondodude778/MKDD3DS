#include "gcn_gx_texture.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
volatile uint32_t g_mkdd_tex_cache_hits,g_mkdd_tex_cache_misses,g_mkdd_tex_source_changes;
volatile uint32_t g_mkdd_tex_misses_by_format[16];
/* CMPR miss causes: shared scratch, metadata/eviction, changed source. */
volatile uint32_t g_mkdd_cmpr_miss_cause[3];
#ifdef __3DS__
#include <3ds.h>
#include "gcn_boot_log.h"

static void log_texture_failure(const char *message) {
    static unsigned reported;
    if (__atomic_fetch_add(&reported,1,__ATOMIC_RELAXED)<8) mkdd_boot_log(message);
}

#endif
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
int mkdd_gx_texture_decode(unsigned fmt,unsigned width,unsigned height,const uint8_t *src,size_t srcsize,uint8_t *out,size_t outsize) {
    return texture_decode(fmt,width,height,src,srcsize,out,outsize,NULL,0);
}
static uint8_t *decode_reuse(const MkddGxFifo *f,unsigned map,unsigned *width,unsigned *height,
                             uint8_t **scratch,size_t *capacity,MkddGxDecodeCache *cache,int reduced) {
    if (!f || !f->memory || !width || !height || map>=8) return NULL;
    unsigned base=map<4?0x80+map:0xa0+map-4;
    uint32_t img=f->bp[base+8],address=(f->bp[base+0x14]&0x1fffff)<<5;
    unsigned w=(img&1023)+1,h=((img>>10)&1023)+1,fmt=(img>>20)&15;
    size_t size=mkdd_gx_texture_size(fmt,w,h);
    if (!size || (size_t)w>SIZE_MAX/(size_t)h/4) return NULL;
    const uint8_t *source=mkdd_gcn_memory_resolve(f->memory,address,size);
    if (!source) return NULL;
    if (reduced && (fmt!=1 || (w&7u) || (h&3u))) return NULL;
    unsigned out_w=reduced?w/2u:w,out_h=reduced?h/2u:h;
    uint32_t key=img|(reduced?0x80000000u:0);
    size_t bytes=(size_t)out_w*out_h*4;
    const uint8_t *tlut=NULL;
    unsigned tlut_fmt=0;
    size_t palette_size=0;
    if (fmt>=8 && fmt<=10) {
        unsigned reg=map<4?0x98+map:0xb8+map-4;
        uint32_t binding=f->bp[reg];
        size_t palette_offset=(size_t)(binding&0x3ffu)*512u;
        palette_size=fmt==8?32:fmt==9?512:0x8000;
        tlut_fmt=(binding>>10)&3u;
        if (palette_offset>sizeof(f->tlut)-palette_size || tlut_fmt>2) return NULL;
        tlut=f->tlut+palette_offset;
    }
    uint8_t *cached_source=NULL;
    if (cache && palette_size<=sizeof(cache->palette)) {
        if (size<=sizeof(cache->bytes)) cached_source=cache->bytes;
        else if (size<=512u*1024u) {
            if (size>cache->large_capacity) {
                uint8_t *grown=realloc(cache->large_bytes,size);
                if (grown) {
                    cache->large_bytes=grown;
                    cache->large_capacity=size;
                }
            }
            if (size<=cache->large_capacity) cached_source=cache->large_bytes;
        }
    }
    int same_metadata=cached_source && cache->size==size && cache->image==key &&
        *capacity>=bytes && (!palette_size || (cache->palette_format==tlut_fmt &&
        !memcmp(cache->palette,tlut,palette_size)));
    int same_source=same_metadata && !memcmp(cached_source,source,size);
    if (same_source) {
        __atomic_add_fetch(&g_mkdd_tex_cache_hits,1,__ATOMIC_RELAXED);
        *width=out_w;
        *height=out_h;
        return *scratch;
    }
    __atomic_add_fetch(&g_mkdd_tex_cache_misses,1,__ATOMIC_RELAXED);
    __atomic_add_fetch(&g_mkdd_tex_misses_by_format[fmt],1,__ATOMIC_RELAXED);
    if (fmt==14) {
        unsigned cause=!cache || (size_t)w*h>65536u ? 0u : same_metadata ? 2u : 1u;
        __atomic_add_fetch(&g_mkdd_cmpr_miss_cause[cause],1,__ATOMIC_RELAXED);
    }
    if (same_metadata) __atomic_add_fetch(&g_mkdd_tex_source_changes,1,__ATOMIC_RELAXED);
    if (cache) {
        cache->size=0;
        static uint64_t next_revision;
        cache->revision=__atomic_add_fetch(&next_revision,1,__ATOMIC_RELAXED);
    }
    if (bytes>*capacity) {
        uint8_t *grown=realloc(*scratch,bytes);
        if (!grown) {
#ifdef __3DS__
            log_texture_failure("GX texture decode buffer allocation failed");
#endif
            return NULL;
        }
        *scratch=grown;
        *capacity=bytes;
    }
    uint8_t *rgba=*scratch;
    if (reduced) {
        const uint8_t *tile=source;
        for (unsigned by=0;by<h/4u;by++) for (unsigned bx=0;bx<w/8u;bx++,tile+=32) {
            for (unsigned y=0;y<2;y++) for (unsigned x=0;x<4;x++) {
                uint32_t pixel=tile[y*16u+x*2u]*UINT32_C(0x01010101);
                memcpy(rgba+4u*((by*2u+y)*out_w+bx*4u+x),&pixel,4);
            }
        }
    } else if (!texture_decode(fmt,w,h,source,size,rgba,bytes,tlut,tlut_fmt)) return NULL;
    if (cached_source) {
        memcpy(cached_source,source,size);
        if (palette_size) memcpy(cache->palette,tlut,palette_size);
        cache->palette_format=tlut_fmt;
        cache->image=key;
        cache->size=size;
    }
    *width=out_w;*height=out_h;return rgba;
}
uint8_t *mkdd_gx_texture_decode_reuse(const MkddGxFifo *f,unsigned map,unsigned *w,unsigned *h,
                                    uint8_t **scratch,size_t *capacity,MkddGxDecodeCache *cache) {
    return decode_reuse(f,map,w,h,scratch,capacity,cache,0);
}
uint8_t *mkdd_gx_texture_decode_reduced_i8(const MkddGxFifo *f,unsigned map,unsigned *w,unsigned *h,
                                          uint8_t **scratch,size_t *capacity,MkddGxDecodeCache *cache) {
    return decode_reuse(f,map,w,h,scratch,capacity,cache,1);
}
uint8_t *mkdd_gx_texture_from_state(const MkddGxFifo *f,unsigned map,unsigned *width,unsigned *height) {
    uint8_t *scratch=NULL;
    size_t capacity=0;
    uint8_t *decoded=mkdd_gx_texture_decode_reuse(f,map,width,height,&scratch,&capacity,NULL);
    if (!decoded) free(scratch);
    return decoded;
}
void mkdd_gx_texture_sampler_from_state(const MkddGxFifo *f,unsigned map,
                                        unsigned *wrap_s,unsigned *wrap_t,
                                        unsigned *mag_filter,unsigned *min_filter) {
    if (!f || map>=8) return;
    unsigned base=map<4?0x80+map:0xa0+map-4;
    uint32_t mode=f->bp[base];
    if (wrap_s) *wrap_s=mode&3u;
    if (wrap_t) *wrap_t=(mode>>2)&3u;
    if (mag_filter) *mag_filter=(mode>>4)&1u;
    if (min_filter) *min_filter=(mode>>7)&1u;
}
