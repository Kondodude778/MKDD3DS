#include "skeleton.h"
#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/J3D/J3DTransform.h"
#include "JSystem/JKernel/JKRHeap.h"

J3DSys j3dSys;
J3DSys::J3DSys(){
    __builtin_memset(this,0,sizeof *this);
    PSMTXIdentity(mViewMtx);
}
J3DJoint *J3DMtxCalc::mJoint;
J3DMtxBuffer *J3DMtxCalc::mMtxBuffer;
J3DMtxCalc *J3DJoint::mCurrentMtxCalc;
Mtx J3DSys::mCurrentMtx;
JGeometry::TVec3f J3DSys::mCurrentS,J3DSys::mParentS;
J3DMtxCalcAnmBase::~J3DMtxCalcAnmBase()=default;
J3DDrawMtxData::J3DDrawMtxData():mCount(0),mDrawMtxCount(0),mDrawMtxFlag(nullptr),mDrawMtxIdx(nullptr){}
J3DDrawMtxData::~J3DDrawMtxData()=default;
J3DJointTree::J3DJointTree():mHierarchy(nullptr),mFlags(0),mModelDataType(0),mRootNode(nullptr),
    mTransformCalc(nullptr),mJoints(nullptr),mJointCnt(0),mEnvelopeCnt(0),mEnvelopeMixCnt(nullptr),
    mEnvelopeMixIdx(nullptr),mEnvelopeMixWeight(nullptr),mInvJointMtx(nullptr),mEnvelopeImptIdx(nullptr),
    _40(0),mNametab(nullptr){}
J3DJoint::J3DJoint():mCallBackUserData(0),mFunction(nullptr),_08(0),mChild(nullptr),mParent(nullptr),
    mJointIdx(0),mMtxType(0),mKind(1),mIgnoreParentScaling(0),mTransformInfo{{1,1,1},{0,0,0},{0,0,0}},
    mRadius(0),mMin(0,0,0),mMax(0,0,0),mMtxCalc(nullptr),mMaterial(nullptr){}
