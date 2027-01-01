// DD_J309
// DD_J308
extern const unsigned char *ddAssets307[61];
// DD_J284
extern int ddCourseTraceEnabled; void ddCourseTraceFail(const char*,int); void ddCourseTraceStage(int); void ddCourseTraceBudget(unsigned,unsigned,unsigned,unsigned);
#include <citro3d.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "texture.h"
#include "mkdd_texture_tiles.h"
#include "decoder.inc"

unsigned ddImageBytes(unsigned fmt,unsigned w,unsigned h){return mkdd_gx_texture_size(fmt,w,h);}
static unsigned extent(unsigned n){unsigned e=8;while(e<n)e*=2;return e;}
// Pad the last row and column for bilinear sampling. Upload reverses Y once.
// PICA addresses physical texture rows from the bottom, so GX T=0
// already samples the last physical row, also for padded pages.
static inline unsigned ddXyzMorton(unsigned x,unsigned y){return (x&1)+2*(y&1)+2*(x&2)+4*(y&2)+4*(x&4)+8*(y&4);}
static void ddReplicateTail(u32*begin,unsigned filled,unsigned need){while(filled<need){unsigned n=need-filled;if(n>filled)n=filled;
 __builtin_memcpy(begin+filled,begin,n*sizeof(u32));filled+=n;}}
static int ddPaddedCmpr(unsigned char*dst,const unsigned char*src,unsigned w,unsigned h,unsigned W,unsigned H,unsigned size){
 if(((uintptr_t)dst&3)||w<8||h<8||((w|h)&7)||w>W||h>H||w*h/2u!=size||(!((W-w)|(H-h))))return 0;
 u32*page=(u32*)__builtin_assume_aligned(dst,4);
 for(unsigned y=0;y<h;y+=8){
     u32*to=page+(H-y-8)*W;
     mkdd_cmpr_tiles((u8*)to,src+(y/8)*(w/8)*32,w,8);
     if(w<W){u32*last=to+(w-8)*8,*edge=to+w*8;
       for(unsigned py=0;py<8;py++){u32 word=last[ddXyzMorton(7,py)];for(unsigned px=0;px<8;px++)edge[ddXyzMorton(px,py)]=word;}
       ddReplicateTail(edge,64,(W-w)*8);
     }
 }
 if(h<H){
     // The final logical source row is local PICA Y=0 in its bottommost real tile row.
     // Build one full-width replicated tile row, then copy it into the rest of the padding.
     const u32*last=page+(H-h)*W;u32*out=page;
     for(unsigned tx=0;tx<W;tx+=8){const u32*tile=last+tx*8;u32*pad=out+tx*8;
        for(unsigned px=0;px<8;px++){u32 word=tile[ddXyzMorton(px,0)];for(unsigned py=0;py<8;py++)pad[ddXyzMorton(px,py)]=word;}
     }
     ddReplicateTail(out,W*8,(H-h)*W);
 }
 return 1;
}
// Exact GX I8 -> PICA LA8. All source pixels supply the same intensity/alpha value.
// Fast path only for original power-of-two 8x8-tiled pages, safely aligned; existing byte path for all others.
static inline uint32_t ddDuplicateI8Pair83(uint32_t p){
 p=(p|(p<<8))&UINT32_C(0x00ff00ff);return p|(p<<8);
}
static inline __attribute__((always_inline)) void ddI8quad83(uint8_t *out,const uint8_t *rows){
 for(unsigned ry=0;ry<4;ry++){uint32_t w;__builtin_memcpy(&w,rows+8*(3-ry),4);
  unsigned yi=(ry&1)+((ry&2)<<1);
  uint32_t lo=ddDuplicateI8Pair83(w&65535u),hi=ddDuplicateI8Pair83(w>>16);
  __builtin_memcpy(out+4*yi,&lo,4);__builtin_memcpy(out+4*(yi+2),&hi,4);
 }
}
__attribute__((noinline)) static int ddPackI8Fast83(uint8_t *dst,const uint8_t *src,unsigned w,unsigned h){
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 if(!dst||!src||(((uintptr_t)dst|(uintptr_t)src)&3)||w<8||h<8||w>1024||h>1024||(w&(w-1))||(h&(h-1)))return 0;
 unsigned pix=w*h;uintptr_t ds=(uintptr_t)dst,ss=(uintptr_t)src;
 if(ds>UINTPTR_MAX-2*pix||ss>UINTPTR_MAX-pix||(ds<ss+pix&&ss<ds+2*pix))return 0;
 uint8_t *base=(uint8_t*)__builtin_assume_aligned(dst,4);src=(const uint8_t*)__builtin_assume_aligned(src,4);
 for(unsigned y=0;y<h;y+=8){
  const uint8_t *upper=src+y*w,*lower=upper+4*w;
  uint8_t *at=base+((h-y-8)*w*2);
  for(unsigned x=0;x<w;x+=8,at+=128,upper+=32,lower+=32){
   ddI8quad83(at,lower);ddI8quad83(at+32,lower+4);ddI8quad83(at+64,upper);ddI8quad83(at+96,upper+4);
  }
 }return 1;
#else
 (void)dst;(void)src;(void)w;(void)h;return 0;
#endif
}

extern unsigned ddPuddleActiveBook;
extern const void*ddPuddleActivePage;
#include "puddle_color_table.h"
static inline uint32_t ddPuddlePackPair(const uint16_t*lut,const uint8_t*p){return lut[p[0]]|((uint32_t)lut[p[1]]<<16);}
static int ddUploadPuddle565(unsigned char*dst,const DDImage*im,unsigned book){
 unsigned w=im->w,h=im->h;if(!dst||!im->data||book>=2||im->fmt!=1||w<8||h<8||w>1024||h>1024||(w&(w-1))||(h&(h-1)))return 0;
 const uint16_t*lut=ddPuddle565[book];uint32_t*out=(uint32_t*)dst;
 for(unsigned gy=0;gy<(h>>3);gy++){const uint8_t*top=im->data+(h-8-gy*8)*w;for(unsigned gx=0;gx<(w>>3);gx++){const uint8_t*a=top+gx*32,*b=a+4*w;
 out[0]=ddPuddlePackPair(lut,b+24);
 out[1]=ddPuddlePackPair(lut,b+16);
 out[2]=ddPuddlePackPair(lut,b+26);
 out[3]=ddPuddlePackPair(lut,b+18);
 out[4]=ddPuddlePackPair(lut,b+8);
 out[5]=ddPuddlePackPair(lut,b+0);
 out[6]=ddPuddlePackPair(lut,b+10);
 out[7]=ddPuddlePackPair(lut,b+2);
 out[8]=ddPuddlePackPair(lut,b+28);
 out[9]=ddPuddlePackPair(lut,b+20);
 out[10]=ddPuddlePackPair(lut,b+30);
 out[11]=ddPuddlePackPair(lut,b+22);
 out[12]=ddPuddlePackPair(lut,b+12);
 out[13]=ddPuddlePackPair(lut,b+4);
 out[14]=ddPuddlePackPair(lut,b+14);
 out[15]=ddPuddlePackPair(lut,b+6);
 out[16]=ddPuddlePackPair(lut,a+24);
 out[17]=ddPuddlePackPair(lut,a+16);
 out[18]=ddPuddlePackPair(lut,a+26);
 out[19]=ddPuddlePackPair(lut,a+18);
 out[20]=ddPuddlePackPair(lut,a+8);
 out[21]=ddPuddlePackPair(lut,a+0);
 out[22]=ddPuddlePackPair(lut,a+10);
 out[23]=ddPuddlePackPair(lut,a+2);
 out[24]=ddPuddlePackPair(lut,a+28);
 out[25]=ddPuddlePackPair(lut,a+20);
 out[26]=ddPuddlePackPair(lut,a+30);
 out[27]=ddPuddlePackPair(lut,a+22);
 out[28]=ddPuddlePackPair(lut,a+12);
 out[29]=ddPuddlePackPair(lut,a+4);
 out[30]=ddPuddlePackPair(lut,a+14);
 out[31]=ddPuddlePackPair(lut,a+6);
 out+=32;}}return 1;}
typedef struct{uint32_t *rows[2][257];} DDPuddleFogMap;extern DDPuddleFogMap*ddPuddleFogMap;
static int ddPuddleFogUpload(uint8_t*dst,const DDImage*im,unsigned k){
 if(!im->data||!dst||im->fmt!=4||k>1||im->w<8||im->h<8||im->w>1024||im->h>1024)return 0;unsigned n=(unsigned)im->w*im->h;const uint16_t*src=(const uint16_t*)im->data;uint32_t*out=(uint32_t*)dst;if(!ddPuddleFogMap)return 0;uint32_t*const*rows=ddPuddleFogMap->rows[k];
 for(unsigned i=0;i<n;i++){unsigned z=src[i];out[i]=z?rows[z>>6][z&63]:0;}return 1;
}
// GX 200x120 RGB565, 4x4 blocks. Preserve the existing temporary allocation
// and failure path. Use its first 2048 bytes for two disjoint channel tables.
static __attribute__((noinline)) void ddScreen565_123(uint32_t *restrict out,
                   const unsigned char *restrict src,uint32_t *restrict tab){
    for(unsigned i=0;i<256;i++){
        unsigned r=i>>3,g=i&7,b=i&31;
        tab[i]=(((r<<3)|(r>>2))<<24)|(((g<<5)|(g>>1))<<16);
        tab[i+256]=((i>>5)<<18)|(((b<<3)|(b>>2))<<8)|255;
    }
    for(unsigned by=0;by<30;by++){
        uint32_t *row=out+(15-by/2)*2048+(by&1?0:32);
        for(unsigned bx=0;bx<50;bx++,src+=32){
            uint32_t *q=row+(bx/2)*64+(bx&1)*16;
            #pragma GCC unroll 4
            for(unsigned y=0;y<4;y++){
                uint32_t *d=q+10-2*(y&1)-4*(y&2);
                #pragma GCC unroll 4
                for(unsigned x=0;x<4;x++){
                    const unsigned char *p=src+8*y+2*x;
                    d[(x&1)+2*(x&2)]=tab[p[0]]|tab[256+p[1]];
                }
            }
        }
    }
    // Build one right-edge tile per row, then six identical tiles.
    for(unsigned t=1;t<=15;t++){
        uint32_t *edge=out+t*2048+25*64;
        for(unsigned y=0;y<8;y++){
            unsigned j=ddXyzMorton(0,y);
            uint32_t v=(edge-64)[j+21];
            for(unsigned x=0;x<8;x++)edge[j+ddXyzMorton(x,0)]=v;
        }
        ddReplicateTail(edge,64,448);
    }
    // Source row 119 is local y=0 in tile row 1 after the Y flip.
    for(unsigned t=0;t<32;t++){
        uint32_t *q=out+t*64;
        for(unsigned y=0;y<8;y++){
            unsigned j=ddXyzMorton(0,y);
            for(unsigned x=0;x<8;x++){
                unsigned k=ddXyzMorton(x,0);
                q[j+k]=q[2048+k];
            }
        }
    }
}
// B166. Bitwise transport of a fully generated road page. Neither
// this buffer nor its linear destination backs any in-flight draw.
static __attribute__((noinline,noipa)) void ddRoadCopy166(unsigned char*dst,const unsigned char*src,unsigned size){
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
 if(size>=128&&!(size&127u)&&!(((uintptr_t)dst|(uintptr_t)src)&3u)){
  unsigned n=size>>7;
  __asm__ volatile("1: vldmia %0!,{s0-s15}\n vstmia %1!,{s0-s15}\n vldmia %0!,{s0-s15}\n vstmia %1!,{s0-s15}\n subs %2,%2,#1\n bne 1b"
     : "+&r"(src),"+&r"(dst),"+&r"(n) :: "d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
  return;
 }
#endif
 memcpy(dst,src,size);
}
static const unsigned ddMonHi194[256]={0,2097152,4259840,6356992,8519680,10616832,12779520,14876672,134217728,136314880,138477568,140574720,142737408,144834560,146997248,149094400,268435456,270532608,272695296,274792448,276955136,279052288,281214976,283312128,402653184,404750336,406913024,409010176,411172864,413270016,415432704,417529856,553648128,555745280,557907968,560005120,562167808,564264960,566427648,568524800,687865856,689963008,692125696,694222848,696385536,698482688,700645376,702742528,822083584,824180736,826343424,828440576,830603264,832700416,834863104,836960256,956301312,958398464,960561152,962658304,964820992,966918144,969080832,971177984,1107296256,1109393408,1111556096,1113653248,1115815936,1117913088,1120075776,1122172928,1241513984,1243611136,1245773824,1247870976,1250033664,1252130816,1254293504,1256390656,1375731712,1377828864,1379991552,1382088704,1384251392,1386348544,1388511232,1390608384,1509949440,1512046592,1514209280,1516306432,1518469120,1520566272,1522728960,1524826112,1660944384,1663041536,1665204224,1667301376,1669464064,1671561216,1673723904,1675821056,1795162112,1797259264,1799421952,1801519104,1803681792,1805778944,1807941632,1810038784,1929379840,1931476992,1933639680,1935736832,1937899520,1939996672,1942159360,1944256512,2063597568,2065694720,2067857408,2069954560,2072117248,2074214400,2076377088,2078474240,2214592512,2216689664,2218852352,2220949504,2223112192,2225209344,2227372032,2229469184,2348810240,2350907392,2353070080,2355167232,2357329920,2359427072,2361589760,2363686912,2483027968,2485125120,2487287808,2489384960,2491547648,2493644800,2495807488,2497904640,2617245696,2619342848,2621505536,2623602688,2625765376,2627862528,2630025216,2632122368,2768240640,2770337792,2772500480,2774597632,2776760320,2778857472,2781020160,2783117312,2902458368,2904555520,2906718208,2908815360,2910978048,2913075200,2915237888,2917335040,3036676096,3038773248,3040935936,3043033088,3045195776,3047292928,3049455616,3051552768,3170893824,3172990976,3175153664,3177250816,3179413504,3181510656,3183673344,3185770496,3321888768,3323985920,3326148608,3328245760,3330408448,3332505600,3334668288,3336765440,3456106496,3458203648,3460366336,3462463488,3464626176,3466723328,3468886016,3470983168,3590324224,3592421376,3594584064,3596681216,3598843904,3600941056,3603103744,3605200896,3724541952,3726639104,3728801792,3730898944,3733061632,3735158784,3737321472,3739418624,3875536896,3877634048,3879796736,3881893888,3884056576,3886153728,3888316416,3890413568,4009754624,4011851776,4014014464,4016111616,4018274304,4020371456,4022534144,4024631296,4143972352,4146069504,4148232192,4150329344,4152492032,4154589184,4156751872,4158849024,4278190080,4280287232,4282449920,4284547072,4286709760,4288806912,4290969600,4293066752};
static const unsigned ddMonLo194[256]={255,2303,4351,6399,8703,10751,12799,14847,17151,19199,21247,23295,25599,27647,29695,31743,34047,36095,38143,40191,42495,44543,46591,48639,50943,52991,55039,57087,59391,61439,63487,65535,262399,264447,266495,268543,270847,272895,274943,276991,279295,281343,283391,285439,287743,289791,291839,293887,296191,298239,300287,302335,304639,306687,308735,310783,313087,315135,317183,319231,321535,323583,325631,327679,524543,526591,528639,530687,532991,535039,537087,539135,541439,543487,545535,547583,549887,551935,553983,556031,558335,560383,562431,564479,566783,568831,570879,572927,575231,577279,579327,581375,583679,585727,587775,589823,786687,788735,790783,792831,795135,797183,799231,801279,803583,805631,807679,809727,812031,814079,816127,818175,820479,822527,824575,826623,828927,830975,833023,835071,837375,839423,841471,843519,845823,847871,849919,851967,1048831,1050879,1052927,1054975,1057279,1059327,1061375,1063423,1065727,1067775,1069823,1071871,1074175,1076223,1078271,1080319,1082623,1084671,1086719,1088767,1091071,1093119,1095167,1097215,1099519,1101567,1103615,1105663,1107967,1110015,1112063,1114111,1310975,1313023,1315071,1317119,1319423,1321471,1323519,1325567,1327871,1329919,1331967,1334015,1336319,1338367,1340415,1342463,1344767,1346815,1348863,1350911,1353215,1355263,1357311,1359359,1361663,1363711,1365759,1367807,1370111,1372159,1374207,1376255,1573119,1575167,1577215,1579263,1581567,1583615,1585663,1587711,1590015,1592063,1594111,1596159,1598463,1600511,1602559,1604607,1606911,1608959,1611007,1613055,1615359,1617407,1619455,1621503,1623807,1625855,1627903,1629951,1632255,1634303,1636351,1638399,1835263,1837311,1839359,1841407,1843711,1845759,1847807,1849855,1852159,1854207,1856255,1858303,1860607,1862655,1864703,1866751,1869055,1871103,1873151,1875199,1877503,1879551,1881599,1883647,1885951,1887999,1890047,1892095,1894399,1896447,1898495,1900543};
static __attribute__((noinline)) void ddMonRGBA194_1(uint32_t*restrict out,const unsigned char*restrict src){
 for(unsigned by=0;by<30;by++){uint32_t*row=out+(15-by/2)*2048+(by&1?0:32);for(unsigned bx=0;bx<50;bx++,src+=32){uint32_t*q=row+(bx/2)*64+(bx&1)*16;
 unsigned va=0,vb=0,vc=0,vd=0,lp=0,rp=0;
{unsigned l,r;__builtin_memcpy(&l,src+0,4);__builtin_memcpy(&r,src+4,4);va=(ddMonHi194[src[0]]|ddMonLo194[src[1]]);vb=(ddMonHi194[src[2]]|ddMonLo194[src[3]]);vc=(ddMonHi194[src[4]]|ddMonLo194[src[5]]);vd=(ddMonHi194[src[6]]|ddMonLo194[src[7]]);lp=l;rp=r;q[10]=va;q[11]=vb;q[14]=vc;q[15]=vd;}
{unsigned l,r;__builtin_memcpy(&l,src+8,4);__builtin_memcpy(&r,src+12,4);if(l!=lp||r!=rp){va=(ddMonHi194[src[8]]|ddMonLo194[src[9]]);vb=(ddMonHi194[src[10]]|ddMonLo194[src[11]]);vc=(ddMonHi194[src[12]]|ddMonLo194[src[13]]);vd=(ddMonHi194[src[14]]|ddMonLo194[src[15]]);}lp=l;rp=r;q[8]=va;q[9]=vb;q[12]=vc;q[13]=vd;}
{unsigned l,r;__builtin_memcpy(&l,src+16,4);__builtin_memcpy(&r,src+20,4);if(l!=lp||r!=rp){va=(ddMonHi194[src[16]]|ddMonLo194[src[17]]);vb=(ddMonHi194[src[18]]|ddMonLo194[src[19]]);vc=(ddMonHi194[src[20]]|ddMonLo194[src[21]]);vd=(ddMonHi194[src[22]]|ddMonLo194[src[23]]);}lp=l;rp=r;q[2]=va;q[3]=vb;q[6]=vc;q[7]=vd;}
{unsigned l,r;__builtin_memcpy(&l,src+24,4);__builtin_memcpy(&r,src+28,4);if(l!=lp||r!=rp){va=(ddMonHi194[src[24]]|ddMonLo194[src[25]]);vb=(ddMonHi194[src[26]]|ddMonLo194[src[27]]);vc=(ddMonHi194[src[28]]|ddMonLo194[src[29]]);vd=(ddMonHi194[src[30]]|ddMonLo194[src[31]]);}lp=l;rp=r;q[0]=va;q[1]=vb;q[4]=vc;q[5]=vd;}}}
    // Build one right-edge tile per row, then six identical tiles.
    for(unsigned t=1;t<=15;t++){
        uint32_t *edge=out+t*2048+25*64;
        for(unsigned y=0;y<8;y++){
            unsigned j=ddXyzMorton(0,y);
            uint32_t v=(edge-64)[j+21];
            for(unsigned x=0;x<8;x++)edge[j+ddXyzMorton(x,0)]=v;
        }
        ddReplicateTail(edge,64,448);
    }
    // Source row 119 is local y=0 in tile row 1 after the Y flip.
    for(unsigned t=0;t<32;t++){
        uint32_t *q=out+t*64;
        for(unsigned y=0;y<8;y++){
            unsigned j=ddXyzMorton(0,y);
            for(unsigned x=0;x<8;x++){
                unsigned k=ddXyzMorton(x,0);
                q[j+k]=q[2048+k];
            }
        }
    }
}


extern int ddVisionScreenData194(const void*);
static int upload(unsigned char *dst,const DDImage *im,const DDPalette *pal,unsigned layout){
    if(layout==0x6e4u&&im->fmt==6&&im->data&&im->data==ddPuddleActivePage&&ddPuddleActiveBook==5){ddRoadCopy166(dst,im->data,4u*im->w*im->h);return 1;}
    if(layout==0x4e4u||layout==0x5e4u)return ddPuddleFogUpload(dst,im,(layout>>8)-4u);
    if(layout==0x2e4u||layout==0x3e4u)return ddUploadPuddle565(dst,im,(layout>>8)-2u);
    unsigned w=im->w,h=im->h,f=im->fmt;
    if(layout==0x1e4u){
        // Real PICA L8 (not GX I8). Only the explicitly owned shell
        // reflection can request this cache key. Transparent alpha is not
        // sampled by either admitted GX stage; RGB bytes are identical.
        if(f!=1||!im->data||!w||!h||w>512||h>256||(w&(w-1))||(h&(h-1))||w<8||h<8)return 0;
        memcpy(dst,im->data,(size_t)w*h);return 1;
    }
    if(!w||!h||w>1024||h>1024||!dst||!im->data)return 0;
    unsigned size=ddImageBytes(f,w,h);
    if(!size)return 0;
    if(layout==0xe4&&dd_tile_bytes(f,w,h,size)){if(f!=1||!ddPackI8Fast83(dst,im->data,w,h))dd_pack_tiles(dst,im->data,w,h,f);return 1;}
    unsigned W=extent(w),H=extent(h);
    if(layout==0xe4 && f==14 && ddPaddedCmpr(dst,im->data,w,h,W,H,size))return 1;
    if(f==4 && layout==0xe4u && w==200 && h==120 && size==48000 && dst && !((uintptr_t)dst&3) &&
       !im->assetId && !im->s && !im->t && ((uintptr_t)dst>(uintptr_t)im->data?(uintptr_t)dst-(uintptr_t)im->data>=48000:
       (uintptr_t)im->data-(uintptr_t)dst>=131072) && ddVisionScreenData194(im->data)){
        ddMonRGBA194_1((uint32_t*)dst,im->data);return 1;
    }
    // IA4 titles and dialog glyphs can be rectangular, non-power-of-two.
    // Decode directly in GPU order with replicated right/bottom padding.
    // Avoid the 76,800-byte contiguous intermediate for PRESS START.
    if(f==2&&layout==0xe4u&&size==((w+7)/8)*((h+3)/4)*32u){
        for(unsigned y=0;y<H;y++){
            unsigned sy=y<h?y:h-1,v=H-1-y;
            const unsigned char *src=im->data+(sy/4)*((w+7)/8)*32+(sy&3)*8;
            unsigned row=v/8*W*8+2*(v&1)+4*(v&2)+8*(v&4);
            for(unsigned x=0;x<W;x++){
                unsigned sx=x<w?x:w-1;
                unsigned p=src[sx/8*32+(sx&7)];
                unsigned k=row+x/8*64+(x&1)+2*(x&2)+4*(x&4);
                unsigned char *q=dst+4*k;
                q[0]=(p>>4)*17;q[1]=q[2]=q[3]=(p&15)*17;
            }
        }
        return 1;
    }
    unsigned char *rgba=malloc(4*w*h);
    if(!rgba)return 0;
    if(f==4&&layout==0xe4&&w==200&&h==120&&size==48000&&!((uintptr_t)dst&3)&&
       ((uintptr_t)dst>(uintptr_t)im->data?(uintptr_t)dst-(uintptr_t)im->data>=48000:
                                           (uintptr_t)im->data-(uintptr_t)dst>=131072)){
        ddScreen565_123((uint32_t*)dst,im->data,(uint32_t*)rgba);
        free(rgba);return 1;
    }
#line 135
    int ok=texture_decode(f,w,h,im->data,size,rgba,4*w*h,pal->data,pal->fmt,pal->count);
    if(ok)for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
        unsigned v=H-1-y;
        unsigned index=(v/8*W+x/8*8)*8+(x&1)+2*(v&1)+2*(x&2)+4*(v&2)+4*(x&4)+8*(v&4);
        const unsigned char *p=rgba+4*((y<h?y:h-1)*w+(x<w?x:w-1));
        unsigned char *q=dst+4*index;
        q[0]=p[layout>>6];q[1]=p[layout>>4&3];q[2]=p[layout>>2&3];q[3]=p[layout&3];
    }
    free(rgba);
    return ok;
}
int ddUploadPixels(unsigned char *dst,const DDImage *im,const DDPalette *pal){
    return upload(dst,im,pal,0xe4);
}
typedef struct {
    unsigned layout;
    DDImage im;
    DDPalette pal;
    C3D_Tex tex;
    unsigned char *copy;
    unsigned frame,epoch,bytes;unsigned char qualityLimited;
} Entry;
// The race and all eight result lines share the same GPU submission.
// Keep in-flight textures pinned even when the overlay adds many small icons.
// Many tiny HUD images can exhaust descriptors independently of bytes.
// Keep the normal cache budget, allowing pinned draws to borrow headroom
// only when no completed page remains available for eviction.
enum { TextureSlots=640, CacheBytes=12*1024*1024, FrameBytes=16*1024*1024 };
// Main thread only. One successful beginning-of-frame after GP construction.
// 1 requested, 2 filling, 3 normal GP draws. No asset pointers survive the call.
unsigned ddWarmState123;
static unsigned ddWarmCharge123;
extern void ddWarmGather123(void);
static void ddWarmBegin123(void);
static unsigned ddBudget123(void){
    return ddWarmState123>=2 ? FrameBytes : CacheBytes;
}

