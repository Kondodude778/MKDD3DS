// GM4P01 driver initialization, dual-LOD models and resident skeletal motion.
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Kaneshige/KartLoader.h"
#include "Kawano/driver.h"
#include "Kawano/driverMgr.h"
#include "Kawano/accessory.h"
#include "Kawano/feeling.h"
#include "Kawano/osage.h"
#include "Sato/NeckCtrl.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/kartCtrl.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DMtxCalc.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <stdio.h>

using JGeometry::TVec3f;
int DriverDataChild::mInitCounter;
DriverDataChild DriverData::msDriverData[20];
DriverData *DriverData::mspDriverData;
DriverDataChild::DriverDataChild(){
    __builtin_memcpy(data,mDriverDataDefault[mInitCounter++%20],sizeof data);
}
DriverDataChild::~DriverDataChild()=default;
static_assert(sizeof(DriverDataChild)==0x180);
DriverData::DriverData():_18{}{
    // PAL 801b48f4, controls adjacent to the per-character table.
    u16 enabled=1;
    __builtin_memcpy(_18,&enabled,2);
    float weight=.5f;int ticks=10;
    __builtin_memcpy(_18+4,&weight,4);
    __builtin_memcpy(_18+8,&ticks,4);
    const float offsets[]={35,140,107,58,80,40,0,0,0,-10.39f,-8.69f,0};
    __builtin_memcpy(_18+12,offsets,sizeof offsets);
    const float unit[]={1,1,1};
    __builtin_memcpy(_18+64,unit,sizeof unit);
}
DriverData::~DriverData(){
    if(mspDriverData!=this)return;
    mspDriverData=nullptr;
    FeelingMgr::mspFeelingMgr=nullptr;
    OsageMgr::mspOsageMgr=nullptr;
    AccessoryMgr::mspAccessoryMgr=nullptr;
}
DriverData *DriverData::create(){if(!mspDriverData)mspDriverData=new DriverData;return mspDriverData;}
namespace {
struct Rig {
    KartLoader *kart;
    ECharID id;
    int index,seat,role,swap;
    unsigned lastFrame;
    float phase;
    TVec3f sound;
    int currentClip;
    J3DAnmTransform *clips[42];
    J3DMtxCalcAnmBase *calc;
    ExModel *hair,*shine,*feel;
    int face;
    unsigned feelingTicks;
    bool damaged,jumping;
    int priorState,startClip,startFrame;
    float tandem[2];
};
static_assert(sizeof(Rig)<=sizeof(DriverModel::_128));
Rig &rig(DriverModel *driver){return *reinterpret_cast<Rig*>(driver->_128);}
DriverModel *drivers[16];
const u8 *ik[20];
const char *const names[20]={"baby_mario","baby_luigi","patapata","nokonoko","peach","daisy","mario","luigi",
    "wario","waluigi","yoshi","catherine","donkey","diddy","koopa","koopajr","kinopio","kinopico","kingteresa","bosspakkun"};
J3DAnmTransform *motion(int index,int id){
    const int keep=DriverLoader::convAnmIDToKeepID(DriverLoader::AnmEnum(id));
    auto archive=keep>=0?ResMgr::mcArcMRAM:ResMgr::mcArcARAM;
    if(!ResMgr::getArchive(archive))return nullptr;
    for(int common=0;common<2;common++){
        char path[96];
        snprintf(path,sizeof path,"/%s/%s/%s",keep>=0?"Driver":"DriverAnm",
            common?DriverLoader::getDriverFolderName2(index):DriverLoader::getDriverName(index),
            DriverLoader::sAnmFileNameTable[id]);
        auto data=ResMgr::getPtr(archive,path);
        if(data)return static_cast<J3DAnmTransform*>(J3DAnmLoaderDataBase::load(data,J3DLOADER_UNK_FLAG0));
    }
    return nullptr;
}
ExModel *attachment(const char *path){
    void *src=ResMgr::getPtr(ResMgr::mcArcMRAM,path);
    if(!src)return nullptr;
    auto data=J3DModelLoaderDataBase::load(src,0x11020030);
    if(!data)return nullptr;
    ExModel::patchModelData(data);
    ExModel::setLightMask(data,GX_LIGHT1);
    auto model=new ExModel(1);
    if(model)model->setModelData(data);
    return model;
}
void place(DriverModel *driver,ExModel *model){
    auto &r=rig(driver);
    if(!model||!driver->getModel()||r.face<0)return;
    model->setBaseTRMtx(driver->getModel()->getAnmMtx(r.face));
}
}
CharIKParamMgr *CharIKParamMgr::mMgr;
CharIKParamMgr::CharIKParamMgr(){
    // Each record contains 100 bytes of mixed floats and byte fields.
    // Keep the archive bytes immutable. Decode only fields used by IK.
    for(int i=0;i<20;i++){
        char path[64];
        snprintf(path,sizeof path,"/IK/%s.ikp",names[i]);
        ik[i]=static_cast<const u8*>(ResMgr::getPtr(ResMgr::mcArcMRAM,path));
    }
    const auto table=ik;
    __builtin_memcpy(_0,&table,sizeof table);
}
DriverModel::DriverModel(KartLoader *kart,int seat,u16 levels,bool ghost,int award):
    ExModel(levels?levels:1),_8c{},_fc{},_128{},mCharSoundMgr(nullptr),_6C4{}{
    auto &r=*new (_128) Rig{};
    r.kart=kart;r.seat=seat;r.id=kart->mKartInfo->getDriverCharID(seat);
    r.index=(unsigned(r.id)-1u)<20?int(r.id)-1:19;
    __builtin_memcpy(_8c,&r.id,4);
    __builtin_memcpy(_8c+4,&r.index,4);
    __builtin_memcpy(_8c+8,&kart,4);
    _8c[12]=ghost;
    __builtin_memcpy(_8c+16,&award,4);
    for(unsigned level=0;level<mLevelCnt;level++)
        setModelData(level,DriverLoader::createModelData(r.index,level?1:0));
    r.face=getModelData()->getJointName()->getIndex("face_1");
    // Both seats can become the active driver. Load once per race, not on
    // animation transitions. Slots 2-4 are neutral/left/right tandem.
    // The princesses have only weight-specific exchange clips.
    int weight=kart->mKartInfo->getKartWeight();
    int exchange=weight>=0&&weight<=2?8+2*weight:6;
    const int anim[]={1,2,52,53,51,exchange,exchange+1,16,55,56,54,33,34,44,45,17,64,68,39,40,41,42,43,19,21,23,25,70,71,72,74,75,27,28,29,30,31,32,60,61,48,49};
    for(unsigned i=0;i<sizeof(anim)/sizeof(*anim);i++)r.clips[i]=motion(r.index,anim[i]);
    if(!r.clips[5])r.clips[5]=motion(r.index,6);
    if(!r.clips[6])r.clips[6]=motion(r.index,7);
    r.calc=J3DNewMtxCalcAnm(getModelData()->getMtxCalcType(),r.clips[0]);
    r.sound.zero();
    mCharSoundMgr=new GameAudio::CharacterSoundMgr(&r.sound,nullptr,kart->mKartNum,r.id);
    if(r.id==TOADETTE)r.hair=attachment("/Driver/Kinopico/kinoko_hair.bmd");
    if(r.id==KING_BOO)r.shine=attachment("/Driver/KingTeresa/shine.bmd");
    FeelingMgr::ptr()->init(this);
    restart(seat);
}
DriverModel::~DriverModel(){
    auto &r=rig(this);
    auto index=r.kart->mKartNum*2+r.seat;
    if(unsigned(index)<16&&drivers[index]==this)drivers[index]=nullptr;
    r.~Rig();
}
void DriverModel::restart(int seat){
    auto &r=rig(this);
    r.seat=r.role=seat;
    r.tandem[0]=r.tandem[1]=0.f;
    r.startClip=r.startFrame=r.priorState=0;
    __builtin_memset(_8c+0x1c,0,4);
    r.currentClip=-1;r.swap=0;r.phase=0;r.lastFrame=~0u;r.feelingTicks=0;r.damaged=r.jumping=false;
    if(mCharSoundMgr)mCharSoundMgr->init();
}
int DriverModel::IsChange(){return rig(this).swap>0;}
int DriverModel::IsChangeFront(){return IsChange()&&rig(this).role==0;}
int DriverModel::IsChangeBack(){return IsChange()&&rig(this).role==1;}
int DriverModel::IsSit(){return !IsChange()&&rig(this).role==0;}
int DriverModel::IsStand(){return !IsChange()&&rig(this).role==1;}
bool DriverModel::createModel(JKRSolidHeap *heap,u32 view,u32 flags){
    auto &r=rig(this);
    if(!ExModel::createDifferedModel(heap,view,0x1080000,true))return false;
    makeSharedDL();lock();
    if(r.hair)r.hair->createModel(heap,view,flags);
    if(r.feel)r.feel->createModel(heap,view,flags);
    return true;
}
void DriverModel::setCurrentViewNo(u32 view){
    ExModel::setCurrentViewNo(view);
    auto &r=rig(this);
    if(r.hair&&r.hair->getModel())r.hair->setCurrentViewNo(view);
}
// Resolve one motion sample per logic tick. A second camera, a skipped
// draw or a different LOD must not change a throw or a seat exchange.
static void sampleDriverPose(Rig &r,KartBody *body){
    int role=body?(r.seat^int(body->mDriver&1)):r.seat;
    if(role!=r.role){r.role=role;r.phase=0;}
    else r.phase+=1;
    // PAL DoDriveAnime 802b90dc passes body+388. Both drive
    // tracks are steering poses, sampled around their midpoint
    // (801b5c48), never free-running loops.
    float turn=body?body->_388:0.f;
    if(turn>1.f)turn=1.f;
    if(turn< -1.f)turn=-1.f;
    auto items=GetItemObjMgr();
    bool holding=role&&items&&items->getKartEquipItem(r.kart->mKartNum,r.seat);
    unsigned flags=body&&body->getDamage()?body->getDamage()->mFlags:0;
    bool damage=(body&&body->_584!=0&&body->_584!=8)||(flags&0x170);
    int clip=0;
    if(r.swap)clip=role?5:6;
    else if(r.startClip&&(role||(r.startClip>=27&&r.startClip<=31)))clip=r.startClip;
    else if(!role&&damage)clip=16;
    else if(role){
        if((flags&0x100)&&body->getDamage()->burnActive())clip=17;
        else if(damage&&!(flags&0x100))clip=holding?14:13;
        else if((body->mCarStatus&0x8000)&&r.clips[holding?41:40])clip=holding?41:40;
        else if(r.jumping&&RCMGetManager()->isAbleStart())clip=holding?12:11;
        else if(!RCMGetManager()->isAbleStart())clip=holding?15:7;
        else clip=holding?8:2;
    }
    if(!r.clips[clip]){r.swap=0;clip=role?2:1;}
    if(clip!=r.currentClip){r.currentClip=clip;r.phase=0;}
    if(r.swap)r.phase=r.swap-1;
    else if(clip>=18&&clip<40)r.phase=r.startFrame;
    auto anim=r.clips[clip];
    if(anim&&r.calc&&anim->getFrameMax()>0){
        int length=anim->getFrameMax();
        if(clip<=1)r.phase=.5f*length*(1.f+turn);
        else if(clip==2||clip==8)r.phase=.5f*length*(1.f+r.tandem[clip==8]);
        else if(r.phase>=length){
            if((clip>=11&&clip<=17)||clip>=40)r.phase=length-1;
            else r.phase=0;
        }
    }
    if(damage&&!r.damaged)r.feelingTicks=30;
    r.damaged=damage;
}
void DriverModel::update(u16 level){
    if(level>=mLevelCnt||!mModel[level])return;
    auto &r=rig(this);
    unsigned frame=RCMGetManager()->getRaceFrame();
    if(frame!=r.lastFrame){
        r.lastFrame=frame;
        if(r.currentClip<0){
            auto ctrl=GetKartCtrl();
            sampleDriverPose(r,ctrl?ctrl->getKartBody(r.kart->mKartNum):nullptr);
        }
        auto anim=r.clips[r.currentClip];
        auto root=getModelData()->getJointNodePointer(0);
        if(anim&&r.calc&&anim->getFrameMax()>0){
            anim->setFrame(r.phase);
            r.calc->setAnmTransform(anim);
            root->setMtxCalc(r.calc);
        }
        if(level)mModel[0]->calc();
        const auto &m=mModel[0]->getBaseTRMtx();
        r.sound.set(m[0][3],m[1][3],m[2][3]);
    }
    ExModel::update(level);
    // OsageDrawBuffer performs the actual update in its own draw pass.
    if(r.hair&&r.hair->getModel())place(this,r.hair);
}
OsageMgr *OsageMgr::mspOsageMgr;
OsageMgr *OsageMgr::ptr(){if(!mspOsageMgr)mspOsageMgr=new OsageMgr;return mspOsageMgr;}
ExModel *OsageMgr::IsOsageExist(DriverModel *driver){return driver?rig(driver).hair:nullptr;}
AccessoryMgr *AccessoryMgr::mspAccessoryMgr;
AccessoryMgr *AccessoryMgr::ptr(){if(!mspAccessoryMgr)mspAccessoryMgr=new AccessoryMgr;return mspAccessoryMgr;}
void AccessoryMgr::update(){
    for(auto d:drivers)if(d&&rig(d).shine)place(d,rig(d).shine);
}
void AccessoryMgr::setCurrentViewNo(u32 view){
    for(auto d:drivers)if(d&&rig(d).shine)rig(d).shine->setCurrentViewNo(view);
}
void AccessoryMgr::simpleDraw(u32 view){
    for(auto d:drivers)if(d&&rig(d).shine)rig(d).shine->simpleDraw(view);
}
FeelingMgr *FeelingMgr::mspFeelingMgr;
FeelingMgr::FeelingMgr(){__builtin_memset(drivers,0,sizeof drivers);}
FeelingMgr::~FeelingMgr(){if(mspFeelingMgr==this)mspFeelingMgr=nullptr;}
FeelingMgr *FeelingMgr::ptr(){if(!mspFeelingMgr)mspFeelingMgr=new FeelingMgr;return mspFeelingMgr;}
void FeelingMgr::init(DriverModel *d){
    auto &r=rig(d);
    const int index=r.kart->mKartNum*2+r.seat;
    if(unsigned(index)<16)drivers[index]=d;
    r.feel=attachment("/Driver/Feeling/feel_ef_a.bmd");
}
void FeelingMgr::update(){
    for(auto d:drivers)if(d){
        auto &r=rig(d);
        if(r.feelingTicks&&r.feel&&r.feel->getModel()){
            --r.feelingTicks;place(d,r.feel);r.feel->update(0);
        }
    }
}
void FeelingMgr::setCurrentViewNo(u32 view){
    for(auto d:drivers)if(d&&rig(d).feel&&rig(d).feel->getModel())rig(d).feel->setCurrentViewNo(view);
}

