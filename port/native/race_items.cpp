// ARM item families absent from the recovered source. Reuse the shared PAL
// state, collision and model interfaces. Flight tuning, fuses, and chain
// motion are provisional and need in-race comparison.
#include "Sato/ItemBomb.h"
#include "Sato/ItemBanana.h"
#include "Sato/stMath.h"
#include "Sato/Objects/GeoItemBox.h"
#include "Sato/ItemThunder.h"
#include "Sato/ItemWanWan.h"
#include "Sato/AnmController.h"
#include "Sato/ObjUtility.h"
#include "Sato/JPEffectMgr.h"
#include "Sato/J3DEffectMgr.h"
extern "C" int ddBombColor263(int);
extern "C" void ddBombChangeColor(J3DEffectObj*,unsigned);
extern "C" void ddWanwanLoad(J3DModelData*);
extern "C" bool ddWanwanAttach(ExModel*);
extern "C" void ddWanwanFrame(ExModel*,float);
extern "C" int ddWanwanAnchorJoint();
extern "C" bool ddWanwanChainNew(ItemWanWanObj*);
extern "C" bool ddWanwanChainAttachMesh(ItemWanWanObj*);
extern "C" void ddWanwanChainReset(ItemWanWanObj*);
extern "C" bool ddWanwanChainTick(ItemWanWanObj*,bool,JGeometry::TVec3f*);
extern "C" void ddWanwanChainUpdate(ItemWanWanObj*);
extern "C" void ddWanwanChainView(ItemWanWanObj*,u32);
extern "C" void ddWanwanChainDraw(ItemWanWanObj*,u32,Mtx,J3DUClipper*,Mtx);
#include "Sato/EffectScreen.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/GeographyObjMgr.h"
#include "Yamamoto/kartCamera.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/CenterLine.h"
#include "JSystem/JMath/JMath.h"
#include "Yamamoto/kartCtrl.h"
using JGeometry::TVec3f;
namespace {
struct Clips {
    J3DAnmTransform *bones[3];
    J3DMtxCalc *calc[3];
    unsigned count;
    void load(J3DModelData *model,const char *a,const char *b,const char *c=nullptr){
        *this={};
        const char *paths[]={a,b,c};
        for(auto name:paths){
            if(!model||!name)return;
            auto data=ObjUtility::getPtrMainArc(const_cast<char*>(name));
            if(!data)return;
            J3DAnmObjTrans::setupTransAnmData(bones+count,calc+count,model,data);
            if(!calc[count])return;
            ++count;
        }
    }
};
Clips banana,big,bomb,wan;
J3DAnmColor *bombColors[7]{};
J3DAnmColor *bombCurrent=nullptr;
J3DModelData *bombColorModel=nullptr;
struct ThunderRef { JPABaseEmitter *em=nullptr; unsigned token=0; };
struct ThunderMotion { ThunderRef em[8][4]{}; int target=-1; float fallAngle=0.f; };
extern "C" unsigned ddThunderEmitterToken(const JPABaseEmitter*);
extern "C" bool ddThunderEmitterLive(const JPABaseEmitter*,unsigned);
struct BombMotion {
    BombEffectObj *effect=nullptr;
    ObjColBase *normal=nullptr;
    unsigned fuseAge=0;
    unsigned fuseLimit=300;
    float gravity=-1.75f;
    bool blasted=false,hit=false;
    bool landed=false,armed=false,early=false,finalFlash=false;
    unsigned bounces=0, colorIndex=0;
    J3DFrameCtrl colorClock;
    ThunderRef fuseRef{}; // original per-object emitter at GM4P01 +0x308
    unsigned boneWhich=0,boneFrame=0;bool boneDone=false;
    void chooseColor(unsigned i){
        if(i>=7||!bombColors[i])return;
        colorIndex=i;auto *anm=bombColors[i];
        colorClock.mAttr=anm->getAttribute();colorClock.mEndFrame=anm->getFrameMax();
        colorClock.mFrame=0;colorClock.mRate=1;colorClock.mState=0;
    }
    void applyColor(J3DModelData *model){
        auto *anm=bombColors[colorIndex];
        if(!model||model!=bombColorModel||!anm)return;
        if(bombCurrent!=anm){
            auto &table=model->getMaterialTable();
            if(bombCurrent)table.removeMatColorAnimator(bombCurrent);
            table.entryMatColorAnimator(anm);bombCurrent=anm;
        }
        anm->setFrame(colorClock.getFrame());
    }
};
struct Motion {
    AnmController controller;
    unsigned count=0;
    ThunderMotion *thunder=nullptr;
    BombMotion *bombState=nullptr;
    bool bananaCue=true,bananaImpact=true,bananaTouched=false,bananaGround=false;
    float wanLastSample=0.f;
    float wanGravity=0.f;unsigned wanHitCooldown=0;
    CLPointController *wanCL=nullptr;
    unsigned wanPhase=4, wanWallHits=0, wanWallTimer=0;
    s16 wanSweep=0;
    bool wanSeparated=false,wanGrounded=false,wanReverse=false;
    TVec3f wanPrevVelocity,wanDelta,wanMotion,wanStartOffset;
    void init(ItemObj &o,Clips &c,JKRSolidHeap *heap,u32 views,u32 flags){
        if(!c.count){o.ItemObj::createModel(heap,views,flags);return;}
        o.mModel.createDifferedModel(heap,views,flags|0x1000200,true);
        count=c.count;
        controller.InitRegistration(count,&o.mModel);
        for(unsigned i=0;i<count;i++){
            controller.RegisterTrans(i,c.bones[i],c.calc[i]);
            if(&c==&big)controller.getFrameCtrl(i)->setAttribute(0);
            if(&c==&bomb)controller.getFrameCtrl(i)->setAttribute(2);
        }
        controller.ChangeTransAnm(0);
    }
    void update(ItemObj &o,unsigned index){
        if(count){
            if(index>=count)index=0;
            if(controller.getNowTransNo()!=index)controller.ChangeTransAnm(index);
            controller.FrameProc();
            controller.SetAnimation();
        }
        o.ItemObj::update();
    }
};
// Use the existing per-instance storage. Shared material resources must be
// sampled with this instance's two clocks immediately before updating the model.
extern "C" unsigned ddSceneEmitterTicket(const JPABaseEmitter*);
extern "C" bool ddSceneEmitterLive(const JPABaseEmitter*,unsigned);
extern "C" bool ddFakeBoxFiltered(int,JPABaseEmitter*);
struct BoxMotion : Motion {
    ThunderRef refs[4]{};
    int hitKart=-1;
};
struct FakeMotion {
    RotAnimationObj spin;
    Quaternion turn{0,0,0,1};
    J3DFrameCtrl tex;
    float rise=0.f,speed=0.f;
    unsigned char contacts=0,pattern=0;
    bool settled=false;
};
static_assert(sizeof(FakeMotion)<=sizeof(ItemFakeItemBox::_2b0));
static_assert(__builtin_offsetof(ItemFakeItemBox,_2b0)%alignof(FakeMotion)==0);
FakeMotion &box(ItemFakeItemBox &o){
    return *static_cast<FakeMotion*>(static_cast<void*>(o._2b0));
}
Quaternion *itemTurn(ItemBanana &o){
    if(o.mItemKind!=15)return nullptr;
    auto &f=box(static_cast<ItemFakeItemBox&>(o));
    JGeometry::TPos3f rot;
    f.spin.calcRotAnimation(rot);
    stMtx2Qt(&f.turn,rot);
    return &f.turn;
}
void boxClock(FakeMotion &f){
    auto *clip=ItemFakeItemBox::mAnmTex;
    f.tex.init(clip?clip->getFrameMax():0);
    if(clip)f.tex.setAttribute(clip->getAttribute());
}
template<class T> Motion &motion(T &o){return *static_cast<Motion*>(o.ddMotion);}
template<class T> void prepare(T &o){
    o.ddMotion=o.mItemKind==15 ? static_cast<Motion*>(new BoxMotion) : new Motion;
    o.mJuggle=new ItemJuggle(&o);
    o.mBuild=new ItemBuild(&o);
}
void resetItem(ItemObj &o,int reaction,float height,float rebound,float wall){
    o.resetObject();o.mKartReaction=reaction;o.mHeightOffset=height;
    o._28=rebound;o._2c=wall;o.mLerpRatio=.2f;o.mMaxVel=15.f;
    if(o.mBounds)o.mBounds->setScale(1.f);
}
void equip(ItemObj &o){
    o.mEquipFlags=0;o.mVel.zero();o._34={0,0,0,1};
    if(o.mMulti)o.mMulti->ParamInit(JGeometry::TVec3s(0,0,0));
    else o.mpHandAnmMtx=o.getHandAnmMtx();
}
void tick(ItemObj &o,float equipScale=1.f){
    if(!o.tstAnyObjectHitting()){
        if(o.mState==1||o.mState==5)o.doEquipScaleUp(equipScale);
        else if(o.mState==4||o.mState==6){o.doFallScaling();o.setScaleCol(o.mEquipScale);}
        else if(o.mState==7)o.doForceDisappearScaleDown();
        else if(o.mState==2||o.mState==3)o.calcScale(equipScale,1.f,1.05f);
    }
    o.ItemObj::doUniv();
}
void launch(ItemObj &o,bool backwards,float speed,float lift){
    TVec3f v,kart;
    o.setInitThrowDir(&v,lift,false);
    v.scale(speed);
    if(backwards){v.x=-v.x;v.z=-v.z;}
    ObjUtility::getKartVel(o.mOwnerNum,&kart);
    v.add(kart);
    o.mEquipFlags=~0u;
    o.initCommonMoveFall(v);
    o.setFrameNoColKart(30,false);
}
void finish(ItemObj &o){o.mEquipFlags=0;o._12c&=~3u;o.mState=10;o.initEnd();}
void vanish(ItemObj &o){
    o.mEquipFlags=0;o._12c&=~3u;o.mVel.zero();
}
void shrink(ItemObj &o){
    o.doForceDisappearScaleDown();o.mModel.setBaseScale(o.mDisScaleAnm);
    if(o.mWaitFrame>=12)finish(o);
}
JSUList<GeoObjSupervisor> thunderTargets;
}
ItemBanana::ItemBanana(u32 k):ItemObj(k){prepare(*this);reset();}
ItemBanana::~ItemBanana()=default;
void ItemBanana::reset(){
    // 8021A504..8021A5B4. resetObject leaves +68 zero. A banana sits
    // on the road at the origin of its model, not a sphere radius above it.
    resetItem(*this,0,mItemKind==3?0.f:20.f,0,.2f);
    if(mItemKind==3){
        mEquipScale=1.f;
        _12c|=0x8200u;
        // 8021A54C. Restore clip A at frame zero when reusing a pooled item.
        auto &m=motion(*this);
        m.bananaCue=m.bananaImpact=true;
        m.bananaTouched=m.bananaGround=false;
        if(m.count){
            m.controller.ResetAnm();
            m.controller.mTrans->setFlag();
        }
    }
}
const char *ItemBanana::getBmdFileName(){return "/Item/item_banana.bmd";}
u32 ItemBanana::getModelDataAppendLoadFlg(){return 0x1000200;}
void ItemBanana::loadAnmData(J3DModelData *m){
    banana.load(m,"/Item/item_banana_a.bck","/Item/item_banana_b.bck","/Item/item_banana_die.bck");
}
void ItemBanana::createModel(JKRSolidHeap *h,u32 v,u32 f){
    auto &m=motion(*this);
    m.init(*this,banana,h,v,f);
    // The initial reset can precede the creation of the controller.
    if(mItemKind==3 && m.count)m.controller.mTrans->setFlag();
}
void ItemBanana::createColModel(J3DModelData *data){
    if(mItemKind!=3 && mItemKind!=4){createBoundSphere(20.f,1.f);return;}
    // PAL 80215854 and 8021A524..8021A548. Keep model radius separate
    // from the cylinder radius. The release animation sets scale later.
    auto *col=new ObjColCylinder(data,mDisScaleAnm);
    col->setCylinderRadius(25.f); // 803D3DE4
    col->setCylinderHeight(20.f); // 803D3DE8
    col->setScale(1.f);
    mBounds=col;
    static_assert(sizeof _114==sizeof mBounds);
    __builtin_memcpy(_114,&mBounds,sizeof mBounds);
}
void ItemBanana::update(){
    auto &m=motion(*this);
    if(mItemKind==15){
        auto &f=box(static_cast<ItemFakeItemBox&>(*this));
        if(ItemFakeItemBox::mAnmTex)ItemFakeItemBox::mAnmTex->setFrame(f.tex.getFrame());
        if(ItemFakeItemBox::sTexPattern)ItemFakeItemBox::sTexPattern->setFrame(float(f.pattern));
        ItemObj::update();
        return;
    }
    if(mItemKind!=3 && mItemKind!=4){m.update(*this,mState==8?2:(mTransferFlags&2)?1:0);return;}
    // 8021A7D0. Bind the current sample. A second draw must not advance it.
    if(m.count)m.controller.SetAnimation();
    ItemObj::update();
}
void ItemBanana::doUniv(){
    if(mItemKind!=3){tick(*this);return;}
    auto &m=motion(*this);
    // 8021A82C. Only release the initial hold after leaving equip.
    if(m.count && mState!=1 && mState!=5)m.controller.mTrans->resetFlag();
    // PAL 8021A858..8021A8E8. Test the old scale before multiplying.
    // The last step can exceed 3.5. Use the same scale for model and bounds.
    if(!tstAnyObjectHitting() && mState<8){
        if(mState==1 || mState==5)doEquipScaleUp(1.f);
        else if(mState==7)doForceDisappearScaleDown();
        else {
            if(mEquipScale<3.5f)mEquipScale*=1.1f;
            setScaleCol(mEquipScale);
        }
    }
    ItemObj::doUniv();
    // 8021A928. The first landing latches bit 0x100. Bit 2 is transient.
    // A and B retain their own one-shot BCK attributes. Death owns clip 2.
    if(m.count){
        if(mState!=8){
            const unsigned clip=(mTransferFlags&0x100) ? 1 : 0;
            if(clip<m.count && m.controller.getNowTransNo()!=clip)
                m.controller.ChangeTransAnm(clip);
        }
        m.controller.FrameProc();
    }
    if(m.bananaCue && mState!=1 && mState!=8 && mState!=5 && mState!=2 &&
       !(mTransferFlags&0x100) && mSoundMgr)mSoundMgr->setSe(0x40004);
}
void ItemBanana::initEquip(){
    mpHandAnmMtx=getHandAnmMtx();
    mPos.zero();mVel.zero();_34={0,0,0,1};mEquipFlags=0;
}
void ItemBanana::doEquip(){mMulti->MoveEquip();}
// PAL 8021abcc. Normal use drops behind the kart. Compensate for
// lateral distance from the passenger hand to the kart center.
void ItemBanana::initRelease(){
    mEquipFlags=~0u;
    _12c|=3;
    if(mItemKind==15)_12c&=~1u;
    setFrameNoColKart(10,false);
    QuatRotY((2*getItemRnd()->get_ufloat_1()-1)*3.14f,&_44);
    ObjUtility::getKartZdir(mOwnerNum,&mVel);
    mVel.scale(-mMaxVel);
    TVec3f side;
    float len=0;
    getCompVecLength(side,len);
    if(len>0){side.scale(len*3.f/__builtin_sqrtf(360.f));mVel.add(side);}
    _240=mVel;
}
void ItemBanana::initSpRelease(){
    // 8021AE70..AF64. Start the owner exemption before incorporating kart
    // velocity and stick input. Forward launch and rear drop have distinct gravity.
    mMaxVel=50.f;
    mEquipFlags=~0u;
    _12c|=3;
    if(mItemKind==15)_12c&=~1u;
    setFrameNoColKart(10,false);
    setInitThrowDir(&_240,.5f,false);
    calcBananaFirstQuat(_240);
    mVel.scale(mMaxVel,_240);
    initThrowVel(60.f,26.f,-1.f);
}
void ItemBanana::doRelease(){
    // PAL 8021ADF4..8021AE48. Air drag precedes the vertical acceleration.
    // The common update already advances the no-contact timer once.
    mVel.scale(.97f); // 803D3DD4
    mVel.y-=3.f;      // 803D3DA4
    doMovePos();
    // Slot D0 returns null for both banana sizes. The false argument
    // dispatches to ItemBanana::moveNormal for ordinary ground.
    doMoveColGround(itemTurn(*this),false);
}
void ItemBanana::doSpRelease(){
    // 8021AF88. Only fake boxes have the 8021CAF4 rotation callback.
    if(PSVECMag(&mVel)>mMaxVel)mVel.scale(.998f);
    mVel.scale(.995f);
    mVel.y-=1.f;
    doMovePos();
    doMoveColGround(itemTurn(*this),false);
    if(mItemKind!=15 && !(mTransferFlags&0x100) && PSVECMag(&mVel)>0.f){
        TVec3f dir=mVel;
        stVecNormalize(dir);
        stVec2QtUpdate(_44,_240,dir);
    }
    _240=mVel;
    stVecNormalize(_240);
}
void ItemBanana::initDisappear(){
    if(mItemKind!=3 && mItemKind!=4){vanish(*this);return;}
    // PAL 8021B160. Disable kart and item tests, retain the geography bit.
    mEquipFlags=0;
    _12c&=~1u;
    auto &m=motion(*this);
    if(m.count>2)m.controller.ChangeTransAnm(2);
    // 8021B210. A kart contact has copied the velocity before entering here.
    u32 hits;__builtin_memcpy(&hits,_132+2,sizeof hits);
    if(!hits)mVel.zero();
}
void ItemBanana::doDisappear(){
    if(mItemKind!=3 && mItemKind!=4){shrink(*this);return;}
    // PAL 8021B240. The previous update set the clip completion flag.
    // Only if registration failed, use the PAL BCK length as a fallback.
    auto &m=motion(*this);
    if(m.count>2 ? m.controller.getFrameCtrl(2)->checkState(1) : mWaitFrame>=35)
        mState=10;
    // The terminal step still moves. The normal item manager recycles it.
    doMovePos();
    setModelMatrixAndScale(_34);
}
void ItemBanana::doFall(){
    // 8021B2C4. Ground contact runs before re-enabling item collisions.
    doSpRelease();
    if(!(_12c&1) && mItemKind!=15)checkStartColItemFrame(30);
}
void ItemBanana::moveNormal(CrsGround &ground){
    // 8021B320. Contact is strict. Only a new impact can request the landing cue.
    auto &m=motion(*this);
    const float floor=ground.getHeight()+mHeightOffset*mDisScaleAnm.y;
    if(mPos.y<floor){
        mTransferFlags|=0x102;
        if(!m.bananaGround && m.bananaImpact && (!m.bananaTouched || mVel.y< -35.f) && mSoundMgr)
            mSoundMgr->setSe(0x40065);
        m.bananaTouched=true;
        mPos.y=floor;
        TVec3f normal,up,surface;
        ground.getNormal(&normal);
        getModelUpDir(&up);
        if(up.x!=normal.x || up.y!=normal.y || up.z!=normal.z)
            stVec2QtUpdate(_34,_44,up,normal);
        ground.getVelocity(&surface);
        mVel.set(surface.x,0.f,surface.z);
    }
    m.bananaGround=(mTransferFlags&2)!=0;
}
// GM4P01 8021B47C, SDA value 0x3f19999a. Ground wall and item
// rebound are separate coefficients in retail.
float ItemBanana::getItemBoundRatio()const{return .6f;}
// GM4P01 8021B4CC -> 8022592C -> KartCtrl::GetBodyVel.
const bool ItemBanana::checkKartColDisappear(int kart){
    GetKartCtrl()->GetBodyVel(kart,&mVel);
    return true;
}
void ItemBanana::initOccur(const TVec3f &p,const TVec3f &v){
    ItemObj::initOccur(p,v);
    motion(*this).bananaCue=motion(*this).bananaImpact=false; // 8021B4FC, split children are silent
}
ItemBananaBig::ItemBananaBig(u32 k):ItemBanana(k){reset();}
void ItemBananaBig::reset(){
    // 8021B710. Re-establish the initial state even for a recycled instance.
    resetItem(*this,2,0,0,.2f);
    _12c|=0x8200u;
    mEquipScale=1.f;
    auto &m=motion(*this);
    m.bananaCue=m.bananaImpact=true;
    m.bananaTouched=m.bananaGround=false;
    if(m.count){
        m.controller.ResetAnm();
        m.controller.mTrans->setFlag();
    }
}
const char *ItemBananaBig::getBmdFileName(){return "/Item/item_banana_sp.bmd";}
void ItemBananaBig::loadAnmData(J3DModelData *m){
    big.load(m,"/Item/item_banana_sp_a.bck","/Item/item_banana_sp_b.bck","/Item/item_banana_sp_die.bck");
}
void ItemBananaBig::createModel(JKRSolidHeap *h,u32 v,u32 f){
    auto &m=motion(*this);
    m.init(*this,big,h,v,f);
    if(m.count)m.controller.mTrans->setFlag();
}
void ItemBananaBig::doUniv(){
    // 8021BA28. Keep the pose frozen through forced removal of a held item.
    auto &m=motion(*this);
    if(m.count && mState!=1 && mState!=5 && mState!=7)m.controller.mTrans->resetFlag();
    if(!tstAnyObjectHitting() && mState<8){
        if(mState==1 || mState==5)doEquipScaleUp(2.f);
        else if(mState==7)doForceDisappearScaleDown();
        else{
            if(mEquipScale<10.f)mEquipScale*=1.1f;
            setScaleCol(mEquipScale);
        }
    }
    ItemObj::doUniv();
    if(m.count){
        if(mState!=8){
            const unsigned clip=(mTransferFlags&0x100) ? 1 : 0;
            if(clip<m.count && m.controller.getNowTransNo()!=clip)
                m.controller.ChangeTransAnm(clip);
        }
        m.controller.FrameProc();
    }
    if(m.bananaCue && mState!=1 && mState!=8 && mState!=5 && mState!=2 &&
       !(mTransferFlags&0x100) && mSoundMgr)mSoundMgr->setSe(0x40004);
}
void ItemBananaBig::initEquip(){
    mpHandAnmMtx=getHandAnmMtx();
    mPos.zero();mVel.zero();_34={0,0,0,1};
    mEquipFlags=0;mEquipScale=2.f;
}
void ItemBananaBig::callHitItemSound(ItemObj *o){
    if(o && (o->getKind()==0 || o->getKind()==2) && mSoundMgr)mSoundMgr->setSe(0x40073);
}
ItemObj::ItemColFlag ItemBananaBig::calcColReaction(ItemObj *o){
    switch(o->getKind()){ // 8021BDB0, table 80360028
        case 1:case 7:case 8:case 11:return cColFlag_4;
        case 4:return cColFlag_0;
        default:return cColFlag_5;
    }
}
void ItemBananaBig::initDisappear(){
    ItemBanana::initDisappear();
    // 8021BEF0..8021C048. One random draw per split. Keep PAL's float step
    // even on pool exhaustion, and copy ownership after initOccur resets it.
    float angle=0x1.921fb6p+2f*getItemRnd()->get_ufloat_1();
    for(int i=0;i<3;++i){
        TVec3f vel(__builtin_sinf(angle),2.f,__builtin_cosf(angle));
        angle+=0x1.0bd084p+1f;
        stVecNormalize(vel);
        vel.scale(30.f);
        // PAL 8021BFFC..C01C: each split peels away at parent position + that child's launch vector.
        TVec3f pos=mPos;pos.add(vel);
        auto *child=GetItemObjMgr()->occurItem(3,pos,vel);
        if(child){
            child->setOwnerNum(mOwnerNum);
            child->setDriverNum(mDriverNum);
        }
    }
}

