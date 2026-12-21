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
        float k=(b-a)-span*left;
        float v=sq*(((right*span+a)-b)-k);
        return (((span*left+v)*r+a)+k*sq)-v;
    }else{
        float k=sq-r;
        float v=((r+r)*k-sq)*(a-b)+a;
        return v-dt*(r*left-(right*k+(left*k+left)));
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
    if(!out)return;
    if(joint>=_18||!mTable){identity(out);return;}
    unsigned frame=!(mCurrentFrame>0)?0:mCurrentFrame>=65535?65535:unsigned(mCurrentFrame+.5f);
    const u8 *p=(const u8*)mTable+36*joint;
    auto track=[frame](const u8 *q){
        unsigned n=be16(q);
        return be16(q+2)+(frame<n?frame:n-1);
    };
    for(unsigned i=0;i<3;i++,p+=12){
        float scale=be16(p)?value<false>(mScaleVals,track(p)):1;
        s16 rot=be16(p+4)?(s16)be16((const u8*)mRotationVals+2*track(p+4)):0;
        float trans=be16(p+8)?value<false>(mTranslationVals,track(p+8)):0;
        __builtin_memcpy((u8*)&out->mScale+4*i,&scale,4);
        __builtin_memcpy((u8*)&out->mRotation+2*i,&rot,2);
        __builtin_memcpy((u8*)&out->mTranslation+4*i,&trans,4);
    }
}
void J3DAnmTransformKey::calcTransform(float time,u16 joint,J3DTransformInfo *out) const{
    if(!out)return;
    if(joint>=_18||!mTable){identity(out);return;}
    const u8 *p=(const u8*)mTable+54*joint;
    for(unsigned i=0;i<3;i++,p+=18){
        float scale=sample<false>(mScaleVals,p,time,1);
        s16 rot=angle(sample<true>(mRotationVals,p+6,time,0),_20);
        float trans=sample<false>(mTranslationVals,p+12,time,0);
        __builtin_memcpy((u8*)&out->mScale+4*i,&scale,4);
        __builtin_memcpy((u8*)&out->mRotation+2*i,&rot,2);
        __builtin_memcpy((u8*)&out->mTranslation+4*i,&trans,4);
    }
}

extern "C" J3DAnmTransform *ddLoadMotion(const void *src,unsigned capacity){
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
        auto *a=new J3DAnmTransformKey;
        if(!a)return nullptr;
        a->_20=b[9];a->mTable=(J3DAnmTransformKeyTable*)(b+table);motion=a;
    }else{
        auto *a=new J3DAnmTransformFull;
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
J3DAnmBase *J3DAnmLoaderDataBase::load(const void *src,J3DAnmLoaderDataBaseFlag flag){
    if(!src||flag!=J3DLOADER_UNK_FLAG0)return nullptr;
    u32 bytes=ddResidentBytes(src);
    if(!bytes){
        JKRHeap *heap=JKRHeap::findFromRoot((void*)src);
        if(!heap||(u32)heap->getEndAddr()<=(u32)src)return nullptr;
        bytes=(u32)heap->getEndAddr()-(u32)src;
    }
    if(auto cluster=ddLoadClusterMotion(src,bytes))return cluster;
    if(auto motion=ddLoadMotion(src,bytes))return motion;
    return ddLoadMaterialMotion(src,bytes);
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