static Entry pool[TextureSlots];
static Entry *ddPuddleInvocationEntry;
unsigned ddPuddlePageRefresh,ddPuddlePageNew,ddPuddlePageSameInvocation,ddPuddlePagePinnedSkips,ddPuddlePageRetire;
void ddPuddlePageScopeReset(void){ddPuddleInvocationEntry=NULL;}
static int ddPrivateLayout(unsigned l){return l==0x2e4u||l==0x3e4u||l==0x4e4u||l==0x5e4u||l==0x6e4u;}
static unsigned highWater;
// Only narrows candidate pages. Original mutable copies, LUTs, owner/mip checks,
// first compatible slot and eviction order remain authoritative. 1-based links.
static uint16_t ddTexHeads[256],ddTexNext[TextureSlots];
static unsigned ddBucket(const void *p){
    uintptr_t x=(uintptr_t)p;return ((x>>5)^(x>>13)^(x>>21))&255;
}
static void ddIndexPage(Entry *e){
    uint16_t value=(uint16_t)(1+(e-pool)),*link=&ddTexHeads[ddBucket(e->im.data)];
    while(*link&&*link<value)link=&ddTexNext[*link-1];
    ddTexNext[value-1]=*link;*link=value;
}
static void ddUnindexPage(Entry *e){
    if(!e->im.data)return; // allocation failed before insertion
    uint16_t value=(uint16_t)(1+(e-pool)),*link=&ddTexHeads[ddBucket(e->im.data)];
    while(*link&&*link<value)link=&ddTexNext[*link-1];
    if(*link==value)*link=ddTexNext[value-1];
    ddTexNext[value-1]=0;
}

// Citro3D 1.7.1 inspects the type before binding unit 1, even for NULL.
static C3D_Tex idle,viewSampler[3];
unsigned ddCity178;
#include "mesh.h"
extern const unsigned char *ddCityPage308;
extern unsigned ddRound309;
extern const void *ddCityMesh245;
static int street308(void){
    const DDMesh *mesh=(const DDMesh*)ddCityMesh245;
    return ddCityPage308 && mesh && mesh->groupCount==18 && mesh->vertexCount==14729 &&
        ((const DDMeshGroup*)((const unsigned char*)mesh+mesh->groups))[16].count==288;
}
static unsigned ddSamplerSeen;
static unsigned frame,used;
unsigned ddTextureHits,ddTextureUploads,ddTexturePressure,ddTextureStarved,ddTextureMipReduced;
unsigned ddShellPageClass161[3];
// J70 research candidate. Use the actual public SDK backing, NOT a material-ID shadow.
// Pointer is borrowed only between explicit context / non-mesh / frame boundaries.
// Other passes may mutate its contents; exact comparison reads those live values.
static C3D_TexEnv *ddSdkTev70[6];
static unsigned ddSdkTevMask70;
unsigned ddProjectionSlot73;
extern C3D_BufInfo *ddBufLive75;
unsigned set153;unsigned char seen153[96];
#if !defined(__arm__) || defined(__thumb__) || !defined(__ARM_PCS_VFP)
#error This private implementation requires the pinned ARM11 hard-float ABI.
#endif
_Static_assert(sizeof(C3D_FVec)==16 && sizeof(C3D_FVUnif[0])==1536 && sizeof(C3D_FVUnifDirty[0])==96,"pinned SDK uniform layout");
extern void ddFV153(int id,C3D_FVec v);
__asm__(".pushsection .text.ddFV153, \"ax\", %progbits\n .arm\n .align 2\n .global ddFV153\n .type ddFV153,%function\n ddFV153:\n"
 "ldr ip,=C3D_FVUnif\n add ip,ip,r0,lsl #4\n ldr r1,=set153\n ldr r1,[r1]\n cmp r1,#0\n beq 3f\n cmp r0,#95\n bhi 3f\n"
 "ldr r1,=seen153\n ldrb r2,[r1,r0]\n cmp r2,#0\n beq 2f\n"
 "vmov r2,r3,d0\n ldr r1,[ip]\n cmp r1,r2\n ldreq r1,[ip,#4]\n cmpeq r1,r3\n vmov r2,r3,d1\n ldreq r1,[ip,#8]\n cmpeq r1,r2\n ldreq r1,[ip,#12]\n cmpeq r1,r3\n bxeq lr\n b 3f\n"
 "2: mov r2,#1\n strb r2,[r1,r0]\n"
 "3: vstmia ip,{s0-s3}\n ldr r1,=C3D_FVUnifDirty\n mov r2,#1\n strb r2,[r1,r0]\n bx lr\n .size ddFV153, .-ddFV153\n .ltorg\n .popsection\n");
void ddForgetTev70(void){set153=0;__builtin_memset(seen153,0,sizeof seen153);ddBufLive75=0;ddProjectionSlot73=0;ddSdkTevMask70=0;}
static inline int ddTevEqual70(const C3D_TexEnv *a,const C3D_TexEnv *b){
 _Static_assert(sizeof(C3D_TexEnv)==20 && _Alignof(C3D_TexEnv)>=4,"pinned five-word TEV layout");
 _Pragma("GCC unroll 5")
 for(unsigned i=0;i<5;i++){uint32_t p,q;__builtin_memcpy(&p,(const char*)a+4*i,4);__builtin_memcpy(&q,(const char*)b+4*i,4);if(p!=q)return 0;}
 return 1;
}
__attribute__((noinline)) void ddCommitTev70(int i,C3D_TexEnv *v){
 if((unsigned)i>=6||!v){C3D_SetTexEnv(i,v);return;}
 unsigned bit=1u<<(unsigned)i;
 C3D_TexEnv *dst=(ddSdkTevMask70&bit)?ddSdkTev70[i]:0;
 if(!dst){
  // Inactive SDK context returns NULL. No reusing its slot until GetTexEnv succeeds.
  C3D_SetTexEnv(i,v);ddSdkTev70[i]=C3D_GetTexEnv(i);if(ddSdkTev70[i])ddSdkTevMask70|=bit;return;
 }
 if(!ddTevEqual70(dst,v))C3D_SetTexEnv(i,v);
 // Equal: leave every existing dirty/invalidate flag untouched.
}

unsigned ddMaterialMeshScope70;
/* Up to three slots attached ONLY to the live JUT supervisor. Never evict/release an
   unrelated texture or force a lease: if all busy, old allocation/cap path remains. */
typedef struct{Entry*e;unsigned tag,sampledFrame,submit;}DdMonLease194;
static DdMonLease194 ddMonLeases194[3];
static unsigned char ddMonSlot194[TextureSlots]; /* slot+1, zero for untouched entries */
extern unsigned ddMonOwnerTag194(const void*);
extern unsigned ddMonUseSerial194(unsigned*);
static void ddMonNote194(Entry*e,unsigned tag,unsigned use,int admit){
 unsigned i=e-pool,link=ddMonSlot194[i];if(!tag||!use)return;
 if(link){DdMonLease194*l=ddMonLeases194+link-1;if(l->e==e&&l->tag==tag){l->submit=use;l->sampledFrame=frame;}return;}
 if(!admit)return;
 for(unsigned k=0;k<3;k++){
   DdMonLease194*l=ddMonLeases194+k;
   if(l->e&&l->tag!=tag){ddMonSlot194[l->e-pool]=0;*l=(DdMonLease194){0};}
   if(!l->e){*l=(DdMonLease194){e,tag,frame,use};ddMonSlot194[i]=k+1;return;}
 }
}
static int ddMonReusable194(Entry*e,const DDImage*im,unsigned tag,unsigned done){
 unsigned link=ddMonSlot194[e-pool];if(!link||link>3)return 0;
 DdMonLease194*l=ddMonLeases194+link-1;
 if(!tag||l->e!=e||l->tag!=tag||!l->submit||l->submit>done||
    l->sampledFrame!=e->frame||frame<=e->frame||frame-e->frame<2||!e->copy||
    e->bytes!=179072||e->qualityLimited||e->layout!=0xe4u||e->pal.data||
    e->tex.maxLevel||e->tex.minLevel||e->tex.fmt!=GPU_RGBA8||!e->tex.data||
    e->tex.size!=131072||e->tex.width!=256||e->tex.height!=128||
    ((uintptr_t)e->tex.data&3)||__builtin_memcmp(im,&e->im,sizeof *im))return 0;
 uintptr_t d=(uintptr_t)e->tex.data,s=(uintptr_t)im->data;
 return d>s ? d-s>=48000u : s-d>=131072u;
}

static void release(Entry *);
static void ddTrim123(void){
    if(used<=ddBudget123())return;
    // Before advancing the frame index, release pages not needed by
    // the just completed frame. Never release an in-flight texture.
    for(unsigned i=0;i<highWater && used>ddBudget123();i++){
        Entry *e=pool+i;
        if(e->tex.data && e->frame!=frame && !ddPrivateLayout(e->layout))release(e);
    }
}
#line 220
void ddTextureBegin(void){ddForgetTev70();if(ddCourseTraceEnabled){unsigned n=0,bytes=0;for(unsigned i=0;i<highWater;++i)if(pool[i].tex.data&&pool[i].frame==frame){++n;bytes+=pool[i].bytes;}ddCourseTraceBudget(frame,bytes,n,used);}ddTrim123();++frame;ddWarmBegin123();}
static void release(Entry *e){
    if(!e->tex.data)return;
    if(ddMonSlot194[e-pool]){
     unsigned k=ddMonSlot194[e-pool]-1;ddMonSlot194[e-pool]=0;
     if(k<3&&ddMonLeases194[k].e==e)ddMonLeases194[k]=(DdMonLease194){0};
    }
    if(ddPuddleInvocationEntry==e)ddPuddleInvocationEntry=NULL;
    ddUnindexPage(e);C3D_TexDelete(&e->tex);
    free(e->copy);
    used-=e->bytes;
    memset(e,0,sizeof *e);
}
// Only called on the render owner, after the previous queue fence and
// before issuing any commands for the new frame. Never touch scene data.
static int refreshPages300(int all){
    ddForgetTev70();
    // DD_J285: only unit 0 accepts NULL. Detach every cached page
    // before release, including samplers assigned outside the TEV plan.
    // Use the same permanent neutral texture as the draw path. Do not
    // reclaim any cache pages if memory is too tight to detach safely.
    if(!idle.data){
        C3D_Tex blank={0};
        if(!C3D_TexInit(&blank,8,8,GPU_RGBA8)){
            extern void ddMissedVI284(void);
            ddMissedVI284();
            return 0;
        }
        memset(blank.data,255,256);
        C3D_TexFlush(&blank);
        idle=blank;
    }
    C3D_TexBind(0,NULL);
    C3D_TexBind(1,&idle);
    C3D_TexBind(2,&idle);
    ddSamplerSeen=0;
    for(unsigned i=0;i<highWater;i++){
        Entry *e=pool+i;
        if(e->tex.data && !ddPrivateLayout(e->layout) && (all||e->im.fmt<=3))
            release(e);
    }
    return 1;
}
void ddRefreshUI284(void){(void)refreshPages300(0);}
int ddMenuPages300(void){return refreshPages300(1);}
void ddPuddleRetirePageSet(void){
 ddPuddleInvocationEntry=NULL;
 for(unsigned i=0;i<highWater;i++){Entry*e=pool+i;if(e->tex.data&&ddPrivateLayout(e->layout)&&frame-e->frame>=2u){release(e);++ddPuddlePageRetire;}}
}
void ddTextureExit(void){ddWarmState123=0;ddForgetTev70();
    extern void ddRetireShellScratch(void);ddRetireShellScratch();
    for(unsigned i=0;i<highWater;i++)release(&pool[i]);
    highWater=0;
    ddSamplerSeen=0;
    if(idle.data){C3D_TexDelete(&idle);idle=(C3D_Tex){0};}
}
static Entry *oldest(void){
    Entry *old=NULL;
    for(unsigned i=0;i<highWater;i++){
        Entry *e=pool+i;
        if(!e->tex.data||e->frame==frame)continue;
        if(!old||frame-e->frame>frame-old->frame)old=e;
    }
    return old;
}
// Retry a menu warp allocation only after retiring completed pages.
void *ddMenuAlloc300(void *prior,unsigned bytes){
    void *p=realloc(prior,bytes);
    while(!p){
        Entry *victim=oldest();if(!victim)break;
        release(victim);p=realloc(prior,bytes);
    }
    return p;
}
// Mesh and audio buffers share the linear heap. A texture allocation
// can fail below the cache byte cap. Reclaim only completed frames.
static int initPage(C3D_Tex *tex,unsigned w,unsigned h,GPU_TEXCOLOR type,unsigned levels){
    while(!C3D_TexInitWithParams(tex,NULL,(C3D_TexInitParams){w,h,levels,type,GPU_TEX_2D,false})){
        *tex=(C3D_Tex){0};
        Entry *victim=oldest();
        if(!victim){ddTextureStarved++;{if(ddCourseTraceEnabled)ddCourseTraceFail("linear-alloc",__LINE__);return 0;}}
        release(victim);
        ddTexturePressure++;
    }
    return 1;
}
// The return value only answers equality. Both inputs may be arbitrarily aligned.
#if defined(__arm__) && !defined(__thumb__)
static __attribute__((naked,noinline,used)) unsigned ddAlignedChunkEqual(const unsigned char*a,const unsigned char*b,unsigned chunks){
 __asm__ volatile(
 "push {r4-r10,lr}\n"
 "1: ldmia r0!,{r3-r6}\n"
 "ldmia r1!,{r7-r10}\n"
 "cmp r3,r7\n"
 "cmpeq r4,r8\n"
 "cmpeq r5,r9\n"
 "cmpeq r6,r10\n"
 "bne 2f\n"
 "subs r2,r2,#1\n"
 "bne 1b\n"
 "mov r0,#1\n"
 "pop {r4-r10,pc}\n"
 "2: mov r0,#0\n"
 "pop {r4-r10,pc}\n");
}
#endif
static int ddPageBytesEqual(const void*va,const void*vb,unsigned size){
 const unsigned char*a=va,*b=vb;
#if defined(__arm__) && !defined(__thumb__)
 if(size>=64&&!(((uintptr_t)a|(uintptr_t)b)&3)){unsigned n=size>>4;if(!ddAlignedChunkEqual(a,b,n))return 0;a+=n<<4;b+=n<<4;size&=15;}
#endif
 return !size || !memcmp(a,b,size);
}
// Queue comparisons only need equality. Same byte range, including all padding
// and unused slots. Reuse the page helper's original unaligned/tail fallback.
int ddParticleBytesEqual151(const void*a,const void*b,unsigned n){
 return ddPageBytesEqual(a,b,n);
}
// Replacing a previous-frame animation page of the same footprint does
// not increase either heap. Use address distance as a victim hint only.
// No aliasing, reuse of decoded data, stale sampler, or weakened lifetime.
static __attribute__((noinline)) Entry *ddPeer123(const DDImage *im,unsigned layout,unsigned bytes,unsigned levels,unsigned count){
    Entry *best=NULL;
    uintptr_t dist=UINTPTR_MAX;
    for(unsigned i=0;i<highWater;i++){
        Entry *e=&pool[i];
        if(e->tex.data && (e->qualityLimited || frame-e->frame>1u))return NULL;
        if(!e->tex.data||e->frame!=frame-1u||e->bytes!=bytes||e->layout!=layout||
           e->im.assetId!=im->assetId||e->im.fmt!=im->fmt||e->im.w!=im->w||e->im.h!=im->h||
           e->tex.maxLevel!=levels||e->qualityLimited||e->pal.count!=count)continue;
        uintptr_t a=(uintptr_t)e->im.data,b=(uintptr_t)im->data,d=a>b?a-b:b-a;
        if(d<dist){best=e;dist=d;}
    }
    return best;
}
#line 288
extern const void *ddVisionPending145;
extern void ddVisionRead145(const void*);

// J146: inspect every selected CMPR texel on every admitted mip on a cold miss.
// The validated TEX1 token is immutable and all existing cache keys and pinning
// still apply. GX selector 3 is transparent iff e0<=e1; each selector occupies
// an aligned bit pair, so there are no cross-selector or cross-byte false hits.
static __attribute__((noinline)) int ddOpaque146(const DDImage *im,unsigned layout,unsigned levels){
    unsigned w=im->w,h=im->h;
    if(layout!=0xe4u||!im->assetId||im->fmt!=14||!im->data||
       w<8||h<8||w>1024||h>1024||(w&(w-1))||(h&(h-1))||
       levels>7||(w>>levels)<8||(h>>levels)<8)return 0;
    const unsigned char *p=im->data;
    do{
        unsigned blocks=(w*h)>>4;
        for(unsigned i=0;i<blocks;i++,p+=8){
            unsigned e0=((unsigned)p[0]<<8)|p[1],e1=((unsigned)p[2]<<8)|p[3];
            if(e0<=e1){uint32_t sel;__builtin_memcpy(&sel,p+4,4);
                if(sel&(sel>>1)&0x55555555u)return 0;
            }
        }
        w>>=1;h>>=1;
    }while(levels--);
    return 1;
}
// RGB8 PICA tiles have the same Morton order as RGBA8 but take 3 bytes/pixel.
// Decode four 24-bit colors directly from the original two GX RGB565 endpoints,
// using the very same 5:3 / 3:5 or midpoint truncation as mkdd_cmpr_tiles.
// Pack four selected B,G,R triplets into exactly three aligned words.
static inline __attribute__((always_inline)) uint32_t ddHalf146(uint32_t a,uint32_t b){
#if defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    uint32_t z;__asm__("uhadd8 %0,%1,%2":"=r"(z):"r"(a),"r"(b));return z;
#else
    return (a&b)+(((a^b)&0xfefefefeu)>>1);
#endif
}
static inline __attribute__((always_inline)) void ddFour146(uint32_t *d,uint32_t a,uint32_t b,uint32_t c,uint32_t e){
    d[0]=a|(b<<24);d[1]=(b>>8)|(c<<16);d[2]=(c>>16)|(e<<8);
}
#if defined(__arm__) && !defined(__thumb__)
static inline __attribute__((always_inline)) void ddRow146(uint32_t*q,const unsigned char*s,const uint32_t*p){
    __asm__ volatile(
      "ldrb r4,[%1,#1]\n ldrb r5,[%1]\n"
      "and r0,r4,#192\n ldr r0,[%2,r0,lsr #4]\n and r1,r4,#48\n ldr r1,[%2,r1,lsr #2]\n"
      "and r2,r5,#192\n ldr r2,[%2,r2,lsr #4]\n and r3,r5,#48\n ldr r3,[%2,r3,lsr #2]\n"
      "lsl r3,r3,#8\n orr r3,r3,r2,lsr #16\n lsl r2,r2,#16\n orr r2,r2,r1,lsr #8\n orr r1,r0,r1,lsl #24\n"
      "stmia %0!,{r1,r2,r3}\n"
      "and r0,r4,#12\n ldr r0,[%2,r0]\n and r1,r4,#3\n ldr r1,[%2,r1,lsl #2]\n"
      "and r2,r5,#12\n ldr r2,[%2,r2]\n and r3,r5,#3\n ldr r3,[%2,r3,lsl #2]\n"
      "lsl r3,r3,#8\n orr r3,r3,r2,lsr #16\n lsl r2,r2,#16\n orr r2,r2,r1,lsr #8\n orr r1,r0,r1,lsl #24\n"
      "stmia %0,{r1,r2,r3}"
      :"+&r"(q):"r"(s),"r"(p):"r0","r1","r2","r3","r4","r5","memory");
}
#endif

