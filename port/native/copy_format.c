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
static __attribute__((noinline)) int ddPackBase123(void *dst,const void *tiled,unsigned fbWidth,unsigned fbHeight,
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

// Specialize only the unchanged 200x120 RGB565 point-sample copy.
// Preserve the offset table, row computation, and 4x4 GX block order.
static __attribute__((noinline)) void ddScreenCopy123(uint8_t *dst,const uint8_t *tiled,
                unsigned x,unsigned y,unsigned fbWidth,unsigned fbHeight){
    uint16_t offsets[200];
    for(unsigned i=0;i<200;i++)offsets[i]=column(edge(x+i,fbWidth),fbWidth)>>1;
    for(unsigned j=0;j<120;j++){
        unsigned p=row(edge(y+j,fbHeight),fbHeight);
        const uint8_t *base=__builtin_assume_aligned(tiled+p*4,4);
        uint8_t *line=dst+(j>>2)*1600+(j&3)*8;
        for(unsigned i=0;i<200;i+=4){
            uint8_t *tile=line+i*8;
            #pragma GCC unroll 4
            for(unsigned k=0;k<4;k++){
                unsigned v=load(base,2u*offsets[i+k]);
                unsigned rgb=((v>>16)&0xf800)|((v>>13)&0x7e0)|((v>>11)&31);
                tile[2*k]=rgb>>8;
                tile[2*k+1]=rgb;
            }
        }
    }
}

/* Exact GX first-copy only: no texture/sampler/queue or cadence change. No cache or extra allocations. */
static inline unsigned ddMonBE194(unsigned v){return ((v>>24)&248)|((v>>21)&7)|((v>>5)&0xe000)|((v>>3)&0x1f00);}
__attribute__((noinline)) static void ddMonRow608(unsigned char *restrict line,const unsigned *restrict src){
 const unsigned *b16=src+30720;
 const unsigned c0=ddMonBE194(b16[40]);
 const unsigned c1=ddMonBE194(b16[42]);
 *(unsigned*)(line+0)=c0|(c1<<16);
 const unsigned *b17=src+32640;
 const unsigned c3=ddMonBE194(b17[0]);
 *(unsigned*)(line+4)=c1|(c3<<16);
 const unsigned c4=ddMonBE194(b17[2]);
 *(unsigned*)(line+32)=c4|(c4<<16);
 const unsigned c6=ddMonBE194(b17[8]);
 const unsigned c7=ddMonBE194(b17[10]);
 *(unsigned*)(line+36)=c6|(c7<<16);
 const unsigned c9=ddMonBE194(b17[32]);
 *(unsigned*)(line+64)=c7|(c9<<16);
 const unsigned c10=ddMonBE194(b17[34]);
 *(unsigned*)(line+68)=c10|(c10<<16);
 const unsigned c12=ddMonBE194(b17[40]);
 const unsigned c13=ddMonBE194(b17[42]);
 *(unsigned*)(line+96)=c12|(c13<<16);
 const unsigned *b18=src+34560;
 const unsigned c15=ddMonBE194(b18[0]);
 *(unsigned*)(line+100)=c13|(c15<<16);
 const unsigned c16=ddMonBE194(b18[2]);
 *(unsigned*)(line+128)=c16|(c16<<16);
 const unsigned c18=ddMonBE194(b18[8]);
 const unsigned c19=ddMonBE194(b18[10]);
 *(unsigned*)(line+132)=c18|(c19<<16);
 const unsigned c21=ddMonBE194(b18[32]);
 *(unsigned*)(line+160)=c19|(c21<<16);
 const unsigned c22=ddMonBE194(b18[34]);
 *(unsigned*)(line+164)=c22|(c22<<16);
 const unsigned c24=ddMonBE194(b18[40]);
 *(unsigned*)(line+192)=c24|(c24<<16);
 const unsigned c26=ddMonBE194(b18[42]);
 const unsigned *b19=src+36480;
 const unsigned c27=ddMonBE194(b19[0]);
 *(unsigned*)(line+196)=c26|(c27<<16);
 const unsigned c29=ddMonBE194(b19[2]);
 *(unsigned*)(line+224)=c27|(c29<<16);
 const unsigned c30=ddMonBE194(b19[8]);
 *(unsigned*)(line+228)=c30|(c30<<16);
 const unsigned c32=ddMonBE194(b19[10]);
 const unsigned c33=ddMonBE194(b19[32]);
 *(unsigned*)(line+256)=c32|(c33<<16);
 const unsigned c35=ddMonBE194(b19[34]);
 *(unsigned*)(line+260)=c33|(c35<<16);
 const unsigned c36=ddMonBE194(b19[40]);
 *(unsigned*)(line+288)=c36|(c36<<16);
 const unsigned c38=ddMonBE194(b19[42]);
 const unsigned *b20=src+38400;
 const unsigned c39=ddMonBE194(b20[0]);
 *(unsigned*)(line+292)=c38|(c39<<16);
 const unsigned c41=ddMonBE194(b20[2]);
 *(unsigned*)(line+320)=c39|(c41<<16);
 const unsigned c42=ddMonBE194(b20[8]);
 *(unsigned*)(line+324)=c42|(c42<<16);
 const unsigned c44=ddMonBE194(b20[10]);
 const unsigned c45=ddMonBE194(b20[32]);
 *(unsigned*)(line+352)=c44|(c45<<16);
 const unsigned c47=ddMonBE194(b20[34]);
 *(unsigned*)(line+356)=c45|(c47<<16);
 const unsigned c48=ddMonBE194(b20[40]);
 *(unsigned*)(line+384)=c48|(c48<<16);
 const unsigned c50=ddMonBE194(b20[42]);
 const unsigned *b21=src+40320;
 const unsigned c51=ddMonBE194(b21[0]);
 *(unsigned*)(line+388)=c50|(c51<<16);
 const unsigned c53=ddMonBE194(b21[2]);
 *(unsigned*)(line+416)=c51|(c53<<16);
 const unsigned c54=ddMonBE194(b21[8]);
 *(unsigned*)(line+420)=c54|(c54<<16);
 const unsigned c56=ddMonBE194(b21[10]);
 const unsigned c57=ddMonBE194(b21[32]);
 *(unsigned*)(line+448)=c56|(c57<<16);
 const unsigned c59=ddMonBE194(b21[34]);
 *(unsigned*)(line+452)=c57|(c59<<16);
 const unsigned c60=ddMonBE194(b21[40]);
 *(unsigned*)(line+480)=c60|(c60<<16);
 const unsigned c62=ddMonBE194(b21[42]);
 *(unsigned*)(line+484)=c62|(c62<<16);
 const unsigned *b22=src+42240;
 const unsigned c64=ddMonBE194(b22[0]);
 const unsigned c65=ddMonBE194(b22[2]);
 *(unsigned*)(line+512)=c64|(c65<<16);
 const unsigned c67=ddMonBE194(b22[8]);
 *(unsigned*)(line+516)=c65|(c67<<16);
 const unsigned c68=ddMonBE194(b22[10]);
 *(unsigned*)(line+544)=c68|(c68<<16);
 const unsigned c70=ddMonBE194(b22[32]);
 const unsigned c71=ddMonBE194(b22[34]);
 *(unsigned*)(line+548)=c70|(c71<<16);
 const unsigned c73=ddMonBE194(b22[40]);
 *(unsigned*)(line+576)=c71|(c73<<16);
 const unsigned c74=ddMonBE194(b22[42]);
 *(unsigned*)(line+580)=c74|(c74<<16);
 const unsigned *b23=src+44160;
 const unsigned c76=ddMonBE194(b23[0]);
 const unsigned c77=ddMonBE194(b23[2]);
 *(unsigned*)(line+608)=c76|(c77<<16);
 const unsigned c79=ddMonBE194(b23[8]);
 *(unsigned*)(line+612)=c77|(c79<<16);
 const unsigned c80=ddMonBE194(b23[10]);
 *(unsigned*)(line+640)=c80|(c80<<16);
 const unsigned c82=ddMonBE194(b23[32]);
 const unsigned c83=ddMonBE194(b23[34]);
 *(unsigned*)(line+644)=c82|(c83<<16);
 const unsigned c85=ddMonBE194(b23[40]);
 *(unsigned*)(line+672)=c83|(c85<<16);
 const unsigned c86=ddMonBE194(b23[42]);
 *(unsigned*)(line+676)=c86|(c86<<16);
 const unsigned *b24=src+46080;
 const unsigned c88=ddMonBE194(b24[0]);
 const unsigned c89=ddMonBE194(b24[2]);
 *(unsigned*)(line+704)=c88|(c89<<16);
 const unsigned c91=ddMonBE194(b24[8]);
 *(unsigned*)(line+708)=c89|(c91<<16);
 const unsigned c92=ddMonBE194(b24[10]);
 *(unsigned*)(line+736)=c92|(c92<<16);
 const unsigned c94=ddMonBE194(b24[32]);
 const unsigned c95=ddMonBE194(b24[34]);
 *(unsigned*)(line+740)=c94|(c95<<16);
 const unsigned c97=ddMonBE194(b24[40]);
 *(unsigned*)(line+768)=c95|(c97<<16);
 const unsigned c98=ddMonBE194(b24[42]);
 *(unsigned*)(line+772)=c98|(c98<<16);
 const unsigned *b25=src+48000;
 const unsigned c100=ddMonBE194(b25[0]);
 *(unsigned*)(line+800)=c100|(c100<<16);
 const unsigned c102=ddMonBE194(b25[2]);
 const unsigned c103=ddMonBE194(b25[8]);
 *(unsigned*)(line+804)=c102|(c103<<16);
 const unsigned c105=ddMonBE194(b25[10]);
 *(unsigned*)(line+832)=c103|(c105<<16);
 const unsigned c106=ddMonBE194(b25[32]);
 *(unsigned*)(line+836)=c106|(c106<<16);
 const unsigned c108=ddMonBE194(b25[34]);
 const unsigned c109=ddMonBE194(b25[40]);
 *(unsigned*)(line+864)=c108|(c109<<16);
 const unsigned c111=ddMonBE194(b25[42]);
 *(unsigned*)(line+868)=c109|(c111<<16);
 const unsigned *b26=src+49920;
 const unsigned c112=ddMonBE194(b26[0]);
 *(unsigned*)(line+896)=c112|(c112<<16);
 const unsigned c114=ddMonBE194(b26[2]);
 const unsigned c115=ddMonBE194(b26[8]);
 *(unsigned*)(line+900)=c114|(c115<<16);
 const unsigned c117=ddMonBE194(b26[10]);
 *(unsigned*)(line+928)=c115|(c117<<16);
 const unsigned c118=ddMonBE194(b26[32]);
 *(unsigned*)(line+932)=c118|(c118<<16);
 const unsigned c120=ddMonBE194(b26[34]);
 const unsigned c121=ddMonBE194(b26[40]);
 *(unsigned*)(line+960)=c120|(c121<<16);
 const unsigned c123=ddMonBE194(b26[42]);
 *(unsigned*)(line+964)=c121|(c123<<16);
 const unsigned *b27=src+51840;
 const unsigned c124=ddMonBE194(b27[0]);
 *(unsigned*)(line+992)=c124|(c124<<16);
 const unsigned c126=ddMonBE194(b27[2]);
 const unsigned c127=ddMonBE194(b27[8]);
 *(unsigned*)(line+996)=c126|(c127<<16);
 const unsigned c129=ddMonBE194(b27[10]);
 *(unsigned*)(line+1024)=c127|(c129<<16);
 const unsigned c130=ddMonBE194(b27[32]);
 *(unsigned*)(line+1028)=c130|(c130<<16);
 const unsigned c132=ddMonBE194(b27[34]);
 const unsigned c133=ddMonBE194(b27[40]);
 *(unsigned*)(line+1056)=c132|(c133<<16);
 const unsigned c135=ddMonBE194(b27[42]);
 *(unsigned*)(line+1060)=c133|(c135<<16);
 const unsigned *b28=src+53760;
 const unsigned c136=ddMonBE194(b28[0]);
 *(unsigned*)(line+1088)=c136|(c136<<16);
 const unsigned c138=ddMonBE194(b28[2]);
 *(unsigned*)(line+1092)=c138|(c138<<16);
 const unsigned c140=ddMonBE194(b28[8]);
 const unsigned c141=ddMonBE194(b28[10]);
 *(unsigned*)(line+1120)=c140|(c141<<16);
 const unsigned c143=ddMonBE194(b28[32]);
 *(unsigned*)(line+1124)=c141|(c143<<16);
 const unsigned c144=ddMonBE194(b28[34]);
 *(unsigned*)(line+1152)=c144|(c144<<16);
 const unsigned c146=ddMonBE194(b28[40]);
 const unsigned c147=ddMonBE194(b28[42]);
 *(unsigned*)(line+1156)=c146|(c147<<16);
 const unsigned *b29=src+55680;
 const unsigned c149=ddMonBE194(b29[0]);
 *(unsigned*)(line+1184)=c147|(c149<<16);
 const unsigned c150=ddMonBE194(b29[2]);
 *(unsigned*)(line+1188)=c150|(c150<<16);
 const unsigned c152=ddMonBE194(b29[8]);
 const unsigned c153=ddMonBE194(b29[10]);
 *(unsigned*)(line+1216)=c152|(c153<<16);
 const unsigned c155=ddMonBE194(b29[32]);
 *(unsigned*)(line+1220)=c153|(c155<<16);
 const unsigned c156=ddMonBE194(b29[34]);
 *(unsigned*)(line+1248)=c156|(c156<<16);
 const unsigned c158=ddMonBE194(b29[40]);
 const unsigned c159=ddMonBE194(b29[42]);
 *(unsigned*)(line+1252)=c158|(c159<<16);
 const unsigned *b30=src+57600;
 const unsigned c161=ddMonBE194(b30[0]);
 *(unsigned*)(line+1280)=c159|(c161<<16);
 const unsigned c162=ddMonBE194(b30[2]);
 *(unsigned*)(line+1284)=c162|(c162<<16);
 const unsigned c164=ddMonBE194(b30[8]);
 const unsigned c165=ddMonBE194(b30[10]);
 *(unsigned*)(line+1312)=c164|(c165<<16);
 const unsigned c167=ddMonBE194(b30[32]);
 *(unsigned*)(line+1316)=c165|(c167<<16);
 const unsigned c168=ddMonBE194(b30[34]);
 *(unsigned*)(line+1344)=c168|(c168<<16);
 const unsigned c170=ddMonBE194(b30[40]);
 const unsigned c171=ddMonBE194(b30[42]);
 *(unsigned*)(line+1348)=c170|(c171<<16);
 const unsigned *b31=src+59520;
 const unsigned c173=ddMonBE194(b31[0]);
 *(unsigned*)(line+1376)=c171|(c173<<16);
 const unsigned c174=ddMonBE194(b31[2]);
 *(unsigned*)(line+1380)=c174|(c174<<16);
 const unsigned c176=ddMonBE194(b31[8]);
 *(unsigned*)(line+1408)=c176|(c176<<16);
 const unsigned c178=ddMonBE194(b31[10]);
 const unsigned c179=ddMonBE194(b31[32]);
 *(unsigned*)(line+1412)=c178|(c179<<16);
 const unsigned c181=ddMonBE194(b31[34]);
 *(unsigned*)(line+1440)=c179|(c181<<16);
 const unsigned c182=ddMonBE194(b31[40]);
 *(unsigned*)(line+1444)=c182|(c182<<16);
 const unsigned c184=ddMonBE194(b31[42]);
 const unsigned *b32=src+61440;
 const unsigned c185=ddMonBE194(b32[0]);
 *(unsigned*)(line+1472)=c184|(c185<<16);
 const unsigned c187=ddMonBE194(b32[2]);
 *(unsigned*)(line+1476)=c185|(c187<<16);
 const unsigned c188=ddMonBE194(b32[8]);
 *(unsigned*)(line+1504)=c188|(c188<<16);
 const unsigned c190=ddMonBE194(b32[10]);
 const unsigned c191=ddMonBE194(b32[32]);
 *(unsigned*)(line+1508)=c190|(c191<<16);
 const unsigned c193=ddMonBE194(b32[34]);
 *(unsigned*)(line+1536)=c191|(c193<<16);
 const unsigned c194=ddMonBE194(b32[40]);
 *(unsigned*)(line+1540)=c194|(c194<<16);
 const unsigned c196=ddMonBE194(b32[42]);
 const unsigned *b33=src+63360;
 const unsigned c197=ddMonBE194(b33[0]);
 *(unsigned*)(line+1568)=c196|(c197<<16);
 const unsigned c199=ddMonBE194(b33[2]);
 *(unsigned*)(line+1572)=c197|(c199<<16);
}
__attribute__((noinline)) static void ddMonRow640(unsigned char *restrict line,const unsigned *restrict src){
 const unsigned *b17=src+32640;
 const unsigned c0=ddMonBE194(b17[2]);
 const unsigned c1=ddMonBE194(b17[8]);
 *(unsigned*)(line+0)=c0|(c1<<16);
 const unsigned c2=ddMonBE194(b17[10]);
 *(unsigned*)(line+4)=c2|(c2<<16);
 const unsigned c4=ddMonBE194(b17[32]);
 *(unsigned*)(line+32)=c4|(c4<<16);
 const unsigned c6=ddMonBE194(b17[34]);
 const unsigned c7=ddMonBE194(b17[40]);
 *(unsigned*)(line+36)=c6|(c7<<16);
 const unsigned c9=ddMonBE194(b17[42]);
 *(unsigned*)(line+64)=c7|(c9<<16);
 const unsigned *b18=src+34560;
 const unsigned c10=ddMonBE194(b18[0]);
 *(unsigned*)(line+68)=c10|(c10<<16);
 const unsigned c12=ddMonBE194(b18[2]);
 *(unsigned*)(line+96)=c12|(c12<<16);
 const unsigned c14=ddMonBE194(b18[8]);
 const unsigned c15=ddMonBE194(b18[10]);
 *(unsigned*)(line+100)=c14|(c15<<16);
 const unsigned c17=ddMonBE194(b18[32]);
 *(unsigned*)(line+128)=c15|(c17<<16);
 const unsigned c18=ddMonBE194(b18[34]);
 *(unsigned*)(line+132)=c18|(c18<<16);
 const unsigned c20=ddMonBE194(b18[40]);
 *(unsigned*)(line+160)=c20|(c20<<16);
 const unsigned c22=ddMonBE194(b18[42]);
 const unsigned *b19=src+36480;
 const unsigned c23=ddMonBE194(b19[0]);
 *(unsigned*)(line+164)=c22|(c23<<16);
 const unsigned c25=ddMonBE194(b19[2]);
 *(unsigned*)(line+192)=c23|(c25<<16);
 const unsigned c26=ddMonBE194(b19[8]);
 *(unsigned*)(line+196)=c26|(c26<<16);
 const unsigned c28=ddMonBE194(b19[10]);
 *(unsigned*)(line+224)=c28|(c28<<16);
 const unsigned c30=ddMonBE194(b19[32]);
 const unsigned c31=ddMonBE194(b19[34]);
 *(unsigned*)(line+228)=c30|(c31<<16);
 const unsigned c33=ddMonBE194(b19[40]);
 *(unsigned*)(line+256)=c31|(c33<<16);
 const unsigned c34=ddMonBE194(b19[42]);
 *(unsigned*)(line+260)=c34|(c34<<16);
 const unsigned *b20=src+38400;
 const unsigned c36=ddMonBE194(b20[0]);
 *(unsigned*)(line+288)=c36|(c36<<16);
 const unsigned c38=ddMonBE194(b20[2]);
 const unsigned c39=ddMonBE194(b20[8]);
 *(unsigned*)(line+292)=c38|(c39<<16);
 const unsigned c41=ddMonBE194(b20[10]);
 *(unsigned*)(line+320)=c39|(c41<<16);
 const unsigned c42=ddMonBE194(b20[32]);
 *(unsigned*)(line+324)=c42|(c42<<16);
 const unsigned c44=ddMonBE194(b20[34]);
 *(unsigned*)(line+352)=c44|(c44<<16);
 const unsigned c46=ddMonBE194(b20[40]);
 const unsigned c47=ddMonBE194(b20[42]);
 *(unsigned*)(line+356)=c46|(c47<<16);
 const unsigned *b21=src+40320;
 const unsigned c49=ddMonBE194(b21[0]);
 *(unsigned*)(line+384)=c47|(c49<<16);
 const unsigned c50=ddMonBE194(b21[2]);
 *(unsigned*)(line+388)=c50|(c50<<16);
 const unsigned c52=ddMonBE194(b21[8]);
 *(unsigned*)(line+416)=c52|(c52<<16);
 const unsigned c54=ddMonBE194(b21[10]);
 const unsigned c55=ddMonBE194(b21[32]);
 *(unsigned*)(line+420)=c54|(c55<<16);
 const unsigned c57=ddMonBE194(b21[34]);
 *(unsigned*)(line+448)=c55|(c57<<16);
 const unsigned c58=ddMonBE194(b21[40]);
 *(unsigned*)(line+452)=c58|(c58<<16);
 const unsigned c60=ddMonBE194(b21[42]);
 *(unsigned*)(line+480)=c60|(c60<<16);
 const unsigned *b22=src+42240;
 const unsigned c62=ddMonBE194(b22[0]);
 const unsigned c63=ddMonBE194(b22[2]);
 *(unsigned*)(line+484)=c62|(c63<<16);
 const unsigned c65=ddMonBE194(b22[8]);
 *(unsigned*)(line+512)=c63|(c65<<16);
 const unsigned c66=ddMonBE194(b22[10]);
 *(unsigned*)(line+516)=c66|(c66<<16);
 const unsigned c68=ddMonBE194(b22[32]);
 *(unsigned*)(line+544)=c68|(c68<<16);
 const unsigned c70=ddMonBE194(b22[34]);
 const unsigned c71=ddMonBE194(b22[40]);
 *(unsigned*)(line+548)=c70|(c71<<16);
 const unsigned c73=ddMonBE194(b22[42]);
 *(unsigned*)(line+576)=c71|(c73<<16);
 const unsigned *b23=src+44160;
 const unsigned c74=ddMonBE194(b23[0]);
 *(unsigned*)(line+580)=c74|(c74<<16);
 const unsigned c76=ddMonBE194(b23[2]);
 *(unsigned*)(line+608)=c76|(c76<<16);
 const unsigned c78=ddMonBE194(b23[8]);
 const unsigned c79=ddMonBE194(b23[10]);
 *(unsigned*)(line+612)=c78|(c79<<16);
 const unsigned c81=ddMonBE194(b23[32]);
 *(unsigned*)(line+640)=c79|(c81<<16);
 const unsigned c82=ddMonBE194(b23[34]);
 *(unsigned*)(line+644)=c82|(c82<<16);
 const unsigned c84=ddMonBE194(b23[40]);
 *(unsigned*)(line+672)=c84|(c84<<16);
 const unsigned c86=ddMonBE194(b23[42]);
 const unsigned *b24=src+46080;
 const unsigned c87=ddMonBE194(b24[0]);
 *(unsigned*)(line+676)=c86|(c87<<16);
 const unsigned c89=ddMonBE194(b24[2]);
 *(unsigned*)(line+704)=c87|(c89<<16);
 const unsigned c90=ddMonBE194(b24[8]);
 *(unsigned*)(line+708)=c90|(c90<<16);
 const unsigned c92=ddMonBE194(b24[10]);
 *(unsigned*)(line+736)=c92|(c92<<16);
 const unsigned c94=ddMonBE194(b24[32]);
 const unsigned c95=ddMonBE194(b24[34]);
 *(unsigned*)(line+740)=c94|(c95<<16);
 const unsigned c97=ddMonBE194(b24[40]);
 *(unsigned*)(line+768)=c95|(c97<<16);
 const unsigned c98=ddMonBE194(b24[42]);
 *(unsigned*)(line+772)=c98|(c98<<16);
 const unsigned *b25=src+48000;
 const unsigned c100=ddMonBE194(b25[0]);
 *(unsigned*)(line+800)=c100|(c100<<16);
 const unsigned c102=ddMonBE194(b25[2]);
 const unsigned c103=ddMonBE194(b25[8]);
 *(unsigned*)(line+804)=c102|(c103<<16);
 const unsigned c105=ddMonBE194(b25[10]);
 *(unsigned*)(line+832)=c103|(c105<<16);
 const unsigned c106=ddMonBE194(b25[32]);
 *(unsigned*)(line+836)=c106|(c106<<16);
 const unsigned c108=ddMonBE194(b25[34]);
 *(unsigned*)(line+864)=c108|(c108<<16);
 const unsigned c110=ddMonBE194(b25[40]);
 const unsigned c111=ddMonBE194(b25[42]);
 *(unsigned*)(line+868)=c110|(c111<<16);
 const unsigned *b26=src+49920;
 const unsigned c113=ddMonBE194(b26[0]);
 *(unsigned*)(line+896)=c111|(c113<<16);
 const unsigned c114=ddMonBE194(b26[2]);
 *(unsigned*)(line+900)=c114|(c114<<16);
 const unsigned c116=ddMonBE194(b26[8]);
 *(unsigned*)(line+928)=c116|(c116<<16);
 const unsigned c118=ddMonBE194(b26[10]);
 const unsigned c119=ddMonBE194(b26[32]);
 *(unsigned*)(line+932)=c118|(c119<<16);
 const unsigned c121=ddMonBE194(b26[34]);
 *(unsigned*)(line+960)=c119|(c121<<16);
 const unsigned c122=ddMonBE194(b26[40]);
 *(unsigned*)(line+964)=c122|(c122<<16);
 const unsigned c124=ddMonBE194(b26[42]);
 *(unsigned*)(line+992)=c124|(c124<<16);
 const unsigned *b27=src+51840;
 const unsigned c126=ddMonBE194(b27[0]);
 const unsigned c127=ddMonBE194(b27[2]);
 *(unsigned*)(line+996)=c126|(c127<<16);
 const unsigned c129=ddMonBE194(b27[8]);
 *(unsigned*)(line+1024)=c127|(c129<<16);
 const unsigned c130=ddMonBE194(b27[10]);
 *(unsigned*)(line+1028)=c130|(c130<<16);
 const unsigned c132=ddMonBE194(b27[32]);
 *(unsigned*)(line+1056)=c132|(c132<<16);
 const unsigned c134=ddMonBE194(b27[34]);
 const unsigned c135=ddMonBE194(b27[40]);
 *(unsigned*)(line+1060)=c134|(c135<<16);
 const unsigned c137=ddMonBE194(b27[42]);
 *(unsigned*)(line+1088)=c135|(c137<<16);
 const unsigned *b28=src+53760;
 const unsigned c138=ddMonBE194(b28[0]);
 *(unsigned*)(line+1092)=c138|(c138<<16);
 const unsigned c140=ddMonBE194(b28[2]);
 *(unsigned*)(line+1120)=c140|(c140<<16);
 const unsigned c142=ddMonBE194(b28[8]);
 const unsigned c143=ddMonBE194(b28[10]);
 *(unsigned*)(line+1124)=c142|(c143<<16);
 const unsigned c145=ddMonBE194(b28[32]);
 *(unsigned*)(line+1152)=c143|(c145<<16);
 const unsigned c146=ddMonBE194(b28[34]);
 *(unsigned*)(line+1156)=c146|(c146<<16);
 const unsigned c148=ddMonBE194(b28[40]);
 *(unsigned*)(line+1184)=c148|(c148<<16);
 const unsigned c150=ddMonBE194(b28[42]);
 const unsigned *b29=src+55680;
 const unsigned c151=ddMonBE194(b29[0]);
 *(unsigned*)(line+1188)=c150|(c151<<16);
 const unsigned c153=ddMonBE194(b29[2]);
 *(unsigned*)(line+1216)=c151|(c153<<16);
 const unsigned c154=ddMonBE194(b29[8]);
 *(unsigned*)(line+1220)=c154|(c154<<16);
 const unsigned c156=ddMonBE194(b29[10]);
 *(unsigned*)(line+1248)=c156|(c156<<16);
 const unsigned c158=ddMonBE194(b29[32]);
 const unsigned c159=ddMonBE194(b29[34]);
 *(unsigned*)(line+1252)=c158|(c159<<16);
 const unsigned c161=ddMonBE194(b29[40]);
 *(unsigned*)(line+1280)=c159|(c161<<16);
 const unsigned c162=ddMonBE194(b29[42]);
 *(unsigned*)(line+1284)=c162|(c162<<16);
 const unsigned *b30=src+57600;
 const unsigned c164=ddMonBE194(b30[0]);
 *(unsigned*)(line+1312)=c164|(c164<<16);
 const unsigned c166=ddMonBE194(b30[2]);
 const unsigned c167=ddMonBE194(b30[8]);
 *(unsigned*)(line+1316)=c166|(c167<<16);
 const unsigned c169=ddMonBE194(b30[10]);
 *(unsigned*)(line+1344)=c167|(c169<<16);
 const unsigned c170=ddMonBE194(b30[32]);
 *(unsigned*)(line+1348)=c170|(c170<<16);
 const unsigned c172=ddMonBE194(b30[34]);
 *(unsigned*)(line+1376)=c172|(c172<<16);
 const unsigned c174=ddMonBE194(b30[40]);
 const unsigned c175=ddMonBE194(b30[42]);
 *(unsigned*)(line+1380)=c174|(c175<<16);
 const unsigned *b31=src+59520;
 const unsigned c177=ddMonBE194(b31[0]);
 *(unsigned*)(line+1408)=c175|(c177<<16);
 const unsigned c178=ddMonBE194(b31[2]);
 *(unsigned*)(line+1412)=c178|(c178<<16);
 const unsigned c180=ddMonBE194(b31[8]);
 *(unsigned*)(line+1440)=c180|(c180<<16);
 const unsigned c182=ddMonBE194(b31[10]);
 const unsigned c183=ddMonBE194(b31[32]);
 *(unsigned*)(line+1444)=c182|(c183<<16);
 const unsigned c185=ddMonBE194(b31[34]);
 *(unsigned*)(line+1472)=c183|(c185<<16);
 const unsigned c186=ddMonBE194(b31[40]);
 *(unsigned*)(line+1476)=c186|(c186<<16);
 const unsigned c188=ddMonBE194(b31[42]);
 *(unsigned*)(line+1504)=c188|(c188<<16);
 const unsigned *b32=src+61440;
 const unsigned c190=ddMonBE194(b32[0]);
 const unsigned c191=ddMonBE194(b32[2]);
 *(unsigned*)(line+1508)=c190|(c191<<16);
 const unsigned c193=ddMonBE194(b32[8]);
 *(unsigned*)(line+1536)=c191|(c193<<16);
 const unsigned c194=ddMonBE194(b32[10]);
 *(unsigned*)(line+1540)=c194|(c194<<16);
 const unsigned c196=ddMonBE194(b32[32]);
 *(unsigned*)(line+1568)=c196|(c196<<16);
 const unsigned c198=ddMonBE194(b32[34]);
 const unsigned c199=ddMonBE194(b32[40]);
 *(unsigned*)(line+1572)=c198|(c199<<16);
}
__attribute__((noinline)) static void ddMonDup194(unsigned char*dst,const unsigned char*src){
 for(unsigned i=0;i<50;i++,dst+=32,src+=32){unsigned a,b;__builtin_memcpy(&a,src,4);__builtin_memcpy(&b,src+4,4);__builtin_memcpy(dst,&a,4);__builtin_memcpy(dst+4,&b,4);}
}
__attribute__((noinline)) int ddMonPackRows194(unsigned char*dst,const unsigned char*src,unsigned fw,unsigned fh,unsigned x,unsigned y){
 if(!dst||!src||((uintptr_t)dst&3)||((uintptr_t)src&3)||!fh||fh>65535||y>=fh||!((fw==608&&x==204)||(fw==640&&x==220)))return 0;
 if(((uintptr_t)dst>(uintptr_t)src?(uintptr_t)dst-(uintptr_t)src<384000u:(uintptr_t)src-(uintptr_t)dst<48000u))return 0;
 unsigned prev=~0u;unsigned char*back=0;
 for(unsigned j=0;j<120;j++){
  unsigned char*line=dst+(j>>2)*1600+(j&3)*8;
  unsigned pos=row(edge(y+j,fh),fh);
  if(pos==prev)ddMonDup194(line,back);
  else if(fw==608)ddMonRow608(line,((const unsigned*)src)+pos);
  else ddMonRow640(line,((const unsigned*)src)+pos);
  back=line;prev=pos;
 }
 return 1;
}

int ddPackCopy(void *dst,const void *tiled,unsigned fbWidth,unsigned fbHeight,
               unsigned x,unsigned y,unsigned w,unsigned h,
               unsigned outW,unsigned outH,unsigned fmt){
    if(fmt==RGB565 && w==200 && h==120 && outW==200 && outH==120 &&
       dst && tiled && fbWidth<=65535 && fbHeight<=65535 &&
       x<fbWidth && y<fbHeight && !((uintptr_t)tiled&3)){
        ddScreenCopy123(dst,tiled,x,y,fbWidth,fbHeight);
        return 1;
    }
    return ddPackBase123(dst,tiled,fbWidth,fbHeight,x,y,w,h,outW,outH,fmt);
}
