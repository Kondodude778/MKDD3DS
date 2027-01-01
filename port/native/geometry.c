/* Native ARM11 implementations of the paired-single entry points used by
 * game and JSystem. All operands are host values, never raw archive data. */
#include <dolphin/mtx.h>

// Binary32 words referenced by the recovered MSL float.h and math.h.
int __float_epsilon[]={0x34000000};
int __float_huge[]={0x7f800000};

void PSVECAdd(const Vec *a,const Vec *b,Vec *out){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the original ARM11 scalar FP operand order. Capture inputs before stores.
    __asm__ volatile(
        "vldmia %[a],{s2-s4}\n"
        "vldmia %[b],{s5-s7}\n"
        "vadd.f32 s9,s3,s6\n"
        "vadd.f32 s10,s4,s7\n"
        "vadd.f32 s8,s2,s5\n"
        "vstmia %[out],{s8-s10}\n"
        ::[a] "r"(a),[b] "r"(b),[out] "r"(out):
        "s2","s3","s4","s5","s6","s7","s8","s9","s10","memory");
#else
    *out=(Vec){a->x+b->x,a->y+b->y,a->z+b->z};
#endif
}
void PSVECSubtract(const Vec *a,const Vec *b,Vec *out){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the original ARM11 scalar FP operand order. Capture inputs before stores.
    __asm__ volatile(
        "vldmia %[a],{s2-s4}\n"
        "vldmia %[b],{s5-s7}\n"
        "vsub.f32 s9,s3,s6\n"
        "vsub.f32 s10,s4,s7\n"
        "vsub.f32 s8,s2,s5\n"
        "vstmia %[out],{s8-s10}\n"
        ::[a] "r"(a),[b] "r"(b),[out] "r"(out):
        "s2","s3","s4","s5","s6","s7","s8","s9","s10","memory");
#else
    *out=(Vec){a->x-b->x,a->y-b->y,a->z-b->z};
#endif
}
void PSVECScale(const Vec *v,Vec *out,float s){
    *out=(Vec){v->x*s,v->y*s,v->z*s};
}
float PSVECDotProduct(const Vec *a,const Vec *b){
    return (a->x*b->x+a->y*b->y)+a->z*b->z;
}
void PSVECCrossProduct(const Vec *a,const Vec *b,Vec *out){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the original ARM11 scalar FP operand order. Capture inputs before stores.
    __asm__ volatile(
        "vldmia %[a],{s2-s4}\n"
        "vldmia %[b],{s5-s7}\n"
        "vmul.f32 s8,s4,s6\n"
        "vmul.f32 s10,s3,s5\n"
        "vmul.f32 s9,s7,s2\n"
        "vnmls.f32 s8,s3,s7\n"
        "vnmls.f32 s10,s6,s2\n"
        "vnmls.f32 s9,s4,s5\n"
        "vstmia %[out],{s8-s10}\n"
        ::[a] "r"(a),[b] "r"(b),[out] "r"(out):
        "s2","s3","s4","s5","s6","s7","s8","s9","s10","memory");
#else
    Vec result={a->y*b->z-a->z*b->y,a->z*b->x-a->x*b->z,a->x*b->y-a->y*b->x};
    *out=result;
#endif
}
float PSVECSquareMag(const Vec *v){return PSVECDotProduct(v,v);}
float PSVECMag(const Vec *v){return __builtin_sqrtf(PSVECSquareMag(v));}
void PSVECNormalize(const Vec *v,Vec *out){PSVECScale(v,out,1.f/PSVECMag(v));}
float PSVECSquareDistance(const Vec *a,const Vec *b){
    Vec delta;
    delta=(Vec){a->x-b->x,a->y-b->y,a->z-b->z};
    return PSVECSquareMag(&delta);
}
float PSVECDistance(const Vec *a,const Vec *b){return __builtin_sqrtf(PSVECSquareDistance(a,b));}

