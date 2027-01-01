#include "dolphin/mtx.h"
#include "PowerPC_EABI_Support/MSL_C/PPC_EABI/math_ppc.h"
#include <stdint.h>
// Localized Gekko reciprocal-square-root seed for positive finite *float* input.
// Hardware table data independently sampled and verified against Dolphin's official
// GPL-2.0-or-later FloatUtils; see GEKKO-SEED-NOTICE.txt.
static double ddCamGekkoSeed(double x) {
    float input=(float)x;uint32_t u;__builtin_memcpy(&u,&input,4);
    // B167 seed. The low bit of the biased exponent selects the
    // half-table. The other 15 bits come from the top of the mantissa.
    const unsigned ex=(u>>23)&255u;
    unsigned bin,biased;
    if (__builtin_expect(ex-1u<254u,1)) {
        bin=(uint16_t)(u>>8);
        biased=1086u-((ex+1u)>>1);
    } else {
        unsigned frac=u&0x7fffffu;
        if(ex)return frac?__builtin_nan(""):0.;
        if(!frac)return __builtin_inf();
        unsigned shift=__builtin_clz(frac)-8;
        int exponent=-126-(int)shift;
        bin=(((unsigned)exponent&1u)^1u)*32768u+(((frac<<shift)&0x7fffffu)>>8);
        biased=1022-(exponent>>1);
    }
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
    struct Seed row=tab[bin>>11]; unsigned mant=row.base-row.step*(bin&2047);
    uint64_t bits=((uint64_t)biased<<52)|((uint64_t)(mant)<<26);
    double result;__builtin_memcpy(&result,&bits,8);return result;
}

double ddCameraGekkoSeedForView(double x){return ddCamGekkoSeed(x);}

double ddCamGekkoSeedSquare(double seed){
    // Binary64 FRsqrte seed on a squared binary32 norm: finite nonzero values
    // are normal doubles. Force25Bit rounds by bit 27 before dropping bits 27..0.
    // 0/inf and canonical NaN's top quiet bit are unchanged.
    uint64_t raw; __builtin_memcpy(&raw,&seed,8);
    uint64_t rounded=(raw&0xfffffffff8000000ull)+(raw&0x08000000ull);
    double c;__builtin_memcpy(&c,&rounded,8);
    return seed*c;
}

static inline float ddCamMad(float x,float y,float z){return (float)((double)x*(double)y+(double)z);}
static inline void ddCamNormalize(Vec *v){
    const float x=v->x,y=v->y,z=v->z;
    const float n=ddCamMad(z,z,x*x)+y*y;
    const double seed=ddCamGekkoSeed(n);
    const float sq=(float)ddCamGekkoSeedSquare(seed),half=(float)(seed*.5);
    const float inv=(-ddCamMad(sq,n,-3.f))*half;
    v->x=x*inv;v->y=y*inv;v->z=z*inv;
}
static inline void ddCamCross(const Vec *a,const Vec *b,Vec *out){
    float x=ddCamMad(a->y,b->z,-(b->y*a->z));
    float y=-ddCamMad(a->x,b->z,-(b->x*a->z));
    float z=-ddCamMad(a->y,b->x,-(b->y*a->x));
    out->x=x;out->y=y;out->z=z;
}
void C_MTXLookAt(Mtx m, const Vec *camPos, const Vec *camUp, const Vec *target)
{
    Vec vLook;
    Vec vRight;
    Vec vUp;

    vLook.x = camPos->x - target->x;
    vLook.y = camPos->y - target->y;
    vLook.z = camPos->z - target->z;
    ddCamNormalize(&vLook);
    ddCamCross(camUp, &vLook, &vRight);
    ddCamNormalize(&vRight);
    ddCamCross(&vLook, &vRight, &vUp);
    m[0][0] = vRight.x;
    m[0][1] = vRight.y;
    m[0][2] = vRight.z;
    m[0][3] = -((camPos->z * vRight.z) + ((camPos->x * vRight.x) + (camPos->y * vRight.y)));
    m[1][0] = vUp.x;
    m[1][1] = vUp.y;
    m[1][2] = vUp.z;
    m[1][3] = -((camPos->z * vUp.z) + ((camPos->x * vUp.x) + (camPos->y * vUp.y)));
    m[2][0] = vLook.x;
    m[2][1] = vLook.y;
    m[2][2] = vLook.z;
    m[2][3] = -((camPos->z * vLook.z) + ((camPos->x * vLook.x) + (camPos->y * vLook.y)));
}

static void unused_force_order_in_data_section2()
{
    (void)2.0f;
    (void)-1.0f;
    (void)0.01745329252f;
}

void C_MTXLightPerspective(Mtx m,
                           f32 fovY,
                           f32 aspect,
                           f32 scaleS,
                           f32 scaleT,
                           f32 transS,
                           f32 transT)
{
    f32 angle;
    f32 cot;

    angle = (0.5f * fovY);
    angle = MTXDegToRad(angle);
    cot = 1.0f / tanf(angle);

    m[0][0] = scaleS * (cot / aspect);
    m[0][1] = 0.0f;
    m[0][2] = -transS;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = cot * scaleT;
    m[1][2] = -transT;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = -1.0f;
    m[2][3] = 0.0f;
}

void C_MTXLightOrtho(Mtx m,
                     f32 t,
                     f32 b,
                     f32 l,
                     f32 r,
                     f32 scaleS,
                     f32 scaleT,
                     f32 transS,
                     f32 transT)
{
    f32 tmp;

    tmp = 1.0f / (r - l);
    m[0][0] = 2.0f * tmp * scaleS;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = transS + (scaleS * (tmp * -(r + l)));
    tmp = 1.0f / (t - b);
    m[1][0] = 0.0f;
    m[1][1] = 2.0f * tmp * scaleT;
    m[1][2] = 0.0f;
    m[1][3] = transT + (scaleT * (tmp * -(t + b)));
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 0.0f;
    m[2][3] = 1.0f;
}