static const uint32_t ddPalHi146[256]={0x000000u,0x002000u,0x004100u,0x006100u,0x008200u,0x00a200u,0x00c300u,0x00e300u,0x080000u,0x082000u,0x084100u,0x086100u,0x088200u,0x08a200u,0x08c300u,0x08e300u,0x100000u,0x102000u,0x104100u,0x106100u,0x108200u,0x10a200u,0x10c300u,0x10e300u,0x180000u,0x182000u,0x184100u,0x186100u,0x188200u,0x18a200u,0x18c300u,0x18e300u,0x210000u,0x212000u,0x214100u,0x216100u,0x218200u,0x21a200u,0x21c300u,0x21e300u,0x290000u,0x292000u,0x294100u,0x296100u,0x298200u,0x29a200u,0x29c300u,0x29e300u,0x310000u,0x312000u,0x314100u,0x316100u,0x318200u,0x31a200u,0x31c300u,0x31e300u,0x390000u,0x392000u,0x394100u,0x396100u,0x398200u,0x39a200u,0x39c300u,0x39e300u,0x420000u,0x422000u,0x424100u,0x426100u,0x428200u,0x42a200u,0x42c300u,0x42e300u,0x4a0000u,0x4a2000u,0x4a4100u,0x4a6100u,0x4a8200u,0x4aa200u,0x4ac300u,0x4ae300u,0x520000u,0x522000u,0x524100u,0x526100u,0x528200u,0x52a200u,0x52c300u,0x52e300u,0x5a0000u,0x5a2000u,0x5a4100u,0x5a6100u,0x5a8200u,0x5aa200u,0x5ac300u,0x5ae300u,0x630000u,0x632000u,0x634100u,0x636100u,0x638200u,0x63a200u,0x63c300u,0x63e300u,0x6b0000u,0x6b2000u,0x6b4100u,0x6b6100u,0x6b8200u,0x6ba200u,0x6bc300u,0x6be300u,0x730000u,0x732000u,0x734100u,0x736100u,0x738200u,0x73a200u,0x73c300u,0x73e300u,0x7b0000u,0x7b2000u,0x7b4100u,0x7b6100u,0x7b8200u,0x7ba200u,0x7bc300u,0x7be300u,0x840000u,0x842000u,0x844100u,0x846100u,0x848200u,0x84a200u,0x84c300u,0x84e300u,0x8c0000u,0x8c2000u,0x8c4100u,0x8c6100u,0x8c8200u,0x8ca200u,0x8cc300u,0x8ce300u,0x940000u,0x942000u,0x944100u,0x946100u,0x948200u,0x94a200u,0x94c300u,0x94e300u,0x9c0000u,0x9c2000u,0x9c4100u,0x9c6100u,0x9c8200u,0x9ca200u,0x9cc300u,0x9ce300u,0xa50000u,0xa52000u,0xa54100u,0xa56100u,0xa58200u,0xa5a200u,0xa5c300u,0xa5e300u,0xad0000u,0xad2000u,0xad4100u,0xad6100u,0xad8200u,0xada200u,0xadc300u,0xade300u,0xb50000u,0xb52000u,0xb54100u,0xb56100u,0xb58200u,0xb5a200u,0xb5c300u,0xb5e300u,0xbd0000u,0xbd2000u,0xbd4100u,0xbd6100u,0xbd8200u,0xbda200u,0xbdc300u,0xbde300u,0xc60000u,0xc62000u,0xc64100u,0xc66100u,0xc68200u,0xc6a200u,0xc6c300u,0xc6e300u,0xce0000u,0xce2000u,0xce4100u,0xce6100u,0xce8200u,0xcea200u,0xcec300u,0xcee300u,0xd60000u,0xd62000u,0xd64100u,0xd66100u,0xd68200u,0xd6a200u,0xd6c300u,0xd6e300u,0xde0000u,0xde2000u,0xde4100u,0xde6100u,0xde8200u,0xdea200u,0xdec300u,0xdee300u,0xe70000u,0xe72000u,0xe74100u,0xe76100u,0xe78200u,0xe7a200u,0xe7c300u,0xe7e300u,0xef0000u,0xef2000u,0xef4100u,0xef6100u,0xef8200u,0xefa200u,0xefc300u,0xefe300u,0xf70000u,0xf72000u,0xf74100u,0xf76100u,0xf78200u,0xf7a200u,0xf7c300u,0xf7e300u,0xff0000u,0xff2000u,0xff4100u,0xff6100u,0xff8200u,0xffa200u,0xffc300u,0xffe300u},ddPalLo146[256]={0x000000u,0x000008u,0x000010u,0x000018u,0x000021u,0x000029u,0x000031u,0x000039u,0x000042u,0x00004au,0x000052u,0x00005au,0x000063u,0x00006bu,0x000073u,0x00007bu,0x000084u,0x00008cu,0x000094u,0x00009cu,0x0000a5u,0x0000adu,0x0000b5u,0x0000bdu,0x0000c6u,0x0000ceu,0x0000d6u,0x0000deu,0x0000e7u,0x0000efu,0x0000f7u,0x0000ffu,0x000400u,0x000408u,0x000410u,0x000418u,0x000421u,0x000429u,0x000431u,0x000439u,0x000442u,0x00044au,0x000452u,0x00045au,0x000463u,0x00046bu,0x000473u,0x00047bu,0x000484u,0x00048cu,0x000494u,0x00049cu,0x0004a5u,0x0004adu,0x0004b5u,0x0004bdu,0x0004c6u,0x0004ceu,0x0004d6u,0x0004deu,0x0004e7u,0x0004efu,0x0004f7u,0x0004ffu,0x000800u,0x000808u,0x000810u,0x000818u,0x000821u,0x000829u,0x000831u,0x000839u,0x000842u,0x00084au,0x000852u,0x00085au,0x000863u,0x00086bu,0x000873u,0x00087bu,0x000884u,0x00088cu,0x000894u,0x00089cu,0x0008a5u,0x0008adu,0x0008b5u,0x0008bdu,0x0008c6u,0x0008ceu,0x0008d6u,0x0008deu,0x0008e7u,0x0008efu,0x0008f7u,0x0008ffu,0x000c00u,0x000c08u,0x000c10u,0x000c18u,0x000c21u,0x000c29u,0x000c31u,0x000c39u,0x000c42u,0x000c4au,0x000c52u,0x000c5au,0x000c63u,0x000c6bu,0x000c73u,0x000c7bu,0x000c84u,0x000c8cu,0x000c94u,0x000c9cu,0x000ca5u,0x000cadu,0x000cb5u,0x000cbdu,0x000cc6u,0x000cceu,0x000cd6u,0x000cdeu,0x000ce7u,0x000cefu,0x000cf7u,0x000cffu,0x001000u,0x001008u,0x001010u,0x001018u,0x001021u,0x001029u,0x001031u,0x001039u,0x001042u,0x00104au,0x001052u,0x00105au,0x001063u,0x00106bu,0x001073u,0x00107bu,0x001084u,0x00108cu,0x001094u,0x00109cu,0x0010a5u,0x0010adu,0x0010b5u,0x0010bdu,0x0010c6u,0x0010ceu,0x0010d6u,0x0010deu,0x0010e7u,0x0010efu,0x0010f7u,0x0010ffu,0x001400u,0x001408u,0x001410u,0x001418u,0x001421u,0x001429u,0x001431u,0x001439u,0x001442u,0x00144au,0x001452u,0x00145au,0x001463u,0x00146bu,0x001473u,0x00147bu,0x001484u,0x00148cu,0x001494u,0x00149cu,0x0014a5u,0x0014adu,0x0014b5u,0x0014bdu,0x0014c6u,0x0014ceu,0x0014d6u,0x0014deu,0x0014e7u,0x0014efu,0x0014f7u,0x0014ffu,0x001800u,0x001808u,0x001810u,0x001818u,0x001821u,0x001829u,0x001831u,0x001839u,0x001842u,0x00184au,0x001852u,0x00185au,0x001863u,0x00186bu,0x001873u,0x00187bu,0x001884u,0x00188cu,0x001894u,0x00189cu,0x0018a5u,0x0018adu,0x0018b5u,0x0018bdu,0x0018c6u,0x0018ceu,0x0018d6u,0x0018deu,0x0018e7u,0x0018efu,0x0018f7u,0x0018ffu,0x001c00u,0x001c08u,0x001c10u,0x001c18u,0x001c21u,0x001c29u,0x001c31u,0x001c39u,0x001c42u,0x001c4au,0x001c52u,0x001c5au,0x001c63u,0x001c6bu,0x001c73u,0x001c7bu,0x001c84u,0x001c8cu,0x001c94u,0x001c9cu,0x001ca5u,0x001cadu,0x001cb5u,0x001cbdu,0x001cc6u,0x001cceu,0x001cd6u,0x001cdeu,0x001ce7u,0x001cefu,0x001cf7u,0x001cffu};
static __attribute__((noipa)) int ddOpaqueUpload146(unsigned char *dst,const DDImage *im){
    unsigned w=im->w,h=im->h;const unsigned char*src=im->data;
    for(unsigned top=h;top;top-=8){
        uint32_t *to=(uint32_t*)(dst+(top-8)*w*3);
        for(unsigned x=0;x<w;x+=8,to+=48)for(unsigned blk=0;blk<4;blk++,src+=8){
            unsigned e0=((unsigned)src[0]<<8)|src[1],e1=((unsigned)src[2]<<8)|src[3];
            uint32_t p[4]={ddPalHi146[src[0]]|ddPalLo146[src[1]],ddPalHi146[src[2]]|ddPalLo146[src[3]]};
            // H(a,b)=floor((a+b)/2) independently per byte. For integer x,
            // H(x,floor(y)) equals floor((x+y)/2), so nested halving gives
            // exact floor((5*a+3*b)/8) and floor((3*a+5*b)/8), with no
            // cross-channel carry or CPU FP. Confirm all 65,536 byte pairs.
            uint32_t mid=ddHalf146(p[0],p[1]);
            if(e0>e1){p[2]=ddHalf146(p[0],ddHalf146(p[1],mid));
                      p[3]=ddHalf146(p[1],ddHalf146(p[0],mid));}
            else p[2]=p[3]=mid;
            uint32_t*q=to+12*(blk^2);
            #pragma GCC unroll 2
            for(unsigned pair=0;pair<2;pair++,q+=6){
#if defined(__arm__) && !defined(__thumb__)
                ddRow146(q,src+6-2*pair,p);
#else
                unsigned a=src[7-2*pair],b=src[6-2*pair];
                ddFour146(q,p[a>>6],p[(a>>4)&3],p[b>>6],p[(b>>4)&3]);
                ddFour146(q+3,p[(a>>2)&3],p[a&3],p[(b>>2)&3],p[b&3]);
#endif
            }
        }
    }
    return 1;
}

// J233: page selection on a cold miss only. The GX data and UV domain
// stay intact. Hashes select quality only, never ownership or byte length.
static __attribute__((noinline)) unsigned ddClass233(const DDImage*im,unsigned bytes){
    if(bytes<4)return 2;
    unsigned v=im->w*65537u+im->h+im->fmt*7919u;
    for(unsigned k=0;k<32;k++){
        unsigned u;
        __builtin_memcpy(&u,im->data+4*((k*31337u)%(bytes/4)),4);
        v=(v^u)*16777619u;
    }
    switch(v){
    case 0x000c69e6u:return 2;
case 0x007de69cu:return 2;
case 0x008a02afu:return 2;
case 0x00d530a3u:return 2;
case 0x0187bb22u:return 2;
case 0x02ab3fa2u:return 2;
case 0x04860836u:return 2;
case 0x0733a29au:return 2;
case 0x08f19218u:return 2;
case 0x09aaaa81u:return 1;
case 0x0aa935d7u:return 2;
case 0x0b4eed3du:return 2;
case 0x0b7e886bu:return 2;
case 0x0b818921u:return 2;
case 0x0c46d8dfu:return 2;
case 0x0dab6d58u:return 2;
case 0x10487d36u:return 2;
case 0x10994c96u:return 1;
case 0x16e4131fu:return 2;
case 0x184b6108u:return 1;
case 0x1a4a76b5u:return 2;
case 0x1bcc0eadu:return 2;
case 0x1c871543u:return 1;
case 0x1d27f01eu:return 2;
case 0x1f192ed1u:return 2;
case 0x1f1c83a1u:return 2;
case 0x204ebe76u:return 2;
case 0x208cfe7bu:return 2;
case 0x2193083au:return 2;
case 0x230b2403u:return 2;
case 0x25e04fc5u:return 2;
case 0x26be96d3u:return 2;
case 0x284bf788u:return 2;
case 0x2ae3defdu:return 1;
case 0x2c047957u:return 2;
case 0x2c8e18efu:return 2;
case 0x2cb271c7u:return 2;
case 0x2e800e73u:return 2;
case 0x2ff2901du:return 2;
case 0x2ff4392fu:return 2;
case 0x336d1d0du:return 2;
case 0x33fce0acu:return 2;
case 0x3411d3adu:return 2;
case 0x34621bd6u:return 2;
case 0x35b4ab13u:return 1;
case 0x3ae3e842u:return 2;
case 0x3b89e219u:return 2;
case 0x3b924022u:return 2;
case 0x3d2f8988u:return 2;
case 0x3dcde8ffu:return 2;
case 0x3e68f1feu:return 2;
case 0x3eb289d3u:return 2;
case 0x3eff40d7u:return 2;
case 0x3f571e57u:return 2;
case 0x4123d5a8u:return 2;
case 0x42df4570u:return 2;
case 0x4345ded5u:return 2;
case 0x43b25758u:return 2;
case 0x44a0c1bcu:return 2;
case 0x47df5b3du:return 2;
case 0x4868623eu:return 2;
case 0x48dc04acu:return 1;
case 0x4b95549fu:return 2;
case 0x4d4cc723u:return 1;
case 0x4e501bdcu:return 2;
case 0x4e8de2dfu:return 2;
case 0x500f5451u:return 2;
case 0x5063bc71u:return 2;
case 0x5146de3du:return 2;
case 0x5187e1c5u:return 2;
case 0x51e3cbc8u:return 2;
case 0x55acbd9bu:return 2;
case 0x56364678u:return 2;
case 0x56e0f1a1u:return 2;
case 0x57e6abd3u:return 2;
case 0x5f322de1u:return 2;
case 0x609bf5b4u:return 2;
case 0x609e9aedu:return 1;
case 0x61fd7e0bu:return 2;
case 0x62fe5934u:return 1;
case 0x6448f6e2u:return 2;
case 0x66dac88bu:return 2;
case 0x66ea00d7u:return 2;
case 0x68d06bb9u:return 2;
case 0x69036c0au:return 2;
case 0x6aca1559u:return 2;
case 0x6b38b5c0u:return 2;
case 0x6bc13ebau:return 2;
case 0x6c83414bu:return 2;
case 0x6f9900acu:return 2;
case 0x71b07debu:return 1;
case 0x7280d04du:return 1;
case 0x7394c52cu:return 2;
case 0x75995d6fu:return 2;
case 0x7726bc7fu:return 2;
case 0x784deb63u:return 1;
case 0x794a1f53u:return 2;
case 0x7be56940u:return 2;
case 0x7cd3e754u:return 2;
case 0x7d37871cu:return 2;
case 0x7d733812u:return 2;
case 0x7f64451cu:return 2;
case 0x815d9708u:return 2;
case 0x8191c9ddu:return 2;
case 0x82b0be47u:return 2;
case 0x83245a2fu:return 2;
case 0x8720ebc6u:return 2;
case 0x87499e49u:return 2;
case 0x87f410e0u:return 2;
case 0x884baeacu:return 1;
case 0x88e1a9efu:return 2;
case 0x8a4ae91du:return 2;
case 0x8a635972u:return 2;
case 0x8b786906u:return 2;
case 0x8c50de1fu:return 1;
case 0x8d015793u:return 2;
case 0x8e1c79f2u:return 2;
case 0x90190e43u:return 2;
case 0x901b3d52u:return 2;
case 0x93391b9fu:return 2;
case 0x93e89e6bu:return 1;
case 0x98903c42u:return 2;
case 0x98c2e0acu:return 2;
case 0x9934aeaau:return 2;
case 0x99c61050u:return 2;
case 0x9a24a1fau:return 2;
case 0x9af33c51u:return 2;
case 0x9b08cf08u:return 2;
case 0x9d38e4c7u:return 2;
case 0x9e5ef5d2u:return 2;
case 0x9ebc3a17u:return 2;
case 0x9f8cac63u:return 2;
case 0x9fedb15eu:return 2;
case 0xa1560909u:return 2;
case 0xa1d0b572u:return 2;
case 0xa22b0536u:return 2;
case 0xa268c3f9u:return 2;
case 0xa26e6e58u:return 2;
case 0xa310e0f4u:return 2;
case 0xa31af568u:return 2;
case 0xa557f45cu:return 1;
case 0xa56346a1u:return 2;
case 0xab25c27bu:return 2;
case 0xad338dd0u:return 2;
case 0xad816a3bu:return 2;
case 0xaf557f17u:return 2;
case 0xb017564cu:return 2;
case 0xb066ae49u:return 2;
case 0xb142b950u:return 2;
case 0xb153a2c3u:return 2;
case 0xb2b0cb1fu:return 2;
case 0xb2b62209u:return 2;
case 0xb2ddd917u:return 2;
case 0xb2ef6c16u:return 2;
case 0xb4030cd4u:return 2;
case 0xb49775f2u:return 2;
case 0xb7555cfeu:return 2;
case 0xb93ecb83u:return 2;
case 0xb9c07ce2u:return 2;
case 0xbb5ce0a5u:return 2;
case 0xbbf4fee8u:return 2;
case 0xbc948100u:return 1;
case 0xbebce7eau:return 2;
case 0xc01f3b16u:return 2;
case 0xc5be9097u:return 2;
case 0xc757c58au:return 2;
case 0xc87846b5u:return 1;
case 0xca5b8fcfu:return 2;
case 0xca9cd5ebu:return 2;
case 0xcaf2d16cu:return 2;
case 0xcaf3a49au:return 2;
case 0xcbc11bbeu:return 2;
case 0xcbdfe6a5u:return 2;
case 0xcbffd291u:return 2;
case 0xcd4b90d0u:return 2;
case 0xcdff33a3u:return 1;
case 0xd09c02e2u:return 2;
case 0xd1b9e842u:return 2;
case 0xd20e3313u:return 2;
case 0xd2e5ac64u:return 1;
case 0xd39acb71u:return 2;
case 0xd577e0c7u:return 2;
case 0xd80c40e5u:return 2;
case 0xdaac469eu:return 2;
case 0xdbb1442du:return 2;
case 0xdc84066eu:return 1;
case 0xdd938522u:return 2;
case 0xdded1af9u:return 2;
case 0xdfdc926fu:return 2;
case 0xe1b7aaf4u:return 2;
case 0xe22ff8d0u:return 1;
case 0xe324e8b4u:return 2;
case 0xe393401eu:return 2;
case 0xe4cca4f1u:return 2;
case 0xe4d4a12fu:return 2;
case 0xe5bbeb74u:return 2;
case 0xe78a004fu:return 2;
case 0xe90680d6u:return 2;
case 0xe9c436eau:return 2;
case 0xea41b604u:return 2;
case 0xebeee8d7u:return 2;
case 0xec3ce27bu:return 2;
case 0xece67554u:return 2;
case 0xee9bd64bu:return 2;
case 0xef8fbb90u:return 2;
case 0xf3d50aa2u:return 2;
case 0xf63d825du:return 1;
case 0xf8d1d9cau:return 2;
case 0xf94d7025u:return 1;
case 0xf998b17au:return 2;
case 0xf9d27b41u:return 2;
case 0xfb4a9676u:return 2;
case 0xfc05e041u:return 2;
case 0xfc4008f2u:return 2;
case 0xfcb38b3fu:return 2;

    default:return 0;
    }
}
// A cold upload may shrink only a page owned by the live track or sky.
typedef struct {uintptr_t base; unsigned bytes,owner;} CoursePage237;
static CoursePage237 maps237[2];
void ddClearMaps237(void){__builtin_memset(maps237,0,sizeof maps237);}
void ddPage237(unsigned slot,const void*src,long bytes,unsigned owner){
    if(slot>=2)return;
    maps237[slot]=(CoursePage237){0};
    if(!src||bytes<32||!owner||owner>65535u)return;
    maps237[slot]=(CoursePage237){(uintptr_t)src,(unsigned)bytes,owner};
}
static int isCourse237(const DDImage*im,unsigned bytes){
    if(!im->assetId||!bytes)return 0;
    for(unsigned i=0;i<2;i++){
        const CoursePage237 *s=maps237+i;
        uintptr_t p=(uintptr_t)im->data;
        if(s->owner==im->assetId&&p>=s->base&&bytes<=s->bytes&&p-s->base<=s->bytes-bytes)
            return 1;
    }
    return 0;
}
static __attribute__((noinline)) int ddSize233(const DDImage*im,unsigned layout,unsigned *W,unsigned *H){
    unsigned w=im->w,h=im->h;
    // Keep copy targets, live indirect pages, and private tiled buffers.
    if(layout>255u||w!=*W||h!=*H||(!im->assetId&&im->data==ddPuddleActivePage)||
       (w<=8&&h<=8))return 0;
    unsigned bytes=ddImageBytes(im->fmt,w,h);
    if(!isCourse237(im,bytes))return 0;
    unsigned kind=ddClass233(im,bytes);
    if(kind==2)return 0;
    unsigned cap=kind==1?64:1024;
    *W=w>2*cap?cap:w>8?w/2:8;
    *H=h>2*cap?cap:h>8?h/2:8;
    extern unsigned ddCourseStyle245;
    if(ddCourseStyle245){
        if(*W>8)*W/=2;
        if(*H>8)*H/=2;
    }
    return 1;
}
// A stripe always starts at a whole GX tile row. No full-size RGBA copy.
static __attribute__((noinline)) int ddShrink233(unsigned char*dst,const DDImage*im,const DDPalette*pal,
        unsigned layout,unsigned W,unsigned H,unsigned bpp){
    unsigned f=im->fmt,w=im->w,h=im->h;
    if(!W||!H||w%W||h%H||W<8||H<8||w>1024||h>1024||layout>255u)return 0;
    unsigned dx=w/W,dy=h/H,span=dy<8?8:dy,n=dx*dy;
    if(!n||(n&(n-1))||h%span)return 0;
    unsigned shift=__builtin_ctz(n),ys=__builtin_ctz(dy);
    unsigned stride=ddImageBytes(f,w,span),capacity=4*w*span;
    if(!stride||stride*(h/span)!=ddImageBytes(f,w,h))return 0;
    unsigned char *stripe=(unsigned char*)malloc(capacity);
    if(!stripe)return 0;
    for(unsigned sy=0;sy<h;sy+=span){
        if(!texture_decode(f,w,span,im->data+sy/span*stride,stride,stripe,capacity,pal->data,pal->fmt,pal->count)){
            free(stripe);return 0;
        }
        for(unsigned y=0;y<span;y+=dy)for(unsigned x=0;x<W;x++){
            unsigned sum[4]={0,0,0,0};
            for(unsigned j=y;j<y+dy;j++){
                const unsigned char *p=stripe+(j*w+x*dx)*4;
                for(unsigned i=0;i<dx;i++,p+=4){
                    sum[0]+=p[0];sum[1]+=p[1];sum[2]+=p[2];sum[3]+=p[3];
                }
            }
            unsigned char c[4];
            for(unsigned i=0;i<4;i++)c[i]=(sum[i]+n/2)>>shift;
            unsigned v=H-1-((sy+y)>>ys);
            unsigned index=((v/8)*W+(x&~7u))*8+ddXyzMorton(x&7,v&7);
            unsigned char *q=dst+index*bpp;
            if(bpp==1)q[0]=(c[0]&0xf0)|(c[3]>>4);
            else if(bpp==2&&f==4){
                unsigned z=((c[0]>>3)<<11)|((c[1]>>2)<<5)|(c[2]>>3);
                q[0]=z;q[1]=z>>8;
            }else if(bpp==2){q[0]=c[3];q[1]=c[0];}
            else {q[0]=c[layout>>6];q[1]=c[layout>>4&3];q[2]=c[layout>>2&3];q[3]=c[layout&3];}
        }
    }
    free(stripe);return 1;
}
// DD_WATER304. Cold misses only. Two repeating intensity maps, checked
// against the level-zero data, never the displacement page or a puddle.
// Do not read through the end of a page to obtain authored mip levels.
static __attribute__((noinline)) unsigned seaLevels304(const DDImage *im,unsigned W){
    if(im->s!=1||im->t!=1||im->w!=im->h||(im->w!=128&&im->w!=256))return 0;
    const unsigned char *d=im->data;
    if(im->w==256){
        if(memcmp(d,"\x54\x22\x22\x22",4)||memcmp(d+16384,"\0\0\0\0",4)||
           memcmp(d+32764,"\0\0\x11\x24",4))return 0;
    }else if(memcmp(d,"\x30\x01\x25\x46",4)||memcmp(d+4096,"\x10\0\0\0",4)||
             memcmp(d+8188,"\x64\x52\x10\x03",4))return 0;
    return W>=128?4:W>=64?3:W>=32?2:W>=16?1:0;
}
// DD_ROAD307. CMPR fingerprints checked on the immutable 64 and 256 pages.
// The course asset pool contains signs and dash pads as well.
static int road307(const DDImage *im){
    if(im->s!=1||im->t!=1||im->w!=im->h)return 0;
    const unsigned char *b=im->data;
    if(im->w==64)return !memcmp(b,"\x8c\x30\x7b\xef\xbe\xdf\xd3\xb3",8)
        &&!memcmp(b+1024,"\x84\x0f\x7b\xae\xb0\xa2\x40\xb0",8)
        &&!memcmp(b+2040,"\x8c\x30\x7b\xce\x8e\x3b\x9a\x53",8);
    return im->w==256&&!memcmp(b,"\xef\x75\xef\x54\x0a\x62\x6a\x40",8)
        &&!memcmp(b+16384,"\xef\x79\xef\x78\x00\x80\x80\x80",8)
        &&!memcmp(b+32760,"\xef\x74\xef\x54\x00\x00\x08\x00",8);
}
// Immutable page tails only. The key includes the exact packed source and
// the lowered resolution. No lookups in the hot texture-cache hit path.
static __attribute__((noinline)) const unsigned char *floor307(const DDImage* im,
        unsigned size,unsigned W,unsigned H,unsigned *levels){
    const unsigned char *p=ddAssets307[59];
    if(!p||im->s!=1||im->t!=1||size<32||W<16||H<16)return NULL;
    unsigned n;__builtin_memcpy(&n,p,4);
    p+=4;
    const unsigned char *data=p+40*n,*src=im->data;
    const unsigned key=im->w|(im->h<<16),dim=W|(H<<16);
    for(unsigned i=0;i<n;i++,p+=40){
        unsigned k,d;__builtin_memcpy(&k,p,4);__builtin_memcpy(&d,p+4,4);
        if(key!=k||dim!=d||__builtin_memcmp(p+8,src,8)||
            __builtin_memcmp(p+16,src+size/2,8)||__builtin_memcmp(p+24,src+size-4,4))continue;
        unsigned sum=2166136261u,expect,off,lv;
        __builtin_memcpy(&expect,p+28,4);
        for(unsigned j=0;j<size;j+=4){unsigned a;__builtin_memcpy(&a,src+j,4);sum=(sum^a)*16777619u;}
        if(sum!=expect)continue;
        __builtin_memcpy(&off,p+32,4);__builtin_memcpy(&lv,p+36,4);
        *levels=lv;
        return data+off;
    }
    return NULL;
}
static const unsigned char *mip307(unsigned kind,unsigned w){
        switch(kind*512+w){
        case 128:return ddAssets307[46];
        case 32:return ddAssets307[47];
        case 64:return ddAssets307[48];
        case 768:return ddAssets307[49];
        case 544:return ddAssets307[50];
        case 576:return ddAssets307[51];
        case 1040:return ddAssets307[52];
        case 1056:return ddAssets307[53];
        case 1088:return ddAssets307[54];
        case 1664:return ddAssets307[55];
        case 1792:return ddAssets307[56];
        case 1600:return ddAssets307[57];
        default:return 0;
        }
    }
    static Entry *lookup(const DDImage *im,unsigned layout){
    if(__builtin_expect(ddVisionPending145!=0,0) && im && im->data==ddVisionPending145)ddVisionRead145(im->data);
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // A143 immutable, fully resident asset. The first indexed entry has
    // already passed format, extent, wrap and mip validation at insertion.
    // Require all eight words including owner generation. No saved pointers.
    // Exclude palette lookups, dynamic pages, private layouts, and reduced
    // mip chains. Only exact integer LOD highs may omit the FP conversion.
    if(layout==0xe4u && im->assetId && (im->fmt<8 || im->fmt>10)){
        unsigned link=ddTexHeads[ddBucket(im->data)];
        if(link){
            Entry *e=pool+(link-1);
            unsigned hi143;__builtin_memcpy(&hi143,&im->high,4);
            int exact143=!(im->mip&1) || hi143==0 || hi143==0x40000000u ||
                         hi143==0x40400000u || hi143==0x40800000u || hi143==0x40a00000u;
            if(e->layout==layout && !e->qualityLimited && exact143){
                _Static_assert(sizeof(DDImage)==32,"image descriptor");
                unsigned j=0;
                #pragma GCC unroll 8
                for(;j<8;j++){
                    unsigned a,b;
                    __builtin_memcpy(&a,(const char*)im+j*4,4);
                    __builtin_memcpy(&b,(const char*)&e->im+j*4,4);
                    if(a!=b)break;
                }
                if(j==8){
                    e->frame=frame;e->epoch=ddTextures.epoch;ddTextureHits++;
                    return e;
                }
            }
        }
    }
#endif
    unsigned w=im->w,h=im->h,f=im->fmt;
    if(!im->data||!w||!h||w>1024||h>1024||im->s>2||im->t>2)return NULL;
    unsigned W=extent(w),H=extent(h),size=ddImageBytes(f,w,h);
    if(!size||(W!=w&&im->s)||(H!=h&&im->t)){if(ddCourseTraceEnabled)ddCourseTraceFail("nonpower-repeat-or-fmt",__LINE__);return NULL;}
    DDPalette pal={0};
    if(f>=8&&f<=10){
        if(im->slot>=20)return NULL;
        pal=ddTextures.lut[im->slot];
        if(!pal.data||pal.fmt>2||!pal.count||pal.count>16384)return NULL;
    }
    unsigned levels=0; // Default remains single level.
    const int pdDynamic=layout>=0x2e4u&&ddPrivateLayout(layout)&&ddPuddleActiveBook&&im->data==ddPuddleActivePage&&
        !im->assetId&&!levels&&!pal.data&&!im->s&&!im->t&&!im->min&&!im->mag&&im->slot==255;
    unsigned lut=pal.count*2;
    Entry *slot=NULL,*reuse194=NULL;unsigned done194=0,use194=0,tag194=0;
    if(layout==0xe4u && w==200&&h==120&&f==4&&!levels&&!pal.data&&!im->assetId&&
       !im->s&&!im->t&&im->min<=1&&im->mag<=1&&!(im->mip&1)&&!((uintptr_t)im->data&3)){
      tag194=ddMonOwnerTag194(im->data);if(tag194)use194=ddMonUseSerial194(&done194);
    }
    for(unsigned link=ddTexHeads[ddBucket(im->data)];link;link=ddTexNext[link-1]){
        Entry *e=pool+(link-1);
        if(e->layout!=layout||e->im.data!=im->data||e->im.w!=w||e->im.h!=h||e->im.fmt!=f||
           (e->tex.maxLevel<levels&&!(e->qualityLimited&&(e->frame==frame||used>=CacheBytes)))||
           e->pal.fmt!=pal.fmt||e->pal.count!=pal.count||e->pal.data!=pal.data)continue;
        if(pdDynamic){
            /* No pointer-only hits across draws. Within one scope the CPU input is immutable until
               drawMesh returns. Every eligible older page gets a full rebuild+flush even if the pointer matches. */
            if(e==ddPuddleInvocationEntry&&e->frame==frame){++ddPuddlePageSameInvocation;++ddTextureHits;return e;}
            if(frame-e->frame<2u){++ddPuddlePagePinnedSkips;continue;}
            if(e->copy||e->tex.maxLevel||e->im.assetId||e->im.s||e->im.t||e->im.min||e->im.mag)continue;
            if(!upload(e->tex.data,im,&pal,layout)){if(ddCourseTraceEnabled)ddCourseTraceFail("puddle-refresh-format",__LINE__);return NULL;}
            C3D_TexFlush(&e->tex);e->frame=frame;e->epoch=ddTextures.epoch;e->im=*im;ddPuddleInvocationEntry=e;++ddPuddlePageRefresh;++ddTextureUploads;return e;
        }
        int refresh=e->frame!=frame||e->epoch!=ddTextures.epoch;
        // Never reuse an immutable page by address alone: a new owner at
        // this address requires a fresh upload (old in-flight pages stay pinned).
        if(e->im.assetId!=im->assetId)continue;
        unsigned shadow=im->assetId?0:size;
        if(!im->assetId&&refresh&&!ddPageBytesEqual(e->copy,im->data,size)){
            if(use194&&!reuse194&&ddMonReusable194(e,im,tag194,done194))reuse194=e;
            continue;
        }
        if(lut&&refresh&&!ddPageBytesEqual(e->copy+shadow,pal.data,lut))continue;
        if(use194)ddMonNote194(e,tag194,use194,0);
        e->frame=frame;e->epoch=ddTextures.epoch;ddTextureHits++;
        return e;
    }
    if(reuse194){
        Entry*e=reuse194;
        // Under the exact non-POT 565 descriptor, the old 123 function either fails
        // before touching the destination or completely publishes the old RGBA8 data.
        if(upload(e->tex.data,im,&pal,layout)){
            memcpy(e->copy,im->data,48000);C3D_TexFlush(&e->tex);
            e->im=*im;e->frame=frame;e->epoch=ddTextures.epoch;
            ddMonNote194(e,tag194,use194,0);ddTextureUploads++;return e;
        }
    }
    unsigned bpp=(layout==0x4e4u||layout==0x5e4u||layout==0x6e4u)?4:(layout==0x2e4u||layout==0x3e4u)?2:layout==0x1e4u?1:layout==0xe4?dd_tile_bytes(f,w,h,size):0;
    GPU_TEXCOLOR type=(layout==0x2e4u||layout==0x3e4u)?GPU_RGB565:layout==0x1e4u?GPU_L8:!bpp||bpp==4?GPU_RGBA8:f==4?GPU_RGB565:bpp==1?GPU_LA4:GPU_LA8;
    const int city308=(im->data==ddCityPage308 && im->assetId==308 && w==512 && h==512 && f==4 && layout==0xe4u);
    const int reduced233=!city308 && ddSize233(im,layout,&W,&H);
    if(!f&&layout==0xe4u&&bpp==1&&W==H)levels=seaLevels304(im,W);
    if(f==14&&layout==0xe4u&&type==GPU_RGBA8&&W==H&&road307(im))
        for(unsigned dim=W;dim>8;dim>>=1)++levels;
    const unsigned char *tail307=levels?mip307((f==14?2u:0u)+(im->w==256),W):NULL;
    if(!levels && reduced233 && f==14 && layout==0xe4u && type==GPU_RGBA8)
        tail307=floor307(im,size,W,H,&levels);
    if(city308){if(ddRound309)type=GPU_RGBA5551;levels=6;tail307=im->data+524288;}
    if(!tail307)levels=0;
    unsigned shadow=(im->assetId||pdDynamic)?0:size;unsigned baseBytes=W*H*(bpp?bpp:4);unsigned bytes=shadow+lut+C3D_TexCalcTotalSize(baseBytes,levels);
    if(ddWarmState123==2 && (bytes>FrameBytes-(128u<<10)-ddWarmCharge123 ||
       linearSpaceFree()<bytes+(4u<<20)))return NULL;
    unsigned wanted=levels;
    for(unsigned i=0;i<highWater;i++)if(!pool[i].tex.data){slot=pool+i;break;}
    if(!slot&&highWater<TextureSlots)slot=pool+highWater++;
    if(used>ddBudget123() && used<=FrameBytes && !ddPrivateLayout(layout)){
        Entry *peer=ddPeer123(im,layout,bytes,levels,pal.count);
        if(peer){release(peer);slot=peer;goto ddSlot123;}
    }
#line 339
    while(!slot||used+bytes>ddBudget123()){
        Entry *e=oldest();
        if(!e&&ddWarmState123==2)return NULL;
        if(!e&&slot&&used+bytes<=FrameBytes)break;
        if(!e&&slot&&levels&&used+shadow+lut+baseBytes<=FrameBytes){
            do{--levels;bytes=shadow+lut+C3D_TexCalcTotalSize(baseBytes,levels);}while(levels&&used+bytes>FrameBytes);
            break;
        }
        if(!e){if(ddCourseTraceEnabled)ddCourseTraceFail("texture-cap-or-slots",__LINE__);return NULL;}
        release(e);slot=e;
    }
ddSlot123: ;
    const int opaque146=!levels&&!reduced233&&ddOpaque146(im,layout,levels);
    if(opaque146)type=GPU_RGB8;
    // Keep original 4-byte logical cache charging, eviction and mip pressure
    // decisions. Only the allocation and the physical mip offsets use RGB8.
#line 349
    unsigned char *copy=shadow+lut?malloc(shadow+lut):NULL;
    // Reclaim stale CPU-side copies under heap pressure too. Pages
    // referenced by the current frame are excluded by oldest().
    while(shadow+lut&&!copy&&ddWarmState123!=2){
        Entry *victim=oldest();if(!victim)break;
        release(victim);copy=malloc(shadow+lut);
    }
    if(shadow+lut&&!copy){if(ddCourseTraceEnabled)ddCourseTraceFail("texture-cpu-alloc",__LINE__);return NULL;}
    if(ddWarmState123==2){
        if(!C3D_TexInitWithParams(&slot->tex,NULL,(C3D_TexInitParams){W,H,levels,type,GPU_TEX_2D,false})){
            slot->tex=(C3D_Tex){0}; free(copy); return NULL;
        }
    }else while(!initPage(&slot->tex,W,H,type,levels)){
        if(!levels){free(copy);return NULL;}
        --levels;bytes=shadow+lut+C3D_TexCalcTotalSize(baseBytes,levels);
    }
    slot->qualityLimited=(levels<wanted);
    if(slot->qualityLimited){++ddTextureMipReduced;if(ddCourseTraceEnabled)ddCourseTraceFail("authored-mip-pressure",__LINE__);}
    slot->copy=copy;slot->bytes=bytes;used+=bytes;
    if(shadow)memcpy(copy,im->data,size);
    if(lut)memcpy(copy+shadow,pal.data,lut);
    slot->layout=layout;
    if(city308)memcpy(slot->tex.data,im->data,baseBytes);
    else if(!(reduced233?ddShrink233(slot->tex.data,im,&pal,layout,W,H,bpp?bpp:4):opaque146?ddOpaqueUpload146(slot->tex.data,im):upload(slot->tex.data,im,&pal,layout))){release(slot);{if(ddCourseTraceEnabled)ddCourseTraceFail("texture-format-upload",__LINE__);return NULL;}}
    if(levels)memcpy((unsigned char*)slot->tex.data+baseBytes,tail307,C3D_TexCalcTotalSize(baseBytes,levels)-baseBytes);
    if(!reduced233 && layout==0xe4u && f==14 && w==64 && h==64 &&
       W==64 && H==64 && !levels && (type==GPU_RGB8||type==GPU_RGBA8)){
        extern void ddGrooves237(unsigned char*,const DDImage*,unsigned);
        ddGrooves237(slot->tex.data,im,opaque146?3:4);
    }
    static const GPU_TEXTURE_WRAP_PARAM wrap[]={GPU_CLAMP_TO_EDGE,GPU_REPEAT,GPU_MIRRORED_REPEAT};
    C3D_TexSetWrap(&slot->tex,wrap[im->s],wrap[im->t]);
    C3D_TexSetFilter(&slot->tex,im->mag?GPU_LINEAR:GPU_NEAREST,im->min&1?GPU_LINEAR:GPU_NEAREST);
    C3D_TexFlush(&slot->tex);
    slot->frame=frame;slot->epoch=ddTextures.epoch;slot->im=*im;slot->pal=pal;
    if(pdDynamic){ddPuddleInvocationEntry=slot;++ddPuddlePageNew;}
    if(ddWarmState123==2)ddWarmCharge123+=bytes;
    ddIndexPage(slot);if(use194)ddMonNote194(slot,tag194,use194,1);ddTextureUploads++;
    // Only this validated original packed-reflection upload has layout 0x1e4.
    // Input size class is PICA reflection-page footprint, NOT screen coverage.
    if(__builtin_expect(layout==0x1e4u,0)){unsigned px=W*H;
        ++ddShellPageClass161[px<=64u?0:px<2048u?1:2];}
    return slot;
}
void ddWarmImage123(const DDImage *im){
    if(ddWarmState123!=2 || !im || !im->data)return;
    if(im->fmt>=8 && im->fmt<=10){
        // Only the owned, bounds-checked Race2D CI8 cup descriptors.
        if(!im->assetId && im->fmt==9 && im->w==40 && im->h==40 && im->slot==0){
            DDPalette save=ddTextures.lut[0];
            ddTextures.lut[0]=(DDPalette){im->data+1600,im->data[-21],2};
            lookup(im,0xe4u);
            ddTextures.lut[0]=save;
        }
        return;
    }
    // Only plain GX pages. No indirect, projection, LUT or alternate layout assumptions.
    lookup(im,0xe4u);
}
static void ddWarmBegin123(void){
    if(ddWarmState123==3 && linearSpaceFree()<(4u<<20))ddWarmState123=0;
    if(ddWarmState123!=1)return;
    ddWarmState123=0;
    if(linearSpaceFree()<(4u<<20))return;
    ddWarmState123=2;
    ddWarmCharge123=0;
    ddWarmGather123();
    // Offered pages are not in flight. No draw has run in this frame.
    for(unsigned i=0;i<highWater;i++){
        Entry *e=pool+i;
        if(e->tex.data && e->frame==frame)e->frame=frame-1u;
    }
    ddWarmState123=3;
}

