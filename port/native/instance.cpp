extern "C" {extern int ddCourseTraceEnabled; void ddCourseTraceInit(unsigned); void ddCourseTraceAsset(unsigned,unsigned,unsigned); void ddCourseTraceMat(unsigned,unsigned,const char*); void ddCourseTraceVisibility(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned); void ddCourseTraceEnd(); void ddCourseTracePass(const char*,const void*,const char*,const void*); void ddCourseTraceOwner(const void*,unsigned,unsigned,const char*); void ddCourseTraceFail(const char*,int);}
#include "JSystem/J3D/J3DSys.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/JMath/JMath.h"
#include "JSystem/J3D/J3DTexMtx.h"
#include "traffic_project.h"
extern "C" {struct DDMesh;extern const DDMesh*ddShellOwner;extern unsigned ddShellShape,ddShellReady;extern float ddShellRaw[3][4];int ddPacketShellType11(float[3][4],const float[3][4],const float[4][4],const float[3][4],const float[3][4]);}

#include "JSystem/J3D/J3DDrawBuffer.h"
#include "JSystem/J3D/J3DTexMtx.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "model_asset.h"

bool ddCaptureState(J3DMaterial *,DDMaterialState *);
bool ddLoadState(J3DMaterial *,const DDMaterialState *);
extern "C" unsigned ddShapeRejected;
extern "C" const DDMesh *ddClusterMesh(J3DDeformData*,const DDMesh*);
extern "C" void ddFaceConsumePacket(void*,unsigned,u16*);
struct DDQueuedState {
    DDMaterialState state;
    J3DDrawBuffer *owner;
    unsigned generation;
    bool valid;
    enum LightRoute : unsigned char { Default, Wan143, Preview207 };
    LightRoute lightRoute=Default;
    void *faceBinding=nullptr;
};
// Selection is batched. Mark the instance once, then scope the live map at
// actual draw time, even if its body and face are interleaved with other models.
extern "C" void ddLivePreview207(J3DModel *model){
    if(!model||!model->mModelData||!model->mMatPackets)return;
    for(unsigned i=0;i<model->mModelData->getMaterialNum();++i){
        auto &packet=model->mMatPackets[i];
        if(packet.queued && packet.mInitShapePacket && packet.mInitShapePacket->mModel==model)
            packet.queued->lightRoute=DDQueuedState::Preview207;
    }
}
extern "C" void ddFaceSetPacket(J3DMatPacket *p,void *source){
 if(p&&p->queued){p->queued->faceBinding=source;}
}
namespace {
struct Storage {
    u8 *base;
    unsigned size=0;
    template<class T> T *take(unsigned count){
        unsigned start=(size+3)&~3u;
        size=start+count*sizeof(T);
        return base&&count?(T*)(base+start):nullptr;
    }
};
struct Instance {
    J3DMtxBuffer matrices;
    J3DMatPacket *materials;
    J3DShapePacket *shapes;
    DDQueuedState *states;
    void *effects;
    unsigned views;
    bool prepared;
    // Zero means that no view represents the current pose. The four real
    // view indices fit in the padding of this private structure.
    u8 readyView;
};
static unsigned layout(Instance *obj,J3DModelData *data,unsigned views){
    auto &tree=data->mJointTree;
    unsigned joints=tree.mJointCnt,weights=tree.mEnvelopeCnt,draws=tree.mMtxData.mCount;
    unsigned nm=data->getMaterialNum(),ns=data->getShapeNum();
    Storage arena{(u8*)obj};
    arena.take<Instance>(1);
    auto flags=arena.take<u8>(joints);
    auto env=arena.take<u8>(weights);
    auto world=arena.take<Mtx>(joints);
    auto skin=arena.take<Mtx>(weights);
    auto view=arena.take<Mtx*>(2*views);
    auto normals=arena.take<Mtx33*>(2*views);
    auto draw=arena.take<Mtx>(2*views*draws);
    auto norm=arena.take<Mtx33>(2*views*draws);
    auto mat=arena.take<J3DMatPacket>(nm);
    auto shape=arena.take<J3DShapePacket>(ns);
    auto saved=arena.take<DDQueuedState>(nm);
    if(!obj)return arena.size;
    new(obj) Instance();
    obj->views=views;obj->materials=mat;obj->shapes=shape;obj->states=saved;
    auto &m=obj->matrices;
    m.mJointTree=&tree;m.mModelType=views;m.mScaleFlags=flags;m.mEnvelopeScaleFlags=env;
    m.mWorldMatrices=world;m.mWeightEnvelopeMatrices=skin;
    for(unsigned i=0;i<joints;i++){flags[i]=1;PSMTXIdentity(world[i]);}
    for(unsigned i=0;i<weights;i++){env[i]=1;PSMTXIdentity(skin[i]);}
    for(unsigned i=0;i<2;i++){
        m.mDrawMatrices[i]=view+i*views;
        m.mNormMatrices[i]=normals+i*views;
    }
    for(unsigned i=0;i<2*views;i++){
        view[i]=draw+i*draws;normals[i]=norm+i*draws;
    }
    for(unsigned i=0;i<ns;i++){
        new(shape+i) J3DShapePacket();
        shape[i].mShape=data->mShapeTable.mItems[i];
        shape[i].mMtxBuffer=&m;
    }
    for(unsigned i=0;i<nm;i++){
        new(mat+i) J3DMatPacket();
        auto v=mat[i].mMaterial=data->getMaterialNodePointer(i);
        mat[i].mTexture=data->getTexture();
        mat[i].mShapePacket=mat[i].mInitShapePacket=shape+v->mShape->mId;
        mat[i].queued=new(saved+i) DDQueuedState();
    }
    return arena.size;
}
static Instance *instance(J3DModel *m){return (Instance*)m->_D8;}
static void release(J3DModel *m){
    auto obj=instance(m);
    if(!obj)return;
    for(unsigned i=0;i<m->mModelData->getMaterialNum();i++)obj->materials[i].~J3DMatPacket();
    for(unsigned i=0;i<m->mModelData->getShapeNum();i++)obj->shapes[i].~J3DShapePacket();
    ::operator delete(obj->effects);
    obj->~Instance();
    ::operator delete(obj);
    m->_D8=nullptr;
}
}
void J3DModel::initialize(){
    mModelData=nullptr;mFlags=mDiffFlag=mUserArea=_D4=0;mCalcCallBack=nullptr;
    mModelScale={1,1,1};PSMTXIdentity(mPosMtx);PSMTXIdentity(mInternalView);
    mMtxBuffer=nullptr;mMatPackets=nullptr;mShapePackets=nullptr;mDeformData=nullptr;
    mSkinDeform=nullptr;mVtxColorCalc=nullptr;_D8=nullptr;
}
J3DModel::~J3DModel(){release(this);}
int J3DModel::entryModelData(J3DModelData *data,u32 flags,u32 views){
    if(!data||!views||views>4||!data->getShapeNum()||!data->getMaterialNum()||
       !data->mJointTree.mMtxData.mCount)return JET_InvalidArg;
    auto obj=(Instance*)::operator new(layout(nullptr,data,views),32);
    if(!obj)return JET_OutOfMemory;
    layout(obj,data,views);
    release(this);
    _D8=obj;mModelData=data;mFlags=flags;mDiffFlag=0;mMtxBuffer=&obj->matrices;
    mMatPackets=obj->materials;mShapePackets=obj->shapes;
    mVertexBuffer.setVertexData(&data->mVertexData);
    prepareShapePackets();
    return JET_Success;
}
void J3DModel::prepareShapePackets(){
    if(!mModelData)return;
    for(unsigned i=0;i<mModelData->getShapeNum();i++){
        auto &pkt=mShapePackets[i];
        pkt.mModel=this;pkt.mMtxBuffer=mMtxBuffer;pkt.mBaseMtxPtr=&mPosMtx;
    }
}
#if defined(__arm__) && defined(__GXX_ABI_VERSION)
extern "C" const void *const ddBaseMaterial140[] asm("_ZTV11J3DMaterial");
// Only a closed sequence of exact native materials can defer patch().
// In particular, an animation callback could observe another material.
// A locked packet can skip capture entirely, so keep that model unchanged.
static inline bool ddDeferPatch140(J3DMatPacket *packet,unsigned count,unsigned diff){
    for(unsigned i=0;i<count;i++){
        auto &p=packet[i];
        auto m=p.mMaterial;
        const void *vptr;
        __builtin_memcpy(&vptr,m,sizeof vptr);
        if(vptr!=ddBaseMaterial140+2 || m->getMaterialAnm() ||
            (!diff && p.checkFlag(J3DDrawPacket::J3DDP_IsLocked) && p.queued->valid))return false;
    }
    return true;
}
#endif
void J3DModel::calcMaterial(){
    if(!mModelData)return;
    j3dSys._38=this;
    mModelData->syncJ3DSys();
#if defined(__arm__) && defined(__GXX_ABI_VERSION)
    // calcDiffTexMtx writes only generator/UV state, separate from every
    // field that patch() publishes. makeDL captures in the same order and
    // still calls patch() for every packet. No state survives the call.
    const unsigned count140=mModelData->getMaterialNum();
    if(ddDeferPatch140(mMatPackets,count140,mDiffFlag)){
        for(unsigned i=0;i<count140;i++){
            auto &p=mMatPackets[i];
            j3dSys.mMatPacket=&p;
            p.mMaterial->J3DMaterial::calcDiffTexMtx(mMtxBuffer->mWorldMatrices[p.mMaterial->mJoint->mJointIdx]);
        }
        makeDL();
        return;
    }
#endif
    for(unsigned i=0;i<mModelData->getMaterialNum();i++){
        auto &p=mMatPackets[i];
        j3dSys.mMatPacket=&p;
        p.mMaterial->calc(mMtxBuffer->mWorldMatrices[p.mMaterial->mJoint->mJointIdx]);
    }
    makeDL();
}
void J3DModel::makeDL(){
    if(!mModelData)return;
    for(unsigned i=0;i<mModelData->getMaterialNum();i++){
        auto &p=mMatPackets[i];
        if(p.checkFlag(J3DDrawPacket::J3DDP_IsLocked)&&p.queued->valid&&!mDiffFlag)continue;
        p.queued->valid=ddCaptureState(p.mMaterial,&p.queued->state);
        p.mMaterialAnm=p.mMaterial->getMaterialAnm();
    }
    instance(this)->prepared=true;
}
void J3DModel::lock(){
    if(!mModelData)return;
    if(!instance(this)->prepared)makeDL();
    for(unsigned i=0;i<mModelData->getMaterialNum();i++)mMatPackets[i].lock();
}
void J3DModel::diff(){makeDL();}
int J3DModel::newDifferedDisplayList(u32 mask){
    if(!mModelData)return JET_InvalidArg;
    mDiffFlag=mask;
    for(unsigned i=0;i<mModelData->getShapeNum();i++)mShapePackets[i].mDiffFlag=mask;
    return JET_Success;
}
void ddInvalidatePoseView(J3DModel *m){
    if(auto obj=instance(m))obj->readyView=0;
}
// A142 view palette. Compare all 48 bytes, including signed zeros and NaN
// payloads. Both views are word aligned, unlike generic byte buffers.
#include "JSystem/J3D/J3DTransform.h"
static inline bool differentView142(const Mtx &a,const Mtx &b){
    static_assert(sizeof(Mtx)==48 && sizeof(unsigned)==4,"3x4 camera");
    for(int r=0;r<3;++r){
        unsigned x[4],y[4];
        __builtin_memcpy(x,a[r],sizeof x);
        __builtin_memcpy(y,b[r],sizeof y);
        if((x[0]^y[0])|(x[1]^y[1])|(x[2]^y[2])|(x[3]^y[3]))return true;
    }
    return false;
}
// layout() gives world, envelope, draw and normal disjoint arrays.
// Preserve both buffer swaps and the previous normal on singular transforms.
// A hidden step still advances that history. CPU skinning stays on the SDK path.
static void resolveView142(J3DMtxBuffer *mb,const Mtx &view){
    const auto *tree=mb->mJointTree;
    const auto &d=tree->mMtxData;
    auto draw=mb->getDrawMtxPtr();
    auto normal=mb->getNrmMtxPtr();
    for(unsigned i=0;i<d.mCount;++i){
        const unsigned id=d.mDrawMtxIdx[i];
        // B181 unit view. layout() allocates draw, normal and all source
        // tables separately. Billboards need post-concat adjustment before
        // normals can be committed, non-unit normals need inverse transpose.
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
        const bool env=d.mDrawMtxFlag[i]!=0;
        const unsigned type=env ? 0 : tree->mJoints[id]->getMtxType();
        const unsigned unit=(env ? mb->mEnvelopeScaleFlags : mb->mScaleFlags)[id];
        const auto rhs=env ? mb->mWeightEnvelopeMatrices[id] : mb->mWorldMatrices[id];
        if(unit==1 && type!=1 && type!=2){
            auto dst=draw[i];
            auto nrm=normal[i];
            // Same operands and instruction order as PSMTXConcat. Store
            // each row both with translation and without before reuse.
            __asm__ volatile(
            "vldmia %[rhs],{s0-s11}\n"
            "vldmia %[lhs],{s12-s23}\n"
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
            "vstmia %[dst]!,{s24-s27}\n"
            "vstmia %[nrm]!,{s24-s26}\n"
            "vmul.f32 s24,s16,s0\n"
            "vmul.f32 s25,s16,s1\n"
            "vmul.f32 s26,s16,s2\n"
            "vmul.f32 s27,s16,s3\n"
            "vmla.f32 s24,s17,s4\n"
            "vmla.f32 s25,s17,s5\n"
            "vmla.f32 s26,s17,s6\n"
            "vmla.f32 s27,s17,s7\n"
            "vmla.f32 s24,s18,s8\n"
            "vmla.f32 s25,s18,s9\n"
            "vmla.f32 s26,s18,s10\n"
            "vmla.f32 s27,s18,s11\n"
            "vadd.f32 s27,s27,s19\n"
            "vstmia %[dst]!,{s24-s27}\n"
            "vstmia %[nrm]!,{s24-s26}\n"
            "vmul.f32 s24,s20,s0\n"
            "vmul.f32 s25,s20,s1\n"
            "vmul.f32 s26,s20,s2\n"
            "vmul.f32 s27,s20,s3\n"
            "vmla.f32 s24,s21,s4\n"
            "vmla.f32 s25,s21,s5\n"
            "vmla.f32 s26,s21,s6\n"
            "vmla.f32 s27,s21,s7\n"
            "vmla.f32 s24,s22,s8\n"
            "vmla.f32 s25,s22,s9\n"
            "vmla.f32 s26,s22,s10\n"
            "vmla.f32 s27,s22,s11\n"
            "vadd.f32 s27,s27,s23\n"
            "vstmia %[dst]!,{s24-s27}\n"
            "vstmia %[nrm]!,{s24-s26}\n"
            : [dst]"+&r"(dst),[nrm]"+&r"(nrm)
            : [lhs]"r"(view),[rhs]"r"(rhs)
            : "d0","d1","d2","d3","d4","d5","d6","d7","d8","d9","d10","d11","d12","d13","memory");
        }else{
            PSMTXConcat(view,rhs,draw[i]);
            if(type==1)J3DCalcBBoardMtx(draw[i]);
            if(type==2)J3DCalcYBBoardMtx(draw[i]);
            if(unit==1){
                #pragma GCC unroll 3
                for(int r=0;r<3;++r)__builtin_memcpy(normal[i][r],draw[i][r],12);
            }else J3DPSCalcInverseTranspose(draw[i],normal[i]);
        }
#else
        unsigned unit;
        if(d.mDrawMtxFlag[i]){
            PSMTXConcat(view,mb->mWeightEnvelopeMatrices[id],draw[i]);
            unit=mb->mEnvelopeScaleFlags[id];
        }else{
            PSMTXConcat(view,mb->mWorldMatrices[id],draw[i]);
            const unsigned type=tree->mJoints[id]->getMtxType();
            if(type==1)J3DCalcBBoardMtx(draw[i]);
            if(type==2)J3DCalcYBBoardMtx(draw[i]);
            unit=mb->mScaleFlags[id];
        }
        if(unit==1){
            for(int r=0;r<3;++r)__builtin_memcpy(normal[i][r],draw[i][r],12);
        }else J3DPSCalcInverseTranspose(draw[i],normal[i]);
#endif
#line 242
    }
}
void J3DModel::viewCalc(){
    if(!mMtxBuffer||mMtxBuffer->mCurrentViewNumber>=instance(this)->views)return;
    PSMTXCopy(j3dSys.mViewMtx,mInternalView);
    mMtxBuffer->swapDrawMtx();mMtxBuffer->swapNrmMtx();
    if(mFlags&J3DMODEL_SkinPosCpu){
        mMtxBuffer->calcDrawMtx(mFlags,mModelScale,mInternalView);
        mMtxBuffer->calcNrmMtx();
    }else resolveView142(mMtxBuffer,mInternalView);
    instance(this)->readyView=1+mMtxBuffer->mCurrentViewNumber;
}
void J3DModel::update(){calc();calcMaterial();entry();}
void J3DModel::entry(){
    if(!mModelData)return;
    j3dSys._38=this;
    if(!instance(this)->prepared)makeDL();
    instance(this)->prepared=false;
    viewCalc();
    for(auto node=mModelData->mJointTree.mHierarchy;node->_00;node++)if(node->_00==17){
        auto &p=mMatPackets[node->_02];
        auto buffer=j3dSys.getDrawBuffer(p.mMaterial->isDrawModeXlu()?1:0);
        if(!buffer||!buffer->mBuffer)continue;
        auto saved=buffer->mZMtx;
        buffer->mZMtx=&mMtxBuffer->mWorldMatrices[p.mMaterial->mJoint->mJointIdx];
        p.entry(buffer);
        buffer->mZMtx=saved;
    }
}
int J3DModel::newDifferedTexMtx(J3DTexDiffFlag mode){
    auto obj=instance(this);
    if(!obj)return JET_InvalidArg;
    if(obj->effects)return JET_Success;
    unsigned count=mModelData->getShapeNum(),total=0;
    auto slots=[&](unsigned i){
        if(mode==TEXDIFF_Default)return 10u;
        auto mat=mShapePackets[i].mShape->getMaterial();
        for(unsigned k=10;k;k--)if(mat->getTexMtx(k-1))return k;
        return 0u;
    };
    for(unsigned i=0;i<count;i++)total+=slots(i);
    obj->effects=::operator new(count*sizeof(J3DTexMtxObj)+total*(sizeof(Mtx)+sizeof(Mtx44)),32);
    if(!obj->effects)return JET_OutOfMemory;
    auto desc=(J3DTexMtxObj*)obj->effects;
    auto transform=(Mtx*)(desc+count);
    auto effect=(Mtx44*)(transform+total);
    for(unsigned i=0;i<count;i++){
        auto n=slots(i);
        mShapePackets[i].mTexMtxObj=new(desc+i) J3DTexMtxObj{transform,effect,(u16)n};
        for(unsigned k=0;k<n;k++){
            PSMTXIdentity(transform[k]);
            auto tex=mShapePackets[i].mShape->getMaterial()->getTexMtx(k);
            if(tex)__builtin_memcpy(effect[k],tex->getTexMtxInfo().mEffectMtx,sizeof(Mtx44));
            else for(int r=0;r<4;r++)for(int c=0;c<4;c++)effect[k][r][c]=float(r==c);
        }
        transform+=n;effect+=n;
    }
    return JET_Success;
}
void J3DModel::calcDiffTexMtx(){
    if(!mModelData)return;
    for(unsigned i=0;i<mModelData->getMaterialNum();i++){
        auto &p=mMatPackets[i];
        auto v=p.mMaterial;
        auto out=p.mInitShapePacket->mTexMtxObj;
        if(!out)continue;
        v->calcDiffTexMtx(mMtxBuffer->mWorldMatrices[v->mJoint->mJointIdx]);
        for(unsigned k=0;k<out->mTexMtxNum;k++){
            auto tex=v->getTexMtx(k);
            if(tex)PSMTXCopy(tex->getMtx(),out->getMtx(k));
        }
        p.queued->valid=ddCaptureState(v,&p.queued->state);
        auto &state=p.queued->state;
        if(p.queued->valid&&ddWorldEnv(state.environment)){
            unsigned k=(state.gen[ddEnvUnit(state.environment)][2]-30u)/3;
            if(k>=out->mTexMtxNum||!v->getTexMtx(k))continue;
            const auto &s=v->getTexMtx(k)->getTexMtxInfo().mSRT;
            for(unsigned r=0;r<2;r++){
                for(unsigned j=0;j<3;j++)
                    state.envRows[r][j]=out->mEffMtx[k][r][j]*(r?-.5f*s.mScaleY:.5f*s.mScaleX);
                state.envRows[r][3]=.5f+(r?s.mTranslationY:s.mTranslationX);
            }
        }
    }
}