float PSQUATDotProduct(const Quaternion *a,const Quaternion *b){
    return (a->x*b->x+a->z*b->z)+(a->y*b->y+a->w*b->w);
}
void PSQUATScale(const Quaternion *v,Quaternion *out,float s){
    *out=(Quaternion){v->x*s,v->y*s,v->z*s,v->w*s};
}
void PSQUATMultiply(const Quaternion *a,const Quaternion *b,Quaternion *out){
    Quaternion q={
        a->w*b->x+a->x*b->w+a->y*b->z-a->z*b->y,
        a->w*b->y-a->x*b->z+a->y*b->w+a->z*b->x,
        a->w*b->z+a->x*b->y-a->y*b->x+a->z*b->w,
        a->w*b->w-a->x*b->x-a->y*b->y-a->z*b->z};
    *out=q;
}
void PSMTXIdentity(Mtx m){

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Common seed for Identity, RotTrig, Scale and Trans. Leave s0-s3
    // available for the original scalar arguments, even when inlined.
    static const Mtx unit __attribute__((aligned(16)))={
        {1.f,0.f,0.f,0.f},{0.f,1.f,0.f,0.f},{0.f,0.f,1.f,0.f}};
    _Static_assert(sizeof(Mtx)==48,"PSMTX 3x4");
    if(!((unsigned long)m&3)){
        __asm__ volatile("vldmia %0,{s4-s15}\n vstmia %1,{s4-s15}"
            : : "r"(unit),"r"(m) : "d2","d3","d4","d5","d6","d7","memory");
        return;
    }
#endif
    __builtin_memset(m,0,sizeof(Mtx));
    m[0][0]=m[1][1]=m[2][2]=1.f;
}
void PSMTXCopy(const Mtx src,Mtx dst){
#if defined(__arm__) && defined(__VFP_FP__)
    // Pure word transport; all twelve float words captured before any store.
    // Preserve original memmove behavior even on callers passing unaligned storage.
    if(!(((unsigned long)src|(unsigned long)dst)&3)){
        __asm__ volatile("vldmia %0,{s0-s11}\n vstmia %1,{s0-s11}"::
            "r"(src),"r"(dst):"s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","memory");
        return;
    }
#endif
    __builtin_memmove(dst,src,sizeof(Mtx));
}
void PSMTXConcat(const Mtx a,const Mtx b,Mtx dst){
#if defined(__arm__) && defined(__VFP_FP__)
    // ARM11/VFPv2 scalar VMUL,VMLA,VMLA,VADD, same operands and order as
    // the original -O2 C build. Keep B and intermediate words in VFP regs;
    // all A rows have been read before the first store, including partial overlap.
    const float *ap=&a[0][0];
    __asm__ volatile(
            "vldmia %[b],{s0-s11}\n"
            "vldmia %[ap]!,{s12-s15}\n"
            "vmul.f32 s16,s12,s0\n"
            "vmul.f32 s17,s12,s1\n"
            "vmul.f32 s18,s12,s2\n"
            "vmul.f32 s19,s12,s3\n"
            "vmla.f32 s16,s13,s4\n"
            "vmla.f32 s17,s13,s5\n"
            "vmla.f32 s18,s13,s6\n"
            "vmla.f32 s19,s13,s7\n"
            "vmla.f32 s16,s14,s8\n"
            "vmla.f32 s17,s14,s9\n"
            "vmla.f32 s18,s14,s10\n"
            "vmla.f32 s19,s14,s11\n"
            "vadd.f32 s19,s19,s15\n"
            "vldmia %[ap]!,{s12-s15}\n"
            "vmul.f32 s20,s12,s0\n"
            "vmul.f32 s21,s12,s1\n"
            "vmul.f32 s22,s12,s2\n"
            "vmul.f32 s23,s12,s3\n"
            "vmla.f32 s20,s13,s4\n"
            "vmla.f32 s21,s13,s5\n"
            "vmla.f32 s22,s13,s6\n"
            "vmla.f32 s23,s13,s7\n"
            "vmla.f32 s20,s14,s8\n"
            "vmla.f32 s21,s14,s9\n"
            "vmla.f32 s22,s14,s10\n"
            "vmla.f32 s23,s14,s11\n"
            "vadd.f32 s23,s23,s15\n"
            "vldmia %[ap]!,{s12-s15}\n"
            "vmul.f32 s24,s12,s0\n"
            "vmul.f32 s25,s12,s1\n"
            "vmul.f32 s26,s12,s2\n"
            "vmul.f32 s27,s12,s3\n"
            "vmla.f32 s24,s13,s4\n"
            "vmla.f32 s25,s13,s5\n"
            "vmla.f32 s26,s13,s6\n"
            "vmla.f32 s27,s13,s7\n"
            "vmla.f32 s24,s14,s8\n"
            "vmla.f32 s25,s14,s9\n"
            "vmla.f32 s26,s14,s10\n"
            "vmla.f32 s27,s14,s11\n"
            "vadd.f32 s27,s27,s15\n"
            "vstmia %[dst],{s16-s27}\n"
        :[ap] "+&r"(ap):[b] "r"(b),[dst] "r"(dst):
        "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","s16","s17","s18","s19","s20","s21","s22","s23","s24","s25","s26","s27","memory");
#else
    Mtx result;
    for(int i=0;i<3;i++){
        for(int j=0;j<4;j++)
            result[i][j]=(a[i][0]*b[0][j]+a[i][1]*b[1][j])+a[i][2]*b[2][j];
        result[i][3]+=a[i][3];
    }
    PSMTXCopy(result,dst);
#endif
}
static inline float dot3(const float *row,Vec v){
    return (row[0]*v.x+row[1]*v.y)+row[2]*v.z;
}
void PSMTXMultVecSR(const Mtx m,const Vec *src,Vec *dst){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the original ARM11 scalar FP operand order. Capture inputs before stores.
    __asm__ volatile(
        "vldmia %[m],{s4-s14}\n"
        "vldmia %[src],{s0-s2}\n"
        "vmul.f32 s3,s1,s5\n"
        "vmul.f32 s5,s1,s13\n"
        "vmul.f32 s1,s1,s9\n"
        "vmla.f32 s3,s0,s4\n"
        "vmla.f32 s1,s0,s8\n"
        "vmla.f32 s5,s0,s12\n"
        "vmla.f32 s3,s2,s6\n"
        "vmla.f32 s1,s2,s10\n"
        "vmla.f32 s5,s2,s14\n"
        "vmov.f32 s4,s1\n"
        "vstmia %[dst],{s3-s5}\n"
        ::[m] "r"(m),[src] "r"(src),[dst] "r"(dst):
        "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","memory");
#else
    Vec v=*src;
    *dst=(Vec){dot3(m[0],v),dot3(m[1],v),dot3(m[2],v)};
#endif
}
void PSMTXMultVecArraySR(const Mtx m,const Vec *src,Vec *dst,u32 n){
    for(u32 i=0;i<n;i++)PSMTXMultVecSR(m,src+i,dst+i);
}
void PSMTXMultVec(const Mtx m,const Vec *src,Vec *dst){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the original ARM11 scalar FP operand order. Capture inputs before stores.
    __asm__ volatile(
        "vldmia %[m],{s4-s15}\n"
        "vldmia %[src],{s0-s2}\n"
        "vmul.f32 s3,s1,s5\n"
        "vmul.f32 s5,s1,s13\n"
        "vmul.f32 s1,s1,s9\n"
        "vmla.f32 s3,s0,s4\n"
        "vmla.f32 s1,s0,s8\n"
        "vmla.f32 s5,s0,s12\n"
        "vmla.f32 s3,s2,s6\n"
        "vmla.f32 s1,s2,s10\n"
        "vmla.f32 s5,s2,s14\n"
        "vmov.f32 s4,s1\n"
        "vadd.f32 s3,s3,s7\n"
        "vadd.f32 s4,s4,s11\n"
        "vadd.f32 s5,s5,s15\n"
        "vstmia %[dst],{s3-s5}\n"
        ::[m] "r"(m),[src] "r"(src),[dst] "r"(dst):
        "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","memory");
#else
    Vec v=*src;
    *dst=(Vec){dot3(m[0],v)+m[0][3],dot3(m[1],v)+m[1][3],dot3(m[2],v)+m[2][3]};
#endif
}
void PSMTX44MultVec(const Mtx44 m,const Vec *src,Vec *dst){
    float inv=1.f/(dot3(m[3],*src)+m[3][3]);
    PSMTXMultVec(m,src,dst);
    PSVECScale(dst,dst,inv);
}
void PSMTXScale(Mtx m,float x,float y,float z){
    PSMTXIdentity(m);
    m[0][0]=x;m[1][1]=y;m[2][2]=z;
}
void PSMTXScaleApply(const Mtx src,Mtx dst,float x,float y,float z){
    for(int j=0;j<4;j++){
        dst[0][j]=x*src[0][j];dst[1][j]=y*src[1][j];dst[2][j]=z*src[2][j];
    }
}
void PSMTXTrans(Mtx m,float x,float y,float z){
    PSMTXIdentity(m);
    m[0][3]=x;m[1][3]=y;m[2][3]=z;
}
void PSMTXTransApply(const Mtx src,Mtx dst,float x,float y,float z){
    PSMTXCopy(src,dst);
    dst[0][3]+=x;dst[1][3]+=y;dst[2][3]+=z;
}
void PSMTXRotTrig(Mtx m,char axis,float s,float c){
    unsigned k=(axis|32)-'x';
    if(k>2)return;
    unsigned a=(k+1)%3,b=(k+2)%3;
    PSMTXIdentity(m);
    m[a][a]=m[b][b]=c;m[a][b]=-s;m[b][a]=s;
}
void PSMTXRotRad(Mtx m,char axis,float rad){
    PSMTXRotTrig(m,axis,__builtin_sinf(rad),__builtin_cosf(rad));
}
void PSMTXRotAxisRad(Mtx m,const Vec *axis,float rad){
    Vec v;
    PSVECNormalize(axis,&v);
    float x=v.x,y=v.y,z=v.z,s=__builtin_sinf(rad),c=__builtin_cosf(rad),t=1.f-c;
    Mtx r={{c+t*x*x,t*x*y-s*z,t*x*z+s*y,0},
           {t*x*y+s*z,c+t*y*y,t*y*z-s*x,0},
           {t*x*z-s*y,t*y*z+s*x,c+t*z*z,0}};
    PSMTXCopy(r,m);
}