void J3DJoint::appendChild(J3DJoint *child){
    // In this recovered header mParent is the next younger sibling.
    J3DJoint **at=&mChild;
    while(*at)at=&(*at)->mParent;
    *at=child;
}
static inline void scaleBasis(Mtx m,const Vec &s){
    for(int i=0;i<3;i++){m[i][0]*=s.x;m[i][1]*=s.y;m[i][2]*=s.z;}
}
static void beginPose(const Vec &s,const Mtx &m){
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    // Keep all nine multiplications, in ARM operand order. The input
    // matrix is consumed before any write. A scale aliasing the destination
    // must observe the copy and progressive writes of the original loop.
    static_assert(sizeof(Vec)==12 && sizeof(Mtx)==48);
    auto dst187=J3DSys::mCurrentMtx;
    if(__builtin_expect((__UINTPTR_TYPE__)&s-(__UINTPTR_TYPE__)dst187+11u >= 59u &&
            !(((__UINTPTR_TYPE__)&s|(__UINTPTR_TYPE__)&m)&3u),1)){
        __asm__ volatile(
            "vldmia %[m],{s0-s11}\n"
            "vldmia %[s],{s12-s14}\n"
            "vmul.f32 s0,s0,s12\n"
            "vmul.f32 s1,s1,s13\n"
            "vmul.f32 s2,s2,s14\n"
            "vmul.f32 s4,s4,s12\n"
            "vmul.f32 s5,s5,s13\n"
            "vmul.f32 s6,s6,s14\n"
            "vmul.f32 s8,s8,s12\n"
            "vmul.f32 s9,s9,s13\n"
            "vmul.f32 s10,s10,s14\n"
            "vstmia %[d],{s0-s11}\n"
            "vstmia %[cs],{s12-s14}"
            ::[m]"r"(&m),[s]"r"(&s),[d]"r"(dst187),[cs]"r"(&J3DSys::mCurrentS)
            :"d0","d1","d2","d3","d4","d5","d6","d7","memory");
        J3DSys::mParentS.set(1.f,1.f,1.f);
        return;
    }
#endif
    PSMTXCopy(m,J3DSys::mCurrentMtx);
    scaleBasis(J3DSys::mCurrentMtx,s);
    J3DSys::mCurrentS.set(s.x,s.y,s.z);
    J3DSys::mParentS.set(1.f,1.f,1.f);
}
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
// No epsilon. With both triples exactly +1f, the basic scale product
// leaves current scale unchanged. Maya's inherited scale already equals
// its assignment, regardless of whether compensation is enabled. No
// float other than +1f enters this shortcut. Keep final FPSCR EQ.
static inline __attribute__((always_inline)) bool ddUnitPair134(const Vec& s,const Vec& basis){
    static_assert(sizeof(Vec)==12&&alignof(Vec)>=4);
    unsigned ok;
    __asm__ volatile(
        "ldmia %[s],{r3,r4,r5}\n"
        "cmp r3,#0x3f800000\n"
        "cmpeq r4,#0x3f800000\n"
        "cmpeq r5,#0x3f800000\n"
        "ldmia %[b],{r3,r4,r5}\n"
        "cmpeq r3,#0x3f800000\n"
        "cmpeq r4,#0x3f800000\n"
        "cmpeq r5,#0x3f800000\n"
        :[ok]"=@cceq"(ok):[s]"r"(&s),[b]"r"(&basis):"r3","r4","r5","memory");
    return ok!=0;
}
#endif
static void compose(bool maya,Mtx local,const Vec &scale){
    J3DJoint *joint=J3DMtxCalc::mJoint;
    J3DMtxBuffer *buffer=J3DMtxCalc::mMtxBuffer;
    const unsigned id=joint->mJointIdx;
    Vec &running=J3DSys::mCurrentS;
    Vec &parent=J3DSys::mParentS;
    bool unit;
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    if(__builtin_expect(ddUnitPair134(scale,maya?parent:running),1)){
        __asm__ volatile("vcmp.f32 %0,%0"::"t"(1.f):"cc");
        unit=true;
    }else
#endif
    {
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    if(!maya){
        // J133 ARM order for both NaN payload precedence and FPSCR.
        // One triple load per source and one store, preserving the three
        // original scalar multiplies on every non-unit basic path.
        __asm__ volatile(
            "vldmia %[s],{s0-s2}\n"
            "vldmia %[r],{s3-s5}\n"
            "vmul.f32 s3,s0,s3\n"
            "vmul.f32 s4,s4,s1\n"
            "vmul.f32 s5,s5,s2\n"
            "vstmia %[r],{s3-s5}"
            ::[s]"r"(&scale),[r]"r"(&running):"d0","d1","d2","memory");
    }
#else
    if(!maya){running.x*=scale.x;running.y*=scale.y;running.z*=scale.z;}
#endif
    const Vec &test=maya?scale:running;
    unit=test.x==1&&test.y==1&&test.z==1;
    if(!unit){
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
        // Only compose's own local matrix. Both callers supply a separate
        // stack matrix; retain the nine scalar products and translation bits.
        __asm__ volatile(
            "vldmia %0,{s0-s11}\n"

            "vmul.f32 s0,s0,%1\n vmul.f32 s1,s1,%2\n vmul.f32 s2,s2,%3\n"
            "vmul.f32 s4,s4,%1\n vmul.f32 s5,s5,%2\n vmul.f32 s6,s6,%3\n"
            "vmul.f32 s8,s8,%1\n vmul.f32 s9,s9,%2\n vmul.f32 s10,s10,%3\n"
            "vstmia %0,{s0-s11}\n"
            ::"r"(local),"t"(scale.x),"t"(scale.y),"t"(scale.z):"d0","d1","d2","d3","d4","d5","memory");
#else
        scaleBasis(local,scale);
#endif
    }
    if(maya){
        if(joint->mIgnoreParentScaling==1){
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
            // Equal positive ones require no reciprocal and end the three
            // original comparisons with EQ in FPSCR. Anything else falls back.
            unsigned bits[3];__builtin_memcpy(bits,&parent,sizeof bits);
            if(bits[0]==0x3f800000u && bits[1]==0x3f800000u && bits[2]==0x3f800000u){
                __asm__ volatile("vcmp.f32 %0,%0"::"t"(1.f):"cc");
            }else
#endif
            {
            float prev[]={parent.x,parent.y,parent.z};
            for(int i=0;i<3;i++)if(prev[i]!=1&&prev[i]!=0){
                float inv=1.f/prev[i];
                for(int j=0;j<3;j++)local[i][j]*=inv;
            }
            }
        }
        parent=scale;
    }
    }
    buffer->mScaleFlags[id]=unit;
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    // Emit both copies before dropping the twelve original VFP results.
    Mtx &a=J3DSys::mCurrentMtx;
    auto b=local;
    Mtx &dst=buffer->mWorldMatrices[id];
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
            "vstmia %[dst],{s16-s27}\n vstmia %[out],{s16-s27}\n"
        :[ap] "+&r"(ap):[b] "r"(b),[dst] "r"(dst),[out] "r"(a):
        "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","s16","s17","s18","s19","s20","s21","s22","s23","s24","s25","s26","s27","memory");

#else
    PSMTXConcat(J3DSys::mCurrentMtx,local,buffer->mWorldMatrices[id]);
    PSMTXCopy(buffer->mWorldMatrices[id],J3DSys::mCurrentMtx);