// Only active clips block damage recovery. The damage timer owns the
// transition out of burn and must not wait for its own state flag.
namespace {
bool playingDriverClip(int kart,int first,int last){
    if(unsigned(kart)>=8)return false;
    for(int i=0;i<2;i++)if(auto d=drivers[2*kart+i]){
        auto &r=rig(d);
        int c=r.currentClip;
        if(c<first||c>last||!r.clips[c])continue;
        if(r.phase+1.f<r.clips[c]->getFrameMax())return true;
    }
    return false;
}
}
bool KartAnime::IsBurnAnime(int kart){return playingDriverClip(kart,17,17);}
bool KartAnime::IsDamage(int kart){return playingDriverClip(kart,13,14)||playingDriverClip(kart,16,16);}
bool KartAnime::IsJump(int kart){return playingDriverClip(kart,11,12);}

// PAL 802b8e4c. Do not carry action or damage bits into a restarted GP.
void KartAnime::Init(){
    mFlags=0x104;mDamageFlags=0;mType=0;
    float zero=0.f,unit=1.f;
    int timer=100;
    __builtin_memcpy(_0+4,&zero,4);
    __builtin_memcpy(_0+8,&unit,4);
    __builtin_memset(_19+3,0,12);
    __builtin_memcpy(_19+15,&timer,4);
    _19[19]=0;
    __builtin_memset(_38,0,12);
}
bool KartAnime::IsDamageL(int kart){
    auto body=GetKartCtrl()->getKartBody(kart);
    return body&&body->getDamage()&&(body->getDamage()->mFlags&0x40)&&IsDamage(kart);
}
bool KartAnime::IsDamageS(int kart){
    auto body=GetKartCtrl()->getKartBody(kart);
    return body&&body->getDamage()&&(body->getDamage()->mFlags&0x30)&&IsDamage(kart);
}