J3DAnmTextureSRTKey *ItemFakeItemBox::mAnmTex;
J3DAnmTexPattern *ItemFakeItemBox::sTexPattern;
ItemFakeItemBox::ItemFakeItemBox(u32 k):ItemBanana(k){
    // 8021C098. The pool constructor initializes the spin object. Only a
    // manager reset for actual use may advance the shared random stream.
    new (static_cast<void*>(_2b0)) FakeMotion;
    createBoundSphere(130.f,1);
}
static BoxMotion &burst(ItemFakeItemBox &o){return static_cast<BoxMotion&>(motion(o));}
void ItemFakeItemBox::reset(){
    auto &b=burst(*this);
    b.hitKart=-1;
    for(auto &r:b.refs)r={};
    resetItem(*this,4,100,0,.2f);
    mEquipScale=1.f;_12c=(_12c|0x8000u)&~0x200u;
    motion(*this).bananaCue=true;
    auto &f=box(*this);
    f.pattern=f.contacts=0;f.rise=f.speed=0.f;f.settled=false;f.turn={0,0,0,1};
    boxClock(f);
    auto *rng=getItemRnd();
    if(rng)f.spin.resetRotAnimation(rng);
    const auto &m=mModel.getBaseTRMtx();
    TVec3f x(m[0][0],m[1][0],m[2][0]),y,z;
    getModelUpDir(&y);getModelFrDir(&z);
    f.spin.setModelXYZDir(x,y,z);
    if(mBounds && mBounds->getKind()==ObjColBase::SPHERE)mBounds->setRadius(130.f);
}
const char *ItemFakeItemBox::getBmdFileName(){return "/Item/niseItembox.bmd";}
void ItemFakeItemBox::loadAnmData(J3DModelData *m){
    if(!m)return;
    J3DAnmObjMaterial::setupTexPatternAnmData(&sTexPattern,m,ObjUtility::getPtrMainArc("/Item/niseItembox.btp"));
    J3DAnmObjMaterial::setupTexSRTAnmData(&mAnmTex,m,ObjUtility::getPtrMainArc("/Item/niseItembox.btk"));
}
void ItemFakeItemBox::createModel(JKRSolidHeap *h,u32 v,u32 f){
    mModel.createDifferedModel(h,v,f|0x1000200,true);
    boxClock(box(*this));
}
void ItemFakeItemBox::doUniv(){
    // 8021C4BC. Pattern is latched, while the texture transform loops.
    auto &f=box(*this);
    if(mState==2 || mState==3 || mState==4 || mState==6)f.pattern=1;
    if(!tstAnyObjectHitting() && mState<8){
        if(mState==1 || mState==5)doEquipScaleUp(.35f);
        else if(mState==7)doForceDisappearScaleDown();
        else{
            if(mEquipScale<1.f){
                mEquipScale*=1.1f;
                if(mEquipScale>1.f)mEquipScale=1.f;
            }
            setScaleCol(mEquipScale);
        }
    }
    if(mAnmTex)f.tex.update();
    ItemObj::doUniv();
    if(motion(*this).bananaCue && mState!=1 && mState!=8 && mState!=5 && mState!=2 &&
       !(mTransferFlags&0x100) && mSoundMgr)mSoundMgr->setSe(0x40004);
}
void ItemFakeItemBox::initEquip(){
    ItemBanana::initEquip();
    mEquipScale=.35f;
}
void ItemFakeItemBox::callHitItemSound(ItemObj*){} // 8021C778
void ItemFakeItemBox::moveNormal(CrsGround &g){
    // 8021C77C. First hit reflects the attenuated normal component. On
    // subsequent hits follow the surface and rise to the final rest height.
    auto &f=box(*this);
    const float floor=float(double(mDisScaleAnm.y)*mHeightOffset+g.getHeight());
    if(mPos.y<floor){
        mTransferFlags|=0x102;
        mPos.y=floor;
        if(!f.contacts){
            mVel.scale(.6f);
            float dot=float(double(mNormal.x)*mVel.x+double(mNormal.y*mVel.y));
            dot+=mNormal.z*mVel.z;
            TVec3f normal;normal.scale(dot,mNormal);
            mVel.x=(mVel.x-normal.x)-normal.x;
            mVel.z=(mVel.z-normal.z)-normal.z;
            mVel.y=-normal.y;
            if(mVel.y>40.f)mVel.y=40.f;
            f.contacts=1;f.speed=6.f;
        }else{
            TVec3f surface;g.getVelocity(&surface);
            mVel.set(surface.x,0.f,surface.z);
            f.contacts=2;
        }
    }
    if(!f.settled && f.contacts==2){
        f.speed*=.9f;
        if(f.speed<.1f)f.speed=.1f;
        f.rise+=f.speed;
        if(f.rise>35.f){f.rise=35.f;f.speed=0.f;f.settled=true;}
        mHeightOffset=100.f+f.rise;
    }
}
// 8021C984: retail fake boxes return 6, which ItemObjMgr treats as no item-item contact.
ItemObj::ItemColFlag ItemFakeItemBox::calcColReaction(ItemObj *){return cColFlag_6;}
// PAL 8021C98C. Hide the mesh, retaining velocity and test flags.
void ItemFakeItemBox::initDisappear(){
    _12c|=0x80u;mEquipFlags=0;
}
// PAL 8021CB80. Three world effects, plus a size-specific hit when attached.
void ItemFakeItemBox::createEfct(const TVec3f &p){
    auto mgr=GetJPAMgr();if(!mgr)return;
    auto &b=burst(*this);
    const int k=b.hitKart;
    auto race=RCMGetManager();
    const bool attached=race && k>=0 && k<race->getKartNumber();
    const char* names[]={"mk_niseItemget_a","mk_niseItemget_b","mk_niseItemget_c",
        "mk_niseItemget_d_s","mk_niseItemget_d_m","mk_niseItemget_d_l"};
    int w=attached?race->getKartInfo(k)->getWeight():0;
    if(w!=1&&w!=2)w=0;
    for(int i=0;i<(attached?4:3);++i){
        auto &r=b.refs[i];
        if(r.em&&ddSceneEmitterLive(r.em,r.token))continue;
        auto e=mgr->createEmt(names[i==3?3+w:i],p);
        if(!e){r={};continue;}
        if(attached&&ddFakeBoxFiltered(k,e)){mgr->deleteEmt(e);r={};continue;}
        r={e,ddSceneEmitterTicket(e)};
    }
}
const bool ItemFakeItemBox::checkKartColDisappear(int k){
    auto race=RCMGetManager();
    if(!race||k<0||k>=race->getKartNumber())return false;
    burst(*this).hitKart=k;
    TVec3f p;ObjUtility::getKartPos(k,&p);createEfct(p);
    return true;
}
// PAL 8021C9A4. An unattached burst ends immediately. An attached burst
// follows its kart until the last emitter finishes, with JPA reuse protection.
void ItemFakeItemBox::doDisappear(){
    auto &b=burst(*this);
    if(b.hitKart<0)createEfct(mPos);
    else{
        auto race=RCMGetManager();auto mgr=GetJPAMgr();
        if(mgr&&race&&b.hitKart<race->getKartNumber()){
            bool remaining=false;
            TVec3f p;ObjUtility::getKartPos(b.hitKart,&p);
            for(auto &r:b.refs){
                if(!r.em)continue;
                if(!ddSceneEmitterLive(r.em,r.token)){r={};continue;}
                r.em->setGlobalTranslation(p);
                if(r.em->isEnableDeleteEmitter()){mgr->deleteEmt(r.em);r={};}
                else remaining=true;
            }
            if(remaining)return;
        }
    }
    mState=10;initEnd();
}
// GM4P01 8021CCF8 (SDA 4.5f).
float ItemFakeItemBox::getForceEfctOffsetScale()const{return 4.5f;}
void ItemFakeItemBox::initFall(){ItemObj::initFall();_12c&=~3u;}