// GX ADD = D + mix(A,B,C). PICA interpolates src0*C + src1*(1-C).
// RGB and alpha share a constant word but may select its halves independently.
static unsigned swap(const DDStage *s,int tex){
    unsigned mode=ddTextures.swapMode[s-ddTextures.tev];
    return ddTextures.swapTable[tex?mode>>2:mode&3]^0xe4;
}
// PICA operands can replicate a component or consume RGB directly. More
// complex RGB permutations use a cached alternate upload per texture unit.
static int operand(unsigned table,unsigned layout,int alpha,int scalar){
    if(!scalar&&(table&63)==(layout&63))return 0;
    unsigned want=scalar?table>>6:table&3;
    if(!scalar&&(table&63)!=want*21)return -1;
    static const int ops[2][4]={
        {GPU_TEVOP_RGB_SRC_R,GPU_TEVOP_RGB_SRC_G,GPU_TEVOP_RGB_SRC_B,GPU_TEVOP_RGB_SRC_ALPHA},
        {GPU_TEVOP_A_SRC_R,GPU_TEVOP_A_SRC_G,GPU_TEVOP_A_SRC_B,GPU_TEVOP_A_SRC_ALPHA}
    };
    for(int i=0;i<4;i++)if((layout>>(2*i)&3)==want)return ops[alpha][i];
    return -1;
}
static int channelInputs(C3D_TexEnv *env,const DDStage *s,int alpha,int map[2],unsigned layout[2],unsigned *constant,const unsigned char *inputs){

    // Only stages in the original DDTextures array enter this path.
    // Explicit substitutions, nonidentity routing and unusual selectors
    // take the complete original path with all inputs still intact.
    if(!inputs){
        unsigned word;
        __builtin_memcpy(&word,alpha?s->alpha:s->rgb,4);
        if(alpha&&!s->badAlpha&&word==0x07070707u){
            *constant&=0xffffffu;
            C3D_TexEnvOpAlpha(env,0,0,0);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvFunc(env,C3D_Alpha,GPU_REPLACE);
            return 1;
        }
        const int useK=alpha&&!s->badAlpha&&
            (word==0x06070707u||word==0x04070706u||word==0x07040607u);
        unsigned ka=0;
        if(useK){
            unsigned sel=ddTextures.kAlpha[s-ddTextures.tev];
            if(sel<8)ka=sel?256-32*sel:255;
            else if(sel>=16&&sel<32)ka=ddTextures.konst[sel&3]>>((sel-16)/4*8);
            else goto generic123;
        }
        if(useK&&word==0x06070707u){
            *constant=(*constant&0xffffffu)|(ka<<24);
            C3D_TexEnvOpAlpha(env,0,0,0);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvFunc(env,C3D_Alpha,GPU_REPLACE);
            return 1;
        }
        const int texAlpha=alpha&&!s->badAlpha&&word==0x07050407u;
        const int texOnly=alpha&&!s->badAlpha&&word==0x04070707u;
        const int productRGB=!alpha&&(s->badRGB==DD_RGB_HALF_LIT||
                         (!s->badRGB&&word==0x020a080fu&&s==ddTextures.tev));
        const int txFirst=!alpha&&!s->badRGB&&word==0x0f0a080fu;
        const int addRGB=!alpha&&!s->badRGB&&(word==0x0008030fu||word==0x0003080fu);
        if(texAlpha||texOnly||useK||productRGB||txFirst||addRGB){
            unsigned unit=s->coord;
            if(unit<2&&unit<ddTextures.gens&&!ddTextures.badGen[unit]&&s->map<8&&
               (map[unit]<0||map[unit]==s->map)&&layout[unit]==0xe4u&&
               !ddTextures.swapMode[s-ddTextures.tev]&&!ddTextures.swapTable[0]&&
               (!texAlpha||!ddTextures.lit[2])){
                map[unit]=s->map;
                GPU_TEVSRC tex=unit?GPU_TEXTURE1:GPU_TEXTURE0;
                if(useK||texOnly){
                    if(useK)*constant=(*constant&0xffffffu)|(ka<<24);
                    C3D_TexEnvOpAlpha(env,0,0,0);
                    C3D_TexEnvSrc(env,C3D_Alpha,useK?GPU_CONSTANT:tex,useK?tex:GPU_PRIMARY_COLOR,0);
                    C3D_TexEnvFunc(env,C3D_Alpha,texOnly?GPU_REPLACE:word==0x04070706u?GPU_ADD:GPU_MODULATE);
                }else if(texAlpha){
                    GPU_TEVSRC ras=GPU_PRIMARY_COLOR;
                    if(ddTextures.materialReg[2]){
                        ras=GPU_CONSTANT;
                        *constant=(*constant&0xffffffu)|(ddTextures.material[0]&0xff000000u);
                    }
                    C3D_TexEnvOpAlpha(env,0,0,0);
                    C3D_TexEnvSrc(env,C3D_Alpha,tex,ras,0);
                    C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
                }else{
                    GPU_TEVSRC ras=GPU_PRIMARY_COLOR;
                    if(addRGB||(!ddTextures.lit[0]&&ddTextures.materialReg[0])){
                        unsigned value=addRGB?(ddTextures.reg[1]>>24)*0x010101u:ddTextures.material[0]&0xffffffu;
                        *constant=(*constant&0xff000000u)|value;
                        ras=GPU_CONSTANT;
                    }
                    int reverse=txFirst||(addRGB&&word==0x0003080fu);
                    C3D_TexEnvOpRgb(env,0,0,0);
                    C3D_TexEnvSrc(env,C3D_RGB,reverse?tex:ras,reverse?ras:tex,addRGB?GPU_PREVIOUS:GPU_PRIMARY_COLOR);
                    C3D_TexEnvFunc(env,C3D_RGB,addRGB?GPU_MULTIPLY_ADD:GPU_MODULATE);
                }
                return 1;
            }
        }

        // Identity raster color, alone or modulated by the previous stage.
        const int direct=alpha?word==0x07070705u:word==0x0f0f0f0au;
        const int rasFirst=alpha?word==0x07000507u:word==0x0f000a0fu;
        const int prevFirst=alpha?word==0x07050007u:word==0x0f0a000fu;
        if((direct||rasFirst||prevFirst)&&!(alpha?s->badAlpha:s->badRGB)&&
            (!alpha||!ddTextures.lit[2])&&swap(s,0)==0xe4u){
            unsigned c=alpha?2:0,mask=alpha?0xff000000u:0xffffffu;
            GPU_TEVSRC ras=GPU_PRIMARY_COLOR;
            if(!ddTextures.lit[c]&&ddTextures.materialReg[c]){
                *constant=(*constant&~mask)|(ddTextures.material[0]&mask);
                ras=GPU_CONSTANT;
            }
            int mode=alpha?C3D_Alpha:C3D_RGB;
            if(alpha)C3D_TexEnvOpAlpha(env,0,0,0);
            else C3D_TexEnvOpRgb(env,0,0,0);
            C3D_TexEnvSrc(env,mode,prevFirst?GPU_PREVIOUS:ras,
                          direct?GPU_PRIMARY_COLOR:prevFirst?ras:GPU_PREVIOUS,GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env,mode,direct?GPU_REPLACE:GPU_MODULATE);
            return 1;
        }
        // Texture alone or Atex * A0. Preserve coordinate conflicts, layout
        // and original failure side effects by deferring all other cases.
        const int mulA=alpha&&word==0x07010407u;
        if((mulA||(alpha?word==0x07070704u:word==0x0f0f0f08u))&&
           !(alpha?s->badAlpha:s->badRGB)){
            unsigned u=s->coord;
            if(u<2&&u<ddTextures.gens&&!ddTextures.badGen[u]&&s->map<8&&
               (map[u]<0||map[u]==s->map)&&layout[u]==0xe4u&&
               !ddTextures.swapMode[s-ddTextures.tev]&&!ddTextures.swapTable[0]){
                map[u]=s->map;
                int mode=alpha?C3D_Alpha:C3D_RGB;
                if(mulA)*constant=(*constant&0xffffffu)|(ddTextures.reg[1]&0xff000000u);
                if(alpha)C3D_TexEnvOpAlpha(env,0,0,0);
                else C3D_TexEnvOpRgb(env,0,0,0);
                C3D_TexEnvSrc(env,mode,u?GPU_TEXTURE1:GPU_TEXTURE0,
                              mulA?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
                C3D_TexEnvFunc(env,mode,mulA?GPU_MODULATE:GPU_REPLACE);
                return 1;
            }
        }
    }
generic123: ;
#line 402
    int op[3]={0};
    const unsigned char *v=alpha?s->alpha:s->rgb;
    static const unsigned char product[4]={15,10,8,15};
    if(!alpha&&s->badRGB==DD_RGB_HALF_LIT)v=product;
    static const unsigned char bridgeLerp[]={0,5,4,7},bridgeProduct[]={7,5,4,7};
    if(alpha&&s->badAlpha==4)v=bridgeLerp;
    if(alpha&&s->badAlpha==5)v=bridgeProduct;
    // RGB=TEX*RAS+C0. PICA has only a single independent constant
    // per stage (the RAS source may itself be a constant). channel()
    // computes the unsigned product; ddTextureApply appends signed C0.
    if(!alpha&&!s->badRGB&&s==ddTextures.tev&&!memcmp(s->rgb,(unsigned char[]){15,8,10,2},4))v=product;
    if(inputs)v=inputs;
    int zero=alpha?7:15,tex=alpha?4:8,ras=alpha?5:10;
    GPU_TEVSRC src[3]={GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR};
    GPU_COMBINEFUNC func=GPU_REPLACE;
    int args[3],n=1;
    if(!alpha&&v[0]==zero&&v[2]==12){
        args[0]=v[1];args[1]=v[3];n=v[3]==zero?1:2;func=n==1?GPU_REPLACE:GPU_ADD;
    }else if(v[2]==zero){
        args[0]=v[0]==zero?v[3]:v[0];
        if(v[0]!=zero&&v[3]!=zero){args[1]=v[3];n=2;func=GPU_ADD;}
    }else if(v[0]==zero){
        args[0]=v[1];args[1]=v[2];args[2]=v[3];
        n=v[3]==zero?2:3;func=n==2?GPU_MODULATE:GPU_MULTIPLY_ADD;
    }else if(v[3]==zero){
        args[0]=v[1];args[1]=v[0];args[2]=v[2];n=3;func=GPU_INTERPOLATE;
    }else return 0;
    unsigned mask=alpha?0xff000000:0xffffff;
    int used=0;
    for(int k=0;k<n;k++){
        int a=args[k];
        unsigned c=0;
        if(a==tex||(!alpha&&a==9)){
            int unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map))return 0;
            op[k]=operand(swap(s,1),layout[unit],alpha,alpha||a==9);
            if(op[k]<0)return 0;
            map[unit]=s->map;src[k]=unit?GPU_TEXTURE1:GPU_TEXTURE0;continue;
        }
        if(a==ras||(!alpha&&a==11)){
            unsigned table=swap(s,0);
            int scalar=alpha||a==11;
            int fromReg=-1;
            for(int i=0;i<(scalar?1:3);i++){
                unsigned index=table>>(scalar?6:2*i)&3, component=index==3?2:0;
                if(component==2&&ddTextures.lit[component])return 0;
                int reg=!ddTextures.lit[component]&&ddTextures.materialReg[component];
                if(fromReg>=0&&reg!=fromReg)return 0;
                fromReg=reg;
                unsigned value=ddTextures.material[0]>>(8*index)&255;
                if(scalar)c=value*0x01010101u;
                else c|=value<<(8*i);
            }
            if(!fromReg){
                op[k]=operand(table,0xe4,alpha,scalar);
                if(op[k]<0)return 0;
                src[k]=GPU_PRIMARY_COLOR;continue;
            }
        }else if(!alpha&&a==1){src[k]=GPU_PREVIOUS;op[k]=GPU_TEVOP_RGB_SRC_ALPHA;continue;}
        else if(!a){src[k]=GPU_PREVIOUS;continue;}
        else if(a==zero)c=0;
        else if(!alpha&&a==12)c=0xffffffff;
        else if(a==(alpha?6:14)){
            unsigned index=s-ddTextures.tev;
            unsigned sel=alpha?ddTextures.kAlpha[index]:ddTextures.kColor[index];
            if(sel<8)c=(sel?256-32*sel:255)*0x01010101u;
            else if(!alpha&&sel>=12&&sel<16)c=ddTextures.konst[sel-12];
            else if(sel>=16&&sel<32)c=((ddTextures.konst[sel&3]>>((sel-16)/4*8))&255)*0x01010101u;
            else return 0;
        }
        else if(!alpha&&a==3)c=(ddTextures.reg[1]>>24)*0x01010101u;
        else if(alpha&&a<=3)c=ddTextures.reg[a];
        else if(!alpha&&a<=6&&!(a&1))c=ddTextures.reg[a/2];
        else return 0;
        if(used&&((*constant^c)&mask))return 0;
        *constant=(*constant&~mask)|(c&mask);used=1;src[k]=GPU_CONSTANT;
    }
    int mode=alpha?C3D_Alpha:C3D_RGB;
    if(alpha)C3D_TexEnvOpAlpha(env,op[0],op[1],op[2]);
    else C3D_TexEnvOpRgb(env,op[0],op[1],op[2]);
    C3D_TexEnvSrc(env,mode,src[0],src[1],src[2]);
    C3D_TexEnvFunc(env,mode,!alpha&&s->badRGB==DD_RGB_SIGNED_ADD?GPU_ADD_SIGNED:func);
    if(!alpha&&(s->badRGB==DD_RGB_SCALE_X2||s->badRGB==DD_RGB_SCALE_X4))
        C3D_TexEnvScale(env,C3D_RGB,s->badRGB==DD_RGB_SCALE_X2?GPU_TEVSCALE_2:GPU_TEVSCALE_4);
    if(alpha&&(s->badAlpha==2||s->badAlpha==3))C3D_TexEnvScale(env,C3D_Alpha,s->badAlpha==2?GPU_TEVSCALE_2:GPU_TEVSCALE_4);
    return 1;
}
static int channel(C3D_TexEnv *e,const DDStage *s,int a,int map[2],unsigned layout[2],unsigned *c){
    return channelInputs(e,s,a,map,layout,c,NULL);
}
static int ddDialogUnsigned(unsigned reg){
    extern short ddSelectReg[4][4];
    for(unsigned i=0;i<4;i++)if((unsigned)ddSelectReg[reg][i]!=((ddTextures.reg[reg]>>(8*i))&255u))return 0;
    return 1;
}
C3D_TexEnv ddFinalStage;
unsigned ddStagesUsed;
// Only the PICA quad queue enables this. The standard TEV path still
// reads the register for ordinary shapes and immediate draws.
unsigned ddParticleTint;
extern void ddUIThird(int enabled,const float [2][4]);
static int isUIThird(const DDTextures*t){
    const DDStage *v=t->tev;
    if(t->count!=3||t->gens!=3||!t->uiValid3||t->envEnabled||t->indCount||t->kColor[0]<12||t->kColor[0]>15)return 0;
    if(t->image[1].data!=t->image[2].data||!t->image[1].data)return 0;
    for(int i=0;i<3;i++)if(t->badGen[i]||t->indirect[i]||t->swapMode[i]||t->swapTable[0]||v[i].badRGB||v[i].coord!=i||v[i].map!=i)return 0;
    if(v[0].badAlpha||memcmp(v[0].rgb,(unsigned char[]){14,4,8,15},4)||memcmp(v[0].alpha,(unsigned char[]){7,2,4,7},4))return 0;
    for(int i=1;i<3;i++)if((v[i].badAlpha!=0&&v[i].badAlpha!=6)||memcmp(v[i].rgb,(unsigned char[]){15,2,8,0},4)||memcmp(v[i].alpha,(unsigned char[]){7,7,7,0},4))return 0;
    return 1;
}
static unsigned ddSwap2Samplers(unsigned s){
    for(unsigned k=0;k<12;k+=4){unsigned v=(s>>k)&15;if(v==GPU_TEXTURE0||v==GPU_TEXTURE1)s^=(GPU_TEXTURE0^GPU_TEXTURE1)<<k;}return s;
}

