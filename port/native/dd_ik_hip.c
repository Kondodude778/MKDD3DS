#include <stdint.h>
#include <stdlib.h>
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

uint8_t ddIKMem[0x8000] __attribute__((aligned(16))); // One solver-owned bounded canonical data block.
static int fault;
static int valid(uint32_t a,unsigned n){if(a<0x40||a>sizeof(ddIKMem)-n){fault=1;return 0;}return 1;}
static uint32_t readb(uint32_t a,unsigned n){uint32_t r=0;if(valid(a,n))while(n--)r=(r<<8)|ddIKMem[a++];return r;}
static void writeb(uint32_t a,unsigned n,uint32_t v){if(valid(a,n))while(n){ddIKMem[a+--n]=v;v>>=8;}}
#define LD8(a) readb((a),1)
#define LD16(a) readb((a),2)
#define LDS16(a) ((int16_t)LD16(a))
#define LD32(a) readb((a),4)
#define ST8(a,b) writeb((a),1,(b))
#define ST16(a,b) writeb((a),2,(b))
#define ST32(a,b) writeb((a),4,(b))

#define DDI __attribute__((always_inline)) static inline
DDI uint32_t fbe32(const unsigned char*p){uint32_t v;__builtin_memcpy(&v,__builtin_assume_aligned(p,4),4);return __builtin_bswap32(v);}
DDI void sbe32(unsigned char*p,uint32_t v){v=__builtin_bswap32(v);__builtin_memcpy(__builtin_assume_aligned(p,4),&v,4);}
DDI int dspan(uint32_t q,unsigned n){return (q-(0+64u))<=0x8000u-64u-n&&!(q&3u);}
DDI uint32_t fL32(uint32_t q){if(dspan(q,4))return fbe32(ddIKMem+(q-0));return readb(q,4);}
DDI void fS32(uint32_t q,uint32_t x){if(dspan(q,4)){sbe32(ddIKMem+(q-0),x);return;}writeb(q,4,x);}
#undef LD32
#undef ST32
#define LD32(x) fL32(x)
#define ST32(x,y) fS32(x,y)

DDI float lf32d(uint32_t q){uint32_t bits=fbe32(ddIKMem+(q-0u));float x;__builtin_memcpy(&x,&bits,4);return x;}
DDI void sf32d(uint32_t q,float x){uint32_t t;__builtin_memcpy(&t,&x,4);sbe32(ddIKMem+(q-0u),t);}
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
static void psq_load(CPU*c,uint32_t ea,int fr,int w,int g){if(g){fault=1;return;}c->f[fr].d=LDF32(ea);c->ps1[fr]=w?1.f:LDF32(ea+4);}
static void psq_store(CPU*c,uint32_t ea,int fr,int w,int g){if(g){fault=1;return;}STF32(ea,(float)c->f[fr].d);if(!w)STF32(ea+4,(float)c->ps1[fr]);}

static inline __attribute__((always_inline)) double ddfma(double x,double y,double z){__asm__("vmla.f64 %P0,%P1,%P2":"+w"(z):"w"(x),"w"(y));return z;}
#define fma(x,y,z) ddfma((x),(y),(z))

DDI uint64_t sl64(uint32_t q){uint32_t a=fbe32(ddIKMem+(q-0u)),b=fbe32(ddIKMem+(q-0u)+4);return ((uint64_t)a<<32)|b;}
DDI void ss64(uint32_t q,uint64_t z){sbe32(ddIKMem+(q-0u),z>>32);sbe32(ddIKMem+(q-0u)+4,z);}
DDI uint32_t sl32(uint32_t q){return fbe32(ddIKMem+(q-0u));}
DDI void ss32(uint32_t q,uint32_t z){sbe32(ddIKMem+(q-0u),z);}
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
static void fn_800A9714(CPU*);

static void fn_800A9890(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_801EBB10(CPU*);
static void fn_801EBC70(CPU*);
static void fn_8020B4D8(CPU*);
static void fn_80225848(CPU*);
static void fn_80225894(CPU*);
static void fn_8022592C(CPU*);
static void fn_8023AA34(CPU*);
static void fn_8023B008(CPU*);
static void fn_802B12AC(CPU*);
static void fn_802B1430(CPU*);
static void fn_802B169C(CPU*);
static void fn_800A9714(CPU* c) {
if(dspan(c->r[3],48)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2];

pd0_0=pd0_1=0x0.0p+0;
pd1_0=pd1_1=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)8); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } 
{ double v0 = pd0_0, v1 = pd1_1; pd2_0 = v0; pd2_1 = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } 
{ double v0 = pd1_1, v1 = pd0_0; pd1_0 = v0; pd1_1 = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)32); sf32d(ea,(float)pd0_0);sf32d(ea+4,(float)pd0_1); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); sf32d(ea,(float)pd2_0);sf32d(ea+4,(float)pd2_1); } 
{ uint32_t ea = c->r[3]; sf32d(ea,(float)pd1_0);sf32d(ea+4,(float)pd1_1); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); sf32d(ea,(float)pd1_0);sf32d(ea+4,(float)pd1_1); } 
{c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;return;}
}

