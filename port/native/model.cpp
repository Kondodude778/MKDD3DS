#include "JSystem/J3D/J3DSys.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "JSystem/J3D/J3DColorBlock.h"
#include "JSystem/J3D/J3DPE.h"
#include "JSystem/J3D/J3DTexMtx.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JMath/JMath.h"
#include "model_asset.h"
extern "C" const unsigned char *ddAssets307[61];

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && defined(__ARM_PCS_VFP)
// J43's ARM11 libm fmaf uses a VFPv2 double intermediate, NOT single
// precision VMLA. Inline that same sequence in the SRT and projection
// calculations. Keep order, rounding, NaN propagation and FPSCR effects.
static __attribute__((always_inline)) inline float ddMaterialFma44(float x,float y,float z){
    double a,b,c;
    float out;
    __asm__ volatile(
        "vcvt.f64.f32 %P1,%4\n"
        "vcvt.f64.f32 %P2,%5\n"
        "vcvt.f64.f32 %P3,%6\n"
        "vmla.f64 %P3,%P1,%P2\n"
        "vcvt.f32.f64 %0,%P3"
        : "=t"(out),"=&w"(a),"=&w"(b),"=&w"(c) : "t"(x),"t"(y),"t"(z));
    return out;
}
#else
static inline float ddMaterialFma44(float x,float y,float z){return __builtin_fmaf(x,y,z);}
#endif
#define __builtin_fmaf ddMaterialFma44
#include "texture_srt.h"
#include "position_projection77.h"
#undef __builtin_fmaf


const J3DColorChanInfo j3dDefaultColorChanInfo={0,1,0,0,2,0,0,0};
const J3DTexCoordInfo j3dDefaultTexCoordInfo[8]={{1,4,60,0}};
const J3DNBTScaleInfo j3dDefaultNBTScaleInfo={0,{1,1,1}};
const u16 j3dDefaultZModeID=23;
#define Z(e,f) e,f,0,e,f,1
#define ROW(e) Z(e,0),Z(e,1),Z(e,2),Z(e,3),Z(e,4),Z(e,5),Z(e,6),Z(e,7)
u8 j3dZModeTable[96]={ROW(0),ROW(1)};
#undef ROW
#undef Z

J3DVertexData::J3DVertexData(){__builtin_memset(this,0,sizeof *this);}
void J3DVertexBuffer::init(){__builtin_memset(this,0,sizeof *this);}
J3DVertexBuffer::~J3DVertexBuffer()=default;
void J3DVertexBuffer::setVertexData(J3DVertexData *data){
    init();mVtxData=data;
    if(!data)return;
    mVtxPos[0]=data->getVtxPosArray();mVtxNorm[0]=data->getVtxNrmArray();
    mVtxColor[0]=data->getVtxColorArray(0);frameInit();
}
J3DMaterialTable::J3DMaterialTable():mMaterialNum(0),mMaterialInitNum(0),mMaterials(nullptr),
    mMaterialNames(nullptr),mUniqueMaterials(nullptr),mTextures(nullptr),mTextureNames(nullptr),_1C(0){}
J3DMaterialTable::~J3DMaterialTable()=default;
J3DModelData::J3DModelData():mBmd(nullptr),mModelLoaderFlags(0),mBumpFlag(0),mBillboardFlag(0){}