// All six bits set means six successful GetTexEnv calls since the last
// reset. Compare against live SDK words in order, never a saved TEV value.
__attribute__((noinline,noclone)) static void ddCommitMesh125(C3D_TexEnv *env){
    if(ddSdkTevMask70!=63u){
        for(int i=0;i<6;i++)ddCommitTev70(i,env+i);
        return;
    }
    // A3 J225. C3D_SetTexEnv in the pinned ABI copies five words and
    // ORs bit 26+i if the context is active. These are SDK pointers obtained
    // via GetTexEnv above, not cached register values. Compare every member,
    // preserve existing dirty bits and use the unmodified SDK on cold entry.
    extern unsigned char ctx225[] __asm__("__C3D_Context");
    unsigned flags;
    __builtin_memcpy(&flags,ctx225+32,4);
    if(!(flags&1u))return;
    _Static_assert(sizeof(C3D_TexEnv)==20 && _Alignof(C3D_TexEnv)>=4,"J225 TEV");
    #pragma GCC unroll 6
    for(int i=0;i<6;i++){
        C3D_TexEnv *dst=ddSdkTev70[i];
        __asm__ volatile(
            "ldmia %[src]!,{r2-r6}\n\t"
            "ldmia %[dst],{r7-r10,r12}\n\t"
            "cmp r2,r7\n\t"
            "cmpeq r3,r8\n\t"
            "cmpeq r4,r9\n\t"
            "cmpeq r5,r10\n\t"
            "cmpeq r6,r12\n\t"
            "stmne %[dst],{r2-r6}\n\t"
            "orrne %[flags],%[flags],%[bit]"
            : [src] "+&r"(env),[flags] "+&r"(flags)
            : [dst] "r"(dst),[bit] "I"(1u<<(26+i))
            : "r2","r3","r4","r5","r6","r7","r8","r9","r10","r12","cc","memory");
    }
    __builtin_memcpy(ctx225+32,&flags,4);
}

#line 517

