#include <stdint.h>
#include <string.h>
#include <math.h>
// Localized Gekko reciprocal-square-root seed for positive finite *float* input.
// Hardware table data independently sampled and verified against Dolphin's official
// GPL-2.0-or-later FloatUtils; see GEKKO-SEED-NOTICE.txt.
static double ddCamGekkoSeed(double x) {
    float input=(float)x;uint32_t u;__builtin_memcpy(&u,&input,4);
    unsigned ex=(u>>23)&255, frac=u&0x7fffff;int exponent;
    if(__builtin_expect(!ex,0)){
        if(!frac)return __builtin_inf(); unsigned shift=__builtin_clz(frac)-8;
        exponent=-126-(int)(shift);frac=(frac<<shift)&0x7fffff;
    }else if(__builtin_expect(ex==255,0)){
        return frac?__builtin_nan(""):0.;
    }else exponent=(int)ex-127;
    struct Seed{uint32_t base;uint16_t step;};
    static const struct Seed tab[32]={
        {0x1a7e800,0x568},
        {0x17cb800,0x4f3},
        {0x1552800,0x48d},
        {0x130c000,0x435},
        {0x10f2000,0x3e7},
        {0xeff000,0x3a2},
        {0xd2e000,0x365},
        {0xb7c000,0x32e},
        {0x9e5000,0x2fc},
        {0x867000,0x2d0},
        {0x6ff000,0x2a8},
        {0x5ab800,0x283},
        {0x46a000,0x261},
        {0x339800,0x243},
        {0x218800,0x226},
        {0x105800,0x20b},
        {0x3ffa000,0x7a4},
        {0x3c29000,0x700},
        {0x38aa000,0x670},
        {0x3572000,0x5f2},
        {0x3279000,0x584},
        {0x2fb7000,0x524},
        {0x2d26000,0x4cc},
        {0x2ac0000,0x47e},
        {0x2881000,0x43a},
        {0x2665000,0x3fa},
        {0x2468000,0x3c2},
        {0x2287000,0x38e},
        {0x20c1000,0x35e},
        {0x1f12000,0x332},
        {0x1d79000,0x30a},
        {0x1bf4000,0x2e6},
    };
    unsigned bin=(((unsigned)(exponent)&1u)^1u)*32768u+(frac>>8);
    struct Seed row=tab[bin>>11]; unsigned mant=row.base-row.step*(bin&2047);
    uint64_t bits=((uint64_t)(1022-(exponent>>1))<<52)|((uint64_t)(mant)<<26);
    double result;__builtin_memcpy(&result,&bits,8);return result;
}


static const unsigned pageIndex[]={0x803b6f00,0x803d3300,0x803d3800,0x803d6f00,0x803d9000,0x803d9d00,0x803da400};
static const unsigned char ro[][256]={{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{176,177,178,179,0,0,0,0,0,0,0,13,0,0,0,13,0,0,0,21,0,0,0,0,128,59,156,136,128,59,156,220,0,0,0,0,63,128,0,0,0,0,0,2,0,64,0,0,0,4,0,0,0,128,0,0,0,96,0,0,0,0,0,8,0,0,0,7,0,0,0,6,128,50,219,128,128,53,4,216,0,0,36,252,0,0,0,0,128,52,175,224,128,52,176,0,3,0,0,0,0,0,0,2,70,250,57,0,0,0,0,7,46,224,0,0,0,0,0,1,0,0,0,1,0,0,0,0,64,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,63,128,0,0,0,0,0,1,0,0,0,0,100,118,100,102,115,46,99,0,128,52,245,128,0,0,0,1,128,10,190,16,100,118,100,46,99,0,0,0,255,255,255,255,10,0,0,0,79,70,70,0,79,78,0,0,0,0,0,0,128,52,247,184,118,105,46,99,0,0,0,0,0,0,0,0,128,52,251,136,0,0,0,0,128,52,251,208,0,0,0,0,128,52,252,24,0,0,0,0,128,52,252,96,0,0,0,0},{65,108,108,111,119,0,0,0,255,255,255,254,0,0,0,0,0,0,0,0,0,0,0,0,127,255,255,255,127,128,0,0,127,239,255,255,255,255,255,255,127,240,0,0,0,0,0,0,0,16,0,0,0,0,0,0,127,239,255,255,255,255,255,255,127,127,255,255,52,0,0,0,63,89,153,154,0,0,0,0,0,0,0,0,0,0,0,0,255,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,128,51,85,168,128,51,85,184,128,51,86,8,128,51,86,36,128,51,93,220,128,51,94,0,128,51,94,28,0,0,0,0,128,51,104,96,128,51,104,112,1,0,0,0,63,128,0,0,66,200,0,0,64,160,0,0,2,98,0,235,0,70,0,210,0,150,0,0,65,112,0,0,3,232,3,132,1,44,1,244,1,44,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,180,0,1,0,1,0,1,255,255,0,4,0,3,0,4,255,255,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,150,0,0,60,0,0,1,0,0,0,0,0,0,0,68,150,0,0,63,0,0,0},{62,170,170,171,63,170,170,171,67,48,0,0,128,0,0,0,66,240,0,0,65,32,0,0,0,0,0,32,70,255,254,0,69,128,0,0,0,0,0,0,63,128,0,0,0,0,0,0,0,0,0,0,63,128,0,0,64,0,0,0,60,1,2,4,61,0,0,0,0,0,0,0,67,48,0,0,0,0,0,0,67,48,0,0,128,0,0,0,69,218,192,0,68,72,0,0,59,163,215,10,69,250,0,0,197,122,0,0,61,204,204,205,0,0,0,0,63,128,0,0,63,76,204,205,63,0,0,0,69,59,128,0,63,192,0,0,67,48,0,0,0,0,0,0,66,0,0,0,61,136,136,137,64,64,0,0,0,0,0,0,63,128,0,0,0,0,0,0,63,0,0,0,64,64,0,0,64,0,0,0,191,128,0,0,60,142,250,53,0,0,0,0,63,128,0,0,64,0,0,0,0,0,0,0,191,128,0,0,63,0,0,0,60,142,250,53,63,0,0,0,64,64,0,0,63,0,0,0,0,0,0,0,128,55,21,208,75,128,0,0,0,0,0,0,64,64,64,255,0,0,0,0,255,255,255,255},{109,111,117,116,104,95,49,0,115,107,105,114,116,95,49,0,116,105,101,95,49,0,0,0,0,11,0,12,0,3,0,4,0,0,0,0,63,128,0,0,64,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,61,128,0,0,66,112,0,0,67,48,0,0,128,0,0,0,0,0,0,0,63,128,0,0,63,0,0,0,63,51,51,51,67,48,0,0,128,0,0,0,67,48,0,0,0,0,0,0,66,112,0,0,0,0,0,0,0,0,0,0,66,0,0,0,63,0,0,0,63,128,0,0,191,128,0,0,64,0,0,0,63,128,0,0,0,0,0,0,67,48,0,0,128,0,0,0,0,0,0,0,65,0,0,0,65,16,0,0,64,0,0,0,66,12,0,0,66,16,0,0,0,0,0,0,63,128,0,0,66,72,0,0,65,200,0,0,65,32,0,0,63,0,0,0,67,48,0,0,128,0,0,0,65,180,0,0,65,184,0,0,65,160,0,0,60,142,250,53,61,8,136,137,61,136,136,137,63,128,0,0,0,0,0,0,67,48,0,0,128,0,0,0,0,0,0,0,0,0,0,0},{63,128,0,0,0,0,0,0,67,48,0,0,128,0,0,0,67,48,0,0,128,0,0,0,67,48,0,0,128,0,0,0,0,0,0,0,63,128,0,0,67,48,0,0,0,0,0,0,66,0,0,0,63,0,0,0,64,64,0,0,66,200,0,0,67,48,0,0,128,0,0,0,191,128,0,0,63,76,204,205,68,250,0,0,68,122,0,0,62,128,0,0,64,0,0,0,66,0,0,0,0,0,0,0,63,0,0,0,64,64,0,0,63,128,0,0,64,0,0,0,63,224,0,0,0,0,0,0,64,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,191,128,0,0,67,54,0,0,70,35,12,0,0,0,0,0,67,48,0,0,0,0,0,0,70,255,254,0,0,0,0,0,0,0,0,0,63,25,153,154,67,48,0,0,0,0,0,0,98,99,107,0,98,99,97,0,98,112,107,0,98,116,107,0,98,116,112,0,98,114,107,0,0,0,0,0,56,209,183,23,63,128,0,0,0,0,0,0,67,48,0,0,128,0,0,0,61,204,204,205,0,0,0,0,66,220,0,0,67,250,0,0},{67,48,0,0,0,0,0,0,0,0,0,0,63,0,0,0,64,64,0,0,63,128,0,0,61,163,215,10,67,52,0,0,66,180,0,0,194,180,0,0,191,128,0,0,198,255,254,0,66,0,0,0,191,201,15,219,63,201,15,219,68,127,224,0,68,225,0,0,62,76,204,205,61,204,204,205,60,245,194,143,62,153,153,154,56,209,183,23,67,48,0,0,0,0,0,0,196,122,0,0,60,142,250,53,64,160,0,0,66,200,0,0,80,101,97,99,104,0,0,0,68,97,105,115,121,0,0,0,77,97,114,105,111,0,0,0,76,117,105,103,105,0,0,0,87,97,114,105,111,0,0,0,87,97,108,117,105,103,105,0,89,111,115,104,105,0,0,0,68,111,110,107,101,121,0,0,68,105,100,100,121,0,0,0,75,111,111,112,97,0,0,0,75,111,111,112,97,74,114,0,75,105,110,111,112,105,111,0,190,204,204,205,0,0,0,0,194,180,0,0,65,160,0,0,63,0,0,0,0,0,0,0,67,48,0,0,0,0,0,0,0,0,0,0,63,128,0,0,66,0,0,0,64,64,0,0}};

unsigned char neckRam[0x8000] __attribute__((aligned(16)));
// A 3DSX absolute relocation represents a native symbol, never a numerical
// guest-address subtraction. All checks remain at their original call sites.
static inline __attribute__((always_inline)) uint32_t ddScalarGuestOffset(uint32_t q,uint32_t origin){
    uint32_t off=q-origin; if(__builtin_constant_p(off)&&off<32768u)return off;
    __asm__ ("" : "+r"(off));
    return off;
}
static unsigned bad;
static const unsigned char romDirectory[]={0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,1,255,255,255,255,2,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,3,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,4,255,255,255,255,255,255,255,255,255,255,255,255,5,255,255,255,255,255,255,6};
static inline const unsigned char*roSlot(unsigned q,unsigned n){
 if(q>=0x803b6f54u&&q<=0x803b6f84u-n)return neckRam+0x4700+ddScalarGuestOffset(q,0x803b6f54u);
 if(q>=0x80800040u&&q<=0x80808000u-n)return neckRam+ddScalarGuestOffset(q,0x80800000u);
 uint32_t rel=q-0x803b6f00u;if(rel<144896u&&n<=256u-(q&255u)){unsigned page=romDirectory[rel>>8];if(page!=255)return ro[page]+(q&255);}
 if(!bad)bad=q;return 0;
}
static inline unsigned LOAD(unsigned q,unsigned n){const unsigned char*s=roSlot(q,n);if(!s)return 0;unsigned u;
 if(n==4){memcpy(&u,s,4);return __builtin_bswap32(u);}if(n==2){uint16_t x;memcpy(&x,s,2);return __builtin_bswap16(x);}return *s;}
static inline void STORE(unsigned q,unsigned n,unsigned x){if(q>=0x803b6f54u&&q<=0x803b6f84u-n)q=0x80804700u+(q-0x803b6f54u);if(q<0x80800040u||q>0x80808000u-n){if(!bad)bad=q;return;}unsigned char*d=neckRam+ddScalarGuestOffset(q,0x80800000u);
 if(n==4){x=__builtin_bswap32(x);memcpy(d,&x,4);}else if(n==2){uint16_t u=__builtin_bswap16((uint16_t)x);memcpy(d,&u,2);}else *d=x;}
#define LD8(x) LOAD(x,1)
#define LD16(x) LOAD(x,2)
#define LDS16(x) ((int16_t)LOAD(x,2))
#define LD32(x) LOAD(x,4)
#define ST8(x,v) STORE(x,1,v)
#define ST16(x,v) STORE(x,2,v)
#define ST32(x,v) STORE(x,4,v)
static int32_t FCTIWZ(double d){return d!=d?INT32_MIN:d>=2147483647.?INT32_MAX:d<=-2147483648.?INT32_MIN:(int32_t)d;}
#define IRQ_CHECK()
#define ENTER(x)
#define WATCH_LOAD(...)
#define WATCH_STORE(...)


#define DDI __attribute__((always_inline)) static inline
DDI uint32_t fbe32(const unsigned char*p){uint32_t v;__builtin_memcpy(&v,__builtin_assume_aligned(p,4),4);return __builtin_bswap32(v);}
DDI void sbe32(unsigned char*p,uint32_t v){v=__builtin_bswap32(v);__builtin_memcpy(__builtin_assume_aligned(p,4),&v,4);}
DDI int dspan(uint32_t q,unsigned n){return (q-(0x80800000u+64u))<=0x8000u-64u-n&&!(q&3u);}
DDI uint32_t fL32(uint32_t q){if(dspan(q,4))return fbe32(neckRam+ddScalarGuestOffset(q,0x80800000u));return LOAD(q,4);}
DDI void fS32(uint32_t q,uint32_t x){if(dspan(q,4)){sbe32(neckRam+ddScalarGuestOffset(q,0x80800000u),x);return;}STORE(q,4,x);}
#undef LD32
#undef ST32
#define LD32(x) fL32(x)
#define ST32(x,y) fS32(x,y)

DDI float lf32d(uint32_t q){uint32_t bits=fbe32(neckRam+ddScalarGuestOffset(q,0x80800000u));float x;__builtin_memcpy(&x,&bits,4);return x;}
DDI void sf32d(uint32_t q,float x){uint32_t t;__builtin_memcpy(&t,&x,4);sbe32(neckRam+ddScalarGuestOffset(q,0x80800000u),t);}
static uint64_t LD64(uint32_t a){return ((uint64_t)LD32(a)<<32)|LD32(a+4);}
static void ST64(uint32_t a,uint64_t b){ST32(a,b>>32);ST32(a+4,b);}
static float LDF32(uint32_t a){uint32_t u=LD32(a);float f;memcpy(&f,&u,4);return f;}
static void STF32(uint32_t a,float f){uint32_t u;memcpy(&u,&f,4);ST32(a,u);}
typedef struct{uint32_t r[32];union{uint64_t u;double d;}f[32];double ps1[32],fprf_v;uint32_t ctr,lr;unsigned char cr[8],xer_ca,fprf_pending;}CPU;
#define ROTL(x,b) (((uint32_t)(x)<<(b))|((uint32_t)(x)>>((32-(b))&31)))
#define RET() return
#define CMPS(a,b) ((int32_t)(a)<(int32_t)(b)?8:(int32_t)(a)>(int32_t)(b)?4:2)
#define CMPU(a,b) ((uint32_t)(a)<(uint32_t)(b)?8:(uint32_t)(a)>(uint32_t)(b)?4:2)
#define FCMP(a,b) ((a)<(b)?8:(a)>(b)?4:(a)==(b)?2:1)
#define SET_CR0(a) (c->cr[0]=CMPS(a,0))
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int shift=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<shift))|((unsigned)(v)<<shift);}while(0)
static void psq_load(CPU*c,uint32_t ea,int fr,int w,int g){if(g){bad=1;return;}c->f[fr].d=LDF32(ea);c->ps1[fr]=w?1.f:LDF32(ea+4);}
static void psq_store(CPU*c,uint32_t ea,int fr,int w,int g){if(g){bad=1;return;}STF32(ea,(float)c->f[fr].d);if(!w)STF32(ea+4,(float)c->ps1[fr]);}

static inline __attribute__((always_inline)) double ddfma(double x,double y,double z){__asm__("vmla.f64 %P0,%P1,%P2":"+w"(z):"w"(x),"w"(y));return z;}
#define fma(x,y,z) ddfma((x),(y),(z))

DDI uint64_t sl64(uint32_t q){uint32_t a=fbe32(neckRam+ddScalarGuestOffset(q,0x80800000u)),b=fbe32(neckRam+ddScalarGuestOffset(q,0x80800000u)+4);return ((uint64_t)a<<32)|b;}
DDI void ss64(uint32_t q,uint64_t z){sbe32(neckRam+ddScalarGuestOffset(q,0x80800000u),z>>32);sbe32(neckRam+ddScalarGuestOffset(q,0x80800000u)+4,z);}
DDI uint32_t sl32(uint32_t q){return fbe32(neckRam+ddScalarGuestOffset(q,0x80800000u));}
DDI void ss32(uint32_t q,uint32_t z){sbe32(neckRam+ddScalarGuestOffset(q,0x80800000u),z);}
DDI void slp(CPU*c,uint32_t q,unsigned r,int w){c->f[r].d=lf32d(q);c->ps1[r]=w?1.:lf32d(q+4);}
DDI void ssp(CPU*c,uint32_t q,unsigned r,int w){sf32d(q,(float)c->f[r].d);if(!w)sf32d(q+4,(float)c->ps1[r]);}