namespace {
int driverState(DriverModel *d){
    int state=0;
    if(d)__builtin_memcpy(&state,d->_8c+0x1c,4);
    return state;
}
void changeState(DriverModel *d,int state){
    int before=driverState(d);
    if(before==state)return;
    rig(d).priorState=before;
    __builtin_memcpy(d->_8c+0x1c,&state,4);
}
DriverModel *seatModel(int k,bool front=false){
    if(unsigned(k)>=8)return nullptr;
    auto b=GetKartCtrl()->getKartBody(k);
    return b?drivers[2*k+((front?0:1)^(b->mDriver&1))]:nullptr;
}
bool danger(int s){return (s>=0x3d&&s<=0x3e)||(s>=0x6c&&s<=0x6d);}
}
// PAL 802b9fdc, 802ba238..802ba2e0. Process the command in the
// simulation, including for karts that aren't being drawn this frame.
// PAL 801bf19c, table 8035b230, plus the two fallback states.
bool KartAnime::IsBack(int k){
    auto back=[](int state){
        switch(state){
        case 2:case 4:case 7:case 0x11:case 0x12:case 0x13:case 0x14:case 0x1f:
        case 0x37:case 0x38:case 0x39:case 0x3a:case 0x3b:case 0x3c:
        case 0x48:case 0x49:case 0x4a:case 0x4c:case 0x4e:case 0x50:
        case 0x53:case 0x54:case 0x57:case 0x58:case 0x5a:case 0x5c:
        case 0x68:case 0x70:case 0x73:case 0x74:case 0x7c:case 0x8a:
        case 0x8b:case 0x90:case 0x91:case 0x93:return true;
        default:return false;
        }
    };
    return back(driverState(seatModel(k,true)))||back(driverState(seatModel(k)));
}
void KartAnime::MakeThrowAnime(int back,int reverse,int multiple){
    // 802b8d80 -> 802b9ab4 -> 801be0c8. Store the normalized selector.
    _19[3]=(back?4:0)|(reverse?2:0)|(multiple?1:0);
    mFlags|=2;
}
bool KartAnime::IsThrow(int k){
    int state=driverState(seatModel(k));
    return state>=9&&state<0x15;
}
bool KartAnime::IsChange(int k){return GetKartCtrl()->CheckChange(k);}
// PAL 802abd98. The wheel animation is independent of the two lean
// channels. Drift overrides the pad, including the opposite-side pose.
void KartGame::DoRollAnim(){
    auto ctrl=GetKartCtrl();
    int k=mBody->mMynum;
    auto pad=ctrl->GetDriveCont(k);
    auto anime=ctrl->getKartAnime(k);
    float x=pad?pad->getMainStickX():0.f;
    float target=x>=.2f?-1.f:x<=-.2f?1.f:0.f;
    mBody->_394=target;
    mBody->mLiftframe=ctrl->fcnvge(mBody->mLiftframe,target,.05f,.05f);
    if(!anime->IsDrift(k)&&!anime->IsDriftStart(k)){
        mBody->_39c=target;
        mBody->_398=ctrl->fcnvge(mBody->_398,target,.05f,.05f);
    }
    if(mBody->mCarStatus&1){
        mBody->_394=mBody->mLiftframe=-1.f;
        mBody->_39c=mBody->_398=anime->IsDriftLeft(k)?1.f:-1.f;
    }else if(mBody->mCarStatus&2){
        mBody->_394=mBody->mLiftframe=1.f;
        mBody->_39c=mBody->_398=anime->IsDriftRight(k)?-1.f:1.f;
    }
}
bool KartAnime::IsDriftStart(int k){
    int s=driverState(seatModel(k));
    return s==0x31||s==0x34||s==0x37||s==0x3a||(s>=0x88&&s<0x8c);
}
bool KartAnime::IsDriftLeft(int k){
    int s=driverState(seatModel(k));
    return (s>=0x31&&s<=0x33)||(s>=0x37&&s<=0x39)||s==0x88||s==0x8a;
}
bool KartAnime::IsDriftRight(int k){
    int s=driverState(seatModel(k));
    return (s>=0x34&&s<=0x36)||(s>=0x3a&&s<=0x3c)||s==0x89||s==0x8b;
}
static void applyDriverCommands(KartAnime &anime,KartBody *body,int k){
    auto &mFlags=anime.mFlags;
    // PAL 802b998c. Only role pointers change. Equipment stays with
    // the original character throughout the exchange.
    // PAL 802b9b04 / 802ba748. Impact requests belong to one tick,
    // even when swapping or finishing supersedes them.
    unsigned contact=mFlags&0x6000030ULL;
    mFlags&=~0x6000030ULL;
    if(mFlags&1){
        mFlags&=~1ULL;
        body->mDriver^=1;
        body->mDriverModels[1]=static_cast<DriverModel*>(body->mExModels[body->mDriver]);
        body->mDriverModels[0]=static_cast<DriverModel*>(body->mExModels[body->mDriver^1]);
        for(int seat=0;seat<2;++seat){
            auto &r=rig(body->mDriverModels[seat]);
            r.role=1-seat;
            r.swap=1;
            r.phase=0;
            r.startClip=0;
            r.jumping=false;
            // PAL 801bdf08/801bdfcc pairs 62/63, 64/65, 66/67.
            unsigned weight=r.kart->mKartInfo->getKartWeight();
            changeState(body->mDriverModels[seat],(weight<3?0x62+2*weight:0x60)+seat);
        }
        return;
    }
    // Advance even if this kart is off camera. A queued Z must wait
    // until both character-specific exchange clips finish.
    for(int seat=0;seat<2;++seat){
        auto &r=rig(body->mDriverModels[seat]);
        if(!r.swap)continue;
        auto anim=r.clips[r.role?5:6];
        if(!anim||++r.swap>anim->getFrameMax()){
            r.swap=0;
            changeState(body->mDriverModels[seat],0);
        }
    }
    if(rig(body->mDriverModels[0]).swap||rig(body->mDriverModels[1]).swap)return;
    auto d=seatModel(k);
    if(!d)return;
    auto &r=rig(d);
    // PAL 801b5cec: track 52 and 55 share the same target. In signed
    // midpoint coordinates one tenth of the duration is a step of 0.2.
    for(float &sample:r.tandem)
        sample=GetKartCtrl()->fcnvge(sample,body->_398,.2f,.2f);
    auto b=GetKartCtrl()->getKartBody(k);
    auto f=seatModel(k,true);
    bool hit=(b->_584&&b->_584!=8)||(b->getDamage()&&(b->getDamage()->mFlags&0x170));
    if(b->mTouchNum||hit)r.jumping=false;
    else if(mFlags&0x2000000000ULL)r.jumping=true;
    mFlags&=~0x2000000000ULL;
    // 802ba91c and 801be940. Chapter six can repeat the request for
    // 1802 ticks. Ignore repeats once the driver has entered a finish pose.
    bool goal=(mFlags&0x200000000ULL)!=0;
    mFlags&=~0x200000000ULL;
    if((goal||(r.startClip>=27&&r.startClip<=31))&&!hit&&!r.swap&&f){
        auto mgr=RCMGetManager();
        int rank=mgr->getKartChecker(k)->getRank();
        if(mgr->getKartNumber()==8&&rank>=1&&rank<=8){
            auto finish=[](DriverModel *model,int state,int clip){
                auto &act=rig(model);
                if(act.startClip<27||act.startClip>=32){
                    act.startClip=clip;
                    act.startFrame=0;
                    act.jumping=false;
                    changeState(model,state);
                }else if(auto motion=act.clips[act.startClip]){
                    int length=motion->getFrameMax();
                    if(length>0&&++act.startFrame>=length)
                        act.startFrame=motion->getAttribute()==2?0:length-1;
                }
            };
            finish(f,rank<=3?0x82:0x85,rank<=3?28:30);
            if(rank==1)finish(d,0x80,27);
            else finish(d,rank<=3?0x84:0x86,rank<=3?29:31);
            return;
        }
    }
    if(f){
        rig(f).jumping=false;
        rig(f).startClip=0;
        changeState(f,hit?0x76:0);
    }
    if(contact&&!hit&&!(mFlags&2)&&!(r.startClip>=23&&r.startClip<=26)){
        int state;
        if(contact&0x6000000)state=contact&0x4000000?0x6d:0x6c;
        else{
            bool right=contact&0x10;
            bool holding=GetItemObjMgr()&&GetItemObjMgr()->getKartEquipItem(k,r.seat);
            state=anime.IsBack(k)?0x90+right:(right?0x8e:0x8c)+holding;
        }
        int clip=state>=0x8c?32+state-0x8c:38+state-0x6c;
        if(r.clips[clip]&&driverState(d)!=state){
            r.startClip=clip;r.startFrame=0;
            changeState(d,state);
            return;
        }
    }
    if(mFlags&2){
        mFlags&=~2ULL;
        // PAL 8033ddc0 maps pairs of single/multi states to one motion.
        if(!hit&&!r.swap){
            int selector=anime._19[3];
            int state=13+selector;
            if(driverState(d)!=state){
                r.startClip=23+(selector>>1);
                r.startFrame=0;
                changeState(d,state);
                return;
            }
        }
    }
    static constexpr struct {u32 flag;int clip,state;} starts[]={
        {0x800,19,0x5d},{0x4000,20,0x22},{0x8000,21,0x5e},{0x10000,22,0x5f}
    };
    for(auto cmd:starts){
        if(!(mFlags&cmd.flag))continue;
        mFlags&=~u64(cmd.flag);
        r.startClip=cmd.clip;
        r.startFrame=0;
        changeState(d,cmd.state);
        return;
    }
    if(r.startClip&&(r.startClip<27||r.startClip>=32)&&!hit){
        auto motion=r.clips[r.startClip];
        if(motion&&++r.startFrame<motion->getFrameMax())return;
        if(r.startClip==19&&(b->mCarStatus&0x2000000)){
            r.startFrame=0;
            changeState(d,0x21);
            return;
        }
    }
    r.startClip=0;
    changeState(d,0);
}
void KartAnime::DoAnime(int k){
    auto body=GetKartCtrl()->getKartBody(k);
    if(!body||!body->mDriverModels[0]||!body->mDriverModels[1])return;
    applyDriverCommands(*this,body,k);
    for(auto model:body->mDriverModels)sampleDriverPose(rig(model),body);
}
bool KartAnime::IsRide(int k){
    int s=driverState(seatModel(k));
    return (s>=0x22&&s<=0x24)||(s>=0x5e&&s<=0x5f)||s==0x7d;
}
bool KartAnime::IsRun(int k){int s=driverState(seatModel(k));return s==0x21||s==0x2a||s==0x30;}
bool KartAnime::IsNormalStart(int k){return driverState(seatModel(k))==0x22;}
bool KartAnime::IsRocket(int k){return driverState(seatModel(k))==0x5e;}
bool KartAnime::IsDrive(int k){return driverState(seatModel(k,true))==0x76;}
bool KartAnime::IsFloatAnime(int k){int s=driverState(seatModel(k));return s>=0x45&&s<=0x4c;}
bool KartAnime::IsDangerPlusAnime(int k){
    auto d=seatModel(k);
    int s=driverState(d);
    return danger(s)||(s>=0x6f&&s<=0x74&&danger(rig(d).priorState));
}
bool KartAnime::IsAttack(int k){
    int s=driverState(seatModel(k));
    return (s>=0x15&&s<=0x1a)||(s>=0x55&&s<=0x58)||(s>=0x8c&&s<=0x91);
}

bool KartAnime::IsDrift(int k){
    int s=driverState(seatModel(k));
    return (s>=0x31&&s<=0x3c)||(s>=0x88&&s<0x8c);
}
bool KartAnime::IsDangerAnime(int k){return danger(driverState(seatModel(k)));}
bool KartAnime::IsGaol(int k){
    int s=driverState(seatModel(k));
    return s==0x80||s==0x82||(s>=0x84&&s<=0x87);
}