struct DDNativeMaterial {
    DDMaterials *table;
    DDMaterial *state;
    J3DTexture *textures;
    J3DTevBlock tev;
    J3DColorBlock color;
    J3DPEBlock pe;
    J3DTexGenBlock gen;
    DDMaterial *original;
};
void J3DMaterial::initialize(){
    mNext=nullptr;mShape=nullptr;mJoint=nullptr;mDrawMode=1;mIndex=0;mInvalid=0;
    mMaterialID=0;mColorBlock=nullptr;mTexGenBlock=nullptr;mTevBlock=nullptr;
    mIndBlock=nullptr;mPeBlock=nullptr;mOrigMaterial=nullptr;mAnm=nullptr;mSharedDLObj=nullptr;
}
J3DMaterial::~J3DMaterial()=default;
static void restoreBlocks(DDNativeMaterial &n){
    const DDMaterial &a=*n.state;
    n.color.count=a.channels;n.color.cull=a.cull;
    __builtin_memcpy(n.color.colors,a.color,8);
    __builtin_memcpy(n.tev.textures,a.tex,16);
    __builtin_memcpy(n.tev.colors,a.reg,32);
    __builtin_memcpy(n.tev.constants,a.konst,16);
    for(unsigned i=0;i<4;i++){
        J3DColorChanInfo info;
        __builtin_memcpy(&info,a.control[i],8);
        n.color.channels[i]=J3DColorChan(info);
    }
    for(unsigned i=0;i<8;i++){
        J3DTexCoordInfo info;
        __builtin_memcpy(&info,a.gen[i],4);
        n.gen.coord[i].setTexCoordInfo(&info);
        n.gen.coord[i].resetTexMtxReg();
    }
    n.pe.depth.setZModeInfo({a.depth[0],a.depth[1],a.depth[2],0});
    auto &fog=n.pe.fog;
    fog.mType=a.fog.type;fog._01=a.fog.range;fog._02=a.fog.center;
    fog.mStartZ=a.fog.start;fog.mEndZ=a.fog.end;fog.mNearZ=a.fog.nearZ;fog.mFarZ=a.fog.farZ;
    fog.mColorR=a.fog.rgba;fog.mColorG=a.fog.rgba>>8;fog.mColorB=a.fog.rgba>>16;fog.mColorA=a.fog.rgba>>24;
}
#if defined(__arm__) && defined(__ARM_PCS_VFP) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
static inline unsigned ddTexWord106(float x){unsigned b;__builtin_memcpy(&b,&x,4);return b;}
// No approximate reciprocal, matrix cache, or visibility policy. Unless the exact finite branch is proved, use the original body.
static inline bool ddTexProjection106(float co,float si,const J3DTextureSRTInfo&s,const Vec&c){
    return ddTexWord106(co)==0x3f800000u&&ddTexWord106(si)==0u&&ddTexWord106(c.x)==0x3f000000u&&ddTexWord106(c.y)==0x3f000000u;
}
static inline bool ddTexDirect106(const J3DTextureSRTInfo&s,Mtx out){
    const unsigned x=ddTexWord106(s.mScaleX),y=ddTexWord106(s.mScaleY);
    if(x<0x01000000u||x>0x7f7fffffu||y<0x01000000u||y>0x7f7fffffu)return false;
    // Multiplication by 1/2 is exact throughout the admitted range in every FPSCR rounding mode.
    // Original centre subtract then full-precision authored translation, including signed zeros.
    // A135: write every cell once. Keep the authored cross signs, including -0.
    out[0][0]=s.mScaleX;out[0][1]=-0.f;out[0][2]=0.f;
    out[1][0]=0.f;out[1][1]=s.mScaleY;out[1][2]=0.f;
    out[2][0]=out[2][1]=out[2][3]=0.f;out[2][2]=1.f;
    out[0][3]=s.mTranslationX+(.5f-s.mScaleX*.5f);out[1][3]=s.mTranslationY+(.5f-s.mScaleY*.5f);
    return true;
}
static inline bool ddTexReflect106(const J3DTextureSRTInfo&s,const Mtx in,Mtx out){
    unsigned sx=ddTexWord106(s.mScaleX);
    if((sx!=0x3f800000u&&sx!=0x40000000u)||ddTexWord106(s.mScaleY)!=sx||ddTexWord106(s.mTranslationX)||ddTexWord106(s.mTranslationY))return false;
    unsigned fp;__asm__ volatile("vmrs %0,fpscr":"=r"(fp));if(fp&0x00c09f00u)return false;
    // Same eligibility check for all twelve lanes. Unsigned left shift
    // removes sign and doubles the old bounds; only literal +0 is exempt.
    #pragma GCC unroll 3
    for(unsigned i=0;i<3;i++){
        #pragma GCC unroll 4
        for(unsigned j=0;j<4;j++){
            const unsigned w=ddTexWord106(in[i][j]);
            if(((w<<1)-0x02000000u)>=0xfd000000u&&w)return false;
        }
    }
    float a=sx==0x3f800000u?.5f:1.f;
    #pragma GCC unroll 4
    for(unsigned j=0;j<4;j++){
        float x=in[0][j],y=in[1][j],z=in[2][j];
        
        float a0=a*x,a1=-a*y,a2=z;
        if(ddTexWord106(y)==0){unsigned sign=ddTexWord106(x)&ddTexWord106(z)&0x80000000u;__builtin_memcpy(&a1,&sign,4);}
        if(j==3){a0=.5f+a0;a1=.5f+a1;a2=0.f+a2;}
        out[0][j]=a0;out[1][j]=a1;out[2][j]=a2;
    }
    return true;
}