// Called via local assembly relocations from the translated kart units only.
// Source-level value initialization remains visible to GCC's dataflow analysis.
void *ddLocalSpanFill(void *dst,int value,__SIZE_TYPE__ len){
#if defined(__arm__) && defined(__VFP_FP__)
    if((unsigned char)value==0&&len>=128&&!((unsigned long)dst&3)){
        static const unsigned zero[8] __attribute__((aligned(32)))={0};
        unsigned char *p=(unsigned char*)dst;
        unsigned bulk=len/128,tail32=(len%128)/32;
        __asm__ volatile("vldmia %[z],{s0-s7}\n1: vstmia %[p]!,{s0-s7}\n vstmia %[p]!,{s0-s7}\n vstmia %[p]!,{s0-s7}\n vstmia %[p]!,{s0-s7}\n subs %[n],%[n],#1\n bne 1b\n"
                         "cmp %[w],#0\n beq 3f\n2: vstmia %[p]!,{s0-s7}\n subs %[w],%[w],#1\n bne 2b\n3:\n"
                         "tst %[r],#16\n vstmiane %[p]!,{s0-s3}\n"
                         "tst %[r],#8\n vstmiane %[p]!,{s0-s1}\n"
                         "tst %[r],#4\n vstmiane %[p]!,{s0}\n":
                         [p] "+&r"(p),[n] "+&r"(bulk),[w] "+&r"(tail32):[z] "r"(zero),[r] "r"(len):
                         "s0","s1","s2","s3","s4","s5","s6","s7","cc","memory");
        // B132 tail. The VFP stores consumed all the remaining aligned words.
        if(len&2u){p[0]=0;p[1]=0;p+=2;}
        if(len&1u)*p=0;
        return dst;
    }
#endif
    return __builtin_memset(dst,value,len);
}
