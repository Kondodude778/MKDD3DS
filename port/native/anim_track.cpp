// PAL 8005875c, 800592bc, 800594d4, 800598d8, 80059b50 and 80059e0c.
// Material tracks have already been decoded to native byte order.
#include "JSystem/J3D/J3DMaterialAnm.h"
#include "JSystem/J3D/J3DTransform.h"

namespace {
using Key=J3DAnmKeyTableBase;
inline float ddTrackFused(float a,float b,float c){return float(double(a)*double(b)+double(c));}
template<class T> float curve(const Key &key,const T *pool,float time,float empty=0.f){
    unsigned n=key.mMaxFrame;
    if(!n||!pool)return empty;
    auto p=pool+key.mOffset;
    if(n==1)return p[0];
    const unsigned stride=key.mType?4:3;
    if(time<p[0])return p[1];
    auto last=p+(n-1)*stride;
    if(time>=last[0])return last[1];
    while(n>1){
        unsigned half=n/2;
        auto mid=p+half*stride;
        if(time>=mid[0]){p=mid;n-=half;}else n=half;
    }
    const float span=p[stride]-p[0],dt=time-p[0];
    if(!(span>0))return p[1];
    // Keep the operation order of the float and signed J3D Hermite paths.
    const float r=dt/span,sq=r*r,a=p[1],b=p[stride+1];
    const float left=p[stride-1],right=p[stride+2];
    if constexpr(sizeof(T)==2){
        const float k=-ddTrackFused(span,left,-(b-a));
        const float v=sq*((ddTrackFused(right,span,a)-b)-k);
        float p=ddTrackFused(span,left,v);
        p=ddTrackFused(p,r,a);
        p=ddTrackFused(k,sq,p);
        return p-v;
    }else{
        const float k=sq-r;
        float v=ddTrackFused(r+r,k,-sq);
        float z=ddTrackFused(left,k,left);
        v=ddTrackFused(v,a-b,a);
        z=ddTrackFused(right,k,z);
        z=ddTrackFused(r,left,-z);
        return -ddTrackFused(dt,z,-v);
    }
}
template<class T> T field(const Key &key,const s16 *pool,float time){
    if(!pool||!key.mMaxFrame)return 0;
    // A constant is a direct store. Only interpolated results saturate.
    if(key.mMaxFrame==1)return static_cast<T>(pool[key.mOffset]);
    float x=curve(key,pool,time);
    constexpr int lo=sizeof(T)==2?-1024:0,hi=sizeof(T)==2?1023:255;
    return static_cast<T>(x<=lo?lo:x>=hi?hi:int(x));
}
template<class T> T step(const u16 *row,const T *pool,float time){
    unsigned count=row[0];
    if(!count||!pool)return 0;
    unsigned i=!(time>0)?0:time>=count?count-1:unsigned(time);
    return pool[row[1]+i];
}
}
void J3DAnmTextureSRTKey::calcTransform(f32 time,u16 i,J3DTextureSRTInfo *out)const{
    auto rows=_10+3u*i;
    out->mScaleX=curve(rows[0].mScaleInfo,_1C,time,1.f);
    out->mScaleY=curve(rows[1].mScaleInfo,_1C,time,1.f);
    float angle=curve(rows[2].mRotationInfo,_20,time);
    out->mRotation=(_0C<16 && angle>=-2147483648.f && angle<2147483648.f)
        ?s16(unsigned(int(angle))<<_0C):0;
    out->mTranslationX=curve(rows[0].mTranslationInfo,_24,time);
    out->mTranslationY=curve(rows[1].mTranslationInfo,_24,time);
}
void J3DAnmTexPattern::getTexNo(u16 i,u16 *out)const{
    *out=step(mAnmTable[i].mData[0],_0C,getFrame());
}
void J3DAnmColorFull::getColor(u16 i,GXColor *out)const{
    auto k=mTable[i].mData;
    float t=getFrame();
    *out={step(k[0],_2C,t),step(k[1],_30,t),step(k[2],_34,t),step(k[3],_38,t)};
}
void J3DAnmColorKey::getColor(u16 i,GXColor *out)const{
    auto k=mTable[i].mColorInfo;
    float t=getFrame();
    *out={field<u8>(k[0],_2C,t),field<u8>(k[1],_30,t),field<u8>(k[2],_34,t),field<u8>(k[3],_38,t)};
}
void J3DAnmTevRegKey::getTevColorReg(u16 i,GXColorS10 *out)const{
    auto k=mCRegKeyTable[i].mTables;
    float t=getFrame();
    *out={field<s16>(k[0],mCRedVals,t),field<s16>(k[1],mCGreenVals,t),
          field<s16>(k[2],mCBlueVals,t),field<s16>(k[3],mCAlphaVals,t)};
}
void J3DAnmTevRegKey::getTevKonstReg(u16 i,GXColor *out)const{
    auto k=mKRegKeyTable[i].mTables;
    float t=getFrame();
    *out={field<u8>(k[0],mKRedVals,t),field<u8>(k[1],mKGreenVals,t),
          field<u8>(k[2],mKBlueVals,t),field<u8>(k[3],mKAlphaVals,t)};
}

#include "JSystem/J3D/J3DAnmCluster.h"
float J3DAnmCluster::getWeight(u16)const{return 1.f;}
float J3DAnmClusterKey::getWeight(u16 i)const{
    return curve(mTables[i],_0C,getFrame(),1.f);
}
