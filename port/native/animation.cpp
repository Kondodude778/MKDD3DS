#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DFrameCtrl.h"
#include "JSystem/J3D/J3DTransform.h"
#include "JSystem/JKernel/JKRHeap.h"

static_assert(sizeof(J3DFrameCtrl)==20 && sizeof(J3DTransformInfo)==32);
static_assert(sizeof(J3DAnmTransformFull)==36 && sizeof(J3DAnmTransformKey)==40);

void J3DFrameCtrl::init(s16 end){
    mAttr=2;mStartFrame=mLoop=0;mEndFrame=end;reset();
}
void J3DFrameCtrl::update(){
    mState=0;
    mFrame+=mRate;
    const float a=mStartFrame,b=mEndFrame;
    switch(mAttr){
    case 0:case 1:
        if(mFrame<a||mFrame>=b){
            mFrame=mFrame>=b&&!mAttr?b-.001f:a;
            mState=1;mRate=0;
        }
        break;
    case 2:
        if(mFrame<a){
            mState=2;
            float span=mLoop-a;
            if(span>0)mFrame+=span*__builtin_ceilf((a-mFrame)/span);
        }
        if(mFrame>=b){
            mState=2;
            float span=b-mLoop;
            if(span>0)mFrame-=span*(1+__builtin_floorf((mFrame-b)/span));
        }
        break;
    case 3:case 4:{
        float high=mAttr==4?b-1:b;
        if(mFrame>=high){mFrame=high-(mFrame-high);mRate=-mRate;}
        if(mFrame<a){
            mFrame=a-(mFrame-a);
            if(mAttr==3){mRate=0;mState=1;}
            else{mRate=-mRate;mState=2;}
        }
        break;
    }
    }
}