#endif
}
static inline __attribute__((always_inline)) void single(bool maya,const J3DTransformInfo &t){
    Mtx local;
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    // single177. Emit J175's TR terms into the final row-major layout.
    // Index is ((u16)angle >> 5) * 8. No VFP callee-save registers.
    static_assert(__builtin_offsetof(J3DTransformInfo,mRotation)==12 &&
                  __builtin_offsetof(J3DTransformInfo,mTranslation)==20 &&
                  sizeof(JMath::sincosTable_)==2048*8);
    __asm__ volatile(
            "ldrh ip,[%[tr],#12]\n"
            "bic ip,ip,#31\n"
            "add ip,%[tab],ip,lsr #2\n"
            "vldmia ip,{s10-s11}\n"
            "ldrh ip,[%[tr],#14]\n"
            "bic ip,ip,#31\n"
            "add ip,%[tab],ip,lsr #2\n"
            "vldmia ip,{s12-s13}\n"
            "ldrh ip,[%[tr],#16]\n"
            "bic ip,ip,#31\n"
            "add ip,%[tab],ip,lsr #2\n"
            "vldmia ip,{s14-s15}\n"
            "vmul.f32 s2,s14,s10\n"
            "vmul.f32 s1,s14,s11\n"
            "vmul.f32 s6,s15,s10\n"
            "vmul.f32 s5,s15,s11\n"
            "vmul.f32 s4,s14,s13\n"
            "vmul.f32 s0,s15,s13\n"
            "vmul.f32 s9,s13,s10\n"
            "vmov.f32 s3,s2\n"
            "vmul.f32 s10,s13,s11\n"
            "vmov.f32 s7,s1\n"
            "vmla.f32 s2,s5,s12\n"
            "vnmls.f32 s1,s6,s12\n"
            "vneg.f32 s8,s12\n"
            "vmla.f32 s5,s3,s12\n"
            "vnmls.f32 s6,s7,s12\n"
            "vldr s3,[%[tr],#20]\n"
            "vldr s7,[%[tr],#24]\n"
            "vldr s11,[%[tr],#28]\n"
            "vstmia %[dst],{s0-s11}\n"
            ::[tr]"r"(&t),[tab]"r"(&JMath::sincosTable_),[dst]"r"(local)
            :"r12","d0","d1","d2","d3","d4","d5","d6","d7","memory");
#else
    J3DGetTranslateRotateMtx(t,local);
#endif
    compose(maya,local,t.mScale);
}
void J3DMtxCalcJ3DSysInitBasic::init(const Vec &s,const Mtx &m){beginPose(s,m);}
void J3DMtxCalcJ3DSysInitMaya::init(const Vec &s,const Mtx &m){beginPose(s,m);}
void J3DMtxCalcCalcTransformBasic::calcTransform(const J3DTransformInfo &t){Mtx m;J3DGetTranslateRotateMtx(t,m);compose(false,m,t.mScale);}
void J3DMtxCalcCalcTransformMaya::calcTransform(const J3DTransformInfo &t){Mtx m;J3DGetTranslateRotateMtx(t,m);compose(true,m,t.mScale);}
namespace {
struct Single final:J3DMtxCalcAnmBase {
    bool maya;
    Single(bool mode,J3DAnmTransform *a):J3DMtxCalcAnmBase(a),maya(mode){}
    void init(const Vec &s,const Mtx &m)override{beginPose(s,m);}
    // single188. Most sampled transforms use Full or a custom adapter.
    // Call the actual vtable entry once without a speculative Key comparison.
#if defined(__arm__) && defined(__GNUC__) && !defined(__clang__)
    __attribute__((optimize("no-devirtualize-speculatively")))
#endif
    void calc()override{
        J3DTransformInfo t;
        if(mBaseAnim&&mJoint->mJointIdx<mBaseAnim->_18){
            mBaseAnim->getTransform(mJoint->mJointIdx,&t);
            single(maya,t);
        }else{
            const auto &bind=mJoint->mTransformInfo;
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            // bind184. Only when all three angle indices are zero and table[0]
            // has the original +0,+1 bit pattern. Directed modes retain single().
            unsigned clean;
            __asm__ volatile(
                "ldr r3,[%[src],#12]\n"
                "ldrh ip,[%[src],#16]\n"
                "orrs r3,r3,ip\n"
                "ldmeq %[sc],{r3,ip}\n"
                "cmpeq r3,#0\n"
                "cmpeq ip,#0x3f800000\n"
                "vmrseq r3,fpscr\n"
                "tsteq r3,#0xc00000"
                : [ok]"=@cceq"(clean) : [src]"r"(&bind),[sc]"r"(&JMath::sincosTable_) : "r3","r12","memory");
            if(__builtin_expect(clean,1)){
                Mtx local;
                // J178b's vneg of sin(0) is a negative zero in the third row.
                // Continue with the full scale/parent/matrix code including callbacks.
                __asm__ volatile(
                    "adr ip,1f\n vldmia ip,{s0-s11}\n"
                    "vldr s3,[%0,#20]\n vldr s7,[%0,#24]\n vldr s11,[%0,#28]\n"
                    "vstmia %1,{s0-s11}\n b 2f\n"
                    "1: .word 0x3f800000,0,0,0,0,0x3f800000,0,0,0x80000000,0,0x3f800000,0\n"
                    "2:" :: "r"(&bind),"r"(local) : "r12","d0","d1","d2","d3","d4","d5","memory");
                compose(maya,local,bind.mScale);return;
            }
#endif
            single(maya,bind);
        }
    }
};
Quaternion orientation(const S16Vec &r){
    // PAL 80026880: srawi + addze truncates half angles toward zero.
    float x=JMASinShort(r.x/2),cx=JMACosShort(r.x/2);
    float y=JMASinShort(r.y/2),cy=JMACosShort(r.y/2);
    float z=JMASinShort(r.z/2),cz=JMACosShort(r.z/2);
    return {x*cy*cz-cx*y*z,cx*y*cz+x*cy*z,cx*cy*z-x*y*cz,cx*cy*cz+x*y*z};
}
// PSQUATDotProduct in J170. Preserve the two independent accumulation
// chains and their operand order, including the final single-precision add.
static inline __attribute__((always_inline)) float dot172(const Quaternion&a,const Quaternion&b){
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    float zx,wy;
    __asm__("vmul.f32 %0,%4,%8\nvmul.f32 %1,%5,%9\n"
            "vmla.f32 %0,%2,%6\nvmla.f32 %1,%3,%7\n"
            "vadd.f32 %0,%0,%1"
        :"=&t"(zx),"=&t"(wy)
        :"t"(a.x),"t"(a.y),"t"(a.z),"t"(a.w),"t"(b.x),"t"(b.y),"t"(b.z),"t"(b.w));
    return zx;
#else
    return PSQUATDotProduct(&a,&b);
#endif
}
struct Blend final:J3DMtxCalcBlendAnmBase {
    bool maya,shared;
    Blend(bool mode,bool share):maya(mode),shared(share){}
    void init(const Vec &s,const Mtx &m)override{beginPose(s,m);}
    void calc()override{
        unsigned id=mJoint->mJointIdx;
        // Most frames have a single active motion. Preserve the original
        // rotation table lookup at endpoints and skip quaternion work.
        // Capture the exact admissible layer order once. The supported samplers
        // write the output transform, never the layer table.
        unsigned active172=0;float total=0;
        // PAL 800089e4 / 80008ca8 ignore each slot at or below .005.
        // The zero-active case is invalid retail input; retain bind pose.
#pragma GCC unroll 4
        for(unsigned i=0;i<4;i++)if(mAnims[i]&&mWeights[i]>.005f&&id<mAnims[i]->_18){active172|=8u>>i;total+=mWeights[i];}
        if(!active172){single(maya,mJoint->mTransformInfo);return;}
        if(!(active172&(active172-1))){
            unsigned first=__builtin_clz(active172)-28u;
            J3DTransformInfo one;
            mAnims[first]->getTransform(id,&one);
            if(shared){
                const Vec &base=mJoint->mTransformInfo.mTranslation;
                one.mTranslation.x*=base.x;one.mTranslation.y*=base.y;one.mTranslation.z*=base.z;
            }
            single(maya,one);return;
        }
        float weightSoFar=0,inv=1.f/total;
        Vec sc{},tr{};
        Quaternion q{};
        J3DTransformInfo t;
        while(active172){
            unsigned i=__builtin_clz(active172)-28u;
            active172^=8u>>i;
            float w=mWeights[i];
            mAnims[i]->getTransform(id,&t);
            w=shared?w/total:w*inv;
            if(shared){
                const Vec &base=mJoint->mTransformInfo.mTranslation;
                t.mTranslation.x*=base.x;t.mTranslation.y*=base.y;t.mTranslation.z*=base.z;
            }
            sc.x+=t.mScale.x*w;sc.y+=t.mScale.y*w;sc.z+=t.mScale.z*w;
            tr.x+=t.mTranslation.x*w;tr.y+=t.mTranslation.y*w;tr.z+=t.mTranslation.z*w;
            auto r=orientation(t.mRotation);
            // PAL 80026944 incrementally lerps with hemisphere correction
            // at weight / accumulatedWeight. Final PSMTXQuat normalizes.
            weightSoFar+=w;float alpha=w/weightSoFar;
            if(dot172(r,q)<0){
                q.x-=alpha*(q.x+r.x);q.y-=alpha*(q.y+r.y);
                q.z-=alpha*(q.z+r.z);q.w-=alpha*(q.w+r.w);
            }else{
                q.x+=alpha*(r.x-q.x);q.y+=alpha*(r.y-q.y);
                q.z+=alpha*(r.z-q.z);q.w+=alpha*(r.w-q.w);
            }
        }
        float k=2.f/dot172(q,q);
        float x=q.x,y=q.y,z=q.z,w=q.w;
        Mtx m={{1-k*(y*y+z*z),k*(x*y-w*z),k*(x*z+w*y),tr.x},
               {k*(x*y+w*z),1-k*(x*x+z*z),k*(y*z-w*x),tr.y},
               {k*(x*z-w*y),k*(y*z+w*x),1-k*(x*x+y*y),tr.z}};
        compose(maya,m,sc);
    }
};
}
J3DMtxCalcAnmBase *J3DNewMtxCalcAnm(u32 mode,J3DAnmTransform *a){
    return mode==0||mode==2?new Single(mode==2,a):nullptr;
}
J3DMtxCalc *J3DUNewMtxCalcAnm(u32 mode,J3DAnmTransform *a,J3DAnmTransform *b,
                             J3DAnmTransform *c,J3DAnmTransform *d,J3DMtxCalcFlag flag){
    if(mode!=0&&mode!=2)return nullptr;
    auto *calc=new Blend(mode==2,flag==MTXCalc_BlendSharedMotionT);
    if(calc){
        calc->mAnims[0]=a;calc->mAnims[1]=b;calc->mAnims[2]=c;calc->mAnims[3]=d;
        calc->mWeights[0]=1;
    }
    return calc;
}
// Original 80009594->80008FE8: incoming(base) plus additive pose at
// the live frame minus pose of that same BCA at the specified reference.
J3DMtxCalcMayaAdditiveAnm::J3DMtxCalcMayaAdditiveAnm(J3DAnmTransform *a){mAnims[0]=a;_24=0;_28=0.f;}
void J3DMtxCalcMayaAdditiveAnm::init(const Vec&s,const Mtx&m){beginPose(s,m);}
void J3DMtxCalcMayaAdditiveAnm::calcTransform(const J3DTransformInfo &original){
    J3DTransformInfo q=original,live,ref;auto a=mAnims[1];auto joint=mJoint->mJointIdx;
    if(a&&joint<a->_18){float saved=a->getFrame();a->getTransform(joint,&live);
        a->setFrame(_28);a->getTransform(joint,&ref);a->setFrame(saved);
        if(_24&1){q.mScale.x+=live.mScale.x-ref.mScale.x;q.mScale.y+=live.mScale.y-ref.mScale.y;q.mScale.z+=live.mScale.z-ref.mScale.z;}
        if(_24&2){q.mRotation.x=s16(int(q.mRotation.x)+int(live.mRotation.x)-int(ref.mRotation.x));q.mRotation.y=s16(int(q.mRotation.y)+int(live.mRotation.y)-int(ref.mRotation.y));q.mRotation.z=s16(int(q.mRotation.z)+int(live.mRotation.z)-int(ref.mRotation.z));}
        if(_24&4){q.mTranslation.x+=live.mTranslation.x-ref.mTranslation.x;q.mTranslation.y+=live.mTranslation.y-ref.mTranslation.y;q.mTranslation.z+=live.mTranslation.z-ref.mTranslation.z;}
    }
    single(true,q);
}
void J3DMtxCalcMayaAdditiveAnm::calc(){J3DTransformInfo q=mJoint->mTransformInfo;if(mAnims[0]&&mJoint->mJointIdx<mAnims[0]->_18)mAnims[0]->getTransform(mJoint->mJointIdx,&q);calcTransform(q);}
void J3DJoint::recursiveCalc(){
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    // The two joint callbacks still observe the original save/restore order.
    alignas(8) float saved127[18];
    static_assert(sizeof(J3DSys::mCurrentS)==12 && sizeof(J3DSys::mParentS)==12);
    __asm__ volatile("vldmia %[m],{s0-s11}\n vldmia %[s],{s12-s14}\n vldmia %[p],{s15-s17}\n vstmia %[dst],{s0-s17}"
        ::[m]"r"(J3DSys::mCurrentMtx), [s]"r"(&J3DSys::mCurrentS.x),
          [p]"r"(&J3DSys::mParentS.x), [dst]"r"(saved127)
        :"d0","d1","d2","d3","d4","d5","d6","d7","d8","memory");
#else
    Mtx saved;
    PSMTXCopy(J3DSys::mCurrentMtx,saved);
    Vec scale=J3DSys::mCurrentS,parent=J3DSys::mParentS;
#endif
    auto *calc=mCurrentMtxCalc;
    auto *previous=J3DMtxCalc::mJoint;
    for(auto *joint=this;joint;joint=joint->getYounger()){
        mCurrentMtxCalc=joint->mMtxCalc?joint->mMtxCalc:calc;
        J3DMtxCalc::mJoint=joint;
        mCurrentMtxCalc->calc();
        if(joint->mFunction)joint->mFunction(joint,0);
        if(joint->mChild)joint->mChild->recursiveCalc();
#if defined(__arm__) && defined(__VFP_FP__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__)
    __asm__ volatile("vldmia %[dst],{s0-s17}\n vstmia %[m],{s0-s11}\n vstmia %[s],{s12-s14}\n vstmia %[p],{s15-s17}"
        ::[m]"r"(J3DSys::mCurrentMtx), [s]"r"(&J3DSys::mCurrentS.x),
          [p]"r"(&J3DSys::mParentS.x), [dst]"r"(saved127)
        :"d0","d1","d2","d3","d4","d5","d6","d7","d8","memory");
#else
        PSMTXCopy(saved,J3DSys::mCurrentMtx);
        J3DSys::mCurrentS.set(scale.x,scale.y,scale.z);
        J3DSys::mParentS.set(parent.x,parent.y,parent.z);
#endif
        mCurrentMtxCalc=calc;
        if(joint->mFunction)joint->mFunction(joint,1);
    }
    J3DMtxCalc::mJoint=previous;
}
void J3DJointTree::calc(J3DMtxBuffer *buf,const Vec &s,const Mtx &m){
    if(!mRootNode||!mTransformCalc||!buf)return;
    auto *prior=J3DMtxCalc::mMtxBuffer;
    auto *old=J3DJoint::mCurrentMtxCalc;
    Mtx save;
    Vec scale{},parent{};
    if(prior){
        PSMTXCopy(J3DSys::mCurrentMtx,save);
        scale=J3DSys::mCurrentS;parent=J3DSys::mParentS;
    }
    J3DMtxCalc::mMtxBuffer=buf;
    J3DJoint::mCurrentMtxCalc=mTransformCalc;
    mTransformCalc->init(s,m);
    mRootNode->recursiveCalc();
    J3DJoint::mCurrentMtxCalc=old;
    J3DMtxCalc::mMtxBuffer=prior;
    if(prior){
        PSMTXCopy(save,J3DSys::mCurrentMtx);
        J3DSys::mCurrentS.set(scale.x,scale.y,scale.z);
        J3DSys::mParentS.set(parent.x,parent.y,parent.z);
    }
}
void J3DMtxBuffer::initialize(){
    static_cast<J3DMtxBufferParent&>(*this)={};
}
void J3DMtxBuffer::calcWeightEnvelopeMtx(){
    const auto &tree=*mJointTree;
    unsigned k=0;
    for(unsigned i=0;i<tree.mEnvelopeCnt;i++){
        auto &dst=mWeightEnvelopeMatrices[i];
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
        static const Mtx zero126 __attribute__((aligned(16)))={};
        __asm__ volatile("vldmia %0,{s0-s11}\n vstmia %1,{s0-s11}"
           : : "r"(zero126),"r"(dst) : "d0","d1","d2","d3","d4","d5","memory");
#else
        __builtin_memset(dst,0,sizeof(Mtx));
#endif
        u8 unit=1;
        for(unsigned j=0;j<tree.mEnvelopeMixCnt[i];j++,k++){
            u16 idx=tree.mEnvelopeMixIdx[k];
            float weight=tree.mEnvelopeMixWeight[k];
            unit&=mScaleFlags[idx];
            Mtx tmp;
            PSMTXConcat(mWorldMatrices[idx],tree.mInvJointMtx[idx],tmp);
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
            // Retain J125 VMLA operands and influence order, six columns per transfer.
            auto *read126=tmp;
            auto *add126=dst;
            auto *store126=dst;
            __asm__ volatile(
                "vldmia %[a]!,{s0-s5}\n"
                "vldmia %[b]!,{s6-s11}\n"
                "vmla.f32 s0,s6,%[w]\n"
                "vmla.f32 s1,s7,%[w]\n"
                "vmla.f32 s2,s8,%[w]\n"
                "vmla.f32 s3,s9,%[w]\n"
                "vmla.f32 s4,s10,%[w]\n"
                "vmla.f32 s5,s11,%[w]\n"
                "vstmia %[c]!,{s0-s5}\n"
                "vldmia %[a]!,{s0-s5}\n"
                "vldmia %[b]!,{s6-s11}\n"
                "vmla.f32 s0,s6,%[w]\n"
                "vmla.f32 s1,s7,%[w]\n"
                "vmla.f32 s2,s8,%[w]\n"
                "vmla.f32 s3,s9,%[w]\n"
                "vmla.f32 s4,s10,%[w]\n"
                "vmla.f32 s5,s11,%[w]\n"
                "vstmia %[c]!,{s0-s5}\n"
                :[a]"+&r"(add126),[b]"+&r"(read126),[c]"+&r"(store126)
                :[w]"t"(weight):"d0","d1","d2","d3","d4","d5","memory");
#else
            for(int r=0;r<3;r++)for(int c=0;c<4;c++)dst[r][c]+=weight*tmp[r][c];
#endif
        }
        mEnvelopeScaleFlags[i]=unit;
    }
}

