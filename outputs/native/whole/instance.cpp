#include "JSystem/J3D/J3DSys.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/J3D/J3DDrawBuffer.h"
#include "JSystem/J3D/J3DTexMtx.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "model_asset.h"

bool ddCaptureState(J3DMaterial *,DDMaterialState *);
bool ddLoadState(J3DMaterial *,const DDMaterialState *);
extern "C" unsigned ddShapeRejected;
extern "C" const DDMesh *ddClusterMesh(J3DDeformData*,const DDMesh*);
struct DDQueuedState {
    DDMaterialState state;
    J3DDrawBuffer *owner;
    unsigned generation;
    bool valid;
};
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
void J3DModel::calcMaterial(){
    if(!mModelData)return;
    j3dSys._38=this;
    mModelData->syncJ3DSys();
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
void J3DModel::viewCalc(){
    if(!mMtxBuffer||mMtxBuffer->mCurrentViewNumber>=instance(this)->views)return;
    PSMTXCopy(j3dSys.mViewMtx,mInternalView);
    mMtxBuffer->swapDrawMtx();mMtxBuffer->swapNrmMtx();
    mMtxBuffer->calcDrawMtx(mFlags,mModelScale,mInternalView);
    mMtxBuffer->calcNrmMtx();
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
void J3DShapePacket::drawFast(){
    if(checkFlag(0x10)||!mShape||mShape->checkFlag(J3DShape::IsHidden))return;
    if(!mMtxBuffer||!mShape->mDrawMtxData||
       mMtxBuffer->mCurrentViewNumber>=mMtxBuffer->mModelType){ddShapeRejected++;return;}
    j3dSys.mShapePacket=this;j3dSys._38=mModel;
    const DDMesh *mesh=mShape->nativeMesh;
    if(mModel&&mModel->mDeformData){
        mesh=ddClusterMesh(mModel->mDeformData,mesh);
        if(!mesh){ddShapeRejected++;return;}
    }
    ddNormalView(mMtxBuffer->getNrmMtxPtr());
    if(!ddDrawShape(mesh,mShape->mId,mMtxBuffer->getDrawMtxPtr(),
                    mShape->mDrawMtxData->mCount))ddShapeRejected++;
}
void J3DShapePacket::draw(){
    if(mShape&&!checkFlag(0x10))mShape->loadPreDrawSetting();
    drawFast();
}
void J3DMatPacket::addShapePacket(J3DShapePacket *shape){
    if(!shape||shape==mShapePacket)return;
    shape->mNextPacket=mShapePacket;mShapePacket=shape;
}
void J3DMatPacket::draw(){
    bool bound=false;
    for(auto p=mShapePacket;p;p=static_cast<J3DShapePacket*>(p->mNextPacket)){
        if(p->checkFlag(0x10)||!p->mShape||p->mShape->checkFlag(J3DShape::IsHidden))continue;
        if(!bound){
            j3dSys.mMatPacket=this;j3dSys._58=mTexture;
            if(!queued||!queued->valid||!ddLoadState(mMaterial,&queued->state)){
                ddShapeRejected++;return;
            }
            bound=true;
        }
        // The camera can change after entry for a locked or split-screen queue.
        if(p->mModel&&__builtin_memcmp(p->mModel->mInternalView,j3dSys.mViewMtx,sizeof(Mtx)))
            p->mModel->viewCalc();
        p->draw();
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