// The animation object borrows the archive, as on the original platform.
// Treat resource tables as immutable. ARMv6 REV/REV16 read their big-endian
// entries directly, without a second copy for every instance of a driver.
namespace {
inline unsigned be16(const u8 *p){
    u16 v;__builtin_memcpy(&v,p,2);return __builtin_bswap16(v);
}
inline unsigned be32(const u8 *p){
    unsigned v;__builtin_memcpy(&v,p,4);return __builtin_bswap32(v);
}
template<bool rotation> inline float value(const void *base,unsigned index){
    auto p=static_cast<const u8*>(base);
    if constexpr(rotation)return (s16)be16(p+index*2);
    unsigned v=be32(p+index*4);
    float f;__builtin_memcpy(&f,&v,4);return f;
}
inline float ddBckFused(float x,float y,float z){return float(double(x)*double(y)+double(z));}
template<bool rotation> float sample(const void *pool,const u8 *desc,float time,float fallback){
    unsigned n=be16(desc),i=be16(desc+2);
    if(!n)return fallback;
    if(n==1)return value<rotation>(pool,i);
    unsigned step=3+be16(desc+4);
    auto get=[&](unsigned j){return value<rotation>(pool,j);};
    if(time<get(i))return get(i+1);
    unsigned last=i+(n-1)*step;
    if(time>=get(last))return get(last+1);
    while(n>1){
        unsigned mid=n/2;
        if(time>=get(i+mid*step)){i+=mid*step;n-=mid;}
        else n=mid;
    }
    float span=get(i+step)-get(i),dt=time-get(i);
    if(!(span>0))return get(i+1);
    float r=dt/span,sq=r*r,a=get(i+1),b=get(i+step+1);
    float left=get(i+step-1),right=get(i+step+2);
    if constexpr(rotation){
        float k=-ddBckFused(span,left,-(b-a));
        float v=sq*((ddBckFused(right,span,a)-b)-k);
        float p=ddBckFused(span,left,v);
        p=ddBckFused(p,r,a);
        p=ddBckFused(k,sq,p);
        return p-v;
    }else{
        float k=sq-r;
        float v=ddBckFused(r+r,k,-sq);
        float z=ddBckFused(left,k,left);
        v=ddBckFused(v,a-b,a);
        z=ddBckFused(right,k,z);
        z=ddBckFused(r,left,-z);
        return -ddBckFused(dt,z,-v);
    }
}
inline s16 angle(float x,unsigned shift){
    if(!(x>=-2147483648.f&&x<2147483648.f))return 0;
    return (s16)((unsigned)(int)x<<shift);
}
inline void identity(J3DTransformInfo *out){
    out->mScale={1,1,1};out->mRotation={0,0,0};out->mTranslation={0,0,0};
}
}
void J3DAnmTransformFull::getTransform(u16 joint,J3DTransformInfo *out) const{
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(!out)return;
    // Byte operations must remain byte operations even with -munaligned-access.
    // This object itself is a valid, naturally aligned J3DAnmTransformFull.
    auto slow=[](const u8 *q,const void *sc,const void *rr,const void *tr,
                 unsigned frame,volatile u8 *dest) __attribute__((noinline,cold)){
        auto big=[](const volatile u8 *p,unsigned n){
            unsigned v=0;
            do{v=(v<<8)|*p++;}while(--n);
            return v;
        };
        for(unsigned axis=0;axis<3;++axis)for(unsigned channel=0;channel<3;++channel){
            unsigned i=axis*3+channel;
            unsigned width=channel==1?2:4;
            unsigned rec=q?big(q+4*i,4):0;
            unsigned n=rec>>16;
            unsigned value=channel==0?0x3f800000u:0u;
            if(n){
                const u8 *base=(const u8*)(channel==1?rr:channel?tr:sc);
                value=big(base+width*((rec&65535u)+(frame<n?frame:n-1)),width);
            }
            volatile u8 *x=dest+(channel==1?12:channel?20:0)+axis*width;
            do{*x++=(u8)value;value>>=8;}while(--width);
        }
    };
    static_assert(alignof(J3DTransformInfo)>=4);
    if(joint>=_18||!mTable){
        if((unsigned)out&3u)slow(nullptr,nullptr,nullptr,nullptr,0,(u8*)out);
        else identity(out);
        return;
    }
    unsigned frame=!(mCurrentFrame>0)?0:mCurrentFrame>=65535?65535:unsigned(mCurrentFrame+.5f);
    const u8 *p=(const u8*)mTable+36*joint;
    // p, scale, translation and out require 4 bytes, rotation only 2.
    if(((unsigned)p|(unsigned)mScaleVals|(unsigned)mTranslationVals|
        (unsigned)out|((unsigned)mRotationVals<<1))&3u){
        slow(p,mScaleVals,mRotationVals,mTranslationVals,frame,(u8*)out);
        return;
    }
    // Shared ANF1 scale #0 if all scale descriptors are one-sample, index zero.
    // The remaining channels use the B107 clamp before adding the
    // low 16-bit base. A zero count never dereferences its sample pointer.
    // ANF185: Equal rotation descriptors share a byte bias of -2*(length<<16).
    // ARM integer arithmetic wraps before memory access. Only the resulting
    // pool + 2*(base + clamped frame) addresses are loaded. Translation
    // axes with a shared non-unit length also share the frame clamp.
    // ANF180lean. Read the first four descriptors as a block. When all
    // rotation lengths agree, clamp once for the three independent bases.
    // Empty descriptors have a zero base-independent result. Never write
    // the padding between the last rotation and the translation.
    auto *scale180=mScaleVals;
    __asm__ volatile(
            "ldmia %[p], {r0,r6,r7,lr}\n"
            "cmp r0, #256\n"
            "cmpeq lr, #256\n"
            "ldreq lr,[%[p],#24]\n"
            "cmpeq lr, #256\n"
            "bne 90f\n"
            "ldr r0, [%[s]]\n"
            "ldr %[s], [%[p], #20]\n"
            "ldr lr, [%[p], #32]\n"
            "rev r0, r0\n"
            "str r0, [%[o]]\n"
            "str r0, [%[o], #4]\n"
            "str r0, [%[o], #8]\n"
            "rev r7,r7\n"
            "rev %[s],%[s]\n"
            "rev lr,lr\n"
            "mov r0,r7,lsr #16\n"
            "cmp r0,#1\n"
            "cmpeq r0,%[s],lsr #16\n"
            "cmpeq r0,lr,lsr #16\n"
            "bne 71f\n"
            "sub r0,%[t],#0x40000\n"
            "ldr r7,[r0,r7,lsl #2]\n"
            "ldr %[s],[r0,%[s],lsl #2]\n"
            "ldr lr,[r0,lr,lsl #2]\n"
            "rev r7,r7\n"
            "rev %[s],%[s]\n"
            "rev lr,lr\n"
            "str r7,[%[o],#20]\n"
            "str %[s],[%[o],#24]\n"
            "str lr,[%[o],#28]\n"
            "72:\n"
            "ldr r7,[%[p],#16]\n"
            "ldr lr,[%[p],#28]\n"
            "rev r6,r6\n"
            "rev r7,r7\n"
            "rev lr,lr\n"
            "mov r0,r6,lsr #16\n"
            "cmp r0,r7,lsr #16\n"
            "cmpeq r0,lr,lsr #16\n"
            "bne 73f\n"
            "sub %[s],%[r],r0,lsl #17\n"
            "subs r0,r0,#1\n"
            "blo 74f\n"
            "cmp r0,%[f]\n"
            "movhi r0,%[f]\n"
            "add r0,%[s],r0,lsl #1\n"
            "add r6,r0,r6,lsl #1\n"
            "add r7,r0,r7,lsl #1\n"
            "add lr,r0,lr,lsl #1\n"
            "ldrh r6,[r6]\n"
            "ldrh r7,[r7]\n"
            "ldrh lr,[lr]\n"
            "pkhbt r6,r6,r7,lsl #16\n"
            "rev16 lr,lr\n"
            "rev16 r6,r6\n"
            "str r6,[%[o],#12]\n"
            "strh lr,[%[o],#16]\n"
            "b 99f\n"
            "74:\n"
            "mov r0,#0\n"
            "str r0,[%[o],#12]\n"
            "strh r0,[%[o],#16]\n"
            "b 99f\n"
            "73:\n"
            "movs r0,r6,lsr #16\n"
            "beq 150f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah r6,r0,r6\n"
            "lsl r6,r6,#1\n"
            "ldrh r6,[%[r],r6]\n"
            "rev16 r6,r6\n"
            "50: strh r6,[%[o],#12]\n"
            "movs r0,r7,lsr #16\n"
            "beq 151f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah r7,r0,r7\n"
            "lsl r7,r7,#1\n"
            "ldrh r7,[%[r],r7]\n"
            "rev16 r7,r7\n"
            "51: strh r7,[%[o],#14]\n"
            "movs r0,lr,lsr #16\n"
            "beq 152f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah lr,r0,lr\n"
            "lsl lr,lr,#1\n"
            "ldrh lr,[%[r],lr]\n"
            "rev16 lr,lr\n"
            "52: strh lr,[%[o],#16]\n"
            "b 99f\n"
            "71:\n"
            "cmp r0,%[s],lsr #16\n"
            "cmpeq r0,lr,lsr #16\n"
            "bne 75f\n"
            "subs r0,r0,#1\n"
            "blo 76f\n"
            "cmp r0,%[f]\n"
            "movhi r0,%[f]\n"
            "uxtah r7,r0,r7\n"
            "uxtah %[s],r0,%[s]\n"
            "uxtah lr,r0,lr\n"
            "ldr r7,[%[t],r7,lsl #2]\n"
            "ldr %[s],[%[t],%[s],lsl #2]\n"
            "ldr lr,[%[t],lr,lsl #2]\n"
            "rev r7,r7\n"
            "rev %[s],%[s]\n"
            "rev lr,lr\n"
            "str r7,[%[o],#20]\n"
            "str %[s],[%[o],#24]\n"
            "str lr,[%[o],#28]\n"
            "b 72b\n"
            "76:\n"
            "mov r0,#0\n"
            "str r0,[%[o],#20]\n"
            "str r0,[%[o],#24]\n"
            "str r0,[%[o],#28]\n"
            "b 72b\n"
            "75:\n"
            "movs r0,r0\n"
            "beq 140f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah r7,r0,r7\n"
            "ldr r7,[%[t],r7,lsl #2]\n"
            "rev r7,r7\n"
            "40: str r7,[%[o],#20]\n"
            "movs r0,%[s],lsr #16\n"
            "beq 141f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah %[s],r0,%[s]\n"
            "ldr %[s],[%[t],%[s],lsl #2]\n"
            "rev %[s],%[s]\n"
            "41: str %[s],[%[o],#24]\n"
            "movs r0,lr,lsr #16\n"
            "beq 142f\n"
            "cmp r0,%[f]\n"
            "subls r0,r0,#1\n"
            "movhi r0,%[f]\n"
            "uxtah lr,r0,lr\n"
            "ldr lr,[%[t],lr,lsl #2]\n"
            "rev lr,lr\n"
            "42: str lr,[%[o],#28]\n"
            "b 72b\n"
            "140: mov r7,#0\n"
            "b 40b\n"
            "141: mov %[s],#0\n"
            "b 41b\n"
            "142: mov lr,#0\n"
            "b 42b\n"
            "150: mov r6,#0\n"
            "b 50b\n"
            "151: mov r7,#0\n"
            "b 51b\n"
            "152: mov lr,#0\n"
            "b 52b\n"
            "90:\n"
            "ldr r0, [%[p], #0]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 20f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[s], r6, lsl #2]\n"
            "rev r6, r6\n"
            "10: str r6, [%[o], #0]\n"
            "ldr r0, [%[p], #4]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 21f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "lsl r6, r6, #1\n"
            "ldrh r6, [%[r], r6]\n"
            "rev16 r6, r6\n"
            "11: strh r6, [%[o], #12]\n"
            "ldr r0, [%[p], #8]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 22f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[t], r6, lsl #2]\n"
            "rev r6, r6\n"
            "12: str r6, [%[o], #20]\n"
            "ldr r0, [%[p], #12]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 23f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[s], r6, lsl #2]\n"
            "rev r6, r6\n"
            "13: str r6, [%[o], #4]\n"
            "ldr r0, [%[p], #16]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 24f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "lsl r6, r6, #1\n"
            "ldrh r6, [%[r], r6]\n"
            "rev16 r6, r6\n"
            "14: strh r6, [%[o], #14]\n"
            "ldr r0, [%[p], #20]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 25f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[t], r6, lsl #2]\n"
            "rev r6, r6\n"
            "15: str r6, [%[o], #24]\n"
            "ldr r0, [%[p], #24]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 26f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[s], r6, lsl #2]\n"
            "rev r6, r6\n"
            "16: str r6, [%[o], #8]\n"
            "ldr r0, [%[p], #28]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 27f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "lsl r6, r6, #1\n"
            "ldrh r6, [%[r], r6]\n"
            "rev16 r6, r6\n"
            "17: strh r6, [%[o], #16]\n"
            "ldr r0, [%[p], #32]\n"
            "rev r0, r0\n"
            "movs r6, r0, lsr #16\n"
            "beq 28f\n"
            "cmp r6, %[f]\n"
            "subls r6, r6, #1\n"
            "movhi r6, %[f]\n"
            "uxtah r6, r6, r0\n"
            "ldr r6, [%[t], r6, lsl #2]\n"
            "rev r6, r6\n"
            "18: str r6, [%[o], #28]\n"
            "b 99f\n"
            "20: mov r6, #0x3f800000\n"
            "b 10b\n"
            "21: mov r6, #0\n"
            "b 11b\n"
            "22: mov r6, #0\n"
            "b 12b\n"
            "23: mov r6, #0x3f800000\n"
            "b 13b\n"
            "24: mov r6, #0\n"
            "b 14b\n"
            "25: mov r6, #0\n"
            "b 15b\n"
            "26: mov r6, #0x3f800000\n"
            "b 16b\n"
            "27: mov r6, #0\n"
            "b 17b\n"
            "28: mov r6, #0\n"
            "b 18b\n"
            "99:\n"
        : [s]"+&r"(scale180)
        : [p]"r"(p), [o]"r"(out), [r]"r"(mRotationVals),
          [t]"r"(mTranslationVals), [f]"r"(frame)
        : "r0","r6","r7","lr","cc","memory");
    return;
#else
    if(!out)return;
    if(joint>=_18||!mTable){identity(out);return;}
    unsigned frame=!(mCurrentFrame>0)?0:mCurrentFrame>=65535?65535:unsigned(mCurrentFrame+.5f);
    const u8 *p=(const u8*)mTable+36*joint;
    // ANF1 packs the sample count and the first index in one big-endian
    // four-byte record. be32 uses memcpy, so no stronger alignment is required.
    auto track=[frame](unsigned desc){
        const unsigned n=desc>>16;
        return (desc&65535u)+(frame<n?frame:n-1);
    };
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++,p+=12){
        const unsigned x=be32(p), y=be32(p+4), z=be32(p+8);
        const unsigned scale=x>>16?be32((const u8*)mScaleVals+4*track(x)):0x3f800000u;
        const u16 rot=y>>16?be16((const u8*)mRotationVals+2*track(y)):0;
        const unsigned trans=z>>16?be32((const u8*)mTranslationVals+4*track(z)):0;
        __builtin_memcpy((u8*)&out->mScale+4*i,&scale,4);
        __builtin_memcpy((u8*)&out->mRotation+2*i,&rot,2);
        __builtin_memcpy((u8*)&out->mTranslation+4*i,&trans,4);
    }