J3DPacket::~J3DPacket()=default;
J3DDrawPacket::~J3DDrawPacket()=default;
J3DMatPacket::~J3DMatPacket()=default;
J3DShapePacket::~J3DShapePacket()=default;
J3DMatPacket::J3DMatPacket():mInitShapePacket(nullptr),mShapePacket(nullptr),
    mMaterial(nullptr),mDiffFlag(0),mTexture(nullptr),mMaterialAnm(nullptr),queued(nullptr){}
J3DShapePacket::J3DShapePacket():mShape(nullptr),mMtxBuffer(nullptr),
    mBaseMtxPtr(nullptr),mDiffFlag(0),mModel(nullptr){}
void J3DPacket::addChildPacket(J3DPacket *child){
    if(!child||child==this)return;
    child->mNextPacket=mChildPacket;mChildPacket=child;
}
bool J3DPacket::entry(J3DDrawBuffer *buf){
    if(!buf||!buf->mCallBackPacket||buf->mCallBackPacket==this)return false;
    buf->mCallBackPacket->addChildPacket(this);
    return true;
}
void J3DPacket::draw(){
    for(auto child=mChildPacket;child;child=child->mNextPacket)child->draw();
}
void J3DDrawPacket::draw(){J3DPacket::draw();}
extern "C" double ddCameraGekkoSeedForView(double);
static inline float ddFacingAxis85(const float m[3][4],int i){
    float x=m[0][i],y=m[1][i],z=m[2][i];float s=(x*x+y*y)+z*z;
    return s>0.f?float(ddCameraGekkoSeedForView(s))*s:s;
}
// Used solely for original unskinned ConcatView shape packets, not simpleDraw,
// joint-level billboards, envelopes, NBT scale overrides or shared matrix mutation.
static __attribute__((noinline)) int ddFacingShape85(J3DShapePacket *packet,const DDMesh *mesh){
    auto model=packet->mModel;auto sh=packet->mShape;auto mb=packet->mMtxBuffer;
    if(!model||model->mDeformData||!model->mModelData||!(model->mModelData->getFlag()&0x10)||!mb||
       (model->mFlags&(J3DMODEL_SkinPosCpu|J3DMODEL_SkinNrmCpu))||sh->mId>=mesh->shapeCount)return -1;
    const auto *base=(const unsigned char*)mesh;
    const auto &range=((const DDMeshShape*)(base+mesh->shapes))[sh->mId];
    if(range.count!=1)return -1;
    const auto &g=((const DDMeshGroup*)(base+mesh->groups))[range.first];
    if((g.kind!=1&&g.kind!=2)||g.used!=1||g.slots!=1)return -1;
    auto dt=sh->mDrawMtxData;unsigned id=g.matrices[0];
    if(id>=dt->mCount||id>=10||dt->mDrawMtxFlag[id])return -1;
    unsigned joint=dt->mDrawMtxIdx[id];if(joint>=model->mModelData->getJointNum()||
       model->mModelData->getJointNodePointer(joint)->getMtxType()!=0)return -1;
    // NBT scaling is a distinct PAL path. The supplied game bound assets all
    // use single normal/NONE instead; reject unproven external NBT setup.
    if(sh->getNBTFlag()||model->mModelData->checkBumpFlag())return -1;
    Mtx pos[10];Mtx33 nr[10];auto &mat=pos[id];auto &norm=nr[id];
    const auto &v=mb->getDrawMtxPtr()[id];__builtin_memcpy(mat,v,48);
    float dx=ddFacingAxis85(v,0),dz=ddFacingAxis85(v,2);mat[0][0]=dx;
    mat[1][0]=mat[2][0]=mat[0][2]=0.f;
    if(g.kind==1){
        float dy=ddFacingAxis85(v,1);
        mat[0][1]=mat[2][1]=mat[1][2]=0.f;mat[1][1]=dy;mat[2][2]=dz;
        for(unsigned r=0;r<3;r++)for(unsigned k=0;k<3;k++)norm[r][k]=0.f;
        norm[0][0]=1.f/dx;norm[1][1]=1.f/dy;norm[2][2]=1.f/dz;
    }else{
        // PAL Y-axis billboard preserves the entire Y column; normalize
        // (0,-m21,m11) using Gekko estimate + original Newton step.
        const float x=-v[2][1],y=v[1][1],l=y*y+x*x;
        if(!(l>0.f)||!mb->mScaleFlags)return -1;
        float inv=float(ddCameraGekkoSeedForView(l));
        inv=(.5f*inv)*__builtin_fmaf(-(inv*inv),l,3.f);
        mat[1][2]=(x*inv)*dz;mat[2][2]=(y*inv)*dz;
        if(mb->mScaleFlags[joint]==1)
            for(unsigned r=0;r<3;r++)__builtin_memcpy(norm[r],mat[r],12);
        else{
            // No light or normal-derived coordinate is read by either authored
            // type-2 shape (lights1/snowman1). For a new nonorthonormal lit or
            // normal-mapped type-2 shape, stay on the previous route pending proof.
            if(ddTextures.envEnabled||(ddTextures.channels&&ddTextures.lit[0]))return -1;
            for(unsigned r=0;r<3;r++)__builtin_memcpy(norm[r],mat[r],12);
        }
    }
    ddNormalView(nr);int ok=ddDrawShape(mesh,sh->mId,pos,id+1);ddNormalView(mb->getNrmMtxPtr());
    return ok;
}
extern "C" {extern unsigned ddBoxRaw6Joint86,ddBoxRaw6Scope86;}
extern "C" {extern unsigned ddFadeOpacity,ddFadeCount,ddFadeStats[10];unsigned ddReadFade264(const void*);}
namespace {
struct FadeScope264 {
    unsigned prior;
    explicit FadeScope264(const void *owner):prior(ddFadeOpacity){
        unsigned a=ddFadeCount?ddReadFade264(owner):255;
        ddFadeOpacity=a<255?a:0;
        if(ddFadeOpacity)++ddFadeStats[5];
    }
    ~FadeScope264(){ddFadeOpacity=prior;}
};
}
void J3DShapePacket::drawFast(){
    if(checkFlag(0x10)||!mShape||mShape->checkFlag(J3DShape::IsHidden))return;
    if(!mMtxBuffer||!mShape->mDrawMtxData||
       mMtxBuffer->mCurrentViewNumber>=mMtxBuffer->mModelType){if(ddCourseTraceEnabled)ddCourseTraceFail("packet-palette",__LINE__);ddShapeRejected++;return;}
    FadeScope264 fade264(mModel);
    j3dSys.mShapePacket=this;j3dSys._38=mModel;
    const DDMesh *mesh=mShape->nativeMesh;
    if(mModel&&mModel->mDeformData){
        mesh=ddClusterMesh(mModel->mDeformData,mesh);
        if(!mesh){if(ddCourseTraceEnabled)ddCourseTraceFail("cluster-mesh",__LINE__);ddShapeRejected++;return;}
    }
    // DD99 original PNMTXIDX: packet implementation performs original shape.drawFast inline.
    // Update only after a real shape/matrix/mesh was resolved, not on a hidden or null packet.
    J3DShape::sEnvelopeFlag=mShape->_48;
    // J183b: shell highlight coordinates already belong to the mesh.
    if(mesh&&mShape->mId<mesh->shapeCount){
        const auto *b=(const unsigned char*)mesh;
        auto &range=((const DDMeshShape*)(b+mesh->shapes))[mShape->mId];
        if(range.count==1){
            unsigned kind=((const DDMeshGroup*)(b+mesh->groups))[range.first].kind;
            if(__builtin_expect(kind==1||kind==2,0)){
                int ok=ddFacingShape85(this,mesh);if(ok>=0){if(!ok)ddShapeRejected++;return;}
            }
        }
    }
    ddNormalView(mMtxBuffer->getNrmMtxPtr());
    unsigned oldBox86=ddBoxRaw6Scope86;ddBoxRaw6Scope86=0;
    if(__builtin_expect(ddBoxRaw6Joint86!=0,0)&&mesh&&mShape->mId<mesh->shapeCount&&
       mModel&&mModel->mModelData&&(mModel->mModelData->getFlag()&0x10)&&!mModel->mDeformData&&
       !(mModel->mFlags&(J3DMODEL_SkinPosCpu|J3DMODEL_SkinNrmCpu))&&!mShape->getNBTFlag()&&
       !mModel->mModelData->checkBumpFlag()){
        auto base=(const unsigned char*)mesh;
        auto &range=((const DDMeshShape*)(base+mesh->shapes))[mShape->mId];
        if(range.count==1){
            auto &g=((const DDMeshGroup*)(base+mesh->groups))[range.first];
            auto dt=mShape->mDrawMtxData;unsigned id=g.matrices[0];
            if(!g.kind&&g.used==1&&g.slots==1&&id<dt->mCount&&!dt->mDrawMtxFlag[id]&&
               1u+dt->mDrawMtxIdx[id]==ddBoxRaw6Joint86)ddBoxRaw6Scope86=1;
        }
    }
    if(!ddDrawShape(mesh,mShape->mId,mMtxBuffer->getDrawMtxPtr(),
                    mShape->mDrawMtxData->mCount))ddShapeRejected++;
    ddBoxRaw6Scope86=oldBox86;
}
void J3DShapePacket::draw(){
    if(mShape&&!checkFlag(0x10))mShape->loadPreDrawSetting();
    drawFast();
}
void J3DMatPacket::addShapePacket(J3DShapePacket *shape){
    if(!shape||shape==mShapePacket)return;
    shape->mNextPacket=mShapePacket;mShapePacket=shape;
}