#endif
static __attribute__((noinline)) void ddFullTex106(J3DTexMtx*t){
    auto&mTexMtxInfo=t->getTexMtxInfo();auto&mMtx=t->getMtx();auto&mViewMtx=t->getViewMtx();
    const auto &s=mTexMtxInfo.mSRT;
    const Vec &c=mTexMtxInfo.mCenter;
    float co=JMACosShort(s.mRotation),si=JMASinShort(s.mRotation);
    // Types 6/7 overwrite all twelve cells. The others overwrite both
    // leading rows, except the Z column in the ordinary SRT cases.
    if(mTexMtxInfo.mInfo!=6&&mTexMtxInfo.mInfo!=7){
        mMtx[0][2]=mMtx[1][2]=mMtx[2][0]=mMtx[2][1]=mMtx[2][3]=0.f;
        mMtx[2][2]=1.f;
    }
    if((mTexMtxInfo.mInfo==10||mTexMtxInfo.mInfo==11)&&!s.mRotation){
        // Simple model draw loads this matrix directly. Its vertex input
        // has already passed through the model/view normal palette.
        for(unsigned r=0;r<2;r++){
            const auto &v=mTexMtxInfo.mEffectMtx[r];
            for(unsigned j=0;j<3;j++){
                const auto &cam=j3dSys.mViewMtx[j];
                mMtx[r][j]=(v[0]*cam[0]+v[1]*cam[1]+v[2]*cam[2])*(r?-.5f*s.mScaleY:.5f*s.mScaleX);
            }
            mMtx[r][3]=.5f+(r?s.mTranslationY:s.mTranslationX);
        }
        return;
    }
    if(mTexMtxInfo.mInfo==6){
        Mtx basis;ddType6Rows(s.mScaleX,s.mScaleY,si,co,c.x,c.y,s.mTranslationX,s.mTranslationY,(float(*)[4])basis);
        basis[2][0]=basis[2][1]=basis[2][3]=0;basis[2][2]=1;
        for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
            float tmp=basis[r][0]*mViewMtx[0][j];
            tmp=ddMaterialFma44(basis[r][1],mViewMtx[1][j],tmp);
            tmp=ddMaterialFma44(basis[r][2],mViewMtx[2][j],tmp);
            if(j==3)tmp=ddMaterialFma44(1.f,basis[r][3],tmp);
            mMtx[r][j]=tmp;
        }
        return;
    }
    if(mTexMtxInfo.mInfo==7){
        Mtx basis;ddType7Rows(s.mScaleX,s.mScaleY,si,co,c.x,c.y,s.mTranslationX,s.mTranslationY,(float(*)[4])basis);
        basis[2][0]=basis[2][1]=basis[2][3]=0;basis[2][2]=1;
        for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
            float tmp=basis[r][0]*mViewMtx[0][j];
            tmp=ddMaterialFma44(basis[r][1],mViewMtx[1][j],tmp);
            mMtx[r][j]=ddMaterialFma44(basis[r][2],mViewMtx[2][j],tmp);
        }
        return;
    }
    if(mTexMtxInfo.mInfo==0){
        float diag[4],cross[2];
        ddOldTextureSrt(s.mScaleX,s.mScaleY,si,co,c.x,c.y,
            s.mTranslationX,s.mTranslationY,diag,cross);
        mMtx[0][0]=diag[0];mMtx[0][1]=cross[0];mMtx[0][3]=diag[2];
        mMtx[1][0]=cross[1];mMtx[1][1]=diag[1];mMtx[1][3]=diag[3];
        return;
    }
    mMtx[0][0]=s.mScaleX*co;mMtx[0][1]=-s.mScaleX*si;
    mMtx[1][0]=s.mScaleY*si;mMtx[1][1]=s.mScaleY*co;
    mMtx[0][3]=c.x+s.mTranslationX-mMtx[0][0]*c.x-mMtx[0][1]*c.y;
    mMtx[1][3]=c.y+s.mTranslationY-mMtx[1][0]*c.x-mMtx[1][1]*c.y;
}
void J3DTexMtx::calc(const Mtx view){
    if(!view)PSMTXIdentity(mViewMtx);
#if defined(__arm__) && defined(__ARM_PCS_VFP) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
    else if((reinterpret_cast<unsigned long>(view)&3u)==0){
        // Match PSMTXCopy on aligned ARM matrices. All source lanes read
        // before the first store, including if the source is mViewMtx.
        __asm__ volatile("vldmia %0,{s0-s11}\n\tvstmia %1,{s0-s11}"
            ::"r"(view),"r"(mViewMtx):"s0","s1","s2","s3","s4","s5",
            "s6","s7","s8","s9","s10","s11","memory");
    }
#endif
    else PSMTXCopy(view,mViewMtx);
#if defined(__arm__) && defined(__ARM_PCS_VFP) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
    auto&inf=mTexMtxInfo;auto&s=inf.mSRT;
    if(inf.mInfo==0||inf.mInfo==6){
        float si=JMASinShort(s.mRotation),co=JMACosShort(s.mRotation);
        if(ddTexProjection106(co,si,s,inf.mCenter)){
            if(inf.mInfo==0){if(ddTexDirect106(s,mMtx))return;}
            else if(ddTexReflect106(s,mViewMtx,mMtx))return;
        }
    }
#endif
    ddFullTex106(this);
}
void J3DMaterial::calcDiffTexMtx(const Mtx view){
    if(!native)return;
    auto &a=*native->state;
    auto &tex=native->gen.matrices;
    if(tex[0])tex[0]->calc(view);
    if(tex[1])tex[1]->calc(view);
    // No cached count: animation can attach new texture matrices after load.
    // Normal models have no extra slots, but check all eight on every call.
    unsigned long tail=0;
    #pragma GCC unroll 8
    for(unsigned i=2;i<10;i++)tail|=reinterpret_cast<unsigned long>(tex[i]);
    if(__builtin_expect(tail!=0,0)){
        #pragma GCC unroll 8
        for(unsigned i=2;i<10;i++)if(tex[i])tex[i]->calc(view);
    }
    #pragma GCC unroll 2
    for(unsigned i=0;i<2;i++){
        unsigned id=native->gen.coord[i].getTexGenMtx();
        a.gen[i][2]=id;a.transformed[i]=0;
        a.uvCross[i][0]=a.uvCross[i][1]=0;
        // The ID is a byte. 171*3 == 1 modulo 256. Only IDs 30+3*k
        // for k in [0,9] can decode to an in-range slot.
        unsigned slot=((id-30u)*171u)&255u;
        if(slot>=10)continue;
        auto t=native->gen.matrices[slot];
        if(!t)continue;
        const auto &info=t->getTexMtxInfo();
        const auto &s=info.mSRT;
        if(((i==1&&a.environment==DD_ENV_VIEW_SECOND_PROJ)||(!i&&a.environment==DD_ENV_THUNDER_BASE_PROJ))&&info.mInfo==7){
           ddType7Rows(s.mScaleX,s.mScaleY,JMASinShort(s.mRotation),JMACosShort(s.mRotation),info.mCenter.x,info.mCenter.y,s.mTranslationX,s.mTranslationY,a.envRows);
        }
        if(!i&&a.environment==DD_ENV_VIEW_BASE&&info.mInfo==6){
            ddType6Rows(s.mScaleX,s.mScaleY,JMASinShort(s.mRotation),JMACosShort(s.mRotation),info.mCenter.x,info.mCenter.y,s.mTranslationX,s.mTranslationY,a.envRows);
        }
        if(i==1&&a.environment==DD_ENV_POS_SECOND_PROJ&&info.mInfo==8){
            auto &m=t->getMtx();
            ddPosProject77(s.mScaleX,s.mScaleY,JMASinShort(s.mRotation),JMACosShort(s.mRotation),info.mCenter.x,info.mCenter.y,
                           s.mTranslationX,s.mTranslationY,info.mEffectMtx,view,m);
            __builtin_memcpy(a.envRows,m,32);__builtin_memcpy(a.uv[1],m[2],16);
        }
        if(info.mInfo)continue;
        auto &m=t->getMtx();
        a.uvCross[i][0]=m[0][1];a.uvCross[i][1]=m[1][0];
        a.transformed[i]=1;
        for(unsigned j=0;j<2;j++){a.uv[i][j]=m[j][j];a.uv[i][j+2]=m[j][3];}
    }
}
void J3DMaterial::calc(const Mtx view){
    if(auto anm=getMaterialAnm())anm->calc(this);
    calcDiffTexMtx(view);patch();
}
void J3DMaterial::patch(){
    if(!native)return;
    auto &n=*native;auto &a=*n.state;
    a.cull=n.color.cull;
    __builtin_memcpy(a.color,n.color.colors,8);

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // The three independent TEV arrays are consecutive, in this order.
    // Transport opaque words, not floats. Use caller-saved VFP registers.
    static_assert(__builtin_offsetof(DDNativeMaterial,tev)%4==0 &&
                  alignof(DDNativeMaterial)>=4 && alignof(DDMaterial)>=4);
    static_assert(__builtin_offsetof(J3DTevBlock,textures)==0 &&
                  __builtin_offsetof(J3DTevBlock,colors)==16 &&
                  __builtin_offsetof(J3DTevBlock,constants)==48 &&
                  sizeof(J3DTevBlock)==64);
    static_assert(__builtin_offsetof(DDMaterial,tex)%4==0 &&
                  __builtin_offsetof(DDMaterial,reg)%4==0 &&
                  __builtin_offsetof(DDMaterial,konst)%4==0);
    __asm__ volatile(
        "vldmia %0, {s0-s15}\n"
        "vstmia %1, {s0-s3}\n"
        "vstmia %2, {s4-s11}\n"
        "vstmia %3, {s12-s15}"
        : : "r"(&n.tev), "r"(a.tex), "r"(a.reg), "r"(a.konst)
        : "d0","d1","d2","d3","d4","d5","d6","d7","memory");
#else
    __builtin_memcpy(a.tex,n.tev.textures,16);
    __builtin_memcpy(a.reg,n.tev.colors,32);
    __builtin_memcpy(a.konst,n.tev.constants,16);
#endif
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // Pairwise J3DColorChan::getLightMask with no cross-halfword bits.
    static_assert(sizeof(J3DColorChan)==2 && __builtin_offsetof(J3DColorChan,mChanCtrl)==0);
    #pragma GCC unroll 2
    for(unsigned j=0;j<4;j+=2){
        unsigned pair;__builtin_memcpy(&pair,&n.color.channels[j],4);
        const unsigned mm=((pair>>2)&0x000f000fu)|((pair>>7)&0x00f000f0u);
        a.control[j][2]=mm;a.control[j+1][2]=mm>>16;
    }
#else
    #pragma GCC unroll 4
    for(unsigned i=0;i<4;i++)a.control[i][2]=n.color.channels[i].getLightMask();
#endif
    const J3DFog &fog=n.pe.fog;
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // Destination is a rotation of the first six source words. VFP registers
    // are used only for word transport; all NaN payloads and FPSCR survive.
#define DD_FOG67(T,M,O) static_assert(__builtin_offsetof(T,M)==O)
    DD_FOG67(J3DFog,mType,0);DD_FOG67(J3DFog,_01,1);DD_FOG67(J3DFog,_02,2);
    DD_FOG67(J3DFog,mStartZ,4);DD_FOG67(J3DFog,mEndZ,8);
    DD_FOG67(J3DFog,mNearZ,12);DD_FOG67(J3DFog,mFarZ,16);
    DD_FOG67(J3DFog,mColorR,20);DD_FOG67(J3DFog,mColorG,21);
    DD_FOG67(J3DFog,mColorB,22);DD_FOG67(J3DFog,mColorA,23);
    DD_FOG67(DDFog,start,0);DD_FOG67(DDFog,end,4);DD_FOG67(DDFog,nearZ,8);
    DD_FOG67(DDFog,farZ,12);DD_FOG67(DDFog,rgba,16);DD_FOG67(DDFog,type,20);
    DD_FOG67(DDFog,range,21);DD_FOG67(DDFog,center,22);
#undef DD_FOG67
    static_assert(sizeof(DDFog)==24 && alignof(DDFog)>=4 && alignof(J3DFog)>=4);
    __asm__ volatile("vldmia %0,{s0-s5}\n vstmia %1,{s1-s5}\n vstr s0,[%1,#20]"
        :: "r"(&fog), "r"(&a.fog) : "d0","d1","d2","memory");
#else
    a.fog={fog.mStartZ,fog.mEndZ,fog.mNearZ,fog.mFarZ,
        u32(fog.mColorR)|(u32(fog.mColorG)<<8)|(u32(fog.mColorB)<<16)|(u32(fog.mColorA)<<24),fog.mType,fog._01,fog._02};
#endif
    const auto depth=n.pe.depth;
    a.depth[0]=depth.getCompareEnable();a.depth[1]=depth.getFunc();
    a.depth[2]=depth.getUpdateEnable();
}
void J3DMaterial::makeDisplayList(){patch();}
void J3DMaterial::makeSharedDisplayList(){patch();}
void J3DMaterial::diff(u32){patch();}
void J3DMaterial::load(){
    if(!native)return;
    patch();
    if(!ddBindMaterial(native->table,mIndex))return;
    ddEnvironmentView(j3dSys.mViewMtx);
    // DD_SHINE312: ddBindMaterial replaced both original maps with the
    // baked Shine atlas. Reloading the BMD here would undo only the images,
    // leaving the single-stage shader and atlas UVs bound to the old maps.
    if (__builtin_expect(ddTextures.tev[0].badRGB==163 && ddTextures.count==1 &&
            ddAssets307[19] && ddTextures.image[0].data==ddAssets307[19],0)) return;
    // Texture headers may have been replaced by ExModel since loading.
    for(unsigned i=0;i<8;i++)if(native->tev.textures[i]!=65535)
        native->textures->loadGX(native->tev.textures[i],(GXTexMapID)i);
}
void J3DMaterial::loadSharedDL(){load();}
void J3DMaterial::change(){
    if(!native||mInvalid)return;
    *native->original=*native->state;mInvalid=1;
}
void J3DMaterial::reset(){
    if(!native||!mInvalid)return;
    *native->state=*native->original;restoreBlocks(*native);mInvalid=0;
}
void J3DModelData::makeSharedDL(){
    for(unsigned i=0;i<getMaterialNum();i++)getMaterialNodePointer(i)->makeSharedDisplayList();
}
void J3DModelData::newSharedDisplayList(u32){
    // Native records are allocated with their owning model.
    makeSharedDL();
}
void J3DModelData::simpleCalcMaterial(u16 id,Mtx m){
    if(id<getMaterialNum())getMaterialNodePointer(id)->calc(m);
}
void J3DModelData::syncJ3DSysPointers()const{
    j3dSys._58=mMaterialTable.mTextures;
    j3dSys.mMtxCalc=mJointTree.mTransformCalc;
}
void J3DModelData::syncJ3DSysFlags()const{
    j3dSys._34=(j3dSys._34&~0x10u)|(mModelLoaderFlags&0x10);
}