#endif
}
void J3DAnmTransformKey::calcTransform(float time,u16 joint,J3DTransformInfo *out) const{
    if(!out)return;
    if(joint>=_18||!mTable){identity(out);return;}
    const u8 *p=(const u8*)mTable+54*joint;
    // A141. Single-key float tracks are opaque big-endian bit patterns.
    // A single rotation always fits s16 exactly, so widening to float and
    // narrowing back to int before the unsigned shift cannot change a bit.
    auto scalar141=[time](const void *pool,const u8 *d,float fallback){
        if(be16(d)==1)return value<false>(pool,be16(d+2));
        return sample<false>(pool,d,time,fallback);
    };
    for(unsigned i=0;i<3;i++,p+=18){
        float scale=scalar141(mScaleVals,p,1);
        s16 rot;
        if(be16(p+6)==1){
            const auto v=be16((const u8*)mRotationVals+2*be16(p+8));
            rot=(s16)(v<<_20);
        }else rot=angle(sample<true>(mRotationVals,p+6,time,0),_20);
        float trans=scalar141(mTranslationVals,p+12,0);
        __builtin_memcpy((u8*)&out->mScale+4*i,&scale,4);
        __builtin_memcpy((u8*)&out->mRotation+2*i,&rot,2);
        __builtin_memcpy((u8*)&out->mTranslation+4*i,&trans,4);
    }
}