extern "C" unsigned ddDynamic183;
extern "C" const float *ddParadeQ127;
// DD_BALL258. Wanwan's jaw morph moves the surface but supplies no
// matching normal tracks. Transform the deformed position on the GPU.
// All 132 shell vertices are on a sphere about local zero, radius ~300.
// The collar, mouth, and eyes have their own material / generator.
static bool ddWanSphere258(J3DShapePacket *p,Mtx out) {
    const DDMesh *body=p->mShape->nativeMesh;
    auto mb=p->mMtxBuffer;
    auto dt=p->mShape->mDrawMtxData;
    // Track and item meshes share a radius, but swap shell/mouth IDs.
    if(!body || body->shapeCount!=4 || body->groupCount!=4 ||
       !((body->vertexCount==322 && p->mShape->mId==2 && body->indexCount==814) ||
         (body->vertexCount==160 && p->mShape->mId==3 && body->indexCount==510)) ||
       !mb || mb->mCurrentViewNumber>=mb->mModelType || !dt || dt->mCount!=1 ||
       !mb->getDrawMtxPtr())return false;
    const auto &m=mb->getDrawMtxPtr()[0];
    float x=-m[0][3],y=-m[1][3],z=-m[2][3];
    const float h=x*x+z*z,d=h+y*y;
    const float scale2=m[0][0]*m[0][0]+m[0][1]*m[0][1]+m[0][2]*m[0][2];
    if(!(h>1.f && d<1.e14f && scale2>1.e-6f && scale2<1.e6f))return false;
    const float inv=1.f/__builtin_sqrtf(d),hi=1.f/__builtin_sqrtf(h);
    // Face the actual eye ray, even at the sides of a wide viewport.
    const float rx=z*hi,rz=-x*hi;
    x*=inv;y*=inv;z*=inv;
    const float ux=y*rz,uy=z*rx-x*rz,uz=-y*rx;
    const float k=1.f/(300.f*__builtin_sqrtf(scale2));
    const float u=.486f-.04f*out[2][0],v=.474f+.04f*out[2][1];
    // Q stays positive even on the rear hemisphere. Preserve the dark
    // perimeter and sample the middle of the ramp below the jaw.
    for(int j=0;j<3;j++){
        float a=m[0][j]*k,b=m[1][j]*k,c=m[2][j]*k;
        float q=.475f*(x*a+y*b+z*c);
        out[0][j]=u*q+.227f*(rx*a+rz*c);
        out[1][j]=v*q-.231f*(ux*a+uy*b+uz*c);
        out[2][j]=q;
    }
    out[0][3]=u*.525f;out[1][3]=v*.525f;out[2][3]=.525f;
    return true;
}
// The authored base ramp uses GX_TG_MTX3x4 normals. Preserve its third row.
// Only called for packets tagged by the two Wanwan body view setters.
static __attribute__((noinline)) void ddWanDraw143(J3DShapePacket *p) {
    auto &t=ddTextures;
    const auto obj=p->mTexMtxObj;
    auto mat=p->mShape?p->mShape->getMaterial():nullptr;
    auto tx=mat?mat->getTexMtx(0):nullptr;
    if(!tx||!obj||!obj->mEffMtx||!obj->mTexMtxNum||ddParadeQ127||
       t.envEnabled!=DD_ENV_WORLD_BASE||t.gens!=1||t.count!=1||t.indCount||
       t.tev[0].coord||t.tev[0].map||t.badGen[0]||t.texMatrix[0]!=30||
       t.transformed[0]||t.transformed[1]||t.copyUV||
       !t.image[0].data||t.image[0].fmt!=0||t.image[0].h!=64||t.image[0].w!=64||
       t.image[0].s||t.image[0].t||
       t.tev[0].rgb[0]!=6||t.tev[0].rgb[1]!=4||t.tev[0].rgb[2]!=8||t.tev[0].rgb[3]!=2){
        p->draw();return;
    }
    const auto &ti=tx->getTexMtxInfo();const auto &v=ti.mSRT;
    if(ti.mInfo!=11||v.mRotation||ti.mCenter.x!=.5f||ti.mCenter.y!=.5f){p->draw();return;}
    Mtx basis={},ident={},project;
    ddType7Rows(v.mScaleX,v.mScaleY,0.f,1.f,.5f,.5f,v.mTranslationX,v.mTranslationY,basis);
    basis[2][2]=1.f;ident[0][0]=ident[1][1]=ident[2][2]=1.f;
    // View-space normal is already supplied by the instance palette.
    if(!ddPacketShellType11(project,basis,obj->mEffMtx[0],j3dSys.mViewMtx,ident)){p->draw();return;}
    const bool sphere258=ddWanSphere258(p,project);
    float savedQ258[4];
    Mtx saved;__builtin_memcpy(saved,t.envRows,32);
    auto oldBad=t.badGen[1];auto oldMatrix=t.texMatrix[1];
    __builtin_memcpy(t.envRows,project,32);ddParadeQ127=project[2];
    // Same map0 -> projected sampler route as the single-stage Thunder item.
    t.envEnabled=DD_ENV_VIEW_SECOND_PROJ;t.gens=2;t.badGen[0]=1;t.badGen[1]=0;
    t.tev[0].coord=1;t.texMatrix[1]=30;t.texMatrix[0]=60;
    if(sphere258){
        __builtin_memcpy(savedQ258,t.uv[1],16);
        __builtin_memcpy(t.uv[1],project[2],16);
        t.envEnabled=DD_ENV_POS_SECOND_PROJ;
    }
    p->draw();
    if(sphere258)__builtin_memcpy(t.uv[1],savedQ258,16);
    ddParadeQ127=nullptr;__builtin_memcpy(t.envRows,saved,32);
    t.envEnabled=DD_ENV_WORLD_BASE;t.gens=1;t.badGen[0]=0;t.badGen[1]=oldBad;
    t.tev[0].coord=0;t.texMatrix[1]=oldMatrix;t.texMatrix[0]=30;
}