namespace {
using Bytes=const u8*;
unsigned half(Bytes p){return p[0]*256u+p[1];}
unsigned word(Bytes p){return half(p)*65536u+half(p+2);}
float scalar(Bytes p){unsigned v=word(p);float f;__builtin_memcpy(&f,&v,4);return f;}
struct Block {
    Bytes p;
    unsigned n;
    Bytes entry(unsigned field,unsigned index,unsigned width)const{
        if(n<field+4)return nullptr;
        unsigned base=word(p+field);
        if(!base||base>n||index>=(n-base)/width)return nullptr;
        return p+base+index*width;
    }
};
struct Names {
    Bytes src;
    unsigned count,length;
    bool read(Block b,unsigned field,unsigned expected){
        src=b.entry(field,0,4);
        if(!src)return !expected;
        count=half(src);
        unsigned limit=b.n-(src-b.p);
        if(count!=expected||count>(limit-4)/4)return false;
        length=4+count*4;
        for(unsigned i=0;i<count;i++){
            unsigned start=half(src+6+4*i);
            if(start<4+count*4||start>=limit)return false;
            unsigned end=start;
            while(end<limit&&src[end])end++;
            if(end>=limit)return false;
            if(length<=end)length=end+1;
        }
        if(length>limit)return false;
        return true;
    }
    void install(JUTNameTab &tab,u8 *&cursor)const{
        if(!src)return;
        auto dst=(ResNTAB*)cursor;
        dst->mEntryNum=count;dst->mPad0=0;
        unsigned base=4+4*count;
        for(unsigned i=0;i<count;i++){
            dst->mEntries[i].mKeyCode=half(src+4+4*i);
            dst->mEntries[i].mOffs=half(src+6+4*i);
        }
        __builtin_memcpy(cursor+base,src+base,length-base);
        cursor+=(length+3)&~3u;
        tab.setResource(dst);
    }
};
struct Model final : J3DModelData,JKRDisposer {
    DDModelAsset *asset=nullptr;
    JUTNameTab names[3];
    J3DTexture texture{0,nullptr};
    ~Model() override{ddRetireModel(asset);}
};
bool initMaterial(Model *data,DDNativeMaterial *native,unsigned i,Block mat,J3DTexMtx *&mtx){
    auto &table=data->mMaterialTable;
    auto &n=native[i];
    n.table=data->asset->materials;n.textures=&data->texture;
    n.state=n.table->items+i;
    const auto &a=*n.state;
    if(a.depth[0]>1||a.depth[1]>7||a.depth[2]>1)return false;
    *n.original=a;
    restoreBlocks(n);
    auto v=table.mMaterials[i]=new(table.mUniqueMaterials+i) J3DMaterial();
    v->native=&n;v->mIndex=i;v->mMaterialID=i;v->mDrawMode=a.mode;
    v->mTevBlock=&n.tev;v->mColorBlock=&n.color;v->mPeBlock=&n.pe;v->mTexGenBlock=&n.gen;
    v->mShape=data->mShapeTable.mItems[a.shape];v->mShape->mMaterial=v;
    v->mJoint=data->mJointTree.mJoints[a.joint];
    Bytes r=mat.entry(12,half(mat.entry(16,i,2)),332);
    unsigned fog=half(r+324);
    if(fog!=65535){
        Bytes f=mat.entry(104,fog,44);
        if(!f)return false;
        J3DFog &d=n.pe.fog;
        d.mType=f[0];d._01=f[1];d._02=half(f+2);
        d.mStartZ=scalar(f+4);d.mEndZ=scalar(f+8);d.mNearZ=scalar(f+12);d.mFarZ=scalar(f+16);
        __builtin_memcpy(&d.mColorR,f+20,4);
        for(unsigned k=0;k<10;k++)d._18[k]=half(f+24+2*k);
    }
    for(unsigned j=0;j<10;j++){
        unsigned id=half(r+72+2*j);
        if(id==65535)continue;
        Bytes q=mat.entry(64,id,100);
        if(!q)return false;
        J3DTexMtxInfo info{};
        info.mProjection=q[0];info.mInfo=q[1];
        info.mCenter={scalar(q+4),scalar(q+8),scalar(q+12)};
        info.mSRT={scalar(q+16),scalar(q+20),(s16)half(q+24),scalar(q+28),scalar(q+32)};
        for(unsigned k=0;k<16;k++)info.mEffectMtx[k/4][k%4]=scalar(q+36+4*k);
        n.gen.matrices[j]=new(mtx++) J3DTexMtx(info);
    }
    return true;
}
}
extern "C" unsigned long ddResidentBytes(const void*);
J3DModelData *J3DModelLoaderDataBase::load(const void *src,u32 flags){
    if(!src)return nullptr;
    unsigned size=ddResidentBytes(src);
    if(!size){
        auto heap=JKRHeap::findFromRoot((void*)src);
        if(!heap||(u32)heap->getEndAddr()<=(u32)src)return nullptr;
        size=(u32)heap->getEndAddr()-(u32)src;
    }
    unsigned bytes=ddPrepareModel(src,size,nullptr,0);
    if(!bytes)return nullptr;
    Bytes b=(Bytes)src;
    Block mat{},jnt{},tex{};
    for(unsigned i=0,off=32;i<word(b+12);i++){
        Block part{b+off,word(b+off+4)};
        switch(word(part.p)){
        case 0x4d415433:mat=part;break;
        case 0x54455831:tex=part;break;
        case 0x4a4e5431:jnt=part;break;
        }
        off+=part.n;
    }
    unsigned count=half(mat.p+8),nt=half(tex.p+8),matrices=0;
    Names names[3]{};
    if(!names[0].read(jnt,20,half(jnt.p+8))||!names[1].read(mat,20,count)||
       !names[2].read(tex,16,nt))return nullptr;
    for(unsigned i=0;i<count;i++){
        auto idx=mat.entry(16,i,2);
        auto r=idx?mat.entry(12,half(idx),332):nullptr;
        if(!r)return nullptr;
        for(unsigned j=0;j<10;j++)matrices+=half(r+72+2*j)!=65535;
    }
    unsigned total=sizeof(Model)+bytes+count*(sizeof(J3DMaterial*)+sizeof(J3DMaterial)+
        sizeof(DDNativeMaterial)+sizeof(DDMaterial))+nt*sizeof(ResTIMG)+matrices*sizeof(J3DTexMtx);
    for(auto &name:names)total+=(name.length+3)&~3u;
    auto memory=::operator new(total);
    if(!memory)return nullptr;
    auto data=new(memory) Model();
    auto asset=(DDModelAsset*)(data+1);
    if(!ddPrepareModel(src,size,asset,bytes)){delete data;return nullptr;}
    data->asset=asset;data->mBmd=src;data->mModelLoaderFlags=flags;
    data->mJointTree=*asset->tree;data->mShapeTable=*asset->shapes;
    data->mVertexData.mPacketNum=asset->mesh->groupCount;
    auto &table=data->mMaterialTable;
    table.mMaterialNum=table.mMaterialInitNum=count;
    table.mMaterials=(J3DMaterial**)((u8*)asset+bytes);
    table.mUniqueMaterials=(J3DMaterial*)(table.mMaterials+count);
    auto native=(DDNativeMaterial*)(table.mUniqueMaterials+count);
    auto original=(DDMaterial*)(native+count);
    data->texture.mNum=nt;data->texture.mRes=(ResTIMG*)(original+count);
    auto matricesStart=(J3DTexMtx*)(data->texture.mRes+nt);
    auto cursor=(u8*)(matricesStart+matrices);
    for(unsigned i=0;i<3;i++)names[i].install(data->names[i],cursor);
    data->mJointTree.mNametab=data->names;
    table.mMaterialNames=data->names+1;table.mTextureNames=data->names+2;
    table.mTextures=&data->texture;
    for(unsigned i=0;i<nt;i++){
        auto r=(const ResTIMG*)tex.entry(12,i,32);
        data->texture.setResTIMG(i,*r);
    }
    for(unsigned i=0;i<count;i++){
        new(native+i) DDNativeMaterial();
        native[i].original=original+i;
        if(!initMaterial(data,native,i,mat,matricesStart)){delete data;return nullptr;}
    }
    unsigned linked=0;
    for(auto node=data->mJointTree.mHierarchy;node->_00;node++)if(node->_00==17){
        if(node->_02>=count){delete data;return nullptr;}
        auto v=table.mMaterials[node->_02];
        if(v->mInvalid){delete data;return nullptr;}
        v->mInvalid=1;linked++;
        v->mNext=v->mJoint->mMaterial;v->mJoint->mMaterial=v;
    }
    if(linked!=count){delete data;return nullptr;}
    for(unsigned i=0;i<count;i++)table.mMaterials[i]->mInvalid=0;
    return data;
}