BombEffectObj::BombEffectObj():mBlastBound(new ObjColSphere(0,1)),mSphere2(new ObjColSphere(0,1)),_10(0,0,0),mObjSndMgr(new GameAudio::ObjectSoundMgr(&_10,nullptr)){reset();}
BombEffectObj::~BombEffectObj(){delete mObjSndMgr;delete mBlastBound;delete mSphere2;}
// GM4P01 802261B8 resets age/radii/scales, not the sound origin.
void BombEffectObj::reset(){_4=0;mBlastBound->setRadius(0);mSphere2->setRadius(0);mBlastBound->setScale(1);mSphere2->setScale(1);}
// GM4P01 802264C0: the two original resource-pointer tables at
// 80360A58 (race/bomb battle) and 80360A70 (bomb battle 1P/2P).
void BombEffectObj::setJPAEfct(const TVec3f &p,const TVec3f &scale,u8 type){
    static const char *const raceNames[2][3]={
        {"mk_bomb_a","mk_bomb_b","mk_bomb_c"},{"mk_aogameBomb_a","mk_aogameBomb_b","mk_aogameBomb_c"}};
    static const char *const battleNames[4][3]={
        {"mk_bomb_1P_a","mk_bomb_1P_b","mk_bomb_1P_c"},{"mk_bomb_2P_a","mk_bomb_2P_b","mk_bomb_2P_c"},
        {"mk_bomb_3P_a","mk_bomb_3P_b","mk_bomb_3P_c"},{"mk_bomb_4P_a","mk_bomb_4P_b","mk_bomb_4P_c"}};
    auto effect=GetJPAMgr();auto geo=GetGeoObjMgr();
    const bool battle=geo&&geo->isBombBattle();
    if(!effect||type>=(battle?4:2))return;
    const char *const *names=battle?battleNames[type]:raceNames[type];
    for(int i=0;i<3;++i)
        if(auto e=effect->createEmt(names[i],p))e->setGlobalScale(scale);
}
// GM4P01 8022623C: preserve gameplay-independent origin, scale and
// per-camera quake attenuation. The J3D model trigger is separate.
void BombEffectObj::init(const JGeometry::TMtx34f &m,u8 type,float scale){
    reset();_10.set(m.mMtx[0][3],m.mMtx[1][3],m.mMtx[2][3]);
    mBlastBound->setScale(scale);mSphere2->setScale(scale);
    setJPAEfct(_10,TVec3f(.8f*scale,.8f*scale,.8f*scale),type);
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();
    if(race&&ctrl)for(int k=0;k<race->getKartNumber();++k){
        if(!ctrl->CheckCamera(k))continue;
        TVec3f pos;ObjUtility::getKartPos(k,&pos);
        if(__builtin_fabsf(pos.y-_10.y)>=3000.f)continue;
        TVec3f delta;delta.sub(pos,_10);
        float a=1.f-delta.length()/10000.f;
        if(a>0.f){int view=ctrl->GetCameraNum(k);if(view>=0&&view<race->getCameraNumber())ctrl->getKartCam(view)->MakeShaker(a);}
    }
    if(GetEfctScreenMgr())GetEfctScreenMgr()->flashBombExplosion(type,_10);
    if(mObjSndMgr)mObjSndMgr->setSe(0x40020);
    if(auto mgr=GetJ3DEfctMgr()){
        Mtx pose;PSMTXScale(pose,.8f*scale,.8f*scale,.8f*scale);
        pose[0][3]=_10.x;pose[1][3]=_10.y;pose[2][3]=_10.z;
        if(auto obj=mgr->setEffect(0,pose,-1))ddBombChangeColor(obj,type);
    }
}
// GM4P01 802265F0/80226620. PPC uses f32 divide and fused multiply-add.
bool BombEffectObj::calc(float start,float delta,u8 growth,u8 hold){
    float t=float(static_cast<int>(_4))/float(growth);
    if(t>1.f)t=1.f;
    float radius=static_cast<float>(double(delta)*double(t)+double(start));
    mBlastBound->setRadius(radius);mSphere2->setRadius(5.f*radius);
    bool finished=static_cast<int>(++_4)>=int(growth)+int(hold);
    if(mObjSndMgr)mObjSndMgr->frameWork();
    return finished;
}
bool BombEffectObj::execute(){return calc(200.f,650.f,3,50);}
ItemBomb::ItemBomb(u32 k):ItemObj(k){
    prepare(*this);createBoundSphere(30,1);
    auto &b=motion(*this).bombState;b=new BombMotion;
    b->normal=mBounds;b->effect=new BombEffectObj;reset();
}
void ItemBomb::reset(){
    auto &b=*motion(*this).bombState;mBounds=b.normal;
    resetObject();mKartReaction=8;mEquipScale=1.f;_28=0;_2c=.5f;mLerpRatio=.2f;_6c=40;_12c|=0x200;
    if(mBounds){mBounds->setRadius(30);mBounds->setScale(1);}
    __builtin_memcpy(_114,&mBounds,sizeof mBounds);
    b.boneWhich=b.boneFrame=0;b.boneDone=false;
    b.fuseRef={};b.fuseAge=0;b.fuseLimit=300;b.blasted=b.hit=false;
    b.landed=b.armed=b.early=b.finalFlash=false;b.bounces=0;b.chooseColor(0);
    auto geo=GetGeoObjMgr();b.gravity=geo&&geo->isBombBattle()?-4.f:-1.75f;
    if(b.effect)b.effect->reset();
}
// GM4P01 80225078, 80223EBC, 80223A90. Distinguish forced deletion from
// stopping emission at the moment the blast has taken ownership of the scene.
static int ddBombFuseJoint99=-1;
static __attribute__((noinline)) void ddCreateBombFuse99(ItemBomb &item,const TVec3f &p){
    auto race=RCMGetManager();auto geo=GetGeoObjMgr();auto jp=GetJPAMgr();
    if(!race||race->getConsoleNumber()!=1||!geo||geo->isBombBattle()||!jp)return;
    auto &ref=motion(item).bombState->fuseRef;
    if(ref.em&&ddSceneEmitterLive(ref.em,ref.token))return;
    // Original initEquip creates at zero (the hand matrix is sampled later).
    // Other two entry points use the actual object position.
    auto e=jp->createEmt("bombchiri01",p);
    ref={e,e?ddSceneEmitterTicket(e):0};
}
void ItemBomb::createEffect(){ddCreateBombFuse99(*this,mPos);}
void ItemBomb::setSparkTranslation(){
    auto &ref=motion(*this).bombState->fuseRef;
    if(!ref.em)return;
    if(!ddSceneEmitterLive(ref.em,ref.token)){ref={};return;}
    if(!mModel.mModel||!mModel.mModelData||!mModel.getModelData()||ddBombFuseJoint99<0||
        ddBombFuseJoint99>=mModel.getModelData()->getJointNum())return;
    auto model=mModel.getModel();
    if(!model||!model->mMtxBuffer||!model->mMtxBuffer->mWorldMatrices)return;
    auto j=model->getAnmMtx(ddBombFuseJoint99);
    TVec3f p(j[0][3],j[1][3],j[2][3]);
    if(mState==1&&GetKartCtrl()&&mOwnerNum>=0&&mOwnerNum<8){
        TVec3f v;ObjUtility::getKartVel(mOwnerNum,&v);p.add(v);
    }
    ref.em->setGlobalTranslation(p);
}
const char *ItemBomb::getBmdFileName(){return "/Item/item_bomb_L.bmd";}
void ItemBomb::loadAnmData(J3DModelData *m){
    bomb.load(m,"/Item/item_bomb_L_wait_a.bck","/Item/item_bomb_L_down.bck","/Item/item_bomb_L_wait_b.bck");
    static const char *const names[]={"/Item/item_bomb_flash.bpk","/Item/item_bomb_wait.bpk","/Item/item_bomb_flash_fast.bpk",
        "/Item/item_bomb_p1.bpk","/Item/item_bomb_p2.bpk","/Item/item_bomb_p3.bpk","/Item/item_bomb_p4.bpk"};
    bombCurrent=nullptr;bombColorModel=m;
    ddBombFuseJoint99=m&&m->getJointName()?m->getJointName()->getIndex("ef_fire"):-1;
    const bool blast=GetGeoObjMgr()&&GetGeoObjMgr()->isBombBattle();
    for(unsigned i=0;i<7;++i){
        bombColors[i]=nullptr;
        if(i>=3&&!blast)continue;
        if(auto data=ObjUtility::getPtrMainArc(const_cast<char*>(names[i]))){
            J3DAnmObjMaterial::setupColorAnmData(&bombColors[i],m,data);
            if(bombColors[i])bombCurrent=bombColors[i];
        }
    }
}
void ItemBomb::createModel(JKRSolidHeap *h,u32 v,u32 f){
    auto &o=motion(*this);o.init(*this,bomb,h,v,f);o.bombState->chooseColor(0);
}
static inline bool ddBombClock100(const BombMotion &b){
    auto race=RCMGetManager();auto geo=GetGeoObjMgr();
    return race&&race->getConsoleNumber()==1&&geo&&!geo->isBombBattle()&&
        bomb.count==3&&b.boneWhich<3&&bomb.bones[b.boneWhich]&&bomb.calc[b.boneWhich]&&bomb.bones[b.boneWhich]->getFrameMax()>0;
}
void ItemBomb::update(){
    auto &o=motion(*this);auto &b=*o.bombState;
    b.applyColor(mModel.getModelData());
    if(ddBombClock100(b)){
        // 80223998..802239f0: publish this instance's already sampled clock.
        auto md=mModel.getModelData();
        if(md&&md->getJointNum()&&md->getJointNodePointer(0)){
            md->getJointNodePointer(0)->setMtxCalc(bomb.calc[b.boneWhich]);
            bomb.bones[b.boneWhich]->setFrame((float)b.boneFrame);
        }
        ItemObj::update();
    }else o.update(*this,b.landed?2:b.bounces?1:0);
}
void ItemBomb::deleteEffect(){
    auto &ref=motion(*this).bombState->fuseRef;
    if(auto jp=GetJPAMgr())if(ref.em&&ddSceneEmitterLive(ref.em,ref.token))jp->deleteEmt(ref.em);
    ref={};ItemObj::deleteEffect();
}
bool ItemBomb::IsHitKart(int kart,const TVec3f &p,float r){
    // J264: do not let the fuse's temporary no-contact mask expiring, or
    // initDisappear resetting mEquipFlags, turn into a self-hit in Blast.
    if(mState==1||!mBounds)return false;
    if(kart==mOwnerNum&&kart>=0&&GetGeoObjMgr()&&GetGeoObjMgr()->isBombBattle())return false;
    return mBounds->IsHitSphere(mColPos,p,r);
}
void ItemBomb::doUniv(){
    auto &b=*motion(*this).bombState;
    auto geo=GetGeoObjMgr();bool battle=geo&&geo->isBombBattle();
    // 80223b5c..80223bb0: exactly once per item simulation tick (even without a draw).
    if(ddBombClock100(b)&&!b.boneDone&&++b.boneFrame>=unsigned(bomb.bones[b.boneWhich]->getFrameMax())){
        b.boneFrame=0;if(b.boneWhich==1)b.boneDone=true;
    }
    // 80223BC0..80223CA4: flash at <90 remaining, or the near-kart
    // one-shot BPK. Its actual resource clock, not a guessed duration,
    // determines the early explosion.
    if(!b.blasted){
        if(!b.armed&&int(b.fuseLimit)-int(b.fuseAge)<90){
            if(mState==2&&!b.finalFlash)b.chooseColor(0);
            if(bombColors[b.colorIndex])b.colorClock.update();
            b.finalFlash=true;
        }else if(mState==2&&!battle){
            if(b.landed&&bombColors[b.colorIndex])b.colorClock.update();
            if(b.armed&&b.colorClock.checkState(1))b.early=true;
        }
    }
    // GM4P01 80223DEC: normal race bomb uses an item-specific threshold; never clamp
    // the final multiplication, and publish both visual and collision scale on that tick.
    auto raceScale=RCMGetManager();
    if(!battle&&raceScale&&raceScale->getConsoleNumber()==1){
        if(!tstAnyObjectHitting()&&int(mState)<8){
            if(mState==1||mState==5)doEquipScaleUp(1.f);
            else if(mState==7)doForceDisappearScaleDown();
            else{
                if(mEquipScale<3.f)mEquipScale*=1.1f;
                setScaleCol(mEquipScale);
            }
        }
        ItemObj::doUniv();
    }else tick(*this);
    if(b.blasted){setSparkTranslation();return;}
    if((mState==2&&!b.armed&&!battle)||mState==3||mState==4||mState==6)++b.fuseAge;
    u32 contact;__builtin_memcpy(&contact,_132+2,sizeof contact);
    const bool early=mState==2&&(battle?b.landed:b.early);
    if(b.fuseAge>=b.fuseLimit||early||(mTransferFlags&9)||contact){
        setStateDisappear(true);
        if(mState==8){mBounds=b.effect->mBlastBound;
            __builtin_memcpy(_114,&b.effect->mSphere2,sizeof mBounds);b.blasted=true;}
    }
    setSparkTranslation();
}
// 80223F78: retail returns disappear classification unconditionally.
ItemObj::ItemColFlag ItemBomb::calcColReaction(ItemObj *){return cColFlag_4;}
void ItemBomb::initEquip(){
    equip(*this);
    // GM4P01 80224008 maps P1..P4 to red, blue, green and yellow.
    // Use the same per-battle permutation for both drivers and the blast.
    if(GetGeoObjMgr()&&GetGeoObjMgr()->isBombBattle()&&unsigned(mOwnerNum)<4){
        motion(*this).bombState->chooseColor(3u+(unsigned(ddBombColor263(mOwnerNum))&3u));
        PSMTXIdentity(_210);
    }
    ddCreateBombFuse99(*this,TVec3f(0,0,0));
}
void ItemBomb::doEquip(){mMulti->MoveEquip();}
// 80224118 forward launch and 802245F4 backward launch. Native
// adapters keep the original velocity/ground APIs; animation gates are separate.
void ItemBomb::initRelease(){
    auto &b=*motion(*this).bombState;
    mMaxVel=120;mEquipFlags=~0u;_12c|=3;setFrameNoColKart(5,false);initMoveColGround();
    TVec3f dir;setInitThrowDir(&dir,.45f,false);calcBananaFirstQuat(dir);
    mVel=dir;mVel.scale(120.f);initThrowVel(60.f,15.f,b.gravity);
}
void ItemBomb::initSpRelease(){
    auto &b=*motion(*this).bombState;
    mMaxVel=20;mEquipFlags=~0u;_12c|=3;setFrameNoColKart(20,false);initMoveColGround();
    b.gravity=-3.f;ObjUtility::getKartZdir(mOwnerNum,&mVel);mVel.scale(-20.f);
    TVec3f side;float len=0;getCompVecLength(side,len);
    if(len>0){side.scale(len*3.f/__builtin_sqrtf(360.f));mVel.add(side);}
    auto dir=mVel;if(dir.length()>0)dir.normalize();calcBananaFirstQuat(dir);
    // bombFuse140. GM4P01 80224774..802247ac, SDA -0x72b8.
    b.fuseLimit=90;
    b.colorClock.reset();
}
void ItemBomb::doRelease(){
    auto &b=*motion(*this).bombState;
    if(mVel.length()>mMaxVel)mVel.scale(.998f);
    // bombPose140. GM4P01 80224318: take direction before drag and gravity.
    TVec3f before=mVel;stVecNormalize(before);
    mVel.scale(.999f);mVel.y+=b.gravity;doMovePos();doMoveColGround(nullptr,false);
    // 80224374..802243c0: the first bounce is not a landing. Start down
    // at frame zero on actual landing, then wait_B only after down ends.
    if(b.landed&&ddBombClock100(b)&&(!b.boneWhich||b.boneDone)){
        b.boneWhich=b.boneWhich?2:1;b.boneFrame=0;b.boneDone=false;
    }
    // 802243c4..802244e4: after publishing this step's matrix, steer
    // the next interpolation toward flight or the settled floor normal.
    if(!b.landed){
        if(PSVECMag(&mVel)>0.f){
            TVec3f after=mVel;after.normalize();
            stVec2QtUpdate(_44,before,after);
        }
    }else{
        TVec3f up;getModelUpDir(&up);
        if(up.x!=mNormal.x||up.y!=mNormal.y||up.z!=mNormal.z)
            stVec2QtUpdate(_34,_44,up,mNormal);
    }
    // 80224504: first grounded impact enables proximity detection. Scan
    // kart order, ignoring owner; original uses <= 1400 world units.
    auto geo=GetGeoObjMgr();auto race=RCMGetManager();
    if(b.bounces&&!(geo&&geo->isBombBattle())&&!b.armed&&!b.finalFlash&&race&&bombColors[2]){
        for(int k=0;k<race->getKartNumber();++k){
            if(k==mOwnerNum)continue;
            TVec3f pos,delta;ObjUtility::getKartPos(k,&pos);delta.sub(pos,mPos);
            if(delta.length()<=1400.f){b.armed=true;b.chooseColor(2);break;}
        }
    }
    if(mState==2&&(mTransferFlags&0x100)==0&&mSoundMgr)mSoundMgr->setSe(0x40004);
}
void ItemBomb::doSpRelease(){doRelease();}
u8 ItemBomb::getMaxBombReactFrame(){return 20;}
void ItemBomb::initDisappear(){
    auto &b=*motion(*this).bombState;
    mEquipFlags=~0u;_12c|=0x2000;mEquipScale=0;
    TVec3f fr;getModelFrDir(&fr);TVec3f up(0,1,0);if(mTransferFlags&2)up=mNormal;
    JGeometry::TMtx34f pose;ObjUtility::setRMtx(pose.mMtx,up,fr);
    pose.mMtx[0][3]=mColPos.x;pose.mMtx[1][3]=mColPos.y;pose.mMtx[2][3]=mColPos.z;
    const bool blast=GetGeoObjMgr()&&GetGeoObjMgr()->isBombBattle()&&unsigned(mOwnerNum)<4;
    const u8 colour=blast?(unsigned(ddBombColor263(mOwnerNum))&3u):0;
    // Shared selector for the three JPAs, BRK and the screen flash.
    b.effect->init(pose,colour,1.3f);
    auto &ref=b.fuseRef;
    if(ref.em&&ddSceneEmitterLive(ref.em,ref.token))ref.em->becomeInvalidEmitter();
    ref={};
}
void ItemBomb::doDisappear(){
    auto &b=*motion(*this).bombState;mEquipScale=0;mDisScaleAnm.zero();
    if(mWaitFrame>=getMaxBombReactFrame())mKartReaction=2;
    if(b.effect->execute())mState=10;
    setModelMatrixAndScale(_34);
}
void ItemBomb::initFall(){ItemObj::initFall();createEffect();}
void ItemBomb::initDivested(){initmoveDivested();}
void ItemBomb::doFall(){doRelease();}
void ItemBomb::initOccur(const TVec3f &p,const TVec3f &v){ItemObj::initOccur(p,v);createEffect();}
void ItemBomb::initForceDisappear(){deleteEffect();ItemObj::initForceDisappear();}
void ItemBomb::moveNormal(CrsGround &g){
    auto &b=*motion(*this).bombState;g.getNormal(&mNormal);
    const float floor=g.getHeight();
    if(mPos.y>=floor)return;
    mTransferFlags|=0x102;
    auto geo=GetGeoObjMgr();bool battle=geo&&geo->isBombBattle();
    if(mState==2&&battle){b.landed=true;mVel.y=0;}
    else if(mState==2&&b.bounces<1){
        ++b.bounces;mVel.scale(.5f);
        TVec3f normal=mNormal;float dot=static_cast<float>(double(mVel.x)*mNormal.x+double(mVel.y*mNormal.y));dot+=mVel.z*mNormal.z;
        normal.scale(dot);mVel.sub(normal);
        normal.scale(-1.f);mVel.add(normal);mVel.y=10.f+normal.y;
        if(mVel.y>50.f)mVel.y=50.f;
    }else{
        TVec3f surface;g.getVelocity(&surface);mVel.set(surface.x,0.f,surface.z);
        if(!b.landed&&!b.armed&&mState==2)b.chooseColor(1);
        b.landed=true;
    }
    mPos.y=floor;
}
void ItemBomb::moveCannon(CrsGround &){setStateForceDisappear();}
const bool ItemBomb::checkKartColDisappear(int k){if(mDirectHitKartNo==-1)mDirectHitKartNo=k;motion(*this).bombState->hit=true;return false;}
void ItemBomb::setCurrentViewNo(u32 view){ItemObj::setCurrentViewNo(view);}
ItemBombSuc::ItemBombSuc(u32 k):ItemObjSuc(k){reset();}
void ItemBombSuc::reset(){ItemObjSuc::reset();mKartReaction=8;_1fc=3;mSucKind=8;}