// These exact GX signatures have fixed sampler routing and combiner operations.
// Use live registers for colors on every draw. Keep the original texture lookup,
// TEV commit, UV matrix, palette invalidation, fog and lighting paths.
static inline unsigned ddPlan137(C3D_TexEnv *e,int *map){
    const DDTextures *t=&ddTextures;
    if(t->count!=1 || t->indCount || t->indirect[0] || t->swapMode[0] ||
       t->swapTable[0] || t->lit[2] || t->waveMesh)return 0;
    const DDStage *s=t->tev;
    unsigned rgb,a,route;
    __builtin_memcpy(&rgb,s->rgb,4);__builtin_memcpy(&a,s->alpha,4);
    __builtin_memcpy(&route,&s->badRGB,4);
    int rc=!t->lit[0]&&t->materialReg[0], ac=t->materialReg[2]!=0;
    unsigned color=t->material[0]&((rc?0xffffffu:0)|(ac?0xff000000u:0));
    if(!t->gens){
        if(t->envEnabled || rgb!=0x0f0f0f0au || a!=0x07070705u || route!=0xffff0000u)return 0;
        C3D_TexEnvSrc(e,C3D_RGB,rc?GPU_CONSTANT:GPU_PRIMARY_COLOR,0,0);
        C3D_TexEnvSrc(e,C3D_Alpha,ac?GPU_CONSTANT:GPU_PRIMARY_COLOR,0,0);
        C3D_TexEnvColor(e,color);return 1;
    }
    if(t->gens!=1 || t->badGen[0])return 0;
    if(rgb==0x0f0a080fu && a==0x07050407u && route==0 && !t->envEnabled){
        // Same channelInputs selectors when the raster source is a live
        // register. RGB and alpha can select independently.
        C3D_TexEnvSrc(e,C3D_RGB,GPU_TEXTURE0,rc?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
        C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,ac?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);
        C3D_TexEnvColor(e,color);map[0]=0;return 1;
    }
    if(rgb==0x020a080fu && a==0x07070707u && !route && !t->envEnabled){
        C3D_TexEnvSrc(e,C3D_RGB,rc?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_TEXTURE0,GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(e,C3D_RGB,GPU_MODULATE);
        C3D_TexEnvSrc(e,C3D_Alpha,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(e,color&0xffffffu);
        map[0]=0;
        unsigned n=1;
        const int *q=t->negative[1];
        unsigned sub=(unsigned)q[0]|(unsigned)q[1]<<8|(unsigned)q[2]<<16, add=t->reg[1]&0xffffffu;
        if(sub){
            C3D_TexEnvSrc(e+n,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(e+n,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvColor(e+n,sub);++n;
        }
        if(add){
            C3D_TexEnvSrc(e+n,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(e+n,C3D_RGB,GPU_ADD);
            C3D_TexEnvColor(e+n,add);++n;
        }
        return n;
    }
    if(rgb==0x0f080204u && a==0x07050407u && route==DD_RGB_RAMP_X2 && !t->envEnabled){
        C3D_TexEnvSrc(e,C3D_RGB,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(e,t->reg[2]);
        C3D_TexEnvSrc(e+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(e+1,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvScale(e+1,C3D_RGB,GPU_TEVSCALE_2);
        C3D_TexEnvSrc(e+1,C3D_Alpha,GPU_TEXTURE0,ac?GPU_CONSTANT:GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(e+1,C3D_Alpha,GPU_MODULATE);
        C3D_TexEnvColor(e+1,ac?((t->reg[1]&0xffffffu)|(color&0xff000000u)):t->reg[1]);
        map[0]=0;return 2;
    }
    if(rgb==0x08080a0fu && a==0x07050407u && route==DD_RGB_HALF_LIT && t->envEnabled==DD_ENV_VIEW_BASE){
        C3D_TexEnvSrc(e,C3D_RGB,rc?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_TEXTURE0,0);
        C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,ac?GPU_CONSTANT:GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);
        C3D_TexEnvColor(e,color);
        C3D_TexEnvSrc(e+1,C3D_RGB,GPU_PREVIOUS,GPU_TEXTURE0,GPU_CONSTANT);
        C3D_TexEnvFunc(e+1,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvColor(e+1,0x80808080u);
        map[0]=0;return 2;
    }
    return 0;
}

// Projected Kinopico still uses the signed 2-stage TEV recipe below.
// The actual texture units are swapped once by the standard proj path.
static inline int ddSignedEnv212(void){
    extern const float *ddParadeQ127;
    return ddTextures.envEnabled==DD_ENV_WORLD_SECOND ||
        (ddTextures.envEnabled==DD_ENV_VIEW_SECOND_PROJ && ddParadeQ127 &&
         ddTextures.reg[1]==0x14000000u);
}
static __attribute__((noinline)) const unsigned char *metal302(const DDImage *im){
    if(!im->data || im->fmt!=14 || (im->w!=128 && im->w!=256) || im->h!=128)return 0;
    unsigned sig[3];
    __builtin_memcpy(sig,im->data,sizeof sig);
    switch(sig[0]^sig[1]){
    case 0x4ceea536u: if(im->w==256 && sig[0]==0xe6cc07cdu && sig[2]==0x83c4e6ccu) return ddAssets307[0];break;
    case 0xd44a234au: if(im->w==128 && sig[0]==0x014a23b5u && sig[2]==0xc14123b5u) return ddAssets307[1];break;
    case 0x7d987562u: if(im->w==128 && sig[0]==0x2832759du && sig[2]==0xe729759du) return ddAssets307[2];break;
    case 0x95c7edc6u: if(im->w==128 && sig[0]==0xc038ed93u && sig[2]==0x8028ee93u) return ddAssets307[3];break;
    case 0x77e1c58au: if(im->w==128 && sig[0]==0x23b591deu && sig[2]==0xe5acb3deu) return ddAssets307[4];break;
    case 0x87202deau: if(im->w==128 && sig[0]==0xd37479beu && sig[2]==0xb2749ac6u) return ddAssets307[5];break;
    case 0xd52584e0u: if(im->w==128 && sig[0]==0x8171d0b4u && sig[2]==0xc26932bdu) return ddAssets307[6];break;
    case 0x76b5d4b3u: if(im->w==128 && sig[0]==0x23b5d4e6u && sig[2]==0x23b516e7u) return ddAssets307[7];break;
    case 0x8674ba93u: if(im->w==128 && sig[0]==0xd374bac6u && sig[2]==0xd374fbd6u) return ddAssets307[8];break;
    case 0xd4717390u: if(im->w==128 && sig[0]==0x817173c5u && sig[2]==0x8171d5cdu) return ddAssets307[9];break;
    case 0x23e0c48bu: if(im->w==256 && sig[0]==0x23b591deu && sig[2]==0x23b591deu) return ddAssets307[10];break;
    case 0xd3212cebu: if(im->w==256 && sig[0]==0xd37479beu && sig[2]==0xd37479beu) return ddAssets307[11];break;
    case 0x812485e9u: if(im->w==256 && sig[0]==0x8171d0bcu && sig[2]==0x8171d0bcu) return ddAssets307[12];break;
    case 0x610776b5u: if(im->w==128 && sig[0]==0x615223b5u && sig[2]==0x615223b5u) return ddAssets307[13];break;
    case 0x49678674u: if(im->w==128 && sig[0]==0x4932d374u && sig[2]==0x4932d374u) return ddAssets307[14];break;
    case 0x2164376au: if(im->w==128 && sig[0]==0x2131626au && sig[2]==0x2131626au) return ddAssets307[15];break;
    case 0x000048bdu: if(im->w==256 && sig[0]==0x000048bdu && sig[2]==0x000048bdu) return ddAssets307[16];break;
    case 0x2c832c83u: if(im->w==256 && sig[0]==0xd37cd37cu && sig[2]==0xd37cd37cu) return ddAssets307[17];break;
    case 0x5c9e5c9eu: if(im->w==256 && sig[0]==0xa361a361u && sig[2]==0xa361a361u) return ddAssets307[18];break;
    }
    return 0;
}
int ddTextureApply(int scale){
    const int proj=ddTextures.envEnabled==DD_ENV_VIEW_SECOND_PROJ||ddTextures.envEnabled==DD_ENV_POS_SECOND_PROJ;
    int third=isUIThird(&ddTextures);
    unsigned count=ddTextures.count;
    if(count>6||(ddTextures.indCount&&!ddTextures.waveMesh)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
    int map[3]={-1,-1,-1};
    unsigned layout[3]={0xe4,0xe4,0xe4};
    C3D_TexEnv env[6];
    #pragma GCC unroll 6
    for(unsigned i=0;i<6;i++)C3D_TexEnvInit(&env[i]);
    unsigned out=0,bufferMask=0;
    extern int ddRank187;
    if(__builtin_expect(ddRank187!=0,0)){
        // Vertex alpha tags the blue endpoint of borders. Coverage comes
        // solely from TEX0.a. Nonopaque transitions use the GX path.
        map[0]=0;
        C3D_TexEnvSrc(env,C3D_RGB,GPU_PRIMARY_COLOR,GPU_CONSTANT,0);
        C3D_TexEnvOpRgb(env,GPU_TEVOP_RGB_SRC_ALPHA,0,0);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
        C3D_TexEnvColor(env,0x00800000u);
        C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,0,0);
        C3D_TexEnvSrc(env+1,C3D_RGB,GPU_PRIMARY_COLOR,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
        out=2;goto applyPlan137;
    }
    extern unsigned ddGold217;

    if(__builtin_expect(count==1 && ddTextures.tev[0].badRGB==163 && !proj &&
                        ddAssets307[19] && ddTextures.image[0].data==ddAssets307[19],0)){
        map[0]=0;
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,0,0);
        C3D_TexEnvSrc(env,C3D_Alpha,GPU_PRIMARY_COLOR,0,0);
        out=1;goto applyPlan137;
    }
    // DD_ARENA263. Only match the two authored arena combiners. Both
    // use two independent samplers and retain their live UV matrices.
    if(__builtin_expect(count==2 && ddTextures.gens==2 && !proj && !third &&
       !ddTextures.indCount && ddTextures.tev[1].badAlpha==1 &&
       ddTextures.tev[0].alpha[2]==6,0)){
        const DDStage *s=ddTextures.tev;
        static const unsigned char tilt[24]={15,8,10,14,7,4,6,7,0,1,0,0,15,0,8,15,7,0,6,7,0,1,1,1};
        static const unsigned char block[24]={15,8,10,15,7,4,6,7,0,0,0,0,15,0,8,15,4,7,6,0,0,1,1,1};
        const DDImage *a=ddTextures.image,*b=a+1;
        const int sky=a->fmt==1 && b->fmt==14 && a->w==128 && a->h==128 &&
            b->w==64 && b->h==64 && ddTextures.kColor[0]==12 &&
            !ddTextures.kAlpha[0] && !ddTextures.kAlpha[1] && !__builtin_memcmp(s,tilt,24);
        const int floor=a->fmt==14 && b->fmt==1 && a->w==256 && a->h==256 &&
            b->w==256 && b->h==256 && ddTextures.kAlpha[0]==31 &&
            ddTextures.kAlpha[1]==31 && !__builtin_memcmp(s,block,24);
        if(sky||floor){
            for(int i=0;i<2;i++){
                unsigned k=0;
                if(!channelInputs(env+i,s+i,0,map,layout,&k,s[i].rgb))return 0;
                if(sky){
                    // Mini5 sky_tx_v: K alpha is one, both GX ADDs scale by two.
                    if(!channelInputs(env+i,s+i,1,map,layout,&k,s[i].alpha))return 0;
                    C3D_TexEnvScale(env+i,C3D_Alpha,GPU_TEVSCALE_2);
                }else if(!i){
                    if(!channelInputs(env,s,1,map,layout,&k,s->alpha))return 0;
                }else{
                    // Mini3 BC_yuka_v: A0*T + A1*(1-T), T=K3.a.
                    // The two unclamped GX stages stay inside [0,1].
                    C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
                    C3D_TexEnvOpAlpha(env+1,GPU_TEVOP_A_SRC_ALPHA,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,GPU_TEVOP_A_SRC_ALPHA);
                    C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_MULTIPLY_ADD);
                    k=(k&0xffffffu)|(ddTextures.konst[3]&0xff000000u);
                }
                C3D_TexEnvColor(env+i,k);
            }
            out=2;goto applyPlan137;
        }
    }
    // Use only the painted TEX0. Keep original material alpha for the
    // body and trim. For the cups use the selected medal's coverage.
    if(__builtin_expect(ddGold217>=1&&ddGold217<=3,0)&&!proj&&!third&&count==2){
        map[0]=0;
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,0,0);
        C3D_TexEnvSrc(env,C3D_Alpha,ddGold217==2?GPU_TEXTURE0:GPU_PRIMARY_COLOR,0,0);
        out=1;goto applyPlan137;
    }
    extern int ddRainbowPlan175;
    if(__builtin_expect(ddRainbowPlan175!=0,0)){
        // The projection swap below maps logical sky 1 to physical texture 0.
        // GX lerp(25,200,road) on RG, lerp(0,200,road) on B, plus 150*sky.
        if(!proj||third||count!=2)return 0;
        map[0]=0;map[1]=1;
        C3D_TexEnvSrc(env,C3D_Both,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(env,0xff001919u);
        C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvColor(env+1,0xffc8c8c8u);
        C3D_TexEnvSrc(env+2,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
        C3D_TexEnvFunc(env+2,C3D_RGB,GPU_MULTIPLY_ADD);
        C3D_TexEnvColor(env+2,0xff969696u);
        out=3;goto applyPlan137;
    }
    if (!third && ddMaterialMeshScope70 && !ddCourseTraceEnabled && !ddParticleTint &&
        !ddPuddleActiveBook && (out=ddPlan137(env,map))!=0) goto applyPlan137;
#if defined(__arm__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(count==2 && ddSignedEnv212() &&
       ddMaterialMeshScope70 && !ddCourseTraceEnabled && !ddParticleTint &&
       !ddPuddleActiveBook && !ddTextures.indCount && !ddTextures.indirect[0] &&
       !ddTextures.indirect[1] && ddTextures.gens==2 && !ddTextures.badGen[0] &&
       !ddTextures.badGen[1] && !ddTextures.swapTable[0] && !ddTextures.swapMode[0] &&
       !ddTextures.swapMode[1] && ddTextures.lit[0] && !(ddTextures.reg[1]&0xffffffu)){
        unsigned q143[6];__builtin_memcpy(q143,ddTextures.tev,24);
        if(q143[0]==0x020a080fu && q143[1]==0x07070707u && !q143[2] &&
           q143[3]==0x0008030fu && q143[4]==0x07070707u && q143[5]==0x01010000u){
            const int *q=ddTextures.negative[1];
            unsigned sub=(unsigned)q[0]|(unsigned)q[1]<<8|(unsigned)q[2]<<16;
            map[0]=0;map[1]=1;
            C3D_TexEnvSrc(env,C3D_RGB,GPU_PRIMARY_COLOR,GPU_TEXTURE0,GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env,0);
            out=1;
            if(sub){
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
                C3D_TexEnvColor(env+out++,sub);
            }
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_TEXTURE1,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,(ddTextures.reg[1]>>24)*0x010101u);
            goto applyPlan137;
        }
    }
#endif
    // Only this synchronous Race2D call owns the two original SPECIAL endpoints.
    // Stage 0 reads TEXTURE0; stage 1 interpolates C0/A0 to C1/A1 by
    // the corresponding sampled components. The third original stage, if
    // present, supplies the animated raster alpha through the normal path.
    extern unsigned ddActiveSlotLabel145;
    if(ddActiveSlotLabel145&&!third&&(count==2||count==3)&&!ddMaterialMeshScope70&&
       !ddTextures.sourceMesh&&!ddTextures.waveMesh&&!ddTextures.indCount&&
       !ddTextures.indirect[0]&&!ddTextures.indirect[1]&&!ddTextures.indirect[2]&&
       ddTextures.gens==1&&!ddTextures.badGen[0]&&!ddTextures.swapTable[0]&&
       !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapMode[2]&&
       ddTextures.image[0].data&&ddTextures.image[0].fmt==2&&
       ddTextures.image[0].w==128&&ddTextures.image[0].h==32&&
       ddDialogUnsigned(1)&&ddDialogUnsigned(2)&&
       ddTextures.reg[1]==0x00000032u&&ddTextures.reg[2]==0xff50ffffu&&
       !memcmp(ddTextures.tev,(DDStage[]){
           {{8,15,15,15},{4,7,7,7},0,0,0,0},
           {{2,4,0,15},{1,2,0,7},0,0,255,255}},2*sizeof(DDStage))&&
       (count==2||!memcmp(ddTextures.tev+2,&(DDStage){{15,0,10,15},{7,0,5,7},0,0,255,255},sizeof(DDStage)))){
        map[0]=0;
        C3D_TexEnvSrc(env,C3D_Both,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(env,ddTextures.reg[1]);
        C3D_TexEnvSrc(env+1,C3D_Both,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(env+1,C3D_Both,GPU_INTERPOLATE);
        C3D_TexEnvColor(env+1,ddTextures.reg[2]);
        out=2;
        if(count==3){
            unsigned constant=0;
            if(!channel(env+out,ddTextures.tev+2,0,map,layout,&constant)||
               !channel(env+out,ddTextures.tev+2,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
        }
        goto applyPlan137;
    }
    // Choose layouts before emitting operands: another stage sharing this
    // sampler may read its alpha first. Keep native layout for scalar swaps.
    for(unsigned i=0;i<count;i++){
        DDStage *s=&ddTextures.tev[i];if(ddCourseTraceEnabled)ddCourseTraceStage(i);
        if(s->coord>1)continue;
        unsigned table=swap(s,1),rgb=table&63;
        if(rgb==0x24||rgb==(rgb&3)*21)continue;
        for(int k=0;k<4;k++)if(s->rgb[k]==8)layout[s->coord]=table;
    }
    if(third){
        // Stage 0: lerp(K0,C1,TEX0rgb); A1*TEX0alpha.
        // Both remaining stages: PREV + (C0 * TEXn), APREV passthrough.
        // All three samplers are live: TEX1/TEX2 share an image, not UVs.
        map[0]=0;map[1]=1;map[2]=2;
        C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(env+out++,ddTextures.konst[ddTextures.kColor[0]-12]);
        C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_CONSTANT,GPU_TEXTURE0,0);
        C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
        C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
        for(int i=1;i<=2;i++){
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,i==1?GPU_TEXTURE1:GPU_TEXTURE2,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
        }
    }
    for(unsigned i=0;!third&&i<count;i++){
        if(out==6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
        DDStage *s=&ddTextures.tev[i];if(ddCourseTraceEnabled)ddCourseTraceStage(i);
        // J133. Lower an exactly matched two-stage GX program
        // directly. This is the same ordered multiply, optional subtract
        // and multiply-add as channelInputs. Alpha is zero in both stages.
        // Keep the generic path for trace instrumentation and noncanonical
        // states, including all projected, swapped and indirect variants.
        // Ordinary untextured RASC/RASA. channelInputs selects a live
        // material register per component only when its channel is unlit.
        if(count==1&&!ddTextures.gens&&!ddTextures.indCount&&
           !ddTextures.indirect[0]&&!ddTextures.envEnabled&&
           ddMaterialMeshScope70&&!ddCourseTraceEnabled&&!ddParticleTint&&
           !ddTextures.swapMode[0]&&!ddTextures.swapTable[0]&&!ddTextures.lit[2]&&
           !__builtin_memcmp(s,&(const DDStage){{10,15,15,15},{5,7,7,7},0,0,255,255},sizeof(*s))){
            int rgb=!ddTextures.lit[0]&&ddTextures.materialReg[0];
            int alpha=ddTextures.materialReg[2]!=0;
            unsigned mask=(rgb?0xffffffu:0)|(alpha?0xff000000u:0);
            C3D_TexEnvSrc(env,C3D_RGB,rgb?GPU_CONSTANT:GPU_PRIMARY_COLOR,0,0);
            C3D_TexEnvSrc(env,C3D_Alpha,alpha?GPU_CONSTANT:GPU_PRIMARY_COLOR,0,0);
            C3D_TexEnvColor(env,ddTextures.material[0]&mask);
            out=1;continue;
        }
        if(!i&&count==2&&ddSignedEnv212()&&
           ddMaterialMeshScope70&&!ddCourseTraceEnabled&&!ddParticleTint&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           ddTextures.gens==2&&!ddTextures.badGen[0]&&!ddTextures.badGen[1]&&
           !ddTextures.swapTable[0]&&!ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&
           ddTextures.lit[0]&&!(ddTextures.reg[1]&0xffffffu)&&
           !__builtin_memcmp(ddTextures.tev,(const DDStage[]){
             {{15,8,10,2},{7,7,7,7},0,0,0,0},
             {{15,3,8,0},{7,7,7,7},0,0,1,1}},2*sizeof(DDStage))){
            const int *q=ddTextures.negative[1];
            unsigned sub=(unsigned)q[0]|(unsigned)q[1]<<8|(unsigned)q[2]<<16;
            map[0]=0;map[1]=1;
            C3D_TexEnvSrc(env,C3D_RGB,GPU_PRIMARY_COLOR,GPU_TEXTURE0,GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env,0);
            out=1;
            if(sub){
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
                C3D_TexEnvColor(env+out++,sub);
            }
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_TEXTURE1,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,(ddTextures.reg[1]>>24)*0x010101u);
            ++i;continue;
        }
#line 557
        if(i==0&&!out&&count==2&&s->badRGB==DD_RGB_SIGN_WRAP81){
            map[0]=0;map[1]=1;
            // Construct a byte-wide sign mask AFTER original RGB565 texture
            // filtering, independently in RGB. x<=127 -> 0, x>=128 -> 255.
            // At the least positive input x=128, magnitudes are 4,32,255.
            C3D_TexEnvSrc(env+0,C3D_RGB,GPU_TEXTURE0,GPU_TEXTURE0,0);
            C3D_TexEnvOpRgb(env+0,0,GPU_TEVOP_RGB_ONE_MINUS_SRC_COLOR,0);
            C3D_TexEnvFunc(env+0,C3D_RGB,GPU_SUBTRACT);C3D_TexEnvScale(env+0,C3D_RGB,GPU_TEVSCALE_4);
            for(unsigned j=1;j<=2;j++){
                C3D_TexEnvSrc(env+j,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS,0);
                C3D_TexEnvFunc(env+j,C3D_RGB,GPU_ADD);C3D_TexEnvScale(env+j,C3D_RGB,GPU_TEVSCALE_4);
            }
            C3D_TexEnvSrc(env+3,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+3,C3D_RGB,GPU_MODULATE);C3D_TexEnvColor(env+3,0x00808080u);
            // Exact 2*(x-(x>=128?128:0)), always in [0,254].
            C3D_TexEnvSrc(env+4,C3D_RGB,GPU_TEXTURE0,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+4,C3D_RGB,GPU_SUBTRACT);C3D_TexEnvScale(env+4,C3D_RGB,GPU_TEVSCALE_2);
            // GX mix(IA4.intensity,wrapped_RGB,IA4.alpha); final GX A=0.
            C3D_TexEnvSrc(env+5,C3D_RGB,GPU_PREVIOUS,GPU_TEXTURE1,GPU_TEXTURE1);
            C3D_TexEnvOpRgb(env+5,0,0,GPU_TEVOP_RGB_SRC_ALPHA);
            C3D_TexEnvFunc(env+5,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+5,C3D_Alpha,GPU_CONSTANT,0,0);C3D_TexEnvColor(env+5,0);
            out=6;++i;continue;
        }
        if(i==0&&!out&&count==2&&s->badAlpha==DD_ALPHA_KOOPA_GLOW79){
            // P = regular textured vertex lighting. GX A = (255 - RAS.a) >> 1.
            // Convert inverse alpha x via min(x,254) before multiplying by 128:
            // floor(min(x,254)*128/255)==floor(x/2) for all 256 possible x.
            unsigned constant=0;
            if(!channelInputs(env+0,s,0,map,layout,&constant,(unsigned char[]){15,8,10,15}))return 0;
            C3D_TexEnvSrc(env+0,C3D_Alpha,GPU_PRIMARY_COLOR,GPU_CONSTANT,0);
            C3D_TexEnvOpAlpha(env+0,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,0,0);
            C3D_TexEnvFunc(env+0,C3D_Alpha,GPU_ADD);C3D_TexEnvColor(env+0,(constant&0xffffffu)|0x01000000u);
            C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_SUBTRACT);C3D_TexEnvColor(env+1,0x01000000u);
            C3D_TexEnvSrc(env+2,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+2,C3D_Alpha,GPU_MODULATE);C3D_TexEnvColor(env+2,0x80000000u);
            // Preserve P independently while G = BRK.C0.rgb * A, then average
            // without saturating P+G (which can exceed 255). Keep A untouched.
            // GX/PICA normalization of products/weight is bounded to 1/255.
            C3D_TexEnvSrc(env+3,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,0);
            C3D_TexEnvOpRgb(env+3,0,GPU_TEVOP_RGB_SRC_ALPHA,0);
            C3D_TexEnvFunc(env+3,C3D_RGB,GPU_MODULATE);C3D_TexEnvColor(env+3,ddTextures.reg[1]);
            C3D_TexEnvSrc(env+4,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,GPU_CONSTANT);
            C3D_TexEnvFunc(env+4,C3D_RGB,GPU_INTERPOLATE);C3D_TexEnvColor(env+4,0x00808080u);
            bufferMask=1;out=5;++i;continue;
        }
        if(ddPuddleActiveBook>=3&&ddPuddleActiveBook<=5&&!out&&!i&&count==1&&proj&&s->coord==1&&s->map==1&&ddTextures.image[1].data==ddPuddleActivePage&&ddPuddleActivePage){
           map[1]=1;C3D_TexEnvSrc(env+out++,C3D_Both,GPU_TEXTURE1,0,0);continue;
        }
        if(ddPuddleActiveBook&&ddPuddleActiveBook<=2&&!out&&!i&&count==1&&proj&&s->coord==1&&s->map==1&&ddTextures.image[1].data==ddPuddleActivePage&&ddPuddleActivePage){
            unsigned k=ddPuddleActiveBook-1;map[1]=1;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE1,0,0);
            C3D_TexEnvOpAlpha(env+out,GPU_TEVOP_A_SRC_G,0,0);
            C3D_TexEnvColor(env+out++,k?0u:0x700u);
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_Both,GPU_MODULATE);C3D_TexEnvColor(env+out++,ddPuddleGain[k]);
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_Both,GPU_ADD);C3D_TexEnvColor(env+out++,ddPuddleLow[k]);
            continue;
        }
        // PAL beach / ceremony. Each TEV stage below consumes the original
        // BMD selectors. Split K0 and C0 across two PICA constant registers.
        if(i==0&&!out&&!ddTextures.indirect[0]&&!ddTextures.swapMode[0]&&
           !ddTextures.swapTable[0]&&ddTextures.kColor[0]==12&&ddTextures.kAlpha[0]==28){
            const DDTextures *t=&ddTextures;
            unsigned k=t->konst[0];
            if(count==1&&t->gens&&!t->badGen[0]&&
               ((!memcmp(s,&(DDStage){{14,2,8,8},{7,7,7,6},0,0,0,0},sizeof *s)&&
                 ((k==0xb4ff5a00u&&t->gens==2&&t->indCount==1&&t->waveMesh&&
                   t->waveMesh==t->sourceMesh&&!t->waveShape&&t->image[0].w==128&&t->image[0].h==128&&
                   t->image[1].fmt==3&&t->image[1].w==32&&t->image[1].h==32)||
                  (t->image[0].w==256&&t->image[0].h==256&&
                 (k==0xf0ff5300u||(k==0x80ff5300u&&t->image[0].s==1&&t->image[0].t==1&&((t->gens==2&&t->indCount==1&&t->waveMesh&&t->waveMesh==t->sourceMesh&&(t->waveShape==0||t->waveShape==20))||(t->gens==1&&!t->indCount&&!t->waveMesh&&!t->sourceMesh&&(t->waveShape==0||t->waveShape==2)))))))&&t->reg[1]==0xffa5a5a5u&&t->image[0].fmt==0)||
                (!memcmp(s,&(DDStage){{14,2,8,15},{7,7,7,6},0,0,0,0},sizeof *s)&&
                 k==0x64140000u&&t->reg[1]==0x00fffad2u&&t->image[0].fmt==14&&
                 t->image[0].w==128&&t->image[0].h==128))){
                map[0]=0;
                C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,0,0);
                C3D_TexEnvColor(env+out++,k);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,t->reg[1]);
                if(s->rgb[3]==8){
                    if(t->image[0].w==256){
                        // Only yo_wave_tex. Preserve the original blue and opacity,
                        // but add 38% of the crest rather than full white.
                        C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,GPU_PREVIOUS);
                        C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
                        C3D_TexEnvColor(env+out,0xff606060u);
                    }else{
                        C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_TEXTURE0,0);
                        C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                    }
                    C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                    out++;
                }
                continue;
            }
            if(count==1&&!t->gens&&!t->indCount&&k==0x80ff5a00u&&
               !memcmp(s,&(DDStage){{12,15,15,14},{7,7,7,6},0,0,255,255},sizeof *s)){
                // saturate(1+K0), K0.a
                C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,0,0);
                C3D_TexEnvColor(env+out++,k|0xffffffu);
                continue;
            }
            if(count==2&&t->waveMesh&&t->waveMesh==t->sourceMesh&&t->gens==2&&!t->indCount&&!t->indirect[1]&&!t->swapMode[1]&&
               !t->badGen[0]&&!t->badGen[1]&&t->image[0].fmt==0&&t->image[1].fmt==0&&
               t->image[0].w==128&&t->image[0].h==128&&t->image[1].w==128&&t->image[1].h==128&&
               !memcmp(s,&(DDStage){{15,15,15,8},{7,7,7,4},0,0,0,0},sizeof *s)&&
               !memcmp(s+1,&(DDStage){{15,8,0,15},{7,4,0,7},1,1,1,1},sizeof *s)){
                map[0]=0;map[1]=1;
                C3D_TexEnvSrc(env+out++,C3D_Both,GPU_TEXTURE0,0,0);
                C3D_TexEnvSrc(env+out,C3D_Both,GPU_TEXTURE1,GPU_PREVIOUS,0);
                C3D_TexEnvFunc(env+out,C3D_Both,GPU_MODULATE);
                // Both animated glint samples remain active. Reduce peak RGB
                // gain from four to two, and leave alpha at its default 1x.
                C3D_TexEnvScale(env+out,C3D_RGB,GPU_TEVSCALE_2);
                out++;i++;continue;
            }
        }

        unsigned constant=0;
        if(!i&&!out&&s->badAlpha==131){
            // I4 intensity is 3..11, so the unclamped negative GX product
            // always wraps once. Keep the transparent water out of other TEVs.
            if((count!=1&&count!=2)||ddTextures.indCount||ddTextures.gens!=count)return 0;
            map[0]=0;
            const unsigned c=ddTextures.reg[1];
            C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env,(c&0xff000000u)|0xffffffu);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvOpAlpha(env+1,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,0,0);
            C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_ADD);
            C3D_TexEnvColor(env+1,(c&0xffffffu)|0x01000000u);
            out=2;
            if(count==2){
                // max(0,prev-T1*K0.a) = 1-saturate(T1*K0.a+1-prev).
                map[1]=1;
                C3D_TexEnvSrc(env+2,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
                C3D_TexEnvOpRgb(env+2,0,0,GPU_TEVOP_RGB_ONE_MINUS_SRC_COLOR);
                C3D_TexEnvFunc(env+2,C3D_RGB,GPU_MULTIPLY_ADD);
                C3D_TexEnvColor(env+2,(ddTextures.konst[0]>>24)*0x010101u);
                C3D_TexEnvSrc(env+3,C3D_RGB,GPU_PREVIOUS,0,0);
                C3D_TexEnvOpRgb(env+3,GPU_TEVOP_RGB_ONE_MINUS_SRC_COLOR,0,0);
                out=4;++i;
            }
            continue;
        }
        if(!i&&!out&&count==1&&s->badRGB==130){
            if(ddTextures.indCount||s->map||s->coord||s->badAlpha||ddTextures.gens!=2)return 0;
            // K0 is carried to stage 1 so it can add C0 * TEXC before scaling.
            map[0]=0;
            C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env,ddTextures.konst[0]);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvScale(env+1,C3D_RGB,GPU_TEVSCALE_2);
            C3D_TexEnvColor(env+1,ddTextures.reg[1]);
            out=2;continue;
        }
        if(!i&&!out&&count==1&&s->badRGB==164){
            if(s->map||s->coord||ddTextures.gens!=2||ddTextures.indCount)return 0;
            map[0]=0;
            // RGB = sat(2*(C0*T + C0 - 0.5)), A = sat(C0.a*Ta + K0.a).
            C3D_TexEnvSrc(env,C3D_Both,GPU_CONSTANT,GPU_TEXTURE0,0);
            C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
            C3D_TexEnvColor(env,ddTextures.reg[1]);
            C3D_TexEnvSrc(env+1,C3D_Both,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_ADD_SIGNED);
            C3D_TexEnvScale(env+1,C3D_RGB,GPU_TEVSCALE_2);
            C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_ADD);
            C3D_TexEnvColor(env+1,(ddTextures.reg[1]&0xffffffu)|(ddTextures.konst[0]&0xff000000u));
            out=2;continue;
        }
        if(!i&&!out&&count==1&&(s->badRGB==DD_RGB_INDIRECT_K0_C0||s->badRGB==DD_RGB_C0_K0)){
            if(s->coord||s->map||ddTextures.indCount||ddTextures.indirect[0]||
               ddTextures.badGen[0]||ddTextures.swapMode[0]||ddTextures.swapTable[0])return 0;
            map[0]=0;
            const unsigned K=ddTextures.konst[0],C=ddTextures.reg[1];
            const int outer=s->badRGB==DD_RGB_INDIRECT_K0_C0;
            // Outer: 2*(mix(K,C,T)+K-1/2), 2*(Ka*(1-Ta)+Ka-1/2).
            // Inner: mix(C,K,T), 2*Ka*Ta. Only one constant per stage.
            C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env,outer?K:C);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvColor(env+1,outer?C:K);
            C3D_TexEnv *alphaStage=outer?env:env+1;
            C3D_TexEnvSrc(alphaStage,C3D_Alpha,GPU_CONSTANT,GPU_TEXTURE0,0);
            C3D_TexEnvFunc(alphaStage,C3D_Alpha,GPU_MODULATE);
            if(outer){
                C3D_TexEnvOpAlpha(env,0,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,0);
                C3D_TexEnvSrc(env+2,C3D_Both,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+2,C3D_Both,GPU_ADD_SIGNED);
                C3D_TexEnvScale(env+2,C3D_Both,GPU_TEVSCALE_2);
                C3D_TexEnvColor(env+2,K);out=3;
            }else{
                C3D_TexEnvScale(env+1,C3D_Alpha,GPU_TEVSCALE_2);out=2;
            }
            continue;
        }
        if(!i&&!out&&count==2&&s->badRGB>=124&&s->badRGB<=126){
            if(ddTextures.gens!=2||ddTextures.indCount||s->map||s->coord||
               s[1].map!=1||s[1].coord!=1||ddTextures.badGen[0]||ddTextures.badGen[1]||
               ddTextures.swapMode[0]||ddTextures.swapMode[1]||ddTextures.swapTable[0]||
               !ddTextures.image[0].data||ddTextures.image[0].data!=ddTextures.image[1].data||
               ddTextures.image[0].fmt||ddTextures.image[1].fmt)return 0;
            // I4 sampled twice through independent BTK transforms. Save C1 in
            // the delayed RGB buffer for the final PREV-weighted interpolation.
            map[0]=0;map[1]=1;
            C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env,ddTextures.reg[2]);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_CONSTANT,GPU_TEXTURE0,0);
            C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env+1,ddTextures.reg[1]);
            if(s->badRGB!=125){
                bufferMask=1;
                C3D_TexEnvSrc(env+2,C3D_RGB,s->badRGB==124?GPU_CONSTANT:GPU_PRIMARY_COLOR,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS);
                C3D_TexEnvFunc(env+2,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+2,ddTextures.reg[1]);
            }
            C3D_TexEnvSrc(env+2,C3D_Alpha,GPU_PREVIOUS,GPU_TEXTURE1,0);
            C3D_TexEnvFunc(env+2,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvScale(env+2,C3D_Both,GPU_TEVSCALE_2);
            out=3;++i;continue;
        }
        if(!i&&!out&&count==2&&s->badRGB>=DD_PLUME_FOAM&&s->badRGB<=DD_PLUME_DARK){
            const unsigned mode=s->badRGB,c0=ddTextures.reg[1],c1=ddTextures.reg[2];
            if(ddTextures.gens!=2||ddTextures.indCount||s->map||s->coord||
               s[1].map!=1||s[1].coord!=1||ddTextures.badGen[0]||ddTextures.badGen[1])return 0;
            map[0]=0;map[1]=1;
            if(mode>=DD_PLUME_RING){
                // Ripple: saturate(T0.a*A0 - 1/2), then double the sum
                // with T1.a*A0. RGB is T0*C0 or mix(C1,C0,T0).
                C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,0,0);
                C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
                C3D_TexEnvColor(env,(c0&0xff000000u)|(mode==DD_PLUME_DARK?(c1&0xffffffu):0));
                C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+1,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_ADD_SIGNED);
                C3D_TexEnvColor(env+1,c0&0xffffffu);
                C3D_TexEnvSrc(env+2,C3D_Alpha,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
                C3D_TexEnvFunc(env+2,C3D_Alpha,GPU_MULTIPLY_ADD);
                C3D_TexEnvScale(env+2,C3D_Alpha,GPU_TEVSCALE_2);
                C3D_TexEnvColor(env+2,c0);out=3;
            }else{
                // Preserve both products in separate lanes. The edge variants
                // double and saturate the first product BEFORE subtracting.
                const int edge=mode==DD_PLUME_EDGE||mode==DD_PLUME_HALF;
                C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);
                C3D_TexEnvOpRgb(env,GPU_TEVOP_RGB_SRC_ALPHA,0,0);
                C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE1,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
                C3D_TexEnvColor(env,(c1&0xff000000u)|((c0>>24)*0x010101u));
                if(edge)C3D_TexEnvScale(env,C3D_RGB,GPU_TEVSCALE_2);
                C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_PREVIOUS,GPU_PREVIOUS,0);
                C3D_TexEnvOpAlpha(env+1,GPU_TEVOP_A_SRC_R,GPU_TEVOP_A_SRC_ALPHA,0);
                C3D_TexEnvFunc(env+1,C3D_Alpha,GPU_SUBTRACT);
                if(!edge)C3D_TexEnvScale(env+1,C3D_Alpha,GPU_TEVSCALE_2);
                C3D_TexEnvSrc(env+1,C3D_RGB,GPU_CONSTANT,0,0);
                unsigned first=mode==DD_PLUME_FOAM?0x404040u:mode==DD_PLUME_WHITE?0xffffffu:
                               mode==DD_PLUME_HALF?((c1>>1)&0x7f7f7fu):c0;
                C3D_TexEnvColor(env+1,first);out=2;
                if(mode==DD_PLUME_FOAM||mode==DD_PLUME_MUD){
                    C3D_TexEnvSrc(env+2,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE1);
                    C3D_TexEnvFunc(env+2,C3D_RGB,GPU_INTERPOLATE);
                    C3D_TexEnvColor(env+2,c1);out=3;
                }
            }
            ++i;continue;
        }
        int itemSigned232=0;
        if(!i&&!out&&count==2&&s->badRGB==73&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&ddTextures.gens==2&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&!ddTextures.indCount&&
           !ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]){
            unsigned arg[3];unsigned A=ddTextures.reg[1]>>24,shifted=A<<24;
            // J182b: C0.rgb == 0 requires no signed intermediate. In
            // particular the rear seat's A0=128 would overflow a +128 bias.
            const int *n182=ddTextures.negative[1];
            if(!(ddTextures.reg[1]&0xffffffu)&&!(n182[0]|n182[1]|n182[2])){
                map[0]=0;map[1]=1;
                if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){15,8,10,15})||
                   !channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_CONSTANT,0,0);
                C3D_TexEnvColor(env+out++,A*0x010101u);
                ++i;continue;
            }
            for(unsigned k=0;k<3;k++) {
                int d=((ddTextures.reg[1]>>(8*k))&255u)-ddTextures.negative[1][k];
                if((unsigned)ddTextures.negative[1][k]>255)return 0;
                if(d< -128||d+128+(int)A>255)itemSigned232=1;
                shifted|=(unsigned)(d+128)<<(8*k);
            }
            if(!itemSigned232){
            // Preserve the primary texture × real vertex/material lighting
            // without the GX first-stage signed C0, which must NOT saturate.
            map[0]=0;map[1]=1;bufferMask=1;
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){15,8,10,15})||
               !channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            // V'=TEX1*A0+(128+C0) lies in [0,255] by live per-channel proof.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_CONSTANT);
            C3D_TexEnvOpRgb(env+out,0,GPU_TEVOP_RGB_SRC_ALPHA,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvColor(env+out++,shifted);
            // GPU's signed add removes the encoding bias after both terms.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD_SIGNED);++i;continue;
            }
        }
        if(!i&&!out&&count==1&&s->badAlpha==74&&!s->badRGB&&
           s->coord==0&&s->map==0&&ddTextures.gens==1&&!ddTextures.badGen[0]&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.swapMode[0]&&
           !ddTextures.swapTable[0]){
            // floor(min(a,254)*128/255) == a>>1 for all 256 original
            // byte values. min(a,254) = saturated_sub(saturated_add(a,1),1).
            // The whole range matters: a direct K=128 multiply fails at 255.
            if(!channel(env+out,s,0,map,layout,&constant))return 0;
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_ADD);
            C3D_TexEnvColor(env+out++,(constant&0xffffffu)|0x01000000u);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_SUBTRACT);
            C3D_TexEnvColor(env+out++,0x01000000u);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,0x80000000u);continue;
        }
        if(!out&&!i&&count==2&&s->badRGB==75&&ddTextures.gens==2&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&!ddTextures.indCount&&
           !ddTextures.indirect[0]&&!ddTextures.indirect[1]&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]){
            map[0]=0;map[1]=1;bufferMask=1;
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){15,8,10,15})||
               !channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            // C1rgb and its replicated alpha are distinct GX values but
            // physically the very same PICA RGBA constant with two swizzles.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_CONSTANT,GPU_TEXTURE1);
            C3D_TexEnvOpRgb(env+out,GPU_TEVOP_RGB_SRC_ALPHA,0,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);++i;continue;
        }
        if(!out&&!i&&count==2&&s->badRGB==76&&ddTextures.gens==2&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&!ddTextures.indCount&&
           !ddTextures.indirect[0]&&!ddTextures.indirect[1]&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]){
            map[0]=0;map[1]=1;
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){15,15,15,14}))return 0;
            C3D_TexEnvColor(env+out++,constant);constant=0;
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){0,8,10,15})||
               !channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvColor(env+out++,((ddTextures.reg[1]>>25)&127u)*0x010101u);++i;continue;
        }
        if(!i&&!out&&count==1&&s->badRGB==DD_RGB_SCALE_X4&&!s->badAlpha&&
           s->coord==1&&!s->map&&ddTextures.envEnabled==DD_ENV_VIEW_SECOND_PROJ&&
           !memcmp(s->rgb,(unsigned char[]){10,8,14,15},4)&&
           !memcmp(s->alpha,(unsigned char[]){7,4,5,7},4)){
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){15,15,15,14}))return 0;
            C3D_TexEnvScale(env+out,C3D_RGB,GPU_TEVSCALE_1);
            C3D_TexEnvColor(env+out++,constant);constant=0;
            if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){10,8,0,15})||
               !channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);continue;
        }
        if(!out&&!i&&count==2&&s->badAlpha==77&&ddTextures.gens==2&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]){
            map[0]=0;map[1]=1;bufferMask=2;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,249u|(109u<<8)|(255u<<16));
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,64u|(146u<<8)|(255u<<16));
            // I8 shares RGB and alpha. Exact finite identity on bytes:
            // max((a*249/255)*64/255,(a*109/255)*146/255)==a*125/512
            // (all divisions here are integer). Keep the first result in
            // the combiner buffer while alpha computes the positive difference.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_CONSTANT,GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,GPU_TEVOP_RGB_SRC_ALPHA,0,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_PREVIOUS,0);
            C3D_TexEnvOpAlpha(env+out,GPU_TEVOP_A_SRC_G,GPU_TEVOP_A_SRC_R,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_SUBTRACT);
            C3D_TexEnvColor(env+out++,(ddTextures.reg[3]&0xffffffu)|0xff000000u);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_TEXTURE1,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
            C3D_TexEnvOpAlpha(env+out,0,GPU_TEVOP_A_SRC_R,0);
            C3D_TexEnvFunc(env+out++,C3D_Alpha,GPU_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE1,GPU_PREVIOUS,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out++,C3D_Alpha,GPU_MULTIPLY_ADD);++i;continue;
        }
        // DD_SHINE263. miniGame_shine: signed (U - raster/2)/2 + V*K0.a.
        // Add the positive terms before subtracting. K0.a <= 127/255
        // guarantees the sum fits the PICA buffer even on a white texel.
        if(!out&&!i&&count==2&&s->badRGB==163&&ddTextures.gens==2&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           ddTextures.envEnabled==DD_ENV_VIEW_SECOND_PROJ&&ddTextures.kColor[1]==28&&
           (ddTextures.konst[0]>>24)<=127){
            map[0]=0;map[1]=1;bufferMask=2;
            C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env,0x808080u);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_MULTIPLY_ADD);
            C3D_TexEnvColor(env+1,(ddTextures.konst[0]>>24)*0x010101u);
            C3D_TexEnvSrc(env+2,C3D_RGB,GPU_PRIMARY_COLOR,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+2,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env+2,0x404040u);
            C3D_TexEnvSrc(env+3,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+3,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvScale(env+3,C3D_RGB,GPU_TEVSCALE_2);
            C3D_TexEnvSrc(env+3,C3D_Alpha,GPU_PRIMARY_COLOR,0,0);
            out=4;++i;continue;
        }
        if(!out&&!i&&count==2&&s->badRGB==78&&ddTextures.gens==2&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !ddTextures.badGen[0]&&!ddTextures.badGen[1]&&s->coord==0&&s->map==0&&
           ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           ddTextures.lit[0]){
            map[0]=0;map[1]=1;bufferMask=3;
            // GX: ((U-H)/2 + V/2)*2, H=RAS/2; signed unclamped U-H.
            // Saturating before V would drop negative values, while adding
            // U+V before H would clip highlights. Save both halves on-chip:
            // F = pos(U-H) + pos(V - pos(H-U)).
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PRIMARY_COLOR,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,0x808080u);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE0,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_TEXTURE0,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
            if(!channel(env+out,ddTextures.tev+1,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);++i;continue;
        }
        // GX clamp(tex0*ras - D + tex1*K0), preserving tex0 alpha.
        // As with the signed reflection path below, defer clamping until
        // both positive and negative contributions have been combined.
        if(!out&&!i&&count==2&&s->badRGB==127){
            const unsigned d=0x32321e;
            map[0]=0;map[1]=1;bufferMask=5;
            if(!channelInputs(env,s,0,map,layout,&constant,(unsigned char[]){15,10,8,15})||
               !channel(env,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env,constant);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_SUBTRACT);C3D_TexEnvColor(env+1,d);
            C3D_TexEnvSrc(env+2,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+2,C3D_RGB,GPU_MULTIPLY_ADD);C3D_TexEnvColor(env+2,ddTextures.konst[0]);
            C3D_TexEnvSrc(env+3,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS_BUFFER,0);
            C3D_TexEnvFunc(env+3,C3D_RGB,GPU_SUBTRACT);C3D_TexEnvColor(env+3,d);
            C3D_TexEnvSrc(env+4,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
            C3D_TexEnvFunc(env+4,C3D_RGB,GPU_SUBTRACT);
            out=5;++i;continue;
        }
        if(!out&&!i&&count==2&&(itemSigned232||s->badRGB==79||s->badRGB==80)){
            map[0]=0;map[1]=1;unsigned neg=0;
            for(unsigned j=0;j<3;j++){
                if((unsigned)ddTextures.negative[1][j]>255)return 0;
                neg|=(unsigned)ddTextures.negative[1][j]<<(8*j);
            }
            if(!channelInputs(env+out,s,0,map,layout,&constant,itemSigned232?
                    (unsigned char[]){15,8,10,15}:(unsigned char[]){15,10,8,15})||
               !channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            // U = primary * light, H = -C0, V = reflected luma * A0.
            // The two saturated magnitudes are mutually exclusive.  When
            // U-H<0, pos(U-H)+V is just V and cannot overflow; otherwise
            // its saturation already equals the final GX clamp.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            unsigned pos232=ddTextures.reg[1]&0xffffffu;
            // All-positive C0 can saturate before adding the nonnegative reflection.
            C3D_TexEnvFunc(env+out,C3D_RGB,neg?GPU_SUBTRACT:GPU_ADD);
            C3D_TexEnvColor(env+out++,neg?neg:pos232);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE1,GPU_CONSTANT,GPU_PREVIOUS);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            if(itemSigned232)C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,0x010101u*(ddTextures.reg[1]>>24));
            if(s->badRGB==79||itemSigned232){
               bufferMask=5; // stage 0 U and stage 2 pos(U-H)+V
               C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS_BUFFER,0);
               C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
               C3D_TexEnvColor(env+out++,neg);
               C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS_BUFFER,GPU_PREVIOUS,0);
               C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_SUBTRACT);
            }
            // In mixed-sign RGB the signed path has already saturated the
            // negative lanes. Add the disjoint positive lanes last, keeping
            // the original buffer stages 0 & 2. At most 5 + 1 stages.
            if(neg && pos232){
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                C3D_TexEnvColor(env+out++,pos232);
            }
            ++i;continue;
        }
        // No constant lane and no channel swap: exact common RGB/A TEX0*RAS.
        // This is a compile-time specialization, not a render-state cache.
        // Unknown stages, register material, indirect and particles still
        // take the original compiler. Setup, TMtx, lighting, UV and upload
        // are untouched, including sampler binding and subsequent project.
        static const DDStage simpleVtx={{15,8,10,15},{7,4,5,7},0,0,0,0};
        if(count==1&&!ddParticleTint&&!memcmp(s,&simpleVtx,sizeof simpleVtx)&&
           ddTextures.gens&&!ddTextures.badGen[0]&&!ddTextures.indirect[0]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapTable[0]&&
           !ddTextures.lit[2]&&!ddTextures.materialReg[2]&&
           (!ddTextures.materialReg[0]||ddTextures.lit[0])){
            map[0]=0;
            C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
            C3D_TexEnvColor(env,0);
            out=1;continue;
        }
        // Original OptionBack and RecordBack B_mozi:
        // stage 0 = lerp(C0,C1,TEX0), A=TEX0A;
        // stage 1 = CPREV + lerp(C2,CPREV,TEX1), A=C2A*APREV.
        // The GX registers are independent, animated, and signed; only a
        // live byte range and the precise two-stage UI signature permit this.
        if(!i&&count==2&&!out&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !s->badRGB&&!s->badAlpha&&!ddTextures.tev[1].badRGB&&!ddTextures.tev[1].badAlpha&&
           s->coord==0&&s->map==0&&ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           ddTextures.gens==2&&!ddTextures.badGen[0]&&!ddTextures.badGen[1]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           !memcmp(s->rgb,(unsigned char[]){2,4,8,15},4)&&!memcmp(s->alpha,(unsigned char[]){7,7,7,4},4)&&
           !memcmp(ddTextures.tev[1].rgb,(unsigned char[]){6,0,8,0},4)&&
           !memcmp(ddTextures.tev[1].alpha,(unsigned char[]){7,3,0,7},4)){
            extern short ddSelectReg[4][4];
            int legal=1;
            for(int q=1;q<=3;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            if(legal){
                map[0]=0;map[1]=1;bufferMask=2;
                constant=ddTextures.reg[1];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
                constant=ddTextures.reg[3];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,GPU_TEXTURE1);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                if(!channel(env+out,ddTextures.tev+1,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
                C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);
                ++i;continue;
            }
        }
        if(!i&&count==2&&!out&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !s->badRGB&&!s->badAlpha&&!ddTextures.tev[1].badRGB&&!ddTextures.tev[1].badAlpha&&
           s->coord==0&&s->map==0&&ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           ddTextures.gens==2&&!ddTextures.badGen[0]&&!ddTextures.badGen[1]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           ddTextures.kColor[0]>=12&&ddTextures.kColor[0]<16&&
           !memcmp(s->rgb,(unsigned char[]){14,4,8,15},4)&&!memcmp(s->alpha,(unsigned char[]){7,7,7,4},4)&&
           !memcmp(ddTextures.tev[1].rgb,(unsigned char[]){6,2,8,0},4)&&
           !memcmp(ddTextures.tev[1].alpha,(unsigned char[]){7,5,0,7},4)){
            extern short ddSelectReg[4][4];int legal=1;
            for(int q=1;q<=3;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            if(legal){
                map[0]=0;map[1]=1;bufferMask=2;
                constant=ddTextures.konst[ddTextures.kColor[0]-12];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
                constant=ddTextures.reg[3];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,ddTextures.tev+1,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE1);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
                C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);
                ++i;continue;
            }
        }
        // Final PAL StaffRoll_19 LOGO_19: clamped C2+lerp(C0,C1,TEX0),
        // alpha TEX0A*C2A, then multiply both channels by their rasters.
        if(!i&&count==2&&!out&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !s->badRGB&&!s->badAlpha&&!ddTextures.tev[1].badRGB&&!ddTextures.tev[1].badAlpha&&
           s->coord==0&&s->map==0&&ddTextures.tev[1].coord==255&&ddTextures.tev[1].map==255&&
           ddTextures.gens==1&&!ddTextures.badGen[0]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           !memcmp(s->rgb,(unsigned char[]){2,4,8,6},4)&&!memcmp(s->alpha,(unsigned char[]){7,4,3,7},4)&&
           !memcmp(ddTextures.tev[1].rgb,(unsigned char[]){15,10,0,15},4)&&
           !memcmp(ddTextures.tev[1].alpha,(unsigned char[]){7,5,0,7},4)){
            extern short ddSelectReg[4][4];
            int legal=1;
            for(int q=1;q<=3;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            if(legal){
                map[0]=0;
                constant=ddTextures.reg[1];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                C3D_TexEnvColor(env+out++,ddTextures.reg[3]);
                continue;
            }
        }
        // PAL SelectMemoryCard MemP_A/B: lerp(C1,C0,TEX0), then
        // CPREV + lerp(K,C2,TEX1). Alpha is TEX0A*RASA then APREV.
        if(!i&&count==2&&!out&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !s->badRGB&&!s->badAlpha&&!ddTextures.tev[1].badRGB&&ddTextures.tev[1].badAlpha==6&&
           s->coord==0&&s->map==0&&ddTextures.tev[1].coord==1&&ddTextures.tev[1].map==1&&
           ddTextures.gens==2&&!ddTextures.badGen[0]&&!ddTextures.badGen[1]&&
           !ddTextures.swapMode[0]&&!ddTextures.swapMode[1]&&!ddTextures.swapTable[0]&&
           ddTextures.kColor[1]>=12&&ddTextures.kColor[1]<16&&
           !memcmp(s->rgb,(unsigned char[]){4,2,8,15},4)&&!memcmp(s->alpha,(unsigned char[]){7,4,5,7},4)&&
           !memcmp(ddTextures.tev[1].rgb,(unsigned char[]){14,6,8,0},4)&&
           !memcmp(ddTextures.tev[1].alpha,(unsigned char[]){7,7,7,0},4)){
            extern short ddSelectReg[4][4];int legal=1;
            for(int q=1;q<=3;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            if(legal){
                map[0]=0;map[1]=1;bufferMask=2;
                constant=ddTextures.reg[2];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                C3D_TexEnvColor(env+out++,ddTextures.konst[ddTextures.kColor[1]-12]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE1);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[3]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
                C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);
                ++i;continue;
            }
        }
        // (0,0,0,APREV), no clamp: exactly APREV, provided a prior stage
        // clamped its result. Do not silently accept arbitrary unclamped sums.
        int keepA=0;
        if(s->badAlpha==6&&i&&!memcmp(s->alpha,(unsigned char[]){7,7,7,0},4)){
            int prev=(int)i-1;
            while(prev>=0&&ddTextures.tev[prev].badAlpha==6&&!memcmp(ddTextures.tev[prev].alpha,(unsigned char[]){7,7,7,0},4))--prev;
            keepA=prev>=0&&ddTextures.tev[prev].badAlpha==0;
        }
        // The highlight multiplies the prior clamped alpha by a sampled alpha.
        // Even with the final GX clamp disabled this cannot leave [0,255].
        if(i==1&&count==2&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.indirect[1]&&
           !memcmp(&ddTextures.tev[0],&(DDStage){{15,12,8,15},{7,2,4,7},0,0,0,0},sizeof(DDStage))&&
           !memcmp(s,&(DDStage){{15,2,0,15},{7,4,0,7},0,6,1,1},sizeof(DDStage))&&
           ddDialogUnsigned(1)&&ddDialogUnsigned(2))keepA=1;
        if(i==0&&count==1&&out==0&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&!ddTextures.indCount&&!ddTextures.indirect[0]){
            // Window contents: GX's constant ONE is factor 256/256, so
            // lerp(C1,C0,ONE) is exactly C0. Preserve original live raster alpha.
            if(!memcmp(s,&(DDStage){{4,2,12,15},{5,7,7,7},0,0,255,255},sizeof(DDStage))&&ddDialogUnsigned(1)){
                constant=ddTextures.reg[1];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);continue;
            }
            extern unsigned char ddSelectSub[16];
            // Glyph face: clamp(RAS - lerp(C1,C0,TEX0)); A=TEX0.a*A0.
            // Only exact clamped SUB with no bias/scale and ordinary byte registers.
            if(ddSelectSub[0]&&!memcmp(s,&(DDStage){{4,2,8,10},{7,4,1,7},1,0,0,0},sizeof(DDStage))&&
               ddDialogUnsigned(1)&&ddDialogUnsigned(2)){
                constant=ddTextures.reg[2];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                constant=0;
                if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){0,2,8,15}))return 0;
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,constant);
                constant=0;
                if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){10,15,15,0}))return 0;
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,constant);continue;
            }
        }
        if(!i&&!out&&count==1&&s->badRGB==94&&!s->badAlpha&&!ddTextures.indCount){
            map[0]=0;
            C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
            if(s->rgb[1]==2)C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvColor(env,(ddTextures.konst[0]&0xff000000u)|(ddTextures.reg[1]&0xffffffu));
            out=1;continue;
        }
        // GX_CS_DIVIDE_2 on RGB only. One geometry submission. Use
        // the ordinary product inputs (vertex/register and map), then
        // halve PREV.rgb while forwarding PREV.a untouched.
        if(!i && !out && count==1 && s->badRGB==93 && !s->badAlpha &&
           !ddTextures.indirect[0] && !ddTextures.indCount &&
           !__builtin_memcmp(s,(const unsigned char[]){15,8,10,15,7,4,5,7},8)){
            unsigned color=0;
            if(!channelInputs(env,s,0,map,layout,&color,s->rgb) ||
               !channel(env,s,1,map,layout,&color))return 0;
            C3D_TexEnvColor(env,color);
            C3D_TexEnvSrc(env+1,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+1,C3D_RGB,GPU_MODULATE);
            C3D_TexEnvSrc(env+1,C3D_Alpha,GPU_PREVIOUS,0,0);
            C3D_TexEnvColor(env+1,0x80808080u);
            out=2;continue;
        }
        if(ddTextures.indirect[i]||s->badRGB==DD_RGB_UNSUPPORTED||(!keepA&&(s->badAlpha==1||s->badAlpha>5))){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
        if(s->badAlpha==4||s->badAlpha==5){
            unsigned n=s->badAlpha==4?3:2;
            if(out+n>6)return 0;
            // Stage A: preserve p=previous alpha as RGB while computing
            // q=lerp(p,RASA,TEXA) or RASA*TEXA in alpha with actual GX swaps.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,0,0);
            C3D_TexEnvOpRgb(env+out,GPU_TEVOP_RGB_SRC_ALPHA,0,0);
            if(!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            if(s->badAlpha==4){
                // alpha=(p+q-0.5)/2. Average first; adding first would
                // saturate positive highlights prematurely.
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_PREVIOUS,GPU_CONSTANT);
                C3D_TexEnvOpAlpha(env+out,GPU_TEVOP_A_SRC_R,GPU_TEVOP_A_SRC_ALPHA,GPU_TEVOP_A_SRC_ALPHA);
                C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,0x80000000u);
                constant=0x40000000u;
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_SUBTRACT);
            }else{
                // alpha=2*(p+q-0.5), with the correct signed add before scale.
                constant=0;
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,GPU_PREVIOUS,0);
                C3D_TexEnvOpAlpha(env+out,GPU_TEVOP_A_SRC_R,GPU_TEVOP_A_SRC_ALPHA,GPU_TEVOP_A_SRC_ALPHA);
                C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_ADD_SIGNED);
                C3D_TexEnvScale(env+out,C3D_Alpha,GPU_TEVSCALE_2);
            }
            if(!channel(env+out,s,0,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            continue;
        }
        if(!i&&count==2&&!ddParticleTint&&!s->badRGB&&!s->badAlpha&&
           !memcmp(s->rgb,(unsigned char[]){14,12,8,15},4)&&
           !memcmp(s->alpha,(unsigned char[]){6,7,7,4},4)&&
           ddTextures.tev[1].badRGB==7&&ddTextures.tev[1].badAlpha==7&&
           !ddTextures.indirect[1]&&ddTextures.kColor[0]>=12&&ddTextures.kColor[0]<16){
            // GX0: RGB lerp(K,1,T0); A=Kalpha+T0alpha. GX1:
            // RGB=(prevRGB+T1)/2; A=prevA*T1alpha+T1alpha-1/2.
            // Do not saturate the RGB sum before division or the alpha sum
            // before signed subtraction. All source swaps remain live.
            int tr[2],ta[2];GPU_TEVSRC tex[2];
            for(unsigned j=0;j<2;j++){
                DDStage *q=ddTextures.tev+j;unsigned unit=q->coord;
                if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||q->map>=8||
                    (map[unit]>=0&&map[unit]!=q->map))return 0;
                tr[j]=operand(swap(q,1),layout[unit],0,0);ta[j]=operand(swap(q,1),layout[unit],1,1);
                if(tr[j]<0||ta[j]<0)return 0;
                map[unit]=q->map;tex[j]=unit?GPU_TEXTURE1:GPU_TEXTURE0;
            }
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,0xffffffffu);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,tex[0]);
            C3D_TexEnvOpRgb(env+out,0,0,tr[0]);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            constant=ddTextures.konst[ddTextures.kColor[0]-12]&0xffffffu;
            if(!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            C3D_TexEnvSrc(env+out,C3D_RGB,tex[1],GPU_PREVIOUS,GPU_CONSTANT);
            C3D_TexEnvOpRgb(env+out,tr[1],0,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+out,C3D_Alpha,tex[1],GPU_PREVIOUS,0);
            C3D_TexEnvOpAlpha(env+out,ta[1],0,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,0x00808080u);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,tex[1],0);
            C3D_TexEnvOpAlpha(env+out,0,ta[1],0);
            C3D_TexEnvFunc(env+out++,C3D_Alpha,GPU_ADD_SIGNED);
            i++;continue;
        }
        if(!i&&!ddParticleTint&&!s->badRGB&&!memcmp(s->rgb,(unsigned char[]){15,8,10,2},4)){
            const int *q=ddTextures.negative[1];
            unsigned sub=(unsigned)q[0]|(unsigned)q[1]<<8|(unsigned)q[2]<<16,add=ddTextures.reg[1]&0xffffff;
            if(out+1+!!add+!!sub>6)return 0;
            if(!channel(env+out,s,0,map,layout,&constant)||!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            if(sub){
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
                C3D_TexEnvColor(env+out++,sub);
            }
            if(add){
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                C3D_TexEnvColor(env+out++,add);
            }
            continue;
        }
        if(ddParticleTint==2){
            /* Only queued JPA C1,C0,TEX,0 / 0,TEXA,A0,0. Per-quad
               primary contains original C0 RGB and A0. C1 stays constant.
               Operand and sampler map identical to the original two-stage ramp. */
            int r=operand(swap(s,1),layout[0],0,0),a=operand(swap(s,1),layout[0],1,1);if(r<0||a<0)return 0;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PRIMARY_COLOR,GPU_CONSTANT,GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,r);C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
            C3D_TexEnvOpAlpha(env+out,a,0,0);C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
            C3D_TexEnvColor(env+out++,ddTextures.reg[2]);map[0]=0;continue;
        }
        if(ddParticleTint){
            // C0 RGB and TEXA*A0. C0/A0 are constant over each quad,
            // carried in vertex color so changing opacity needn't flush.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PRIMARY_COLOR,0,0);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
            map[0]=0;
            out++;
            continue;
        }
        // Retail English selectmode.blo: only lower the measured unsigned,
        // non-indirect ADD/PREV operands. GX c=(1-T)A+TB+D; both raster
        // material and vertex alpha continue through the original channel().
        const int cursor=!memcmp(s->rgb,(unsigned char[]){12,10,8,15},4)&&
                         !memcmp(s->alpha,(unsigned char[]){7,5,4,7},4);
        const int ttAdd=!memcmp(s->rgb,(unsigned char[]){15,2,8,3},4)&&
                        !memcmp(s->alpha,(unsigned char[]){7,4,5,7},4);
        const int whiteAdd=!memcmp(s->rgb,(unsigned char[]){3,12,8,2},4)&&
                      (!memcmp(s->alpha,(unsigned char[]){4,7,7,7},4)||
                       !memcmp(s->alpha,(unsigned char[]){7,4,5,7},4));
        if(!i&&!s->badRGB&&!s->badAlpha&&(cursor||ttAdd||whiteAdd)&&
           swap(s,1)==0xe4&&swap(s,0)==0xe4&&s->coord<2&&
           s->coord<ddTextures.gens&&!ddTextures.badGen[s->coord]&&s->map<8&&
           !ddTextures.lit[0]&&!ddTextures.lit[2]&&out+2<=6&&
           (cursor||(!ddTextures.negative[1][0]&&!ddTextures.negative[1][1]&&!ddTextures.negative[1][2]))){
            unsigned unit=s->coord;map[unit]=s->map;
            GPU_TEVSRC sample=unit?GPU_TEXTURE1:GPU_TEXTURE0;
            unsigned rgb0=0,rgb1=0;GPU_TEVSRC src0=GPU_CONSTANT;
            if(cursor){
                // Set PREVIOUS=white first. RAS can itself come from
                // the authored material constant rather than vertex color.
                rgb0=0xffffff;rgb1=ddTextures.material[0]&0xffffff;
                src0=ddTextures.materialReg[0]?GPU_CONSTANT:GPU_PRIMARY_COLOR;
            }else{
                unsigned v=ddTextures.reg[1],a0=v>>24;
                for(unsigned c=0;c<3;c++){
                    unsigned c0=(v>>(c*8))&255,base=ttAdd?a0:a0+c0;
                    if(base>255)base=255;
                    rgb0|=base<<(8*c);rgb1|=(ttAdd?c0:255-a0)<<(8*c);
                }
            }
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,rgb0);
            if(cursor){
                C3D_TexEnvSrc(env+out,C3D_RGB,src0,GPU_PREVIOUS,sample);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            }else{
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,sample,GPU_PREVIOUS);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            }
            if(!channel(env+out,s,1,map,layout,&rgb1)){if(ddCourseTraceEnabled)ddCourseTraceFail("select-raster-alpha",__LINE__);return 0;}
            C3D_TexEnvColor(env+out++,rgb1);continue;
        }
        // M4bar stage 1: PREV + (1-T)*K0 + T*C2, with PREV alpha
        // carried. Split into nonnegative terms, so intermediate clamps
        // cannot change the final saturated sum, even for mixed RGB signs.
        if(i==1&&count==2&&!s->badRGB&&(!s->badAlpha||keepA)&&
           !memcmp(s->rgb,(unsigned char[]){14,6,8,0},4)&&
           !memcmp(s->alpha,(unsigned char[]){7,7,7,0},4)&&
           !memcmp(ddTextures.tev[0].rgb,(unsigned char[]){2,4,8,15},4)&&
           s->coord<2&&s->coord<ddTextures.gens&&!ddTextures.badGen[s->coord]&&s->map<8&&
           (map[s->coord]<0||map[s->coord]==s->map)&&swap(s,1)==0xe4&&
           ddTextures.kColor[i]>=12&&ddTextures.kColor[i]<16&&
           !ddTextures.negative[3][0]&&!ddTextures.negative[3][1]&&!ddTextures.negative[3][2]){
            unsigned k=ddTextures.konst[ddTextures.kColor[i]-12],v=ddTextures.reg[3],up=0,dn=0,lo=0;
            for(unsigned c=0;c<3;c++){
                int a=(k>>(8*c))&255,b=(v>>(8*c))&255;
                up|=(unsigned)(b>a?b-a:0)<<(8*c);dn|=(unsigned)(a>b?a-b:0)<<(8*c);
                lo|=(unsigned)(b<a?b:a)<<(8*c);
            }
            if(out+(up!=0)+(dn!=0)+(lo!=0)>6)return 0;
            unsigned unit=s->coord;map[unit]=s->map;GPU_TEVSRC sample=unit?GPU_TEXTURE1:GPU_TEXTURE0;
            for(unsigned pass=0;pass<3;pass++){
                unsigned col=pass==0?up:pass==1?dn:lo;
                if(!col)continue;
                if(pass<2){
                    C3D_TexEnvSrc(env+out,C3D_RGB,sample,GPU_CONSTANT,GPU_PREVIOUS);
                    C3D_TexEnvOpRgb(env+out,pass?GPU_TEVOP_RGB_ONE_MINUS_SRC_COLOR:GPU_TEVOP_RGB_SRC_COLOR,0,0);
                    C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
                }else{
                    C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                    C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                }
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,col);
            }
            continue;
        }
        // J2D black/white mapping (Nintendo logo and PAL option panes).
        // Carry the first RGBA endpoint in PREVIOUS, then lerp RGB and
        // alpha independently. The following GX stage still sees the
        // combined result and can modulate it by the pane vertex color.
        // J2DWindow borders interpolate RGB while taking opacity from
        // the texture and pane vertex, independent of both endpoints.

        // ItemAlarm: RGB = lerp(C0, raster, TEX.rgb), A = lerp(A0,A1,TEX.a).
        // Store C0/A0 in PREVIOUS. The remaining constant has room for
        // A1 and for the live RGB material when raster comes from a register.
        if(!i && count==1 && !out && !ddTextures.sourceMesh && !ddTextures.waveMesh &&
           !ddTextures.indCount && !ddTextures.indirect[0] && !s->badRGB && !s->badAlpha &&
           s->coord==0 && s->map==0 && !memcmp(s->rgb,(unsigned char[]){2,10,8,15},4) &&
           !memcmp(s->alpha,(unsigned char[]){1,2,4,7},4)){
            C3D_TexEnvSrc(env,C3D_Both,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env,ddTextures.reg[1]);
            unsigned endpoint=ddTextures.reg[2];
            if(!channelInputs(env+1,s,0,map,layout,&endpoint,(unsigned char[]){0,10,8,15})||
               !channelInputs(env+1,s,1,map,layout,&endpoint,(unsigned char[]){0,2,4,7}))return 0;
            C3D_TexEnvColor(env+1,endpoint);
            out=2;continue;
        }
        // Original CupCurs: RGB=lerp(C0,C1,TEX); alpha=A1*TEXA,
        // independent of RGB. Keep both CC endpoints and the genuine alpha
        // sampler; do not substitute a vertex-opacity tint.
        // go.blo Start00/01 and goal.blo PICT_001. Pass the alpha
        // expression to channel() so KA is resolved from the live selector.
        int paneAlpha=(!s->badAlpha&&!memcmp(s->alpha,(unsigned char[]){7,6,4,7},4))||
                      !memcmp(s->alpha,(unsigned char[]){7,4,5,7},4)||
                      (!memcmp(s->alpha,(unsigned char[]){7,2,4,7},4)||!memcmp(s->alpha,(unsigned char[]){7,7,7,5},4)||!memcmp(s->alpha,(unsigned char[]){7,7,7,4},4));
        if(!s->badRGB&&!memcmp(s->rgb,(unsigned char[]){2,4,8,15},4)&&
           (paneAlpha||!memcmp(s->alpha,(unsigned char[]){1,2,4,7},4)||
            !memcmp(s->alpha,(unsigned char[]){7,7,7,2},4))){
            unsigned unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map)||out+2>6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            int rgb=operand(swap(s,1),layout[unit],0,0);
            int alpha=operand(swap(s,1),layout[unit],1,1);
            if(rgb<0||(s->alpha[2]==4&&alpha<0)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            map[unit]=s->map;
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,rgb);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            unsigned endpoint=ddTextures.reg[2];
            if(paneAlpha){
                if(!channel(env+out,s,1,map,layout,&endpoint)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            }else if(s->alpha[2]==4){
                C3D_TexEnvOpAlpha(env+out,0,0,alpha);
                C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_INTERPOLATE);
            } // Otherwise REPLACE reads the second endpoint's alpha.
            C3D_TexEnvColor(env+out++,endpoint);
            continue;
        }
        // GX particle ramps interpolate two register colors. PICA has
        // one constant per stage, so carry A through PREVIOUS and use B
        // in the interpolation stage. Alpha still uses the original input.
        const unsigned char *v=s->rgb;
        int rampScale=s->badRGB==DD_RGB_RAMP_X2||s->badRGB==DD_RGB_RAMP_X4;
        if((!s->badRGB||rampScale)&&v[2]==8&&((v[0]==4&&v[1]==2&&v[3]==15)||
                                (v[0]==6&&v[1]==4&&v[3]==2))){
            unsigned unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map)||out+2>6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            int op=operand(swap(s,1),layout[unit],0,0);
            if(op<0){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            map[unit]=s->map;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,ddTextures.reg[v[0]/2]);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,op);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            if(rampScale)C3D_TexEnvScale(env+out,C3D_RGB,
                s->badRGB==DD_RGB_RAMP_X2?GPU_TEVSCALE_2:GPU_TEVSCALE_4);
            constant=ddTextures.reg[v[1]/2];
            if(!channel(env+out,s,1,map,layout,&constant)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            C3D_TexEnvColor(env+out++,constant);
            if(v[3]==2){
                const int *neg=ddTextures.negative[1];
                unsigned sub=neg[0]|neg[1]<<8|neg[2]<<16;
                if(sub&&(ddTextures.reg[1]&0xffffff)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
                if(sub||(ddTextures.reg[1]&0xffffff)){
                    if(out==6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
                    C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                    C3D_TexEnvFunc(env+out,C3D_RGB,sub?GPU_SUBTRACT:GPU_ADD);
                    C3D_TexEnvColor(env+out++,sub?sub:ddTextures.reg[1]);
                }
            }
            continue;
        }
        if(s->badRGB==DD_RGB_PREV_RAMP){
            unsigned unit=s->coord;
            if(i!=1||count!=2||out!=1||s->badAlpha||unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
                (map[unit]>=0&&map[unit]!=s->map)||ddTextures.kColor[i]<12||ddTextures.kColor[i]>=16)return 0;
            int rgb=operand(swap(s,1),layout[unit],0,0);if(rgb<0)return 0;
            map[unit]=s->map;
            // Stage0 CPREV will remain in the delayed RGB-only buffer. At stage1
            // preserve the authored second-stage alpha immediately, while its input
            // APREV still names stage0. Then carry C0 in RGB for the interpolation.
            bufferMask=1;
            constant=ddTextures.reg[1];
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
            if(!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,rgb);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvColor(env+out++,ddTextures.konst[ddTextures.kColor[i]-12]);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
            C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);
            continue;
        }
        // Race2D StartLine second stage: lerp(C0,C1,CPREV) where C0=(0,0,255,0), C1=(255,255,255,255).
        // CPREV/APREV from the first texture read is already clamped. GX 8bit endpoints give
        // (CPREV.r,CPREV.g,255,APREV); a positive blue add saturates to exactly that.
        // Check live signed registers, not merely the lossy unsigned cached copy.
        extern short ddSelectReg[4][4];
        if(i==1&&count==2&&!s->badRGB&&!s->badAlpha&&s->coord==255&&s->map==255&&
           !memcmp(s->rgb,(unsigned char[]){2,4,0,15},4)&&!memcmp(s->alpha,(unsigned char[]){1,2,0,7},4)&&
           !ddTextures.tev[0].badRGB&&!ddTextures.tev[0].badAlpha&&
           !memcmp(ddTextures.tev[0].rgb,(unsigned char[]){8,15,15,15},4)&&
           !memcmp(ddTextures.tev[0].alpha,(unsigned char[]){4,7,7,7},4)&&
           !memcmp(ddSelectReg[1],(short[]){0,0,255,0},8)&&!memcmp(ddSelectReg[2],(short[]){255,255,255,255},8)){
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
            C3D_TexEnvColor(env+out++,0x00ff0000);
            continue;
        }
        // English Award2D CongM: previous + lerp(C2,C1,TEX1).
        // Both independently animated signed GX registers must be in byte
        // range. Keep stage0 RGB in the delayed buffer and compute alpha
        // before the new ramp overwrites RGB. Refuse non-UI mesh materials.
        if(i==1&&count==2&&out==1&&!s->badRGB&&!s->badAlpha&&
           !ddTextures.sourceMesh&&!ddTextures.waveMesh&&s->coord==1&&s->map==1&&
           ddTextures.gens>=2&&!ddTextures.badGen[1]&&(map[1]<0||map[1]==1)&&
           !ddTextures.tev[0].badRGB&&!ddTextures.tev[0].badAlpha&&
           !memcmp(ddTextures.tev[0].rgb,(unsigned char[]){2,10,8,15},4)&&
           !memcmp(ddTextures.tev[0].alpha,(unsigned char[]){7,7,7,4},4)&&
           !memcmp(s->rgb,(unsigned char[]){6,4,8,0},4)&&
           !memcmp(s->alpha,(unsigned char[]){7,4,0,7},4)){
            int legal=1;
            for(int q=1;q<=3;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            int rgb=operand(swap(s,1),layout[1],0,0);
            if(legal&&rgb>=0){
                map[1]=1;bufferMask=1;
                constant=ddTextures.reg[3];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE1);
                C3D_TexEnvOpRgb(env+out,0,0,rgb);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
                C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,0);
                C3D_TexEnvFunc(env+out++,C3D_RGB,GPU_ADD);
                continue;
            }
        }
        if(i==0&&out==0&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&!ddTextures.indCount&&!ddTextures.indirect[0]){
            // TM2: RGB = clamp(C0 + lerp(C0,TEX0,RAS)), alpha=TEX0.a*A0.
            // Two different constants can be needed if RAS itself uses a material register.
            // Stage 0 retains live C0 with original alpha. Stage 1 evaluates lerp using
            // the ordinary sampler/raster translation, stage 2 re-adds live C0.
            if(count==1&&!memcmp(s,&(DDStage){{2,8,10,2},{7,4,1,7},0,0,0,0},sizeof(DDStage))&&ddDialogUnsigned(1)){
                constant=ddTextures.reg[1];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                constant=0;
                if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){0,8,10,15}))return 0;
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
                continue;
            }
            // The two original yes/no panes need K and C1 in the same GX lerp.
            // PICA has one per-stage constant. Carry K in PREV and insert exactly one stage.
            if(count==2&&!ddTextures.indirect[1]&&ddTextures.kColor[0]>=12&&ddTextures.kColor[0]<16&&
               !memcmp(s,&(DDStage){{14,4,8,15},{7,2,4,7},0,0,0,0},sizeof(DDStage))&&
               !memcmp(s+1,&(DDStage){{15,2,8,0},{7,7,7,0},0,6,1,1},sizeof(DDStage))&&
               ddDialogUnsigned(1)&&ddDialogUnsigned(2)){
                constant=ddTextures.konst[ddTextures.kColor[0]-12];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                constant=0;
                if(!channelInputs(env+out,s,0,map,layout,&constant,(unsigned char[]){0,4,8,15}))return 0;
                C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);
                C3D_TexEnvColor(env+out++,constant);
                continue;
            }
        }
        // JPA parent particle color uses two independently authored RGBA
        // registers in one GX stage. The clamped multiply is byte-bounded,
        // so a second positive add has the identical saturation ordering.
        if(!i&&count==1&&!out&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&
           !ddTextures.indCount&&!ddTextures.indirect[0]&&!s->badRGB&&!s->badAlpha&&
           s->coord==0&&s->map==0&&ddTextures.gens==1&&!ddTextures.badGen[0]&&
           !memcmp(s->rgb,(unsigned char[]){15,8,2,4},4)&&
           !memcmp(s->alpha,(unsigned char[]){7,4,1,7},4)){
            extern short ddSelectReg[4][4];int legal=1;
            for(int q=1;q<=2;q++)for(int j=0;j<4;j++)
                if((unsigned)ddSelectReg[q][j]>255u||
                   (unsigned)ddSelectReg[q][j]!=(ddTextures.reg[q]>>(8*j)&255u))legal=0;
            int rgb=operand(swap(s,1),layout[0],0,0);
            if(legal&&rgb>=0){
                map[0]=0;constant=ddTextures.reg[1];
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);
                C3D_TexEnvOpRgb(env+out,rgb,0,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MODULATE);
                if(!channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);
                C3D_TexEnvColor(env+out++,ddTextures.reg[2]);
                continue;
            }
        }
        if(i==0&&count==1&&out==0&&!ddTextures.sourceMesh&&!ddTextures.waveMesh&&!ddTextures.indCount&&!ddTextures.indirect[0]&&
           !memcmp(s,&(DDStage){{15,2,8,3},{4,7,7,7},0,0,0,0},sizeof(DDStage))&&ddDialogUnsigned(1)){
            // RGB = T0.rgb*C0.rgb + C0.a; alpha = T0.a, independent of register A.
            int tr=operand(swap(s,1),layout[0],0,0);
            if(tr<0||!ddTextures.gens||ddTextures.badGen[0])return 0;
            map[0]=0;constant=ddTextures.reg[1];
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_TEXTURE0,GPU_CONSTANT);
            C3D_TexEnvOpRgb(env+out,0,tr,GPU_TEVOP_RGB_SRC_ALPHA);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_MULTIPLY_ADD);
            if(!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            continue;
        }
        // Clamp(lerp(RAS,TEX,A0)+C0) on the bomb body, or
        // Clamp(lerp(K,RAS,TEX)+C0) on the flying shell's wing.
        // The lerp is always unsigned. Adding a signed integral offset
        // commutes with its rounding. Positive and negative pieces of C0
        // have disjoint RGB channels, so one intermediate clamp is safe.
        if(!i&&s->badRGB==72&&!s->badAlpha){
            unsigned pos=ddTextures.reg[1]&0xffffffu,neg=0;
            for(unsigned c=0;c<3;c++)
                neg|=(unsigned)ddTextures.negative[1][c]<<(8*c);
            if(out+2u+!!pos+!!neg<=6){
                unsigned char lerp[4]={s->rgb[0],s->rgb[1],s->rgb[2],15};
                // GX has separate K, RAS and Tev registers. Stage them
                // explicitly so register-sourced RAS need not alias A0/K.
                const unsigned char held=s->rgb[2]==3?3:s->rgb[0];
                unsigned char capture[4]={15,15,15,held};
                if(!channelInputs(env+out,s,0,map,layout,&constant,capture))return 0;
                C3D_TexEnvColor(env+out++,constant);constant=0;
                if(held==3)lerp[2]=0;else lerp[0]=0;
                if(!channelInputs(env+out,s,0,map,layout,&constant,lerp)||
                   !channel(env+out,s,1,map,layout,&constant))return 0;
                C3D_TexEnvColor(env+out++,constant);
                if(pos){C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                    C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);C3D_TexEnvFunc(env+out,C3D_RGB,GPU_ADD);C3D_TexEnvColor(env+out++,pos);}
                if(neg){C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                    C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_PREVIOUS,0,0);C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);C3D_TexEnvColor(env+out++,neg);}
                continue;
            }
        }
        // A negative S10 D term cannot be represented by the unsigned
        // PICA constant. Apply its negative components after the MAD.
        unsigned neg=0;
        if(s->rgb[3]==2&&s->rgb[0]==15){
            const int *v=ddTextures.negative[1];
            neg=v[0]|v[1]<<8|v[2]<<16;
        }
        if(!channel(env+out,s,0,map,layout,&constant)||!channel(env+out,s,1,map,layout,&constant)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
        C3D_TexEnvColor(env+out++,constant);
        if(s->badRGB==DD_RGB_HALF_LIT){
            // (RAS*TEX + TEX)/2. Interpolate after the product to avoid
            // saturating the sum. Keep the alpha from the product stage.
            if(out==6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            unsigned unit=s->coord; // validated by channel above
            int op=operand(swap(s,1),layout[unit],0,0);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0,GPU_CONSTANT);
            C3D_TexEnvOpRgb(env+out,0,op,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvColor(env+out++,0x80808080);
        }
        if(neg){
            if(out==6){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvColor(env+out++,neg);
        }
    }
    if(!count)C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
applyPlan137: ;
    float cross[4]={0};
    DDImage baked302,streetImage308;
    for(int i=third?2:1;i>=0;i--){
        if(map[i]<0){
            // C3D_TexBind checks the PHYSICAL unit's texture type whenever
            // unit > 0; NULL is valid only for physical unit zero. Preserve all
            // earlier valid idle binds (including swapped logical unit 1).
            const int physicalUnit=i^(int)proj;
            const int useIdle=(i!=0)||(physicalUnit!=0);
            if(i==1&&!proj&&!(ddSamplerSeen&2))continue;
            if(useIdle&&!idle.data){
                if(!initPage(&idle,8,8,GPU_RGBA8,0)){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
                memset(idle.data,255,256);C3D_TexFlush(&idle);
            }
            C3D_TexBind(physicalUnit,useIdle?&idle:NULL);continue;
        }
        extern const unsigned char*ddShellPackedSource;
        const DDImage*selected=&ddTextures.image[map[i]];
        if(__builtin_expect(ddGold217==1||ddGold217==2,0)&&i==0&&!proj&&!third&&count==2){
            const unsigned char *page=metal302(selected);
            if(page){
                baked302=*selected;
                baked302.data=page;
                baked302.fmt=6;
                baked302.mip=0;
                baked302.low=baked302.high=baked302.bias=0.f;
                baked302.assetId=302;
                selected=&baked302;
            }
        }
        unsigned cacheLayout=(i==1&&proj&&layout[i]==0xe4&&selected->data&&selected->data==ddShellPackedSource)?0x1e4u:layout[i];
        if(ddPuddleActiveBook&&i==1&&proj&&selected->data==ddPuddleActivePage&&cacheLayout==0xe4u)
            cacheLayout=(ddPuddleActiveBook+1u)*256u+0xe4u;
        // One known RGB565 TV material. Sample the rotated GPU image directly.
        if(__builtin_expect(selected->w==200&&selected->h==120,0)&&i==0&&!proj&&!third&&
           count==1&&map[0]==0&&selected->fmt==4&&!selected->assetId&&!selected->s&&!selected->t&&
           !ddTextures.envEnabled&&!ddTextures.transformed[0]&&cacheLayout==0xe4&&
           !__builtin_memcmp(ddTextures.tev,(const unsigned char[]){15,8,10,15,7,4,5,7,0,0,0,0},12)){
            extern const C3D_Tex *ddMonitorPage218(const void*,float*);
            float uv[4];
            const C3D_Tex *page=ddMonitorPage218(selected->data,uv);
            if(page){
                // The old RGB565 texture had alpha 1, independent of EFB alpha.
                C3D_TexEnvSrc(env,C3D_Alpha,ddTextures.materialReg[2]?GPU_CONSTANT:GPU_PRIMARY_COLOR,0,0);
                C3D_TexEnvFunc(env,C3D_Alpha,GPU_REPLACE);
                ddSamplerSeen|=1;C3D_TexBind(0,(C3D_Tex*)page);
                cross[0]=uv[0];cross[1]=uv[1];
                ddFV153(scale,FVec4_New(0.f,0.f,uv[2],uv[3]));continue;
            }
        }
        if(__builtin_expect(ddCity178==1,0) && i==0 && cacheLayout==0xe4u && street308()){
            streetImage308=(DDImage){.data=ddCityPage308,.w=512,.h=512,.fmt=4,.min=1,.mag=1,.slot=255,.assetId=308};
            selected=&streetImage308;
        }
        Entry *e=lookup(selected,cacheLayout);
        if(!e){if(ddCourseTraceEnabled)ddCourseTraceFail("TEV-or-sampler",__LINE__);return 0;}
        const DDImage *bind=selected;
        C3D_Tex *sampler=viewSampler+i;*sampler=e->tex;
        static const GPU_TEXTURE_WRAP_PARAM choice[]={GPU_CLAMP_TO_EDGE,GPU_REPEAT,GPU_MIRRORED_REPEAT};
        C3D_TexSetWrap(sampler,choice[bind->s],choice[bind->t]);
        C3D_TexSetFilter(sampler,bind->mag?GPU_LINEAR:GPU_NEAREST,bind->min&1?GPU_LINEAR:GPU_NEAREST);
        sampler->minLevel=0;
        // Snow's non-wave surface reuses yo_wave. It stays on level zero.
        if(__builtin_expect(sampler->maxLevel!=0,0)&&(bind->fmt==14||bind->w==256||ddTextures.waveMesh||bind==&streetImage308)){
            C3D_TexSetFilter(sampler,GPU_LINEAR,GPU_LINEAR);
            C3D_TexSetFilterMipmap(sampler,GPU_LINEAR);
            C3D_TexSetLodBias(sampler,bind==&streetImage308&&ddRound309?-.375f:bind->fmt==14?0.f:.25f);
        }else{
            sampler->maxLevel=0;
            C3D_TexSetFilterMipmap(sampler,GPU_NEAREST);
            C3D_TexSetLodBias(sampler,0.f);
        }
        if(proj&&i==1){
            sampler->param=(sampler->param&~GPU_TEXTURE_MODE(7))|GPU_TEXTURE_MODE(GPU_TEX_PROJECTION);
        }
        ddSamplerSeen |= 1u << (i^(int)proj);
        C3D_TexBind(i^(int)proj,sampler);
        if(set153 && i<2 && !ddTextures.transformed[i] && e->im.w && e->im.h && e->im.w>=e->tex.width && e->im.h>=e->tex.height){
            ddFV153(scale+i,FVec4_New(1.f,1.f,0.f,0.f));continue;
        }
        float x=e->im.w>=e->tex.width?1.f:(float)e->im.w/e->tex.width,y=e->im.h>=e->tex.height?1.f:(float)e->im.h/e->tex.height;
        if(i==2){
            float scaled[2][4];__builtin_memcpy(scaled,ddTextures.uiRows3,sizeof scaled);
            for(int j=0;j<4;j++){scaled[0][j]*=x;scaled[1][j]*=y;}
            ddUIThird(1,scaled);continue;
        }
        const float *uv=ddTextures.uv[i];
        if(ddTextures.transformed[i] && bind!=&streetImage308){
            cross[i*2]=x*ddTextures.uvCross[i][0];
            cross[i*2+1]=y*ddTextures.uvCross[i][1];
            ddFV153(scale+i,FVec4_New(x*uv[0],y*uv[1],x*uv[2],y*uv[3]));
        }else ddFV153(scale+i,FVec4_New(x,y,0,0));
    }
    ddFV153(scale+2,FVec4_New(cross[0],cross[1],cross[2],cross[3]));
    if(!third)ddUIThird(0,0);
    if(proj)for(unsigned j=0;j<out;j++){env[j].srcRgb=ddSwap2Samplers(env[j].srcRgb);env[j].srcAlpha=ddSwap2Samplers(env[j].srcAlpha);}
    extern unsigned char live153[] __asm__("__C3D_Context");unsigned fog153;__builtin_memcpy(&fog153,live153+412,4);
    if(!set153||(fog153&0xff00u)!=((bufferMask&15u)<<8)){C3D_TexEnvBufUpdate(C3D_Both,0);
    if(bufferMask)C3D_TexEnvBufUpdate(C3D_RGB,bufferMask);}
    ddFinalStage=env[5];ddStagesUsed=out;
    if(ddMaterialMeshScope70){ddCommitMesh125(env);}else{for(int i=0;i<6;i++)C3D_SetTexEnv(i,env+i);}
    return 1;
}