c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = c->f[0].d, v1 = c->ps1[1]; c->f[2].d = v0; c->ps1[2] = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = c->ps1[1], v1 = c->f[0].d; c->f[1].d = v0; c->ps1[1] = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 1, 0, 0); } 
RET();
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
static void fn_800A9890(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
{ double v0 = c->ps1[1], v1 = c->f[0].d; c->f[6].d = v0; c->ps1[6] = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 1, 0); }
{ double v0 = c->ps1[3], v1 = c->f[2].d; c->f[7].d = v0; c->ps1[7] = v1; }
{ uint32_t ea = (c->r[3] + (uint32_t)36); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[6].d), v1 = (double)(float)(c->ps1[3] * c->ps1[6]); c->f[11].d = v0; c->ps1[11] = v1;   }
{ double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->ps1[7]); c->f[13].d = v0; c->ps1[13] = v1;   }
{ double v0 = c->ps1[5], v1 = c->f[4].d; c->f[8].d = v0; c->ps1[8] = v1; }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[7].d, -c->f[11].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[7], -c->ps1[11])); c->f[11].d = v0; c->ps1[11] = v1;   }
{ double v0 = (double)(float)(c->f[1].d * c->f[8].d), v1 = (double)(float)(c->ps1[1] * c->ps1[8]); c->f[12].d = v0; c->ps1[12] = v1;   }
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[8].d, -c->f[13].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[8], -c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;   }
{ double v0 = (double)(float)(c->f[3].d * c->f[4].d), v1 = (double)(float)(c->ps1[3] * c->ps1[4]); c->f[10].d = v0; c->ps1[10] = v1;   }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[6].d, -c->f[12].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[6], -c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->ps1[5]); c->f[9].d = v0; c->ps1[9] = v1;   }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[8].d = v0; c->ps1[8] = v1;   }
{ double v0 = (double)(float)(c->f[6].d - c->f[6].d), v1 = (double)(float)(c->ps1[6] - c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;   }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[5].d, -c->f[10].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[5], -c->ps1[10])); c->f[10].d = v0; c->ps1[10] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[13].d), v1 = (double)(float)(c->ps1[0] * c->ps1[13]); c->f[7].d = v0; c->ps1[7] = v1;   }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[4].d, -c->f[9].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[4], -c->ps1[9])); c->f[9].d = v0; c->ps1[9] = v1;   }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[12].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[12], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[8].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[8])); c->f[8].d = v0; c->ps1[8] = v1;   }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[11].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[11], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
c->cr[0] = FCMP(c->f[7].d, c->f[6].d);
if ((!CRB(2))) { goto L_800A9904; }
c->r[3] = 0x0u;
RET();
L_800A9904:
{ double v = (double)(float)(1.0 / c->f[7].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v0 = (double)(float)(c->f[0].d + c->f[0].d), v1 = (double)(float)(c->ps1[0] + c->ps1[0]); c->f[6].d = v0; c->ps1[6] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[5].d = v0; c->ps1[5] = v1;   }
{ double v0 = (double)(float)(-fma(c->f[7].d, c->f[5].d, -c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[7], c->ps1[5], -c->ps1[6])); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[13].d * c->f[0].d), v1 = (double)(float)(c->ps1[13] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v0 = (double)(float)(c->f[12].d * c->f[0].d), v1 = (double)(float)(c->ps1[12] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[11].d * c->f[0].d), v1 = (double)(float)(c->ps1[11] * c->f[0].d); c->f[11].d = v0; c->ps1[11] = v1;   }
{ double v0 = c->f[13].d, v1 = c->f[12].d; c->f[5].d = v0; c->ps1[5] = v1; }
{ double v0 = (double)(float)(c->f[10].d * c->f[0].d), v1 = (double)(float)(c->ps1[10] * c->f[0].d); c->f[10].d = v0; c->ps1[10] = v1;   }
{ double v0 = c->ps1[13], v1 = c->ps1[12]; c->f[4].d = v0; c->ps1[4] = v1; }
{ double v0 = (double)(float)(c->f[9].d * c->f[0].d), v1 = (double)(float)(c->ps1[9] * c->f[0].d); c->f[9].d = v0; c->ps1[9] = v1;   }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(c->f[13].d * c->f[1].d), v1 = (double)(float)(c->ps1[13] * c->ps1[1]); c->f[6].d = v0; c->ps1[6] = v1;   }
{ uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->f[0].d); c->f[8].d = v0; c->ps1[8] = v1;   }
{ double v0 = (double)(float)(fma(c->f[12].d, c->f[2].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[12], c->ps1[2], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
{ uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 10, 1, 0); } 
{ double v0 = (double)(float)(-fma(c->f[11].d, c->f[3].d, c->f[6].d)), v1 = (double)(float)(-fma(c->ps1[11], c->ps1[3], c->ps1[6])); c->f[6].d = v0; c->ps1[6] = v1;   }
{ uint32_t ea = (c->r[4] + (uint32_t)36); psq_store(c, ea, 9, 1, 0); } 
{ double v0 = (double)(float)(c->f[10].d * c->f[1].d), v1 = (double)(float)(c->ps1[10] * c->ps1[1]); c->f[7].d = v0; c->ps1[7] = v1;   }
{ double v0 = c->f[11].d, v1 = c->f[6].d; c->f[5].d = v0; c->ps1[5] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 8, 1, 0); } 
{ double v0 = c->ps1[11], v1 = c->ps1[6]; c->f[4].d = v0; c->ps1[4] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[9].d, c->f[2].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[2], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
{ uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(-fma(c->f[8].d, c->f[3].d, c->f[7].d)), v1 = (double)(float)(-fma(c->ps1[8], c->ps1[3], c->ps1[7])); c->f[7].d = v0; c->ps1[7] = v1;   }
c->r[3] = 0x1u;
{ uint32_t ea = (c->r[4] + (uint32_t)44); psq_store(c, ea, 7, 1, 0); } 
RET();
}
static void fn_800AA4A0(CPU* c) {
if(dspan(c->r[3],12)){double pd0_0=c->f[0].d,pd0_1=c->ps1[0],pd1_0=c->f[1].d,pd1_1=c->ps1[1],pd2_0=c->f[2].d,pd2_1=c->ps1[2],pd3_0=c->f[3].d,pd3_1=c->ps1[3],pd4_0=c->f[4].d,pd4_1=c->ps1[4];

pd4_0=pd4_1=0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; pd0_0=lf32d(ea);pd0_1=lf32d(ea+4); }
{ double v0 = (double)(float)(pd0_0 * pd0_0), v1 = (double)(float)(pd0_1 * pd0_1); pd0_0 = v0; pd0_1 = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = lf32d(ea); pd1_0 = v; pd1_1 = v; }
{ double v = (double)(float)(pd4_0 - pd4_0); pd2_0 = v; pd2_1 = v;   }
{ double v0 = (double)(float)(fma(pd1_0, pd1_0, pd0_0)), v1 = (double)(float)(fma(pd1_1, pd1_1, pd0_1)); pd1_0 = v0; pd1_1 = v1;   }
{ double v0 = (double)(float)(pd1_0 + pd0_1), v1 = (double)(float)(pd0_1); pd1_0 = v0; pd1_1 = v1;   }
c->cr[0] = FCMP(pd1_0, pd2_0);
if ((CRB(2))) { goto LF_800AA4E0; }
{ double v = ddCamGekkoSeed(pd1_0); pd0_0 = v;   }
pd3_0=pd3_1=0x1.8000000000000p+1;
{ double v = (double)(float)(pd0_0 * pd0_0); pd2_0 = v; pd2_1 = v;   }
{ double v = (double)(float)(pd0_0 * pd4_0); pd0_0 = v; pd0_1 = v;   }
{ double v = (double)(float)(-fma(pd2_0, pd1_0, -pd3_0)); pd2_0 = v; pd2_1 = v;   }
{ double v = (double)(float)(pd2_0 * pd0_0); pd0_0 = v; pd0_1 = v;   }
{ double v = (double)(float)(pd1_0 * pd0_0); pd1_0 = v; pd1_1 = v;   }
LF_800AA4E0:
{c->f[0].d=pd0_0;c->ps1[0]=pd0_1;c->f[1].d=pd1_0;c->ps1[1]=pd1_1;c->f[2].d=pd2_0;c->ps1[2]=pd2_1;c->f[3].d=pd3_0;c->ps1[3]=pd3_1;c->f[4].d=pd4_0;c->ps1[4]=pd4_1;return;}
}

c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;   }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = ddCamGekkoSeed(c->f[1].d); c->f[0].d = v;   }
c->f[3].d=c->ps1[3]=0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(-fma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
L_800AA4E0:
RET();
}
static void fn_801EBB10(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[0] = 0x0u;
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;   }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;   }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB8; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;   }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;   }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EBB78; }
c->f[3].u = c->f[5].u;
goto L_801EBB9C;
L_801EBB78:
{ double v = ddCamGekkoSeed(c->f[5].d); c->f[4].d = v;   }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
c->f[3].u = c->f[0].u;
L_801EBB9C:
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBBB4:
c->r[0] = 0x1u;
L_801EBBB8:
c->r[3] = c->r[0];
RET();
}
static void fn_801EBC70(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7cb0u,0x7d00u);c->r[1]=0x7cb0u;}
c->r[0] = c->lr;
ss32((0x7cb0u + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (0x7cb0u + (uint32_t)64); ss64(ea, c->f[31].u); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)72); ssp(c,ea,31,0); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)48); ss64(ea, c->f[30].u); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)56); ssp(c,ea,30,0); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)32); ss64(ea, c->f[29].u); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)40); ssp(c,ea,29,0); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)16); ss64(ea, c->f[28].u); } 
{ uint32_t ea = (0x7cb0u + (uint32_t)24); ssp(c,ea,28,0); } 
ss32((0x7cb0u + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->f[31].u = c->f[1].u;
c->lr = 0x801EBCACu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
if ((!CRB(1))) { goto L_801EBD70; }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;   }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;   }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBD54; }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;   }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;   }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBD54; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EBD18; }
c->f[29].u = c->f[4].u;
goto L_801EBD3C;
L_801EBD18:
{ double v = ddCamGekkoSeed(c->f[4].d); c->f[3].d = v;   }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
c->f[29].u = c->f[0].u;
L_801EBD3C:
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBD54:
c->f[30].u = c->f[31].u;
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBD70:
{ uint32_t ea = (0x7cb0u + (uint32_t)72); slp(c,ea,31,0); }
{ uint32_t ea = (0x7cb0u + (uint32_t)64); c->f[31].u = sl64(ea); }
{ uint32_t ea = (0x7cb0u + (uint32_t)56); slp(c,ea,30,0); }
{ uint32_t ea = (0x7cb0u + (uint32_t)48); c->f[30].u = sl64(ea); }
{ uint32_t ea = (0x7cb0u + (uint32_t)40); slp(c,ea,29,0); }
{ uint32_t ea = (0x7cb0u + (uint32_t)32); c->f[29].u = sl64(ea); }
{ uint32_t ea = (0x7cb0u + (uint32_t)24); slp(c,ea,28,0); }
{ uint32_t ea = (0x7cb0u + (uint32_t)16); c->f[28].u = sl64(ea); }
c->r[0] = sl32((0x7cb0u + (uint32_t)84));
c->r[31] = sl32((0x7cb0u + (uint32_t)12));
c->lr = c->r[0];
c->r[1]=0x7d00u;
RET();
}
static void fn_8020B4D8(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7d50u,0x7d60u);c->r[1]=0x7d50u;}
c->r[0] = c->lr;
c->r[4] = c->r[3];
ss32((0x7d50u + (uint32_t)20), c->r[0]); 
ss32((0x7d50u + (uint32_t)12), c->r[31]); 
c->r[31] = 0x0u;
c->r[0]=LD32(0x100);
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8020B514; }
c->r[3] = c->r[0];
c->lr = 0x8020B504u; fn_802B169C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8020B518; }
c->r[31] = 0x1u;
goto L_8020B518;
L_8020B514:
c->r[31] = 0x1u;
L_8020B518:
c->r[0] = sl32((0x7d50u + (uint32_t)20));
c->r[3] = c->r[31] & 0xFFu;
c->r[31] = sl32((0x7d50u + (uint32_t)12));
c->lr = c->r[0];
c->r[1]=0x7d60u;
RET();
}
static void fn_80225848(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7d50u,0x7d60u);c->r[1]=0x7d50u;}
c->r[0] = c->lr;
ss32((0x7d50u + (uint32_t)20), c->r[0]); 
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[5]=LD32(0x104);
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)104));
c->r[3] = c->r[4];
{ uint32_t ea = (c->r[5] + (uint32_t)96); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->lr = 0x80225884u; fn_801EBB10(c);
c->r[0] = sl32((0x7d50u + (uint32_t)20));
c->lr = c->r[0];
c->r[1]=0x7d60u;
RET();
}
static void fn_80225894(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7d50u,0x7d60u);c->r[1]=0x7d50u;}
c->r[0] = c->lr;
ss32((0x7d50u + (uint32_t)20), c->r[0]); 
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[5]=LD32(0x104);
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)104));
c->r[3] = c->r[4];
{ uint32_t ea = (c->r[5] + (uint32_t)100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)84); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->lr = 0x802258D0u; fn_801EBB10(c);
c->r[0] = sl32((0x7d50u + (uint32_t)20));
c->lr = c->r[0];
c->r[1]=0x7d60u;
RET();
}
static void fn_8022592C(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7cf0u,0x7d00u);c->r[1]=0x7cf0u;}
c->r[0] = c->lr;
c->r[5] = c->r[4];
ss32((0x7cf0u + (uint32_t)20), c->r[0]); 
c->r[0] = c->r[3];
c->r[4] = c->r[0];
c->r[3]=LD32(0x100);
c->lr = 0x8022594Cu; fn_802B12AC(c);
c->r[0] = sl32((0x7cf0u + (uint32_t)20));
c->lr = c->r[0];
c->r[1]=0x7d00u;
RET();
}
static void fn_8023AA34(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7d60u,0x7f00u);c->r[1]=0x7d60u;}
c->r[0] = c->lr;
ss32((0x7d60u + (uint32_t)420), c->r[0]); 
// All 11 FP/paired slots + r30/31 were exactly +0/zero in the private freshly cleared CPU.
 // The original consecutive big-endian stores are 184 zero bytes, including the volatile scratch result.
 __builtin_memset(ddIKMem+0x7e48,0,184); /* ddNormalEntry153 */