ItemThunder::ItemThunder(u32 k):ItemObj(k){prepare(*this);motion(*this).thunder=new ThunderMotion;reset();}
ItemThunder::~ItemThunder(){deleteEffectThunder();delete motion(*this).thunder;motion(*this).thunder=nullptr;}
// J227. These supervisors are allocated in the race heap but are not
// JKRDisposers. An arena release need not call their destructors. Detach
// their live thunder links before dropping the static owner pointers.
// RaceApp teardown only. In-place retries keep the same supervisor lists.
void ddResetSnow227();
void ddResetBalloon227();
void ddResetFlora227();
void ddResetRock227();
void ddResetPokey227();
extern "C" void ddClearCourseThunderTargets(){
    while(auto n=thunderTargets.getFirst())thunderTargets.remove(n);
    ddResetSnow227();
    ddResetBalloon227();
    ddResetFlora227();
    ddResetRock227();
    ddResetPokey227();
}
void ItemThunder::entrySuperVisor(GeoObjSupervisor *s){if(s)thunderTargets.append(&s->mLink2);}
// 8023C300: retail thunder initializes its own scalar/flag fields. The
// effect references are housed in the native adapter rather than PPC offsets.
void ItemThunder::reset(){
    deleteEffectThunder();resetObject();mKartReaction=12;_12c|=0x208;
    _28=_2c=.5f;_6c=26.f;mLerpRatio=.3f;
    motion(*this).thunder->target=-1;motion(*this).thunder->fallAngle=0.f;
}
const char *ItemThunder::getBmdFileName(){return "/Item/item_thunder.bmd";}
void ItemThunder::createModel(JKRSolidHeap *h,u32 v,u32 f){ItemObj::createModel(h,v,f);}
void ItemThunder::doUniv(){
    if(!tstAnyObjectHitting()){
        if(mState==1||mState==5)doEquipScaleUp(1.f);
        else if(mState==4||mState==6){doFallScaling();setScaleCol(mEquipScale);}
        else if(mState==7)doForceDisappearScaleDown();
    }
    ItemObj::doUniv();
    if(mState==4&&mWaitFrame>600)setStateDisappear(true);
}
void ItemThunder::initEquip(){mEquipFlags=0;mpHandAnmMtx=getHandAnmMtx();mVel.zero();mPos.zero();}
void ItemThunder::doEquip(){doHandOneEquip(false,0);}
// 8023C574..8023C6E4. KartItem's original release path already makes
// thunder; this state owns the individual effects, not a second activation.
void ItemThunder::initRelease(){_1ec=3;motion(*this).thunder->target=mOwnerNum;setStateDisappear(true);}
void ItemThunder::doRelease(){}
void ItemThunder::initDisappear(){
    _1ec=3;_12c&=~3u;mEquipFlags=0;
    int k=motion(*this).thunder->target;
    auto race=RCMGetManager();
    if(k<0||!race||k>=race->getKartNumber()){
        mState=10;GetItemObjMgr()->setThunderDisableUseCounter();return;
    }
    if(!(GetKartCtrl()->getKartBody(k)->mCarStatus&0x400000ULL)){
        setEffectThunder(k);
        if(GetEfctScreenMgr())GetEfctScreenMgr()->flashThunder(mOwnerNum);
        for(auto l=thunderTargets.getFirst();l;l=l->getNext())l->getObject()->thunderDownAll();
    }
    _12c|=0x80;
}
void ItemThunder::doDisappear(){
    if(motion(*this).thunder->target>=0&&doEffectThunder()){
        mState=10;GetItemObjMgr()->setThunderDisableUseCounter();
    }
}
// 8023C6E8/8023C710: dropped lightning retains all kart collision
// bits and adds a rolling Y rotation after the common falling step.
void ItemThunder::initFall(){mEquipFlags=~0u;initmoveFall();}
void ItemThunder::doFall(){
    float &angle=motion(*this).thunder->fallAngle;rotationRad(angle,.05f);
    Quaternion spin,q;QuatRotY(angle,&spin);moveFall();
    PSQUATMultiply(&_34,&spin,&q);setModelMatrixAndScale(q);
}
void ItemThunder::initForceDisappear(){deleteEffectThunder();ItemObj::initForceDisappear();}
const bool ItemThunder::checkKartColDisappear(int kart){mEquipFlags=0;motion(*this).thunder->target=kart;return true;}
// 8023C7DC / 80343178..803431A8: four real resource identifiers for
// every kart except the triggering one, at each target's model position.
void ItemThunder::setEffectThunder(int kart){
    const char *names[]={"mk_thunder_a","mk_thunder_b","mk_thunder_c","mk_thunder_d"};
    auto race=RCMGetManager();auto effect=GetJPAMgr();
    if(!race||!effect)return;
    auto &t=*motion(*this).thunder;
    for(int i=0;i<race->getKartNumber()&&i<8;++i){
        if(i==kart)continue;
        TVec3f p;ObjUtility::getKartPos(i,&p);
        for(unsigned j=0;j<4;++j){
            auto em=effect->createEmtThunder(names[j],p);
            t.em[i][j]={em,em?ddThunderEmitterToken(em):0};
        }
    }
}
void ItemThunder::deleteEffectThunder(){
    auto t=motion(*this).thunder;if(!t)return;
    auto effect=GetJPAMgr();
    for(auto &row:t->em)for(auto &r:row){
        if(effect&&r.em&&ddThunderEmitterLive(r.em,r.token))effect->deleteEmtThunder(r.em);
        r={};
    }
}
// 8023C930: update each live effect; the fourth stops spawning after
// five ticks once the target no longer has thunder. The native token
// ensures reused JPA arena addresses cannot be mistaken for old effects.
bool ItemThunder::doEffectThunder(){
    auto race=RCMGetManager();if(!race)return true;
    auto &t=*motion(*this).thunder;bool done=true;
    for(int i=0;i<race->getKartNumber()&&i<8;++i){
        TVec3f p;ObjUtility::getKartPos(i,&p);
        for(unsigned j=0;j<4;++j){
            auto &r=t.em[i][j];
            if(!r.em)continue;
            if(!ddThunderEmitterLive(r.em,r.token)){r={};continue;}
            done=false;
            if(mWaitFrame>5&&j==3&&!GetKartCtrl()->CheckThunderBolt(i))r.em->becomeInvalidEmitter();
            if(r.em->isEnableDeleteEmitter())r={};
            else r.em->setGlobalTranslation(p);
        }
    }
    return done;
}