void J3DMatPacket::draw(){
    bool bound=false;
    for(auto p=mShapePacket;p;p=static_cast<J3DShapePacket*>(p->mNextPacket)){
        if(p->checkFlag(0x10)||!p->mShape||p->mShape->checkFlag(J3DShape::IsHidden))continue;
        if(ddCourseTraceEnabled&&mMaterial&&p->mModel&&p->mModel->mModelData){
            auto data=p->mModel->mModelData;auto id=mMaterial->getIndex();
            if(id<data->getMaterialNum()&&data->getMaterialName())
                ddCourseTraceOwner(data,id,p->mShape->getIndex(),data->getMaterialName()->getName(id));
        }
        if(!bound){
            j3dSys.mMatPacket=this;j3dSys._58=mTexture;
            if(queued&&queued->valid&&queued->faceBinding)
                ddFaceConsumePacket(queued->faceBinding,mMaterial->getIndex(),queued->state.tex);
            if(!queued||!queued->valid||!ddLoadState(mMaterial,&queued->state)){
                if(ddCourseTraceEnabled){ddCourseTraceFail("packet-material-bind",__LINE__);ddCourseTraceEnd();}ddShapeRejected++;return;
            }
            bound=true;
        }
        // A locked queue can retain the packet across many animated poses.
        // A stationary camera says nothing about the world/envelope matrices.
        // Refresh once per pose/view, then reuse across its material packets.
        if(auto m=p->mModel){
            auto obj=instance(m);
            if(obj&&m->mMtxBuffer&&
               (obj->readyView!=1+m->mMtxBuffer->mCurrentViewNumber||
                differentView142(m->mInternalView,j3dSys.mViewMtx)))m->viewCalc();
        }
        // Only the tagged packet owns this draw-time light override.
        if(__builtin_expect(queued && queued->lightRoute!=DDQueuedState::Default && p==mInitShapePacket,0)){
            unsigned prev=ddDynamic183;
            ddDynamic183=1;
            if(queued->lightRoute==DDQueuedState::Wan143)
                ddWanDraw143(p);
            else p->draw(); // same live normal map and signed TEV as the player
            ddDynamic183=prev;
        }else p->draw();
        if(ddCourseTraceEnabled)ddCourseTraceEnd();
    }
}
static bool insert(J3DDrawBuffer *buf,J3DMatPacket *p,unsigned slot){
    if(!buf||!buf->mBuffer||slot>=buf->mBufferSize||!p)return false;
    auto &head=buf->mBuffer[slot];
    // A packet has one intrusive link. Reject repeated entry even if its
    // texture or depth would now place it in a different bucket.
    auto q=p->queued;
    if(!q||(q->owner==buf&&q->generation==buf->generation))return false;
    q->owner=buf;q->generation=buf->generation;
    p->mNextPacket=head;head=p;
    return true;
}
bool J3DDrawBuffer::entryMatSort(J3DMatPacket *p){
    if(!p||!p->queued||!mBufferSize)return false;
    unsigned key=p->queued->state.tex[0];
    return insert(this,p,key==65535?0:key%mBufferSize);
}
bool J3DDrawBuffer::entryMatAnmSort(J3DMatPacket *p){
    if(!p||!mBufferSize)return false;
    if(!p->mMaterialAnm)return entryMatSort(p);
    return insert(this,p,((u32)p->mMaterialAnm>>2)%mBufferSize);
}
void J3DDrawBuffer::entryZSort(J3DMatPacket *p){
    if(!mBufferSize)return;
    unsigned slot=0;
    if(mZMtx&&mZRatio>0){
        auto &v=j3dSys.mViewMtx[2];
        auto &m=*mZMtx;
        float depth=-(v[0]*m[0][3]+v[1]*m[1][3]+v[2]*m[2][3]+v[3]);
        if(depth>=mZFar)slot=mBufferSize-1;
        else if(depth>mZNear)slot=(unsigned)((depth-mZNear)/mZRatio);
        if(slot>=mBufferSize)slot=mBufferSize-1;
    }
    insert(this,p,slot);
}
bool J3DDrawBuffer::entryNonSort(J3DMatPacket *p){return insert(this,p,0);}
bool J3DDrawBuffer::entryModelSort(J3DMatPacket *p){
    return p&&(mCallBackPacket?p->J3DPacket::entry(this):entryNonSort(p));
}
bool J3DDrawBuffer::entryInvalidSort(J3DMatPacket *p){return p&&p->J3DPacket::entry(this);}
bool J3DMatPacket::entry(J3DDrawBuffer *buf){
    if(!buf||!buf->mBuffer||!buf->mBufferSize||!queued||!queued->valid)return false;
    mShapePacket=mInitShapePacket;
    switch(buf->mSortType){
    case J3DDrawBuffer::J3DSORT_Mat:return buf->entryMatSort(this);
    case J3DDrawBuffer::J3DSORT_MatAnm:return buf->entryMatAnmSort(this);
    case J3DDrawBuffer::J3DSORT_Z:buf->entryZSort(this);return true;
    case J3DDrawBuffer::J3DSORT_Model:return buf->entryModelSort(this);
    case J3DDrawBuffer::J3DSORT_INVALID:return buf->entryInvalidSort(this);
    default:return buf->entryNonSort(this);
    }
}