// Decode only the model's rig. The material and shape loaders consume the
// same hierarchy records separately. All pointers live in caller-owned
// storage, so the model heap can retire the whole rig in one operation.
namespace {
unsigned word(const u8 *p){u32 v;__builtin_memcpy(&v,p,4);return __builtin_bswap32(v);}
unsigned half(const u8 *p){u16 v;__builtin_memcpy(&v,p,2);return __builtin_bswap16(v);}
float scalar(const u8 *p){unsigned v=word(p);float f;__builtin_memcpy(&f,&v,4);return f;}
Vec xyz(const u8 *p){return {scalar(p),scalar(p+4),scalar(p+8)};}
struct Chunk {
    const u8 *p;
    unsigned size;
    const u8 *array(unsigned field,unsigned n,unsigned stride)const{
        if(field+4>size)return nullptr;
        unsigned start=word(p+field);
        if(start<8||start>size||n>(size-start)/stride)return nullptr;
        return p+start;
    }
};
struct Storage {
    u8 *p;unsigned used=0;
    template<typename T>T *take(unsigned n){
        unsigned pos=(used+3)&~3u;
        used=pos+sizeof(T)*n;
        return p?(T*)(p+pos):nullptr;
    }
};
}
extern "C" unsigned ddReadSkeleton(J3DJointTree *tree,const void *src,unsigned capacity,void *memory,unsigned available){
    const u8 *p=(const u8*)src;
    if(!p||capacity<32||word(p)!=0x4a334432||word(p+4)!=0x626d6433)return 0;
    unsigned size=word(p+8),count=word(p+12);
    if(size<32||size>capacity||count>(size-32)/8)return 0;
    Chunk inf{},jnt{},evp{},drw{};
    unsigned off=32;
    for(unsigned i=0;i<count;i++){
        if(size-off<8)return 0;
        unsigned n=word(p+off+4);
        if(n<8||n>size-off)return 0;
        Chunk c={p+off,n};
        switch(word(c.p)){
        case 0x494e4631:inf=c;break;
        case 0x4a4e5431:jnt=c;break;
        case 0x45565031:evp=c;break;
        case 0x44525731:drw=c;break;
        }
        off+=n;
    }
    if(inf.size<24||jnt.size<24||evp.size<28||drw.size<20)return 0;
    unsigned joints=half(jnt.p+8),envelopes=half(evp.p+8),draws=half(drw.p+8);
    unsigned flags=half(inf.p+8),mode=flags&15;
    if(!joints||joints>256||(mode!=0&&mode!=2))return 0;
    const u8 *entries=jnt.array(12,joints,64),*remap=jnt.array(16,joints,2);
    const u8 *nodes=inf.array(20,1,4),*mix=evp.array(12,envelopes,1);
    const u8 *kinds=drw.array(12,draws,1),*indices=drw.array(16,draws,2);
    if(word(inf.p+20)<24||word(jnt.p+12)<24||word(jnt.p+16)<24||
       word(drw.p+12)<20||word(drw.p+16)<20)return 0;
    if(envelopes)for(unsigned i=12;i<=24;i+=4)if(word(evp.p+i)<28)return 0;
    if(!entries||!remap||!nodes||!kinds||!indices||(envelopes&&!mix))return 0;
    unsigned weights=0;
    for(unsigned i=0;i<envelopes;i++){
        if(!mix[i])return 0;
        weights+=mix[i];
    }
    auto ids=evp.array(16,weights,2),values=evp.array(20,weights,4);
    if(weights&&(!ids||!values))return 0;
    unsigned inverseCount=0;
    for(unsigned i=0;i<weights;i++){
        unsigned id=half(ids+2*i);
        if(id>=joints||!__builtin_isfinite(scalar(values+4*i)))return 0;
        if(inverseCount<=id)inverseCount=id+1;
    }
    auto inverses=evp.array(24,inverseCount,48);
    if(inverseCount&&!inverses)return 0;
    unsigned rigid=0;
    for(unsigned i=0;i<draws;i++){
        if(kinds[i]>1||half(indices+2*i)>=(kinds[i]?envelopes:joints))return 0;
        if(!kinds[i])rigid++;
    }
    for(unsigned i=0;i<joints;i++)if(half(remap+2*i)>=joints)return 0;
    // Each hierarchy scope inherits its closest joint, even when material
    // and shape records occur between a parent and its children.
    int parent[256],stack[256],depth=0,current=-1,last=-1;
    unsigned records=0,seen=0;
    for(unsigned i=0;i<joints;i++)parent[i]=-2;
    for(;;){
        if(records>=65535||records>=(inf.size-word(inf.p+20))/4)return 0;
        const u8 *node=nodes+4*records++;
        unsigned kind=half(node),id=half(node+2);
        if(!kind)break;
        if(kind==1){
            if(depth==256)return 0;
            stack[depth++]=current;current=last;
        }else if(kind==2){
            if(!depth)return 0;
            current=stack[--depth];last=current;
        }else if(kind==16){
            if(id>=joints||parent[id]!=-2)return 0;
            parent[id]=current;last=id;seen++;
        }else if(kind==17||kind==18)last=current;
        else return 0;
    }
    if(depth||seen!=joints)return 0;
    Storage arena{(u8*)memory};
    auto hierarchy=arena.take<J3DModelHierarchy>(records);
    auto array=arena.take<J3DJoint*>(joints);
    auto all=arena.take<J3DJoint>(joints);
    auto calc=arena.take<Single>(1);
    auto counts=arena.take<u8>(envelopes);
    auto jointsByWeight=arena.take<u16>(weights);
    auto ratio=arena.take<float>(weights);
    auto inverse=arena.take<Mtx>(envelopes?joints:0);
    auto drawKind=arena.take<u8>(draws);
    auto drawIndex=arena.take<u16>(draws);
    if(!memory)return arena.used;
    if(!tree||available<arena.used||((u32)memory&3))return 0;
    tree->mHierarchy=hierarchy;tree->mFlags=flags;tree->mModelDataType=word(p+4);
    tree->mTransformCalc=new(calc) Single(mode==2,nullptr);
    tree->mJointCnt=joints;tree->mJoints=array;tree->mRootNode=nullptr;
    for(unsigned i=0;i<joints;i++){
        auto *j=array[i]=new(all+i) J3DJoint;
        const u8 *v=entries+64*half(remap+2*i);
        j->mJointIdx=i;j->mKind=half(v)&15;j->mMtxType=(half(v)>>4)&15;
        j->mIgnoreParentScaling=v[2]==1;
        j->mTransformInfo.mScale=xyz(v+4);
        j->mTransformInfo.mRotation={(s16)half(v+16),(s16)half(v+18),(s16)half(v+20)};
        j->mTransformInfo.mTranslation=xyz(v+24);
        j->mRadius=scalar(v+36);j->mMin=xyz(v+40);j->mMax=xyz(v+52);
    }
    J3DJoint **root=&tree->mRootNode;
    for(unsigned i=0;i<records;i++){
        unsigned kind=half(nodes+4*i),id=half(nodes+4*i+2);
        hierarchy[i]={(u16)kind,(u16)id};
        if(kind!=16)continue;
        if(parent[id]<0){*root=array[id];root=&array[id]->mParent;}
        else array[parent[id]]->appendChild(array[id]);
    }
    tree->mEnvelopeCnt=envelopes;tree->mEnvelopeMixCnt=counts;
    tree->mEnvelopeMixIdx=jointsByWeight;tree->mEnvelopeMixWeight=ratio;
    tree->mInvJointMtx=envelopes?inverse:nullptr;
    if(envelopes)__builtin_memcpy(counts,mix,envelopes);
    for(unsigned i=0;i<weights;i++){
        jointsByWeight[i]=half(ids+2*i);ratio[i]=scalar(values+4*i);
    }
    for(unsigned i=0;envelopes&&i<joints;i++){
        if(i>=inverseCount){PSMTXIdentity(inverse[i]);continue;}
        for(unsigned r=0;r<3;r++)for(unsigned c=0;c<4;c++)
            inverse[i][r][c]=scalar(inverses+48*i+16*r+4*c);
    }
    auto &d=tree->mMtxData;
    d.mCount=draws;d.mDrawMtxCount=rigid;d.mDrawMtxFlag=drawKind;d.mDrawMtxIdx=drawIndex;
    __builtin_memcpy(drawKind,kinds,draws);
    for(unsigned i=0;i<draws;i++)drawIndex[i]=half(indices+2*i);
    return arena.used;
}

