// PICA render target to the PAL GX layouts consumed by ZCaptureMgr,
// ShimmerScreen, BlurScreen, GhostScreen, ShadowScreen and JUTTexture.
#include "copy_format.h"
#include <stdint.h>
#include <limits.h>

enum { I8=1, IA8=3, RGB565=4, RGBA8=6, Z8=17, Z16=19, Z24X8=22, A8=39 };
static unsigned spread(unsigned v){
    return (v&1u)|((v&2u)<<1)|((v&4u)<<2);
}
// Quarter turn with inverted PICA scanline order. Sample pixel centers.
static unsigned column(unsigned x,unsigned width){
    unsigned v=((2*x+1)*200)/width;
    return (v>>3)*1920+2*spread(v);
}
static unsigned row(unsigned y,unsigned height){
    unsigned u=239-((2*y+1)*120)/height;
    return (u>>3)*64+spread(u);
}
unsigned ddCopyOffset(unsigned x,unsigned y,unsigned fbWidth,unsigned fbHeight){
    if(fbWidth>65535||fbHeight>65535||x>=fbWidth||y>=fbHeight)return UINT_MAX;
    return row(y,fbHeight)+column(x,fbWidth);
}
static unsigned edge(unsigned x,unsigned width){return x<width?x:width-1;}
static uint32_t load(const uint8_t *p,unsigned index){
    uint32_t v;
    __builtin_memcpy(&v,p+4*index,sizeof v);
    return v;
}
static unsigned pairSum(unsigned a,unsigned b,unsigned c,unsigned d){
    const unsigned mask=0x00ff00ffu;
    return ((((a&mask)+(b&mask)+(c&mask)+(d&mask)+0x20002u)>>2)&mask);
}
static uint32_t box(unsigned a,unsigned b,unsigned c,unsigned d){
    return pairSum(a,b,c,d)|(pairSum(a>>8,b>>8,c>>8,d>>8)<<8);
}
static unsigned intensity(unsigned r,unsigned g,unsigned b){
    return 16+((66*r+129*g+25*b+128)>>8);
}
static void store(uint8_t *tile,unsigned i,unsigned fmt,unsigned v){
    unsigned r=v>>24,g=v>>16&255,b=v>>8&255,a=v&255;
    switch(fmt){
    case A8:tile[i]=a;break;
    case I8:tile[i]=intensity(r,g,b);break;
    case IA8:tile[2*i]=a;tile[2*i+1]=intensity(r,g,b);break;
    case RGB565:
        tile[2*i]=(r&248)|(g>>5);
        tile[2*i+1]=((g&28)<<3)|(b>>3);
        break;
    case RGBA8:
        tile[2*i]=a;tile[2*i+1]=r;
        tile[32+2*i]=g;tile[33+2*i]=b;
        break;
    // PICA D24S8 has stencil in the high byte. ShimmerScreen loads
    // Z16 as IA8, then swaps A into R before a GR16 comparison.
    case Z8:tile[i]=g;break;
    case Z16:tile[2*i]=b;tile[2*i+1]=g;break;
    case Z24X8:
        tile[2*i]=255;tile[2*i+1]=g;
        tile[32+2*i]=b;tile[33+2*i]=a;
        break;
    }
}
int ddPackCopy(void *dst,const void *tiled,unsigned fbWidth,unsigned fbHeight,
               unsigned x,unsigned y,unsigned w,unsigned h,
               unsigned outW,unsigned outH,unsigned fmt){
    if(!dst||!tiled||fbWidth>65535||fbHeight>65535||x>=fbWidth||y>=fbHeight||
       !outW||!outH||outW>1024||outH>1024)return 0;
    unsigned half=w==2*outW && h==2*outH;
    if(!half&&(w!=outW||h!=outH))return 0;
    unsigned tw,bytes;
    switch(fmt){
    case A8:case I8:case Z8:tw=8;bytes=32;break;
    case RGB565:case IA8:case Z16:tw=4;bytes=32;break;
    case Z24X8:case RGBA8:tw=4;bytes=64;break;
    default:return 0;
    }
    // X contributions are even and at most 95999. Cache their halves
    // so no division occurs inside the pixel loop. Depth uses point
    // samples to avoid blending the two sides of an occluder.
    uint16_t offsets[2048];
    for(unsigned i=0;i<w;i++)offsets[i]=column(edge(x+i,fbWidth),fbWidth)>>1;
    unsigned pitch=((outW+tw-1)/tw)*bytes;
    for(unsigned j=0;j<((outH+3)&~3u);j++){
        unsigned sy=y+(edge(j,outH)<<half);
        unsigned p=row(edge(sy,fbHeight),fbHeight);
        unsigned q=half?row(edge(sy+1,fbHeight),fbHeight):p;
        uint8_t *tile=(uint8_t *)dst+(j>>2)*pitch;
        for(unsigned left=0;left<outW;left+=tw,tile+=bytes){
            for(unsigned k=0;k<tw;k++){
                unsigned sx=edge(left+k,outW)<<half;
                unsigned col=2u*offsets[sx];
                unsigned v=load(tiled,p+col);
                if(half&&!(fmt&16)){
                    unsigned next=2u*offsets[sx+1];
                    v=box(v,load(tiled,p+next),load(tiled,q+col),load(tiled,q+next));
                }
                store(tile,(j&3)*tw+k,fmt,v);
            }
        }
    }
    return 1;
}