// J120. Called only in the same ExModel update after calcMaterial and
// its makeDL snapshot. entry and prepareShapePackets only link packets
// and update the draw view. Keep per-instance output and world rows live.
void ddPublishTex120(J3DModel *model){
    if(!model->mModelData)return;
    for(unsigned i=0;i<model->mModelData->getMaterialNum();i++){
        auto &p=model->mMatPackets[i];
        auto v=p.mMaterial;
        auto out=p.mInitShapePacket->mTexMtxObj;
        if(!out)continue;
        for(unsigned k=0;k<out->mTexMtxNum;k++){
            auto tex=v->getTexMtx(k);
            if(tex)PSMTXCopy(tex->getMtx(),out->getMtx(k));
        }
        auto &state=p.queued->state;
        if(p.queued->valid&&ddWorldEnv(state.environment)){
            unsigned k=(state.gen[ddEnvUnit(state.environment)][2]-30u)/3;
            if(k>=out->mTexMtxNum||!v->getTexMtx(k))continue;
            const auto &s=v->getTexMtx(k)->getTexMtxInfo().mSRT;
            for(unsigned r=0;r<2;r++){
                for(unsigned j=0;j<3;j++)
                    state.envRows[r][j]=out->mEffMtx[k][r][j]*(r?-.5f*s.mScaleY:.5f*s.mScaleX);
                state.envRows[r][3]=.5f+(r?s.mTranslationY:s.mTranslationX);
            }
        }
    }
}