// Rigid and blended positions share the same draw table. Compose once per
// draw matrix, never once per source vertex.
static float columnScale(const Mtx m,unsigned i){
    return __builtin_sqrtf(m[0][i]*m[0][i]+m[1][i]*m[1][i]+m[2][i]*m[2][i]);
}
void J3DCalcBBoardMtx(Mtx m){
    for(unsigned i=0;i<3;i++){
        float scale=columnScale(m,i);
        for(unsigned j=0;j<3;j++)m[j][i]=i==j?scale:0.f;
    }
}
void J3DCalcYBBoardMtx(Mtx m){
    // PAL keeps the entire Y column, including camera roll.
    float x=columnScale(m,0),z=columnScale(m,2);
    float y=m[1][1],t=m[2][1],len=__builtin_sqrtf(y*y+t*t);
    m[0][0]=x;m[1][0]=m[2][0]=m[0][2]=0.f;
    m[1][2]=len>0?-t*z/len:0.f;
    m[2][2]=len>0?y*z/len:z;
}
void J3DMtxBuffer::calcDrawMtx(u32 flags,const Vec &,const Mtx &view){
    auto &d=mJointTree->mMtxData;
    auto dst=getDrawMtxPtr();
    for(unsigned i=0;i<d.mCount;i++){
        unsigned id=d.mDrawMtxIdx[i];
        if(flags&J3DMODEL_SkinPosCpu)PSMTXCopy(view,dst[i]);
        else{
            PSMTXConcat(view,d.mDrawMtxFlag[i]?mWeightEnvelopeMatrices[id]:mWorldMatrices[id],dst[i]);
            if(!d.mDrawMtxFlag[i]){
                unsigned type=mJointTree->mJoints[id]->getMtxType();
                if(type==1)J3DCalcBBoardMtx(dst[i]);
                if(type==2)J3DCalcYBBoardMtx(dst[i]);
            }
        }
    }
}
void J3DPSCalcInverseTranspose(Mtx a,Mtx33 n){
    Mtx33 cof;
    for(unsigned i=0;i<3;i++){
        auto &v=a[(i+1)%3],&w=a[(i+2)%3];
        cof[i][0]=v[1]*w[2]-v[2]*w[1];
        cof[i][1]=v[2]*w[0]-v[0]*w[2];
        cof[i][2]=v[0]*w[1]-v[1]*w[0];
    }
    float det=a[0][0]*cof[0][0]+a[0][1]*cof[0][1]+a[0][2]*cof[0][2];
    // PAL J3DPSCalcInverseTranspose (8004f210..8004f21c): a singular
    // matrix returns without writing any of the previous normal matrix.
    if(det==0.f)return;
    float inv=1.f/det;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)n[i][j]=cof[i][j]*inv;
}
void J3DMtxBuffer::calcNrmMtx(){
    auto &d=mJointTree->mMtxData;
    auto draw=getDrawMtxPtr();
    auto normal=getNrmMtxPtr();
    for(unsigned i=0;i<d.mCount;i++){
        unsigned id=d.mDrawMtxIdx[i];
        // PAL 80079e44: rigid draws use their joint flag; enveloped
        // draws use the bitwise AND of all contributing joints' flags.
        // Do NOT invert a blend of unit-scale joints: although the blend
        // can be nonorthogonal, original J3D copies its basis verbatim.
        const auto flags=d.mDrawMtxFlag[i]?mEnvelopeScaleFlags:mScaleFlags;
        if(flags[id]==1){
            for(int r=0;r<3;r++)__builtin_memcpy(normal[i][r],draw[i][r],12);
        }else J3DPSCalcInverseTranspose(draw[i],normal[i]);
    }
}
void J3DModel::calcWeightEnvelopeMtx(){
    if(mMtxBuffer&&mMtxBuffer->mJointTree->mEnvelopeCnt)mMtxBuffer->calcWeightEnvelopeMtx();
}
extern "C" bool ddReusedDriverPose(J3DModel*);
void J3DModel::calc(){
    if(!mModelData||!mMtxBuffer)return;
    // Joint callbacks (including Jugem's rods) resolve their instance
    // through j3dSys. Preserve the parent when a callback evaluates a child.
    auto previous=j3dSys._38;
    j3dSys._38=this;
    if(mCalcCallBack)mCalcCallBack(this,0);
    if(!ddReusedDriverPose(this))mModelData->mJointTree.calc(mMtxBuffer,mModelScale,mPosMtx);
    calcWeightEnvelopeMtx();
    if(mCalcCallBack)mCalcCallBack(this,1);
    extern void ddInvalidatePoseView(J3DModel *);
    ddInvalidatePoseView(this);
    j3dSys._38=previous;
}