// Only the mutable prefix is instance-owned. TEV programs, image data
// and packed vertices remain shared across every instance of this BMD.
bool ddCaptureState(J3DMaterial *mat,DDMaterialState *dst){
    if(!mat||!mat->native)return false;
    mat->patch();

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // The mutable state snapshot is exactly 72 words. Copy its object
    // representation, including padding, after the virtual patch call.
    // Four 64-byte blocks plus 32 bytes. No arithmetic or lookahead.
    static_assert(sizeof(DDMaterialState)==288 && alignof(DDMaterialState)>=4);
    auto in=(const unsigned char*)&mat->native->state->state;
    auto out=(unsigned char*)dst;
    if(!(((unsigned long)in|(unsigned long)out)&3)){
        __asm__ volatile(
            ".rept 4\n"
            "vldmia %0!,{s0-s15}\n"
            "vstmia %1!,{s0-s15}\n"
            ".endr\n"
            "vldmia %0,{s0-s7}\n"
            "vstmia %1,{s0-s7}"
            : "+&r"(in),"+&r"(out)
            : : "d0","d1","d2","d3","d4","d5","d6","d7","memory");
        return true;
    }
#endif
    *dst=mat->native->state->state;
    return true;
}
bool ddLoadState(J3DMaterial *mat,const DDMaterialState *src){
    if(!mat||!mat->native||!src||!ddBindState(mat->native->table,mat->mIndex,src))return false;
    ddEnvironmentView(j3dSys.mViewMtx);
    for(unsigned i=0;i<8;i++)if(src->tex[i]!=65535)
        mat->native->textures->loadGX(src->tex[i],(GXTexMapID)i);
    return true;
}

extern "C" unsigned ddModelId237(J3DModelData *m){
    if(!m||!m->getMaterialNum())return 0;
    auto a=m->getMaterialNodePointer(0);
    auto table=a&&a->native?a->native->table:nullptr;
    return table&&table->images&&table->textures?table->images[0].assetId:0;
}
extern "C" void ddWarmImage123(const DDImage*);
extern "C" void ddWarmData123(J3DModelData *m,unsigned group){
    if(!m||!m->getMaterialNum())return;
    auto a=m->getMaterialNodePointer(0);
    if(!a || !a->native)return;
    auto t=a->native->table;
    if(!t || !t->images)return;
    for(unsigned i=0;i<t->textures;i++){
        const DDImage *im=t->images+i;
        if(im->assetId)ddWarmImage123(im);
    }
}