#include "Kaneshige/ExModel.h"
extern void ddApplyCamLight63(ExModel&,u32,const JGeometry::TVec3f&,u32);
// The effect matrix is supplied AFTER the frame's material capture.
// Re-publish only the per-instance slot-0 type-11 reflection rows.
extern "C" __attribute__((noinline)) void ddWanPacket141(J3DModel *m) {
    if(!m || !m->mModelData || !m->mMatPackets)return;
    for(unsigned i=0;i<m->mModelData->getMaterialNum();++i){
        auto &p=m->mMatPackets[i];
        if(p.queued)p.queued->lightRoute=DDQueuedState::Default;
        if(!p.queued||!p.queued->valid||!p.mMaterial||!p.mInitShapePacket||
           p.mInitShapePacket->mModel!=m)continue;
        auto &s=p.queued->state;
        if(s.environment!=DD_ENV_WORLD_BASE || s.gen[0][0]!=0 ||
           s.gen[0][1]!=1 || s.gen[0][2]!=30)continue;
        auto out=p.mInitShapePacket->mTexMtxObj;
        if(!out||!out->mTexMtxNum||!out->mEffMtx)continue;
        auto tx=p.mMaterial->getTexMtx(0);
        if(!tx||tx->getTexMtxInfo().mInfo!=11)continue;
        p.queued->lightRoute=DDQueuedState::Wan143;
        const auto &t=tx->getTexMtxInfo().mSRT;
        for(unsigned r=0;r<2;++r){
            for(unsigned j=0;j<3;++j)s.envRows[r][j]=out->mEffMtx[0][r][j]*(r?-.5f*t.mScaleY:.5f*t.mScaleX);
            s.envRows[r][3]=.5f+(r?t.mTranslationY:t.mTranslationX);
        }
    }
}
void ddWanView141(ExModel& model,u32 view,const JGeometry::TVec3f &pos){
    if(!model.mModel)return;
    ddApplyCamLight63(model,view,pos,0);
    for(u16 i=0;i<model.mLevelCnt;++i)ddWanPacket141(model.mModel[i]);
}