c->r[0] = LD8((c->r[3] + (uint32_t)112));
c->r[30] = c->r[3];
{ uint32_t ea = (c->r[4] + (uint32_t)44); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[31] = c->r[4];
{ uint32_t ea = (c->r[4] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (0x7d60u + (uint32_t)120); sf32d(ea, c->f[1].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)116); sf32d(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)124); sf32d(ea, c->f[2].d); } 
if ((!CRB(2))) { goto L_8023AADC; }
c->r[3] = c->r[30] + (uint32_t)4;
c->lr = 0x8023AAD0u; fn_800A9714(c);
c->r[0] = LD8((c->r[30] + (uint32_t)112));
c->r[0] = c->r[0] | 0x1u;
ST8((c->r[30] + (uint32_t)112), c->r[0]); 
L_8023AADC:
c->r[3] = LD32((c->r[30] + (uint32_t)52));
c->lr = 0x8023AAE4u; fn_8020B4D8(c);
c->r[0] = LD8((c->r[30] + (uint32_t)56));
c->r[3] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], c->r[3]);
if ((!CRB(2))) { goto L_8023AEE8; }
c->r[3] = c->r[30] + (uint32_t)228;
c->lr = 0x8023AAFCu; fn_800AA4A0(c);
c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
c->r[3] = c->r[30] + (uint32_t)204;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = LD32((c->r[30] + (uint32_t)60));
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[21].d = v; c->ps1[21] = v;   }
c->lr = 0x8023AB2Cu; fn_800AA4A0(c);
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
c->f[3].d=c->ps1[3]=0x1.47ae140000000p-7;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(fma(c->f[3].d, c->f[0].d, c->f[21].d)); c->f[21].d = v; c->ps1[21] = v;   }
c->cr[0] = FCMP(c->f[21].d, c->f[2].d);
if ((!CRB(1))) { goto L_8023AB50; }
c->f[22].u = c->f[2].u;
goto L_8023AB54;
L_8023AB50:
c->f[22].u = c->f[21].u;
L_8023AB54:
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x7d60u + (uint32_t)104;
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[22].d), v1 = (double)(float)(c->ps1[1] * c->f[22].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[22].d), v1 = (double)(float)(c->ps1[0] * c->f[22].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)208); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=-0x1.99999a0000000p-3;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[30] + (uint32_t)208); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)236); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = -c->f[0].d, v1 = -c->ps1[0]; c->f[2].d = v0; c->ps1[2] = v1; }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (0x7d60u + (uint32_t)112); sf32d(ea, c->f[1].d); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)112); sf32d(ea, c->f[0].d); } 
c->lr = 0x8023ABA4u; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8023AC88; }
{ uint32_t ea = (0x7d60u + (uint32_t)104); slp(c,ea,3,0); }
;
{ uint32_t ea = (0x7d60u + (uint32_t)112); double v = lf32d(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;   }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[24].d, c->f[24].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[24], c->ps1[24], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;   }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;   }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8023ABF4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (0x7d60u + (uint32_t)100); sf32d(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)96); sf32d(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)92); sf32d(ea, c->f[0].d); } 
goto L_8023AC48;
L_8023ABF4:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8023AC0C; }
c->f[25].u = c->f[5].u;
goto L_8023AC30;
L_8023AC0C:
{ double v = ddCamGekkoSeed(c->f[5].d); c->f[4].d = v;   }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;   }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;   }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
c->f[25].u = c->f[0].u;
L_8023AC30:
{ uint32_t ea = (0x7d60u + (uint32_t)104); slp(c,ea,2,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)112); slp(c,ea,0,1); }
{ double v0 = (double)(float)(c->f[2].d * c->f[25].d), v1 = (double)(float)(c->ps1[2] * c->f[25].d); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)92); ssp(c,ea,2,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)100); ssp(c,ea,0,1); } 
L_8023AC48:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (0x7d60u + (uint32_t)92); slp(c,ea,1,0); }
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)100); slp(c,ea,3,1); }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;   }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)92); ssp(c,ea,1,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)100); ssp(c,ea,0,1); } 
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_store(c, ea, 0, 1, 0); } 
L_8023AC88:
c->r[5] = LD32((c->r[30] + (uint32_t)60));
c->r[3] = c->r[30];
c->f[1].d=c->ps1[1]=0x1.4000000000000p+2;
c->r[4] = 0x7d60u + (uint32_t)80;
{ uint32_t ea = (c->r[5] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->lr = 0x8023ACA4u; fn_8023B008(c);
{ uint32_t ea = c->r[31]; psq_load(c, ea, 6, 0, 0); }
c->r[3] = 0x7d60u + (uint32_t)176;
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
c->r[5] = c->r[3];
{ uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 4, 0, 0); }
c->r[4] = c->r[30] + (uint32_t)64;
{ uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)188); sf32d(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)204); sf32d(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)220); sf32d(ea, c->f[0].d); } 
composeJoint133(0x7f00u-416+176,0x1040u,0x7f00u-416+176);
{ uint32_t ea = (0x7d60u + (uint32_t)176); slp(c,ea,5,0); }
c->r[3] = 0x7d60u + (uint32_t)128;
{ uint32_t ea = (0x7d60u + (uint32_t)184); slp(c,ea,4,0); }
c->r[4] = c->r[3];
{ uint32_t ea = (0x7d60u + (uint32_t)192); slp(c,ea,3,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)200); slp(c,ea,2,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)208); slp(c,ea,1,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)216); slp(c,ea,0,0); }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 0, 0, 0); } 
c->lr = 0x8023AD30u; fn_800A9890(c);
{ uint32_t ea = (0x7d60u + (uint32_t)80); slp(c,ea,3,0); }
;
{ uint32_t ea = (0x7d60u + (uint32_t)88); double v = lf32d(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;   }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[23].d, c->f[23].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[23], c->ps1[23], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;   }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8023AE40; }
c->r[3] = LD32((c->r[30] + (uint32_t)52));
c->r[4] = 0x7d60u + (uint32_t)68;
c->lr = 0x8023AD6Cu; fn_80225848(c);
c->r[3] = LD32((c->r[30] + (uint32_t)52));
c->r[4] = 0x7d60u + (uint32_t)56;
c->lr = 0x8023AD78u; fn_80225894(c);
{ uint32_t ea = (0x7d60u + (uint32_t)72); slp(c,ea,5,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)84); slp(c,ea,4,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)68); slp(c,ea,1,0); }
{ double v0 = (double)(float)(c->f[5].d * c->f[4].d), v1 = (double)(float)(c->ps1[5] * c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)80); slp(c,ea,3,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)76); slp(c,ea,2,1); }
{ uint32_t ea = (0x7d60u + (uint32_t)88); slp(c,ea,0,1); }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[3].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[3], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;   }
c->f[30].d=c->ps1[30]=0x1.8000000000000p+0;
{ uint32_t ea = (0x7d60u + (uint32_t)60); slp(c,ea,7,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)56); slp(c,ea,6,0); }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[4].d = v0; c->ps1[4] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)64); slp(c,ea,5,1); }
c->f[29].d=c->ps1[29]=0x1.4ccccc0000000p+0;
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[2].d * c->f[4].d), v1 = (double)(float)(c->ps1[2] * c->f[4].d); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)44); ssp(c,ea,1,0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)52); ssp(c,ea,2,1); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[30].d), v1 = (double)(float)(c->ps1[2] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[1].d + c->f[4].d), v1 = (double)(float)(c->ps1[1] + c->ps1[4]); c->f[2].d = v0; c->ps1[2] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)44); ssp(c,ea,1,0); } 
{ double v0 = (double)(float)(c->f[0].d + c->f[3].d), v1 = (double)(float)(c->ps1[0] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)52); ssp(c,ea,0,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)80); ssp(c,ea,2,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)88); ssp(c,ea,1,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)84); slp(c,ea,0,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)32); ssp(c,ea,4,0); } 
{ double v0 = (double)(float)(c->f[7].d * c->f[0].d), v1 = (double)(float)(c->ps1[7] * c->ps1[0]); c->f[7].d = v0; c->ps1[7] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)40); ssp(c,ea,3,1); } 
{ double v0 = (double)(float)(fma(c->f[6].d, c->f[2].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[2], c->ps1[7])); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[0].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[3].d = v0; c->ps1[3] = v1;   }
{ double v0 = (double)(float)(c->f[5].d * c->f[0].d), v1 = (double)(float)(c->ps1[5] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[2].d - c->f[3].d), v1 = (double)(float)(c->ps1[2] - c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)44); ssp(c,ea,3,0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[29].d), v1 = (double)(float)(c->ps1[3] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;   }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)52); ssp(c,ea,0,1); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[2].d + c->f[5].d), v1 = (double)(float)(c->ps1[2] + c->ps1[5]); c->f[3].d = v0; c->ps1[3] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)32); ssp(c,ea,5,0); } 
{ double v0 = (double)(float)(c->f[0].d + c->f[4].d), v1 = (double)(float)(c->ps1[0] + c->ps1[4]); c->f[1].d = v0; c->ps1[1] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)40); ssp(c,ea,4,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)44); ssp(c,ea,2,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)52); ssp(c,ea,0,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)80); ssp(c,ea,3,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)88); ssp(c,ea,1,1); } 
L_8023AE40:
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[30] + (uint32_t)228;
{ uint32_t ea = (0x7d60u + (uint32_t)80); slp(c,ea,0,0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)88); slp(c,ea,0,1); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8023AE88u; fn_800AA4A0(c);
c->r[3] = LD32((c->r[30] + (uint32_t)60));
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8023AEDC; }
c->r[3] = c->r[30] + (uint32_t)228;
c->lr = 0x8023AEA0u; fn_801EBB10(c);
c->r[3] = LD32((c->r[30] + (uint32_t)60));
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)236); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)236); psq_store(c, ea, 0, 1, 0); } 
c->f[27].d=c->ps1[27]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)204); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); psq_store(c, ea, 0, 1, 0); } 
L_8023AEDC:
c->r[3] = c->r[30] + (uint32_t)4;
c->lr = 0x8023AEE4u; fn_800A9714(c);
goto L_8023AF14;
L_8023AEE8:
c->f[22].d=c->ps1[22]=0x1.99999a0000000p-1;
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)236); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[22].d), v1 = (double)(float)(c->ps1[0] * c->f[22].d); c->f[2].d = v0; c->ps1[2] = v1;   }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[1].d * c->f[22].d), v1 = (double)(float)(c->ps1[1] * c->f[22].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)236); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)208); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)204); STF32(ea, c->f[0].d); } 
L_8023AF14:
{ uint32_t ea = c->r[31]; psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)116); slp(c,ea,6,0); }
{ uint32_t ea = (c->r[30] + (uint32_t)4); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)124); slp(c,ea,5,1); }
{ uint32_t ea = (c->r[30] + (uint32_t)12); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)28); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)44); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)228); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)236); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)168); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ uint32_t ea = (0x7d60u + (uint32_t)16); sf32d(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[2].d = v0; c->ps1[2] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)16); slp(c,ea,0,1); }
{ uint32_t ea = (0x7d60u + (uint32_t)8); ssp(c,ea,1,0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ double v0 = (double)(float)(c->f[6].d + c->f[2].d), v1 = (double)(float)(c->ps1[6] + c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)8); ssp(c,ea,2,0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[0].d), v1 = (double)(float)(c->ps1[5] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;   }
{ uint32_t ea = (0x7d60u + (uint32_t)16); ssp(c,ea,0,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)20); ssp(c,ea,3,0); } 
{ uint32_t ea = (0x7d60u + (uint32_t)20); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (0x7d60u + (uint32_t)28); ssp(c,ea,1,1); } 
{ uint32_t ea = (0x7d60u + (uint32_t)24); double v = lf32d(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d60u + (uint32_t)28); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{
   // If anything overwrote the private caller-save window, preserve original
   // loads/conversions, including signalling-NaN floating exceptions.
   unsigned any=0;for(unsigned o=0;o<184;o+=4){unsigned v;__builtin_memcpy(&v,ddIKMem+0x7e48+o,4);any|=v;}
   if(!any && 0x7d60u==0x7d60u)return; // CPU object is not published by ddRunHip.
 }
{ uint32_t ea = (0x7d60u + (uint32_t)408); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)400); c->f[31].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)392); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)384); c->f[30].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)376); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)368); c->f[29].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)360); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)352); c->f[28].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)344); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)336); c->f[27].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)328); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)320); c->f[26].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)312); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)304); c->f[25].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)296); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)288); c->f[24].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)280); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)272); c->f[23].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)264); psq_load(c, ea, 22, 0, 0); }
{ uint32_t ea = (0x7d60u + (uint32_t)256); c->f[22].u = LD64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)248); slp(c,ea,21,0); }
{ uint32_t ea = (0x7d60u + (uint32_t)240); c->f[21].u = sl64(ea); }
{ uint32_t ea = (0x7d60u + (uint32_t)232); c->r[30] = sl32(ea + 0); c->r[31] = sl32(ea + 4); }
c->r[0] = sl32((0x7d60u + (uint32_t)420));
c->lr = c->r[0];
c->r[1]=0x7f00u;
RET();
}
static void fn_8023B008(CPU* c) {
 if((c->r[1]-(0u+0x5000u))>12032u || (c->r[1]&3u)){fault=1;return;}

{ss32(0x7d00u,0x7d60u);c->r[1]=0x7d00u;}
c->r[0] = c->lr;
ss32((0x7d00u + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (0x7d00u + (uint32_t)80); ss64(ea, c->f[31].u); } 
{ uint32_t ea = (0x7d00u + (uint32_t)88); ssp(c,ea,31,0); } 
{ uint32_t ea = (0x7d00u + (uint32_t)64); ss64(ea, c->f[30].u); } 
{ uint32_t ea = (0x7d00u + (uint32_t)72); ssp(c,ea,30,0); } 
{ uint32_t ea = (0x7d00u + (uint32_t)48); ss64(ea, c->f[29].u); } 
{ uint32_t ea = (0x7d00u + (uint32_t)56); ssp(c,ea,29,0); } 
{ uint32_t ea = (0x7d00u + (uint32_t)32); ss64(ea, c->f[28].u); } 
{ uint32_t ea = (0x7d00u + (uint32_t)40); ssp(c,ea,28,0); } 
{ uint32_t ea = (0x7d00u + (uint32_t)24); ss32(ea + 0, c->r[30]); ss32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->f[28].u = c->f[1].u;
c->f[29].u = c->f[2].u;
c->r[3] = LD32((c->r[3] + (uint32_t)52));
c->r[31] = c->r[4];
c->f[30].u = c->f[3].u;
c->r[4] = 0x7d00u + (uint32_t)8;
c->lr = 0x8023B058u; fn_8022592C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)216); psq_load(c, ea, 1, 0, 0); }
c->f[31].u = c->f[28].u;
{ uint32_t ea = (0x7d00u + (uint32_t)8); slp(c,ea,0,0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)224); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (0x7d00u + (uint32_t)16); slp(c,ea,0,1); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;   }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;   }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[3]=LD32(0x100);
c->r[4] = LD32((c->r[30] + (uint32_t)52));
c->lr = 0x8023B0A0u; fn_802B1430(c);
c->cr[0] = FCMP(c->f[1].d, c->f[30].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8023B0C0; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
goto L_8023B0CC;
L_8023B0C0:
c->f[1].u = c->f[29].u;
c->r[3] = c->r[31];
c->lr = 0x8023B0CCu; fn_801EBC70(c);
L_8023B0CC:
{ uint32_t ea = (0x7d00u + (uint32_t)8); slp(c,ea,1,0); }
{ uint32_t ea = (0x7d00u + (uint32_t)16); double v = lf32d(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)216); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)224); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (0x7d00u + (uint32_t)88); slp(c,ea,31,0); }
{ uint32_t ea = (0x7d00u + (uint32_t)80); c->f[31].u = sl64(ea); }
{ uint32_t ea = (0x7d00u + (uint32_t)72); slp(c,ea,30,0); }
{ uint32_t ea = (0x7d00u + (uint32_t)64); c->f[30].u = sl64(ea); }
{ uint32_t ea = (0x7d00u + (uint32_t)56); slp(c,ea,29,0); }
{ uint32_t ea = (0x7d00u + (uint32_t)48); c->f[29].u = sl64(ea); }
{ uint32_t ea = (0x7d00u + (uint32_t)40); slp(c,ea,28,0); }
{ uint32_t ea = (0x7d00u + (uint32_t)32); c->f[28].u = sl64(ea); }
{ uint32_t ea = (0x7d00u + (uint32_t)24); c->r[30] = sl32(ea + 0); c->r[31] = sl32(ea + 4); }
c->r[0] = sl32((0x7d00u + (uint32_t)100));
c->lr = c->r[0];
c->r[1]=0x7d60u;
RET();
}
static void fn_802B12AC(CPU* c) {
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
{ uint32_t ea = (c->r[3] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = c->r[5]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[5] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[5] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802B1430(CPU* c) {
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B1450; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
RET();
L_802B1450:
c->f[1].d=c->ps1[1]=0x1.147ae20000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)1092); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
RET();
}
static void fn_802B169C(CPU* c) {
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
c->r[3] = LD8((c->r[3] + (uint32_t)1458));
RET();
}
static const unsigned char kernelVector[8]={0,0,0,0,63,128,0,0};
int ddRunHip(void){CPU c;ddClearCPU(&c);fault=0;memcpy(ddIKMem+0x4000,kernelVector,8);c.r[1]=0x7f00;c.r[3]=0x1000;c.r[4]=0x1400;c.r[5]=0x2000;fn_8023AA34(&c);return fault;}
/* Original-authoring data lives in native little-endian target state; the
 * solved kernel's bounded and shared 32 KiB scratch is canonical big-endian.
 * No global game pointer or arbitrary memory address is copied into it.
 * The caller owns a real initialized native controller from ddHipInit.
 * Source-table bytes are immutable originals; no derivative art here. */
#include <stdint.h>
#include <string.h>
extern unsigned char ddIKMem[0x8000];
extern int ddRunHip(void);
typedef struct{float matrix[12],loader[12],velocity[3]; uint32_t words[5];
               uint32_t kart,seat,driver_index,which_driver;} DDHipFrameInputs;
static int busy;
static uint32_t get32le(const void*p){uint32_t n;memcpy(&n,p,4);return n;}
static void put32be(unsigned a,uint32_t n){uint8_t*p=ddIKMem+a;p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n;}
static uint32_t get32be(unsigned a){const uint8_t*p=ddIKMem+a;return((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
// Fixed-size byte-order crossing only; float/NaN payloads untouched. For
// native unaligned callers preserve the original byte-safe copy behavior.
static inline __attribute__((always_inline)) void ddSwapMove153(void*vp,const void*sp,unsigned n){
 unsigned char*d=vp;const unsigned char*s=sp;
 if(!(((unsigned)d|(unsigned)s)&3u) && (unsigned)d-(unsigned)s>=4*n && (unsigned)s-(unsigned)d>=4*n){
  #pragma GCC unroll 4
  for(;n>=4;n-=4){
   unsigned a,b,c,e;__asm__ volatile("ldmia %[s]!,{%[a],%[b],%[c],%[e]}\n"
    "rev %[a],%[a]\nrev %[b],%[b]\nrev %[c],%[c]\nrev %[e],%[e]\n"
    "stmia %[d]!,{%[a],%[b],%[c],%[e]}\n"
    :[a]"=&r"(a),[b]"=&r"(b),[c]"=&r"(c),[e]"=&r"(e),[s]"+&r"(s),[d]"+&r"(d)::"memory");
  }
 }
 #pragma GCC unroll 3
 for(;n--;s+=4,d+=4){unsigned a;__builtin_memcpy(&a,s,4);a=__builtin_bswap32(a);__builtin_memcpy(d,&a,4);}
}
static inline __attribute__((always_inline)) void copyto(unsigned a,const void*src,unsigned n){ddSwapMove153(ddIKMem+a,src,n);}
static inline __attribute__((always_inline)) void copyback(void*dst,unsigned a,unsigned n){ddSwapMove153(dst,ddIKMem+a,n);}

/* Distinguish three real kinematic sources: loader orientation, body velocity
 * and mutable original body fields. No fallback to world pose or a fitted
 * regression when one is absent. Only original normal (non bit4) branch. */
int ddNativeHipStep(uint8_t*state,const uint8_t*ikp,const DDHipFrameInputs*in){
 if(!state||!ikp||!in||in->kart>=8||in->seat>=2||in->driver_index>=20||in->which_driver>1||busy)return 0;
 if(get32le(state+0x34)!=in->kart||state[0x38]!=in->seat||(state[0x70]&4))return 0;
 busy=1;const unsigned H=0x1000,P=0x1800,M=0x1400,D=0x2000,T=0x200,R=0x400,L=0x600,B=0x800;
 // The verified solver never invokes the auxiliary ground/chain services
 // on this branch. Their pointers remain native-owned outside the kernel.
 copyto(H+4,state+4,12);put32be(H+0x34,in->kart);ddIKMem[H+0x38]=(uint8_t)in->seat;put32be(H+0x3c,P);
 copyto(H+0x40,state+0x40,12);ddIKMem[H+0x70]=state[0x70];copyto(H+0x74,state+0x74,16);
 put32be(H+0xb4,0);put32be(H+0xb8,0);copyto(H+0xbc,state+0xbc,13);memcpy(ddIKMem+P,ikp,100);
 put32be(0x100,T);put32be(0x104,R);put32be(T+0xa0+4*in->kart,B);put32be(R+0x68+4*in->kart,L);
 copyto(M,in->matrix,12);copyto(L+0x40,in->loader,12);copyto(B+0x260,in->velocity,3);
 static const unsigned of[5]={0x444,0x470,0x570,0x574,0x578};
 for(unsigned i=0;i<5;i++)put32be(B+of[i],in->words[i]);ddIKMem[B+0x5b2]=in->which_driver;put32be(D+0x90,in->driver_index);
 int fault=ddRunHip();if(!fault){copyback(state+4,H+4,12);state[0x70]=ddIKMem[H+0x70];copyback(state+0x74,H+0x74,16);copyback(state+0xbc,H+0xbc,13);}
 busy=0;return !fault;
}

// Internal IK primitive used by original neck / limb callbacks. The generated
// local header contains the project's independently checked Gekko frsqrte
// positive-finite seed. Keep its GEKKO-SEED-NOTICE with any redistributed build.
#include <stdint.h>
/* seed already in same numeric TU */
static inline float madd(float x,float y,float z){return(float)((double)x*y+z);}
static float axis_length(float x,float y,float z){
    float q=y*y;q=madd(x,x,q);q=madd(z,z,q);if(!(q>0.f))return q;
    float e=(float)ddCamGekkoSeed((double)q);
    float e2=(float)(e*e),h=(float)(.5*e),c=(float)(3.-(double)q*e2);
    return q*(h*c);
}
// PAL 80235F3C: retrieve the three basis lengths and output PSMTXScale.
// Legal aliases include input==result. No attachment or fabricated IK joints.
void ddIKJointScale(float out[12],const float m[12]){
    float x=axis_length(m[0],m[4],m[8]),y=axis_length(m[1],m[5],m[9]),z=axis_length(m[2],m[6],m[10]);
    for(unsigned i=0;i<12;i++)out[i]=0.f;out[0]=x;out[5]=y;out[10]=z;
}

/* Authenticated ordinary-race admission. 2 is original alternate solver;
 * not implemented by the normal-only bridge and never treated as active.
 * -1 is unreviewed. Separate per-stage scale capture is always preserved. */
static inline int ddSuppressJointSolve(unsigned c,unsigned s){
 return !s||(s>=118&&s<=120)||(s>=128&&s<=135&&s!=129&&s!=131)||
        (c==10&&(s==30||s==31||s==91||s==92||s==123||s==124));
}
int ddHipOrdinaryMode(unsigned id,unsigned state,unsigned enable,unsigned phase,unsigned raceFlag,unsigned ghost,unsigned ex0,unsigned ex1,unsigned hipFlags){
 if(!enable||phase||raceFlag==1||ghost||ex0||ex1)return 0;
 if(!id||id>20||state>151)return -1;
 if(ddSuppressJointSolve(id,state))return 0;
 return hipFlags&4?2:1;
}


/* PAL ArmCtrl::update_HandR. Read the lumbar controller's independently
 * evolved attachment offset, scale it by the *incoming* hand basis lengths,
 * and add it only to that hand's translation. Do not rotate it by the hand
 * or independently fit a per-rider position. Caller owns all activation. */
void ddIKJointScale(float out[12],const float m[12]);
void ddIKRightHand(float result[12],const float m[12],const float lumbarOffset[3]){
 float scale[12];ddIKJointScale(scale,m);
 float xyz[3]={scale[0]*lumbarOffset[0],scale[5]*lumbarOffset[1],scale[10]*lumbarOffset[2]};
 for(unsigned j=0;j<12;j++)result[j]=m[j];
 result[3]+=xyz[0];result[7]+=xyz[1];result[11]+=xyz[2];
}
