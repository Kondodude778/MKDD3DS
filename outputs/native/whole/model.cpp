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
}
void J3DTexMtx::calc(const Mtx view){
    if(view)PSMTXCopy(view,mViewMtx);else PSMTXIdentity(mViewMtx);
    const auto &s=mTexMtxInfo.mSRT;
    const Vec &c=mTexMtxInfo.mCenter;
    float co=JMACosShort(s.mRotation),si=JMASinShort(s.mRotation);
    PSMTXIdentity(mMtx);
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
    mMtx[0][0]=s.mScaleX*co;mMtx[0][1]=-s.mScaleX*si;
    mMtx[1][0]=s.mScaleY*si;mMtx[1][1]=s.mScaleY*co;
    mMtx[0][3]=c.x+s.mTranslationX-mMtx[0][0]*c.x-mMtx[0][1]*c.y;
    mMtx[1][3]=c.y+s.mTranslationY-mMtx[1][0]*c.x-mMtx[1][1]*c.y;
}
void J3DMaterial::calcDiffTexMtx(const Mtx view){
    if(!native)return;
    auto &a=*native->state;
    for(auto t:native->gen.matrices)if(t)t->calc(view);
    for(unsigned i=0;i<2;i++){
        unsigned id=native->gen.coord[i].getTexGenMtx();
        a.gen[i][2]=id;a.transformed[i]=0;
        a.uvCross[i][0]=a.uvCross[i][1]=0;
        if(id<30||id>=60||(id-30)%3)continue;
        auto t=native->gen.matrices[(id-30)/3];
        if(!t)continue;
        const auto &info=t->getTexMtxInfo();
        const auto &s=info.mSRT;
        if(!i&&a.environment==DD_ENV_VIEW_BASE&&info.mInfo==6&&!s.mRotation){
            a.envRows[0][0]=.5f*s.mScaleX;a.envRows[1][1]=-.5f*s.mScaleY;
            a.envRows[0][3]=.5f+s.mTranslationX;a.envRows[1][3]=.5f+s.mTranslationY;
        }
        if(info.mInfo)continue;
        if(s.mRotation==32767){
            a.transformed[i]=1;
            a.uv[i][0]=-s.mScaleX;a.uv[i][1]=-s.mScaleY;
            a.uv[i][2]=info.mCenter.x*(1+s.mScaleX)+s.mTranslationX;
            a.uv[i][3]=info.mCenter.y*(1+s.mScaleY)+s.mTranslationY;
            continue;
        }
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
    __builtin_memcpy(a.tex,n.tev.textures,16);
    __builtin_memcpy(a.reg,n.tev.colors,32);
    __builtin_memcpy(a.konst,n.tev.constants,16);
    for(unsigned i=0;i<4;i++)a.control[i][2]=n.color.channels[i].getLightMask();
    a.depth[0]=n.pe.depth.getCompareEnable();a.depth[1]=n.pe.depth.getFunc();
    a.depth[2]=n.pe.depth.getUpdateEnable();
}
void J3DMaterial::makeDisplayList(){patch();}
void J3DMaterial::makeSharedDisplayList(){patch();}
void J3DMaterial::diff(u32){patch();}
void J3DMaterial::load(){
    if(!native)return;
    patch();
    if(!ddBindMaterial(native->table,mIndex))return;
    ddEnvironmentView(j3dSys.mViewMtx);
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