ItemWanWanObj::ItemWanWanObj(u32 k):ItemObj(k){prepare(*this);motion(*this).wanCL=new CLPointController;ddWanwanChainNew(this);reset();}
void ItemWanWanObj::reset(){
    resetObject();mKartReaction=9;mHeightOffset=320;_2c=1.f;mLerpRatio=.18f;_1ec=3;
    if(mBounds)mBounds->setRadius(380);
    auto &o=motion(*this);
    if(o.count)o.controller.ResetAnm();
    o.wanLastSample=0.f;
    o.wanGravity=-5.5f;o.wanHitCooldown=0; // PAL 80221208, SDA -0x73b0
    o.wanPhase=4;o.wanSeparated=o.wanGrounded=o.wanReverse=false;o.wanSweep=0;o.wanWallHits=o.wanWallTimer=0;
    o.wanPrevVelocity.zero();o.wanDelta.zero();o.wanMotion.zero();o.wanStartOffset.zero();
    if(o.wanCL)o.wanCL->reset();ddWanwanChainReset(this);
}
const char *ItemWanWanObj::getBmdFileName(){return "/Item/wanwan.bmd";}
void ItemWanWanObj::loadAnmData(J3DModelData *m){ddWanwanLoad(m);wan.load(m,"/Item/wanwan.bck","/Item/wanwan_die.bck");}
void ItemWanWanObj::createModel(JKRSolidHeap *h,u32 v,u32 f){motion(*this).init(*this,wan,h,v,f);ddWanwanAttach(&mModel);ddWanwanChainAttachMesh(this);}
void ItemWanWanObj::update(){
    auto &o=motion(*this);
    if(o.count){
        o.controller.SetAnimation();
        o.wanLastSample=o.controller.getFrameCtrl(o.controller.getNowTransNo())->getFrame();
        ddWanwanFrame(&mModel,o.wanLastSample);
    }
    ddWanwanChainUpdate(this);ItemObj::update();
}
void ItemWanWanObj::drawSimpleModel(u32 v,Mtx m,J3DUClipper *clip,Mtx light){ddWanwanChainDraw(this,v,m,clip,light);}
void ItemWanWanObj::viewCalc(u32 v){ItemObj::viewCalc(v);}
extern void ddWanView141(ExModel&,u32,const JGeometry::TVec3f&);
void ItemWanWanObj::setCurrentViewNo(u32 v){ItemObj::setCurrentViewNo(v);ddWanwanChainView(this,v);ddWanView141(mModel,v,mPos);}
void ItemWanWanObj::doUniv(){
    auto &o=motion(*this);
    // 802216F4..8022178C: original growth for held, dropped and released
    // states. The same scale drives the 65-unit chain link spacing.
    if(!tstAnyObjectHitting()){
        if(mState==1||mState==5)doEquipScaleUp(.12f);
        else if(mState==7)doForceDisappearScaleDown();
        else{if(mEquipScale<1.f){
            mEquipScale*=mState==4?1.01f:1.18f;
            if(mEquipScale>1.f)mEquipScale=1.f;
        }setScaleCol(mEquipScale);}
    }
    calcGravity();ItemObj::doUniv();
    ddWanwanChainTick(this,o.wanSeparated,&o.wanMotion);
    // 802219D4. Advance once per logic step and use the previous bound sample.
    if(o.count){
        o.controller.FrameProc();
        if(mState!=1 && o.wanLastSample==0.f && mSoundMgr)mSoundMgr->setSe(0x40021);
    }
    if(o.wanHitCooldown)--o.wanHitCooldown;
}
// GM4P01 80221A48 / GM4E01 80221A64: li r3,5; blr.
ItemObj::ItemColFlag ItemWanWanObj::calcColReaction(ItemObj *){return cColFlag_5;}
void ItemWanWanObj::initEquip(){
    mEquipFlags=0;mpHandAnmMtx=getHandAnmMtx();mVel.zero();mPos.zero();
    _44={0,0,0,1};mEquipScale=.12f;
}
void ItemWanWanObj::doEquip(){doHandOneEquip(false,0);}
// PAL 80221B34: 80 speed target, launch multiplier 1.4,
// compensate slope by (1 - up.y) when non-negative; add kart velocity.
void ItemWanWanObj::initRelease(){
    mMaxVel=80.f;mEquipFlags=~0u;
    if(mOwnerNum>=0&&mOwnerNum<32)mEquipFlags&=~(1u<<mOwnerNum);
    _12c|=3;initMoveColGround();mpHandAnmMtx=getHandAnmMtx();setFrameNoColKart(100,false);
    TVec3f up;ObjUtility::getKartZdir(mOwnerNum,&mVel);ObjUtility::getKartYdir(mOwnerNum,&up);
    stMtx2Qt(&_44,ObjUtility::getKartBodyMtx(mOwnerNum));
    float lift=up.y>=0.f?1.f-up.y:0.f;
    up.scale(lift);mVel.add(up);stVecNormalize(mVel);mVel.scale(1.4f*mMaxVel);
    TVec3f carry;ObjUtility::getKartVel(mOwnerNum,&carry);mVel.add(carry);
    auto &o=motion(*this);o.wanPhase=0;o.wanSeparated=false;o.wanGrounded=false;
    o.wanPrevVelocity.zero();o.wanDelta.zero();
    float len=0;getCompVecLength(o.wanStartOffset,len);o.wanStartOffset.scale(len/20.f);
}
void ItemWanWanObj::calcGravity(){
    auto &o=motion(*this);CrsArea area;area.search(5,mPos);
    if(area.isInside())o.wanGravity=-1.5f;
    else {o.wanGravity-=.1f;if(o.wanGravity< -5.5f)o.wanGravity=-5.5f;}
}
// PAL 802227A0: start at the owner's live centerline link.
void ItemWanWanObj::setCLPoint(){
    auto &o=motion(*this);if(!o.wanCL||o.wanCL->getNext())return;
    auto *ctrl=GetKartCtrl();auto *p=ctrl?ctrl->GetKartCenterPtr(mOwnerNum):nullptr;
    if(p&&p->getNextPointNumber()>0)o.wanCL->init_ByKartIndex(mOwnerNum);
}
void ItemWanWanObj::initmoveCenterLine(){
    setCLPoint();auto &o=motion(*this);if(!o.wanCL||!o.wanCL->getPrev())return;o.wanPhase=1;
    TVec3f heading=mVel,cross;heading.y=0;stVecNormalize(heading);
    const auto &d=o.wanCL->_c;cross.cross(d,heading);
    if(__builtin_fabsf(JMAAtan2Radian(cross.length(),d.dot(heading)))*57.29578018f>120.f)o.wanReverse=true;
}
void ItemWanWanObj::moveStraight(){
    TVec3f horizontal=mVel;horizontal.y=0;stVecNormalize(horizontal);
    horizontal.scale(3.f);mVel.add(horizontal);
}
// PAL 802227D8: the original lateral sine, width scale and phase
// increment run along CLPointController, not the owner's current heading.
void ItemWanWanObj::moveCenterLine(){
    auto &o=motion(*this);auto *cl=o.wanCL;
    if(!cl||!cl->getNext()||!cl->getPrev()){moveStraight();return;}
    TVec3f next,prev,delta;cl->getNext()->getPosition(&next);
    delta.sub(next,mPos);delta.y=0;
    if((delta.length()<500.f||cl->chkIsOverFwPoint(mPos))&&cl->getNext()->getNextPointNumber()>0)
        cl->changeNextPoint();
    cl->getNext()->getPosition(&next);cl->getPrev()->getPosition(&prev);
    TVec3f dir,right,up(0,1,0);dir.sub(next,prev);stVecNormalize(dir);right.cross(dir,up);
    auto *data=cl->getNext()->getPointData();float width=data?.5f*data->scale:0.f;
    if(width>1000.f)width=1000.f;
    right.scale(.3f*(width*JMASinShort(o.wanSweep)));
    next.add(right);delta.sub(next,mPos);delta.y=0;stVecNormalize(delta);
    float vy=mVel.y;mVel.y=0;delta.scale(10.f);mVel.scale(.9f);mVel.add(delta);mVel.y=vy;
    o.wanSweep=s16(u16(o.wanSweep)+u16(int(800.f*(width/1000.f))));
    o.wanDelta.sub(mVel,o.wanPrevVelocity);
}
void ItemWanWanObj::separate(){
    auto &o=motion(*this);
    if(o.wanPhase==4){setStateForceDisappear();return;}
    if(o.wanSeparated)return;
    o.wanSeparated=true;setCLPoint();o.wanPhase=2;
    if(GetItemObjMgr())GetItemObjMgr()->releaseItemByKartEquipItemList(this);
}
extern "C" void ddWanwanDelta(ItemObj *obj,TVec3f *out){
    if(!out)return;out->zero();if(obj&&obj->getKind()==7)*out=motion(*static_cast<ItemWanWanObj*>(obj)).wanDelta;
}
extern "C" void ddWanwanMotion(ItemObj *obj,TVec3f *out){
    if(!out)return;out->zero();if(obj&&obj->getKind()==7)*out=motion(*static_cast<ItemWanWanObj*>(obj)).wanMotion;
}
extern "C" unsigned ddWanwanPullPhaseByte(ItemObj *obj){
    return obj&&obj->getKind()==7?unsigned(motion(*static_cast<ItemWanWanObj*>(obj)).wanSeparated):1u;
}
extern "C" bool ddWanwanReverseThrow(ItemObj *obj){
    return obj&&obj->getKind()==7&&motion(*static_cast<ItemWanWanObj*>(obj)).wanReverse;
}
extern "C" void ddWanwanSeparate(ItemObj *obj){
    if(obj&&obj->getKind()==7)static_cast<ItemWanWanObj*>(obj)->separate();
}
void ItemWanWanObj::doUnivRelease(bool noSteering){
    auto &o=motion(*this);
    if(mWaitFrame<20)mPos.add(o.wanStartOffset);
    mVel.y+=o.wanGravity;
    if(!noSteering){if(o.wanPhase==1||o.wanPhase==2)moveCenterLine();else moveStraight();}
    if(mVel.length()>mMaxVel){mVel.scale((mTransferFlags&2)?.95f:.93f);stClampVecMin(mVel,mMaxVel);}
    stClampVecMin(mVel,mMaxVel);doMovePos();doMoveColGround(nullptr,false);
    if(mTransferFlags&4){++o.wanWallHits;o.wanWallTimer=10;}
    else if(o.wanWallTimer&&!--o.wanWallTimer)o.wanWallHits=0;
    if(o.wanWallHits>2)setStateDisappear(true);
    o.wanPrevVelocity=mVel;
    if(mTransferFlags&9)checkKartColDisappear(mOwnerNum);
}
void ItemWanWanObj::doRelease(){
    auto &o=motion(*this);doUnivRelease(false);
    if(o.wanPhase!=3){
        if(o.wanPhase==2&&mWaitFrame>735)o.wanPhase=3;
        else if(mWaitFrame>435)separate();
    }
    if((o.wanPhase==2||o.wanPhase==3)&&(mTransferFlags&12))setStateDisappear(true);
}
void ItemWanWanObj::initDisappear(){
    auto &o=motion(*this);
    mEquipFlags=0;_12c&=~1u;
    if(mSoundMgr)mSoundMgr->setSe(0x4007b);
    separate();if(o.count>1){
        o.controller.ChangeTransAnm(1);
        o.controller.getFrameCtrl(1)->setAttribute(0);
        o.controller.getFrameCtrl(1)->setFrame(0.f);
        o.controller.getFrameCtrl(1)->setRate(1.f);
    }
}
void ItemWanWanObj::doDisappear(){
    auto &o=motion(*this);
    if(o.count<=1){mState=10;return;}
    auto *clock=o.controller.getFrameCtrl(1);
    if(clock->checkState(1))mState=10;
    float end=float(clock->getEnd());
    mEquipScale=end>0.f?1.f-clock->getFrame()/end:0.f;
}
void ItemWanWanObj::initFall(){ItemObj::initFall();motion(*this).wanSeparated=true;}
void ItemWanWanObj::doFall(){moveFall();if(mTransferFlags&2)setStateDisappear(true);}
void ItemWanWanObj::moveNormal(CrsGround &g){
    // wanContact141. 80222298 invokes vtable slot 98, before the height test.
    if(g.getAttribute()==CrsGround::Attr_18){moveColWall(g);return;}
    auto &o=motion(*this);
    float y=g.getHeight()+mHeightOffset*mDisScaleAnm.y;
    if(mPos.y<y){
        if(o.wanPhase==0){initmoveCenterLine();o.wanPhase=1;}
        mPos.y=y;mTransferFlags|=0x102;
        const float speed141=PSVECMag(&mVel);
        mVel.y=-mVel.y*_28;if(mVel.y>10.f)mVel.y=10.f;
        // 8022235c..802224ec. Only a continuing contact follows the slope.
        if(o.wanGrounded&&speed141>0.f){
            TVec3f up(0.f,1.f,0.f),right,normal,tangent;
            g.getNormal(&normal);
            right.cross(up,mVel);
            if(PSVECMag(&right)>0.f){
                right.normalize();
                tangent.cross(right,normal);
                if(PSVECMag(&tangent)>0.f){
                    tangent.normalize();mVel.scale(speed141,tangent);
                }
            }
        }
        o.wanGrounded=true;
        // wanPose141. 802224f0..80222564: construct the model axes on the floor.
        TVec3f dir=mVel,right,normal;
        stVecNormalize(dir);dir.y=0.f;
        g.getNormal(&normal);right.cross(normal,dir);stVecNormalize(right);
        dir.cross(right,normal);stVecNormalize(dir);
        Mtx pose;stMakeRMtx(pose,right,normal,dir);stMtx2Qt(&_44,pose);
    }else{
        // 8022256c..802226a0: face the flight direction between contacts.
        TVec3f dir=mVel;
        if(PSVECMag(&dir)>0.f){
            dir.normalize();JGeometry::TPos3f pose;
            stMakeDirectionMtx(&pose,dir,'Z');stMtx2Qt(&_44,pose.mMtx);
        }
        o.wanGrounded=false;
    }
}
void ItemWanWanObj::getChainLocatorPos(TVec3f *out,Mtx pose){
    auto mdl=mModel.getModel();int joint=ddWanwanAnchorJoint();
    if(mdl&&mdl->mMtxBuffer&&joint>=0&&unsigned(joint)<mdl->mModelData->getJointNum()){PSMTXCopy(mdl->getAnmMtx(joint),pose);
        for(int i=0;i<3;i++)pose[i][3]+=80.f*pose[i][2];
        out->set(pose[0][3],pose[1][3],pose[2][3]);
    }else{PSMTXIdentity(pose);out->set(mPos);}
}
const bool ItemWanWanObj::checkKartColDisappear(int){
    auto &o=motion(*this);if(!o.wanHitCooldown){
        if(mSoundMgr)mSoundMgr->setSe(0x4002d);
        o.wanHitCooldown=30;
    }
    return false;
}
// GM4P01 80222EA8 (SDA 10.f).
float ItemWanWanObj::getForceEfctOffsetScale()const{return 10.f;}
void ItemWanWanObj::executeGeoObjHitCallBack(GeographyObj *obj){doReflectGeoObj(obj,1);}
