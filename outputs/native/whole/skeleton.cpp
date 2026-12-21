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
    PSMTXCopy(m,J3DSys::mCurrentMtx);
    scaleBasis(J3DSys::mCurrentMtx,s);
    J3DSys::mCurrentS.set(s.x,s.y,s.z);
    J3DSys::mParentS.set(1.f,1.f,1.f);
}
static void compose(bool maya,Mtx local,const Vec &scale){
    J3DJoint *joint=J3DMtxCalc::mJoint;
    J3DMtxBuffer *buffer=J3DMtxCalc::mMtxBuffer;
    const unsigned id=joint->mJointIdx;
    Vec &running=J3DSys::mCurrentS;
    Vec &parent=J3DSys::mParentS;
    if(!maya){running.x*=scale.x;running.y*=scale.y;running.z*=scale.z;}
    const Vec &test=maya?scale:running;
    bool unit=test.x==1&&test.y==1&&test.z==1;
    if(!unit)scaleBasis(local,scale);
    if(maya){
        if(joint->mIgnoreParentScaling==1){
            float prev[]={parent.x,parent.y,parent.z};
            for(int i=0;i<3;i++)if(prev[i]!=1&&prev[i]!=0){
                float inv=1.f/prev[i];
                for(int j=0;j<3;j++)local[i][j]*=inv;
            }
        }
        parent=scale;
    }
    buffer->mScaleFlags[id]=unit;
    PSMTXConcat(J3DSys::mCurrentMtx,local,buffer->mWorldMatrices[id]);
    PSMTXCopy(buffer->mWorldMatrices[id],J3DSys::mCurrentMtx);
}
static void single(bool maya,const J3DTransformInfo &t){
    Mtx local;
    J3DGetTranslateRotateMtx(t,local);
    compose(maya,local,t.mScale);
}
void J3DMtxCalcJ3DSysInitBasic::init(const Vec &s,const Mtx &m){beginPose(s,m);}
void J3DMtxCalcJ3DSysInitMaya::init(const Vec &s,const Mtx &m){beginPose(s,m);}
void J3DMtxCalcCalcTransformBasic::calcTransform(const J3DTransformInfo &t){single(false,t);}
void J3DMtxCalcCalcTransformMaya::calcTransform(const J3DTransformInfo &t){single(true,t);}
namespace {
struct Single final:J3DMtxCalcAnmBase {
    bool maya;
    Single(bool mode,J3DAnmTransform *a):J3DMtxCalcAnmBase(a),maya(mode){}
    void init(const Vec &s,const Mtx &m)override{beginPose(s,m);}
    void calc()override{
        J3DTransformInfo t;
        if(mBaseAnim&&mJoint->mJointIdx<mBaseAnim->_18){
            mBaseAnim->getTransform(mJoint->mJointIdx,&t);
            single(maya,t);
        }else single(maya,mJoint->mTransformInfo);
    }
};
Quaternion orientation(const S16Vec &r){
    float x=JMASinShort(r.x>>1),cx=JMACosShort(r.x>>1);
    float y=JMASinShort(r.y>>1),cy=JMACosShort(r.y>>1);
    float z=JMASinShort(r.z>>1),cz=JMACosShort(r.z>>1);
    return {x*cy*cz-cx*y*z,cx*y*cz+x*cy*z,cx*cy*z-x*y*cz,cx*cy*cz+x*y*z};
}
struct Blend final:J3DMtxCalcBlendAnmBase {
    bool maya,shared;
    Blend(bool mode,bool share):maya(mode),shared(share){}
    void init(const Vec &s,const Mtx &m)override{beginPose(s,m);}
    void calc()override{
        unsigned id=mJoint->mJointIdx;
        // Most frames have a single active motion. Preserve the original
        // rotation table lookup at endpoints and skip quaternion work.
        unsigned used=0,first=0;
        for(unsigned i=0;i<4;i++)if(mAnims[i]&&mWeights[i]>0&&id<mAnims[i]->_18){used++;first=i;}
        if(!used){single(maya,mJoint->mTransformInfo);return;}
        if(used==1){
            J3DTransformInfo one;
            mAnims[first]->getTransform(id,&one);
            if(shared&&id)one.mTranslation=mJoint->mTransformInfo.mTranslation;
            single(maya,one);return;
        }
        float total=0;
        Vec sc{},tr{};
        Quaternion q{};
        J3DTransformInfo t;
        for(int i=0;i<4;i++){
            float w=mWeights[i];
            if(!mAnims[i]||!(w>0)||id>=mAnims[i]->_18)continue;
            mAnims[i]->getTransform(id,&t);
            total+=w;
            sc.x+=t.mScale.x*w;sc.y+=t.mScale.y*w;sc.z+=t.mScale.z*w;
            tr.x+=t.mTranslation.x*w;tr.y+=t.mTranslation.y*w;tr.z+=t.mTranslation.z*w;
            auto r=orientation(t.mRotation);
            if(PSQUATDotProduct(&r,&q)<0)w=-w;
            q.x+=r.x*w;q.y+=r.y*w;q.z+=r.z*w;q.w+=r.w*w;
        }
        float inv=1.f/total;
        sc.x*=inv;sc.y*=inv;sc.z*=inv;
        tr.x*=inv;tr.y*=inv;tr.z*=inv;
        if(shared&&id)tr=mJoint->mTransformInfo.mTranslation;
        float k=2.f/PSQUATDotProduct(&q,&q);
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
void J3DJoint::recursiveCalc(){
    Mtx saved;
    PSMTXCopy(J3DSys::mCurrentMtx,saved);
    Vec scale=J3DSys::mCurrentS,parent=J3DSys::mParentS;
    auto *calc=mCurrentMtxCalc;
    auto *previous=J3DMtxCalc::mJoint;
    for(auto *joint=this;joint;joint=joint->getYounger()){
        mCurrentMtxCalc=joint->mMtxCalc?joint->mMtxCalc:calc;
        J3DMtxCalc::mJoint=joint;
        mCurrentMtxCalc->calc();
        if(joint->mFunction)joint->mFunction(joint,0);
        if(joint->mChild)joint->mChild->recursiveCalc();
        PSMTXCopy(saved,J3DSys::mCurrentMtx);
        J3DSys::mCurrentS.set(scale.x,scale.y,scale.z);
        J3DSys::mParentS.set(parent.x,parent.y,parent.z);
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
        __builtin_memset(dst,0,sizeof(Mtx));
        u8 unit=1;
        for(unsigned j=0;j<tree.mEnvelopeMixCnt[i];j++,k++){
            u16 idx=tree.mEnvelopeMixIdx[k];
            float weight=tree.mEnvelopeMixWeight[k];
            unit&=mScaleFlags[idx];
            Mtx tmp;
            PSMTXConcat(mWorldMatrices[idx],tree.mInvJointMtx[idx],tmp);
            for(int r=0;r<3;r++)for(int c=0;c<4;c++)dst[r][c]+=weight*tmp[r][c];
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
    float inv=det==0.f?0.f:1.f/det;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)n[i][j]=cof[i][j]*inv;
}
void J3DMtxBuffer::calcNrmMtx(){
    auto &d=mJointTree->mMtxData;
    auto draw=getDrawMtxPtr();
    auto normal=getNrmMtxPtr();
    for(unsigned i=0;i<d.mCount;i++){
        unsigned id=d.mDrawMtxIdx[i];
        if(!d.mDrawMtxFlag[i]&&mScaleFlags[id]){
            for(int r=0;r<3;r++)__builtin_memcpy(normal[i][r],draw[i][r],12);
        }else J3DPSCalcInverseTranspose(draw[i],normal[i]);
    }
}
void J3DModel::calcWeightEnvelopeMtx(){
    if(mMtxBuffer&&mMtxBuffer->mJointTree->mEnvelopeCnt)mMtxBuffer->calcWeightEnvelopeMtx();
}
void J3DModel::calc(){
    if(!mModelData||!mMtxBuffer)return;
    // Joint callbacks (including Jugem's rods) resolve their instance
    // through j3dSys. Preserve the parent when a callback evaluates a child.
    auto previous=j3dSys._38;
    j3dSys._38=this;
    if(mCalcCallBack)mCalcCallBack(this,0);
    mModelData->mJointTree.calc(mMtxBuffer,mModelScale,mPosMtx);
    calcWeightEnvelopeMtx();
    if(mCalcCallBack)mCalcCallBack(this,1);
    j3dSys._38=previous;
}