// J164. Only the loader's immutable, bounds-checked ANK1 records qualify.
// Memoize the local channels, never the pose, clock or world-space results.
namespace {
struct Key164 final: J3DAnmTransformKey {
    struct Entry {
        const Key164 *owner;
        unsigned epoch,frame,id;
        J3DTransformInfo pose;
    };
    static Entry slots[128];
    static unsigned generation,worker;
    Key164(){
        // A course heap may vanish without destructors and return the exact
        // same object and track addresses. Retire all slots on every load.
        __atomic_add_fetch(&generation,1u,__ATOMIC_RELAXED);
    }
    static inline void channels(J3DTransformInfo *out,const J3DTransformInfo *in){
        // J3D doesn't assign the two padding bytes after the rotation.
        __builtin_memcpy(out,in,18);
        __builtin_memcpy(&out->mTranslation,&in->mTranslation,12);
    }
    void getTransform(u16 id,J3DTransformInfo *out) const override {
        if(!out)return;
        const float sample=mCurrentFrame;
        unsigned me;
        __asm__ volatile("mrc p15,0,%0,c13,c0,3":"=r"(me));
        me|=1;
        unsigned owner=__atomic_load_n(&worker,__ATOMIC_RELAXED);
        if(__builtin_expect(owner!=me,0)){
            unsigned empty=0;
            if(owner||!__atomic_compare_exchange_n(&worker,&empty,me,false,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){
                calcTransform(sample,id,out);return;
            }
        }
        unsigned frame;__builtin_memcpy(&frame,&sample,4);
        auto &slot=slots[(((unsigned long)this>>2)*17+id)&127];
        unsigned gen=__atomic_load_n(&generation,__ATOMIC_RELAXED);
        if(slot.owner==this&&slot.epoch==gen&&slot.frame==frame&&slot.id==id){
            channels(out,&slot.pose);
            return;
        }
        calcTransform(sample,id,out);
        slot.owner=this;slot.epoch=gen;slot.frame=frame;slot.id=id;
        channels(&slot.pose,out);
    }
};
static_assert(sizeof(Key164)==sizeof(J3DAnmTransformKey));
Key164::Entry Key164::slots[128];
unsigned Key164::generation,Key164::worker;
}
// Fractional position is a control sample, not a playback tick.
// Leave ordinary full-frame playback, AI and keyed clips alone.
struct DDLean126 final: J3DAnmTransformFull {
 void getTransform(u16 joint,J3DTransformInfo *out)const override {
    if(!out)return;
    float t=mCurrentFrame;
    if(!(t>0.f && t<65535.f)||!mTable||joint>=_18||t==float(unsigned(t))){
        J3DAnmTransformFull::getTransform(joint,out);return;
    }
    const unsigned i=unsigned(t);
    const float f=t-i;
    const u8 *p=(const u8*)mTable+36*joint;
    auto lerp=[&](unsigned desc,const float *pool,float fallback){
        unsigned n=desc>>16,base=desc&65535u;
        if(!n)return fallback;
        if(i>=n-1)return value<false>(pool,base+n-1);
        float a=value<false>(pool,base+i);
        return a+f*(value<false>(pool,base+i+1)-a);
    };
    for(unsigned j=0;j<3;++j,p+=12){
        float scale=lerp(be32(p),mScaleVals,1.f),pos=lerp(be32(p+8),mTranslationVals,0.f);
        unsigned n=be16(p+4),base=be16(p+6);
        s16 rot=0;
        if(n){
            auto q=(const u8*)mRotationVals+2*(base+(i<n?i:n-1));
            rot=s16(be16(q));
            if(i+1<n){
                const s16 delta=s16(int(be16(q+2))-int(rot));
                rot=s16(int(rot)+int(f*delta+(delta<0?-.5f:.5f)));
            }
        }
        __builtin_memcpy((u8*)&out->mScale+4*j,&scale,4);
        __builtin_memcpy((u8*)&out->mTranslation+4*j,&pos,4);
        __builtin_memcpy((u8*)&out->mRotation+2*j,&rot,2);
    }
 }
};
static J3DAnmTransform *ddReadMotion126(const void *src,unsigned capacity,bool lean){
    const u8 *data=(const u8*)src;
    if(!data||capacity<68||be32(data)!=0x4a334431)return nullptr;
    unsigned size=be32(data+8),kind=be32(data+4);
    // PAL RARC drops up to 31 bytes of final alignment. Never extend a
    // table into that padding, even when the file header includes it.
    if((size>capacity&&((size&31)||size-capacity>=32))||size<68||!be32(data+12))return nullptr;
    const u8 *b=data+32;
    unsigned bytes=be32(b+4);
    bool key=kind==0x62636b31&&be32(b)==0x414e4b31;
    if(!key&&!(kind==0x62636131&&be32(b)==0x414e4631))return nullptr;
    if(bytes<36||bytes>size-32||(key&&b[9]>15)||be16(b+10)>32767)return nullptr;
    if(bytes>capacity-32)bytes=capacity-32;
    unsigned n=be16(b+12),step=key?6:4,table=be32(b+20);
    if(!n||table<36||table>bytes||n>(bytes-table)/(9*step))return nullptr;
    unsigned count[3],offset[3];
    for(unsigned c=0;c<3;c++){
        count[c]=be16(b+14+2*c);
        offset[c]=be32(b+24+4*c);
        if(offset[c]>bytes||count[c]>(bytes-offset[c])/(c==1?2:4)||
           (count[c]&&offset[c]<36))return nullptr;
    }
    const u8 *q=b+table;
    for(unsigned j=0;j<n*3;j++)for(unsigned c=0;c<3;c++,q+=step){
        unsigned len=be16(q),first=be16(q+2);
        if(!len)continue;
        if(key&&len>1){
            unsigned type=be16(q+4);
            if(type>1)return nullptr;
            len*=3+type;
        }
        if(first>count[c]||len>count[c]-first)return nullptr;
    }
    J3DAnmTransform *motion;
    if(key){
        auto *a=new Key164;
        if(!a)return nullptr;
        a->_20=b[9];a->mTable=(J3DAnmTransformKeyTable*)(b+table);motion=a;
    }else{
        J3DAnmTransformFull *a=lean?new DDLean126:new J3DAnmTransformFull;
        if(!a)return nullptr;
        a->mTable=(J3DAnmTransformFullTable*)(b+table);motion=a;
    }
    motion->mAttribute=b[8];motion->mMaxFrame=be16(b+10);
    motion->_18=n;motion->_1A=count[0];motion->_1C=count[1];motion->_1E=count[2];
    motion->mScaleVals=(float*)(b+offset[0]);
    motion->mRotationVals=(s16*)(b+offset[1]);
    motion->mTranslationVals=(float*)(b+offset[2]);
    return motion;
}
extern "C" J3DAnmBase *ddLoadClusterMotion(const void*,unsigned);
extern "C" J3DAnmBase *ddLoadMaterialMotion(const void*,unsigned);
extern "C" u32 ddResidentBytes(const void*);
extern "C" J3DAnmTransform *ddLoadMotion(const void *src,unsigned capacity){
    return ddReadMotion126(src,capacity,false);
}
static J3DAnmBase *ddReadAnm126(const void *src,J3DAnmLoaderDataBaseFlag flag,bool lean){
    if(!src||flag!=J3DLOADER_UNK_FLAG0)return nullptr;
    u32 bytes=ddResidentBytes(src);
    if(!bytes){
        JKRHeap *heap=JKRHeap::findFromRoot((void*)src);
        if(!heap||(u32)heap->getEndAddr()<=(u32)src)return nullptr;
        bytes=(u32)heap->getEndAddr()-(u32)src;
    }
    if(auto cluster=ddLoadClusterMotion(src,bytes))return cluster;
    if(auto motion=ddReadMotion126(src,bytes,lean))return motion;
    return ddLoadMaterialMotion(src,bytes);
}
extern "C" J3DAnmBase *ddLean126(const void *src){
    return ddReadAnm126(src,J3DLOADER_UNK_FLAG0,true);
}
J3DAnmBase *J3DAnmLoaderDataBase::load(const void *src,J3DAnmLoaderDataBaseFlag flag){
    return ddReadAnm126(src,flag,false);
}

#include "JSystem/JMath/JMath.h"
Mtx j3dDefaultMtx={{1,0,0,0},{0,1,0,0},{0,0,1,0}};
void J3DGetTranslateRotateMtx(short x,short y,short z,float tx,float ty,float tz,Mtx m){
    const float sx=JMASinShort(x),cx=JMACosShort(x);
    const float sy=JMASinShort(y),cy=JMACosShort(y);
    const float sz=JMASinShort(z),cz=JMACosShort(z);
    const float xz=sx*cz,xx=cx*cz,zz=sx*sz,zx=cx*sz;
    m[0][0]=cz*cy;m[0][1]=xz*sy-zx;m[0][2]=xx*sy+zz;m[0][3]=tx;
    m[1][0]=sz*cy;m[1][1]=zz*sy+xx;m[1][2]=zx*sy-xz;m[1][3]=ty;
    m[2][0]=-sy;m[2][1]=cy*sx;m[2][2]=cy*cx;m[2][3]=tz;
}
void J3DGetTranslateRotateMtx(const J3DTransformInfo &t,Mtx m){
    const auto &r=t.mRotation;
    const auto &v=t.mTranslation;
    J3DGetTranslateRotateMtx(r.x,r.y,r.z,v.x,v.y,v.z,m);
}