DDI uint64_t ddReadPair(uint32_t a){if(__builtin_expect(dspan(a,8),1))return sl64(a);return LD64(a);}
DDI void ddWritePair(uint32_t a,uint64_t v){if(__builtin_expect(dspan(a,8),1)){ss64(a,v);return;}ST64(a,v);}
DDI void ddLoadPS(CPU*c,uint32_t a,int r,int w,int g){
 if(!g&&__builtin_expect(dspan(a,w?4:8),1)){slp(c,a,r,w);return;}psq_load(c,a,r,w,g);
}
DDI void ddStorePS(CPU*c,uint32_t a,int r,int w,int g){
 if(!g&&__builtin_expect(dspan(a,w?4:8),1)){ssp(c,a,r,w);return;}psq_store(c,a,r,w,g);
}
#define LD64 ddReadPair
#define ST64 ddWritePair
#define psq_load ddLoadPS
#define psq_store ddStorePS
// Exactly 672 bytes. Aligned CPU slots, all-zero integer and IEEE +0.0.
_Static_assert(sizeof(CPU)==42*16 && _Alignof(CPU)>=4,"IK register layout");
static __attribute__((noinline)) void ddClearCPU(CPU *p){
 __asm__ volatile("mov r1,#0\nmov r2,#0\nmov r3,#0\nmov ip,#0\n"
                  ".rept 42\nstmia %0!,{r1,r2,r3,ip}\n.endr\n"
                  : "+r"(p) : : "r1","r2","r3","ip","memory");
}
static void fn_800A9740(CPU*);
static void fn_800A9774(CPU*);
static void fn_800A9890(CPU*);
static void fn_800A9C48(CPU*);
static void fn_800AA04C(CPU*);
static void fn_800AA45C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_801C0754(CPU*);
static void fn_801C0A28(CPU*);
static void fn_801C0D58(CPU*);
static void fn_801EBB10(CPU*);
static void fn_80235F3C(CPU*);
static void fn_800A9740(CPU* c) {
if(dspan(c->r[3],48)&&dspan(c->r[4],48)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5];

	ENTER(0x800A9740u);
	/* 800A9740 E0030000 */ WATCH_LOAD(0x800A9740u, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800A9744 F0040000 */ { uint32_t ea = c->r[4]; sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9744u, c->r[4]);
	/* 800A9748 E0230008 */ WATCH_LOAD(0x800A9748u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd1_0=lf32d(ea);pd1_1=lf32d(ea+4); }
	/* 800A974C F0240008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); sf32d(ea,(float)pd1_0);sf32d(ea+4,(float)pd1_1); } WATCH_STORE(0x800A974Cu, (c->r[4] + (uint32_t)8));
	/* 800A9750 E0430010 */ WATCH_LOAD(0x800A9750u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800A9754 F0440010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); sf32d(ea,(float)pd2_0);sf32d(ea+4,(float)pd2_1); } WATCH_STORE(0x800A9754u, (c->r[4] + (uint32_t)16));
	/* 800A9758 E0630018 */ WATCH_LOAD(0x800A9758u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800A975C F0640018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); sf32d(ea,(float)pd3_0);sf32d(ea+4,(float)pd3_1); } WATCH_STORE(0x800A975Cu, (c->r[4] + (uint32_t)24));
	/* 800A9760 E0830020 */ WATCH_LOAD(0x800A9760u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); pd4_0=lf32d(ea);pd4_1=lf32d(ea+4); }
	/* 800A9764 F0840020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); sf32d(ea,(float)pd4_0);sf32d(ea+4,(float)pd4_1); } WATCH_STORE(0x800A9764u, (c->r[4] + (uint32_t)32));
	/* 800A9768 E0A30028 */ WATCH_LOAD(0x800A9768u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); pd5_0=lf32d(ea);pd5_1=lf32d(ea+4); }
	/* 800A976C F0A40028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); sf32d(ea,(float)pd5_0);sf32d(ea+4,(float)pd5_1); } WATCH_STORE(0x800A976Cu, (c->r[4] + (uint32_t)40));
	/* 800A9770 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;return;}
}

	ENTER(0x800A9740u);
	/* 800A9740 E0030000 */ WATCH_LOAD(0x800A9740u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800A9744 F0040000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9744u, c->r[4]);
	/* 800A9748 E0230008 */ WATCH_LOAD(0x800A9748u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
	/* 800A974C F0240008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x800A974Cu, (c->r[4] + (uint32_t)8));
	/* 800A9750 E0430010 */ WATCH_LOAD(0x800A9750u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
	/* 800A9754 F0440010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x800A9754u, (c->r[4] + (uint32_t)16));
	/* 800A9758 E0630018 */ WATCH_LOAD(0x800A9758u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
	/* 800A975C F0640018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } WATCH_STORE(0x800A975Cu, (c->r[4] + (uint32_t)24));
	/* 800A9760 E0830020 */ WATCH_LOAD(0x800A9760u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
	/* 800A9764 F0840020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9764u, (c->r[4] + (uint32_t)32));
	/* 800A9768 E0A30028 */ WATCH_LOAD(0x800A9768u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
	/* 800A976C F0A40028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A976Cu, (c->r[4] + (uint32_t)40));
	/* 800A9770 4E800020 */ RET();
}
static void __attribute__((noinline)) ddConcatChecked(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x800A9774u);
	/* 800A9774 9421FFC0 */ { uint32_t ea = (c->r[1] + (uint32_t)-64); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x800A9774u, c->r[1]);
	/* 800A9778 E0030000 */ WATCH_LOAD(0x800A9778u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800A977C D9C10008 */ { uint32_t ea = (c->r[1] + (uint32_t)8); ss64(ea, c->f[14].u); } WATCH_STORE(0x800A977Cu, (c->r[1] + (uint32_t)8));
	/* 800A9780 E0C40000 */ WATCH_LOAD(0x800A9780u, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
	/* 800A9784 3CC0803D */ c->r[6] = 0x803D0000u;
	/* 800A9788 E0E40008 */ WATCH_LOAD(0x800A9788u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 7, 0, 0); }
	/* 800A978C D9E10010 */ { uint32_t ea = (c->r[1] + (uint32_t)16); ss64(ea, c->f[15].u); } WATCH_STORE(0x800A978Cu, (c->r[1] + (uint32_t)16));
	/* 800A9790 38C63390 */ c->r[6] = c->r[6] + (uint32_t)13200;
	/* 800A9794 DBE10028 */ { uint32_t ea = (c->r[1] + (uint32_t)40); ss64(ea, c->f[31].u); } WATCH_STORE(0x800A9794u, (c->r[1] + (uint32_t)40));
	/* 800A9798 E1040010 */ WATCH_LOAD(0x800A9798u, (c->r[4] + (uint32_t)16)); { uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
	/* 800A979C 11860018 */ { double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97A0 E0430010 */ WATCH_LOAD(0x800A97A0u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
	/* 800A97A4 11A70018 */ { double v0 = (double)(float)(c->f[7].d * c->f[0].d), v1 = (double)(float)(c->ps1[7] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97A8 E3E60000 */ WATCH_LOAD(0x800A97A8u, c->r[6]); { uint32_t ea = c->r[6]; psq_load(c, ea, 31, 0, 0); }
	/* 800A97AC 11C60098 */ { double v0 = (double)(float)(c->f[6].d * c->f[2].d), v1 = (double)(float)(c->ps1[6] * c->f[2].d); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97B0 E1240018 */ WATCH_LOAD(0x800A97B0u, (c->r[4] + (uint32_t)24)); { uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
	/* 800A97B4 11E70098 */ { double v0 = (double)(float)(c->f[7].d * c->f[2].d), v1 = (double)(float)(c->ps1[7] * c->f[2].d); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97B8 E0230008 */ WATCH_LOAD(0x800A97B8u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
	/* 800A97BC 1188601E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[0], c->f[12].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[0], c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97C0 E0630018 */ WATCH_LOAD(0x800A97C0u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
	/* 800A97C4 11C8709E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[2], c->f[14].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[2], c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97C8 E1440020 */ WATCH_LOAD(0x800A97C8u, (c->r[4] + (uint32_t)32)); { uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 10, 0, 0); }
	/* 800A97CC 11A9681E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[0], c->f[13].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[0], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97D0 E1640028 */ WATCH_LOAD(0x800A97D0u, (c->r[4] + (uint32_t)40)); { uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 11, 0, 0); }
	/* 800A97D4 11E9789E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[2], c->f[15].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[2], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97D8 E0830020 */ WATCH_LOAD(0x800A97D8u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
	/* 800A97DC E0A30028 */ WATCH_LOAD(0x800A97DCu, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
	/* 800A97E0 118A605C */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[1].d, c->f[12].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[1].d, c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97E4 11AB685C */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[1].d, c->f[13].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[1].d, c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97E8 11CA70DC */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[3].d, c->f[14].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[3].d, c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97EC 11EB78DC */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[3].d, c->f[15].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[3].d, c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97F0 F1850000 */ { uint32_t ea = c->r[5]; psq_store(c, ea, 12, 0, 0); } WATCH_STORE(0x800A97F0u, c->r[5]);
	/* 800A97F4 10460118 */ { double v0 = (double)(float)(c->f[6].d * c->f[4].d), v1 = (double)(float)(c->ps1[6] * c->f[4].d); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A97F8 11BF685E */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[1], c->f[13].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[1], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97FC 10070118 */ { double v0 = (double)(float)(c->f[7].d * c->f[4].d), v1 = (double)(float)(c->ps1[7] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9800 F1C50010 */ { uint32_t ea = (c->r[5] + (uint32_t)16); psq_store(c, ea, 14, 0, 0); } WATCH_STORE(0x800A9800u, (c->r[5] + (uint32_t)16));
	/* 800A9804 11FF78DE */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[3], c->f[15].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[3], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A9808 F1A50008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 0, 0); } WATCH_STORE(0x800A9808u, (c->r[5] + (uint32_t)8));
	/* 800A980C 1048111E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[4], c->f[2].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[4], c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A9810 1009011E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[4], c->f[0].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[4], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9814 104A115C */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[5].d, c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A9818 C9C10008 */ WATCH_LOAD(0x800A9818u, (c->r[1] + (uint32_t)8)); { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[14].u = sl64(ea); }
	/* 800A981C F1E50018 */ { uint32_t ea = (c->r[5] + (uint32_t)24); psq_store(c, ea, 15, 0, 0); } WATCH_STORE(0x800A981Cu, (c->r[5] + (uint32_t)24));
	/* 800A9820 100B015C */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[5].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[5].d, c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9824 F0450020 */ { uint32_t ea = (c->r[5] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x800A9824u, (c->r[5] + (uint32_t)32));
	/* 800A9828 101F015E */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[5], c->f[0].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[5], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A982C C9E10010 */ WATCH_LOAD(0x800A982Cu, (c->r[1] + (uint32_t)16)); { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[15].u = sl64(ea); }
	/* 800A9830 F0050028 */ { uint32_t ea = (c->r[5] + (uint32_t)40); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9830u, (c->r[5] + (uint32_t)40));
	/* 800A9834 CBE10028 */ WATCH_LOAD(0x800A9834u, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[31].u = sl64(ea); }
	/* 800A9838 38210040 */ c->r[1] = c->r[1] + (uint32_t)64;
	/* 800A983C 4E800020 */ RET();
}
static void fn_800A9774(CPU* c) {
 if(!dspan(c->r[3],48)||!dspan(c->r[4],48)||!dspan(c->r[5],48)){ddConcatChecked(c);return;}

 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x800A9774u);
	/* 800A9774 9421FFC0 */ { uint32_t ea = (c->r[1] + (uint32_t)-64); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x800A9774u, c->r[1]);
	/* 800A9778 E0030000 */ WATCH_LOAD(0x800A9778u, c->r[3]); { uint32_t ea = c->r[3]; slp(c,ea,0,0); }
	/* 800A977C D9C10008 */ { uint32_t ea = (c->r[1] + (uint32_t)8); ss64(ea, c->f[14].u); } WATCH_STORE(0x800A977Cu, (c->r[1] + (uint32_t)8));
	/* 800A9780 E0C40000 */ WATCH_LOAD(0x800A9780u, c->r[4]); { uint32_t ea = c->r[4]; slp(c,ea,6,0); }
	/* 800A9784 3CC0803D */ c->r[6] = 0x803D0000u;
	/* 800A9788 E0E40008 */ WATCH_LOAD(0x800A9788u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); slp(c,ea,7,0); }
	/* 800A978C D9E10010 */ { uint32_t ea = (c->r[1] + (uint32_t)16); ss64(ea, c->f[15].u); } WATCH_STORE(0x800A978Cu, (c->r[1] + (uint32_t)16));
	/* 800A9790 38C63390 */ c->r[6] = c->r[6] + (uint32_t)13200;
	/* 800A9794 DBE10028 */ { uint32_t ea = (c->r[1] + (uint32_t)40); ss64(ea, c->f[31].u); } WATCH_STORE(0x800A9794u, (c->r[1] + (uint32_t)40));
	/* 800A9798 E1040010 */ WATCH_LOAD(0x800A9798u, (c->r[4] + (uint32_t)16)); { uint32_t ea = (c->r[4] + (uint32_t)16); slp(c,ea,8,0); }
	/* 800A979C 11860018 */ { double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97A0 E0430010 */ WATCH_LOAD(0x800A97A0u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); slp(c,ea,2,0); }
	/* 800A97A4 11A70018 */ { double v0 = (double)(float)(c->f[7].d * c->f[0].d), v1 = (double)(float)(c->ps1[7] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97A8 E3E60000 */ WATCH_LOAD(0x800A97A8u, c->r[6]); { uint32_t ea = c->r[6]; psq_load(c, ea, 31, 0, 0); }
	/* 800A97AC 11C60098 */ { double v0 = (double)(float)(c->f[6].d * c->f[2].d), v1 = (double)(float)(c->ps1[6] * c->f[2].d); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97B0 E1240018 */ WATCH_LOAD(0x800A97B0u, (c->r[4] + (uint32_t)24)); { uint32_t ea = (c->r[4] + (uint32_t)24); slp(c,ea,9,0); }
	/* 800A97B4 11E70098 */ { double v0 = (double)(float)(c->f[7].d * c->f[2].d), v1 = (double)(float)(c->ps1[7] * c->f[2].d); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97B8 E0230008 */ WATCH_LOAD(0x800A97B8u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); slp(c,ea,1,0); }
	/* 800A97BC 1188601E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[0], c->f[12].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[0], c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97C0 E0630018 */ WATCH_LOAD(0x800A97C0u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); slp(c,ea,3,0); }
	/* 800A97C4 11C8709E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[2], c->f[14].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[2], c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97C8 E1440020 */ WATCH_LOAD(0x800A97C8u, (c->r[4] + (uint32_t)32)); { uint32_t ea = (c->r[4] + (uint32_t)32); slp(c,ea,10,0); }
	/* 800A97CC 11A9681E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[0], c->f[13].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[0], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97D0 E1640028 */ WATCH_LOAD(0x800A97D0u, (c->r[4] + (uint32_t)40)); { uint32_t ea = (c->r[4] + (uint32_t)40); slp(c,ea,11,0); }
	/* 800A97D4 11E9789E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[2], c->f[15].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[2], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97D8 E0830020 */ WATCH_LOAD(0x800A97D8u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); slp(c,ea,4,0); }
	/* 800A97DC E0A30028 */ WATCH_LOAD(0x800A97DCu, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); slp(c,ea,5,0); }
	/* 800A97E0 118A605C */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[1].d, c->f[12].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[1].d, c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A97E4 11AB685C */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[1].d, c->f[13].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[1].d, c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97E8 11CA70DC */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[3].d, c->f[14].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[3].d, c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;   }
	/* 800A97EC 11EB78DC */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[3].d, c->f[15].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[3].d, c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A97F0 F1850000 */ { uint32_t ea = c->r[5]; ssp(c,ea,12,0); } WATCH_STORE(0x800A97F0u, c->r[5]);
	/* 800A97F4 10460118 */ { double v0 = (double)(float)(c->f[6].d * c->f[4].d), v1 = (double)(float)(c->ps1[6] * c->f[4].d); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A97F8 11BF685E */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[1], c->f[13].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[1], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A97FC 10070118 */ { double v0 = (double)(float)(c->f[7].d * c->f[4].d), v1 = (double)(float)(c->ps1[7] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9800 F1C50010 */ { uint32_t ea = (c->r[5] + (uint32_t)16); ssp(c,ea,14,0); } WATCH_STORE(0x800A9800u, (c->r[5] + (uint32_t)16));
	/* 800A9804 11FF78DE */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[3], c->f[15].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[3], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;   }
	/* 800A9808 F1A50008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); ssp(c,ea,13,0); } WATCH_STORE(0x800A9808u, (c->r[5] + (uint32_t)8));
	/* 800A980C 1048111E */ { double v0 = (double)(float)(fma(c->f[8].d, c->ps1[4], c->f[2].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[4], c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A9810 1009011E */ { double v0 = (double)(float)(fma(c->f[9].d, c->ps1[4], c->f[0].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[4], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9814 104A115C */ { double v0 = (double)(float)(fma(c->f[10].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[10], c->f[5].d, c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800A9818 C9C10008 */ WATCH_LOAD(0x800A9818u, (c->r[1] + (uint32_t)8)); { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[14].u = sl64(ea); }
	/* 800A981C F1E50018 */ { uint32_t ea = (c->r[5] + (uint32_t)24); ssp(c,ea,15,0); } WATCH_STORE(0x800A981Cu, (c->r[5] + (uint32_t)24));
	/* 800A9820 100B015C */ { double v0 = (double)(float)(fma(c->f[11].d, c->f[5].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[11], c->f[5].d, c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9824 F0450020 */ { uint32_t ea = (c->r[5] + (uint32_t)32); ssp(c,ea,2,0); } WATCH_STORE(0x800A9824u, (c->r[5] + (uint32_t)32));
	/* 800A9828 101F015E */ { double v0 = (double)(float)(fma(c->f[31].d, c->ps1[5], c->f[0].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[5], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A982C C9E10010 */ WATCH_LOAD(0x800A982Cu, (c->r[1] + (uint32_t)16)); { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[15].u = sl64(ea); }
	/* 800A9830 F0050028 */ { uint32_t ea = (c->r[5] + (uint32_t)40); ssp(c,ea,0,0); } WATCH_STORE(0x800A9830u, (c->r[5] + (uint32_t)40));
	/* 800A9834 CBE10028 */ WATCH_LOAD(0x800A9834u, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[31].u = sl64(ea); }
	/* 800A9838 38210040 */ c->r[1] = c->r[1] + (uint32_t)64;
	/* 800A983C 4E800020 */ RET();
}
static void fn_800A9890(CPU* c) {
	ENTER(0x800A9890u);
	/* 800A9890 E0038000 */ WATCH_LOAD(0x800A9890u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 1, 0); }
	/* 800A9894 E0230004 */ WATCH_LOAD(0x800A9894u, (c->r[3] + (uint32_t)4)); { uint32_t ea = (c->r[3] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
	/* 800A9898 E0438010 */ WATCH_LOAD(0x800A9898u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
	/* 800A989C 10C104A0 */ { double v0 = c->ps1[1], v1 = c->f[0].d; c->f[6].d = v0; c->ps1[6] = v1; }
	/* 800A98A0 E0630014 */ WATCH_LOAD(0x800A98A0u, (c->r[3] + (uint32_t)20)); { uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
	/* 800A98A4 E0838020 */ WATCH_LOAD(0x800A98A4u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 1, 0); }
	/* 800A98A8 10E314A0 */ { double v0 = c->ps1[3], v1 = c->f[2].d; c->f[7].d = v0; c->ps1[7] = v1; }
	/* 800A98AC E0A30024 */ WATCH_LOAD(0x800A98ACu, (c->r[3] + (uint32_t)36)); { uint32_t ea = (c->r[3] + (uint32_t)36); psq_load(c, ea, 5, 0, 0); }
	/* 800A98B0 116301B2 */ { double v0 = (double)(float)(c->f[3].d * c->f[6].d), v1 = (double)(float)(c->ps1[3] * c->ps1[6]); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A98B4 11A501F2 */ { double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->ps1[7]); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A98B8 110524A0 */ { double v0 = c->ps1[5], v1 = c->f[4].d; c->f[8].d = v0; c->ps1[8] = v1; }
	/* 800A98BC 116159F8 */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[7].d, -c->f[11].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[7], -c->ps1[11])); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A98C0 11810232 */ { double v0 = (double)(float)(c->f[1].d * c->f[8].d), v1 = (double)(float)(c->ps1[1] * c->ps1[8]); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A98C4 11A36A38 */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[8].d, -c->f[13].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[8], -c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A98C8 11430132 */ { double v0 = (double)(float)(c->f[3].d * c->f[4].d), v1 = (double)(float)(c->ps1[3] * c->ps1[4]); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A98CC 118561B8 */ { double v0 = (double)(float)(fma(c->f[5].d, c->f[6].d, -c->f[12].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[6], -c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A98D0 11200172 */ { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->ps1[5]); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A98D4 110100B2 */ { double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A98D8 10C63028 */ { double v0 = (double)(float)(c->f[6].d - c->f[6].d), v1 = (double)(float)(c->ps1[6] - c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A98DC 11425178 */ { double v0 = (double)(float)(fma(c->f[2].d, c->f[5].d, -c->f[10].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[5], -c->ps1[10])); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A98E0 10E00372 */ { double v0 = (double)(float)(c->f[0].d * c->f[13].d), v1 = (double)(float)(c->ps1[0] * c->ps1[13]); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98E4 11214938 */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[4].d, -c->f[9].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[4], -c->ps1[9])); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A98E8 10E23B3A */ { double v0 = (double)(float)(fma(c->f[2].d, c->f[12].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[12], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98EC 110040F8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[8].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[8])); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A98F0 10E43AFA */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[11].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[11], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98F4 10073040 */ c->cr[0] = FCMP(c->f[7].d, c->f[6].d);
	/* 800A98F8 4082000C */ if ((!CRB(2))) { goto L_800A9904; }
	/* 800A98FC 38600000 */ c->r[3] = 0x0u;
	/* 800A9900 4E800020 */ RET();
L_800A9904:
	/* 800A9904 EC003830 */ { double v = (double)(float)(1.0 / c->f[7].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800A9908 10C0002A */ { double v0 = (double)(float)(c->f[0].d + c->f[0].d), v1 = (double)(float)(c->ps1[0] + c->ps1[0]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A990C 10A00032 */ { double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800A9910 1007317C */ { double v0 = (double)(float)(-fma(c->f[7].d, c->f[5].d, -c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[7], c->ps1[5], -c->ps1[6])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9914 C023000C */ WATCH_LOAD(0x800A9914u, (c->r[3] + (uint32_t)12)); { uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 800A9918 11AD0018 */ { double v0 = (double)(float)(c->f[13].d * c->f[0].d), v1 = (double)(float)(c->ps1[13] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A991C C043001C */ WATCH_LOAD(0x800A991Cu, (c->r[3] + (uint32_t)28)); { uint32_t ea = (c->r[3] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 800A9920 118C0018 */ { double v0 = (double)(float)(c->f[12].d * c->f[0].d), v1 = (double)(float)(c->ps1[12] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A9924 C063002C */ WATCH_LOAD(0x800A9924u, (c->r[3] + (uint32_t)44)); { uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 800A9928 116B0018 */ { double v0 = (double)(float)(c->f[11].d * c->f[0].d), v1 = (double)(float)(c->ps1[11] * c->f[0].d); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A992C 10AD6420 */ { double v0 = c->f[13].d, v1 = c->f[12].d; c->f[5].d = v0; c->ps1[5] = v1; }
	/* 800A9930 114A0018 */ { double v0 = (double)(float)(c->f[10].d * c->f[0].d), v1 = (double)(float)(c->ps1[10] * c->f[0].d); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A9934 108D64E0 */ { double v0 = c->ps1[13], v1 = c->ps1[12]; c->f[4].d = v0; c->ps1[4] = v1; }
	/* 800A9938 11290018 */ { double v0 = (double)(float)(c->f[9].d * c->f[0].d), v1 = (double)(float)(c->ps1[9] * c->f[0].d); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A993C F0A40000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A993Cu, c->r[4]);
	/* 800A9940 10CD0072 */ { double v0 = (double)(float)(c->f[13].d * c->f[1].d), v1 = (double)(float)(c->ps1[13] * c->ps1[1]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9944 F0840010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9944u, (c->r[4] + (uint32_t)16));
	/* 800A9948 11080018 */ { double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->f[0].d); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A994C 10CC30BA */ { double v0 = (double)(float)(fma(c->f[12].d, c->f[2].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[12], c->ps1[2], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9950 F1448020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 10, 1, 0); } WATCH_STORE(0x800A9950u, (c->r[4] + (uint32_t)32));
	/* 800A9954 10CB30FE */ { double v0 = (double)(float)(-fma(c->f[11].d, c->f[3].d, c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[11], c->ps1[3], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9958 F1248024 */ { uint32_t ea = (c->r[4] + (uint32_t)36); psq_store(c, ea, 9, 1, 0); } WATCH_STORE(0x800A9958u, (c->r[4] + (uint32_t)36));
	/* 800A995C 10EA0072 */ { double v0 = (double)(float)(c->f[10].d * c->f[1].d), v1 = (double)(float)(c->ps1[10] * c->ps1[1]); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A9960 10AB3420 */ { double v0 = c->f[11].d, v1 = c->f[6].d; c->f[5].d = v0; c->ps1[5] = v1; }
	/* 800A9964 F1048028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 8, 1, 0); } WATCH_STORE(0x800A9964u, (c->r[4] + (uint32_t)40));
	/* 800A9968 108B34E0 */ { double v0 = c->ps1[11], v1 = c->ps1[6]; c->f[4].d = v0; c->ps1[4] = v1; }
	/* 800A996C F0A40008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A996Cu, (c->r[4] + (uint32_t)8));
	/* 800A9970 10E938BA */ { double v0 = (double)(float)(fma(c->f[9].d, c->f[2].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[2], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A9974 F0840018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9974u, (c->r[4] + (uint32_t)24));
	/* 800A9978 10E838FE */ { double v0 = (double)(float)(-fma(c->f[8].d, c->f[3].d, c->f[7].d)), v1 = (double)(float)(-fma(c->ps1[8], c->ps1[3], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A997C 38600001 */ c->r[3] = 0x1u;
	/* 800A9980 F0E4802C */ { uint32_t ea = (c->r[4] + (uint32_t)44); psq_store(c, ea, 7, 1, 0); } WATCH_STORE(0x800A9980u, (c->r[4] + (uint32_t)44));
	/* 800A9984 4E800020 */ RET();
}
static void fn_800A9C48(CPU* c) {
if(dspan(c->r[3],48)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd2_0=c->f[2].d,pd3_0=c->f[3].d;

	ENTER(0x800A9C48u);
	/* 800A9C48 C0028BC4 */ WATCH_LOAD(0x800A9C48u, 0x803d6fa4u); { double v = 0x0.0p+0f; pd0_0 = v; pd0_1 = v; }
	/* 800A9C4C D0230000 */ { uint32_t ea = c->r[3]; sf32d(ea, pd1_0); } WATCH_STORE(0x800A9C4Cu, c->r[3]);
	/* 800A9C50 F0030004 */ { uint32_t ea = (c->r[3] + (uint32_t)4); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C50u, (c->r[3] + (uint32_t)4));
	/* 800A9C54 F003000C */ { uint32_t ea = (c->r[3] + (uint32_t)12); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C54u, (c->r[3] + (uint32_t)12));
	/* 800A9C58 D0430014 */ { uint32_t ea = (c->r[3] + (uint32_t)20); sf32d(ea, pd2_0); } WATCH_STORE(0x800A9C58u, (c->r[3] + (uint32_t)20));
	/* 800A9C5C F0030018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C5Cu, (c->r[3] + (uint32_t)24));
	/* 800A9C60 F0030020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C60u, (c->r[3] + (uint32_t)32));
	/* 800A9C64 D0630028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); sf32d(ea, pd3_0); } WATCH_STORE(0x800A9C64u, (c->r[3] + (uint32_t)40));
	/* 800A9C68 D003002C */ { uint32_t ea = (c->r[3] + (uint32_t)44); sf32d(ea, pd0_0); } WATCH_STORE(0x800A9C68u, (c->r[3] + (uint32_t)44));
	/* 800A9C6C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->f[2].d=pd2_0;c->f[3].d=pd3_0;return;}
}

	ENTER(0x800A9C48u);
	/* 800A9C48 C0028BC4 */ WATCH_LOAD(0x800A9C48u, 0x803d6fa4u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 800A9C4C D0230000 */ { uint32_t ea = c->r[3]; STF32(ea, c->f[1].d); } WATCH_STORE(0x800A9C4Cu, c->r[3]);
	/* 800A9C50 F0030004 */ { uint32_t ea = (c->r[3] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C50u, (c->r[3] + (uint32_t)4));
	/* 800A9C54 F003000C */ { uint32_t ea = (c->r[3] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C54u, (c->r[3] + (uint32_t)12));
	/* 800A9C58 D0430014 */ { uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[2].d); } WATCH_STORE(0x800A9C58u, (c->r[3] + (uint32_t)20));
	/* 800A9C5C F0030018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C5Cu, (c->r[3] + (uint32_t)24));
	/* 800A9C60 F0030020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C60u, (c->r[3] + (uint32_t)32));
	/* 800A9C64 D0630028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); STF32(ea, c->f[3].d); } WATCH_STORE(0x800A9C64u, (c->r[3] + (uint32_t)40));
	/* 800A9C68 D003002C */ { uint32_t ea = (c->r[3] + (uint32_t)44); STF32(ea, c->f[0].d); } WATCH_STORE(0x800A9C68u, (c->r[3] + (uint32_t)44));
	/* 800A9C6C 4E800020 */ RET();
}
static void fn_800AA04C(CPU* c) {
if(dspan(c->r[3],48)&&dspan(c->r[4],12)&&dspan(c->r[5],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6],pd8_0=c->f[8].d,pd8_1=c->ps1[8],pd9_0=c->f[9].d,pd9_1=c->ps1[9],pd10_0=c->f[10].d,pd10_1=c->ps1[10],pd11_0=c->f[11].d,pd11_1=c->ps1[11],pd12_0=c->f[12].d,pd12_1=c->ps1[12];

	ENTER(0x800AA04Cu);
	/* 800AA04C E0040000 */ WATCH_LOAD(0x800AA04Cu, c->r[4]); { uint32_t ea = c->r[4]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA050 E0430000 */ WATCH_LOAD(0x800AA050u, c->r[3]); { uint32_t ea = c->r[3]; pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA054 E0248008 */ WATCH_LOAD(0x800AA054u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); pd1_0=lf32d(ea);pd1_1=1.; }
	/* 800AA058 10820032 */ { double v0 = (double)(float)(pd2_0 * pd0_0), v1 = (double)(float)(pd2_1 * pd0_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA05C E0630008 */ WATCH_LOAD(0x800AA05Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800AA060 10A3207A */ { double v0 = (double)(float)(fma(pd3_0, pd1_0, pd4_0)), v1 = (double)(float)(fma(pd3_1, pd1_1, pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA064 E1030010 */ WATCH_LOAD(0x800AA064u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); pd8_0=lf32d(ea);pd8_1=lf32d(ea+4); }
	/* 800AA068 10C52994 */ { double v0 = (double)(float)(pd5_0 + pd5_1), v1 = (double)(float)(pd6_1); pd6_0 = v0; pd6_1 = v1;   }
	/* 800AA06C E1230018 */ WATCH_LOAD(0x800AA06Cu, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); pd9_0=lf32d(ea);pd9_1=lf32d(ea+4); }
	/* 800AA070 11480032 */ { double v0 = (double)(float)(pd8_0 * pd0_0), v1 = (double)(float)(pd8_1 * pd0_1); pd10_0 = v0; pd10_1 = v1;   }
	/* 800AA074 F0C58000 */ { uint32_t ea = c->r[5]; sf32d(ea,(float)pd6_0); } WATCH_STORE(0x800AA074u, c->r[5]);
	/* 800AA078 1169507A */ { double v0 = (double)(float)(fma(pd9_0, pd1_0, pd10_0)), v1 = (double)(float)(fma(pd9_1, pd1_1, pd10_1)); pd11_0 = v0; pd11_1 = v1;   }
	/* 800AA07C E0430020 */ WATCH_LOAD(0x800AA07Cu, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA080 118B5B14 */ { double v0 = (double)(float)(pd11_0 + pd11_1), v1 = (double)(float)(pd12_1); pd12_0 = v0; pd12_1 = v1;   }
	/* 800AA084 E0630028 */ WATCH_LOAD(0x800AA084u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800AA088 10820032 */ { double v0 = (double)(float)(pd2_0 * pd0_0), v1 = (double)(float)(pd2_1 * pd0_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA08C F1858004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); sf32d(ea,(float)pd12_0); } WATCH_STORE(0x800AA08Cu, (c->r[5] + (uint32_t)4));
	/* 800AA090 10A3207A */ { double v0 = (double)(float)(fma(pd3_0, pd1_0, pd4_0)), v1 = (double)(float)(fma(pd3_1, pd1_1, pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA094 10C52994 */ { double v0 = (double)(float)(pd5_0 + pd5_1), v1 = (double)(float)(pd6_1); pd6_0 = v0; pd6_1 = v1;   }
	/* 800AA098 F0C58008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); sf32d(ea,(float)pd6_0); } WATCH_STORE(0x800AA098u, (c->r[5] + (uint32_t)8));
	/* 800AA09C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;c->f[8].d=pd8_0;c->ps1[8]=pd8_1;c->f[9].d=pd9_0;c->ps1[9]=pd9_1;c->f[10].d=pd10_0;c->ps1[10]=pd10_1;c->f[11].d=pd11_0;c->ps1[11]=pd11_1;c->f[12].d=pd12_0;c->ps1[12]=pd12_1;return;}
}

	ENTER(0x800AA04Cu);
	/* 800AA04C E0040000 */ WATCH_LOAD(0x800AA04Cu, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA050 E0430000 */ WATCH_LOAD(0x800AA050u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
	/* 800AA054 E0248008 */ WATCH_LOAD(0x800AA054u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 800AA058 10820032 */ { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA05C E0630008 */ WATCH_LOAD(0x800AA05Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
	/* 800AA060 10A3207A */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA064 E1030010 */ WATCH_LOAD(0x800AA064u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
	/* 800AA068 10C52994 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800AA06C E1230018 */ WATCH_LOAD(0x800AA06Cu, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
	/* 800AA070 11480032 */ { double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800AA074 F0C58000 */ { uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } WATCH_STORE(0x800AA074u, c->r[5]);
	/* 800AA078 1169507A */ { double v0 = (double)(float)(fma(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800AA07C E0430020 */ WATCH_LOAD(0x800AA07Cu, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
	/* 800AA080 118B5B14 */ { double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800AA084 E0630028 */ WATCH_LOAD(0x800AA084u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
	/* 800AA088 10820032 */ { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA08C F1858004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } WATCH_STORE(0x800AA08Cu, (c->r[5] + (uint32_t)4));
	/* 800AA090 10A3207A */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA094 10C52994 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800AA098 F0C58008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } WATCH_STORE(0x800AA098u, (c->r[5] + (uint32_t)8));
	/* 800AA09C 4E800020 */ RET();
}
static void fn_800AA45C(CPU* c) {
if(dspan(c->r[3],12)&&dspan(c->r[4],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6];

	ENTER(0x800AA45Cu);
	/* 800AA45C C0028BF8 */ WATCH_LOAD(0x800AA45Cu, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; pd0_0 = v; pd0_1 = v; }
	/* 800AA460 C0228BFC */ WATCH_LOAD(0x800AA460u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; pd1_0 = v; pd1_1 = v; }
	/* 800AA464 E0430000 */ WATCH_LOAD(0x800AA464u, c->r[3]); { uint32_t ea = c->r[3]; pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA468 10A200B2 */ { double v0 = (double)(float)(pd2_0 * pd2_0), v1 = (double)(float)(pd2_1 * pd2_1); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA46C E0638008 */ WATCH_LOAD(0x800AA46Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd3_0=lf32d(ea);pd3_1=1.; }
	/* 800AA470 108328FA */ { double v0 = (double)(float)(fma(pd3_0, pd3_0, pd5_0)), v1 = (double)(float)(fma(pd3_1, pd3_1, pd5_1)); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA474 108428D4 */ { double v0 = (double)(float)(pd4_0 + pd5_1), v1 = (double)(float)(pd3_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA478 FCA02034 */ { double v = 1.0 / sqrt(pd4_0); pd5_0 = v;   }
	/* 800AA47C ECC50172 */ { double v = (double)(float)(pd5_0 * pd5_0); pd6_0 = v; pd6_1 = v;   }
	/* 800AA480 EC050032 */ { double v = (double)(float)(pd5_0 * pd0_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA484 ECC6093C */ { double v = (double)(float)(-fma(pd6_0, pd4_0, -pd1_0)); pd6_0 = v; pd6_1 = v;   }
	/* 800AA488 ECA60032 */ { double v = (double)(float)(pd6_0 * pd0_0); pd5_0 = v; pd5_1 = v;   }
	/* 800AA48C 10420158 */ { double v0 = (double)(float)(pd2_0 * pd5_0), v1 = (double)(float)(pd2_1 * pd5_0); pd2_0 = v0; pd2_1 = v1;   }
	/* 800AA490 F0440000 */ { uint32_t ea = c->r[4]; sf32d(ea,(float)pd2_0);sf32d(ea+4,(float)pd2_1); } WATCH_STORE(0x800AA490u, c->r[4]);
	/* 800AA494 10630158 */ { double v0 = (double)(float)(pd3_0 * pd5_0), v1 = (double)(float)(pd3_1 * pd5_0); pd3_0 = v0; pd3_1 = v1;   }
	/* 800AA498 F0648008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); sf32d(ea,(float)pd3_0); } WATCH_STORE(0x800AA498u, (c->r[4] + (uint32_t)8));
	/* 800AA49C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;return;}
}

	ENTER(0x800AA45Cu);
	/* 800AA45C C0028BF8 */ WATCH_LOAD(0x800AA45Cu, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 800AA460 C0228BFC */ WATCH_LOAD(0x800AA460u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; c->f[1].d = v; c->ps1[1] = v; }
	/* 800AA464 E0430000 */ WATCH_LOAD(0x800AA464u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
	/* 800AA468 10A200B2 */ { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA46C E0638008 */ WATCH_LOAD(0x800AA46Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
	/* 800AA470 108328FA */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA474 108428D4 */ { double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA478 FCA02034 */ { double v = 1.0 / sqrt(c->f[4].d); c->f[5].d = v;   }
	/* 800AA47C ECC50172 */ { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[6].d = v; c->ps1[6] = v;   }
	/* 800AA480 EC050032 */ { double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA484 ECC6093C */ { double v = (double)(float)(-fma(c->f[6].d, c->f[4].d, -c->f[1].d)); c->f[6].d = v; c->ps1[6] = v;   }
	/* 800AA488 ECA60032 */ { double v = (double)(float)(c->f[6].d * c->f[0].d); c->f[5].d = v; c->ps1[5] = v;   }
	/* 800AA48C 10420158 */ { double v0 = (double)(float)(c->f[2].d * c->f[5].d), v1 = (double)(float)(c->ps1[2] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800AA490 F0440000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x800AA490u, c->r[4]);
	/* 800AA494 10630158 */ { double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[3].d = v0; c->ps1[3] = v1;   }
	/* 800AA498 F0648008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 3, 1, 0); } WATCH_STORE(0x800AA498u, (c->r[4] + (uint32_t)8));
	/* 800AA49C 4E800020 */ RET();
}
static void fn_800AA4A0(CPU* c) {
if(dspan(c->r[3],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4];

	ENTER(0x800AA4A0u);
	/* 800AA4A0 C0828BF8 */ WATCH_LOAD(0x800AA4A0u, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; pd4_0 = v; pd4_1 = v; }
	/* 800AA4A4 E0030000 */ WATCH_LOAD(0x800AA4A4u, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA4A8 10000032 */ { double v0 = (double)(float)(pd0_0 * pd0_0), v1 = (double)(float)(pd0_1 * pd0_1); pd0_0 = v0; pd0_1 = v1;   }
	/* 800AA4AC C0230008 */ WATCH_LOAD(0x800AA4ACu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = lf32d(ea); pd1_0 = v; pd1_1 = v; }
	/* 800AA4B0 EC442028 */ { double v = (double)(float)(pd4_0 - pd4_0); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4B4 1021007A */ { double v0 = (double)(float)(fma(pd1_0, pd1_0, pd0_0)), v1 = (double)(float)(fma(pd1_1, pd1_1, pd0_1)); pd1_0 = v0; pd1_1 = v1;   }
	/* 800AA4B8 10210014 */ { double v0 = (double)(float)(pd1_0 + pd0_1), v1 = (double)(float)(pd0_1); pd1_0 = v0; pd1_1 = v1;   }
	/* 800AA4BC FC011000 */ c->cr[0] = FCMP(pd1_0, pd2_0);
	/* 800AA4C0 41820020 */ if ((CRB(2))) { goto LF_800AA4E0; }
	/* 800AA4C4 FC000834 */ { double v = 1.0 / sqrt(pd1_0); pd0_0 = v;   }
	/* 800AA4C8 C0628BFC */ WATCH_LOAD(0x800AA4C8u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; pd3_0 = v; pd3_1 = v; }
	/* 800AA4CC EC400032 */ { double v = (double)(float)(pd0_0 * pd0_0); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4D0 EC000132 */ { double v = (double)(float)(pd0_0 * pd4_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA4D4 EC42187C */ { double v = (double)(float)(-fma(pd2_0, pd1_0, -pd3_0)); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4D8 EC020032 */ { double v = (double)(float)(pd2_0 * pd0_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA4DC EC210032 */ { double v = (double)(float)(pd1_0 * pd0_0); pd1_0 = v; pd1_1 = v;   }
LF_800AA4E0:
	/* 800AA4E0 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;return;}
}

	ENTER(0x800AA4A0u);
	/* 800AA4A0 C0828BF8 */ WATCH_LOAD(0x800AA4A0u, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; c->f[4].d = v; c->ps1[4] = v; }
	/* 800AA4A4 E0030000 */ WATCH_LOAD(0x800AA4A4u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA4A8 10000032 */ { double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800AA4AC C0230008 */ WATCH_LOAD(0x800AA4ACu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 800AA4B0 EC442028 */ { double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4B4 1021007A */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 800AA4B8 10210014 */ { double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 800AA4BC FC011000 */ c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
	/* 800AA4C0 41820020 */ if ((CRB(2))) { goto L_800AA4E0; }
	/* 800AA4C4 FC000834 */ { double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;   }
	/* 800AA4C8 C0628BFC */ WATCH_LOAD(0x800AA4C8u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; c->f[3].d = v; c->ps1[3] = v; }
	/* 800AA4CC EC400032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4D0 EC000132 */ { double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA4D4 EC42187C */ { double v = (double)(float)(-fma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4D8 EC020032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA4DC EC210032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
L_800AA4E0:
	/* 800AA4E0 4E800020 */ RET();
}
static void fn_800AA504(CPU* c) {
if(dspan(c->r[3],12)&&dspan(c->r[4],12)&&dspan(c->r[5],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6],pd7_0=c->f[7].d,pd7_1=c->ps1[7],pd8_0=c->f[8].d,pd8_1=c->ps1[8],pd9_0=c->f[9].d,pd9_1=c->ps1[9],pd10_0=c->f[10].d,pd10_1=c->ps1[10];

	ENTER(0x800AA504u);
	/* 800AA504 E0240000 */ WATCH_LOAD(0x800AA504u, c->r[4]); { uint32_t ea = c->r[4]; pd1_0=lf32d(ea);pd1_1=lf32d(ea+4); }
	/* 800AA508 C0430008 */ WATCH_LOAD(0x800AA508u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = lf32d(ea); pd2_0 = v; pd2_1 = v; }
	/* 800AA50C E0030000 */ WATCH_LOAD(0x800AA50Cu, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA510 10C10CA0 */ { double v0 = pd1_1, v1 = pd1_0; pd6_0 = v0; pd6_1 = v1; }
	/* 800AA514 C0640008 */ WATCH_LOAD(0x800AA514u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); double v = lf32d(ea); pd3_0 = v; pd3_1 = v; }
	/* 800AA518 108100B2 */ { double v0 = (double)(float)(pd1_0 * pd2_0), v1 = (double)(float)(pd1_1 * pd2_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA51C 10E10018 */ { double v0 = (double)(float)(pd1_0 * pd0_0), v1 = (double)(float)(pd1_1 * pd0_0); pd7_0 = v0; pd7_1 = v1;   }
	/* 800AA520 10A020F8 */ { double v0 = (double)(float)(fma(pd0_0, pd3_0, -pd4_0)), v1 = (double)(float)(fma(pd0_1, pd3_1, -pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA524 110039B8 */ { double v0 = (double)(float)(fma(pd0_0, pd6_0, -pd7_0)), v1 = (double)(float)(fma(pd0_1, pd6_1, -pd7_1)); pd8_0 = v0; pd8_1 = v1;   }
	/* 800AA528 11252CE0 */ { double v0 = pd5_1, v1 = pd5_1; pd9_0 = v0; pd9_1 = v1; }
	/* 800AA52C 11454460 */ { double v0 = pd5_0, v1 = pd8_1; pd10_0 = v0; pd10_1 = v1; }
	/* 800AA530 F1258000 */ { uint32_t ea = c->r[5]; sf32d(ea,(float)pd9_0); } WATCH_STORE(0x800AA530u, c->r[5]);
	/* 800AA534 11405050 */ { double v0 = -pd10_0, v1 = -pd10_1; pd10_0 = v0; pd10_1 = v1; }
	/* 800AA538 F1450004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); sf32d(ea,(float)pd10_0);sf32d(ea+4,(float)pd10_1); } WATCH_STORE(0x800AA538u, (c->r[5] + (uint32_t)4));
	/* 800AA53C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;c->f[7].d=pd7_0;c->ps1[7]=pd7_1;c->f[8].d=pd8_0;c->ps1[8]=pd8_1;c->f[9].d=pd9_0;c->ps1[9]=pd9_1;c->f[10].d=pd10_0;c->ps1[10]=pd10_1;return;}
}

	ENTER(0x800AA504u);
	/* 800AA504 E0240000 */ WATCH_LOAD(0x800AA504u, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
	/* 800AA508 C0430008 */ WATCH_LOAD(0x800AA508u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 800AA50C E0030000 */ WATCH_LOAD(0x800AA50Cu, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA510 10C10CA0 */ { double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
	/* 800AA514 C0640008 */ WATCH_LOAD(0x800AA514u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 800AA518 108100B2 */ { double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA51C 10E10018 */ { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800AA520 10A020F8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA524 110039B8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800AA528 11252CE0 */ { double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
	/* 800AA52C 11454460 */ { double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
	/* 800AA530 F1258000 */ { uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } WATCH_STORE(0x800AA530u, c->r[5]);
	/* 800AA534 11405050 */ { double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
	/* 800AA538 F1450004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } WATCH_STORE(0x800AA538u, (c->r[5] + (uint32_t)4));
	/* 800AA53C 4E800020 */ RET();
}
static void fn_801C0754(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x801C0754u);
	/* 801C0754 9421FF20 */ { uint32_t ea = (c->r[1] + (uint32_t)-224); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x801C0754u, c->r[1]);
	/* 801C0758 7C0802A6 */ c->r[0] = c->lr;
	/* 801C075C 900100E4 */ ss32((c->r[1] + (uint32_t)228), c->r[0]); WATCH_STORE(0x801C075Cu, (c->r[1] + (uint32_t)228));
	/* 801C0760 DBE100D0 */ { uint32_t ea = (c->r[1] + (uint32_t)208); ss64(ea, c->f[31].u); } WATCH_STORE(0x801C0760u, (c->r[1] + (uint32_t)208));
	/* 801C0764 F3E100D8 */ { uint32_t ea = (c->r[1] + (uint32_t)216); ssp(c,ea,31,0); } WATCH_STORE(0x801C0764u, (c->r[1] + (uint32_t)216));
	/* 801C0768 DBC100C0 */ { uint32_t ea = (c->r[1] + (uint32_t)192); ss64(ea, c->f[30].u); } WATCH_STORE(0x801C0768u, (c->r[1] + (uint32_t)192));
	/* 801C076C F3C100C8 */ { uint32_t ea = (c->r[1] + (uint32_t)200); ssp(c,ea,30,0); } WATCH_STORE(0x801C076Cu, (c->r[1] + (uint32_t)200));
	/* 801C0770 BF8100B0 */ { uint32_t ea = (c->r[1] + (uint32_t)176); ss32(ea + 0, c->r[28]); ss32(ea + 4, c->r[29]); ss32(ea + 8, c->r[30]); ss32(ea + 12, c->r[31]); } WATCH_STORE(0x801C0770u, (c->r[1] + (uint32_t)176));
	/* 801C0774 3C60803D */ c->r[3] = 0x803D0000u;
	/* 801C0778 FFC00890 */ c->f[30].u = c->f[1].u;
	/* 801C077C C062AC94 */ WATCH_LOAD(0x801C077Cu, 0x803d9074u); { double v = 0x1.0000000000000p+5f; c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0780 39000000 */ c->r[8] = 0x0u;
	/* 801C0784 C0033844 */ WATCH_LOAD(0x801C0784u, (c->r[3] + (uint32_t)14404)); { uint32_t ea = (c->r[3] + (uint32_t)14404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0788 FFE01090 */ c->f[31].u = c->f[2].u;
	/* 801C078C C0240000 */ WATCH_LOAD(0x801C078Cu, c->r[4]); { uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0790 EC430032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C0794 C0050000 */ WATCH_LOAD(0x801C0794u, c->r[5]); { uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0798 7C9C2378 */ c->r[28] = c->r[4];
	/* 801C079C 7CBD2B78 */ c->r[29] = c->r[5];
	/* 801C07A0 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C07A4 7CDE3378 */ c->r[30] = c->r[6];
	/* 801C07A8 FC601050 */ c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
	/* 801C07AC 7CFF3B78 */ c->r[31] = c->r[7];
	/* 801C07B0 7D034378 */ c->r[3] = c->r[8];
	/* 801C07B4 7D004378 */ c->r[0] = c->r[8];
	/* 801C07B8 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C07BC 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07C0 40820014 */ if ((!CRB(2))) { goto L_801C07D4; }
	/* 801C07C4 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C07C8 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07CC 40820008 */ if ((!CRB(2))) { goto L_801C07D4; }
	/* 801C07D0 38000001 */ c->r[0] = 0x1u;
L_801C07D4:
	/* 801C07D4 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C07D8 4182003C */ if ((CRB(2))) { goto L_801C0814; }
	/* 801C07DC C03C0004 */ WATCH_LOAD(0x801C07DCu, (c->r[28] + (uint32_t)4)); { uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C07E0 38000000 */ c->r[0] = 0x0u;
	/* 801C07E4 C01D0004 */ WATCH_LOAD(0x801C07E4u, (c->r[29] + (uint32_t)4)); { uint32_t ea = (c->r[29] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C07E8 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C07EC FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C07F0 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07F4 40820014 */ if ((!CRB(2))) { goto L_801C0808; }
	/* 801C07F8 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C07FC 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0800 40820008 */ if ((!CRB(2))) { goto L_801C0808; }
	/* 801C0804 38000001 */ c->r[0] = 0x1u;
L_801C0808:
	/* 801C0808 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C080C 41820008 */ if ((CRB(2))) { goto L_801C0814; }
	/* 801C0810 38600001 */ c->r[3] = 0x1u;
L_801C0814:
	/* 801C0814 5460063F */ c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C0818 4182003C */ if ((CRB(2))) { goto L_801C0854; }
	/* 801C081C C03C0008 */ WATCH_LOAD(0x801C081Cu, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0820 38000000 */ c->r[0] = 0x0u;
	/* 801C0824 C01D0008 */ WATCH_LOAD(0x801C0824u, (c->r[29] + (uint32_t)8)); { uint32_t ea = (c->r[29] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0828 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C082C FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C0830 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0834 40820014 */ if ((!CRB(2))) { goto L_801C0848; }
	/* 801C0838 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C083C 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0840 40820008 */ if ((!CRB(2))) { goto L_801C0848; }
	/* 801C0844 38000001 */ c->r[0] = 0x1u;
L_801C0848:
	/* 801C0848 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C084C 41820008 */ if ((CRB(2))) { goto L_801C0854; }
	/* 801C0850 39000001 */ c->r[8] = 0x1u;
L_801C0854:
	/* 801C0854 5500063F */ c->r[0] = c->r[8] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C0858 41820018 */ if ((CRB(2))) { goto L_801C0870; }
	/* 801C085C E03C0000 */ WATCH_LOAD(0x801C085Cu, c->r[28]); { uint32_t ea = c->r[28]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0860 C01C0008 */ WATCH_LOAD(0x801C0860u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0864 F03F0000 */ { uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0864u, c->r[31]);
	/* 801C0868 D01F0008 */ { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0868u, (c->r[31] + (uint32_t)8));
	/* 801C086C 48000198 */ goto L_801C0A04;
L_801C0870:
	/* 801C0870 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C0874 4BEE9C2D */ c->lr = 0x801C0878u; fn_800AA4A0(c);
	/* 801C0878 C002AC90 */ WATCH_LOAD(0x801C0878u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C087C FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0880 4082000C */ if ((!CRB(2))) { goto L_801C088C; }
	/* 801C0884 C002ACA0 */ WATCH_LOAD(0x801C0884u, 0x803d9080u); { double v = -0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0888 D01E0008 */ { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0888u, (c->r[30] + (uint32_t)8));
L_801C088C:
	/* 801C088C E03D0000 */ WATCH_LOAD(0x801C088Cu, c->r[29]); { uint32_t ea = c->r[29]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0890 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0894 E01C0000 */ WATCH_LOAD(0x801C0894u, c->r[28]); { uint32_t ea = c->r[28]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0898 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C089C F0030000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C089Cu, c->r[3]);
	/* 801C08A0 E03D8008 */ WATCH_LOAD(0x801C08A0u, (c->r[29] + (uint32_t)8)); { uint32_t ea = (c->r[29] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 801C08A4 E01C8008 */ WATCH_LOAD(0x801C08A4u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801C08A8 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C08AC F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C08ACu, (c->r[3] + (uint32_t)8));
	/* 801C08B0 4BEE9BF1 */ c->lr = 0x801C08B4u; fn_800AA4A0(c);
	/* 801C08B4 C002AC90 */ WATCH_LOAD(0x801C08B4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C08B8 FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C08BC 4082000C */ if ((!CRB(2))) { goto L_801C08C8; }
	/* 801C08C0 C002AC9C */ WATCH_LOAD(0x801C08C0u, 0x803d907cu); { double v = 0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C08C4 D001000C */ { uint32_t ea = (c->r[1] + (uint32_t)12); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C08C4u, (c->r[1] + (uint32_t)12));
L_801C08C8:
	/* 801C08C8 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C08CC 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08D0 4BEE9B8D */ c->lr = 0x801C08D4u; fn_800AA45C(c);
	/* 801C08D4 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C08D8 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08DC 38A1002C */ c->r[5] = c->r[1] + (uint32_t)44;
	/* 801C08E0 4BEE9C25 */ c->lr = 0x801C08E4u; fn_800AA504(c);
	/* 801C08E4 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C08E8 7C641B78 */ c->r[4] = c->r[3];
	/* 801C08EC 4BEE9B71 */ c->lr = 0x801C08F0u; fn_800AA45C(c);
	/* 801C08F0 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C08F4 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08F8 38A10020 */ c->r[5] = c->r[1] + (uint32_t)32;
	/* 801C08FC 4BEE9C09 */ c->lr = 0x801C0900u; fn_800AA504(c);
	/* 801C0900 C1010014 */ WATCH_LOAD(0x801C0900u, (c->r[1] + (uint32_t)20)); { uint32_t ea = (c->r[1] + (uint32_t)20); double v = lf32d(ea); c->f[8].d = v; c->ps1[8] = v; }
	/* 801C0904 38610080 */ c->r[3] = c->r[1] + (uint32_t)128;
	/* 801C0908 C0E10018 */ WATCH_LOAD(0x801C0908u, (c->r[1] + (uint32_t)24)); { uint32_t ea = (c->r[1] + (uint32_t)24); double v = lf32d(ea); c->f[7].d = v; c->ps1[7] = v; }
	/* 801C090C 38810050 */ c->r[4] = c->r[1] + (uint32_t)80;
	/* 801C0910 C0C1001C */ WATCH_LOAD(0x801C0910u, (c->r[1] + (uint32_t)28)); { uint32_t ea = (c->r[1] + (uint32_t)28); double v = lf32d(ea); c->f[6].d = v; c->ps1[6] = v; }
	/* 801C0914 C0A10020 */ WATCH_LOAD(0x801C0914u, (c->r[1] + (uint32_t)32)); { uint32_t ea = (c->r[1] + (uint32_t)32); double v = lf32d(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 801C0918 C0810024 */ WATCH_LOAD(0x801C0918u, (c->r[1] + (uint32_t)36)); { uint32_t ea = (c->r[1] + (uint32_t)36); double v = lf32d(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801C091C C0610028 */ WATCH_LOAD(0x801C091Cu, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0920 C041002C */ WATCH_LOAD(0x801C0920u, (c->r[1] + (uint32_t)44)); { uint32_t ea = (c->r[1] + (uint32_t)44); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0924 C0210030 */ WATCH_LOAD(0x801C0924u, (c->r[1] + (uint32_t)48)); { uint32_t ea = (c->r[1] + (uint32_t)48); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0928 C0010034 */ WATCH_LOAD(0x801C0928u, (c->r[1] + (uint32_t)52)); { uint32_t ea = (c->r[1] + (uint32_t)52); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C092C D1010080 */ { uint32_t ea = (c->r[1] + (uint32_t)128); sf32d(ea, c->f[8].d); } WATCH_STORE(0x801C092Cu, (c->r[1] + (uint32_t)128));
	/* 801C0930 D0E10090 */ { uint32_t ea = (c->r[1] + (uint32_t)144); sf32d(ea, c->f[7].d); } WATCH_STORE(0x801C0930u, (c->r[1] + (uint32_t)144));
	/* 801C0934 D0C100A0 */ { uint32_t ea = (c->r[1] + (uint32_t)160); sf32d(ea, c->f[6].d); } WATCH_STORE(0x801C0934u, (c->r[1] + (uint32_t)160));
	/* 801C0938 D0A10084 */ { uint32_t ea = (c->r[1] + (uint32_t)132); sf32d(ea, c->f[5].d); } WATCH_STORE(0x801C0938u, (c->r[1] + (uint32_t)132));
	/* 801C093C D0810094 */ { uint32_t ea = (c->r[1] + (uint32_t)148); sf32d(ea, c->f[4].d); } WATCH_STORE(0x801C093Cu, (c->r[1] + (uint32_t)148));
	/* 801C0940 D06100A4 */ { uint32_t ea = (c->r[1] + (uint32_t)164); sf32d(ea, c->f[3].d); } WATCH_STORE(0x801C0940u, (c->r[1] + (uint32_t)164));
	/* 801C0944 D0410088 */ { uint32_t ea = (c->r[1] + (uint32_t)136); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0944u, (c->r[1] + (uint32_t)136));
	/* 801C0948 D0210098 */ { uint32_t ea = (c->r[1] + (uint32_t)152); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0948u, (c->r[1] + (uint32_t)152));
	/* 801C094C D00100A8 */ { uint32_t ea = (c->r[1] + (uint32_t)168); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C094Cu, (c->r[1] + (uint32_t)168));
	/* 801C0950 C01C0000 */ WATCH_LOAD(0x801C0950u, c->r[28]); { uint32_t ea = c->r[28]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0954 D001008C */ { uint32_t ea = (c->r[1] + (uint32_t)140); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0954u, (c->r[1] + (uint32_t)140));
	/* 801C0958 C01C0004 */ WATCH_LOAD(0x801C0958u, (c->r[28] + (uint32_t)4)); { uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C095C D001009C */ { uint32_t ea = (c->r[1] + (uint32_t)156); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C095Cu, (c->r[1] + (uint32_t)156));
	/* 801C0960 C01C0008 */ WATCH_LOAD(0x801C0960u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0964 D00100AC */ { uint32_t ea = (c->r[1] + (uint32_t)172); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0964u, (c->r[1] + (uint32_t)172));
	/* 801C0968 4BEE8F29 */ c->lr = 0x801C096Cu; fn_800A9890(c);
	/* 801C096C 7FA4EB78 */ c->r[4] = c->r[29];
	/* 801C0970 38610050 */ c->r[3] = c->r[1] + (uint32_t)80;
	/* 801C0974 38A10044 */ c->r[5] = c->r[1] + (uint32_t)68;
	/* 801C0978 4BEE96D5 */ c->lr = 0x801C097Cu; fn_800AA04C(c);
	/* 801C097C EC1EF82A */ { double v = (double)(float)(c->f[30].d + c->f[31].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C0980 C0610044 */ WATCH_LOAD(0x801C0980u, (c->r[1] + (uint32_t)68)); { uint32_t ea = (c->r[1] + (uint32_t)68); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0984 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C0988 4080005C */ if ((!CRB(0))) { goto L_801C09E4; }
	/* 801C098C EC9E07B2 */ { double v = (double)(float)(c->f[30].d * c->f[30].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 801C0990 C002ACA4 */ WATCH_LOAD(0x801C0990u, 0x803d9084u); { double v = 0x1.0000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0994 C042AC90 */ WATCH_LOAD(0x801C0994u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0998 EC0000F2 */ { double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C099C EC3F27FC */ { double v = (double)(float)(-fma(c->f[31].d, c->f[31].d, -c->f[4].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A0 EC2308FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A4 EC210024 */ { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A8 EC010072 */ { double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C09AC D0210038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C09ACu, (c->r[1] + (uint32_t)56));
	/* 801C09B0 EC240028 */ { double v = (double)(float)(c->f[4].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09B4 FC011040 */ c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
	/* 801C09B8 40800008 */ if ((!CRB(0))) { goto L_801C09C0; }
	/* 801C09BC 48000018 */ goto L_801C09D4;
L_801C09C0:
	/* 801C09C0 40810010 */ if ((!CRB(1))) { goto L_801C09D0; }
	/* 801C09C4 FC000834 */ { double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;   }
	/* 801C09C8 EC400072 */ { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C09CC 48000008 */ goto L_801C09D4;
L_801C09D0:
	/* 801C09D0 FC400890 */ c->f[2].u = c->f[1].u;
L_801C09D4:
	/* 801C09D4 C002AC90 */ WATCH_LOAD(0x801C09D4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C09D8 D041003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C09D8u, (c->r[1] + (uint32_t)60));
	/* 801C09DC D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09DCu, (c->r[1] + (uint32_t)64));
	/* 801C09E0 48000014 */ goto L_801C09F4;
L_801C09E4:
	/* 801C09E4 C002AC90 */ WATCH_LOAD(0x801C09E4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C09E8 D3C10038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[30].d); } WATCH_STORE(0x801C09E8u, (c->r[1] + (uint32_t)56));
	/* 801C09EC D001003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09ECu, (c->r[1] + (uint32_t)60));
	/* 801C09F0 D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09F0u, (c->r[1] + (uint32_t)64));
L_801C09F4:
	/* 801C09F4 7FE5FB78 */ c->r[5] = c->r[31];
	/* 801C09F8 38610080 */ c->r[3] = c->r[1] + (uint32_t)128;
	/* 801C09FC 38810038 */ c->r[4] = c->r[1] + (uint32_t)56;
	/* 801C0A00 4BEE964D */ c->lr = 0x801C0A04u; fn_800AA04C(c);
L_801C0A04:
	/* 801C0A04 E3E100D8 */ WATCH_LOAD(0x801C0A04u, (c->r[1] + (uint32_t)216)); { uint32_t ea = (c->r[1] + (uint32_t)216); slp(c,ea,31,0); }
	/* 801C0A08 CBE100D0 */ WATCH_LOAD(0x801C0A08u, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); c->f[31].u = sl64(ea); }
	/* 801C0A0C E3C100C8 */ WATCH_LOAD(0x801C0A0Cu, (c->r[1] + (uint32_t)200)); { uint32_t ea = (c->r[1] + (uint32_t)200); slp(c,ea,30,0); }
	/* 801C0A10 CBC100C0 */ WATCH_LOAD(0x801C0A10u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); c->f[30].u = sl64(ea); }
	/* 801C0A14 BB8100B0 */ { uint32_t ea = (c->r[1] + (uint32_t)176); c->r[28] = sl32(ea + 0); c->r[29] = sl32(ea + 4); c->r[30] = sl32(ea + 8); c->r[31] = sl32(ea + 12); }
	/* 801C0A18 800100E4 */ WATCH_LOAD(0x801C0A18u, (c->r[1] + (uint32_t)228)); c->r[0] = sl32((c->r[1] + (uint32_t)228));
	/* 801C0A1C 7C0803A6 */ c->lr = c->r[0];
	/* 801C0A20 382100E0 */ c->r[1] = c->r[1] + (uint32_t)224;
	/* 801C0A24 4E800020 */ RET();
}
static void fn_801C0A28(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x801C0A28u);
	/* 801C0A28 9421FED0 */ { uint32_t ea = (c->r[1] + (uint32_t)-304); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x801C0A28u, c->r[1]);
	/* 801C0A2C 7C0802A6 */ c->r[0] = c->lr;
	/* 801C0A30 90010134 */ ss32((c->r[1] + (uint32_t)308), c->r[0]); WATCH_STORE(0x801C0A30u, (c->r[1] + (uint32_t)308));
	/* 801C0A34 BEE1010C */ { uint32_t ea = (c->r[1] + (uint32_t)268); ss32(ea + 0, c->r[23]); ss32(ea + 4, c->r[24]); ss32(ea + 8, c->r[25]); ss32(ea + 12, c->r[26]); ss32(ea + 16, c->r[27]); ss32(ea + 20, c->r[28]); ss32(ea + 24, c->r[29]); ss32(ea + 28, c->r[30]); ss32(ea + 32, c->r[31]); } WATCH_STORE(0x801C0A34u, (c->r[1] + (uint32_t)268));
	/* 801C0A38 54BE0BFC */ c->r[30] = ROTL(c->r[5], 1) & 0x1FFFEu;
	/* 801C0A3C 7C7A1B78 */ c->r[26] = c->r[3];
	/* 801C0A40 7C9B2378 */ c->r[27] = c->r[4];
	/* 801C0A44 7CD73378 */ c->r[23] = c->r[6];
	/* 801C0A48 7CFF3B78 */ c->r[31] = c->r[7];
	/* 801C0A4C 7D1C4378 */ c->r[28] = c->r[8];
	/* 801C0A50 7D3D4B78 */ c->r[29] = c->r[9];
	/* 801C0A54 800300EC */ WATCH_LOAD(0x801C0A54u, (c->r[3] + (uint32_t)236)); c->r[0] = LD32((c->r[3] + (uint32_t)236));
	/* 801C0A58 80640084 */ WATCH_LOAD(0x801C0A58u, (c->r[4] + (uint32_t)132)); c->r[3] = LD32((c->r[4] + (uint32_t)132));
	/* 801C0A5C 7C80F214 */ { uint32_t x = c->r[0], y = c->r[30], r = x + y; c->r[4] = r; }
	/* 801C0A60 A004000C */ WATCH_LOAD(0x801C0A60u, (c->r[4] + (uint32_t)12)); c->r[0] = LD16((c->r[4] + (uint32_t)12));
	/* 801C0A64 388100D4 */ c->r[4] = c->r[1] + (uint32_t)212;
	/* 801C0A68 8063000C */ WATCH_LOAD(0x801C0A68u, (c->r[3] + (uint32_t)12)); c->r[3] = LD32((c->r[3] + (uint32_t)12));
	/* 801C0A6C 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0A70 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A74 4BEE8CCD */ c->lr = 0x801C0A78u; fn_800A9740(c);
	/* 801C0A78 807A00EC */ WATCH_LOAD(0x801C0A78u, (c->r[26] + (uint32_t)236)); c->r[3] = LD32((c->r[26] + (uint32_t)236));
	/* 801C0A7C 56E00BFC */ c->r[0] = ROTL(c->r[23], 1) & 0x1FFFEu;
	/* 801C0A80 80BB0084 */ WATCH_LOAD(0x801C0A80u, (c->r[27] + (uint32_t)132)); c->r[5] = LD32((c->r[27] + (uint32_t)132));
	/* 801C0A84 388100A4 */ c->r[4] = c->r[1] + (uint32_t)164;
	/* 801C0A88 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A8C A003000C */ WATCH_LOAD(0x801C0A8Cu, (c->r[3] + (uint32_t)12)); c->r[0] = LD16((c->r[3] + (uint32_t)12));
	/* 801C0A90 8065000C */ WATCH_LOAD(0x801C0A90u, (c->r[5] + (uint32_t)12)); c->r[3] = LD32((c->r[5] + (uint32_t)12));
	/* 801C0A94 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0A98 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A9C 4BEE8CA5 */ c->lr = 0x801C0AA0u; fn_800A9740(c);
	/* 801C0AA0 57E0043E */ c->r[0] = c->r[31] & 0xFFFFu;
	/* 801C0AA4 C0010100 */ WATCH_LOAD(0x801C0AA4u, (c->r[1] + (uint32_t)256)); { uint32_t ea = (c->r[1] + (uint32_t)256); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AA8 1F20000C */ c->r[25] = (uint32_t)((int32_t)c->r[0] * 12);
	/* 801C0AAC C02100F0 */ WATCH_LOAD(0x801C0AACu, (c->r[1] + (uint32_t)240)); { uint32_t ea = (c->r[1] + (uint32_t)240); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0AB0 C04100E0 */ WATCH_LOAD(0x801C0AB0u, (c->r[1] + (uint32_t)224)); { uint32_t ea = (c->r[1] + (uint32_t)224); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0AB4 38610074 */ c->r[3] = c->r[1] + (uint32_t)116;
	/* 801C0AB8 388100D4 */ c->r[4] = c->r[1] + (uint32_t)212;
	/* 801C0ABC 7FFACA14 */ { uint32_t x = c->r[26], y = c->r[25], r = x + y; c->r[31] = r; }
	/* 801C0AC0 D05F06C4 */ { uint32_t ea = (c->r[31] + (uint32_t)1732); STF32(ea, c->f[2].d); } WATCH_STORE(0x801C0AC0u, (c->r[31] + (uint32_t)1732));
	/* 801C0AC4 D03F06C8 */ { uint32_t ea = (c->r[31] + (uint32_t)1736); STF32(ea, c->f[1].d); } WATCH_STORE(0x801C0AC4u, (c->r[31] + (uint32_t)1736));
	/* 801C0AC8 D01F06CC */ { uint32_t ea = (c->r[31] + (uint32_t)1740); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0AC8u, (c->r[31] + (uint32_t)1740));
	/* 801C0ACC C00100F8 */ WATCH_LOAD(0x801C0ACCu, (c->r[1] + (uint32_t)248)); { uint32_t ea = (c->r[1] + (uint32_t)248); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AD0 C02100E8 */ WATCH_LOAD(0x801C0AD0u, (c->r[1] + (uint32_t)232)); { uint32_t ea = (c->r[1] + (uint32_t)232); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0AD4 C04100D8 */ WATCH_LOAD(0x801C0AD4u, (c->r[1] + (uint32_t)216)); { uint32_t ea = (c->r[1] + (uint32_t)216); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0AD8 D05F0724 */ { uint32_t ea = (c->r[31] + (uint32_t)1828); STF32(ea, c->f[2].d); } WATCH_STORE(0x801C0AD8u, (c->r[31] + (uint32_t)1828));
	/* 801C0ADC D03F0728 */ { uint32_t ea = (c->r[31] + (uint32_t)1832); STF32(ea, c->f[1].d); } WATCH_STORE(0x801C0ADCu, (c->r[31] + (uint32_t)1832));
	/* 801C0AE0 D01F072C */ { uint32_t ea = (c->r[31] + (uint32_t)1836); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0AE0u, (c->r[31] + (uint32_t)1836));
	/* 801C0AE4 48075459 */ c->lr = 0x801C0AE8u; fn_80235F3C(c);
	/* 801C0AE8 807A04E0 */ WATCH_LOAD(0x801C0AE8u, (c->r[26] + (uint32_t)1248)); c->r[3] = LD32((c->r[26] + (uint32_t)1248));
	/* 801C0AEC 88030070 */ WATCH_LOAD(0x801C0AECu, (c->r[3] + (uint32_t)112)); c->r[0] = LD8((c->r[3] + (uint32_t)112));
	/* 801C0AF0 5400077B */ c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
	/* 801C0AF4 4182008C */ if ((CRB(2))) { goto L_801C0B80; }
	/* 801C0AF8 C00100B0 */ WATCH_LOAD(0x801C0AF8u, (c->r[1] + (uint32_t)176)); { uint32_t ea = (c->r[1] + (uint32_t)176); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AFC 7FF8FB78 */ c->r[24] = c->r[31];
	/* 801C0B00 C02100C0 */ WATCH_LOAD(0x801C0B00u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0B04 3861005C */ c->r[3] = c->r[1] + (uint32_t)92;
	/* 801C0B08 D0010050 */ { uint32_t ea = (c->r[1] + (uint32_t)80); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B08u, (c->r[1] + (uint32_t)80));
	/* 801C0B0C C00100D0 */ WATCH_LOAD(0x801C0B0Cu, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B10 D0210054 */ { uint32_t ea = (c->r[1] + (uint32_t)84); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0B10u, (c->r[1] + (uint32_t)84));
	/* 801C0B14 E05806C4 */ WATCH_LOAD(0x801C0B14u, (c->r[24] + (uint32_t)1732)); { uint32_t ea = (c->r[24] + (uint32_t)1732); psq_load(c, ea, 2, 0, 0); }
	/* 801C0B18 E0210050 */ WATCH_LOAD(0x801C0B18u, (c->r[1] + (uint32_t)80)); { uint32_t ea = (c->r[1] + (uint32_t)80); slp(c,ea,1,0); }
	/* 801C0B1C D0010058 */ { uint32_t ea = (c->r[1] + (uint32_t)88); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B1Cu, (c->r[1] + (uint32_t)88));
	/* 801C0B20 10220828 */ { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801C0B24 E0018058 */ WATCH_LOAD(0x801C0B24u, (c->r[1] + (uint32_t)88)); { uint32_t ea = (c->r[1] + (uint32_t)88); slp(c,ea,0,1); }
	/* 801C0B28 F0230000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0B28u, c->r[3]);
	/* 801C0B2C E03886CC */ WATCH_LOAD(0x801C0B2Cu, (c->r[24] + (uint32_t)1740)); { uint32_t ea = (c->r[24] + (uint32_t)1740); psq_load(c, ea, 1, 1, 0); }
	/* 801C0B30 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0B34 F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0B34u, (c->r[3] + (uint32_t)8));
	/* 801C0B38 4802AFD9 */ c->lr = 0x801C0B3Cu; fn_801EBB10(c);
	/* 801C0B3C C04100DC */ WATCH_LOAD(0x801C0B3Cu, (c->r[1] + (uint32_t)220)); { uint32_t ea = (c->r[1] + (uint32_t)220); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0B40 38610038 */ c->r[3] = c->r[1] + (uint32_t)56;
	/* 801C0B44 C02100EC */ WATCH_LOAD(0x801C0B44u, (c->r[1] + (uint32_t)236)); { uint32_t ea = (c->r[1] + (uint32_t)236); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0B48 3881005C */ c->r[4] = c->r[1] + (uint32_t)92;
	/* 801C0B4C C00100FC */ WATCH_LOAD(0x801C0B4Cu, (c->r[1] + (uint32_t)252)); { uint32_t ea = (c->r[1] + (uint32_t)252); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B50 38A10044 */ c->r[5] = c->r[1] + (uint32_t)68;
	/* 801C0B54 D0410038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0B54u, (c->r[1] + (uint32_t)56));
	/* 801C0B58 D021003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0B58u, (c->r[1] + (uint32_t)60));
	/* 801C0B5C D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B5Cu, (c->r[1] + (uint32_t)64));
	/* 801C0B60 4BEE99A5 */ c->lr = 0x801C0B64u; fn_800AA504(c);
	/* 801C0B64 38610044 */ c->r[3] = c->r[1] + (uint32_t)68;
	/* 801C0B68 4802AFA9 */ c->lr = 0x801C0B6Cu; fn_801EBB10(c);
	/* 801C0B6C E0210044 */ WATCH_LOAD(0x801C0B6Cu, (c->r[1] + (uint32_t)68)); { uint32_t ea = (c->r[1] + (uint32_t)68); slp(c,ea,1,0); }
	/* 801C0B70 C001004C */ WATCH_LOAD(0x801C0B70u, (c->r[1] + (uint32_t)76)); { uint32_t ea = (c->r[1] + (uint32_t)76); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B74 F0380724 */ { uint32_t ea = (c->r[24] + (uint32_t)1828); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0B74u, (c->r[24] + (uint32_t)1828));
	/* 801C0B78 D018072C */ { uint32_t ea = (c->r[24] + (uint32_t)1836); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0B78u, (c->r[24] + (uint32_t)1836));
	/* 801C0B7C 4800002C */ goto L_801C0BA8;
L_801C0B80:
	/* 801C0B80 3B190724 */ c->r[24] = c->r[25] + (uint32_t)1828;
	/* 801C0B84 7F1AC214 */ { uint32_t x = c->r[26], y = c->r[24], r = x + y; c->r[24] = r; }
	/* 801C0B88 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0B8C 4802AF85 */ c->lr = 0x801C0B90u; fn_801EBB10(c);
	/* 801C0B90 E0180000 */ WATCH_LOAD(0x801C0B90u, c->r[24]); { uint32_t ea = c->r[24]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0B94 10000050 */ { double v0 = -c->f[0].d, v1 = -c->ps1[0]; c->f[0].d = v0; c->ps1[0] = v1; }
	/* 801C0B98 F0180000 */ { uint32_t ea = c->r[24]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0B98u, c->r[24]);
	/* 801C0B9C C0180008 */ WATCH_LOAD(0x801C0B9Cu, (c->r[24] + (uint32_t)8)); { uint32_t ea = (c->r[24] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0BA0 FC000050 */ c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
	/* 801C0BA4 D0180008 */ { uint32_t ea = (c->r[24] + (uint32_t)8); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0BA4u, (c->r[24] + (uint32_t)8));
L_801C0BA8:
	/* 801C0BA8 C04100B0 */ WATCH_LOAD(0x801C0BA8u, (c->r[1] + (uint32_t)176)); { uint32_t ea = (c->r[1] + (uint32_t)176); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0BAC 7C7ACA14 */ { uint32_t x = c->r[26], y = c->r[25], r = x + y; c->r[3] = r; }
	/* 801C0BB0 C02100C0 */ WATCH_LOAD(0x801C0BB0u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0BB4 3B2306C4 */ c->r[25] = c->r[3] + (uint32_t)1732;
	/* 801C0BB8 C00100D0 */ WATCH_LOAD(0x801C0BB8u, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0BBC 3B030724 */ c->r[24] = c->r[3] + (uint32_t)1828;
	/* 801C0BC0 D0410068 */ { uint32_t ea = (c->r[1] + (uint32_t)104); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0BC0u, (c->r[1] + (uint32_t)104));
	/* 801C0BC4 3AE306F4 */ c->r[23] = c->r[3] + (uint32_t)1780;
	/* 801C0BC8 578813BA */ c->r[8] = ROTL(c->r[28], 2) & 0x3FFFCu;
	/* 801C0BCC 57A013BA */ c->r[0] = ROTL(c->r[29], 2) & 0x3FFFCu;
	/* 801C0BD0 D021006C */ { uint32_t ea = (c->r[1] + (uint32_t)108); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0BD0u, (c->r[1] + (uint32_t)108));
	/* 801C0BD4 7F43D378 */ c->r[3] = c->r[26];
	/* 801C0BD8 7F24CB78 */ c->r[4] = c->r[25];
	/* 801C0BDC 7F06C378 */ c->r[6] = c->r[24];
	/* 801C0BE0 D0010070 */ { uint32_t ea = (c->r[1] + (uint32_t)112); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0BE0u, (c->r[1] + (uint32_t)112));
	/* 801C0BE4 7EE7BB78 */ c->r[7] = c->r[23];
	/* 801C0BE8 38A10068 */ c->r[5] = c->r[1] + (uint32_t)104;
	/* 801C0BEC 813A00EC */ WATCH_LOAD(0x801C0BECu, (c->r[26] + (uint32_t)236)); c->r[9] = LD32((c->r[26] + (uint32_t)236));
	/* 801C0BF0 815A04E0 */ WATCH_LOAD(0x801C0BF0u, (c->r[26] + (uint32_t)1248)); c->r[10] = LD32((c->r[26] + (uint32_t)1248));
	/* 801C0BF4 39290044 */ c->r[9] = c->r[9] + (uint32_t)68;
	/* 801C0BF8 7C29442E */ WATCH_LOAD(0x801C0BF8u, (c->r[9] + c->r[8])); { uint32_t ea = (c->r[9] + c->r[8]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0BFC C04A00A8 */ WATCH_LOAD(0x801C0BFCu, (c->r[10] + (uint32_t)168)); { uint32_t ea = (c->r[10] + (uint32_t)168); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0C00 7C09042E */ WATCH_LOAD(0x801C0C00u, (c->r[9] + c->r[0])); { uint32_t ea = (c->r[9] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C04 EC2100B2 */ { double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C0C08 EC4000B2 */ { double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C0C0C 4BFFFB49 */ c->lr = 0x801C0C10u; fn_801C0754(c);
	/* 801C0C10 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0C14 4BEE988D */ c->lr = 0x801C0C18u; fn_800AA4A0(c);
	/* 801C0C18 C002AC90 */ WATCH_LOAD(0x801C0C18u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C1C FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0C20 4082000C */ if ((!CRB(2))) { goto L_801C0C2C; }
	/* 801C0C24 C002ACA0 */ WATCH_LOAD(0x801C0C24u, 0x803d9080u); { double v = -0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C28 D01F072C */ { uint32_t ea = (c->r[31] + (uint32_t)1836); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0C28u, (c->r[31] + (uint32_t)1836));
L_801C0C2C:
	/* 801C0C2C E0370000 */ WATCH_LOAD(0x801C0C2Cu, c->r[23]); { uint32_t ea = c->r[23]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0C30 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0C34 E0190000 */ WATCH_LOAD(0x801C0C34u, c->r[25]); { uint32_t ea = c->r[25]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0C38 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0C3C F0030000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0C3Cu, c->r[3]);
	/* 801C0C40 E0378008 */ WATCH_LOAD(0x801C0C40u, (c->r[23] + (uint32_t)8)); { uint32_t ea = (c->r[23] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 801C0C44 E0198008 */ WATCH_LOAD(0x801C0C44u, (c->r[25] + (uint32_t)8)); { uint32_t ea = (c->r[25] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801C0C48 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0C4C F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0C4Cu, (c->r[3] + (uint32_t)8));
	/* 801C0C50 4BEE9851 */ c->lr = 0x801C0C54u; fn_800AA4A0(c);
	/* 801C0C54 C002AC90 */ WATCH_LOAD(0x801C0C54u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C58 FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0C5C 4082000C */ if ((!CRB(2))) { goto L_801C0C68; }
	/* 801C0C60 C002AC9C */ WATCH_LOAD(0x801C0C60u, 0x803d907cu); { double v = 0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C64 D001000C */ { uint32_t ea = (c->r[1] + (uint32_t)12); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0C64u, (c->r[1] + (uint32_t)12));
L_801C0C68:
	/* 801C0C68 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0C6C 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C70 4BEE97ED */ c->lr = 0x801C0C74u; fn_800AA45C(c);
	/* 801C0C74 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0C78 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C7C 38A1002C */ c->r[5] = c->r[1] + (uint32_t)44;
	/* 801C0C80 4BEE9885 */ c->lr = 0x801C0C84u; fn_800AA504(c);
	/* 801C0C84 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C0C88 7C641B78 */ c->r[4] = c->r[3];
	/* 801C0C8C 4BEE97D1 */ c->lr = 0x801C0C90u; fn_800AA45C(c);
	/* 801C0C90 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C0C94 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C98 38A10020 */ c->r[5] = c->r[1] + (uint32_t)32;
	/* 801C0C9C 4BEE9869 */ c->lr = 0x801C0CA0u; fn_800AA504(c);
	/* 801C0CA0 C1010014 */ WATCH_LOAD(0x801C0CA0u, (c->r[1] + (uint32_t)20)); { uint32_t ea = (c->r[1] + (uint32_t)20); double v = lf32d(ea); c->f[8].d = v; c->ps1[8] = v; }
	/* 801C0CA4 386100D4 */ c->r[3] = c->r[1] + (uint32_t)212;
	/* 801C0CA8 C0E10018 */ WATCH_LOAD(0x801C0CA8u, (c->r[1] + (uint32_t)24)); { uint32_t ea = (c->r[1] + (uint32_t)24); double v = lf32d(ea); c->f[7].d = v; c->ps1[7] = v; }
	/* 801C0CAC 7C651B78 */ c->r[5] = c->r[3];
	/* 801C0CB0 C0C1001C */ WATCH_LOAD(0x801C0CB0u, (c->r[1] + (uint32_t)28)); { uint32_t ea = (c->r[1] + (uint32_t)28); double v = lf32d(ea); c->f[6].d = v; c->ps1[6] = v; }
	/* 801C0CB4 38810074 */ c->r[4] = c->r[1] + (uint32_t)116;
	/* 801C0CB8 C0A10020 */ WATCH_LOAD(0x801C0CB8u, (c->r[1] + (uint32_t)32)); { uint32_t ea = (c->r[1] + (uint32_t)32); double v = lf32d(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 801C0CBC C0810024 */ WATCH_LOAD(0x801C0CBCu, (c->r[1] + (uint32_t)36)); { uint32_t ea = (c->r[1] + (uint32_t)36); double v = lf32d(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801C0CC0 C0610028 */ WATCH_LOAD(0x801C0CC0u, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0CC4 C041002C */ WATCH_LOAD(0x801C0CC4u, (c->r[1] + (uint32_t)44)); { uint32_t ea = (c->r[1] + (uint32_t)44); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0CC8 C0210030 */ WATCH_LOAD(0x801C0CC8u, (c->r[1] + (uint32_t)48)); { uint32_t ea = (c->r[1] + (uint32_t)48); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0CCC C0010034 */ WATCH_LOAD(0x801C0CCCu, (c->r[1] + (uint32_t)52)); { uint32_t ea = (c->r[1] + (uint32_t)52); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0CD0 D10100D4 */ { uint32_t ea = (c->r[1] + (uint32_t)212); sf32d(ea, c->f[8].d); } WATCH_STORE(0x801C0CD0u, (c->r[1] + (uint32_t)212));
	/* 801C0CD4 D0E100E4 */ { uint32_t ea = (c->r[1] + (uint32_t)228); sf32d(ea, c->f[7].d); } WATCH_STORE(0x801C0CD4u, (c->r[1] + (uint32_t)228));
	/* 801C0CD8 D0C100F4 */ { uint32_t ea = (c->r[1] + (uint32_t)244); sf32d(ea, c->f[6].d); } WATCH_STORE(0x801C0CD8u, (c->r[1] + (uint32_t)244));
	/* 801C0CDC D0A100D8 */ { uint32_t ea = (c->r[1] + (uint32_t)216); sf32d(ea, c->f[5].d); } WATCH_STORE(0x801C0CDCu, (c->r[1] + (uint32_t)216));
	/* 801C0CE0 D08100E8 */ { uint32_t ea = (c->r[1] + (uint32_t)232); sf32d(ea, c->f[4].d); } WATCH_STORE(0x801C0CE0u, (c->r[1] + (uint32_t)232));
	/* 801C0CE4 D06100F8 */ { uint32_t ea = (c->r[1] + (uint32_t)248); sf32d(ea, c->f[3].d); } WATCH_STORE(0x801C0CE4u, (c->r[1] + (uint32_t)248));
	/* 801C0CE8 D04100DC */ { uint32_t ea = (c->r[1] + (uint32_t)220); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0CE8u, (c->r[1] + (uint32_t)220));
	/* 801C0CEC D02100EC */ { uint32_t ea = (c->r[1] + (uint32_t)236); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0CECu, (c->r[1] + (uint32_t)236));
	/* 801C0CF0 D00100FC */ { uint32_t ea = (c->r[1] + (uint32_t)252); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0CF0u, (c->r[1] + (uint32_t)252));
	/* 801C0CF4 C01F06C4 */ WATCH_LOAD(0x801C0CF4u, (c->r[31] + (uint32_t)1732)); { uint32_t ea = (c->r[31] + (uint32_t)1732); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0CF8 D00100E0 */ { uint32_t ea = (c->r[1] + (uint32_t)224); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0CF8u, (c->r[1] + (uint32_t)224));
	/* 801C0CFC C01F06C8 */ WATCH_LOAD(0x801C0CFCu, (c->r[31] + (uint32_t)1736)); { uint32_t ea = (c->r[31] + (uint32_t)1736); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0D00 D00100F0 */ { uint32_t ea = (c->r[1] + (uint32_t)240); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0D00u, (c->r[1] + (uint32_t)240));
	/* 801C0D04 C01F06CC */ WATCH_LOAD(0x801C0D04u, (c->r[31] + (uint32_t)1740)); { uint32_t ea = (c->r[31] + (uint32_t)1740); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0D08 D0010100 */ { uint32_t ea = (c->r[1] + (uint32_t)256); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0D08u, (c->r[1] + (uint32_t)256));
	/* 801C0D0C 4BEE8A69 */ c->lr = 0x801C0D10u; fn_800A9774(c);
	/* 801C0D10 801A00EC */ WATCH_LOAD(0x801C0D10u, (c->r[26] + (uint32_t)236)); c->r[0] = LD32((c->r[26] + (uint32_t)236));
	/* 801C0D14 386100D4 */ c->r[3] = c->r[1] + (uint32_t)212;
	/* 801C0D18 80BB0084 */ WATCH_LOAD(0x801C0D18u, (c->r[27] + (uint32_t)132)); c->r[5] = LD32((c->r[27] + (uint32_t)132));
	/* 801C0D1C 7C80F214 */ { uint32_t x = c->r[0], y = c->r[30], r = x + y; c->r[4] = r; }
	/* 801C0D20 A004000C */ WATCH_LOAD(0x801C0D20u, (c->r[4] + (uint32_t)12)); c->r[0] = LD16((c->r[4] + (uint32_t)12));
	/* 801C0D24 8085000C */ WATCH_LOAD(0x801C0D24u, (c->r[5] + (uint32_t)12)); c->r[4] = LD32((c->r[5] + (uint32_t)12));
	/* 801C0D28 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0D2C 7C840214 */ { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
	/* 801C0D30 4BEE8A11 */ c->lr = 0x801C0D34u; fn_800A9740(c);
	/* 801C0D34 3C80803B */ c->r[4] = 0x803B0000u;
	/* 801C0D38 386100D4 */ c->r[3] = c->r[1] + (uint32_t)212;
	/* 801C0D3C 38846F54 */ c->r[4] = c->r[4] + (uint32_t)28500;
	/* 801C0D40 4BEE8A01 */ c->lr = 0x801C0D44u; fn_800A9740(c);
	/* 801C0D44 BAE1010C */ { uint32_t ea = (c->r[1] + (uint32_t)268); c->r[23] = sl32(ea + 0); c->r[24] = sl32(ea + 4); c->r[25] = sl32(ea + 8); c->r[26] = sl32(ea + 12); c->r[27] = sl32(ea + 16); c->r[28] = sl32(ea + 20); c->r[29] = sl32(ea + 24); c->r[30] = sl32(ea + 28); c->r[31] = sl32(ea + 32); }
	/* 801C0D48 80010134 */ WATCH_LOAD(0x801C0D48u, (c->r[1] + (uint32_t)308)); c->r[0] = sl32((c->r[1] + (uint32_t)308));
	/* 801C0D4C 7C0803A6 */ c->lr = c->r[0];
	/* 801C0D50 38210130 */ c->r[1] = c->r[1] + (uint32_t)304;
	/* 801C0D54 4E800020 */ RET();
}
static void fn_801C0D58(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x801C0D58u);
	/* 801C0D58 9421FEC0 */ { uint32_t ea = (c->r[1] + (uint32_t)-320); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x801C0D58u, c->r[1]);
	/* 801C0D5C 7C0802A6 */ c->r[0] = c->lr;
	/* 801C0D60 90010144 */ ss32((c->r[1] + (uint32_t)324), c->r[0]); WATCH_STORE(0x801C0D60u, (c->r[1] + (uint32_t)324));
	/* 801C0D64 BF410128 */ { uint32_t ea = (c->r[1] + (uint32_t)296); ss32(ea + 0, c->r[26]); ss32(ea + 4, c->r[27]); ss32(ea + 8, c->r[28]); ss32(ea + 12, c->r[29]); ss32(ea + 16, c->r[30]); ss32(ea + 20, c->r[31]); } WATCH_STORE(0x801C0D64u, (c->r[1] + (uint32_t)296));
	/* 801C0D68 54BF0BFC */ c->r[31] = ROTL(c->r[5], 1) & 0x1FFFEu;
	/* 801C0D6C 7C7C1B78 */ c->r[28] = c->r[3];
	/* 801C0D70 7C9D2378 */ c->r[29] = c->r[4];
	/* 801C0D74 7CDE3378 */ c->r[30] = c->r[6];
	/* 801C0D78 7CFA3B78 */ c->r[26] = c->r[7];
	/* 801C0D7C 800300EC */ WATCH_LOAD(0x801C0D7Cu, (c->r[3] + (uint32_t)236)); c->r[0] = LD32((c->r[3] + (uint32_t)236));
	/* 801C0D80 80640084 */ WATCH_LOAD(0x801C0D80u, (c->r[4] + (uint32_t)132)); c->r[3] = LD32((c->r[4] + (uint32_t)132));
	/* 801C0D84 7C80FA14 */ { uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[4] = r; }
	/* 801C0D88 A004000C */ WATCH_LOAD(0x801C0D88u, (c->r[4] + (uint32_t)12)); c->r[0] = LD16((c->r[4] + (uint32_t)12));
	/* 801C0D8C 388100BC */ c->r[4] = c->r[1] + (uint32_t)188;
	/* 801C0D90 8063000C */ WATCH_LOAD(0x801C0D90u, (c->r[3] + (uint32_t)12)); c->r[3] = LD32((c->r[3] + (uint32_t)12));
	/* 801C0D94 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0D98 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0D9C 4BEE89A5 */ c->lr = 0x801C0DA0u; fn_800A9740(c);
	/* 801C0DA0 807C00EC */ WATCH_LOAD(0x801C0DA0u, (c->r[28] + (uint32_t)236)); c->r[3] = LD32((c->r[28] + (uint32_t)236));
	/* 801C0DA4 57400BFC */ c->r[0] = ROTL(c->r[26], 1) & 0x1FFFEu;
	/* 801C0DA8 80BD0084 */ WATCH_LOAD(0x801C0DA8u, (c->r[29] + (uint32_t)132)); c->r[5] = LD32((c->r[29] + (uint32_t)132));
	/* 801C0DAC 3881008C */ c->r[4] = c->r[1] + (uint32_t)140;
	/* 801C0DB0 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0DB4 A003000C */ WATCH_LOAD(0x801C0DB4u, (c->r[3] + (uint32_t)12)); c->r[0] = LD16((c->r[3] + (uint32_t)12));
	/* 801C0DB8 8065000C */ WATCH_LOAD(0x801C0DB8u, (c->r[5] + (uint32_t)12)); c->r[3] = LD32((c->r[5] + (uint32_t)12));
	/* 801C0DBC 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0DC0 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0DC4 4BEE897D */ c->lr = 0x801C0DC8u; fn_800A9740(c);
	/* 801C0DC8 3861005C */ c->r[3] = c->r[1] + (uint32_t)92;
	/* 801C0DCC 388100BC */ c->r[4] = c->r[1] + (uint32_t)188;
	/* 801C0DD0 4807516D */ c->lr = 0x801C0DD4u; fn_80235F3C(c);
	/* 801C0DD4 57C0043E */ c->r[0] = c->r[30] & 0xFFFFu;
	/* 801C0DD8 C0410098 */ WATCH_LOAD(0x801C0DD8u, (c->r[1] + (uint32_t)152)); { uint32_t ea = (c->r[1] + (uint32_t)152); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0DDC 1F40000C */ c->r[26] = (uint32_t)((int32_t)c->r[0] * 12);
	/* 801C0DE0 C02100A8 */ WATCH_LOAD(0x801C0DE0u, (c->r[1] + (uint32_t)168)); { uint32_t ea = (c->r[1] + (uint32_t)168); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0DE4 C00100B8 */ WATCH_LOAD(0x801C0DE4u, (c->r[1] + (uint32_t)184)); { uint32_t ea = (c->r[1] + (uint32_t)184); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0DE8 D0410050 */ { uint32_t ea = (c->r[1] + (uint32_t)80); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0DE8u, (c->r[1] + (uint32_t)80));
	/* 801C0DEC 7F7CD214 */ { uint32_t x = c->r[28], y = c->r[26], r = x + y; c->r[27] = r; }
	/* 801C0DF0 3BDB0724 */ c->r[30] = c->r[27] + (uint32_t)1828;
	/* 801C0DF4 D0210054 */ { uint32_t ea = (c->r[1] + (uint32_t)84); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0DF4u, (c->r[1] + (uint32_t)84));
	/* 801C0DF8 E03E0000 */ WATCH_LOAD(0x801C0DF8u, c->r[30]); { uint32_t ea = c->r[30]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0DFC 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C0E00 D0010058 */ { uint32_t ea = (c->r[1] + (uint32_t)88); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0E00u, (c->r[1] + (uint32_t)88));
	/* 801C0E04 7FC4F378 */ c->r[4] = c->r[30];
	/* 801C0E08 10200850 */ { double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
	/* 801C0E0C F03E0000 */ { uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0E0Cu, c->r[30]);
	/* 801C0E10 C01B072C */ WATCH_LOAD(0x801C0E10u, (c->r[27] + (uint32_t)1836)); { uint32_t ea = (c->r[27] + (uint32_t)1836); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0E14 FC000050 */ c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
	/* 801C0E18 D01B072C */ { uint32_t ea = (c->r[27] + (uint32_t)1836); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0E18u, (c->r[27] + (uint32_t)1836));
	/* 801C0E1C C01B06FC */ WATCH_LOAD(0x801C0E1Cu, (c->r[27] + (uint32_t)1788)); { uint32_t ea = (c->r[27] + (uint32_t)1788); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0E20 E03B06F4 */ WATCH_LOAD(0x801C0E20u, (c->r[27] + (uint32_t)1780)); { uint32_t ea = (c->r[27] + (uint32_t)1780); psq_load(c, ea, 1, 0, 0); }
	/* 801C0E24 D0010010 */ { uint32_t ea = (c->r[1] + (uint32_t)16); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0E24u, (c->r[1] + (uint32_t)16));
	/* 801C0E28 E01B06C4 */ WATCH_LOAD(0x801C0E28u, (c->r[27] + (uint32_t)1732)); { uint32_t ea = (c->r[27] + (uint32_t)1732); psq_load(c, ea, 0, 0, 0); }
	/* 801C0E2C E0618010 */ WATCH_LOAD(0x801C0E2Cu, (c->r[1] + (uint32_t)16)); { uint32_t ea = (c->r[1] + (uint32_t)16); slp(c,ea,3,1); }
	/* 801C0E30 E05B86CC */ WATCH_LOAD(0x801C0E30u, (c->r[27] + (uint32_t)1740)); { uint32_t ea = (c->r[27] + (uint32_t)1740); psq_load(c, ea, 2, 1, 0); }
	/* 801C0E34 10810028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 801C0E38 E01E0000 */ WATCH_LOAD(0x801C0E38u, c->r[30]); { uint32_t ea = c->r[30]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0E3C 10431028 */ { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 801C0E40 F0210008 */ { uint32_t ea = (c->r[1] + (uint32_t)8); ssp(c,ea,1,0); } WATCH_STORE(0x801C0E40u, (c->r[1] + (uint32_t)8));
	/* 801C0E44 1000202A */ { double v0 = (double)(float)(c->f[0].d + c->f[4].d), v1 = (double)(float)(c->ps1[0] + c->ps1[4]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0E48 F0810008 */ { uint32_t ea = (c->r[1] + (uint32_t)8); ssp(c,ea,4,0); } WATCH_STORE(0x801C0E48u, (c->r[1] + (uint32_t)8));
	/* 801C0E4C F0418010 */ { uint32_t ea = (c->r[1] + (uint32_t)16); ssp(c,ea,2,1); } WATCH_STORE(0x801C0E4Cu, (c->r[1] + (uint32_t)16));
	/* 801C0E50 C0210010 */ WATCH_LOAD(0x801C0E50u, (c->r[1] + (uint32_t)16)); { uint32_t ea = (c->r[1] + (uint32_t)16); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0E54 F01E0000 */ { uint32_t ea = c->r[30]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0E54u, c->r[30]);
	/* 801C0E58 D021004C */ { uint32_t ea = (c->r[1] + (uint32_t)76); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0E58u, (c->r[1] + (uint32_t)76));
	/* 801C0E5C E03E8008 */ WATCH_LOAD(0x801C0E5Cu, (c->r[30] + (uint32_t)8)); { uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 801C0E60 E001804C */ WATCH_LOAD(0x801C0E60u, (c->r[1] + (uint32_t)76)); { uint32_t ea = (c->r[1] + (uint32_t)76); slp(c,ea,0,1); }
	/* 801C0E64 F0810044 */ { uint32_t ea = (c->r[1] + (uint32_t)68); ssp(c,ea,4,0); } WATCH_STORE(0x801C0E64u, (c->r[1] + (uint32_t)68));
	/* 801C0E68 1001002A */ { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0E6C F01E8008 */ { uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0E6Cu, (c->r[30] + (uint32_t)8));
	/* 801C0E70 4BEE95ED */ c->lr = 0x801C0E74u; fn_800AA45C(c);
	/* 801C0E74 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C0E78 4BEE9629 */ c->lr = 0x801C0E7Cu; fn_800AA4A0(c);
	/* 801C0E7C C002AC90 */ WATCH_LOAD(0x801C0E7Cu, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0E80 FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0E84 4082000C */ if ((!CRB(2))) { goto L_801C0E90; }
	/* 801C0E88 C002ACA0 */ WATCH_LOAD(0x801C0E88u, 0x803d9080u); { double v = -0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0E8C D01B072C */ { uint32_t ea = (c->r[27] + (uint32_t)1836); STF32(ea, c->f[0].d); } WATCH_STORE(0x801C0E8Cu, (c->r[27] + (uint32_t)1836));
L_801C0E90:
	/* 801C0E90 E0410050 */ WATCH_LOAD(0x801C0E90u, (c->r[1] + (uint32_t)80)); { uint32_t ea = (c->r[1] + (uint32_t)80); slp(c,ea,2,0); }
	/* 801C0E94 38610014 */ c->r[3] = c->r[1] + (uint32_t)20;
	/* 801C0E98 E01B06F4 */ WATCH_LOAD(0x801C0E98u, (c->r[27] + (uint32_t)1780)); { uint32_t ea = (c->r[27] + (uint32_t)1780); psq_load(c, ea, 0, 0, 0); }
	/* 801C0E9C E0218058 */ WATCH_LOAD(0x801C0E9Cu, (c->r[1] + (uint32_t)88)); { uint32_t ea = (c->r[1] + (uint32_t)88); slp(c,ea,1,1); }
	/* 801C0EA0 10020028 */ { double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0EA4 F0030000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0EA4u, c->r[3]);
	/* 801C0EA8 E01B86FC */ WATCH_LOAD(0x801C0EA8u, (c->r[27] + (uint32_t)1788)); { uint32_t ea = (c->r[27] + (uint32_t)1788); psq_load(c, ea, 0, 1, 0); }
	/* 801C0EAC 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0EB0 F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0EB0u, (c->r[3] + (uint32_t)8));
	/* 801C0EB4 4BEE95ED */ c->lr = 0x801C0EB8u; fn_800AA4A0(c);
	/* 801C0EB8 C002AC90 */ WATCH_LOAD(0x801C0EB8u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0EBC FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0EC0 4082000C */ if ((!CRB(2))) { goto L_801C0ECC; }
	/* 801C0EC4 C002AC9C */ WATCH_LOAD(0x801C0EC4u, 0x803d907cu); { double v = 0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0EC8 D0010018 */ { uint32_t ea = (c->r[1] + (uint32_t)24); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0EC8u, (c->r[1] + (uint32_t)24));
L_801C0ECC:
	/* 801C0ECC 38610014 */ c->r[3] = c->r[1] + (uint32_t)20;
	/* 801C0ED0 38810020 */ c->r[4] = c->r[1] + (uint32_t)32;
	/* 801C0ED4 4BEE9589 */ c->lr = 0x801C0ED8u; fn_800AA45C(c);
	/* 801C0ED8 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C0EDC 38810020 */ c->r[4] = c->r[1] + (uint32_t)32;
	/* 801C0EE0 38A10038 */ c->r[5] = c->r[1] + (uint32_t)56;
	/* 801C0EE4 4BEE9621 */ c->lr = 0x801C0EE8u; fn_800AA504(c);
	/* 801C0EE8 38610038 */ c->r[3] = c->r[1] + (uint32_t)56;
	/* 801C0EEC 7C641B78 */ c->r[4] = c->r[3];
	/* 801C0EF0 4BEE956D */ c->lr = 0x801C0EF4u; fn_800AA45C(c);
	/* 801C0EF4 38610038 */ c->r[3] = c->r[1] + (uint32_t)56;
	/* 801C0EF8 38810020 */ c->r[4] = c->r[1] + (uint32_t)32;
	/* 801C0EFC 38A1002C */ c->r[5] = c->r[1] + (uint32_t)44;
	/* 801C0F00 4BEE9605 */ c->lr = 0x801C0F04u; fn_800AA504(c);
	/* 801C0F04 C1010020 */ WATCH_LOAD(0x801C0F04u, (c->r[1] + (uint32_t)32)); { uint32_t ea = (c->r[1] + (uint32_t)32); double v = lf32d(ea); c->f[8].d = v; c->ps1[8] = v; }
	/* 801C0F08 386100EC */ c->r[3] = c->r[1] + (uint32_t)236;
	/* 801C0F0C C0E10024 */ WATCH_LOAD(0x801C0F0Cu, (c->r[1] + (uint32_t)36)); { uint32_t ea = (c->r[1] + (uint32_t)36); double v = lf32d(ea); c->f[7].d = v; c->ps1[7] = v; }
	/* 801C0F10 7CDCD214 */ { uint32_t x = c->r[28], y = c->r[26], r = x + y; c->r[6] = r; }
	/* 801C0F14 C0C10028 */ WATCH_LOAD(0x801C0F14u, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); double v = lf32d(ea); c->f[6].d = v; c->ps1[6] = v; }
	/* 801C0F18 7C651B78 */ c->r[5] = c->r[3];
	/* 801C0F1C C0A1002C */ WATCH_LOAD(0x801C0F1Cu, (c->r[1] + (uint32_t)44)); { uint32_t ea = (c->r[1] + (uint32_t)44); double v = lf32d(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 801C0F20 3881005C */ c->r[4] = c->r[1] + (uint32_t)92;
	/* 801C0F24 C0810030 */ WATCH_LOAD(0x801C0F24u, (c->r[1] + (uint32_t)48)); { uint32_t ea = (c->r[1] + (uint32_t)48); double v = lf32d(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801C0F28 C0610034 */ WATCH_LOAD(0x801C0F28u, (c->r[1] + (uint32_t)52)); { uint32_t ea = (c->r[1] + (uint32_t)52); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0F2C C0410038 */ WATCH_LOAD(0x801C0F2Cu, (c->r[1] + (uint32_t)56)); { uint32_t ea = (c->r[1] + (uint32_t)56); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0F30 C021003C */ WATCH_LOAD(0x801C0F30u, (c->r[1] + (uint32_t)60)); { uint32_t ea = (c->r[1] + (uint32_t)60); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0F34 C0010040 */ WATCH_LOAD(0x801C0F34u, (c->r[1] + (uint32_t)64)); { uint32_t ea = (c->r[1] + (uint32_t)64); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0F38 D10100EC */ { uint32_t ea = (c->r[1] + (uint32_t)236); sf32d(ea, c->f[8].d); } WATCH_STORE(0x801C0F38u, (c->r[1] + (uint32_t)236));
	/* 801C0F3C D0E100FC */ { uint32_t ea = (c->r[1] + (uint32_t)252); sf32d(ea, c->f[7].d); } WATCH_STORE(0x801C0F3Cu, (c->r[1] + (uint32_t)252));
	/* 801C0F40 D0C1010C */ { uint32_t ea = (c->r[1] + (uint32_t)268); sf32d(ea, c->f[6].d); } WATCH_STORE(0x801C0F40u, (c->r[1] + (uint32_t)268));
	/* 801C0F44 D0A100F0 */ { uint32_t ea = (c->r[1] + (uint32_t)240); sf32d(ea, c->f[5].d); } WATCH_STORE(0x801C0F44u, (c->r[1] + (uint32_t)240));
	/* 801C0F48 D0810100 */ { uint32_t ea = (c->r[1] + (uint32_t)256); sf32d(ea, c->f[4].d); } WATCH_STORE(0x801C0F48u, (c->r[1] + (uint32_t)256));
	/* 801C0F4C D0610110 */ { uint32_t ea = (c->r[1] + (uint32_t)272); sf32d(ea, c->f[3].d); } WATCH_STORE(0x801C0F4Cu, (c->r[1] + (uint32_t)272));
	/* 801C0F50 D04100F4 */ { uint32_t ea = (c->r[1] + (uint32_t)244); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0F50u, (c->r[1] + (uint32_t)244));
	/* 801C0F54 D0210104 */ { uint32_t ea = (c->r[1] + (uint32_t)260); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0F54u, (c->r[1] + (uint32_t)260));
	/* 801C0F58 D0010114 */ { uint32_t ea = (c->r[1] + (uint32_t)276); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0F58u, (c->r[1] + (uint32_t)276));
	/* 801C0F5C C00606F4 */ WATCH_LOAD(0x801C0F5Cu, (c->r[6] + (uint32_t)1780)); { uint32_t ea = (c->r[6] + (uint32_t)1780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0F60 D00100F8 */ { uint32_t ea = (c->r[1] + (uint32_t)248); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0F60u, (c->r[1] + (uint32_t)248));
	/* 801C0F64 C00606F8 */ WATCH_LOAD(0x801C0F64u, (c->r[6] + (uint32_t)1784)); { uint32_t ea = (c->r[6] + (uint32_t)1784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0F68 D0010108 */ { uint32_t ea = (c->r[1] + (uint32_t)264); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0F68u, (c->r[1] + (uint32_t)264));
	/* 801C0F6C C00606FC */ WATCH_LOAD(0x801C0F6Cu, (c->r[6] + (uint32_t)1788)); { uint32_t ea = (c->r[6] + (uint32_t)1788); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0F70 D0010118 */ { uint32_t ea = (c->r[1] + (uint32_t)280); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0F70u, (c->r[1] + (uint32_t)280));
	/* 801C0F74 4BEE8801 */ c->lr = 0x801C0F78u; fn_800A9774(c);
	/* 801C0F78 801C00EC */ WATCH_LOAD(0x801C0F78u, (c->r[28] + (uint32_t)236)); c->r[0] = LD32((c->r[28] + (uint32_t)236));
	/* 801C0F7C 386100EC */ c->r[3] = c->r[1] + (uint32_t)236;
	/* 801C0F80 80BD0084 */ WATCH_LOAD(0x801C0F80u, (c->r[29] + (uint32_t)132)); c->r[5] = LD32((c->r[29] + (uint32_t)132));
	/* 801C0F84 7C80FA14 */ { uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[4] = r; }
	/* 801C0F88 A004000C */ WATCH_LOAD(0x801C0F88u, (c->r[4] + (uint32_t)12)); c->r[0] = LD16((c->r[4] + (uint32_t)12));
	/* 801C0F8C 8085000C */ WATCH_LOAD(0x801C0F8Cu, (c->r[5] + (uint32_t)12)); c->r[4] = LD32((c->r[5] + (uint32_t)12));
	/* 801C0F90 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0F94 7C840214 */ { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
	/* 801C0F98 4BEE87A9 */ c->lr = 0x801C0F9Cu; fn_800A9740(c);
	/* 801C0F9C 3C80803B */ c->r[4] = 0x803B0000u;
	/* 801C0FA0 386100EC */ c->r[3] = c->r[1] + (uint32_t)236;
	/* 801C0FA4 38846F54 */ c->r[4] = c->r[4] + (uint32_t)28500;
	/* 801C0FA8 4BEE8799 */ c->lr = 0x801C0FACu; fn_800A9740(c);
	/* 801C0FAC BB410128 */ { uint32_t ea = (c->r[1] + (uint32_t)296); c->r[26] = sl32(ea + 0); c->r[27] = sl32(ea + 4); c->r[28] = sl32(ea + 8); c->r[29] = sl32(ea + 12); c->r[30] = sl32(ea + 16); c->r[31] = sl32(ea + 20); }
	/* 801C0FB0 80010144 */ WATCH_LOAD(0x801C0FB0u, (c->r[1] + (uint32_t)324)); c->r[0] = sl32((c->r[1] + (uint32_t)324));
	/* 801C0FB4 7C0803A6 */ c->lr = c->r[0];
	/* 801C0FB8 38210140 */ c->r[1] = c->r[1] + (uint32_t)320;
	/* 801C0FBC 4E800020 */ RET();
}
static void fn_801EBB10(CPU* c) {
	ENTER(0x801EBB10u);
	/* 801EBB10 E0A30000 */ WATCH_LOAD(0x801EBB10u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
	/* 801EBB14 3C80803D */ c->r[4] = 0x803D0000u;
	/* 801EBB18 C0830008 */ WATCH_LOAD(0x801EBB18u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801EBB1C 38000000 */ c->r[0] = 0x0u;
	/* 801EBB20 10A50172 */ { double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB24 C022B980 */ WATCH_LOAD(0x801EBB24u, 0x803d9d60u); { double v = 0x1.0000000000000p+5f; c->f[1].d = v; c->ps1[1] = v; }
	/* 801EBB28 C0043844 */ WATCH_LOAD(0x801EBB28u, (c->r[4] + (uint32_t)14404)); { uint32_t ea = (c->r[4] + (uint32_t)14404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB2C 1044293A */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 801EBB30 EC010032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB34 10422954 */ { double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 801EBB38 FC020040 */ c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
	/* 801EBB3C 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB40 41820078 */ if ((CRB(2))) { goto L_801EBBB8; }
	/* 801EBB44 E0230000 */ WATCH_LOAD(0x801EBB44u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
	/* 801EBB48 10210072 */ { double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801EBB4C 10A4093A */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB50 10A50854 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB54 FC050040 */ c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
	/* 801EBB58 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB5C 41820058 */ if ((CRB(2))) { goto L_801EBBB4; }
	/* 801EBB60 C002B984 */ WATCH_LOAD(0x801EBB60u, 0x803d9d64u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB64 FC050040 */ c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
	/* 801EBB68 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB6C 4082000C */ if ((!CRB(2))) { goto L_801EBB78; }
	/* 801EBB70 FC602890 */ c->f[3].u = c->f[5].u;
	/* 801EBB74 48000028 */ goto L_801EBB9C;
L_801EBB78:
	/* 801EBB78 FC802834 */ { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;   }
	/* 801EBB7C C042B988 */ WATCH_LOAD(0x801EBB7Cu, 0x803d9d68u); { double v = 0x1.0000000000000p-1f; c->f[2].d = v; c->ps1[2] = v; }
	/* 801EBB80 C002B98C */ WATCH_LOAD(0x801EBB80u, 0x803d9d6cu); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB84 FC802018 */ { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
	/* 801EBB88 EC240132 */ { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801EBB8C EC420132 */ { double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801EBB90 EC05007C */ { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB94 EC020032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB98 FC600090 */ c->f[3].u = c->f[0].u;
L_801EBB9C:
	/* 801EBB9C E0230000 */ WATCH_LOAD(0x801EBB9Cu, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
	/* 801EBBA0 E0038008 */ WATCH_LOAD(0x801EBBA0u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801EBBA4 102100D8 */ { double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801EBBA8 100000D8 */ { double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801EBBAC F0230000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801EBBACu, c->r[3]);
	/* 801EBBB0 F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801EBBB0u, (c->r[3] + (uint32_t)8));
L_801EBBB4:
	/* 801EBBB4 38000001 */ c->r[0] = 0x1u;
L_801EBBB8:
	/* 801EBBB8 7C030378 */ c->r[3] = c->r[0];
	/* 801EBBBC 4E800020 */ RET();
}
static void fn_80235F3C(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x80235F3Cu);
	/* 80235F3C 9421FFF0 */ { uint32_t ea = (c->r[1] + (uint32_t)-16); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x80235F3Cu, c->r[1]);
	/* 80235F40 7C0802A6 */ c->r[0] = c->lr;
	/* 80235F44 C002C028 */ WATCH_LOAD(0x80235F44u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235F48 90010014 */ ss32((c->r[1] + (uint32_t)20), c->r[0]); WATCH_STORE(0x80235F48u, (c->r[1] + (uint32_t)20));
	/* 80235F4C E0C40000 */ WATCH_LOAD(0x80235F4Cu, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
	/* 80235F50 E0A40008 */ WATCH_LOAD(0x80235F50u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
	/* 80235F54 E0840010 */ WATCH_LOAD(0x80235F54u, (c->r[4] + (uint32_t)16)); { uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 4, 0, 0); }
	/* 80235F58 E0640018 */ WATCH_LOAD(0x80235F58u, (c->r[4] + (uint32_t)24)); { uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
	/* 80235F5C E0440020 */ WATCH_LOAD(0x80235F5Cu, (c->r[4] + (uint32_t)32)); { uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
	/* 80235F60 E0240028 */ WATCH_LOAD(0x80235F60u, (c->r[4] + (uint32_t)40)); { uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
	/* 80235F64 F0C30000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 6, 0, 0); } WATCH_STORE(0x80235F64u, c->r[3]);
	/* 80235F68 F0A30008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x80235F68u, (c->r[3] + (uint32_t)8));
	/* 80235F6C F0830010 */ { uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x80235F6Cu, (c->r[3] + (uint32_t)16));
	/* 80235F70 F0630018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } WATCH_STORE(0x80235F70u, (c->r[3] + (uint32_t)24));
	/* 80235F74 F0430020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x80235F74u, (c->r[3] + (uint32_t)32));
	/* 80235F78 F0230028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x80235F78u, (c->r[3] + (uint32_t)40));
	/* 80235F7C C0230010 */ WATCH_LOAD(0x80235F7Cu, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 80235F80 C0630000 */ WATCH_LOAD(0x80235F80u, c->r[3]); { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 80235F84 EC210072 */ { double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F88 C0430020 */ WATCH_LOAD(0x80235F88u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 80235F8C EC2308FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F90 EC2208BA */ { double v = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F94 FC010040 */ c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
	/* 80235F98 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 80235F9C 40820008 */ if ((!CRB(2))) { goto L_80235FA4; }
	/* 80235FA0 48000028 */ goto L_80235FC8;
L_80235FA4:
	/* 80235FA4 FC800834 */ { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;   }
	/* 80235FA8 C062C02C */ WATCH_LOAD(0x80235FA8u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[3].d = v; c->ps1[3] = v; }
	/* 80235FAC C002C030 */ WATCH_LOAD(0x80235FACu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FB0 FC802018 */ { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
	/* 80235FB4 EC440132 */ { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FB8 EC630132 */ { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80235FBC EC0100BC */ { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80235FC0 EC030032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80235FC4 EC210032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
L_80235FC8:
	/* 80235FC8 C0030014 */ WATCH_LOAD(0x80235FC8u, (c->r[3] + (uint32_t)20)); { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FCC C0830004 */ WATCH_LOAD(0x80235FCCu, (c->r[3] + (uint32_t)4)); { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 80235FD0 EC400032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FD4 C0630024 */ WATCH_LOAD(0x80235FD4u, (c->r[3] + (uint32_t)36)); { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 80235FD8 C002C028 */ WATCH_LOAD(0x80235FD8u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FDC EC44113A */ { double v = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FE0 EC4310FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FE4 FC020040 */ c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
	/* 80235FE8 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 80235FEC 40820008 */ if ((!CRB(2))) { goto L_80235FF4; }
	/* 80235FF0 48000028 */ goto L_80236018;
L_80235FF4:
	/* 80235FF4 FCA01034 */ { double v = 1.0 / sqrt(c->f[2].d); c->f[5].d = v;   }
	/* 80235FF8 C082C02C */ WATCH_LOAD(0x80235FF8u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[4].d = v; c->ps1[4] = v; }
	/* 80235FFC C002C030 */ WATCH_LOAD(0x80235FFCu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80236000 FCA02818 */ { double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v;   }
	/* 80236004 EC650172 */ { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236008 EC840172 */ { double v = (double)(float)(c->f[4].d * c->f[5].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 8023600C EC0200FC */ { double v = (double)(float)(-fma(c->f[2].d, c->f[3].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236010 EC040032 */ { double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236014 EC420032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
L_80236018:
	/* 80236018 C0030018 */ WATCH_LOAD(0x80236018u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 8023601C C0A30008 */ WATCH_LOAD(0x8023601Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 80236020 EC600032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236024 C0830028 */ WATCH_LOAD(0x80236024u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 80236028 C002C028 */ WATCH_LOAD(0x80236028u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 8023602C EC65197A */ { double v = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236030 EC64193A */ { double v = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236034 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 80236038 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 8023603C 40820008 */ if ((!CRB(2))) { goto L_80236044; }
	/* 80236040 48000028 */ goto L_80236068;
L_80236044:
	/* 80236044 FCC01834 */ { double v = 1.0 / sqrt(c->f[3].d); c->f[6].d = v;   }
	/* 80236048 C0A2C02C */ WATCH_LOAD(0x80236048u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[5].d = v; c->ps1[5] = v; }
	/* 8023604C C002C030 */ WATCH_LOAD(0x8023604Cu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80236050 FCC03018 */ { double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v;   }
	/* 80236054 EC8601B2 */ { double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 80236058 ECA501B2 */ { double v = (double)(float)(c->f[5].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;   }
	/* 8023605C EC03013C */ { double v = (double)(float)(-fma(c->f[3].d, c->f[4].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236060 EC050032 */ { double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236064 EC630032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;   }
L_80236068:
	/* 80236068 4BE73BE1 */ c->lr = 0x8023606Cu; fn_800A9C48(c);
	/* 8023606C 80010014 */ WATCH_LOAD(0x8023606Cu, (c->r[1] + (uint32_t)20)); c->r[0] = sl32((c->r[1] + (uint32_t)20));
	/* 80236070 7C0803A6 */ c->lr = c->r[0];
	/* 80236074 38210010 */ c->r[1] = c->r[1] + (uint32_t)16;
	/* 80236078 4E800020 */ RET();
}

static void ddS(CPU*c,unsigned f,unsigned a,unsigned b,unsigned d){
 c->r[3]=a;c->r[4]=b;c->r[5]=d;
 if(f==0)fn_80235F3C(c);else if(f==1)fn_800A9890(c);else fn_800A9774(c);
}
unsigned ddLimbEnd(void){
 /* Caller selections/joint tables remain separate: two real input matrices.
  * Match actual callback operation order, including singular in-place inverse
  * retaining the diagonal scale left unchanged by original PSMTXInverse. */
 bad=0;CPU c;ddClearCPU(&c);c.r[1]=0x80807e00u;c.r[2]=0x803de3e0u;c.r[13]=0x803db240u;
 unsigned target=0x80805000u,old=0x80805040u,scale=0x80805080u,result=0x808050c0u;
 ddS(&c,0,scale,target,0);ddS(&c,1,scale,scale,0);ddS(&c,2,target,scale,result);ddS(&c,0,scale,old,0);ddS(&c,2,result,scale,result);return bad;
}
unsigned ddLimbRun(unsigned chain,unsigned mid){
 if(chain>3||mid>1)return 1;
 CPU c;ddClearCPU(&c);bad=0;c.r[1]=0x80807e00u;c.r[2]=0x803de3e0u;c.r[13]=0x803db240u;c.r[3]=0x80801000u;c.r[4]=0x80802000u;
 unsigned primary=2+4*chain,target=5+4*chain;
 c.r[5]=mid?primary+1:primary;c.r[6]=mid?chain:target;c.r[7]=mid?target:chain;
 if(mid)fn_801C0D58(&c);else{c.r[8]=chain<2?2:0;c.r[9]=c.r[8]+1;fn_801C0A28(&c);}return bad;
}
/* Separately owned per-seat/per-limb state. Never keeps original joint results
 * or frame-indexed coordinates. The host supplies J3D's current and authored
 * target matrices, bone lengths from the actual model, and solver controls.
 * Gating, role and asset binding remain separately validated responsibilities.
 * The internal core is serial (original J3D traversal is serial). Owner should
 * use a separate solver workspace if ever parallelizing body updates. */
typedef struct{float root[3],intermediate[3],bend[3];unsigned valid;}DDLimbChain;
typedef struct{float input[12],target[12],lengths[4],hipScale;unsigned hipFlags;}DDLimbInput;
static void lbStore(unsigned off,uint32_t n){n=__builtin_bswap32(n);memcpy(neckRam+off,&n,4);}
static uint32_t lbLoad(unsigned off){uint32_t n;memcpy(&n,neckRam+off,4);return __builtin_bswap32(n);}
static void lbFloats(unsigned off,const float*q,unsigned count){for(unsigned i=0;i<count;i++){uint32_t t;memcpy(&t,q+i,4);lbStore(off+4*i,t);}}
static void lbRead(unsigned off,float*q,unsigned n){for(unsigned i=0;i<n;i++){uint32_t t=lbLoad(off+4*i);memcpy(q+i,&t,4);}}

DDI float ddRead111(uint32_t a){if(dspan(a,4))return lf32d(a);return LDF32(a);}
DDI void ddWrite111(uint32_t a,float x){if(dspan(a,4))sf32d(a,x);else STF32(a,x);}
#pragma GCC push_options
#pragma GCC optimize("O3")
DDI void ddInline_800A9740(CPU*);

DDI void ddInline_800A9890(CPU*);
DDI void ddInline_800A9C48(CPU*);
DDI void ddInline_800AA04C(CPU*);
DDI void ddInline_800AA45C(CPU*);
DDI void ddInline_800AA4A0(CPU*);
DDI void ddInline_800AA504(CPU*);
DDI void ddInline_801C0754(CPU*);
DDI void ddInline_801C0A28(CPU*);

DDI void ddInline_801EBB10(CPU*);
DDI void ddInline_80235F3C(CPU*);
DDI void ddInline_800A9740(CPU* c) {
if(dspan(c->r[3],48)&&dspan(c->r[4],48)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5];

	ENTER(0x800A9740u);
	/* 800A9740 E0030000 */ WATCH_LOAD(0x800A9740u, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800A9744 F0040000 */ { uint32_t ea = c->r[4]; sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9744u, c->r[4]);
	/* 800A9748 E0230008 */ WATCH_LOAD(0x800A9748u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd1_0=lf32d(ea);pd1_1=lf32d(ea+4); }
	/* 800A974C F0240008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); sf32d(ea,(float)pd1_0);sf32d(ea+4,(float)pd1_1); } WATCH_STORE(0x800A974Cu, (c->r[4] + (uint32_t)8));
	/* 800A9750 E0430010 */ WATCH_LOAD(0x800A9750u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800A9754 F0440010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); sf32d(ea,(float)pd2_0);sf32d(ea+4,(float)pd2_1); } WATCH_STORE(0x800A9754u, (c->r[4] + (uint32_t)16));
	/* 800A9758 E0630018 */ WATCH_LOAD(0x800A9758u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800A975C F0640018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); sf32d(ea,(float)pd3_0);sf32d(ea+4,(float)pd3_1); } WATCH_STORE(0x800A975Cu, (c->r[4] + (uint32_t)24));
	/* 800A9760 E0830020 */ WATCH_LOAD(0x800A9760u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); pd4_0=lf32d(ea);pd4_1=lf32d(ea+4); }
	/* 800A9764 F0840020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); sf32d(ea,(float)pd4_0);sf32d(ea+4,(float)pd4_1); } WATCH_STORE(0x800A9764u, (c->r[4] + (uint32_t)32));
	/* 800A9768 E0A30028 */ WATCH_LOAD(0x800A9768u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); pd5_0=lf32d(ea);pd5_1=lf32d(ea+4); }
	/* 800A976C F0A40028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); sf32d(ea,(float)pd5_0);sf32d(ea+4,(float)pd5_1); } WATCH_STORE(0x800A976Cu, (c->r[4] + (uint32_t)40));
	/* 800A9770 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;return;}
}

	ENTER(0x800A9740u);
	/* 800A9740 E0030000 */ WATCH_LOAD(0x800A9740u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800A9744 F0040000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9744u, c->r[4]);
	/* 800A9748 E0230008 */ WATCH_LOAD(0x800A9748u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
	/* 800A974C F0240008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x800A974Cu, (c->r[4] + (uint32_t)8));
	/* 800A9750 E0430010 */ WATCH_LOAD(0x800A9750u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
	/* 800A9754 F0440010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x800A9754u, (c->r[4] + (uint32_t)16));
	/* 800A9758 E0630018 */ WATCH_LOAD(0x800A9758u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
	/* 800A975C F0640018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } WATCH_STORE(0x800A975Cu, (c->r[4] + (uint32_t)24));
	/* 800A9760 E0830020 */ WATCH_LOAD(0x800A9760u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
	/* 800A9764 F0840020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9764u, (c->r[4] + (uint32_t)32));
	/* 800A9768 E0A30028 */ WATCH_LOAD(0x800A9768u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
	/* 800A976C F0A40028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A976Cu, (c->r[4] + (uint32_t)40));
	/* 800A9770 4E800020 */ RET();
}

// Both inputs occupy fixed, non-overlapping 3x4 spans in solver storage.
// Keep every paired-single rounding, including column 2's +0 * translation.
// The fourth column of the implicit row is +1. No guest stack or GPR saves.
static inline __attribute__((always_inline)) void composeJoint133(unsigned left,unsigned right,unsigned dst){
    float b[12];
    #pragma GCC unroll 12
    for(unsigned i=0;i<12;i++)b[i]=lf32d(right+4*i);
    #pragma GCC unroll 3
    for(unsigned row=0;row<3;++row){
        unsigned r=left+16*row;
        double a=lf32d(r),y=lf32d(r+4),z=lf32d(r+8),t=lf32d(r+12);
        #pragma GCC unroll 4
        for(unsigned j=0;j<4;++j){
            float v=(float)(b[j]*a);
            v=(float)ddfma(b[4+j],y,v);
            v=(float)ddfma(b[8+j],z,v);
            if(j>=2)v=(float)ddfma(j==3?1.:0.,t,v);
            sf32d(dst+16*row+4*j,v);
        }
    }
}
DDI void ddInline_800A9890(CPU* c) {
	ENTER(0x800A9890u);
	/* 800A9890 E0038000 */ WATCH_LOAD(0x800A9890u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 1, 0); }
	/* 800A9894 E0230004 */ WATCH_LOAD(0x800A9894u, (c->r[3] + (uint32_t)4)); { uint32_t ea = (c->r[3] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
	/* 800A9898 E0438010 */ WATCH_LOAD(0x800A9898u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
	/* 800A989C 10C104A0 */ { double v0 = c->ps1[1], v1 = c->f[0].d; c->f[6].d = v0; c->ps1[6] = v1; }
	/* 800A98A0 E0630014 */ WATCH_LOAD(0x800A98A0u, (c->r[3] + (uint32_t)20)); { uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
	/* 800A98A4 E0838020 */ WATCH_LOAD(0x800A98A4u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 1, 0); }
	/* 800A98A8 10E314A0 */ { double v0 = c->ps1[3], v1 = c->f[2].d; c->f[7].d = v0; c->ps1[7] = v1; }
	/* 800A98AC E0A30024 */ WATCH_LOAD(0x800A98ACu, (c->r[3] + (uint32_t)36)); { uint32_t ea = (c->r[3] + (uint32_t)36); psq_load(c, ea, 5, 0, 0); }
	/* 800A98B0 116301B2 */ { double v0 = (double)(float)(c->f[3].d * c->f[6].d), v1 = (double)(float)(c->ps1[3] * c->ps1[6]); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A98B4 11A501F2 */ { double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->ps1[7]); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A98B8 110524A0 */ { double v0 = c->ps1[5], v1 = c->f[4].d; c->f[8].d = v0; c->ps1[8] = v1; }
	/* 800A98BC 116159F8 */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[7].d, -c->f[11].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[7], -c->ps1[11])); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A98C0 11810232 */ { double v0 = (double)(float)(c->f[1].d * c->f[8].d), v1 = (double)(float)(c->ps1[1] * c->ps1[8]); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A98C4 11A36A38 */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[8].d, -c->f[13].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[8], -c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A98C8 11430132 */ { double v0 = (double)(float)(c->f[3].d * c->f[4].d), v1 = (double)(float)(c->ps1[3] * c->ps1[4]); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A98CC 118561B8 */ { double v0 = (double)(float)(fma(c->f[5].d, c->f[6].d, -c->f[12].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[6], -c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A98D0 11200172 */ { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->ps1[5]); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A98D4 110100B2 */ { double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A98D8 10C63028 */ { double v0 = (double)(float)(c->f[6].d - c->f[6].d), v1 = (double)(float)(c->ps1[6] - c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A98DC 11425178 */ { double v0 = (double)(float)(fma(c->f[2].d, c->f[5].d, -c->f[10].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[5], -c->ps1[10])); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A98E0 10E00372 */ { double v0 = (double)(float)(c->f[0].d * c->f[13].d), v1 = (double)(float)(c->ps1[0] * c->ps1[13]); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98E4 11214938 */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[4].d, -c->f[9].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[4], -c->ps1[9])); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A98E8 10E23B3A */ { double v0 = (double)(float)(fma(c->f[2].d, c->f[12].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[12], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98EC 110040F8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[8].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[8])); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A98F0 10E43AFA */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[11].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[11], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A98F4 10073040 */ c->cr[0] = FCMP(c->f[7].d, c->f[6].d);
	/* 800A98F8 4082000C */ if ((!CRB(2))) { goto L_800A9904; }
	/* 800A98FC 38600000 */ c->r[3] = 0x0u;
	/* 800A9900 4E800020 */ RET();
L_800A9904:
	/* 800A9904 EC003830 */ { double v = (double)(float)(1.0 / c->f[7].d); if(!__builtin_isfinite(v))bad=1; c->f[0].d = v; c->ps1[0] = v;   }
	/* 800A9908 10C0002A */ { double v0 = (double)(float)(c->f[0].d + c->f[0].d), v1 = (double)(float)(c->ps1[0] + c->ps1[0]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A990C 10A00032 */ { double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800A9910 1007317C */ { double v0 = (double)(float)(-fma(c->f[7].d, c->f[5].d, -c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[7], c->ps1[5], -c->ps1[6])); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800A9914 C023000C */ WATCH_LOAD(0x800A9914u, (c->r[3] + (uint32_t)12)); { uint32_t ea = (c->r[3] + (uint32_t)12); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 800A9918 11AD0018 */ { double v0 = (double)(float)(c->f[13].d * c->f[0].d), v1 = (double)(float)(c->ps1[13] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;   }
	/* 800A991C C043001C */ WATCH_LOAD(0x800A991Cu, (c->r[3] + (uint32_t)28)); { uint32_t ea = (c->r[3] + (uint32_t)28); double v = ddRead111(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 800A9920 118C0018 */ { double v0 = (double)(float)(c->f[12].d * c->f[0].d), v1 = (double)(float)(c->ps1[12] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800A9924 C063002C */ WATCH_LOAD(0x800A9924u, (c->r[3] + (uint32_t)44)); { uint32_t ea = (c->r[3] + (uint32_t)44); double v = ddRead111(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 800A9928 116B0018 */ { double v0 = (double)(float)(c->f[11].d * c->f[0].d), v1 = (double)(float)(c->ps1[11] * c->f[0].d); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800A992C 10AD6420 */ { double v0 = c->f[13].d, v1 = c->f[12].d; c->f[5].d = v0; c->ps1[5] = v1; }
	/* 800A9930 114A0018 */ { double v0 = (double)(float)(c->f[10].d * c->f[0].d), v1 = (double)(float)(c->ps1[10] * c->f[0].d); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800A9934 108D64E0 */ { double v0 = c->ps1[13], v1 = c->ps1[12]; c->f[4].d = v0; c->ps1[4] = v1; }
	/* 800A9938 11290018 */ { double v0 = (double)(float)(c->f[9].d * c->f[0].d), v1 = (double)(float)(c->ps1[9] * c->f[0].d); c->f[9].d = v0; c->ps1[9] = v1;   }
	/* 800A993C F0A40000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A993Cu, c->r[4]);
	/* 800A9940 10CD0072 */ { double v0 = (double)(float)(c->f[13].d * c->f[1].d), v1 = (double)(float)(c->ps1[13] * c->ps1[1]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9944 F0840010 */ { uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9944u, (c->r[4] + (uint32_t)16));
	/* 800A9948 11080018 */ { double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->f[0].d); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800A994C 10CC30BA */ { double v0 = (double)(float)(fma(c->f[12].d, c->f[2].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[12], c->ps1[2], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9950 F1448020 */ { uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 10, 1, 0); } WATCH_STORE(0x800A9950u, (c->r[4] + (uint32_t)32));
	/* 800A9954 10CB30FE */ { double v0 = (double)(float)(-fma(c->f[11].d, c->f[3].d, c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[11], c->ps1[3], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800A9958 F1248024 */ { uint32_t ea = (c->r[4] + (uint32_t)36); psq_store(c, ea, 9, 1, 0); } WATCH_STORE(0x800A9958u, (c->r[4] + (uint32_t)36));
	/* 800A995C 10EA0072 */ { double v0 = (double)(float)(c->f[10].d * c->f[1].d), v1 = (double)(float)(c->ps1[10] * c->ps1[1]); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A9960 10AB3420 */ { double v0 = c->f[11].d, v1 = c->f[6].d; c->f[5].d = v0; c->ps1[5] = v1; }
	/* 800A9964 F1048028 */ { uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 8, 1, 0); } WATCH_STORE(0x800A9964u, (c->r[4] + (uint32_t)40));
	/* 800A9968 108B34E0 */ { double v0 = c->ps1[11], v1 = c->ps1[6]; c->f[4].d = v0; c->ps1[4] = v1; }
	/* 800A996C F0A40008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x800A996Cu, (c->r[4] + (uint32_t)8));
	/* 800A9970 10E938BA */ { double v0 = (double)(float)(fma(c->f[9].d, c->f[2].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[2], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A9974 F0840018 */ { uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x800A9974u, (c->r[4] + (uint32_t)24));
	/* 800A9978 10E838FE */ { double v0 = (double)(float)(-fma(c->f[8].d, c->f[3].d, c->f[7].d)), v1 = (double)(float)(-fma(c->ps1[8], c->ps1[3], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800A997C 38600001 */ c->r[3] = 0x1u;
	/* 800A9980 F0E4802C */ { uint32_t ea = (c->r[4] + (uint32_t)44); psq_store(c, ea, 7, 1, 0); } WATCH_STORE(0x800A9980u, (c->r[4] + (uint32_t)44));
	/* 800A9984 4E800020 */ RET();
}
DDI void ddInline_800A9C48(CPU* c) {
if(dspan(c->r[3],48)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd2_0=c->f[2].d,pd3_0=c->f[3].d;

	ENTER(0x800A9C48u);
	/* 800A9C48 C0028BC4 */ WATCH_LOAD(0x800A9C48u, 0x803d6fa4u); { double v = 0x0.0p+0f; pd0_0 = v; pd0_1 = v; }
	/* 800A9C4C D0230000 */ { uint32_t ea = c->r[3]; sf32d(ea, pd1_0); } WATCH_STORE(0x800A9C4Cu, c->r[3]);
	/* 800A9C50 F0030004 */ { uint32_t ea = (c->r[3] + (uint32_t)4); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C50u, (c->r[3] + (uint32_t)4));
	/* 800A9C54 F003000C */ { uint32_t ea = (c->r[3] + (uint32_t)12); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C54u, (c->r[3] + (uint32_t)12));
	/* 800A9C58 D0430014 */ { uint32_t ea = (c->r[3] + (uint32_t)20); sf32d(ea, pd2_0); } WATCH_STORE(0x800A9C58u, (c->r[3] + (uint32_t)20));
	/* 800A9C5C F0030018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C5Cu, (c->r[3] + (uint32_t)24));
	/* 800A9C60 F0030020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } WATCH_STORE(0x800A9C60u, (c->r[3] + (uint32_t)32));
	/* 800A9C64 D0630028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); sf32d(ea, pd3_0); } WATCH_STORE(0x800A9C64u, (c->r[3] + (uint32_t)40));
	/* 800A9C68 D003002C */ { uint32_t ea = (c->r[3] + (uint32_t)44); sf32d(ea, pd0_0); } WATCH_STORE(0x800A9C68u, (c->r[3] + (uint32_t)44));
	/* 800A9C6C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->f[2].d=pd2_0;c->f[3].d=pd3_0;return;}
}

	ENTER(0x800A9C48u);
	/* 800A9C48 C0028BC4 */ WATCH_LOAD(0x800A9C48u, 0x803d6fa4u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 800A9C4C D0230000 */ { uint32_t ea = c->r[3]; ddWrite111(ea, c->f[1].d); } WATCH_STORE(0x800A9C4Cu, c->r[3]);
	/* 800A9C50 F0030004 */ { uint32_t ea = (c->r[3] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C50u, (c->r[3] + (uint32_t)4));
	/* 800A9C54 F003000C */ { uint32_t ea = (c->r[3] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C54u, (c->r[3] + (uint32_t)12));
	/* 800A9C58 D0430014 */ { uint32_t ea = (c->r[3] + (uint32_t)20); ddWrite111(ea, c->f[2].d); } WATCH_STORE(0x800A9C58u, (c->r[3] + (uint32_t)20));
	/* 800A9C5C F0030018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C5Cu, (c->r[3] + (uint32_t)24));
	/* 800A9C60 F0030020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x800A9C60u, (c->r[3] + (uint32_t)32));
	/* 800A9C64 D0630028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); ddWrite111(ea, c->f[3].d); } WATCH_STORE(0x800A9C64u, (c->r[3] + (uint32_t)40));
	/* 800A9C68 D003002C */ { uint32_t ea = (c->r[3] + (uint32_t)44); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x800A9C68u, (c->r[3] + (uint32_t)44));
	/* 800A9C6C 4E800020 */ RET();
}
DDI void ddInline_800AA04C(CPU* c) {
if(dspan(c->r[3],48)&&dspan(c->r[4],12)&&dspan(c->r[5],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6],pd8_0=c->f[8].d,pd8_1=c->ps1[8],pd9_0=c->f[9].d,pd9_1=c->ps1[9],pd10_0=c->f[10].d,pd10_1=c->ps1[10],pd11_0=c->f[11].d,pd11_1=c->ps1[11],pd12_0=c->f[12].d,pd12_1=c->ps1[12];

	ENTER(0x800AA04Cu);
	/* 800AA04C E0040000 */ WATCH_LOAD(0x800AA04Cu, c->r[4]); { uint32_t ea = c->r[4]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA050 E0430000 */ WATCH_LOAD(0x800AA050u, c->r[3]); { uint32_t ea = c->r[3]; pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA054 E0248008 */ WATCH_LOAD(0x800AA054u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); pd1_0=lf32d(ea);pd1_1=1.; }
	/* 800AA058 10820032 */ { double v0 = (double)(float)(pd2_0 * pd0_0), v1 = (double)(float)(pd2_1 * pd0_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA05C E0630008 */ WATCH_LOAD(0x800AA05Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800AA060 10A3207A */ { double v0 = (double)(float)(fma(pd3_0, pd1_0, pd4_0)), v1 = (double)(float)(fma(pd3_1, pd1_1, pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA064 E1030010 */ WATCH_LOAD(0x800AA064u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); pd8_0=lf32d(ea);pd8_1=lf32d(ea+4); }
	/* 800AA068 10C52994 */ { double v0 = (double)(float)(pd5_0 + pd5_1), v1 = (double)(float)(pd6_1); pd6_0 = v0; pd6_1 = v1;   }
	/* 800AA06C E1230018 */ WATCH_LOAD(0x800AA06Cu, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); pd9_0=lf32d(ea);pd9_1=lf32d(ea+4); }
	/* 800AA070 11480032 */ { double v0 = (double)(float)(pd8_0 * pd0_0), v1 = (double)(float)(pd8_1 * pd0_1); pd10_0 = v0; pd10_1 = v1;   }
	/* 800AA074 F0C58000 */ { uint32_t ea = c->r[5]; sf32d(ea,(float)pd6_0); } WATCH_STORE(0x800AA074u, c->r[5]);
	/* 800AA078 1169507A */ { double v0 = (double)(float)(fma(pd9_0, pd1_0, pd10_0)), v1 = (double)(float)(fma(pd9_1, pd1_1, pd10_1)); pd11_0 = v0; pd11_1 = v1;   }
	/* 800AA07C E0430020 */ WATCH_LOAD(0x800AA07Cu, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA080 118B5B14 */ { double v0 = (double)(float)(pd11_0 + pd11_1), v1 = (double)(float)(pd12_1); pd12_0 = v0; pd12_1 = v1;   }
	/* 800AA084 E0630028 */ WATCH_LOAD(0x800AA084u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); pd3_0=lf32d(ea);pd3_1=lf32d(ea+4); }
	/* 800AA088 10820032 */ { double v0 = (double)(float)(pd2_0 * pd0_0), v1 = (double)(float)(pd2_1 * pd0_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA08C F1858004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); sf32d(ea,(float)pd12_0); } WATCH_STORE(0x800AA08Cu, (c->r[5] + (uint32_t)4));
	/* 800AA090 10A3207A */ { double v0 = (double)(float)(fma(pd3_0, pd1_0, pd4_0)), v1 = (double)(float)(fma(pd3_1, pd1_1, pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA094 10C52994 */ { double v0 = (double)(float)(pd5_0 + pd5_1), v1 = (double)(float)(pd6_1); pd6_0 = v0; pd6_1 = v1;   }
	/* 800AA098 F0C58008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); sf32d(ea,(float)pd6_0); } WATCH_STORE(0x800AA098u, (c->r[5] + (uint32_t)8));
	/* 800AA09C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;c->f[8].d=pd8_0;c->ps1[8]=pd8_1;c->f[9].d=pd9_0;c->ps1[9]=pd9_1;c->f[10].d=pd10_0;c->ps1[10]=pd10_1;c->f[11].d=pd11_0;c->ps1[11]=pd11_1;c->f[12].d=pd12_0;c->ps1[12]=pd12_1;return;}
}

	ENTER(0x800AA04Cu);
	/* 800AA04C E0040000 */ WATCH_LOAD(0x800AA04Cu, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA050 E0430000 */ WATCH_LOAD(0x800AA050u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
	/* 800AA054 E0248008 */ WATCH_LOAD(0x800AA054u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 800AA058 10820032 */ { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA05C E0630008 */ WATCH_LOAD(0x800AA05Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
	/* 800AA060 10A3207A */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA064 E1030010 */ WATCH_LOAD(0x800AA064u, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
	/* 800AA068 10C52994 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800AA06C E1230018 */ WATCH_LOAD(0x800AA06Cu, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
	/* 800AA070 11480032 */ { double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;   }
	/* 800AA074 F0C58000 */ { uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } WATCH_STORE(0x800AA074u, c->r[5]);
	/* 800AA078 1169507A */ { double v0 = (double)(float)(fma(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;   }
	/* 800AA07C E0430020 */ WATCH_LOAD(0x800AA07Cu, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
	/* 800AA080 118B5B14 */ { double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;   }
	/* 800AA084 E0630028 */ WATCH_LOAD(0x800AA084u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
	/* 800AA088 10820032 */ { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA08C F1858004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } WATCH_STORE(0x800AA08Cu, (c->r[5] + (uint32_t)4));
	/* 800AA090 10A3207A */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA094 10C52994 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
	/* 800AA098 F0C58008 */ { uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } WATCH_STORE(0x800AA098u, (c->r[5] + (uint32_t)8));
	/* 800AA09C 4E800020 */ RET();
}
DDI void ddInline_800AA45C(CPU* c) {
if(dspan(c->r[3],12)&&dspan(c->r[4],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6];

	ENTER(0x800AA45Cu);
	/* 800AA45C C0028BF8 */ WATCH_LOAD(0x800AA45Cu, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; pd0_0 = v; pd0_1 = v; }
	/* 800AA460 C0228BFC */ WATCH_LOAD(0x800AA460u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; pd1_0 = v; pd1_1 = v; }
	/* 800AA464 E0430000 */ WATCH_LOAD(0x800AA464u, c->r[3]); { uint32_t ea = c->r[3]; pd2_0=lf32d(ea);pd2_1=lf32d(ea+4); }
	/* 800AA468 10A200B2 */ { double v0 = (double)(float)(pd2_0 * pd2_0), v1 = (double)(float)(pd2_1 * pd2_1); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA46C E0638008 */ WATCH_LOAD(0x800AA46Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); pd3_0=lf32d(ea);pd3_1=1.; }
	/* 800AA470 108328FA */ { double v0 = (double)(float)(fma(pd3_0, pd3_0, pd5_0)), v1 = (double)(float)(fma(pd3_1, pd3_1, pd5_1)); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA474 108428D4 */ { double v0 = (double)(float)(pd4_0 + pd5_1), v1 = (double)(float)(pd3_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA478 FCA02034 */ { double v = 1.0 / sqrt(pd4_0); if(!__builtin_isfinite(v))bad=1; pd5_0 = v;   }
	/* 800AA47C ECC50172 */ { double v = (double)(float)(pd5_0 * pd5_0); pd6_0 = v; pd6_1 = v;   }
	/* 800AA480 EC050032 */ { double v = (double)(float)(pd5_0 * pd0_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA484 ECC6093C */ { double v = (double)(float)(-fma(pd6_0, pd4_0, -pd1_0)); pd6_0 = v; pd6_1 = v;   }
	/* 800AA488 ECA60032 */ { double v = (double)(float)(pd6_0 * pd0_0); pd5_0 = v; pd5_1 = v;   }
	/* 800AA48C 10420158 */ { double v0 = (double)(float)(pd2_0 * pd5_0), v1 = (double)(float)(pd2_1 * pd5_0); pd2_0 = v0; pd2_1 = v1;   }
	/* 800AA490 F0440000 */ { uint32_t ea = c->r[4]; sf32d(ea,(float)pd2_0);sf32d(ea+4,(float)pd2_1); } WATCH_STORE(0x800AA490u, c->r[4]);
	/* 800AA494 10630158 */ { double v0 = (double)(float)(pd3_0 * pd5_0), v1 = (double)(float)(pd3_1 * pd5_0); pd3_0 = v0; pd3_1 = v1;   }
	/* 800AA498 F0648008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); sf32d(ea,(float)pd3_0); } WATCH_STORE(0x800AA498u, (c->r[4] + (uint32_t)8));
	/* 800AA49C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;return;}
}

	ENTER(0x800AA45Cu);
	/* 800AA45C C0028BF8 */ WATCH_LOAD(0x800AA45Cu, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 800AA460 C0228BFC */ WATCH_LOAD(0x800AA460u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; c->f[1].d = v; c->ps1[1] = v; }
	/* 800AA464 E0430000 */ WATCH_LOAD(0x800AA464u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
	/* 800AA468 10A200B2 */ { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA46C E0638008 */ WATCH_LOAD(0x800AA46Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
	/* 800AA470 108328FA */ { double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA474 108428D4 */ { double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA478 FCA02034 */ { double v = 1.0 / sqrt(c->f[4].d); if(!__builtin_isfinite(v))bad=1; c->f[5].d = v;   }
	/* 800AA47C ECC50172 */ { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[6].d = v; c->ps1[6] = v;   }
	/* 800AA480 EC050032 */ { double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA484 ECC6093C */ { double v = (double)(float)(-fma(c->f[6].d, c->f[4].d, -c->f[1].d)); c->f[6].d = v; c->ps1[6] = v;   }
	/* 800AA488 ECA60032 */ { double v = (double)(float)(c->f[6].d * c->f[0].d); c->f[5].d = v; c->ps1[5] = v;   }
	/* 800AA48C 10420158 */ { double v0 = (double)(float)(c->f[2].d * c->f[5].d), v1 = (double)(float)(c->ps1[2] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 800AA490 F0440000 */ { uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x800AA490u, c->r[4]);
	/* 800AA494 10630158 */ { double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[3].d = v0; c->ps1[3] = v1;   }
	/* 800AA498 F0648008 */ { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 3, 1, 0); } WATCH_STORE(0x800AA498u, (c->r[4] + (uint32_t)8));
	/* 800AA49C 4E800020 */ RET();
}
DDI void ddInline_800AA4A0(CPU* c) {
if(dspan(c->r[3],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4];

	ENTER(0x800AA4A0u);
	/* 800AA4A0 C0828BF8 */ WATCH_LOAD(0x800AA4A0u, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; pd4_0 = v; pd4_1 = v; }
	/* 800AA4A4 E0030000 */ WATCH_LOAD(0x800AA4A4u, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA4A8 10000032 */ { double v0 = (double)(float)(pd0_0 * pd0_0), v1 = (double)(float)(pd0_1 * pd0_1); pd0_0 = v0; pd0_1 = v1;   }
	/* 800AA4AC C0230008 */ WATCH_LOAD(0x800AA4ACu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = lf32d(ea); pd1_0 = v; pd1_1 = v; }
	/* 800AA4B0 EC442028 */ { double v = (double)(float)(pd4_0 - pd4_0); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4B4 1021007A */ { double v0 = (double)(float)(fma(pd1_0, pd1_0, pd0_0)), v1 = (double)(float)(fma(pd1_1, pd1_1, pd0_1)); pd1_0 = v0; pd1_1 = v1;   }
	/* 800AA4B8 10210014 */ { double v0 = (double)(float)(pd1_0 + pd0_1), v1 = (double)(float)(pd0_1); pd1_0 = v0; pd1_1 = v1;   }
	/* 800AA4BC FC011000 */ c->cr[0] = FCMP(pd1_0, pd2_0);
	/* 800AA4C0 41820020 */ if ((CRB(2))) { goto LF_800AA4E0; }
	/* 800AA4C4 FC000834 */ { double v = 1.0 / sqrt(pd1_0); if(!__builtin_isfinite(v))bad=1; pd0_0 = v;   }
	/* 800AA4C8 C0628BFC */ WATCH_LOAD(0x800AA4C8u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; pd3_0 = v; pd3_1 = v; }
	/* 800AA4CC EC400032 */ { double v = (double)(float)(pd0_0 * pd0_0); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4D0 EC000132 */ { double v = (double)(float)(pd0_0 * pd4_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA4D4 EC42187C */ { double v = (double)(float)(-fma(pd2_0, pd1_0, -pd3_0)); pd2_0 = v; pd2_1 = v;   }
	/* 800AA4D8 EC020032 */ { double v = (double)(float)(pd2_0 * pd0_0); pd0_0 = v; pd0_1 = v;   }
	/* 800AA4DC EC210032 */ { double v = (double)(float)(pd1_0 * pd0_0); pd1_0 = v; pd1_1 = v;   }
LF_800AA4E0:
	/* 800AA4E0 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;return;}
}

	ENTER(0x800AA4A0u);
	/* 800AA4A0 C0828BF8 */ WATCH_LOAD(0x800AA4A0u, 0x803d6fd8u); { double v = 0x1.0000000000000p-1f; c->f[4].d = v; c->ps1[4] = v; }
	/* 800AA4A4 E0030000 */ WATCH_LOAD(0x800AA4A4u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA4A8 10000032 */ { double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 800AA4AC C0230008 */ WATCH_LOAD(0x800AA4ACu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 800AA4B0 EC442028 */ { double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4B4 1021007A */ { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 800AA4B8 10210014 */ { double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 800AA4BC FC011000 */ c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
	/* 800AA4C0 41820020 */ if ((CRB(2))) { goto L_800AA4E0; }
	/* 800AA4C4 FC000834 */ { double v = 1.0 / sqrt(c->f[1].d); if(!__builtin_isfinite(v))bad=1; c->f[0].d = v;   }
	/* 800AA4C8 C0628BFC */ WATCH_LOAD(0x800AA4C8u, 0x803d6fdcu); { double v = 0x1.8000000000000p+1f; c->f[3].d = v; c->ps1[3] = v; }
	/* 800AA4CC EC400032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4D0 EC000132 */ { double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA4D4 EC42187C */ { double v = (double)(float)(-fma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 800AA4D8 EC020032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 800AA4DC EC210032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
L_800AA4E0:
	/* 800AA4E0 4E800020 */ RET();
}
DDI void ddInline_800AA504(CPU* c) {
if(dspan(c->r[3],12)&&dspan(c->r[4],12)&&dspan(c->r[5],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4],pd5_0=c->f[5].d,pd5_1=c->ps1[5],pd6_0=c->f[6].d,pd6_1=c->ps1[6],pd7_0=c->f[7].d,pd7_1=c->ps1[7],pd8_0=c->f[8].d,pd8_1=c->ps1[8],pd9_0=c->f[9].d,pd9_1=c->ps1[9],pd10_0=c->f[10].d,pd10_1=c->ps1[10];

	ENTER(0x800AA504u);
	/* 800AA504 E0240000 */ WATCH_LOAD(0x800AA504u, c->r[4]); { uint32_t ea = c->r[4]; pd1_0=lf32d(ea);pd1_1=lf32d(ea+4); }
	/* 800AA508 C0430008 */ WATCH_LOAD(0x800AA508u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = lf32d(ea); pd2_0 = v; pd2_1 = v; }
	/* 800AA50C E0030000 */ WATCH_LOAD(0x800AA50Cu, c->r[3]); { uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
	/* 800AA510 10C10CA0 */ { double v0 = pd1_1, v1 = pd1_0; pd6_0 = v0; pd6_1 = v1; }
	/* 800AA514 C0640008 */ WATCH_LOAD(0x800AA514u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); double v = lf32d(ea); pd3_0 = v; pd3_1 = v; }
	/* 800AA518 108100B2 */ { double v0 = (double)(float)(pd1_0 * pd2_0), v1 = (double)(float)(pd1_1 * pd2_1); pd4_0 = v0; pd4_1 = v1;   }
	/* 800AA51C 10E10018 */ { double v0 = (double)(float)(pd1_0 * pd0_0), v1 = (double)(float)(pd1_1 * pd0_0); pd7_0 = v0; pd7_1 = v1;   }
	/* 800AA520 10A020F8 */ { double v0 = (double)(float)(fma(pd0_0, pd3_0, -pd4_0)), v1 = (double)(float)(fma(pd0_1, pd3_1, -pd4_1)); pd5_0 = v0; pd5_1 = v1;   }
	/* 800AA524 110039B8 */ { double v0 = (double)(float)(fma(pd0_0, pd6_0, -pd7_0)), v1 = (double)(float)(fma(pd0_1, pd6_1, -pd7_1)); pd8_0 = v0; pd8_1 = v1;   }
	/* 800AA528 11252CE0 */ { double v0 = pd5_1, v1 = pd5_1; pd9_0 = v0; pd9_1 = v1; }
	/* 800AA52C 11454460 */ { double v0 = pd5_0, v1 = pd8_1; pd10_0 = v0; pd10_1 = v1; }
	/* 800AA530 F1258000 */ { uint32_t ea = c->r[5]; sf32d(ea,(float)pd9_0); } WATCH_STORE(0x800AA530u, c->r[5]);
	/* 800AA534 11405050 */ { double v0 = -pd10_0, v1 = -pd10_1; pd10_0 = v0; pd10_1 = v1; }
	/* 800AA538 F1450004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); sf32d(ea,(float)pd10_0);sf32d(ea+4,(float)pd10_1); } WATCH_STORE(0x800AA538u, (c->r[5] + (uint32_t)4));
	/* 800AA53C 4E800020 */ {c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;c->f[5].d=pd5_0;c->ps1[5]=pd5_1;c->f[6].d=pd6_0;c->ps1[6]=pd6_1;c->f[7].d=pd7_0;c->ps1[7]=pd7_1;c->f[8].d=pd8_0;c->ps1[8]=pd8_1;c->f[9].d=pd9_0;c->ps1[9]=pd9_1;c->f[10].d=pd10_0;c->ps1[10]=pd10_1;return;}
}

	ENTER(0x800AA504u);
	/* 800AA504 E0240000 */ WATCH_LOAD(0x800AA504u, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
	/* 800AA508 C0430008 */ WATCH_LOAD(0x800AA508u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = ddRead111(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 800AA50C E0030000 */ WATCH_LOAD(0x800AA50Cu, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
	/* 800AA510 10C10CA0 */ { double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
	/* 800AA514 C0640008 */ WATCH_LOAD(0x800AA514u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); double v = ddRead111(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 800AA518 108100B2 */ { double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;   }
	/* 800AA51C 10E10018 */ { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;   }
	/* 800AA520 10A020F8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 800AA524 110039B8 */ { double v0 = (double)(float)(fma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;   }
	/* 800AA528 11252CE0 */ { double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
	/* 800AA52C 11454460 */ { double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
	/* 800AA530 F1258000 */ { uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } WATCH_STORE(0x800AA530u, c->r[5]);
	/* 800AA534 11405050 */ { double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
	/* 800AA538 F1450004 */ { uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } WATCH_STORE(0x800AA538u, (c->r[5] + (uint32_t)4));
	/* 800AA53C 4E800020 */ RET();
}
DDI void ddInline_801C0754(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x801C0754u);
	/* 801C0754 9421FF20 */ { uint32_t ea = (c->r[1] + (uint32_t)-224); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x801C0754u, c->r[1]);
	/* 801C0758 7C0802A6 */ c->r[0] = c->lr;
	/* 801C075C 900100E4 */ ss32((c->r[1] + (uint32_t)228), c->r[0]); WATCH_STORE(0x801C075Cu, (c->r[1] + (uint32_t)228));
	/* 801C0760 DBE100D0 */ { uint32_t ea = (c->r[1] + (uint32_t)208); ss64(ea, c->f[31].u); } WATCH_STORE(0x801C0760u, (c->r[1] + (uint32_t)208));
	/* 801C0764 F3E100D8 */ { uint32_t ea = (c->r[1] + (uint32_t)216); ssp(c,ea,31,0); } WATCH_STORE(0x801C0764u, (c->r[1] + (uint32_t)216));
	/* 801C0768 DBC100C0 */ { uint32_t ea = (c->r[1] + (uint32_t)192); ss64(ea, c->f[30].u); } WATCH_STORE(0x801C0768u, (c->r[1] + (uint32_t)192));
	/* 801C076C F3C100C8 */ { uint32_t ea = (c->r[1] + (uint32_t)200); ssp(c,ea,30,0); } WATCH_STORE(0x801C076Cu, (c->r[1] + (uint32_t)200));
	/* 801C0770 BF8100B0 */ { uint32_t ea = (c->r[1] + (uint32_t)176); ss32(ea + 0, c->r[28]); ss32(ea + 4, c->r[29]); ss32(ea + 8, c->r[30]); ss32(ea + 12, c->r[31]); } WATCH_STORE(0x801C0770u, (c->r[1] + (uint32_t)176));
	/* 801C0774 3C60803D */ c->r[3] = 0x803D0000u;
	/* 801C0778 FFC00890 */ c->f[30].u = c->f[1].u;
	/* 801C077C C062AC94 */ WATCH_LOAD(0x801C077Cu, 0x803d9074u); { double v = 0x1.0000000000000p+5f; c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0780 39000000 */ c->r[8] = 0x0u;
	/* 801C0784 C0033844 */ WATCH_LOAD(0x801C0784u, (c->r[3] + (uint32_t)14404)); { uint32_t ea = (c->r[3] + (uint32_t)14404); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0788 FFE01090 */ c->f[31].u = c->f[2].u;
	/* 801C078C C0240000 */ WATCH_LOAD(0x801C078Cu, c->r[4]); { uint32_t ea = c->r[4]; double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0790 EC430032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C0794 C0050000 */ WATCH_LOAD(0x801C0794u, c->r[5]); { uint32_t ea = c->r[5]; double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0798 7C9C2378 */ c->r[28] = c->r[4];
	/* 801C079C 7CBD2B78 */ c->r[29] = c->r[5];
	/* 801C07A0 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C07A4 7CDE3378 */ c->r[30] = c->r[6];
	/* 801C07A8 FC601050 */ c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
	/* 801C07AC 7CFF3B78 */ c->r[31] = c->r[7];
	/* 801C07B0 7D034378 */ c->r[3] = c->r[8];
	/* 801C07B4 7D004378 */ c->r[0] = c->r[8];
	/* 801C07B8 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C07BC 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07C0 40820014 */ if ((!CRB(2))) { goto L_801C07D4; }
	/* 801C07C4 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C07C8 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07CC 40820008 */ if ((!CRB(2))) { goto L_801C07D4; }
	/* 801C07D0 38000001 */ c->r[0] = 0x1u;
L_801C07D4:
	/* 801C07D4 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C07D8 4182003C */ if ((CRB(2))) { goto L_801C0814; }
	/* 801C07DC C03C0004 */ WATCH_LOAD(0x801C07DCu, (c->r[28] + (uint32_t)4)); { uint32_t ea = (c->r[28] + (uint32_t)4); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C07E0 38000000 */ c->r[0] = 0x0u;
	/* 801C07E4 C01D0004 */ WATCH_LOAD(0x801C07E4u, (c->r[29] + (uint32_t)4)); { uint32_t ea = (c->r[29] + (uint32_t)4); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C07E8 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C07EC FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C07F0 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C07F4 40820014 */ if ((!CRB(2))) { goto L_801C0808; }
	/* 801C07F8 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C07FC 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0800 40820008 */ if ((!CRB(2))) { goto L_801C0808; }
	/* 801C0804 38000001 */ c->r[0] = 0x1u;
L_801C0808:
	/* 801C0808 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C080C 41820008 */ if ((CRB(2))) { goto L_801C0814; }
	/* 801C0810 38600001 */ c->r[3] = 0x1u;
L_801C0814:
	/* 801C0814 5460063F */ c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C0818 4182003C */ if ((CRB(2))) { goto L_801C0854; }
	/* 801C081C C03C0008 */ WATCH_LOAD(0x801C081Cu, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0820 38000000 */ c->r[0] = 0x0u;
	/* 801C0824 C01D0008 */ WATCH_LOAD(0x801C0824u, (c->r[29] + (uint32_t)8)); { uint32_t ea = (c->r[29] + (uint32_t)8); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0828 EC010028 */ { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C082C FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C0830 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0834 40820014 */ if ((!CRB(2))) { goto L_801C0848; }
	/* 801C0838 FC001040 */ c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
	/* 801C083C 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801C0840 40820008 */ if ((!CRB(2))) { goto L_801C0848; }
	/* 801C0844 38000001 */ c->r[0] = 0x1u;
L_801C0848:
	/* 801C0848 5400063F */ c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C084C 41820008 */ if ((CRB(2))) { goto L_801C0854; }
	/* 801C0850 39000001 */ c->r[8] = 0x1u;
L_801C0854:
	/* 801C0854 5500063F */ c->r[0] = c->r[8] & 0xFFu; SET_CR0(c->r[0]);
	/* 801C0858 41820018 */ if ((CRB(2))) { goto L_801C0870; }
	/* 801C085C E03C0000 */ WATCH_LOAD(0x801C085Cu, c->r[28]); { uint32_t ea = c->r[28]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0860 C01C0008 */ WATCH_LOAD(0x801C0860u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0864 F03F0000 */ { uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0864u, c->r[31]);
	/* 801C0868 D01F0008 */ { uint32_t ea = (c->r[31] + (uint32_t)8); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0868u, (c->r[31] + (uint32_t)8));
	/* 801C086C 48000198 */ goto L_801C0A04;
L_801C0870:
	/* 801C0870 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C0874 4BEE9C2D */ c->lr = 0x801C0878u; ddInline_800AA4A0(c);
	/* 801C0878 C002AC90 */ WATCH_LOAD(0x801C0878u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C087C FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0880 4082000C */ if ((!CRB(2))) { goto L_801C088C; }
	/* 801C0884 C002ACA0 */ WATCH_LOAD(0x801C0884u, 0x803d9080u); { double v = -0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0888 D01E0008 */ { uint32_t ea = (c->r[30] + (uint32_t)8); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0888u, (c->r[30] + (uint32_t)8));
L_801C088C:
	/* 801C088C E03D0000 */ WATCH_LOAD(0x801C088Cu, c->r[29]); { uint32_t ea = c->r[29]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0890 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0894 E01C0000 */ WATCH_LOAD(0x801C0894u, c->r[28]); { uint32_t ea = c->r[28]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0898 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C089C F0030000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C089Cu, c->r[3]);
	/* 801C08A0 E03D8008 */ WATCH_LOAD(0x801C08A0u, (c->r[29] + (uint32_t)8)); { uint32_t ea = (c->r[29] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 801C08A4 E01C8008 */ WATCH_LOAD(0x801C08A4u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801C08A8 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C08AC F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C08ACu, (c->r[3] + (uint32_t)8));
	/* 801C08B0 4BEE9BF1 */ c->lr = 0x801C08B4u; ddInline_800AA4A0(c);
	/* 801C08B4 C002AC90 */ WATCH_LOAD(0x801C08B4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C08B8 FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C08BC 4082000C */ if ((!CRB(2))) { goto L_801C08C8; }
	/* 801C08C0 C002AC9C */ WATCH_LOAD(0x801C08C0u, 0x803d907cu); { double v = 0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C08C4 D001000C */ { uint32_t ea = (c->r[1] + (uint32_t)12); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C08C4u, (c->r[1] + (uint32_t)12));
L_801C08C8:
	/* 801C08C8 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C08CC 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08D0 4BEE9B8D */ c->lr = 0x801C08D4u; ddInline_800AA45C(c);
	/* 801C08D4 7FC3F378 */ c->r[3] = c->r[30];
	/* 801C08D8 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08DC 38A1002C */ c->r[5] = c->r[1] + (uint32_t)44;
	/* 801C08E0 4BEE9C25 */ c->lr = 0x801C08E4u; ddInline_800AA504(c);
	/* 801C08E4 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C08E8 7C641B78 */ c->r[4] = c->r[3];
	/* 801C08EC 4BEE9B71 */ c->lr = 0x801C08F0u; ddInline_800AA45C(c);
	/* 801C08F0 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C08F4 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C08F8 38A10020 */ c->r[5] = c->r[1] + (uint32_t)32;
	/* 801C08FC 4BEE9C09 */ c->lr = 0x801C0900u; ddInline_800AA504(c);
	/* 801C0900 C1010014 */ WATCH_LOAD(0x801C0900u, (c->r[1] + (uint32_t)20)); { uint32_t ea = (c->r[1] + (uint32_t)20); double v = lf32d(ea); c->f[8].d = v; c->ps1[8] = v; }
	/* 801C0904 38610080 */ c->r[3] = c->r[1] + (uint32_t)128;
	/* 801C0908 C0E10018 */ WATCH_LOAD(0x801C0908u, (c->r[1] + (uint32_t)24)); { uint32_t ea = (c->r[1] + (uint32_t)24); double v = lf32d(ea); c->f[7].d = v; c->ps1[7] = v; }
	/* 801C090C 38810050 */ c->r[4] = c->r[1] + (uint32_t)80;
	/* 801C0910 C0C1001C */ WATCH_LOAD(0x801C0910u, (c->r[1] + (uint32_t)28)); { uint32_t ea = (c->r[1] + (uint32_t)28); double v = lf32d(ea); c->f[6].d = v; c->ps1[6] = v; }
	/* 801C0914 C0A10020 */ WATCH_LOAD(0x801C0914u, (c->r[1] + (uint32_t)32)); { uint32_t ea = (c->r[1] + (uint32_t)32); double v = lf32d(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 801C0918 C0810024 */ WATCH_LOAD(0x801C0918u, (c->r[1] + (uint32_t)36)); { uint32_t ea = (c->r[1] + (uint32_t)36); double v = lf32d(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801C091C C0610028 */ WATCH_LOAD(0x801C091Cu, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0920 C041002C */ WATCH_LOAD(0x801C0920u, (c->r[1] + (uint32_t)44)); { uint32_t ea = (c->r[1] + (uint32_t)44); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0924 C0210030 */ WATCH_LOAD(0x801C0924u, (c->r[1] + (uint32_t)48)); { uint32_t ea = (c->r[1] + (uint32_t)48); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0928 C0010034 */ WATCH_LOAD(0x801C0928u, (c->r[1] + (uint32_t)52)); { uint32_t ea = (c->r[1] + (uint32_t)52); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C092C D1010080 */ { uint32_t ea = (c->r[1] + (uint32_t)128); sf32d(ea, c->f[8].d); } WATCH_STORE(0x801C092Cu, (c->r[1] + (uint32_t)128));
	/* 801C0930 D0E10090 */ { uint32_t ea = (c->r[1] + (uint32_t)144); sf32d(ea, c->f[7].d); } WATCH_STORE(0x801C0930u, (c->r[1] + (uint32_t)144));
	/* 801C0934 D0C100A0 */ { uint32_t ea = (c->r[1] + (uint32_t)160); sf32d(ea, c->f[6].d); } WATCH_STORE(0x801C0934u, (c->r[1] + (uint32_t)160));
	/* 801C0938 D0A10084 */ { uint32_t ea = (c->r[1] + (uint32_t)132); sf32d(ea, c->f[5].d); } WATCH_STORE(0x801C0938u, (c->r[1] + (uint32_t)132));
	/* 801C093C D0810094 */ { uint32_t ea = (c->r[1] + (uint32_t)148); sf32d(ea, c->f[4].d); } WATCH_STORE(0x801C093Cu, (c->r[1] + (uint32_t)148));
	/* 801C0940 D06100A4 */ { uint32_t ea = (c->r[1] + (uint32_t)164); sf32d(ea, c->f[3].d); } WATCH_STORE(0x801C0940u, (c->r[1] + (uint32_t)164));
	/* 801C0944 D0410088 */ { uint32_t ea = (c->r[1] + (uint32_t)136); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0944u, (c->r[1] + (uint32_t)136));
	/* 801C0948 D0210098 */ { uint32_t ea = (c->r[1] + (uint32_t)152); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0948u, (c->r[1] + (uint32_t)152));
	/* 801C094C D00100A8 */ { uint32_t ea = (c->r[1] + (uint32_t)168); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C094Cu, (c->r[1] + (uint32_t)168));
	/* 801C0950 C01C0000 */ WATCH_LOAD(0x801C0950u, c->r[28]); { uint32_t ea = c->r[28]; double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0954 D001008C */ { uint32_t ea = (c->r[1] + (uint32_t)140); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0954u, (c->r[1] + (uint32_t)140));
	/* 801C0958 C01C0004 */ WATCH_LOAD(0x801C0958u, (c->r[28] + (uint32_t)4)); { uint32_t ea = (c->r[28] + (uint32_t)4); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C095C D001009C */ { uint32_t ea = (c->r[1] + (uint32_t)156); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C095Cu, (c->r[1] + (uint32_t)156));
	/* 801C0960 C01C0008 */ WATCH_LOAD(0x801C0960u, (c->r[28] + (uint32_t)8)); { uint32_t ea = (c->r[28] + (uint32_t)8); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0964 D00100AC */ { uint32_t ea = (c->r[1] + (uint32_t)172); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0964u, (c->r[1] + (uint32_t)172));
	/* 801C0968 4BEE8F29 */ c->lr = 0x801C096Cu; ddInline_800A9890(c);
	/* 801C096C 7FA4EB78 */ c->r[4] = c->r[29];
	/* 801C0970 38610050 */ c->r[3] = c->r[1] + (uint32_t)80;
	/* 801C0974 38A10044 */ c->r[5] = c->r[1] + (uint32_t)68;
	/* 801C0978 4BEE96D5 */ c->lr = 0x801C097Cu; ddInline_800AA04C(c);
	/* 801C097C EC1EF82A */ { double v = (double)(float)(c->f[30].d + c->f[31].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C0980 C0610044 */ WATCH_LOAD(0x801C0980u, (c->r[1] + (uint32_t)68)); { uint32_t ea = (c->r[1] + (uint32_t)68); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0984 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 801C0988 4080005C */ if ((!CRB(0))) { goto L_801C09E4; }
	/* 801C098C EC9E07B2 */ { double v = (double)(float)(c->f[30].d * c->f[30].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 801C0990 C002ACA4 */ WATCH_LOAD(0x801C0990u, 0x803d9084u); { double v = 0x1.0000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0994 C042AC90 */ WATCH_LOAD(0x801C0994u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0998 EC0000F2 */ { double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C099C EC3F27FC */ { double v = (double)(float)(-fma(c->f[31].d, c->f[31].d, -c->f[4].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A0 EC2308FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A4 EC210024 */ { double v = (double)(float)(c->f[1].d / c->f[0].d); if(!__builtin_isfinite(v))bad=1; c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09A8 EC010072 */ { double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801C09AC D0210038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C09ACu, (c->r[1] + (uint32_t)56));
	/* 801C09B0 EC240028 */ { double v = (double)(float)(c->f[4].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C09B4 FC011040 */ c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
	/* 801C09B8 40800008 */ if ((!CRB(0))) { goto L_801C09C0; }
	/* 801C09BC 48000018 */ goto L_801C09D4;
L_801C09C0:
	/* 801C09C0 40810010 */ if ((!CRB(1))) { goto L_801C09D0; }
	/* 801C09C4 FC000834 */ { double v = 1.0 / sqrt(c->f[1].d); if(!__builtin_isfinite(v))bad=1; c->f[0].d = v;   }
	/* 801C09C8 EC400072 */ { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C09CC 48000008 */ goto L_801C09D4;
L_801C09D0:
	/* 801C09D0 FC400890 */ c->f[2].u = c->f[1].u;
L_801C09D4:
	/* 801C09D4 C002AC90 */ WATCH_LOAD(0x801C09D4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C09D8 D041003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C09D8u, (c->r[1] + (uint32_t)60));
	/* 801C09DC D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09DCu, (c->r[1] + (uint32_t)64));
	/* 801C09E0 48000014 */ goto L_801C09F4;
L_801C09E4:
	/* 801C09E4 C002AC90 */ WATCH_LOAD(0x801C09E4u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C09E8 D3C10038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[30].d); } WATCH_STORE(0x801C09E8u, (c->r[1] + (uint32_t)56));
	/* 801C09EC D001003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09ECu, (c->r[1] + (uint32_t)60));
	/* 801C09F0 D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C09F0u, (c->r[1] + (uint32_t)64));
L_801C09F4:
	/* 801C09F4 7FE5FB78 */ c->r[5] = c->r[31];
	/* 801C09F8 38610080 */ c->r[3] = c->r[1] + (uint32_t)128;
	/* 801C09FC 38810038 */ c->r[4] = c->r[1] + (uint32_t)56;
	/* 801C0A00 4BEE964D */ c->lr = 0x801C0A04u; ddInline_800AA04C(c);
L_801C0A04:
	/* 801C0A04 E3E100D8 */ WATCH_LOAD(0x801C0A04u, (c->r[1] + (uint32_t)216)); { uint32_t ea = (c->r[1] + (uint32_t)216); slp(c,ea,31,0); }
	/* 801C0A08 CBE100D0 */ WATCH_LOAD(0x801C0A08u, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); c->f[31].u = sl64(ea); }
	/* 801C0A0C E3C100C8 */ WATCH_LOAD(0x801C0A0Cu, (c->r[1] + (uint32_t)200)); { uint32_t ea = (c->r[1] + (uint32_t)200); slp(c,ea,30,0); }
	/* 801C0A10 CBC100C0 */ WATCH_LOAD(0x801C0A10u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); c->f[30].u = sl64(ea); }
	/* 801C0A14 BB8100B0 */ { uint32_t ea = (c->r[1] + (uint32_t)176); c->r[28] = sl32(ea + 0); c->r[29] = sl32(ea + 4); c->r[30] = sl32(ea + 8); c->r[31] = sl32(ea + 12); }
	/* 801C0A18 800100E4 */ WATCH_LOAD(0x801C0A18u, (c->r[1] + (uint32_t)228)); c->r[0] = sl32((c->r[1] + (uint32_t)228));
	/* 801C0A1C 7C0803A6 */ c->lr = c->r[0];
	/* 801C0A20 382100E0 */ c->r[1] = c->r[1] + (uint32_t)224;
	/* 801C0A24 4E800020 */ RET();
}
DDI void ddInline_801C0A28(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x801C0A28u);
	/* 801C0A28 9421FED0 */ { uint32_t ea = (c->r[1] + (uint32_t)-304); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x801C0A28u, c->r[1]);
	/* 801C0A2C 7C0802A6 */ c->r[0] = c->lr;
	/* 801C0A30 90010134 */ ss32((c->r[1] + (uint32_t)308), c->r[0]); WATCH_STORE(0x801C0A30u, (c->r[1] + (uint32_t)308));
	/* 801C0A34 BEE1010C */ { uint32_t ea = (c->r[1] + (uint32_t)268); ss32(ea + 0, c->r[23]); ss32(ea + 4, c->r[24]); ss32(ea + 8, c->r[25]); ss32(ea + 12, c->r[26]); ss32(ea + 16, c->r[27]); ss32(ea + 20, c->r[28]); ss32(ea + 24, c->r[29]); ss32(ea + 28, c->r[30]); ss32(ea + 32, c->r[31]); } WATCH_STORE(0x801C0A34u, (c->r[1] + (uint32_t)268));
	/* 801C0A38 54BE0BFC */ c->r[30] = ROTL(c->r[5], 1) & 0x1FFFEu;
	/* 801C0A3C 7C7A1B78 */ c->r[26] = c->r[3];
	/* 801C0A40 7C9B2378 */ c->r[27] = c->r[4];
	/* 801C0A44 7CD73378 */ c->r[23] = c->r[6];
	/* 801C0A48 7CFF3B78 */ c->r[31] = c->r[7];
	/* 801C0A4C 7D1C4378 */ c->r[28] = c->r[8];
	/* 801C0A50 7D3D4B78 */ c->r[29] = c->r[9];
	/* 801C0A54 800300EC */ WATCH_LOAD(0x801C0A54u, (c->r[3] + (uint32_t)236)); c->r[0] = LD32((c->r[3] + (uint32_t)236));
	/* 801C0A58 80640084 */ WATCH_LOAD(0x801C0A58u, (c->r[4] + (uint32_t)132)); c->r[3] = LD32((c->r[4] + (uint32_t)132));
	/* 801C0A5C 7C80F214 */ { uint32_t x = c->r[0], y = c->r[30], r = x + y; c->r[4] = r; }
	/* 801C0A60 A004000C */ WATCH_LOAD(0x801C0A60u, (c->r[4] + (uint32_t)12)); c->r[0] = LD16((c->r[4] + (uint32_t)12));
	/* 801C0A64 388100D4 */ c->r[4] = c->r[1] + (uint32_t)212;
	/* 801C0A68 8063000C */ WATCH_LOAD(0x801C0A68u, (c->r[3] + (uint32_t)12)); c->r[3] = LD32((c->r[3] + (uint32_t)12));
	/* 801C0A6C 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0A70 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A74 4BEE8CCD */ c->lr = 0x801C0A78u; ddInline_800A9740(c);
	/* 801C0A78 807A00EC */ WATCH_LOAD(0x801C0A78u, (c->r[26] + (uint32_t)236)); c->r[3] = LD32((c->r[26] + (uint32_t)236));
	/* 801C0A7C 56E00BFC */ c->r[0] = ROTL(c->r[23], 1) & 0x1FFFEu;
	/* 801C0A80 80BB0084 */ WATCH_LOAD(0x801C0A80u, (c->r[27] + (uint32_t)132)); c->r[5] = LD32((c->r[27] + (uint32_t)132));
	/* 801C0A84 388100A4 */ c->r[4] = c->r[1] + (uint32_t)164;
	/* 801C0A88 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A8C A003000C */ WATCH_LOAD(0x801C0A8Cu, (c->r[3] + (uint32_t)12)); c->r[0] = LD16((c->r[3] + (uint32_t)12));
	/* 801C0A90 8065000C */ WATCH_LOAD(0x801C0A90u, (c->r[5] + (uint32_t)12)); c->r[3] = LD32((c->r[5] + (uint32_t)12));
	/* 801C0A94 1C000030 */ c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
	/* 801C0A98 7C630214 */ { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
	/* 801C0A9C 4BEE8CA5 */ c->lr = 0x801C0AA0u; ddInline_800A9740(c);
	/* 801C0AA0 57E0043E */ c->r[0] = c->r[31] & 0xFFFFu;
	/* 801C0AA4 C0010100 */ WATCH_LOAD(0x801C0AA4u, (c->r[1] + (uint32_t)256)); { uint32_t ea = (c->r[1] + (uint32_t)256); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AA8 1F20000C */ c->r[25] = (uint32_t)((int32_t)c->r[0] * 12);
	/* 801C0AAC C02100F0 */ WATCH_LOAD(0x801C0AACu, (c->r[1] + (uint32_t)240)); { uint32_t ea = (c->r[1] + (uint32_t)240); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0AB0 C04100E0 */ WATCH_LOAD(0x801C0AB0u, (c->r[1] + (uint32_t)224)); { uint32_t ea = (c->r[1] + (uint32_t)224); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0AB4 38610074 */ c->r[3] = c->r[1] + (uint32_t)116;
	/* 801C0AB8 388100D4 */ c->r[4] = c->r[1] + (uint32_t)212;
	/* 801C0ABC 7FFACA14 */ { uint32_t x = c->r[26], y = c->r[25], r = x + y; c->r[31] = r; }
	/* 801C0AC0 D05F06C4 */ { uint32_t ea = (c->r[31] + (uint32_t)1732); ddWrite111(ea, c->f[2].d); } WATCH_STORE(0x801C0AC0u, (c->r[31] + (uint32_t)1732));
	/* 801C0AC4 D03F06C8 */ { uint32_t ea = (c->r[31] + (uint32_t)1736); ddWrite111(ea, c->f[1].d); } WATCH_STORE(0x801C0AC4u, (c->r[31] + (uint32_t)1736));
	/* 801C0AC8 D01F06CC */ { uint32_t ea = (c->r[31] + (uint32_t)1740); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0AC8u, (c->r[31] + (uint32_t)1740));
	/* 801C0ACC C00100F8 */ WATCH_LOAD(0x801C0ACCu, (c->r[1] + (uint32_t)248)); { uint32_t ea = (c->r[1] + (uint32_t)248); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AD0 C02100E8 */ WATCH_LOAD(0x801C0AD0u, (c->r[1] + (uint32_t)232)); { uint32_t ea = (c->r[1] + (uint32_t)232); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0AD4 C04100D8 */ WATCH_LOAD(0x801C0AD4u, (c->r[1] + (uint32_t)216)); { uint32_t ea = (c->r[1] + (uint32_t)216); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0AD8 D05F0724 */ { uint32_t ea = (c->r[31] + (uint32_t)1828); ddWrite111(ea, c->f[2].d); } WATCH_STORE(0x801C0AD8u, (c->r[31] + (uint32_t)1828));
	/* 801C0ADC D03F0728 */ { uint32_t ea = (c->r[31] + (uint32_t)1832); ddWrite111(ea, c->f[1].d); } WATCH_STORE(0x801C0ADCu, (c->r[31] + (uint32_t)1832));
	/* 801C0AE0 D01F072C */ { uint32_t ea = (c->r[31] + (uint32_t)1836); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0AE0u, (c->r[31] + (uint32_t)1836));
	/* 801C0AE4 48075459 */ c->lr = 0x801C0AE8u; ddInline_80235F3C(c);
	/* 801C0AE8 807A04E0 */ WATCH_LOAD(0x801C0AE8u, (c->r[26] + (uint32_t)1248)); c->r[3] = LD32((c->r[26] + (uint32_t)1248));
	/* 801C0AEC 88030070 */ WATCH_LOAD(0x801C0AECu, (c->r[3] + (uint32_t)112)); c->r[0] = LD8((c->r[3] + (uint32_t)112));
	/* 801C0AF0 5400077B */ c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
	/* 801C0AF4 4182008C */ if ((CRB(2))) { goto L_801C0B80; }
	/* 801C0AF8 C00100B0 */ WATCH_LOAD(0x801C0AF8u, (c->r[1] + (uint32_t)176)); { uint32_t ea = (c->r[1] + (uint32_t)176); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0AFC 7FF8FB78 */ c->r[24] = c->r[31];
	/* 801C0B00 C02100C0 */ WATCH_LOAD(0x801C0B00u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0B04 3861005C */ c->r[3] = c->r[1] + (uint32_t)92;
	/* 801C0B08 D0010050 */ { uint32_t ea = (c->r[1] + (uint32_t)80); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B08u, (c->r[1] + (uint32_t)80));
	/* 801C0B0C C00100D0 */ WATCH_LOAD(0x801C0B0Cu, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B10 D0210054 */ { uint32_t ea = (c->r[1] + (uint32_t)84); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0B10u, (c->r[1] + (uint32_t)84));
	/* 801C0B14 E05806C4 */ WATCH_LOAD(0x801C0B14u, (c->r[24] + (uint32_t)1732)); { uint32_t ea = (c->r[24] + (uint32_t)1732); psq_load(c, ea, 2, 0, 0); }
	/* 801C0B18 E0210050 */ WATCH_LOAD(0x801C0B18u, (c->r[1] + (uint32_t)80)); { uint32_t ea = (c->r[1] + (uint32_t)80); slp(c,ea,1,0); }
	/* 801C0B1C D0010058 */ { uint32_t ea = (c->r[1] + (uint32_t)88); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B1Cu, (c->r[1] + (uint32_t)88));
	/* 801C0B20 10220828 */ { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801C0B24 E0018058 */ WATCH_LOAD(0x801C0B24u, (c->r[1] + (uint32_t)88)); { uint32_t ea = (c->r[1] + (uint32_t)88); slp(c,ea,0,1); }
	/* 801C0B28 F0230000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0B28u, c->r[3]);
	/* 801C0B2C E03886CC */ WATCH_LOAD(0x801C0B2Cu, (c->r[24] + (uint32_t)1740)); { uint32_t ea = (c->r[24] + (uint32_t)1740); psq_load(c, ea, 1, 1, 0); }
	/* 801C0B30 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0B34 F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0B34u, (c->r[3] + (uint32_t)8));
	/* 801C0B38 4802AFD9 */ c->lr = 0x801C0B3Cu; ddInline_801EBB10(c);
	/* 801C0B3C C04100DC */ WATCH_LOAD(0x801C0B3Cu, (c->r[1] + (uint32_t)220)); { uint32_t ea = (c->r[1] + (uint32_t)220); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0B40 38610038 */ c->r[3] = c->r[1] + (uint32_t)56;
	/* 801C0B44 C02100EC */ WATCH_LOAD(0x801C0B44u, (c->r[1] + (uint32_t)236)); { uint32_t ea = (c->r[1] + (uint32_t)236); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0B48 3881005C */ c->r[4] = c->r[1] + (uint32_t)92;
	/* 801C0B4C C00100FC */ WATCH_LOAD(0x801C0B4Cu, (c->r[1] + (uint32_t)252)); { uint32_t ea = (c->r[1] + (uint32_t)252); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B50 38A10044 */ c->r[5] = c->r[1] + (uint32_t)68;
	/* 801C0B54 D0410038 */ { uint32_t ea = (c->r[1] + (uint32_t)56); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0B54u, (c->r[1] + (uint32_t)56));
	/* 801C0B58 D021003C */ { uint32_t ea = (c->r[1] + (uint32_t)60); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0B58u, (c->r[1] + (uint32_t)60));
	/* 801C0B5C D0010040 */ { uint32_t ea = (c->r[1] + (uint32_t)64); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0B5Cu, (c->r[1] + (uint32_t)64));
	/* 801C0B60 4BEE99A5 */ c->lr = 0x801C0B64u; ddInline_800AA504(c);
	/* 801C0B64 38610044 */ c->r[3] = c->r[1] + (uint32_t)68;
	/* 801C0B68 4802AFA9 */ c->lr = 0x801C0B6Cu; ddInline_801EBB10(c);
	/* 801C0B6C E0210044 */ WATCH_LOAD(0x801C0B6Cu, (c->r[1] + (uint32_t)68)); { uint32_t ea = (c->r[1] + (uint32_t)68); slp(c,ea,1,0); }
	/* 801C0B70 C001004C */ WATCH_LOAD(0x801C0B70u, (c->r[1] + (uint32_t)76)); { uint32_t ea = (c->r[1] + (uint32_t)76); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0B74 F0380724 */ { uint32_t ea = (c->r[24] + (uint32_t)1828); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801C0B74u, (c->r[24] + (uint32_t)1828));
	/* 801C0B78 D018072C */ { uint32_t ea = (c->r[24] + (uint32_t)1836); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0B78u, (c->r[24] + (uint32_t)1836));
	/* 801C0B7C 4800002C */ goto L_801C0BA8;
L_801C0B80:
	/* 801C0B80 3B190724 */ c->r[24] = c->r[25] + (uint32_t)1828;
	/* 801C0B84 7F1AC214 */ { uint32_t x = c->r[26], y = c->r[24], r = x + y; c->r[24] = r; }
	/* 801C0B88 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0B8C 4802AF85 */ c->lr = 0x801C0B90u; ddInline_801EBB10(c);
	/* 801C0B90 E0180000 */ WATCH_LOAD(0x801C0B90u, c->r[24]); { uint32_t ea = c->r[24]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0B94 10000050 */ { double v0 = -c->f[0].d, v1 = -c->ps1[0]; c->f[0].d = v0; c->ps1[0] = v1; }
	/* 801C0B98 F0180000 */ { uint32_t ea = c->r[24]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0B98u, c->r[24]);
	/* 801C0B9C C0180008 */ WATCH_LOAD(0x801C0B9Cu, (c->r[24] + (uint32_t)8)); { uint32_t ea = (c->r[24] + (uint32_t)8); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0BA0 FC000050 */ c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
	/* 801C0BA4 D0180008 */ { uint32_t ea = (c->r[24] + (uint32_t)8); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0BA4u, (c->r[24] + (uint32_t)8));
L_801C0BA8:
	/* 801C0BA8 C04100B0 */ WATCH_LOAD(0x801C0BA8u, (c->r[1] + (uint32_t)176)); { uint32_t ea = (c->r[1] + (uint32_t)176); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0BAC 7C7ACA14 */ { uint32_t x = c->r[26], y = c->r[25], r = x + y; c->r[3] = r; }
	/* 801C0BB0 C02100C0 */ WATCH_LOAD(0x801C0BB0u, (c->r[1] + (uint32_t)192)); { uint32_t ea = (c->r[1] + (uint32_t)192); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0BB4 3B2306C4 */ c->r[25] = c->r[3] + (uint32_t)1732;
	/* 801C0BB8 C00100D0 */ WATCH_LOAD(0x801C0BB8u, (c->r[1] + (uint32_t)208)); { uint32_t ea = (c->r[1] + (uint32_t)208); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0BBC 3B030724 */ c->r[24] = c->r[3] + (uint32_t)1828;
	/* 801C0BC0 D0410068 */ { uint32_t ea = (c->r[1] + (uint32_t)104); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0BC0u, (c->r[1] + (uint32_t)104));
	/* 801C0BC4 3AE306F4 */ c->r[23] = c->r[3] + (uint32_t)1780;
	/* 801C0BC8 578813BA */ c->r[8] = ROTL(c->r[28], 2) & 0x3FFFCu;
	/* 801C0BCC 57A013BA */ c->r[0] = ROTL(c->r[29], 2) & 0x3FFFCu;
	/* 801C0BD0 D021006C */ { uint32_t ea = (c->r[1] + (uint32_t)108); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0BD0u, (c->r[1] + (uint32_t)108));
	/* 801C0BD4 7F43D378 */ c->r[3] = c->r[26];
	/* 801C0BD8 7F24CB78 */ c->r[4] = c->r[25];
	/* 801C0BDC 7F06C378 */ c->r[6] = c->r[24];
	/* 801C0BE0 D0010070 */ { uint32_t ea = (c->r[1] + (uint32_t)112); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0BE0u, (c->r[1] + (uint32_t)112));
	/* 801C0BE4 7EE7BB78 */ c->r[7] = c->r[23];
	/* 801C0BE8 38A10068 */ c->r[5] = c->r[1] + (uint32_t)104;
	/* 801C0BEC 813A00EC */ WATCH_LOAD(0x801C0BECu, (c->r[26] + (uint32_t)236)); c->r[9] = LD32((c->r[26] + (uint32_t)236));
	/* 801C0BF0 815A04E0 */ WATCH_LOAD(0x801C0BF0u, (c->r[26] + (uint32_t)1248)); c->r[10] = LD32((c->r[26] + (uint32_t)1248));
	/* 801C0BF4 39290044 */ c->r[9] = c->r[9] + (uint32_t)68;
	/* 801C0BF8 7C29442E */ WATCH_LOAD(0x801C0BF8u, (c->r[9] + c->r[8])); { uint32_t ea = (c->r[9] + c->r[8]); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0BFC C04A00A8 */ WATCH_LOAD(0x801C0BFCu, (c->r[10] + (uint32_t)168)); { uint32_t ea = (c->r[10] + (uint32_t)168); double v = ddRead111(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0C00 7C09042E */ WATCH_LOAD(0x801C0C00u, (c->r[9] + c->r[0])); { uint32_t ea = (c->r[9] + c->r[0]); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C04 EC2100B2 */ { double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801C0C08 EC4000B2 */ { double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801C0C0C 4BFFFB49 */ c->lr = 0x801C0C10u; ddInline_801C0754(c);
	/* 801C0C10 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0C14 4BEE988D */ c->lr = 0x801C0C18u; ddInline_800AA4A0(c);
	/* 801C0C18 C002AC90 */ WATCH_LOAD(0x801C0C18u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C1C FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0C20 4082000C */ if ((!CRB(2))) { goto L_801C0C2C; }
	/* 801C0C24 C002ACA0 */ WATCH_LOAD(0x801C0C24u, 0x803d9080u); { double v = -0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C28 D01F072C */ { uint32_t ea = (c->r[31] + (uint32_t)1836); ddWrite111(ea, c->f[0].d); } WATCH_STORE(0x801C0C28u, (c->r[31] + (uint32_t)1836));
L_801C0C2C:
	/* 801C0C2C E0370000 */ WATCH_LOAD(0x801C0C2Cu, c->r[23]); { uint32_t ea = c->r[23]; psq_load(c, ea, 1, 0, 0); }
	/* 801C0C30 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0C34 E0190000 */ WATCH_LOAD(0x801C0C34u, c->r[25]); { uint32_t ea = c->r[25]; psq_load(c, ea, 0, 0, 0); }
	/* 801C0C38 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0C3C F0030000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } WATCH_STORE(0x801C0C3Cu, c->r[3]);
	/* 801C0C40 E0378008 */ WATCH_LOAD(0x801C0C40u, (c->r[23] + (uint32_t)8)); { uint32_t ea = (c->r[23] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
	/* 801C0C44 E0198008 */ WATCH_LOAD(0x801C0C44u, (c->r[25] + (uint32_t)8)); { uint32_t ea = (c->r[25] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801C0C48 10010028 */ { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801C0C4C F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801C0C4Cu, (c->r[3] + (uint32_t)8));
	/* 801C0C50 4BEE9851 */ c->lr = 0x801C0C54u; ddInline_800AA4A0(c);
	/* 801C0C54 C002AC90 */ WATCH_LOAD(0x801C0C54u, 0x803d9070u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C58 FC000800 */ c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
	/* 801C0C5C 4082000C */ if ((!CRB(2))) { goto L_801C0C68; }
	/* 801C0C60 C002AC9C */ WATCH_LOAD(0x801C0C60u, 0x803d907cu); { double v = 0x1.0000000000000p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0C64 D001000C */ { uint32_t ea = (c->r[1] + (uint32_t)12); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0C64u, (c->r[1] + (uint32_t)12));
L_801C0C68:
	/* 801C0C68 38610008 */ c->r[3] = c->r[1] + (uint32_t)8;
	/* 801C0C6C 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C70 4BEE97ED */ c->lr = 0x801C0C74u; ddInline_800AA45C(c);
	/* 801C0C74 7F03C378 */ c->r[3] = c->r[24];
	/* 801C0C78 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C7C 38A1002C */ c->r[5] = c->r[1] + (uint32_t)44;
	/* 801C0C80 4BEE9885 */ c->lr = 0x801C0C84u; ddInline_800AA504(c);
	/* 801C0C84 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C0C88 7C641B78 */ c->r[4] = c->r[3];
	/* 801C0C8C 4BEE97D1 */ c->lr = 0x801C0C90u; ddInline_800AA45C(c);
	/* 801C0C90 3861002C */ c->r[3] = c->r[1] + (uint32_t)44;
	/* 801C0C94 38810014 */ c->r[4] = c->r[1] + (uint32_t)20;
	/* 801C0C98 38A10020 */ c->r[5] = c->r[1] + (uint32_t)32;
	/* 801C0C9C 4BEE9869 */ c->lr = 0x801C0CA0u; ddInline_800AA504(c);
	/* 801C0CA0 C1010014 */ WATCH_LOAD(0x801C0CA0u, (c->r[1] + (uint32_t)20)); { uint32_t ea = (c->r[1] + (uint32_t)20); double v = lf32d(ea); c->f[8].d = v; c->ps1[8] = v; }
	/* 801C0CA4 386100D4 */ c->r[3] = c->r[1] + (uint32_t)212;
	/* 801C0CA8 C0E10018 */ WATCH_LOAD(0x801C0CA8u, (c->r[1] + (uint32_t)24)); { uint32_t ea = (c->r[1] + (uint32_t)24); double v = lf32d(ea); c->f[7].d = v; c->ps1[7] = v; }
	/* 801C0CAC 7C651B78 */ c->r[5] = c->r[3];
	/* 801C0CB0 C0C1001C */ WATCH_LOAD(0x801C0CB0u, (c->r[1] + (uint32_t)28)); { uint32_t ea = (c->r[1] + (uint32_t)28); double v = lf32d(ea); c->f[6].d = v; c->ps1[6] = v; }
	/* 801C0CB4 38810074 */ c->r[4] = c->r[1] + (uint32_t)116;
	/* 801C0CB8 C0A10020 */ WATCH_LOAD(0x801C0CB8u, (c->r[1] + (uint32_t)32)); { uint32_t ea = (c->r[1] + (uint32_t)32); double v = lf32d(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 801C0CBC C0810024 */ WATCH_LOAD(0x801C0CBCu, (c->r[1] + (uint32_t)36)); { uint32_t ea = (c->r[1] + (uint32_t)36); double v = lf32d(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801C0CC0 C0610028 */ WATCH_LOAD(0x801C0CC0u, (c->r[1] + (uint32_t)40)); { uint32_t ea = (c->r[1] + (uint32_t)40); double v = lf32d(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 801C0CC4 C041002C */ WATCH_LOAD(0x801C0CC4u, (c->r[1] + (uint32_t)44)); { uint32_t ea = (c->r[1] + (uint32_t)44); double v = lf32d(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 801C0CC8 C0210030 */ WATCH_LOAD(0x801C0CC8u, (c->r[1] + (uint32_t)48)); { uint32_t ea = (c->r[1] + (uint32_t)48); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 801C0CCC C0010034 */ WATCH_LOAD(0x801C0CCCu, (c->r[1] + (uint32_t)52)); { uint32_t ea = (c->r[1] + (uint32_t)52); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0CD0 D10100D4 */ { uint32_t ea = (c->r[1] + (uint32_t)212); sf32d(ea, c->f[8].d); } WATCH_STORE(0x801C0CD0u, (c->r[1] + (uint32_t)212));
	/* 801C0CD4 D0E100E4 */ { uint32_t ea = (c->r[1] + (uint32_t)228); sf32d(ea, c->f[7].d); } WATCH_STORE(0x801C0CD4u, (c->r[1] + (uint32_t)228));
	/* 801C0CD8 D0C100F4 */ { uint32_t ea = (c->r[1] + (uint32_t)244); sf32d(ea, c->f[6].d); } WATCH_STORE(0x801C0CD8u, (c->r[1] + (uint32_t)244));
	/* 801C0CDC D0A100D8 */ { uint32_t ea = (c->r[1] + (uint32_t)216); sf32d(ea, c->f[5].d); } WATCH_STORE(0x801C0CDCu, (c->r[1] + (uint32_t)216));
	/* 801C0CE0 D08100E8 */ { uint32_t ea = (c->r[1] + (uint32_t)232); sf32d(ea, c->f[4].d); } WATCH_STORE(0x801C0CE0u, (c->r[1] + (uint32_t)232));
	/* 801C0CE4 D06100F8 */ { uint32_t ea = (c->r[1] + (uint32_t)248); sf32d(ea, c->f[3].d); } WATCH_STORE(0x801C0CE4u, (c->r[1] + (uint32_t)248));
	/* 801C0CE8 D04100DC */ { uint32_t ea = (c->r[1] + (uint32_t)220); sf32d(ea, c->f[2].d); } WATCH_STORE(0x801C0CE8u, (c->r[1] + (uint32_t)220));
	/* 801C0CEC D02100EC */ { uint32_t ea = (c->r[1] + (uint32_t)236); sf32d(ea, c->f[1].d); } WATCH_STORE(0x801C0CECu, (c->r[1] + (uint32_t)236));
	/* 801C0CF0 D00100FC */ { uint32_t ea = (c->r[1] + (uint32_t)252); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0CF0u, (c->r[1] + (uint32_t)252));
	/* 801C0CF4 C01F06C4 */ WATCH_LOAD(0x801C0CF4u, (c->r[31] + (uint32_t)1732)); { uint32_t ea = (c->r[31] + (uint32_t)1732); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0CF8 D00100E0 */ { uint32_t ea = (c->r[1] + (uint32_t)224); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0CF8u, (c->r[1] + (uint32_t)224));
	/* 801C0CFC C01F06C8 */ WATCH_LOAD(0x801C0CFCu, (c->r[31] + (uint32_t)1736)); { uint32_t ea = (c->r[31] + (uint32_t)1736); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0D00 D00100F0 */ { uint32_t ea = (c->r[1] + (uint32_t)240); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0D00u, (c->r[1] + (uint32_t)240));
	/* 801C0D04 C01F06CC */ WATCH_LOAD(0x801C0D04u, (c->r[31] + (uint32_t)1740)); { uint32_t ea = (c->r[31] + (uint32_t)1740); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801C0D08 D0010100 */ { uint32_t ea = (c->r[1] + (uint32_t)256); sf32d(ea, c->f[0].d); } WATCH_STORE(0x801C0D08u, (c->r[1] + (uint32_t)256));
    // ddInlineLimb owns a fresh register context. On return the only
    // live outputs here are joint 2 and its mirrored current matrix.
    composeJoint133(0x80807e00u-304+212,0x80807e00u-304+116,0x80803060u);
    __builtin_memcpy(neckRam+0x4700,neckRam+0x3060,48);
}
DDI void ddCompose134(float result[12],const float along[3],const float up[3],
                    const float side[3],const float origin[3],const float scale[3]){
    // composeJoint133 specialized for a diagonal scale. Do not drop zero
    // products: they set the sign of zero on mirrored joints.
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++){
        double a=along[i],b=up[i],c=side[i],t=origin[i];
        #pragma GCC unroll 4
        for(unsigned j=0;j<4;j++){
            float v=(float)((j==0?scale[0]:0.)*a);
            v=(float)ddfma(j==1?scale[1]:0.,b,v);
            v=(float)ddfma(j==2?scale[2]:0.,c,v);
            if(j>=2)v=(float)ddfma(j==3?1.:0.,t,v);
            result[4*i+j]=v;
        }
    }
}
// PAL 801C0D58 on ordinary inputs. Solver controls and model selection
// have already been checked by the actor. Read host matrices directly.
// Keep the paired-single round points including the signs after rounding.
DDI double ddLenSq134(const float a[3]){
    double x=a[0],y=a[1],z=a[2];
    double xz=(float)ddfma(z,z,(float)(x*x));
    return (float)(xz+(float)(y*y));
}
DDI double ddInv134(double q){
    double r=1./sqrt(q);
    double corr=(float)-ddfma((float)(r*r),q,-3.);
    return (float)(corr*(float)(r*0.5));
}
DDI int ddNormalize134(float a[3]){
    double q=ddLenSq134(a);
    if(!(q>0.))return 0;
    double inv=ddInv134(q);
    for(unsigned k=0;k<3;k++)a[k]=(float)(a[k]*inv);
    return 1;
}
DDI int ddZero134(const float a[3]){
    double q=ddLenSq134(a);
    return q==0.||(float)(q*ddInv134(q))==0.f;
}
DDI void ddCross134(float out[3],const float a[3],const float b[3]){
    double x=a[0],y=a[1],z=a[2],u=b[0],v=b[1],w=b[2];
    out[0]=(float)ddfma(y,w,-(float)(v*z));
    out[1]=-(float)ddfma(x,w,-(float)(u*z));
    out[2]=-(float)ddfma(y,u,-(float)(v*x));
}
DDI float ddScale134(const float *column){
    // 80235F3C rounds the initial reciprocal itself, unlike PSVECNormalize.
    double x=column[0],y=column[4],z=column[8];
    double xy=(float)ddfma(x,x,(float)(y*y));
    double q=(float)ddfma(z,z,xy);
    if(q<=0.)return (float)q;
    double r=(float)(1./sqrt(q));
    double corr=(float)-ddfma(q,(float)(r*r),-3.);
    return (float)(q*(float)((float)(0.5*r)*corr));
}
static __attribute__((noinline)) int ddMid134(DDLimbChain *st,const DDLimbInput *in,float out[12]){
    float bend[3],along[3],side[3],up[3],scale[3],result[12];
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++){
        scale[i]=ddScale134(in->input+i);
        double delta=(float)((double)st->intermediate[i]-st->root[i]);
        bend[i]=(float)(-(double)st->bend[i]+delta);
        along[i]=(float)((double)in->target[3+4*i]-st->intermediate[i]);
    }
    // Degenerate normalizations are handled by the original solver.
    // No state or matrix is published before all three have succeeded.
    if(!ddNormalize134(bend))return 0;
    if(ddZero134(bend))bend[2]=-1.f;
    if(ddZero134(along))along[1]=1.f;
    if(!ddNormalize134(along))return 0;
    ddCross134(side,bend,along);
    if(!ddNormalize134(side))return 0;
    ddCross134(up,side,along);
    ddCompose134(result,along,up,side,st->intermediate,scale);
    __builtin_memcpy(st->bend,bend,12);
    st->valid=1;
    __builtin_memcpy(out,result,48);
    #pragma GCC unroll 12
    for(unsigned i=0;i<12;i++)sf32d(0x80804700u+4*i,result[i]);
    return 1;
}

// PAL 801EBB10 compares squared length directly against 32*FLT_EPSILON.
// Unlike PSVECNormalize the reciprocal seed is rounded before the correction.
DDI void ddUnitRoot134(float a[3]){
    double q=ddLenSq134(a);
    if(q<=0x1p-18)return;
    double r=(float)(1./sqrt(q));
    double corr=(float)-ddfma(q,(float)(r*r),-3.);
    double inv=(float)((float)(0.5*r)*corr);
    for(unsigned i=0;i<3;i++)a[i]=(float)(a[i]*inv);
}
DDI float ddPoint134(double x,double y,double z,double t,double a,double b,double c){
    double xz=(float)ddfma(z,c,(float)(x*a));
    double yt=(float)ddfma(t,1.,(float)(y*b));
    return (float)(xz+yt);
}
// PAL 800A9890 + 800AA04C. Only the local X coordinate is read.
// Do not substitute transpose or distance: the inverse uses rounded cofactors.
DDI int ddLocalRoot134(const float x[3],const float y[3],const float z[3],
                       const float t[3],const float target[3],float *local){
    double u=(float)ddfma(y[1],z[2],-(float)((double)y[2]*z[1]));
    double v=(float)ddfma(y[2],z[0],-(float)((double)y[0]*z[2]));
    double w=(float)ddfma(y[0],z[1],-(float)((double)y[1]*z[0]));
    double det=(float)ddfma(x[1],v,(float)(x[0]*u));
    det=(float)ddfma(x[2],w,det);
    if(det==0.)return 0;
    double r=(float)(1./det);
    if(!__builtin_isfinite(r))return 0;
    r=(float)-ddfma(det,(float)(r*r),-(float)(r+r));
    u=(float)(u*r);v=(float)(v*r);w=(float)(w*r);
    double off=(float)ddfma(v,t[1],(float)(u*t[0]));
    off=(float)-ddfma(w,t[2],off);
    *local=ddPoint134(u,v,w,off,target[0],target[1],target[2]);
    return 1;
}
DDI int ddBasisRoot134(float bend[3],float x[3],float y[3],float z[3]){
    if(ddZero134(bend))bend[2]=-1.f;
    if(ddZero134(x))x[1]=1.f;
    if(!ddNormalize134(x))return 0;
    ddCross134(z,bend,x);
    if(!ddNormalize134(z))return 0;
    ddCross134(y,z,x);
    return 1;
}
// PAL 801C0754. Test all three components before building the target basis.
DDI int ddHinge134(float mid[3],float bend[3],const float base[3],const float target[3],
                    double upper,double lower){
    float x[3],y[3],z[3],reach;
    int same=1;
    for(unsigned i=0;i<3;i++){
        x[i]=(float)((double)target[i]-base[i]);
        if(__builtin_fabsf((float)((double)base[i]-target[i]))>0x1p-18f)same=0;
    }
    if(same){__builtin_memcpy(mid,base,12);return 1;}
    if(!ddBasisRoot134(bend,x,y,z))return 0;
    if(!ddLocalRoot134(x,y,z,base,target,&reach))return 0;
    double dx=upper,dy=0.;
    if(reach<(float)(upper+lower)){
        double square=(float)(upper*upper);
        double numerator=(float)-ddfma(lower,lower,-square);
        numerator=(float)ddfma(reach,reach,numerator);
        dx=(float)(numerator/(float)(2.*reach));
        if(!__builtin_isfinite(dx))return 0;
        double height=(float)(square-(float)(dx*dx));
        if(height>0.)dy=(float)((1./sqrt(height))*height);
        else if(!(height<0.))dy=height;
    }
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++)mid[i]=ddPoint134(x[i],y[i],z[i],base[i],dx,dy,0.);
    return 1;
}
static __attribute__((noinline)) int ddRoot134(DDLimbChain *st,unsigned chain,const DDLimbInput *in,float out[12]){
    // Signed rounding of the cofactor products can differ under directed
    // VFP modes. Dispatch those modes before evaluating any FP operations.
    unsigned fpscr;
    __asm__ volatile("vmrs %0,fpscr":"=r"(fpscr));
    if(fpscr&(3u<<22))return 0;
    float base[3],target[3],bend[3],mid[3],x[3],y[3],z[3],scale[3],result[12];
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++){
        base[i]=in->input[4*i+3];target[i]=in->target[4*i+3];
        bend[i]=in->input[4*i+1];
        scale[i]=ddScale134(in->input+i);
    }
    if(in->hipFlags&4){
        float axis[3],back[3];
        for(unsigned i=0;i<3;i++){
            axis[i]=in->input[4*i+2];
            back[i]=(float)((double)base[i]-target[i]);
        }
        ddUnitRoot134(back);
        ddCross134(bend,axis,back);
        ddUnitRoot134(bend);
    }else{
        ddUnitRoot134(bend);
        for(unsigned i=0;i<3;i++)bend[i]=-bend[i];
    }
    unsigned n=chain<2?2:0;
    double upper=(float)((double)in->lengths[n]*in->hipScale);
    double lower=(float)((double)in->lengths[n+1]*in->hipScale);
    if(!ddHinge134(mid,bend,base,target,upper,lower))return 0;
    for(unsigned i=0;i<3;i++)x[i]=(float)((double)mid[i]-base[i]);
    if(!ddBasisRoot134(bend,x,y,z))return 0;
    ddCompose134(result,x,y,z,base,scale);
    __builtin_memcpy(st->root,base,12);
    __builtin_memcpy(st->intermediate,mid,12);
    __builtin_memcpy(st->bend,bend,12);
    st->valid=1;
    __builtin_memcpy(out,result,48);
    #pragma GCC unroll 12
    for(unsigned i=0;i<12;i++)sf32d(0x80804700u+4*i,result[i]);
    return 1;
}

DDI void ddInline_801EBB10(CPU* c) {
	ENTER(0x801EBB10u);
	/* 801EBB10 E0A30000 */ WATCH_LOAD(0x801EBB10u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
	/* 801EBB14 3C80803D */ c->r[4] = 0x803D0000u;
	/* 801EBB18 C0830008 */ WATCH_LOAD(0x801EBB18u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = ddRead111(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 801EBB1C 38000000 */ c->r[0] = 0x0u;
	/* 801EBB20 10A50172 */ { double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB24 C022B980 */ WATCH_LOAD(0x801EBB24u, 0x803d9d60u); { double v = 0x1.0000000000000p+5f; c->f[1].d = v; c->ps1[1] = v; }
	/* 801EBB28 C0043844 */ WATCH_LOAD(0x801EBB28u, (c->r[4] + (uint32_t)14404)); { uint32_t ea = (c->r[4] + (uint32_t)14404); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB2C 1044293A */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 801EBB30 EC010032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB34 10422954 */ { double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;   }
	/* 801EBB38 FC020040 */ c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
	/* 801EBB3C 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB40 41820078 */ if ((CRB(2))) { goto L_801EBBB8; }
	/* 801EBB44 E0230000 */ WATCH_LOAD(0x801EBB44u, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
	/* 801EBB48 10210072 */ { double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801EBB4C 10A4093A */ { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB50 10A50854 */ { double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;   }
	/* 801EBB54 FC050040 */ c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
	/* 801EBB58 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB5C 41820058 */ if ((CRB(2))) { goto L_801EBBB4; }
	/* 801EBB60 C002B984 */ WATCH_LOAD(0x801EBB60u, 0x803d9d64u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB64 FC050040 */ c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
	/* 801EBB68 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 801EBB6C 4082000C */ if ((!CRB(2))) { goto L_801EBB78; }
	/* 801EBB70 FC602890 */ c->f[3].u = c->f[5].u;
	/* 801EBB74 48000028 */ goto L_801EBB9C;
L_801EBB78:
	/* 801EBB78 FC802834 */ { double v = 1.0 / sqrt(c->f[5].d); if(!__builtin_isfinite(v))bad=1; c->f[4].d = v;   }
	/* 801EBB7C C042B988 */ WATCH_LOAD(0x801EBB7Cu, 0x803d9d68u); { double v = 0x1.0000000000000p-1f; c->f[2].d = v; c->ps1[2] = v; }
	/* 801EBB80 C002B98C */ WATCH_LOAD(0x801EBB80u, 0x803d9d6cu); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 801EBB84 FC802018 */ { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
	/* 801EBB88 EC240132 */ { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 801EBB8C EC420132 */ { double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 801EBB90 EC05007C */ { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB94 EC020032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 801EBB98 FC600090 */ c->f[3].u = c->f[0].u;
L_801EBB9C:
	/* 801EBB9C E0230000 */ WATCH_LOAD(0x801EBB9Cu, c->r[3]); { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
	/* 801EBBA0 E0038008 */ WATCH_LOAD(0x801EBBA0u, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
	/* 801EBBA4 102100D8 */ { double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;   }
	/* 801EBBA8 100000D8 */ { double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;   }
	/* 801EBBAC F0230000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x801EBBACu, c->r[3]);
	/* 801EBBB0 F0038008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } WATCH_STORE(0x801EBBB0u, (c->r[3] + (uint32_t)8));
L_801EBBB4:
	/* 801EBBB4 38000001 */ c->r[0] = 0x1u;
L_801EBBB8:
	/* 801EBBB8 7C030378 */ c->r[3] = c->r[0];
	/* 801EBBBC 4E800020 */ RET();
}
DDI void ddInline_80235F3C(CPU* c) {
 if((c->r[1]-(0x80800000u+0x5000u))>11776u || (c->r[1]&3u)){bad=1;return;}

	ENTER(0x80235F3Cu);
	/* 80235F3C 9421FFF0 */ { uint32_t ea = (c->r[1] + (uint32_t)-16); ss32(ea, c->r[1]); c->r[1] = ea; } WATCH_STORE(0x80235F3Cu, c->r[1]);
	/* 80235F40 7C0802A6 */ c->r[0] = c->lr;
	/* 80235F44 C002C028 */ WATCH_LOAD(0x80235F44u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235F48 90010014 */ ss32((c->r[1] + (uint32_t)20), c->r[0]); WATCH_STORE(0x80235F48u, (c->r[1] + (uint32_t)20));
	/* 80235F4C E0C40000 */ WATCH_LOAD(0x80235F4Cu, c->r[4]); { uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
	/* 80235F50 E0A40008 */ WATCH_LOAD(0x80235F50u, (c->r[4] + (uint32_t)8)); { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
	/* 80235F54 E0840010 */ WATCH_LOAD(0x80235F54u, (c->r[4] + (uint32_t)16)); { uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 4, 0, 0); }
	/* 80235F58 E0640018 */ WATCH_LOAD(0x80235F58u, (c->r[4] + (uint32_t)24)); { uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
	/* 80235F5C E0440020 */ WATCH_LOAD(0x80235F5Cu, (c->r[4] + (uint32_t)32)); { uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
	/* 80235F60 E0240028 */ WATCH_LOAD(0x80235F60u, (c->r[4] + (uint32_t)40)); { uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
	/* 80235F64 F0C30000 */ { uint32_t ea = c->r[3]; psq_store(c, ea, 6, 0, 0); } WATCH_STORE(0x80235F64u, c->r[3]);
	/* 80235F68 F0A30008 */ { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } WATCH_STORE(0x80235F68u, (c->r[3] + (uint32_t)8));
	/* 80235F6C F0830010 */ { uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } WATCH_STORE(0x80235F6Cu, (c->r[3] + (uint32_t)16));
	/* 80235F70 F0630018 */ { uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } WATCH_STORE(0x80235F70u, (c->r[3] + (uint32_t)24));
	/* 80235F74 F0430020 */ { uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } WATCH_STORE(0x80235F74u, (c->r[3] + (uint32_t)32));
	/* 80235F78 F0230028 */ { uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 1, 0, 0); } WATCH_STORE(0x80235F78u, (c->r[3] + (uint32_t)40));
	/* 80235F7C C0230010 */ WATCH_LOAD(0x80235F7Cu, (c->r[3] + (uint32_t)16)); { uint32_t ea = (c->r[3] + (uint32_t)16); double v = ddRead111(ea); c->f[1].d = v; c->ps1[1] = v; }
	/* 80235F80 C0630000 */ WATCH_LOAD(0x80235F80u, c->r[3]); { uint32_t ea = c->r[3]; double v = ddRead111(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 80235F84 EC210072 */ { double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F88 C0430020 */ WATCH_LOAD(0x80235F88u, (c->r[3] + (uint32_t)32)); { uint32_t ea = (c->r[3] + (uint32_t)32); double v = ddRead111(ea); c->f[2].d = v; c->ps1[2] = v; }
	/* 80235F8C EC2308FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F90 EC2208BA */ { double v = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;   }
	/* 80235F94 FC010040 */ c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
	/* 80235F98 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 80235F9C 40820008 */ if ((!CRB(2))) { goto L_80235FA4; }
	/* 80235FA0 48000028 */ goto L_80235FC8;
L_80235FA4:
	/* 80235FA4 FC800834 */ { double v = 1.0 / sqrt(c->f[1].d); if(!__builtin_isfinite(v))bad=1; c->f[4].d = v;   }
	/* 80235FA8 C062C02C */ WATCH_LOAD(0x80235FA8u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[3].d = v; c->ps1[3] = v; }
	/* 80235FAC C002C030 */ WATCH_LOAD(0x80235FACu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FB0 FC802018 */ { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
	/* 80235FB4 EC440132 */ { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FB8 EC630132 */ { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80235FBC EC0100BC */ { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80235FC0 EC030032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80235FC4 EC210032 */ { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
L_80235FC8:
	/* 80235FC8 C0030014 */ WATCH_LOAD(0x80235FC8u, (c->r[3] + (uint32_t)20)); { uint32_t ea = (c->r[3] + (uint32_t)20); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FCC C0830004 */ WATCH_LOAD(0x80235FCCu, (c->r[3] + (uint32_t)4)); { uint32_t ea = (c->r[3] + (uint32_t)4); double v = ddRead111(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 80235FD0 EC400032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FD4 C0630024 */ WATCH_LOAD(0x80235FD4u, (c->r[3] + (uint32_t)36)); { uint32_t ea = (c->r[3] + (uint32_t)36); double v = ddRead111(ea); c->f[3].d = v; c->ps1[3] = v; }
	/* 80235FD8 C002C028 */ WATCH_LOAD(0x80235FD8u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80235FDC EC44113A */ { double v = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FE0 EC4310FA */ { double v = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;   }
	/* 80235FE4 FC020040 */ c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
	/* 80235FE8 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 80235FEC 40820008 */ if ((!CRB(2))) { goto L_80235FF4; }
	/* 80235FF0 48000028 */ goto L_80236018;
L_80235FF4:
	/* 80235FF4 FCA01034 */ { double v = 1.0 / sqrt(c->f[2].d); if(!__builtin_isfinite(v))bad=1; c->f[5].d = v;   }
	/* 80235FF8 C082C02C */ WATCH_LOAD(0x80235FF8u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[4].d = v; c->ps1[4] = v; }
	/* 80235FFC C002C030 */ WATCH_LOAD(0x80235FFCu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80236000 FCA02818 */ { double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v;   }
	/* 80236004 EC650172 */ { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236008 EC840172 */ { double v = (double)(float)(c->f[4].d * c->f[5].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 8023600C EC0200FC */ { double v = (double)(float)(-fma(c->f[2].d, c->f[3].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236010 EC040032 */ { double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236014 EC420032 */ { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
L_80236018:
	/* 80236018 C0030018 */ WATCH_LOAD(0x80236018u, (c->r[3] + (uint32_t)24)); { uint32_t ea = (c->r[3] + (uint32_t)24); double v = ddRead111(ea); c->f[0].d = v; c->ps1[0] = v; }
	/* 8023601C C0A30008 */ WATCH_LOAD(0x8023601Cu, (c->r[3] + (uint32_t)8)); { uint32_t ea = (c->r[3] + (uint32_t)8); double v = ddRead111(ea); c->f[5].d = v; c->ps1[5] = v; }
	/* 80236020 EC600032 */ { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236024 C0830028 */ WATCH_LOAD(0x80236024u, (c->r[3] + (uint32_t)40)); { uint32_t ea = (c->r[3] + (uint32_t)40); double v = ddRead111(ea); c->f[4].d = v; c->ps1[4] = v; }
	/* 80236028 C002C028 */ WATCH_LOAD(0x80236028u, 0x803da408u); { double v = 0x0.0p+0f; c->f[0].d = v; c->ps1[0] = v; }
	/* 8023602C EC65197A */ { double v = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236030 EC64193A */ { double v = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;   }
	/* 80236034 FC030040 */ c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
	/* 80236038 4C401382 */ SET_CRB(2, CRB(0) | CRB(2));
	/* 8023603C 40820008 */ if ((!CRB(2))) { goto L_80236044; }
	/* 80236040 48000028 */ goto L_80236068;
L_80236044:
	/* 80236044 FCC01834 */ { double v = 1.0 / sqrt(c->f[3].d); if(!__builtin_isfinite(v))bad=1; c->f[6].d = v;   }
	/* 80236048 C0A2C02C */ WATCH_LOAD(0x80236048u, 0x803da40cu); { double v = 0x1.0000000000000p-1f; c->f[5].d = v; c->ps1[5] = v; }
	/* 8023604C C002C030 */ WATCH_LOAD(0x8023604Cu, 0x803da410u); { double v = 0x1.8000000000000p+1f; c->f[0].d = v; c->ps1[0] = v; }
	/* 80236050 FCC03018 */ { double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v;   }
	/* 80236054 EC8601B2 */ { double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[4].d = v; c->ps1[4] = v;   }
	/* 80236058 ECA501B2 */ { double v = (double)(float)(c->f[5].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;   }
	/* 8023605C EC03013C */ { double v = (double)(float)(-fma(c->f[3].d, c->f[4].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236060 EC050032 */ { double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
	/* 80236064 EC630032 */ { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;   }
L_80236068:
	/* 80236068 4BE73BE1 */ c->lr = 0x8023606Cu; ddInline_800A9C48(c);
	/* 8023606C 80010014 */ WATCH_LOAD(0x8023606Cu, (c->r[1] + (uint32_t)20)); c->r[0] = sl32((c->r[1] + (uint32_t)20));
	/* 80236070 7C0803A6 */ c->lr = c->r[0];
	/* 80236074 38210010 */ c->r[1] = c->r[1] + (uint32_t)16;
	/* 80236078 4E800020 */ RET();
}

static __attribute__((noinline)) unsigned ddInlineLimb(unsigned chain){
 if(chain>3)return 1;
 CPU c={0};bad=0;c.r[1]=0x80807e00u;c.r[2]=0x803de3e0u;c.r[13]=0x803db240u;c.r[3]=0x80801000u;c.r[4]=0x80802000u;
 c.r[5]=2+4*chain;c.r[6]=5+4*chain;c.r[7]=chain;
 c.r[8]=chain<2?2:0;c.r[9]=c.r[8]+1;ddInline_801C0A28(&c);return bad;
}

#pragma GCC pop_options

// No unaligned float loads or floating-point comparisons during dispatch.
// Keep near-zero and exceptional exponents on the register-preserving path.
static inline unsigned ddLimbWord(const void *p){
 uint32_t x;__builtin_memcpy(&x,p,sizeof x);return x;
}
static inline __attribute__((always_inline)) void lbStage127(unsigned off,const float*q,unsigned count){
#pragma GCC unroll 12
 for(unsigned i=0;i<count;i++){uint32_t t;memcpy(&t,q+i,4);lbStore(off+4*i,t);}}
static inline __attribute__((always_inline)) void lbResult127(unsigned off,float*q,unsigned n){
#pragma GCC unroll 12
 for(unsigned i=0;i<n;i++){uint32_t t=lbLoad(off+4*i);memcpy(q+i,&t,4);}}
static inline int ddLimbRange(const void *p,unsigned count){
 const unsigned char *b=p;
#pragma GCC unroll 4
 for(unsigned j=0;j<count;++j){
  uint32_t x=ddLimbWord(b+j*4)&0x7fffffffu;
  if(x && (x<0x30800000u || x>=0x49800000u))return 0;
 }
 return 1;
}
static inline int ddLimbOrdinary(const DDLimbChain *st,unsigned mid,const DDLimbInput*in){
 _Static_assert(__builtin_offsetof(DDLimbInput,hipFlags)==29*4,"limb input");
 _Static_assert(__builtin_offsetof(DDLimbChain,valid)==9*4,"limb state");
 if(!ddLimbRange(in,29) || (mid&&!ddLimbRange(st,9)))return 0;
 for(unsigned j=0;j<4;++j)if(ddLimbWord(in->lengths+j)<0x3a800000u)return 0;
 if(ddLimbWord(&in->hipScale)<0x3a800000u)return 0;
 // Coincident endpoints can pass through 0/0. Preserve the exceptional
 // algorithm's NaN sign, scratch bytes and VFP flags including signed zero.
 for(unsigned i=3;i<12;i+=4){
  unsigned x=ddLimbWord(in->input+i),y=ddLimbWord(in->target+i);
  if(x!=y && ((x|y)&0x7fffffffu))return 1;
 }
 return 0;
}
int ddLimbActor(DDLimbChain*st,unsigned chain,unsigned mid,const DDLimbInput*in,float out[12]){
 if(!st||!in||!out||chain>=4||mid>1||in->hipFlags>255||(!st->valid&&mid))return 0;
 unsigned jo=2+4*chain+mid,to=5+4*chain,o=12*chain;
 int useInline=ddLimbOrdinary(st,mid,in);
 // The inline and general fallback paths have different directed rounding.
 // Retain the exact J134 inline path for exceptional ordinary root inputs.
 if(useInline&&!mid&&ddRoot134(st,chain,in,out))return 1;
 if(useInline&&mid){
  if(ddMid134(st,in,out))return 1;
  useInline=0;
 }
 stageLimb:

 lbStore(0x10ec,0x80803800u);lbStore(0x14e0,0x80804000u);lbStore(0x2084,0x80802800u);lbStore(0x280c,0x80803000u);
 neckRam[0x380c+2*jo]=0;neckRam[0x380d+2*jo]=2;neckRam[0x380c+2*to]=0;neckRam[0x380d+2*to]=1;
 lbStage127(0x3030,in->target,12);lbStage127(0x3060,in->input,12);lbStage127(0x3844,in->lengths,4);neckRam[0x4070]=(unsigned char)in->hipFlags;lbStage127(0x40a8,&in->hipScale,1);
 if(mid){lbStage127(0x16c4+o,st->root,3);lbStage127(0x16f4+o,st->intermediate,3);lbStage127(0x1724+o,st->bend,3);}
 if(useInline){
  if(ddInlineLimb(chain)){
   // Inputs and chain have not been published. Restore the solver-owned
   // words from those original values before taking the register path.
   useInline=0;goto stageLimb;
  }
 }else if(ddLimbRun(chain,mid))return 0;
 lbResult127(0x16c4+o,st->root,3);lbResult127(0x16f4+o,st->intermediate,3);lbResult127(0x1724+o,st->bend,3);lbResult127(0x3060,out,12);st->valid=1;return 1;
}
int ddLimbEndGeneral(float out[12],const float target[12],const float incoming[12]){
 if(!out||!target||!incoming)return 0;lbFloats(0x5000,target,12);lbFloats(0x5040,incoming,12);
 if(ddLimbEnd())return 0;lbRead(0x50c0,out,12);return 1;
}

/* Wrist/ankle corrective orientation for an active authored joint. Preserve
 * position; remove anchor's nonuniform scales before applying destination
 * scale. No epsilon substitution/normalization; actual reciprocal estimate
 * is selected at build. Controller must independently authorize this callback. */
#include <stdint.h>
#include <string.h>
#include <math.h>
#define DD_LIMB_RS(q) (1.0/sqrt((double)q))
#ifndef DD_LIMB_SEED
#define DD_LIMB_SEED(f) (1.0/(double)(f))
#endif
static float addmul(float a,float b,float c){return(float)((double)a*b+c);}
static float mag(float a,float b,float c){float q=b*b;q=addmul(a,a,q);q=addmul(c,c,q);if(!(q>0.f))return q;
 float s=(float)DD_LIMB_RS(q),e2=s*s,half=.5f*s,cor=(float)(3.-(double)q*e2);return q*(half*cor);}
static void scales(const float*m,float *v){for(unsigned i=0;i<3;i++)v[i]=mag(m[i],m[4+i],m[8+i]);}
int ddLimbEndFast(float out[12],const float target[12],const float incoming[12]){
 if(!out||!target||!incoming)return 0;float a[3],want[3];scales(target,a);scales(incoming,want);
 /* Degenerate or nonfinite joints go to the exact general callback.
  * Do not discard signed-zero details or NaN ordering by shortcutting. */
 for(unsigned j=0;j<3;j++)if(!(a[j]>0.f)||!(want[j]>0.f)||!isfinite(a[j])||!isfinite(want[j]))return 0;
 for(unsigned j=0;j<12;j++)if(target[j]==0.f||!isfinite(target[j]))return 0;
 float cof[3]={a[1]*a[2],a[0]*a[2],a[0]*a[1]};float det=a[0]*cof[0];
 if(!isfinite(det)||det==0.f)return 0;{float y=(float)DD_LIMB_SEED(det);float y2=y*y;float inv=(float)((double)(2.f*y)-(double)det*y2);for(unsigned i=0;i<3;i++)a[i]=cof[i]*inv;}
 for(unsigned r=0;r<3;r++){for(unsigned j=0;j<3;j++){float v=target[4*r+j]*a[j];out[4*r+j]=(v*want[j])+0.f;}out[4*r+3]=target[4*r+3]+0.f;}return 1;
}

/* Certified regular 1P callback decisions. -1 is an unsupported role/state,
 * not a request to approximate it. Inputs are game's live fields; cf tests
 * running original callbacks on all 20 character IDs, ranks and enabled gates. */
#include <stdint.h>
typedef struct{uint32_t id,state,enabled,raceFlag,ghost,ex0,ex1,itemKind,itemActive,itemCompositeCount,hipFlags;}DDLimbRoute;
static inline int ddSuppressJointSolve(unsigned c,unsigned s){
 return !s||(s>=118&&s<=120)||(s>=128&&s<=135&&s!=129&&s!=131)||
        (c==10&&(s==30||s==31||s==91||s==92||s==123||s==124));
}
int ddLimbRoute(const DDLimbRoute*x,unsigned chain,unsigned part,unsigned phase){
 if(!x||x->id<1||x->id>20||chain>=4||part>=3||x->state>151)return -1;
 unsigned s=x->state,c=x->id;
 if(phase||!x->enabled||x->ghost||x->ex0||x->ex1||x->raceFlag==1||ddSuppressJointSolve(c,s))return 0;

 // The two action families release opposite feet. Large actors also
 // change their hand constraint when carrying an item.
 const int l=(s>=49&&s<=51)||s==136,r=(s>=52&&s<=54)||s==137;
 if(chain<2){
  if((s>=69&&s<=76)||(part==2&&(x->hipFlags&4)))return 0;
  if((c==3||c==4||c==11||c==12)&&(chain?l:r))return 0;
  return 1;
 }
 if(c==19||s==129||s==131)return 0;
 if(s==148)return chain==2&&(c==1||c==2||c==5||c==6||c==7||c==8||c==11||c==12||c==17||c==18);
 if(chain==3&&((s>=9&&s<=20)||s==63||s==64||s==126||s==127))return 0;
 if((c==9||c==20)&&!x->itemActive&&(chain==2?l:r))return 0;
 if(chain==3)return !x->itemActive||x->itemKind<=16||(int32_t)x->itemCompositeCount<=1;
 if((c==9||c==15||c==20)&&((s>=58&&s<=60)||s==139))return 0;
 if(c==15&&(s==2||s==4||(s>=55&&s<=57)||s==78||s==80||s==83||s==84||s==112||s==138))return 0;
 return 1;
}

