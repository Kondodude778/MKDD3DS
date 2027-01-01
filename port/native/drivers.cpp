// DD_J311
// DD_BATTLE263
extern "C" {extern unsigned ddBudget253,ddHits253[4];}
#include "JSystem/J3D/J3DJoint.h"
extern "C" int ddFull224;
// ABlog184
#include "JSystem/J3D/J3DSys.h"
#include "Kaneshige/DrawBuffer.h"
extern bool ddIntermediateStep;
#include "Inagaki/GameAudioAnimator.h"
#include "Inagaki/GameSoundMgr.h"
#include "Kaneshige/KartInfo.h"
#include "Yamamoto/kartCamera.h"
#include <stdint.h>
#include "Kawano/driver.h"
namespace ddstate {
static inline int get(const DriverModel*d,unsigned off) {
    int v;__builtin_memcpy(&v,(const unsigned char*)d+off,4);return v;
}
static inline bool changeFront(int s){return s==6||s==0x61||s==0x63||s==0x65||s==0x67||s==0x79;}
static inline bool changeBack(int s){return s==5||s==0x60||s==0x62||s==0x64||s==0x66||s==0x7a;}
static inline bool sit(int s){return s==0x1e||s==0x1f||s==0x5b||s==0x5c;}
static inline bool facingBack(unsigned s){
    // PAL 801BF19C: jump table followed by the 7/0x68 turning-state test.
    constexpr uint32_t bits[]={0x801e0094u,0x1f800000u,0x15995700u,0x10190100u,0xb0c00u};
    return s<148u && ((bits[s>>5]>>(s&31))&1u);
}
}
#include "Kameda/PauseManager.h"
// GM4P01 driver initialization, dual-LOD models and resident skeletal motion.
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartMotion.h"
#include "Kaneshige/KartChecker.h"
#include "Kaneshige/KartLoader.h"
#include "Kawano/driver.h"
#include "Kawano/driverMgr.h"
#include "Kawano/accessory.h"
#include "Sato/J3DAnmObject.h"
extern "C" void ddCrownFlickerCreate(DriverModel*,ExModel*,unsigned),ddCrownFlickerDrop(DriverModel*);
extern "C" void ddCrownFlickerBegin(ExModel*),ddCrownFlickerPublish(ExModel*);
extern "C" void ddCrownPrepareShapeSelector(ExModel*,J3DMaterial*);
#include "Kaneshige/KartDrawer.h"
#include "Kaneshige/SimpleDrawer.h"
#include "Kawano/feeling.h"
#include "Kawano/osage.h"
#include "Sato/NeckCtrl.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/ItemSuccession.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/kartCtrl.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DMtxCalc.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>

using JGeometry::TVec3f;
extern "C" unsigned ddIkEnter(DriverModel*,void*,void*,const uint8_t*,unsigned,unsigned,unsigned,unsigned);
extern "C" void ddIkLeave(unsigned),ddIkReset(DriverModel*,unsigned,unsigned),ddIkRelease(DriverModel*,unsigned);
namespace{struct DDScopeIK{unsigned prior;~DDScopeIK(){ddIkLeave(prior);}};}

#include "Sato/J3DAnmObject.h"
#include "Sato/stMath.h"
extern "C" void *ddFaceTPCreate(DriverModel*,unsigned,const char*);
extern "C" void ddFaceTPDestroy(DriverModel*);
extern "C" void ddVoiceCreate(DriverModel*,J3DAnmTransform*,int),ddVoiceDestroy(DriverModel*),ddVoiceStep(DriverModel*,bool);
extern "C" bool ddVoiceBoneBind(DriverModel*,J3DJoint**,J3DMtxCalc**);
struct DDScopedVoiceBone {J3DJoint *node=nullptr;J3DMtxCalc*prior=nullptr;
 void bind(DriverModel*d){if(!node)ddVoiceBoneBind(d,&node,&prior);}
 ~DDScopedVoiceBone(){if(node)node->setMtxCalc(prior);}
};
extern "C" void ddFaceTPBindHigh(DriverModel*);
extern "C" void ddFaceNormalWink(J3DFrameCtrl*,unsigned*,J3DAnmTexPattern*,stRandom*);
extern "C" void ddFaceBasicExpression(J3DFrameCtrl*,J3DAnmTexPattern*);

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
struct MotionCatalog{J3DAnmTransform *clip[82];u8 checked[82]; J3DMtxCalc *juggle237; J3DJoint *arm237;};
// Native-only render sidecar. The 0x550 native rig remains intact for other
// callers; the retail animator banks overwrite that range in their own copy.
struct DDHitSlot{
    const uint32_t*vt;
    J3DAnmTransform *anm[4];
    float weight[4];
};
struct DDHitFrame{
    alignas(8) unsigned char raw[0x7a8],resident[0x100],ik[0x100];
    alignas(8) unsigned char extra[64];
    struct{DDHitSlot slot;u32 mask;float reference;} additive;
    J3DMtxCalcMayaAdditiveAnm *upper;J3DMtxCalc*rootLayer;int rootSlot;float rootPhases[4],addPhases[2];int layerIds[4];bool layerNames;
    DDHitSlot slots[152];
    J3DMtxCalc *blend;
    int mouth;
    struct {uint32_t motion,original;unsigned char *owned;}adjust[82];
    bool active,valid,owed,cmd,seated,gotControls,exchange;
    unsigned published,placed,age;
    J3DAnmTransform *track[4];
    float weight[4];
    float sample[4];
};

extern "C" void ddResetCadence(KartLoader*,int);
struct Rig {
    MotionCatalog *catalog; DriverModel *self; bool retailDriveWritten,retailTandemWritten;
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
    DDHitFrame *pose;bool startWait,idle140;u8 podium256;
    ExModel *laurel259;int spin259;
};
// Preserve original DriverModel per-motion frames (+120), active track and
// flags (+268/+4fc..50c). This native-only cache lives above all of them.
static_assert(sizeof(Rig)<=0x6a8-0x550,"preserve original seat transition fields");
Rig &rig(DriverModel *driver){return *reinterpret_cast<Rig*>(driver->_128+(0x550-0x128));}
DriverModel *drivers[16];
const u8 *ik[20];
const char *const names[20]={"baby_mario","baby_luigi","patapata","nokonoko","peach","daisy","mario","luigi",
    "wario","waluigi","yoshi","catherine","donkey","diddy","koopa","koopajr","kinopio","kinopico","kingteresa","bosspakkun"};
extern "C" J3DAnmBase *ddLean126(const void*);
// The class slots for lighter-than-legal karts can be absent, a static
// bind pose or copies of unrelated clips. Load the matching legal pair
// under the existing track IDs. Both held-item and normal paths use it.
static constexpr unsigned char riderClass170[]={0,0,0,0,1,1,1,1,2,1,1,1,2,0,2,0,0,0,2,2};
J3DAnmTransform *motion(int index,int id,bool local=false){
    if(unsigned(index)<20 && id>=8 && id<=13 && (id-8)/2<riderClass170[index])
        id=8+2*riderClass170[index]+(id&1);
    const int keep=DriverLoader::convAnmIDToKeepID(DriverLoader::AnmEnum(id));
    auto archive=keep>=0?ResMgr::mcArcMRAM:ResMgr::mcArcARAM;
    if(!ResMgr::getArchive(archive))return nullptr;
    for(int common=0;common<2;common++){
        char path[96];
        snprintf(path,sizeof path,"/%s/%s/%s",keep>=0?"Driver":"DriverAnm",
            common?DriverLoader::getDriverFolderName2(index):DriverLoader::getDriverName(index),
            keep==0 ? DriverLoader::mscaaMRAMAnmFileName[keep]
                    : DriverLoader::sAnmFileNameTable[id]);
        auto data=ResMgr::getPtr(archive,path);
        if(data&&local&&id>=51&&id<=59)return static_cast<J3DAnmTransform*>(ddLean126(data));
        if(data)return static_cast<J3DAnmTransform*>(J3DAnmLoaderDataBase::load(data,J3DLOADER_UNK_FLAG0));
    }
    return nullptr;
}

// GM4P01 Osage. One independent pair per Kinopico attachment.
// Logic calls tick, J3D only publishes. Tip joints inherit segment 2.
namespace braid170 {
struct V {
    float x,y,z;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    float sq()const{return dot(*this);}
    V unit(V fallback)const{float q=sq();return q>1.e-8f&&q<1.e10f ? *this*(1.f/__builtin_sqrtf(q)):fallback;}
};
static V col(const Mtx m,int j){return {m[0][j],m[1][j],m[2][j]};}
static void put(Mtx m,int j,V v){m[0][j]=v.x;m[1][j]=v.y;m[2][j]=v.z;}
struct Chain {
    V p[4],v[4];
    // 8022011C ExStringNodeManager. Tail to root except the pinned
    // edge, then root to tail. Only stretched segments impart speed.
    void pull(int fixed,int moving,float len){
        V d=p[fixed]-p[moving];float q=d.sq();
        if(q<=len*len)return;
        float l=__builtin_sqrtf(q);d=d*(1.f/l);
        p[moving]=p[fixed]-d*len;
        float response=.2f*(l-len);
        v[moving]=v[moving]+d*(response<2.f?response:2.f);
    }
    void step(bool reset,V root,V centre,V gravity,V plane){
        if(reset){
            for(int i=0;i<4;i++){p[i]=root+V{0,-10.f*i,0};v[i]={};}
        }
        p[0]=root;
        // 80239C00: sphere contact before moving nodes. 35 + radius 5.
        for(int i=1;i<4;i++){
            V d=p[i]-centre;
            if(d.sq()<1600.f)p[i]=centre+d.unit(plane)*40.f;
            v[i]=v[i]*.99f+gravity*(-.5f);
            p[i]=p[i]+v[i];
        }
        pull(3,2,30);pull(2,1,10);
        pull(0,1,10);pull(1,2,10);pull(2,3,30);
        // 80239E1C: clamp in normalized face space, damp world Y.
        for(int i=1;i<4;i++){
            float depth=(p[i]-root).dot(plane);
            if(depth<0){p[i]=p[i]-plane*depth;v[i].y*=.98f;}
        }
    }
    // 80239958 and 80239B7C. Anchor 1 and 2 to the simulated links.
    void pose(int link,V ref,V scale,Mtx out)const{
        V x=(p[link+1]-p[link]).unit({0,-1,0});
        V z=x.cross(ref);
        if(z.sq()<1.e-8f)z=x.cross(__builtin_fabsf(x.y)<.95f?V{0,1,0}:V{1,0,0});
        z=z.unit({0,0,1});
        V y=z.cross(x).unit({0,1,0});
        put(out,0,x*scale.x);put(out,1,y*scale.y);put(out,2,z*scale.z);
        put(out,3,p[0]+(p[link]-p[0])*scale.x-x*(scale.x*(link==1?12.f:9.f)));
    }
};
struct Pair {
    Chain side[2]; Mtx bone[2][2];unsigned tick;bool live;
    void solve(const Mtx face,const V sockets[2],V scale,unsigned now){
        if(live&&tick==now)return;
        V x=col(face,0),y=col(face,1),z=col(face,2),o=col(face,3);
        V plane=y.unit({0,1,0}),ref=z.unit({0,0,1});
        V centre=o+x*35.f-y*10.f;
        for(int k=0;k<2;k++){
            V b=sockets[k],root=o+x*b.x+y*b.y+z*b.z;
            // k_hair_[LR]1 has +90deg X and Z in bind pose.
            V g=(y*(-1.f)+z*(k?.4f:-.4f)).unit({0,1,0});
            auto &a=side[k];
            bool reset=!live||now-tick>4||!((a.p[0]-root).sq()<240.f*240.f);
            a.step(reset,root,centre,g,plane);
            for(int i=0;i<2;i++)a.pose(i+1,ref,scale,bone[k][i]);
        }
        tick=now;live=true;
    }
};

class Attachment final : public ExModel {
    static Attachment *current;
    V sockets[2]{};
    bool ready=false, pendingPublish=false;
    Pair pair{};
    Mtx attached181{};
    static bool joint(J3DJoint *j,int phase){
        Attachment *a=current;
        if(phase||!a||a->getModel()!=j3dSys._38)return true;
        int n=j->getJntNo()-1;
        if(n<0||n>=6||n%3==2)return true;
        auto &m=a->pair.bone[n/3][n%3];
        __builtin_memcpy(a->getModel()->getAnmMtx(n+1),m,sizeof(Mtx));
        __builtin_memcpy(J3DSys::mCurrentMtx,m,sizeof(Mtx));
        return true;
    }
public:
    Attachment():ExModel(1){}
    void reset(){pair.live=false;pendingPublish=false;}
    void bind(){
        auto *d=getModelData();
        const char *names[]={"k_hair_all_root","k_hair_L1","k_hair_L2","k_hair_L3","k_hair_R1","k_hair_R2","k_hair_R3"};
        if(!d||!d->getJointName()||d->getJointNum()!=7)return;
        for(int i=0;i<7;i++){
            auto *j=d->getJointNodePointer(i);
            if(!j||j->getJntNo()!=i||d->getJointName()->getIndex(names[i])!=i||
               (j->mFunction&&j->mFunction!=joint))return;
        }
        for(int k=0;k<2;k++){
            auto *j=d->getJointNodePointer(1+k*3);
            auto &p=j->getTransformInfo().mTranslation;
            sockets[k]={p.x,p.y,p.z};
            j->setCallBack(joint);d->getJointNodePointer(2+k*3)->setCallBack(joint);
        }
        ready=true;
    }
    void tick(Rig &r,unsigned now,bool frozen){
        auto *model=r.self->getModel();
        if(!model||r.face<0||!getModel())return;
        auto &src=model->getAnmMtx(r.face);
        pendingPublish=true; // only this authentic attachment has a separate locked Osage queue
        if(!ready){setBaseTRMtx(src);return;}

        Mtx face;__builtin_memcpy(face,src,sizeof(Mtx));
        V offset={-10.39f,-8.69f,0};
        if(auto *dd=DriverData::mspDriverData)__builtin_memcpy(&offset,(const u8*)dd+0x48,sizeof(V));
        V x=col(src,0),y=col(src,1),z=col(src,2);
        V scale={__builtin_sqrtf(x.sq()),__builtin_sqrtf(y.sq()),__builtin_sqrtf(z.sq())};
        if(!(scale.x>.001f&&scale.y>.001f&&scale.z>.001f&&scale.sq()<100.f)){
            reset();setBaseTRMtx(src);return;
        }
        put(face,3,col(src,3)+x*offset.x+y*offset.y+z*offset.z);
        setBaseTRMtx(face);
        // Pause stops the integrator, but the published head can still change
        // on the last simulation step or on a second draw of the same tick.
        if(pair.live && (frozen || pair.tick==now)){
            if(!__builtin_memcmp(face,attached181,sizeof(Mtx))){pair.tick=now;return;}
            V a=col(attached181,0),b=col(attached181,1),c=col(attached181,2);
            V u=b.cross(c),v=c.cross(a),w=a.cross(b);
            float det=a.dot(u);
            if(__builtin_fabsf(det)>1.e-8f && __builtin_fabsf(x.dot(y.cross(z)))>1.e-8f){
                float inv=1.f/det;
                auto linear=[&](V d){return x*(u.dot(d)*inv)+y*(v.dot(d)*inv)+z*(w.dot(d)*inv);};
                auto point=[&](V d){return col(face,3)+linear(d-col(attached181,3));};
                for(auto &chain:pair.side){
                    for(auto &q:chain.p)q=point(q);
                    for(auto &speed:chain.v)speed=linear(speed);
                }
                for(auto &side:pair.bone)for(auto &m:side){
                    for(int i=0;i<3;i++)put(m,i,linear(col(m,i)));
                    put(m,3,point(col(m,3)));
                }
                pair.tick=now;
                __builtin_memcpy(attached181,face,sizeof(Mtx));
                return;
            }
            pair.live=false;
        }
        pair.solve(face,sockets,scale,now);
        __builtin_memcpy(attached181,face,sizeof(Mtx));
    }
    void update(u16 level) override {
        auto *old=current;
        current=pair.live?this:nullptr;
        ExModel::update(level);
        pendingPublish=false;
        current=old;
    }
    void setCurrentViewNo(u32 view) override {
        // Entering pause in a catch-up interval can leave a real head pose
        // published on its hidden step without the Osage queue updating. The
        // ordinary visible update already handled this in every normal frame.
        if(pendingPublish && getModel()){
            auto *old=current;current=pair.live?this:nullptr;
            ExModel::calc(0); // publish solved bones only, no time step or draw entry
            current=old;pendingPublish=false;
        }
        ExModel::setCurrentViewNo(view);
    }
};
Attachment *Attachment::current=nullptr;
} // braid170
ExModel *attachment(const char *path,bool braids=false){
    void *src=ResMgr::getPtr(ResMgr::mcArcMRAM,path);
    if(!src)return nullptr;
    auto data=J3DModelLoaderDataBase::load(src,0x11020030);
    if(!data)return nullptr;
    ExModel::patchModelData(data);
    ExModel::setLightMask(data,GX_LIGHT1);
    ExModel *model=braids?new braid170::Attachment:new ExModel(1);
    if(model)model->setModelData(data);
    if(model&&braids)static_cast<braid170::Attachment*>(model)->bind();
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
#include "JSystem/J3D/J3DMtxBuffer.h"
// PAL 801B59E4 fixes the jaw pivot when binding every animation bank.
// A native direct clip can bypass the bank, and short clips have no jaw
// track. Apply the same constant offset after the face IK has settled.
// All retail Petey jaw tracks have zero local Z to model precision.
// Keep the actual animated orientation, scale and all other joints.
static bool ddPeteyPivot256(J3DJoint *jaw,int phase){
    if(phase)return true;
    auto buf=J3DMtxCalc::getMtxBuffer();
    if(!buf)return true;
    const auto &face=buf->getAnmMtx(19);
    auto &out=buf->getAnmMtx(20);
    for(unsigned i=0;i<3;i++){
        const float pos=face[i][0]*-22.73f + face[i][1]*-81.05f + face[i][3];
        J3DSys::mCurrentMtx[i][3]=out[i][3]=pos;
    }
    return true;
}
static void ddBindPetey256(J3DModelData *data){
    if(!data||data->getJointNum()!=21)return;
    auto names=data->getJointName();
    if(!names||names->getIndex("face_1")!=19||names->getIndex("mouth_1")!=20)return;
    auto face=data->getJointNodePointer(19);
    auto jaw=data->getJointNodePointer(20);
    if(face&&jaw&&face->getChild()==jaw&&!jaw->mFunction)jaw->setCallBack(ddPeteyPivot256);
}
DriverModel::DriverModel(KartLoader *kart,int seat,u16 levels,bool ghost,int award):
    ExModel(levels?levels:1),_8c{},_fc{},_128{},mCharSoundMgr(nullptr),_6C4{}{
    auto &r=*new (_128+(0x550-0x128)) Rig{};r.self=this;r.catalog=new MotionCatalog{};
    r.kart=kart;r.seat=seat;r.id=kart->mKartInfo->getDriverCharID(seat);
    r.index=(unsigned(r.id)-1u)<20?int(r.id)-1:19;
    __builtin_memcpy(_8c,&r.id,4);
    __builtin_memcpy(_8c+4,&r.index,4);
    __builtin_memcpy(_8c+8,&kart,4);
    _8c[12]=ghost;
    __builtin_memcpy(_8c+16,&award,4);__builtin_memcpy(_8c+20,&kart->mKartNum,4);__builtin_memcpy(_8c+24,&seat,4);
    for(unsigned level=0;level<mLevelCnt;level++)
        setModelData(level,DriverLoader::createModelData(r.index,level?1:0));
    r.face=getModelData()->getJointName()->getIndex("face_1");
    if(r.id==PETEY)for(unsigned level=0;level<mLevelCnt;level++)
        ddBindPetey256(getModelData(level));
    // Both seats can become the active driver. Load once per race, not on
    // animation transitions. Slots 2-4 are neutral/left/right tandem.
    // The princesses have only weight-specific exchange clips.
    int weight=kart->mKartInfo->getKartWeight();
    int exchange=weight>=0&&weight<=2?8+2*weight:6;
    const int anim[]={1,2,52,53,51,exchange,exchange+1,16,55,56,54,33,34,44,45,17,64,68,39,40,41,42,43,19,21,23,25,70,71,72,74,75,27,28,29,30,31,32,60,61,48,49};
    for(unsigned i=0;i<sizeof(anim)/sizeof(*anim);i++){r.clips[i]=motion(r.index,anim[i],kart->mKartNum==0);if(r.catalog){r.catalog->clip[anim[i]]=r.clips[i];r.catalog->checked[anim[i]]=1;}}
    if(!r.clips[5])r.clips[5]=motion(r.index,6);
    if(!r.clips[6])r.clips[6]=motion(r.index,7);
    r.calc=J3DNewMtxCalcAnm(getModelData()->getMtxCalcType(),r.clips[0]);
    r.sound.zero();
    mCharSoundMgr=new GameAudio::CharacterSoundMgr(&r.sound,nullptr,kart->mKartNum,r.id);
    // PAL 801B5824: only nonzero AwardDemo slots have a laurel.
    if(award && getModelData()->getJointName()){
        r.spin259=getModelData()->getJointName()->getIndex(DriverLoader::mscaaJntName[1]);
        if(unsigned(r.spin259)<getModelData()->getJointNum())
            r.laurel259=attachment("/Driver/Common/ring.bmd");
    }
    if(r.id==TOADETTE)r.hair=attachment("/Driver/Kinopico/kinoko_hair.bmd",true);
    if(r.id==KING_BOO){
        r.shine=attachment("/Driver/KingTeresa/shine.bmd");
        // shine.bmd uses a full billboard shape and a plain root joint.
        // ExModel::simpleDraw consults only the latter for its facing mode.
        if(r.shine&&r.shine->getModelData()&&r.shine->getModelData()->getJointNum()==1){
            r.shine->getModelData()->getJointNodePointer(0)->mMtxType=1;
            r.shine->_18|=2;
        }
        if(r.shine)ddCrownFlickerCreate(this,r.shine,unsigned(kart->mKartNum*2+seat));
    }
    ddFaceTPCreate(this,r.index,DriverLoader::getDriverName(r.index));
    ddVoiceCreate(this,motion(r.index,81),r.face);
    FeelingMgr::ptr()->init(this);
    restart(seat);
}
DriverModel::~DriverModel(){
    ddCrownFlickerDrop(this);
    ddVoiceDestroy(this);ddFaceTPDestroy(this);
    auto &r=rig(this);
    auto index=r.kart->mKartNum*2+r.seat;
    ddIkRelease(this,unsigned(index));
    if(unsigned(index)<16&&drivers[index]==this)drivers[index]=nullptr;
    if(r.pose){for(auto &t:r.pose->adjust)if(t.motion){__builtin_memcpy(reinterpret_cast<u8*>(uintptr_t(t.motion))+0x14,&t.original,4);delete[] t.owned;}delete r.pose->upper;delete r.pose->rootLayer;delete r.pose->blend;delete r.pose;}
    if(r.catalog)delete r.catalog->juggle237;
    delete r.catalog;r.catalog=nullptr;r.~Rig();
}
static void ddInitSeatPosture(DriverModel*);
namespace { static void ddBindBurn46(DriverModel*); }
void DriverModel::restart(int seat){
    auto &r=rig(this);
    auto* ddRaceForReset=RaceMgr::getCurrentManager();
    if(ddRaceForReset&&ddRaceForReset->mRaceInfo)ddIkReset(this,unsigned(r.kart->mKartNum*2+r.seat),unsigned(ddRaceForReset->getRaceMode()));
    if(r.pose){r.pose->active=r.pose->valid=false;__builtin_memset(r.pose->extra,0,sizeof r.pose->extra);}
    r.seat=r.role=seat;r.retailDriveWritten=r.retailTandemWritten=false;
    __builtin_memset(_8c+0x5c,0,4);__builtin_memset(reinterpret_cast<u8*>(this)+0x120,0,82*4);
    r.tandem[0]=r.tandem[1]=0.f;
    r.startClip=r.startFrame=r.priorState=0;
    // PAL 801b52a0 picks 0 (front) / 3 (tandem), not 0 for both.
    int mode=0;__builtin_memcpy(&mode,_8c+16,4);
    // PAL 801B565C..5678 invokes StartDWait on an initialized rear seat.
    // Award/demo modes immediately override that selection and are excluded.
    r.idle140=false;r.startWait=seat!=0&&mode==0;
    // AwardDemo kart #0 owns the winner poses, irrespective of player rank.
    // PAL 801B5678: prefer the individual e_good_b2 if supplied, else e_good_b.
    r.podium256=0;
    if(mode==1 && r.catalog && r.calc){
        auto &c=*r.catalog;
        if(!c.checked[73]){c.clip[73]=motion(r.index,73,true);c.checked[73]=1;}
        for(int id=73;id>=72;--id)if(c.clip[id] && c.clip[id]->getFrameMax()>0){
            r.podium256=u8(id);break;
        }
    }
    int initial=r.podium256?r.podium256-7:(r.startWait?0x20:(seat?3:0));__builtin_memcpy(_8c+0x1c,&initial,4);
    auto bytes=reinterpret_cast<u8*>(this);static const unsigned initOffsets[]={0x4f8u,0x4fcu,0x508u,0x50cu};for(unsigned off:initOffsets)__builtin_memcpy(bytes+off,&initial,4);
    if(r.startWait){__builtin_memcpy(bytes+0x4f4,&initial,4);int low=3;__builtin_memcpy(bytes+0x500,&low,4);}
    // PAL 801B54F8..55E8: resident keep clip cursors initialize to half
    // duration; front explicitly overrides its active (1) to literal 20.
    for(unsigned id=0;id<82;id++){
        float value=0.f;
        if(r.catalog&&DriverLoader::convAnmIDToKeepID(DriverLoader::AnmEnum(id))>=0){
            if(!r.catalog->checked[id]){r.catalog->checked[id]=1;r.catalog->clip[id]=motion(r.index,id,r.kart&&r.kart->mKartNum==0);}
            auto*a=r.catalog->clip[id];if(a)value=.5f*a->getFrameMax();
        }
        __builtin_memcpy(bytes+0x120+4*id,&value,4);
    }
    // Reserve the PAL slot 150 calculator once, alongside the resident
    // all_juggle_a.bca. Each model owns its clock and calculator.
    if(auto c=r.catalog)if(!c->juggle237&&c->clip[80]&&c->clip[80]->getFrameMax()>0){
        auto md=getModelData();
        int i=md->getJointName()->getIndex("arm_r1");
        if(i>=0&&i<md->getJointNum()&&i<c->clip[80]->_18){
            c->arm237=md->getJointNodePointer(i);
            c->juggle237=J3DUNewMtxCalcAnm(md->getMtxCalcType(),c->clip[80],nullptr,nullptr,nullptr,MTXCalc_Blend);
        }
    }
    const int startTrack=seat?52:1,active=r.startWait?39:startTrack;
    __builtin_memcpy(bytes+0x268,&active,4);
    if(!seat){float x=20.f;__builtin_memcpy(bytes+0x124,&x,4);}
    ddResetCadence(r.kart,r.seat);
    if(r.hair)static_cast<braid170::Attachment*>(r.hair)->reset();
    r.currentClip=-1;r.swap=0;r.phase=0;r.lastFrame=~0u;r.feelingTicks=0;r.damaged=r.jumping=false;
    if(r.podium256){
        int track=r.podium256;
        __builtin_memcpy(bytes+0x268,&track,4);
        __builtin_memcpy(bytes+0x4f4,&initial,4);
        // Rear seat offset is 0.3 s at 60 Hz.
        if(seat && r.catalog->clip[track]->getFrameMax()>18)r.phase=18.f;
    }
    ddInitSeatPosture(this);
    if(mCharSoundMgr)mCharSoundMgr->init();
    ddBindBurn46(this);
}
int DriverModel::IsChange(){const int s=ddstate::get(this,0xa8);return ddstate::changeFront(s)||ddstate::changeBack(s);}
int DriverModel::IsChangeFront(){const int s=ddstate::get(this,0xa8);return ddstate::changeFront(s);}
int DriverModel::IsChangeBack(){const int s=ddstate::get(this,0xa8);return ddstate::changeBack(s);}
int DriverModel::IsSit(){const int s=ddstate::get(this,0xa8);return ddstate::sit(s);}
int DriverModel::IsStand(){const int s=ddstate::get(this,0xa8);return (s==0x6f||s==0x70)&&(ddstate::get(this,0x4fc)==0x5b||ddstate::get(this,0x4fc)==0x5c);}
bool DriverModel::createModel(JKRSolidHeap *heap,u32 view,u32 flags){
    auto &r=rig(this);
    if(!ExModel::createDifferedModel(heap,view,0x1080000,true))return false;
    makeSharedDL();lock();ddFaceTPBindHigh(this);
    // Braid color/BRK belongs to the authored accessory, not to a copy of
    // the face material. It requires a live per-instance packet just as the
    // driver does; no extra UV matrices are needed for this color-only repair.
    if(r.hair)r.hair->createDifferedModel(heap,view,0x1080000,false);
    if(r.feel)r.feel->createModel(heap,view,flags);
    if(r.laurel259)r.laurel259->createDifferedModel(heap,view,0x1080200,true);
    return true;
}
void DriverModel::setCurrentViewNo(u32 view){
    ExModel::setCurrentViewNo(view);
    auto &r=rig(this);
    if(r.hair&&r.hair->getModel())r.hair->setCurrentViewNo(view);
    if(r.laurel259&&r.laurel259->getModel()){
        r.laurel259->setCurrentViewNo(view);
        if(view<4)if(auto mgr=RaceMgr::getCurrentManager())
            if(auto drawer=mgr->getKartDrawer(r.kart->mKartNum))
                if(auto light=drawer->getLight(view))
                    if(auto m=light->getEffectMtx())r.laurel259->setEffectMtx(m,1);
    }
}
static bool ddDriverFrozen(const DriverModel *d){u32 f=0;if(d)__builtin_memcpy(&f,d->_8c+0x5c,4);return f!=0;}
static float ddFrameOf(DriverModel*d,unsigned id){float frame=0;__builtin_memcpy(&frame,reinterpret_cast<u8*>(d)+0x120+id*4,4);return frame;}
// GM4P01: preserve pose channels at their actual object offsets. The native
// renderer decodes BCKs itself; getAnmTransformPtr maps into the legal MRAM/
// ARAM catalog instead of dereferencing the GameCube's animation DMA pool.
namespace ddDriverPose {
template<class T>static T*p(uint32_t n){return reinterpret_cast<T*>(uintptr_t(n));}
template<class T>static uint32_t p32(T*v){return uint32_t(uintptr_t(v));}
static bool frameFault=false;static DDHitFrame*frameCtx=nullptr;
template<class T>static T rd(uint32_t n){if(frameCtx&&(n<0x100000u||n>=0x80000000u)){frameFault=true;return T{};}T v;if constexpr(alignof(T)>1){if((n&(alignof(T)-1))==0){__builtin_memcpy(&v,__builtin_assume_aligned(p<void>(n),alignof(T)),sizeof v);return v;}}__builtin_memcpy(&v,p<void>(n),sizeof v);return v;}
template<class T>static void wr(uint32_t n,T v){if(frameCtx&&(n<0x100000u||n>=0x80000000u)){frameFault=true;return;}if constexpr(alignof(T)>1){if((n&(alignof(T)-1))==0){__builtin_memcpy(__builtin_assume_aligned(p<void>(n),alignof(T)),&v,sizeof v);return;}}__builtin_memcpy(p<void>(n),&v,sizeof v);}
static u8 LD8(u32 a){return rd<u8>(a);}static u16 LD16(u32 a){return rd<u16>(a);}static s16 LDS16(u32 a){return rd<s16>(a);}
static uint32_t LD32(u32 a){return rd<uint32_t>(a);}static void ST32(u32 a,u32 v){wr<u32>(a,v);}static void ST8(u32 a,u8 v){wr<u8>(a,v);}
static uint64_t LD64(u32 a){return (uint64_t(LD32(a))<<32)|LD32(a+4);}static void ST64(u32 a,uint64_t v){ST32(a,v>>32);ST32(a+4,v);}
static float LDF32(u32 a){return rd<float>(a);}static void STF32(u32 a,float v){wr<float>(a,v);}
struct CPU{uint32_t r[32];union{uint64_t u;double d;}f[32];double ps1[32];uint32_t lr,ctr;u8 cr[8],xer_ca;uint32_t faceOwner;};
static void psq_load(CPU*c,u32 a,int fr,int w,int){c->f[fr].d=LDF32(a);c->ps1[fr]=w?1.f:LDF32(a+4);}
static void psq_store(CPU*c,u32 a,int fr,int w,int){STF32(a,c->f[fr].d);if(!w)STF32(a+4,c->ps1[fr]);}
static unsigned FCMP(double a,double b){return a<b?8:a>b?4:a==b?2:1;}
static unsigned CMPS(int32_t a,int32_t b){return a<b?8:a>b?4:2;}static unsigned CMPU(u32 a,u32 b){return a<b?8:a>b?4:2;}
static int FCTIWZ(double x){if(x>=2147483647.)return 2147483647;if(!(x>=-2147483648.))return (-2147483647-1);return int(x);}
static inline double fma(double a,double b,double c){return a*b+c;}
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int b=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<b))|((v)<<b);}while(0)
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define RET() return
static DriverModel *frameOwner=nullptr;


static const u32 frameCalcVT[]={0,0,0,0,0,0x800098b8,0,0x800098a4};
static const u32 frameAddVT[]={0,0,0,0,0,0x800096d0,0,0x80009700};
static const u32 frameLoopVT[]={0,0,0x801cbef8,0x801cbf04,0x801cbf10,0x801cbf20};
static const u32 frameShotVT[]={0,0,0x801b687c,0x801bd318,0x801b4f10,0x801bde7c};
static bool ddFrameVirtual(CPU*c,u32 target);
// Real 3DS ARAM resources are resident. Only a genuine empty request table is
// admitted. Unexpected DMA, nonzero LOD, and unimplemented indirect targets
// make this local pose transaction fall back; never synthesize resource data.
static void fn_80063760(CPU*){frameFault=true;}
static void fn_80181C18(CPU*){frameFault=true;}
static void fn_80215174(CPU*c){if(!c->r[3]){frameFault=true;return;}c->r[3]=p<ItemObj>(c->r[3])->getSuccessionItemNum();}
static void fn_8010C104(CPU*c){c->f[1].d=::pow(c->f[1].d,c->f[2].d);}
static void fn_801A1800(CPU*c){
    if(!frameCtx){frameFault=true;return;}
    DDHitSlot*s=p<DDHitSlot>(c->r[3]);
    if(uintptr_t(s)-uintptr_t(frameCtx->slots)>=sizeof frameCtx->slots){frameFault=true;return;}
    for(unsigned i=0;i<4;i++){s->anm[i]=p<J3DAnmTransform>(c->r[4+i]);s->weight[i]=i==0?1.f:0.f;}
}

static void fn_801BD23C(CPU*c){c->r[3]=DriverLoader::convAnmIDToKeepID(DriverLoader::AnmEnum(c->r[4]))>=0;}
static void fn_801C0368(CPU*c){
    // The 3DS loader has no GC ARAM DMA: admit only an actually resident or
    // loadable clip, preserving the original caller's routing and state writes.
    unsigned id=c->r[4];if(id>81||!frameOwner){frameFault=true;return;}
    auto&r=rig(frameOwner);if(!r.catalog){frameFault=true;return;}
    auto&cat=*r.catalog;
    if(id&&!cat.checked[id]){cat.checked[id]=1;cat.clip[id]=motion(r.index,id,r.kart&&r.kart->mKartNum==0);}
    if(id&&!cat.clip[id])frameFault=true;
    c->r[3]=0; // caller does not use a DMA buffer index in this path
}

// PAL DriverModel::InitMpaMtxCalc 801b59e4: Petey alone writes first X/Y
// translation samples of mouth_1 for each non-null authored bound BCA.
// On 3DS these arrays point *into immutable BE archive bytes*. Keep private
// per-motion storage for that actor, including shared-key alias effects.
static void ddPeteyMouth(CPU*c){
    if(!frameCtx||!frameOwner)return;
    auto*h=frameCtx;
    const int joint=h->mouth;
    if(joint<0){frameFault=true;return;}
    for(unsigned slot=5;slot<=8;slot++){
        u32 q=c->r[slot];if(!q)continue;
        unsigned bind=82;
        for(unsigned i=0;i<82;i++){
            if(h->adjust[i].motion==q){bind=i;break;}
            if(!h->adjust[i].motion){bind=i;break;}
        }
        if(bind>=82){frameFault=true;return;}
        auto&t=h->adjust[bind];
        if(t.motion)continue; // the two original stores are idempotent
        unsigned jc=rd<u16>(q+0x18),cnt=rd<u16>(q+0x1e);u32 keys=rd<u32>(q+0x20),tr=rd<u32>(q+0x14);
        if(unsigned(joint)>=jc||!cnt||!keys||!tr){frameFault=true;return;}
        const auto tab=p<const u8>(keys+36u*unsigned(joint));
        const unsigned x=unsigned(tab[10])*256+tab[11],y=unsigned(tab[22])*256+tab[23];
        if(x>=cnt||y>=cnt){frameFault=true;return;}
        u8*copy=new u8[cnt*4u];if(!copy){frameFault=true;return;}
        __builtin_memcpy(copy,p<void>(tr),cnt*4u);
        // Literal words checked against the retail DOL by the generator.
        const unsigned char xv[]={0xc1,0xb5,0xd7,0x0a},yv[]={0xc2,0xa2,0x19,0x9a};
        __builtin_memcpy(copy+4*x,xv,4);__builtin_memcpy(copy+4*y,yv,4);
        t.motion=q;t.original=tr;t.owned=copy;
        wr(q+0x14,p32(copy));
    }
}

static void fn_801BD1D4(CPU*c){
    auto &r=rig(frameCtx&&c->r[3]==p32(frameCtx->raw)?frameOwner:p<DriverModel>(c->r[3]));unsigned id=c->r[4];c->r[3]=0;
    if(id>=82||!r.catalog)return;auto &cat=*r.catalog;
    if(!cat.checked[id]){cat.checked[id]=1;cat.clip[id]=motion(r.index,id,r.kart&&r.kart->mKartNum==0);}
    c->r[3]=p32(cat.clip[id]);
}
static void fn_801BDCAC(CPU*c){c->r[3]=p32(DriverManager::ptr());}
static void fn_802B15A0(CPU*c){uint64_t a=p<KartCtrl>(c->r[3])->GetCarStatus(c->r[4]);c->r[3]=a>>32;c->r[4]=a;}
static void fn_800AA04C(CPU*c){PSMTXMultVec(p<float[4]>(c->r[3]),p<Vec>(c->r[4]),p<Vec>(c->r[5]));}
static void fn_800A9740(CPU*c){PSMTXCopy(p<float[4]>(c->r[3]),p<float[4]>(c->r[4]));}
static void fn_800A9988(CPU*c){PSMTXRotRad(p<float[4]>(c->r[3]),char(c->r[4]),float(c->f[1].d));}
static void fn_800A9774(CPU*c){PSMTXConcat(p<float[4]>(c->r[3]),p<float[4]>(c->r[4]),p<float[4]>(c->r[5]));}
static void fn_801842A0(CPU*c){c->r[3]=KartInfo::getDriverWeight(ECharID(c->r[3]));}
static const uint32_t tab8033DDC0[304]={0x1,0x2,0x10,0x11,0x12,0x0,0x34,0x37,0x3A,0x0,0x6,0x0,0x7,0x0,0xE,0x0,0xF,0x0,0x13,0x13,0x13,0x13,0x17,0x17,0x17,0x17,0x13,0x0,0x13,0x0,0x15,0x0,0x15,0x0,0x17,0x0,0x17,0x0,0x19,0x0,0x19,0x0,0x1B,0x0,0x1C,0x0,0x1D,0x0,0x1E,0x0,0x1F,0x0,0x20,0x0,0x21,0x0,0x22,0x0,0x23,0x0,0x24,0x25,0x26,0x0,0x27,0x0,0x28,0x0,0x29,0x0,0x2A,0x0,0x2B,0x0,0x2C,0x2C,0x2C,0x2C,0x2C,0x2C,0x2D,0x2D,0x2D,0x2D,0x2D,0x29,0x2E,0x0,0x2E,0x0,0x2E,0x0,0x2F,0x0,0x2F,0x0,0x2F,0x29,0x35,0x38,0x35,0x38,0x35,0x38,0x33,0x36,0x33,0x36,0x33,0x36,0x3B,0x0,0x3B,0x0,0x3B,0x0,0x39,0x0,0x39,0x0,0x39,0x0,0x3C,0x0,0x3D,0x0,0x15,0x0,0x15,0x0,0x48,0x0,0x49,0x0,0x47,0x0,0x48,0x0,0x30,0x31,0x34,0x37,0x24,0x25,0x32,0x0,0x3A,0x0,0x26,0x0,0x30,0x31,0x32,0x0,0x10,0x11,0x12,0x0,0x34,0x37,0x3A,0x0,0x34,0x37,0x34,0x37,0x3A,0x0,0x3A,0x0,0x1B,0x1C,0x1D,0x1E,0x1F,0x0,0x20,0x0,0x21,0x22,0x23,0x0,0x24,0x25,0x26,0x0,0x28,0x0,0x2A,0x0,0x2B,0x0,0x6,0x0,0x7,0x0,0x8,0x0,0x9,0x0,0xA,0x0,0xB,0x0,0xC,0x0,0xD,0x0,0xE,0xE,0xF,0x0,0x2C,0x2C,0x2D,0x2D,0x3C,0x0,0x3D,0x0,0x3E,0x3F,0x34,0x37,0x3A,0x0,0x35,0x38,0x33,0x36,0x3B,0x0,0x39,0x0,0x2C,0x2C,0x40,0x0,0x41,0x0,0x1,0x2,0x42,0x0,0x43,0x0,0x44,0x0,0x45,0x0,0x29,0x0,0x35,0x38,0x33,0x36,0x46,0x0,0x46,0x0,0x47,0x0,0x47,0x0,0x48,0x0,0x4A,0x0,0x4B,0x0,0x4C,0x0,0x35,0x38,0x33,0x36,0x3B,0x0,0x39,0x0,0x1B,0x0,0x1C,0x0,0x1D,0x0,0x1E,0x0,0x1F,0x0,0x20,0x0,0x4D,0x0,0x4E,0x0,0x4F,0x0,0x27,0x0,0x50,0x0,0x51,0x0};
static const uint32_t tab80359F4C[149]={0x801B6384,0x801B5CEC,0x801B5EBC,0x801B5CEC,0x801B5EBC,0x801B61C4,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B608C,0x801B608C,0x801B608C,0x801B608C,0x801B6124,0x801B6124,0x801B6124,0x801B6124,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B5CEC,0x801B5CEC,0x801B6384,0x801B5CEC,0x801B5CEC,0x801B6384,0x801B5EBC,0x801B5EBC,0x801B6384,0x801B5EBC,0x801B5EBC,0x801B6384,0x801B6384,0x801B6260,0x801B62F4,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B5CEC,0x801B5CEC,0x801B6384,0x801B5EBC,0x801B5EBC,0x801B6384,0x801B6384,0x801B5CEC,0x801B5EBC,0x801B5CEC,0x801B5EBC,0x801B5CEC,0x801B5CEC,0x801B5EBC,0x801B5EBC,0x801B5CEC,0x801B5CEC,0x801B5EBC,0x801B5EBC,0x801B5CEC,0x801B5EBC,0x801B5CEC,0x801B5EBC,0x801B6384,0x801B6384,0x801B6384,0x801B61C4,0x801B6384,0x801B61C4,0x801B6384,0x801B61C4,0x801B6384,0x801B61C4,0x801B6384,0x801B5CEC,0x801B5CEC,0x801B5CEC,0x801B5CEC,0x801B6384,0x801B6384,0x801B6384,0x801B5CEC,0x801B5EBC,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B5CEC,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B6384,0x801B5CEC,0x801B5CEC,0x801B5EBC,0x801B5EBC,0x801B5CEC,0x801B5CEC,0x801B5CEC,0x801B5CEC,0x801B5EBC,0x801B5EBC,0x801B5CEC,0x801B5CEC,0x801B5CEC};
static const uint32_t tab8035B230[148]={0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C8,0x801BF1C0,0x801BF1C0,0x801BF1C8,0x801BF1C0};
static const uint32_t tab8035B480[10]={0x801BF604,0x801BF60C,0x801BF60C,0x801BF604,0x801BF60C,0x801BF60C,0x801BF604,0x801BF60C,0x801BF60C,0x801BF604};
static const uint32_t tab8035B4A8[10]={0x801BF63C,0x801BF644,0x801BF644,0x801BF63C,0x801BF644,0x801BF644,0x801BF63C,0x801BF644,0x801BF644,0x801BF63C};
static const uint32_t tab8035B740[11]={0x801C50E0,0x801C5100,0x801C5120,0x801C5120,0x801C50E0,0x801C5120,0x801C5120,0x801C5120,0x801C50E0,0x801C5120,0x801C50E0};
static const uint32_t tab8035B714[11]={0x801C528C,0x801C52AC,0x801C52CC,0x801C52CC,0x801C528C,0x801C52CC,0x801C52CC,0x801C52CC,0x801C528C,0x801C52CC,0x801C528C};
static const uint32_t tab8035B6E8[11]={0x801C5440,0x801C5460,0x801C5480,0x801C5480,0x801C5440,0x801C5480,0x801C5480,0x801C5480,0x801C5440,0x801C5480,0x801C5440};
static const uint32_t tab8035B6A0[18]={0x801C5624,0x801C5634,0x801C55D8,0x801C5634,0x801C5634,0x801C5634,0x801C55D8,0x801C5634,0x801C5624,0x801C5634,0x801C55D8,0x801C5634,0x801C55D8,0x801C5600,0x801C5600,0x801C5634,0x801C5634,0x801C55EC};
static const uint32_t tab8035B8B4[11]={0x801C5C34,0x801C5C54,0x801C5C74,0x801C5C74,0x801C5C34,0x801C5C74,0x801C5C74,0x801C5C74,0x801C5C34,0x801C5C74,0x801C5C34};
static const uint32_t tab8035B888[11]={0x801C5D54,0x801C5D74,0x801C5D94,0x801C5D94,0x801C5D54,0x801C5D94,0x801C5D94,0x801C5D94,0x801C5D54,0x801C5D94,0x801C5D54};
static const uint32_t tab8035B85C[11]={0x801C5E74,0x801C5E94,0x801C5EB4,0x801C5EB4,0x801C5E74,0x801C5EB4,0x801C5EB4,0x801C5EB4,0x801C5E74,0x801C5EB4,0x801C5E74};
static const uint32_t tab8035B808[21]={0x801C604C,0x801C60D8,0x801C6084,0x801C5FDC,0x801C6068,0x801C5FC0,0x801C60BC,0x801C60F4,0x801C604C,0x801C5FF8,0x801C6084,0x801C5FDC,0x801C6068,0x801C5FC0,0x801C60A0,0x801C6014,0x801C6030,0x801C6030,0x801C6110,0x801C6110,0x801C612C};
static const uint32_t tab8035B7B4[21]={0x801C622C,0x801C62CC,0x801C626C,0x801C61AC,0x801C624C,0x801C618C,0x801C62AC,0x801C62EC,0x801C622C,0x801C61CC,0x801C626C,0x801C61AC,0x801C624C,0x801C618C,0x801C628C,0x801C61EC,0x801C620C,0x801C620C,0x801C630C,0x801C630C,0x801C632C};
static const uint32_t tab8035B76C[18]={0x801C649C,0x801C64AC,0x801C6450,0x801C64AC,0x801C64AC,0x801C64AC,0x801C6450,0x801C64AC,0x801C649C,0x801C64AC,0x801C6450,0x801C64AC,0x801C6450,0x801C6478,0x801C6478,0x801C64AC,0x801C64AC,0x801C6464};
static const uint32_t tab8035A1A0[130]={0x801B679C,0x801B67AC,0x801B679C,0x801B67AC,0x801B679C,0x801B67AC,0x801B679C,0x801B67AC,0x801B679C,0x801B67AC,0x801B679C,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B6770,0x801B6854,0x801B6780,0x801B67AC,0x801B6854,0x801B67AC,0x801B6770,0x801B6854,0x801B6780,0x801B67AC,0x801B6854,0x801B67AC,0x801B67AC,0x801B6854,0x801B6790,0x801B6790,0x801B6854,0x801B67AC,0x801B67AC,0x801B6854,0x801B6790,0x801B6790,0x801B6854,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B6770,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B6780,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B6790,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B67AC,0x801B6790,0x801B67AC,0x801B6790};
static const unsigned char tab803D8EF0[]={110,41,0};
static const uint32_t tab8035A868[32]={0x801B771C,0x801B84B4,0x801B771C,0x801B84B4,0x801B771C,0x801B84B4,0x801B771C,0x801B84B4,0x801B78C0,0x801B84B4,0x801B733C,0x801B741C,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B75EC,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7684,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7478,0x801B751C};
static const uint32_t tab8035A628[144]={0x801B7A80,0x801B8230,0x801B7F14,0x801B7A80,0x801B81FC,0x801B8140,0x801B81FC,0x801B8140,0x801B7DD8,0x801B7D1C,0x801B7DD8,0x801B7D1C,0x801B810C,0x801B8050,0x801B810C,0x801B8050,0x801B7A80,0x801B7A80,0x801B7A80,0x801B7A80,0x801B7F14,0x801B7F14,0x801B7A80,0x801B7A80,0x801B7F14,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7A80,0x801B7CE8,0x801B7A80,0x801B8264,0x801B84B4,0x801B7CB4,0x801B8264,0x801B84B4,0x801B7A80,0x801B8264,0x801B84B4,0x801B7CB4,0x801B8264,0x801B84B4,0x801B7A80,0x801B8264,0x801B84B4,0x801B7E0C,0x801B8264,0x801B84B4,0x801B7E0C,0x801B8264,0x801B84B4,0x801B7F48,0x801B8264,0x801B84B4,0x801B7F48,0x801B84B4,0x801B84B4,0x801B83B0,0x801B83E4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7A80,0x801B7A80,0x801B7F14,0x801B7F14,0x801B7A80,0x801B7F14,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7CE8,0x801B7A80,0x801B7A80,0x801B8230,0x801B7A80,0x801B8230,0x801B7A80,0x801B8230,0x801B7A80,0x801B8230,0x801B84B4,0x801B7A80,0x801B84B4,0x801B82D0,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7CB4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B8230,0x801B84B4,0x801B84B4,0x801B84B4,0x801B7A80,0x801B8344,0x801B8344,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B84B4,0x801B8418,0x801B84B4,0x801B844C,0x801B844C,0x801B844C,0x801B844C,0x801B7A80,0x801B7A80,0x801B7A80,0x801B7A80,0x801B7F14,0x801B7F14,0x801B7AB4,0x801B7BB4,0x801B7AB4};
static const uint32_t tab8035A4EC[79]={0x801B85A0,0x801B87E8,0x801B87E8,0x801B863C,0x801B86DC,0x801B87E8,0x801B85A0,0x801B87E8,0x801B87E8,0x801B863C,0x801B86DC,0x801B87E8,0x801B863C,0x801B87E8,0x801B87E8,0x801B8500,0x801B87E8,0x801B87E8,0x801B863C,0x801B87E8,0x801B87E8,0x801B8500,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B8764,0x801B87E8,0x801B87E8,0x801B8764,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B87E8,0x801B863C,0x801B8500,0x801B863C,0x801B8500};
static const uint32_t tab8035AA98[150]={0x801BA078,0x801BA078,0x801BA2AC,0x801BA078,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA078,0x801BA078,0x801BA078,0x801BA078,0x801BA078,0x801BA084,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA084,0x801BA078,0x801BA078,0x801BA078,0x801BA078,0x801BA078,0x801BA078,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA08C,0x801BA098,0x801BA098,0x801BA08C,0x801BA098,0x801BA098,0x801BA0A4,0x801BA0A4,0x801BA0C8,0x801BA0C8,0x801BA0D4,0x801BA0D4,0x801BA0E0,0x801BA0E0,0x801BA0E0,0x801BA0E0,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA104,0x801BA104,0x801BA110,0x801BA11C,0x801BA128,0x801BA140,0x801BA134,0x801BA140,0x801BA134,0x801BA140,0x801BA134,0x801BA140,0x801BA134,0x801BA14C,0x801BA158,0x801BA164,0x801BA164,0x801BA0EC,0x801BA0EC,0x801BA0F8,0x801BA17C,0x801BA21C,0x801BA228,0x801BA228,0x801BA228,0x801BA228,0x801BA170,0x801BA258,0x801BA258,0x801BA264,0x801BA134,0x801BA140,0x801BA270,0x801BA270,0x801BA27C,0x801BA288,0x801BA288,0x801BA294,0x801BA294,0x801BA294,0x801BA294,0x801BA294,0x801BA294,0x801BA294,0x801BA294,0x801BA2A0,0x801BA2A0,0x801BA2A0,0x801BA2A0,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA2AC,0x801BA110};
static const uint32_t tab8035B660[16]={0x801C4E3C,0x801C4E3C,0x801C4E3C,0x801C4E3C,0x801C4E44,0x801C4E44,0x801C4E44,0x801C4E3C,0x801C4E44,0x801C4E3C,0x801C4E44,0x801C4E44,0x801C4E44,0x801C4E44,0x801C4E44,0x801C4E3C};
static const uint32_t tab8035A3A8[81]={0x801B6B0C,0x801B6C7C,0x801B6C7C,0x801B6B0C,0x801B6C7C,0x801B6C7C,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6DD4,0x801B6B0C,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6D08,0x801B6DE8,0x801B6B0C,0x801B6B0C,0x801B6D08,0x801B6DE8,0x801B6DE8,0x801B6B0C,0x801B6B0C,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6B0C,0x801B6DE8,0x801B6B0C,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6DE8,0x801B6B0C};
static const uint32_t tab8035A8E8[108]={0x801B9888,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801B9888,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801BA038,0x801B9888,0x801B98FC,0x801B98FC,0x801B9888,0x801B98FC,0x801B98FC,0x801B9A14,0x801B9A14,0x801B9AEC,0x801B9AEC,0x801B9AEC,0x801B9AEC,0x801B9B7C,0x801B9B7C,0x801B9B7C,0x801B9B7C,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9CD4,0x801B9CD4,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9D94,0x801B9888,0x801B9D94,0x801B9888,0x801B9D94,0x801B9888,0x801B9D94,0x801B9888,0x801B9888,0x801B9E54,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9F14,0x801B9F14,0x801B9FA4,0x801B9FA4,0x801B9FA4,0x801B9FA4,0x801B9888,0x801B9888,0x801B9888,0x801B98A8,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9888,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9C14,0x801B9888,0x801B9888,0x801B9888,0x801B9888};
static const uint32_t tab8035ACF0[150]={0x801BA380,0x801BA380,0x801BA4A0,0x801BA380,0x801BA4A0,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BA4A0,0x801BBBD8,0x801BBBD8,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA380,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BA4A0,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BBBD8,0x801BA558,0x801BA558,0x801BA558,0x801BA558,0x801BA558,0x801BA558,0x801BA744,0x801BA744,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BAF14,0x801BAF14,0x801BAF14,0x801BAF14,0x801BAF14,0x801BAF14,0x801BA93C,0x801BA93C,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BB2D4,0x801BB9E0,0x801BB2D4,0x801BB9E0,0x801BB2D4,0x801BB9E0,0x801BB2D4,0x801BB9E0,0x801BA93C,0x801BB66C,0x801BA93C,0x801BA93C,0x801BAAC0,0x801BAAC0,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BAAC0,0x801BAAC0,0x801BA93C,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BA93C,0x801BA93C,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BA93C,0x801BA93C,0x801BA93C,0x801BA93C,0x801BABE4,0x801BABE4,0x801BABE4,0x801BABE4,0x801BABE4,0x801BABE4,0x801BAAC0,0x801BAAC0,0x801BAAC0,0x801BAAC0};
static void fn_801B5B9C(CPU*);
static void fn_801B5C8C(CPU*);
static void fn_801B6EDC(CPU*);
static void fn_801BEE30(CPU*);
static void fn_801BEE7C(CPU*);
static void fn_801BEEC8(CPU*);
static void fn_801BEF30(CPU*);
static void fn_801BEF98(CPU*);
static void fn_801BEFE4(CPU*);
static void fn_801BF010(CPU*);
static void fn_801BF124(CPU*);
static void fn_801BF19C(CPU*);
static void fn_801BF2C8(CPU*);
static void fn_801BF51C(CPU*);
static void fn_801BF5DC(CPU*);
static void fn_801BF614(CPU*);
static void fn_801BF64C(CPU*);
static void fn_801BF6F4(CPU*);
static void fn_801BF828(CPU*);
static void fn_801BFB90(CPU*);
static void fn_801BFBE8(CPU*);
static void fn_801BFCA4(CPU*);
static void fn_801BFEBC(CPU*);
static void fn_801BFF68(CPU*);
static void fn_801C4C90(CPU*);
static void fn_801C4CFC(CPU*);
static void fn_801C4D1C(CPU*);
static void fn_801BF204(CPU*);
static void fn_801BF354(CPU*);
static void fn_801BF3EC(CPU*);
static void fn_801BF448(CPU*);
static void fn_801BF9E8(CPU*);
static void fn_801BFA9C(CPU*);
static void fn_801BFF90(CPU*);
static void fn_801C4F58(CPU*);
static void fn_801C4FB8(CPU*);
static void fn_801C5694(CPU*);
static void fn_801C5834(CPU*);
static void fn_801BE120(CPU*);
static void fn_801BE4C4(CPU*);
static void fn_801BE5C0(CPU*);
static void fn_801BE8F8(CPU*);
static void fn_801BE91C(CPU*);
static void fn_801BE3B8(CPU*);
static void fn_801B66D8(CPU*);
static void fn_801B7000(CPU*);
static void fn_801BA04C(CPU*);
static void fn_801BFF44(CPU*);
static void fn_801BFB0C(CPU*);
static void fn_801BFE70(CPU*);
static void fn_801BF9BC(CPU*);
static void fn_801C4E10(CPU*);
static void fn_801B4F10(CPU*);
static void fn_801B687C(CPU*);
static void fn_801BDE7C(CPU*);
static void fn_801CBF10(CPU*);
static void fn_801CBF20(CPU*);
static void fn_801CBEF8(CPU*);
static void fn_801CBF04(CPU*);
static void fn_801B6888(CPU*);
static void fn_801BE334(CPU*);
static void fn_801BE378(CPU*);
static void fn_801B8804(CPU*);
static void fn_801B97E0(CPU*);
static void fn_801B91C8(CPU*);
static void fn_801C0574(CPU*);
static void fn_801B59E4(CPU*);
static void fn_801BA2C0(CPU*);
static void fn_801B8C78(CPU*);
static void fn_801C0648(CPU*);
static void fn_801C066C(CPU*);
static void fn_801C4C6C(CPU*);
// Private CPU instances only, both discarded after the control sample.
// Keep the original double-to-single rounding sites and signed-zero bias.
template<bool passenger> static inline __attribute__((always_inline))
void steeringPair133(CPU*c,u32 d,double input,unsigned off){
    for(unsigned j=0;j<2;j++){
        const u32 id=tab8033DDC0[off+j];
        ST32(d+616,id);
        c->r[3]=d; c->r[4]=id; fn_801BD1D4(c);
        if(!c->r[3])continue;
        union{uint64_t u;double v;} bias;
        bias.u=0x4330000000000000ull|(u32(LDS16(c->r[3]+6))^0x80000000u);
        const double frames=float(bias.v-0x1.000008p+52);
        const double half=float(0.5*frames);
        const double target=float(fma(input,half,half));
        const u32 pos=d+288+4*id;
        double out=target;
        if constexpr(passenger){
            const double cur=LDF32(pos);
            const bool down=cur>target;
            const double distance=float(down?cur-target:target-cur);
            const double step=float(frames/10.0);
            if(distance>step)out=float(down?cur-step:cur+step);
        }
        STF32(pos,out);
    }
}
static void fn_801B5B9C(CPU* c) {
    const u32 d=c->r[3],st=LD32(d+168);
    if(st==0||(st>=9&&st<=12)||st==120)steeringPair133<false>(c,d,c->f[1].d,0);
}
static void fn_801B5C8C(CPU* c) {
// setTandemAnm invokes only with a fresh, discarded CPU + private stack.
// Keep nested stack depth, materialize conversion words locally, reuse
// the checked non-null clip until the next id in the same control loop.
uint32_t word131_8,word131_12;
c->r[1]-=64;
c->r[0]=c->lr;
c->f[31].u = c->f[1].u;
c->r[29] = c->r[3];
c->f[30].u = c->f[2].u;
c->lr = 0x801B5CBCu; fn_801BEE30(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B5CC8; }
{ uint32_t ea = (c->r[29] + (uint32_t)176); STF32(ea, c->f[30].d); } 
L_801B5CC8:
c->r[4] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPU(c->r[4], 0x94u);
if ((CRB(1))) { goto L_801B6384; }
;
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab80359F4C);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B5CECu: goto L_801B5CEC; case 0x801B5EBCu: goto L_801B5EBC; case 0x801B608Cu: goto L_801B608C; case 0x801B6124u: goto L_801B6124; case 0x801B61C4u: goto L_801B61C4; case 0x801B6260u: goto L_801B6260; case 0x801B62F4u: goto L_801B62F4; case 0x801B6384u: goto L_801B6384; default: return; }
L_801B5CEC:
 steeringPair133<true>(c,c->r[29],c->f[31].d,6);
 goto L_801B6384;
L_801B5EBC:
 steeringPair133<true>(c,c->r[29],c->f[31].d,8);
 goto L_801B6384;

L_801B608C:
c->r[0] = LD32((c->r[29] + (uint32_t)1280));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(2))) { goto L_801B6384; }
;
c->r[31] = 0x0u;
c->r[28]=p32(tab8033DDC0);
c->r[30] = 0x0u;
L_801B60A8:
{ uint32_t x = c->r[28], y = c->r[30], r = x + y; c->r[4] = r; }
c->r[3] = c->r[29];
c->r[0] = LD32((c->r[4] + (uint32_t)24));
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B60C0u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B6110; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B60D4u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[4] ^ 0x80000000u;
word131_8 = c->r[3]; 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000080000000p+52;
word131_12 = c->r[4]; 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].u = (uint64_t(word131_8)<<32)|word131_12;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[0].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B6110:
c->r[31] = c->r[31] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 2);
if ((CRB(0))) {  goto L_801B60A8; }
goto L_801B6384;
L_801B6124:
c->r[4] = LD32((c->r[29] + (uint32_t)1280));
c->r[3] = c->r[29];
c->lr = 0x801B6130u; fn_801BF51C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B6384; }
;
c->r[31] = 0x0u;
c->r[28]=p32(tab8033DDC0);
c->r[30] = 0x0u;
L_801B6148:
{ uint32_t x = c->r[28], y = c->r[30], r = x + y; c->r[4] = r; }
c->r[3] = c->r[29];
c->r[0] = LD32((c->r[4] + (uint32_t)32));
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B6160u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B61B0; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B6174u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[4] ^ 0x80000000u;
word131_8 = c->r[3]; 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000080000000p+52;
word131_12 = c->r[4]; 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].u = (uint64_t(word131_8)<<32)|word131_12;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[0].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B61B0:
c->r[31] = c->r[31] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 2);
if ((CRB(0))) {  goto L_801B6148; }
goto L_801B6384;
L_801B61C4:
c->r[3] = c->r[29];
c->lr = 0x801B61CCu; fn_801BF6F4(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B6384; }
;
c->r[31] = 0x0u;
c->r[28]=p32(tab8033DDC0);
c->r[30] = 0x0u;
L_801B61E4:
{ uint32_t x = c->r[28], y = c->r[30], r = x + y; c->r[4] = r; }
c->r[3] = c->r[29];
c->r[0] = LD32((c->r[4] + (uint32_t)24));
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B61FCu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B624C; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B6210u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[4] ^ 0x80000000u;
word131_8 = c->r[3]; 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000080000000p+52;
word131_12 = c->r[4]; 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].u = (uint64_t(word131_8)<<32)|word131_12;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[0].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B624C:
c->r[31] = c->r[31] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 2);
if ((CRB(0))) {  goto L_801B61E4; }
goto L_801B6384;
L_801B6260:
;
c->r[4] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[0]=p32(tab8033DDC0);
c->r[28] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[31] = r; }
c->r[30] = 0x0u;
L_801B6278:
c->r[0] = LD32((c->r[31] + c->r[30]));
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B628Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B62E0; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B62A0u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[4] ^ 0x80000000u;
word131_8 = c->r[3]; 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
word131_12 = c->r[4]; 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[1].u = (uint64_t(word131_8)<<32)|word131_12;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[0].d, c->f[1].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B62E0:
c->r[28] = c->r[28] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[28], 2);
if ((CRB(0))) {  goto L_801B6278; }
goto L_801B6384;
L_801B62F4:
;
c->r[4] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[0]=p32(tab8033DDC0);
c->r[28] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[31] = r; }
c->r[30] = 0x0u;
L_801B630C:
c->r[0] = LD32((c->r[31] + c->r[30]));
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B6320u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B6374; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B6334u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[4] ^ 0x80000000u;
word131_8 = c->r[3]; 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
word131_12 = c->r[4]; 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[1].u = (uint64_t(word131_8)<<32)|word131_12;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[0].d, c->f[1].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B6374:
c->r[28] = c->r[28] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[28], 2);
if ((CRB(0))) {  goto L_801B630C; }
L_801B6384:
c->r[3] = c->r[29];
c->lr = 0x801B638Cu; fn_801BFEBC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B63B4; }
c->r[3] = c->r[29];
c->lr = 0x801B639Cu; fn_801BF614(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B63B4; }
c->r[3] = c->r[29];
c->lr = 0x801B63ACu; fn_801BF124(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B652C; }
L_801B63B4:
c->r[3] = c->r[29];
c->lr = 0x801B63BCu; fn_801BF2C8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B652C; }
c->r[3] = c->r[29];
c->lr = 0x801B63CCu; fn_801BFB90(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B652C; }
c->r[3] = c->r[29];
c->lr = 0x801B63DCu; fn_801BF828(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B652C; }
c->r[3] = c->r[29];
c->lr = 0x801B63ECu; fn_801BF19C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B6490; }
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B6404u; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B6440; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 51);
if ((CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->r[4] = 0x88u;
c->lr = 0x801B643Cu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B6440:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B6450u; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B652C; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 54);
if ((CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->r[4] = 0x89u;
c->lr = 0x801B648Cu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B6490:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B64A0u; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B64DC; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 57);
if ((CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->r[4] = 0x8Au;
c->lr = 0x801B64D8u; fn_801B6EDC(c);
goto L_801B66B4;
L_801B64DC:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B64ECu; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B652C; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 60);
if ((CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->r[4] = 0x8Bu;
c->lr = 0x801B6528u; fn_801B6EDC(c);
goto L_801B66B4;
L_801B652C:
c->r[3] = c->r[29];
c->lr = 0x801B6534u; fn_801BF5DC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B6610; }
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B654Cu; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_801B6610; }
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B657Cu; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_801B6610; }
c->r[3] = c->r[29];
c->lr = 0x801B65A8u; fn_801BF19C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B65E0; }
c->r[3] = c->r[29];
c->lr = 0x801B65B8u; fn_801BF64C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B65D0; }
c->r[3] = c->r[29];
c->r[4] = 0x33u;
c->lr = 0x801B65CCu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B65D0:
c->r[3] = c->r[29];
c->r[4] = 0x36u;
c->lr = 0x801B65DCu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B65E0:
c->r[3] = c->r[29];
c->lr = 0x801B65E8u; fn_801BF64C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B6600; }
c->r[3] = c->r[29];
c->r[4] = 0x39u;
c->lr = 0x801B65FCu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B6600:
c->r[3] = c->r[29];
c->r[4] = 0x3Cu;
c->lr = 0x801B660Cu; fn_801B6EDC(c);
goto L_801B66B4;
L_801B6610:
c->r[4] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[4], 5);
if ((!CRB(0))) { goto L_801B6630; }
c->cr[0] = CMPS((int32_t)c->r[4], 3);
if ((!CRB(0))) { goto L_801B6644; }
c->cr[0] = CMPS((int32_t)c->r[4], 1);
if ((!CRB(0))) { goto L_801B667C; }
goto L_801B66B4;
L_801B6630:
c->cr[0] = CMPS((int32_t)c->r[4], 79);
if ((!CRB(0))) { goto L_801B66B4; }
c->cr[0] = CMPS((int32_t)c->r[4], 77);
if ((!CRB(0))) { goto L_801B667C; }
goto L_801B66B4;
L_801B6644:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((!CRB(2))) { goto L_801B666C; }
c->r[0] = LD8((c->r[29] + (uint32_t)188));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->r[4] = c->r[4] + (uint32_t)74;
c->lr = 0x801B6668u; fn_801B6EDC(c);
goto L_801B66B4;
L_801B666C:
c->lr = 0x801B6670u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)36));
ST8((c->r[29] + (uint32_t)188), c->r[0]); 
goto L_801B66B4;
L_801B667C:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((CRB(2))) { goto L_801B66B4; }
c->r[3] = c->r[29];
c->lr = 0x801B6690u; fn_801BF19C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B66A8; }
c->r[3] = c->r[29];
c->r[4] = 0x4Fu;
c->lr = 0x801B66A4u; fn_801B6EDC(c);
goto L_801B66B4;
L_801B66A8:
c->r[3] = c->r[29];
c->r[4] = 0x50u;
c->lr = 0x801B66B4u; fn_801B6EDC(c);
L_801B66B4:
RET();
}
static void fn_801B6EDC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[4];
c->r[30] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[31]);
if ((CRB(2))) { goto L_801B6FEC; }
c->lr = 0x801B6F04u; fn_801BFF68(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B6FEC; }
c->r[0] = LD32((c->r[30] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B6FEC; }
c->r[0] = LD32((c->r[30] + (uint32_t)200));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801B6F3C; }
c->cr[0] = CMPS((int32_t)c->r[31], 110);
if ((!CRB(0))) { goto L_801B6F3C; }
c->cr[0] = CMPS((int32_t)c->r[31], 108);
if ((!CRB(0))) { goto L_801B6FEC; }
goto L_801B6F3C;
goto L_801B6FEC;
L_801B6F3C:
c->r[0] = 0x2u;
c->r[3] = c->r[30];
ST32((c->r[30] + (uint32_t)200), c->r[0]); 
c->r[4] = c->r[31];
c->lr = 0x801B6F50u; fn_801C4C90(c);
c->r[0] = LD8((c->r[30] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B6FE0; }
c->cr[0] = CMPS((int32_t)c->r[31], 72);
if ((CRB(2))) { goto L_801B6FC8; }
if ((!CRB(0))) { goto L_801B6F74; }
c->cr[0] = CMPS((int32_t)c->r[31], 70);
if ((!CRB(0))) { goto L_801B6F7C; }
goto L_801B6FC8;
L_801B6F74:
c->cr[0] = CMPS((int32_t)c->r[31], 75);
if ((!CRB(0))) { goto L_801B6FC8; }
L_801B6F7C:
c->r[0] = LD32((c->r[30] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 72);
if ((CRB(2))) { goto L_801B6FAC; }
if ((!CRB(0))) { goto L_801B6F98; }
c->cr[0] = CMPS((int32_t)c->r[0], 69);
if ((CRB(2))) { goto L_801B6FAC; }
goto L_801B6FBC;
L_801B6F98:
c->cr[0] = CMPS((int32_t)c->r[0], 77);
if ((!CRB(0))) { goto L_801B6FBC; }
c->cr[0] = CMPS((int32_t)c->r[0], 75);
if ((!CRB(0))) { goto L_801B6FAC; }
goto L_801B6FBC;
L_801B6FAC:
c->r[0] = LD32((c->r[30] + (uint32_t)168));
ST32((c->r[30] + (uint32_t)1276), c->r[0]); 
ST32((c->r[30] + (uint32_t)168), c->r[31]); 
goto L_801B6FEC;
L_801B6FBC:
ST32((c->r[30] + (uint32_t)1276), c->r[31]); 
ST32((c->r[30] + (uint32_t)168), c->r[31]); 
goto L_801B6FEC;
L_801B6FC8:
c->r[0] = LD32((c->r[30] + (uint32_t)168));
ST32((c->r[30] + (uint32_t)1276), c->r[0]); 
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
ST32((c->r[30] + (uint32_t)1292), c->r[0]); 
ST32((c->r[30] + (uint32_t)168), c->r[31]); 
goto L_801B6FEC;
L_801B6FE0:
ST32((c->r[30] + (uint32_t)168), c->r[31]); 
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)200), c->r[0]); 
L_801B6FEC:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BEE30(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x801BEE48u; fn_801BEE7C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801BEE58; }
c->r[3] = 0x1u;
goto L_801BEE68;
L_801BEE58:
c->r[3] = c->r[31];
c->lr = 0x801BEE60u; fn_801BEF98(c);
{ uint64_t t = (uint64_t)c->r[3] + (uint32_t)-1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = (uint32_t)~c->r[0], y = c->r[3]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
L_801BEE68:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BEE7C(CPU* c) {
 // Same signed branches as EEC8/EF30, including final comparison and carry.
 const u32 sp133=c->r[1]-16,actor133=c->r[3];
 if(!(sp133&3u)&&sp133>=0x100000u&&sp133<=0x7fffffe8u){
    u32*w=p<u32>(sp133);w[0]=c->r[1];w[5]=c->lr;w[3]=c->r[31];
    const int st=int(LD32(actor133+168));
    if(st==6||st==97||st==99||st==101||st==103||st==121){
        c->r[3]=1;c->cr[0]=CMPS(1,0);
    }else{
        const bool yes=st==5||st==96||st==98||st==100||st==102||st==122;
        c->r[3]=yes;c->xer_ca=yes;
        const int last=st<96?5:st==96?96:st<99?98:st==99?99:st<102?101:st==102?102:122;
        c->cr[0]=CMPS(st,last);
    }
    c->r[0]=c->lr;return;
 }

{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x801BEE94u; fn_801BEEC8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801BEEA4; }
c->r[3] = 0x1u;
goto L_801BEEB4;
L_801BEEA4:
c->r[3] = c->r[31];
c->lr = 0x801BEEACu; fn_801BEF30(c);
{ uint64_t t = (uint64_t)c->r[3] + (uint32_t)-1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = (uint32_t)~c->r[0], y = c->r[3]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
L_801BEEB4:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BEEC8(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 100);
if ((CRB(2))) { goto L_801BEF28; }
if ((!CRB(0))) { goto L_801BEEFC; }
c->cr[0] = CMPS((int32_t)c->r[0], 97);
if ((CRB(2))) { goto L_801BEF20; }
if ((!CRB(0))) { goto L_801BEEF0; }
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((CRB(2))) { goto L_801BEF20; }
goto L_801BEF28;
L_801BEEF0:
c->cr[0] = CMPS((int32_t)c->r[0], 99);
if ((!CRB(0))) { goto L_801BEF20; }
goto L_801BEF28;
L_801BEEFC:
c->cr[0] = CMPS((int32_t)c->r[0], 103);
if ((CRB(2))) { goto L_801BEF20; }
if ((!CRB(0))) { goto L_801BEF14; }
c->cr[0] = CMPS((int32_t)c->r[0], 102);
if ((!CRB(0))) { goto L_801BEF28; }
goto L_801BEF20;
L_801BEF14:
c->cr[0] = CMPS((int32_t)c->r[0], 121);
if ((CRB(2))) { goto L_801BEF20; }
goto L_801BEF28;
L_801BEF20:
c->r[3] = 0x1u;
RET();
L_801BEF28:
c->r[3] = 0x0u;
RET();
}
static void fn_801BEF30(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 99);
if ((CRB(2))) { goto L_801BEF90; }
if ((!CRB(0))) { goto L_801BEF64; }
c->cr[0] = CMPS((int32_t)c->r[0], 96);
if ((CRB(2))) { goto L_801BEF88; }
if ((!CRB(0))) { goto L_801BEF58; }
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((CRB(2))) { goto L_801BEF88; }
goto L_801BEF90;
L_801BEF58:
c->cr[0] = CMPS((int32_t)c->r[0], 98);
if ((!CRB(0))) { goto L_801BEF88; }
goto L_801BEF90;
L_801BEF64:
c->cr[0] = CMPS((int32_t)c->r[0], 102);
if ((CRB(2))) { goto L_801BEF88; }
if ((!CRB(0))) { goto L_801BEF7C; }
c->cr[0] = CMPS((int32_t)c->r[0], 101);
if ((!CRB(0))) { goto L_801BEF90; }
goto L_801BEF88;
L_801BEF7C:
c->cr[0] = CMPS((int32_t)c->r[0], 122);
if ((CRB(2))) { goto L_801BEF88; }
goto L_801BEF90;
L_801BEF88:
c->r[3] = 0x1u;
RET();
L_801BEF90:
c->r[3] = 0x0u;
RET();
}
static void fn_801BEF98(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x801BEFB0u; fn_801BEFE4(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801BEFC0; }
c->r[3] = 0x1u;
goto L_801BEFD0;
L_801BEFC0:
c->r[3] = c->r[31];
c->lr = 0x801BEFC8u; fn_801BF010(c);
{ uint64_t t = (uint64_t)c->r[3] + (uint32_t)-1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = (uint32_t)~c->r[0], y = c->r[3]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
L_801BEFD0:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BEFE4(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 104);
if ((CRB(2))) { goto L_801BF000; }
if ((!CRB(0))) { goto L_801BF008; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((CRB(2))) { goto L_801BF000; }
goto L_801BF008;
L_801BF000:
c->r[3] = 0x1u;
RET();
L_801BF008:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF010(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 105);
if ((CRB(2))) { goto L_801BF02C; }
if ((!CRB(0))) { goto L_801BF034; }
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((CRB(2))) { goto L_801BF02C; }
goto L_801BF034;
L_801BF02C:
c->r[3] = 0x1u;
RET();
L_801BF034:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF124(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 91);
if ((!CRB(0))) { goto L_801BF144; }
c->cr[0] = CMPS((int32_t)c->r[0], 32);
if ((!CRB(0))) { goto L_801BF154; }
c->cr[0] = CMPS((int32_t)c->r[0], 30);
if ((!CRB(0))) { goto L_801BF14C; }
goto L_801BF154;
L_801BF144:
c->cr[0] = CMPS((int32_t)c->r[0], 93);
if ((!CRB(0))) { goto L_801BF154; }
L_801BF14C:
c->r[3] = 0x1u;
RET();
L_801BF154:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF19C(CPU* c) {
c->r[4] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPU(c->r[4], 0x93u);
if ((CRB(1))) { goto L_801BF1C8; }
;
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B230);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801BF1C0u: goto L_801BF1C0; case 0x801BF1C8u: goto L_801BF1C8; default: return; }
L_801BF1C0:
c->r[3] = 0x1u;
RET();
L_801BF1C8:
c->cr[0] = CMPS((int32_t)c->r[4], 104);
if ((CRB(2))) { goto L_801BF1E0; }
if ((!CRB(0))) { goto L_801BF1E8; }
c->cr[0] = CMPS((int32_t)c->r[4], 7);
if ((CRB(2))) { goto L_801BF1E0; }
goto L_801BF1E8;
L_801BF1E0:
c->r[0] = 0x1u;
goto L_801BF1EC;
L_801BF1E8:
c->r[0] = 0x0u;
L_801BF1EC:
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BF1FC; }
c->r[3] = 0x1u;
RET();
L_801BF1FC:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF2C8(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)220));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BF2DC; }
c->r[3] = 0x1u;
RET();
L_801BF2DC:
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((CRB(2))) { goto L_801BF32C; }
if ((!CRB(0))) { goto L_801BF314; }
c->cr[0] = CMPS((int32_t)c->r[0], 106);
if ((!CRB(0))) { goto L_801BF308; }
c->cr[0] = CMPS((int32_t)c->r[0], 49);
if ((!CRB(0))) { goto L_801BF34C; }
c->cr[0] = CMPS((int32_t)c->r[0], 37);
if ((!CRB(0))) { goto L_801BF32C; }
goto L_801BF34C;
L_801BF308:
c->cr[0] = CMPS((int32_t)c->r[0], 108);
if ((!CRB(0))) { goto L_801BF34C; }
goto L_801BF32C;
L_801BF314:
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((CRB(2))) { goto L_801BF32C; }
if ((!CRB(0))) { goto L_801BF34C; }
c->cr[0] = CMPS((int32_t)c->r[0], 112);
if ((!CRB(0))) { goto L_801BF34C; }
goto L_801BF334;
L_801BF32C:
c->r[3] = 0x1u;
RET();
L_801BF334:
c->r[0] = LD32((c->r[3] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((CRB(2))) { goto L_801BF344; }
goto L_801BF34C;
L_801BF344:
c->r[3] = 0x1u;
RET();
L_801BF34C:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF51C(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 136);
if ((!CRB(0))) { goto L_801BF538; }
c->cr[0] = CMPS((int32_t)c->r[4], 61);
if ((!CRB(0))) { goto L_801BF548; }
c->cr[0] = CMPS((int32_t)c->r[4], 49);
if ((!CRB(0))) { goto L_801BF540; }
goto L_801BF548;
L_801BF538:
c->cr[0] = CMPS((int32_t)c->r[4], 140);
if ((!CRB(0))) { goto L_801BF548; }
L_801BF540:
c->r[3] = 0x1u;
RET();
L_801BF548:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF5DC(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)168));
c->r[0] = c->r[3] + (uint32_t)-50;
c->cr[0] = CMPU(c->r[0], 0x9u);
if ((CRB(1))) { goto L_801BF60C; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B480);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801BF604u: goto L_801BF604; case 0x801BF60Cu: goto L_801BF60C; default: return; }
L_801BF604:
c->r[3] = 0x1u;
RET();
L_801BF60C:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF614(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)168));
c->r[0] = c->r[3] + (uint32_t)-51;
c->cr[0] = CMPU(c->r[0], 0x9u);
if ((CRB(1))) { goto L_801BF644; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B4A8);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801BF63Cu: goto L_801BF63C; case 0x801BF644u: goto L_801BF644; default: return; }
L_801BF63C:
c->r[3] = 0x1u;
RET();
L_801BF644:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF64C(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 136);
if ((CRB(2))) { goto L_801BF690; }
if ((!CRB(0))) { goto L_801BF684; }
c->cr[0] = CMPS((int32_t)c->r[0], 55);
if ((!CRB(0))) { goto L_801BF678; }
c->cr[0] = CMPS((int32_t)c->r[0], 52);
if ((!CRB(0))) { goto L_801BF698; }
c->cr[0] = CMPS((int32_t)c->r[0], 49);
if ((!CRB(0))) { goto L_801BF690; }
goto L_801BF698;
L_801BF678:
c->cr[0] = CMPS((int32_t)c->r[0], 58);
if ((!CRB(0))) { goto L_801BF698; }
goto L_801BF690;
L_801BF684:
c->cr[0] = CMPS((int32_t)c->r[0], 138);
if ((CRB(2))) { goto L_801BF690; }
goto L_801BF698;
L_801BF690:
c->r[3] = 0x1u;
RET();
L_801BF698:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF6F4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = 0x0u;
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 96);
if ((!CRB(0))) { goto L_801BF728; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_801BF798; }
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(0))) { goto L_801BF730; }
goto L_801BF798;
L_801BF728:
c->cr[0] = CMPS((int32_t)c->r[0], 104);
if ((!CRB(0))) { goto L_801BF798; }
L_801BF730:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[3] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BF798; }
c->lr = 0x801BF754u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BF798; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[31] = LDS16((c->r[3] + (uint32_t)6));
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[29] = LD32((c->r[1] + (uint32_t)12));
c->lr = 0x801BF77Cu; fn_801BDCAC(c);
c->lr = 0x801BF780u; fn_801BDCAC(c);
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->r[0] = LD8((c->r[3] + (uint32_t)69));
{ uint32_t x = ~c->r[4], y = c->r[31], r = y - c->r[4]; c->r[3] = r; }
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801BF798; }
c->r[30] = 0x1u;
L_801BF798:
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801BF828(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((CRB(2))) { goto L_801BF89C; }
if ((!CRB(0))) { goto L_801BF858; }
c->cr[0] = CMPS((int32_t)c->r[0], 63);
if ((!CRB(0))) { goto L_801BF84C; }
c->cr[0] = CMPS((int32_t)c->r[0], 61);
if ((!CRB(0))) { goto L_801BF864; }
goto L_801BF89C;
L_801BF84C:
c->cr[0] = CMPS((int32_t)c->r[0], 108);
if ((!CRB(0))) { goto L_801BF864; }
goto L_801BF89C;
L_801BF858:
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((!CRB(0))) { goto L_801BF89C; }
goto L_801BF86C;
L_801BF864:
c->r[3] = 0x1u;
RET();
L_801BF86C:
c->r[0] = LD32((c->r[3] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 108);
if ((!CRB(0))) { goto L_801BF88C; }
c->cr[0] = CMPS((int32_t)c->r[0], 63);
if ((!CRB(0))) { goto L_801BF89C; }
c->cr[0] = CMPS((int32_t)c->r[0], 61);
if ((!CRB(0))) { goto L_801BF894; }
goto L_801BF89C;
L_801BF88C:
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((!CRB(0))) { goto L_801BF89C; }
L_801BF894:
c->r[3] = 0x1u;
RET();
L_801BF89C:
c->r[3] = 0x0u;
RET();
}
static void fn_801BFB90(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 130);
if ((CRB(2))) { goto L_801BFBD4; }
if ((!CRB(0))) { goto L_801BFBB8; }
c->cr[0] = CMPS((int32_t)c->r[0], 129);
if ((!CRB(0))) { goto L_801BFBC4; }
goto L_801BFBD4;
L_801BFBB8:
c->cr[0] = CMPS((int32_t)c->r[0], 132);
if ((!CRB(0))) { goto L_801BFBD4; }
goto L_801BFBCC;
L_801BFBC4:
c->lr = 0x801BFBC8u; fn_801BFCA4(c);
goto L_801BFBD8;
L_801BFBCC:
c->lr = 0x801BFBD0u; fn_801BFBE8(c);
goto L_801BFBD8;
L_801BFBD4:
c->r[3] = 0x0u;
L_801BFBD8:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BFBE8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 131);
if ((CRB(2))) { goto L_801BFC0C; }
goto L_801BFC8C;
L_801BFC0C:
c->lr = 0x801BFC10u; fn_801BDCAC(c);
c->r[0] = LD16((c->r[3] + (uint32_t)2104));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801BFC38; }
c->lr = 0x801BFC20u; fn_801BDCAC(c);
c->r[4] = LDS16((c->r[31] + (uint32_t)196));
c->r[0] = LDS16((c->r[3] + (uint32_t)2106));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_801BFC84; }
c->r[3] = 0x2u;
goto L_801BFC90;
L_801BFC38:
c->r[5] = LDS16((c->r[31] + (uint32_t)196));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[31] + (uint32_t)144));
;
c->r[5] = c->r[5] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
c->r[3]=p32(DriverData::msDriverData[0].data);
ST32((c->r[1] + (uint32_t)12), c->r[5]); 
c->f[2].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)336); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801BFC84; }
c->r[3] = 0x2u;
goto L_801BFC90;
L_801BFC84:
c->r[3] = 0x1u;
goto L_801BFC90;
L_801BFC8C:
c->r[3] = 0x0u;
L_801BFC90:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801BFCA4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 129);
if ((CRB(2))) { goto L_801BFCC8; }
goto L_801BFD48;
L_801BFCC8:
c->lr = 0x801BFCCCu; fn_801BDCAC(c);
c->r[0] = LD16((c->r[3] + (uint32_t)2104));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801BFCF4; }
c->lr = 0x801BFCDCu; fn_801BDCAC(c);
c->r[4] = LDS16((c->r[31] + (uint32_t)196));
c->r[0] = LDS16((c->r[3] + (uint32_t)2108));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_801BFD40; }
c->r[3] = 0x2u;
goto L_801BFD4C;
L_801BFCF4:
c->r[5] = LDS16((c->r[31] + (uint32_t)196));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[31] + (uint32_t)144));
;
c->r[5] = c->r[5] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
c->r[3]=p32(DriverData::msDriverData[0].data);
ST32((c->r[1] + (uint32_t)12), c->r[5]); 
c->f[2].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)340); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801BFD40; }
c->r[3] = 0x2u;
goto L_801BFD4C;
L_801BFD40:
c->r[3] = 0x1u;
goto L_801BFD4C;
L_801BFD48:
c->r[3] = 0x0u;
L_801BFD4C:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801BFEBC(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 85);
if ((!CRB(0))) { goto L_801BFEE8; }
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(0))) { goto L_801BFEDC; }
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801BFEFC; }
goto L_801BFF04;
L_801BFEDC:
c->cr[0] = CMPS((int32_t)c->r[0], 79);
if ((!CRB(0))) { goto L_801BFEFC; }
goto L_801BFF04;
L_801BFEE8:
c->cr[0] = CMPS((int32_t)c->r[0], 113);
if ((!CRB(0))) { goto L_801BFF04; }
c->cr[0] = CMPS((int32_t)c->r[0], 111);
if ((!CRB(0))) { goto L_801BFEFC; }
goto L_801BFF04;
L_801BFEFC:
c->r[3] = 0x1u;
RET();
L_801BFF04:
c->r[3] = 0x0u;
RET();
}
static void fn_801BFF68(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 69);
if ((!CRB(0))) { goto L_801BFF88; }
c->cr[0] = CMPS((int32_t)c->r[0], 65);
if ((!CRB(0))) { goto L_801BFF80; }
goto L_801BFF88;
L_801BFF80:
c->r[3] = 0x1u;
RET();
L_801BFF88:
c->r[3] = 0x0u;
RET();
}
static void fn_801C4C90(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = 0x2u;
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
c->r[4] = 0x0u;
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_801C4CB8:
c->r[0] = c->r[4] + (uint32_t)172;
c->r[4] = c->r[4] + (uint32_t)1;
ST8((c->r[30] + c->r[0]), c->r[3]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_801C4CB8; }
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->lr = 0x801C4CD4u; fn_801C4CFC(c);
ST8((c->r[30] + (uint32_t)172), c->r[3]); 
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->lr = 0x801C4CE4u; fn_801C4D1C(c);
ST8((c->r[30] + (uint32_t)173), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C4CFC(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 69);
if ((CRB(0))) { goto L_801C4D14; }
c->cr[0] = CMPS((int32_t)c->r[4], 150);
if ((!CRB(0))) { goto L_801C4D14; }
c->r[3] = 0x1u;
RET();
L_801C4D14:
c->r[3] = 0x0u;
RET();
}
static void fn_801C4D1C(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 93);
if ((CRB(2))) { goto L_801C4E00; }
if ((!CRB(0))) { goto L_801C4D98; }
c->cr[0] = CMPS((int32_t)c->r[4], 65);
if ((!CRB(0))) { goto L_801C4D6C; }
c->cr[0] = CMPS((int32_t)c->r[4], 34);
if ((!CRB(0))) { goto L_801C4D58; }
c->cr[0] = CMPS((int32_t)c->r[4], 3);
if ((!CRB(0))) { goto L_801C4D4C; }
c->cr[0] = CMPS((int32_t)c->r[4], 1);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4D4C:
c->cr[0] = CMPS((int32_t)c->r[4], 32);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4D58:
c->cr[0] = CMPS((int32_t)c->r[4], 63);
if ((!CRB(0))) { goto L_801C4E08; }
c->cr[0] = CMPS((int32_t)c->r[4], 61);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4D6C:
c->cr[0] = CMPS((int32_t)c->r[4], 72);
if ((CRB(2))) { goto L_801C4E00; }
if ((!CRB(0))) { goto L_801C4D84; }
c->cr[0] = CMPS((int32_t)c->r[4], 70);
if ((!CRB(0))) { goto L_801C4E08; }
goto L_801C4E00;
L_801C4D84:
c->cr[0] = CMPS((int32_t)c->r[4], 79);
if ((!CRB(0))) { goto L_801C4E08; }
c->cr[0] = CMPS((int32_t)c->r[4], 75);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4D98:
c->cr[0] = CMPS((int32_t)c->r[4], 128);
if ((!CRB(0))) { goto L_801C4DDC; }
c->cr[0] = CMPS((int32_t)c->r[4], 120);
if ((!CRB(0))) { goto L_801C4DC8; }
c->cr[0] = CMPS((int32_t)c->r[4], 111);
if ((!CRB(0))) { goto L_801C4DBC; }
c->cr[0] = CMPS((int32_t)c->r[4], 108);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4DBC:
c->cr[0] = CMPS((int32_t)c->r[4], 118);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4DC8:
c->cr[0] = CMPS((int32_t)c->r[4], 125);
if ((!CRB(0))) { goto L_801C4E08; }
c->cr[0] = CMPS((int32_t)c->r[4], 123);
if ((!CRB(0))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4DDC:
c->cr[0] = CMPS((int32_t)c->r[4], 135);
if ((CRB(2))) { goto L_801C4E00; }
if ((!CRB(0))) { goto L_801C4DF4; }
c->cr[0] = CMPS((int32_t)c->r[4], 134);
if ((!CRB(0))) { goto L_801C4E08; }
goto L_801C4E00;
L_801C4DF4:
c->cr[0] = CMPS((int32_t)c->r[4], 149);
if ((CRB(2))) { goto L_801C4E00; }
goto L_801C4E08;
L_801C4E00:
c->r[3] = 0x1u;
RET();
L_801C4E08:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF204(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 96);
if ((!CRB(0))) { goto L_801BF230; }
c->cr[0] = CMPS((int32_t)c->r[0], 37);
if ((!CRB(0))) { goto L_801BF224; }
c->cr[0] = CMPS((int32_t)c->r[0], 34);
if ((!CRB(0))) { goto L_801BF23C; }
goto L_801BF244;
L_801BF224:
c->cr[0] = CMPS((int32_t)c->r[0], 94);
if ((!CRB(0))) { goto L_801BF23C; }
goto L_801BF244;
L_801BF230:
c->cr[0] = CMPS((int32_t)c->r[0], 125);
if ((CRB(2))) { goto L_801BF23C; }
goto L_801BF244;
L_801BF23C:
c->r[3] = 0x1u;
RET();
L_801BF244:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF354(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)220));
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((!CRB(2))) { goto L_801BF368; }
c->r[3] = 0x1u;
RET();
L_801BF368:
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 106);
if ((CRB(2))) { goto L_801BF3C4; }
if ((!CRB(0))) { goto L_801BF3A0; }
c->cr[0] = CMPS((int32_t)c->r[0], 43);
if ((!CRB(0))) { goto L_801BF394; }
c->cr[0] = CMPS((int32_t)c->r[0], 40);
if ((!CRB(0))) { goto L_801BF3E4; }
c->cr[0] = CMPS((int32_t)c->r[0], 37);
if ((!CRB(0))) { goto L_801BF3C4; }
goto L_801BF3E4;
L_801BF394:
c->cr[0] = CMPS((int32_t)c->r[0], 46);
if ((!CRB(0))) { goto L_801BF3E4; }
goto L_801BF3C4;
L_801BF3A0:
c->cr[0] = CMPS((int32_t)c->r[0], 111);
if ((CRB(2))) { goto L_801BF3CC; }
if ((!CRB(0))) { goto L_801BF3B8; }
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((!CRB(0))) { goto L_801BF3C4; }
goto L_801BF3E4;
L_801BF3B8:
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((CRB(2))) { goto L_801BF3C4; }
goto L_801BF3E4;
L_801BF3C4:
c->r[3] = 0x1u;
RET();
L_801BF3CC:
c->r[0] = LD32((c->r[3] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((CRB(2))) { goto L_801BF3DC; }
goto L_801BF3E4;
L_801BF3DC:
c->r[3] = 0x1u;
RET();
L_801BF3E4:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF3EC(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)220));
c->cr[0] = CMPS((int32_t)c->r[0], 107);
if ((!CRB(2))) { goto L_801BF400; }
c->r[3] = 0x1u;
RET();
L_801BF400:
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 48);
if ((!CRB(0))) { goto L_801BF42C; }
c->cr[0] = CMPS((int32_t)c->r[0], 42);
if ((!CRB(0))) { goto L_801BF420; }
c->cr[0] = CMPS((int32_t)c->r[0], 40);
if ((!CRB(0))) { goto L_801BF438; }
goto L_801BF440;
L_801BF420:
c->cr[0] = CMPS((int32_t)c->r[0], 46);
if ((!CRB(0))) { goto L_801BF438; }
goto L_801BF440;
L_801BF42C:
c->cr[0] = CMPS((int32_t)c->r[0], 107);
if ((CRB(2))) { goto L_801BF438; }
goto L_801BF440;
L_801BF438:
c->r[3] = 0x1u;
RET();
L_801BF440:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF448(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 106);
if ((CRB(2))) { goto L_801BF48C; }
if ((!CRB(0))) { goto L_801BF480; }
c->cr[0] = CMPS((int32_t)c->r[0], 43);
if ((!CRB(0))) { goto L_801BF474; }
c->cr[0] = CMPS((int32_t)c->r[0], 39);
if ((!CRB(0))) { goto L_801BF494; }
c->cr[0] = CMPS((int32_t)c->r[0], 37);
if ((!CRB(0))) { goto L_801BF48C; }
goto L_801BF494;
L_801BF474:
c->cr[0] = CMPS((int32_t)c->r[0], 45);
if ((!CRB(0))) { goto L_801BF494; }
goto L_801BF48C;
L_801BF480:
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((CRB(2))) { goto L_801BF48C; }
goto L_801BF494;
L_801BF48C:
c->r[3] = 0x1u;
RET();
L_801BF494:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF9E8(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 118);
if ((!CRB(0))) { goto L_801BFA00; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BFA08; }
goto L_801BFA10;
L_801BFA00:
c->cr[0] = CMPS((int32_t)c->r[0], 121);
if ((!CRB(0))) { goto L_801BFA10; }
L_801BFA08:
c->r[3] = 0x1u;
RET();
L_801BFA10:
c->r[3] = 0x0u;
RET();
}
static void fn_801BFA9C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 133);
if ((CRB(2))) { goto L_801BFACC; }
if ((!CRB(0))) { goto L_801BFAF4; }
c->cr[0] = CMPS((int32_t)c->r[0], 130);
if ((CRB(2))) { goto L_801BFACC; }
goto L_801BFAF4;
L_801BFACC:
c->lr = 0x801BFAD0u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)92));
c->r[3] = LDS16((c->r[31] + (uint32_t)194));
c->r[0] = (uint32_t)((int32_t)c->r[0] * 60);
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_801BFAEC; }
c->r[3] = 0x2u;
goto L_801BFAF8;
L_801BFAEC:
c->r[3] = 0x1u;
goto L_801BFAF8;
L_801BFAF4:
c->r[3] = 0x0u;
L_801BFAF8:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BFF90(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 67);
if ((CRB(2))) { goto L_801BFFA0; }
goto L_801BFFA8;
L_801BFFA0:
c->r[3] = 0x1u;
RET();
L_801BFFA8:
c->r[3] = 0x0u;
RET();
}
static void fn_801C4F58(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x801C4F70u; fn_801BF9E8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C4F90; }
c->r[0] = 0x0u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST32((c->r[31] + (uint32_t)1704), c->r[0]); 
ST32((c->r[31] + (uint32_t)1708), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
goto L_801C4FA4;
L_801C4F90:
c->r[0] = 0x2u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
ST32((c->r[31] + (uint32_t)1704), c->r[0]); 
ST32((c->r[31] + (uint32_t)1708), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C4FA4:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C4FB8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[27] = c->r[3];
;
c->r[5] = LD32((c->r[3] + (uint32_t)12));
c->r[4]=p32(tab8033DDC0);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[5] = LD32(c->r[5]);
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->r[31] = c->r[5] + (uint32_t)36;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[3] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801C5670; }
c->lr = 0x801C5020u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5670; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = LD32((c->r[27] + (uint32_t)168));
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[30] = LDS16((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[0], 101);
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[0].u); } 
c->r[29] = LD32((c->r[1] + (uint32_t)36));
if ((CRB(2))) { goto L_801C53E4; }
if ((!CRB(0))) { goto L_801C506C; }
c->cr[0] = CMPS((int32_t)c->r[0], 99);
if ((CRB(2))) { goto L_801C53E4; }
if ((!CRB(0))) { goto L_801C5078; }
c->cr[0] = CMPS((int32_t)c->r[0], 98);
if ((!CRB(0))) { goto L_801C5078; }
goto L_801C5594;
L_801C506C:
c->cr[0] = CMPS((int32_t)c->r[0], 103);
if ((CRB(2))) { goto L_801C53E4; }
if ((!CRB(0))) { goto L_801C5594; }
L_801C5078:
c->lr = 0x801C507Cu; fn_801BDCAC(c);
c->r[28] = LD8((c->r[3] + (uint32_t)69));
c->lr = 0x801C5084u; fn_801BDCAC(c);
c->r[4] = LD8((c->r[3] + (uint32_t)70));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[29];
{ uint32_t x = ~c->r[3], y = c->r[30], r = y - c->r[3]; c->r[5] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801C523C; }
c->r[5] = LD32((c->r[27] + (uint32_t)148));
c->r[7] = LD32((c->r[5] + (uint32_t)4));
c->r[5] = LD32(c->r[7]);
c->cr[0] = CMPU(c->r[5], 0x0u);
if ((CRB(2))) { goto L_801C50B8; }
c->r[5] = LD32(c->r[5]);
goto L_801C50BC;
L_801C50B8:
c->r[5] = 0xFFu;
L_801C50BC:
c->r[6] = c->r[5] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[6], 0xAu);
if ((CRB(1))) { goto L_801C5120; }
;
c->r[6] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
c->r[5]=p32(tab8035B740);
c->r[5] = LD32((c->r[5] + c->r[6]));
c->ctr = c->r[5];
switch (c->ctr) { case 0x801C50E0u: goto L_801C50E0; case 0x801C5100u: goto L_801C5100; case 0x801C5120u: goto L_801C5120; case 0x801C528Cu: goto L_801C528C; case 0x801C52ACu: goto L_801C52AC; case 0x801C52CCu: goto L_801C52CC; case 0x801C5440u: goto L_801C5440; case 0x801C5460u: goto L_801C5460; case 0x801C5480u: goto L_801C5480; case 0x801C55D8u: goto L_801C55D8; case 0x801C55ECu: goto L_801C55EC; case 0x801C5600u: goto L_801C5600; case 0x801C5624u: goto L_801C5624; case 0x801C5634u: goto L_801C5634; default: return; }
L_801C50E0:
c->r[5] = LD32((c->r[27] + (uint32_t)144));
;
c->r[6]=p32(DriverData::msDriverData[0].data);
c->r[5] = (uint32_t)((int32_t)c->r[5] * 384);
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[5] + (uint32_t)80); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)84); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C51B8;
L_801C5100:
c->r[5] = LD32((c->r[27] + (uint32_t)144));
;
c->r[6]=p32(DriverData::msDriverData[0].data);
c->r[5] = (uint32_t)((int32_t)c->r[5] * 384);
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[5] + (uint32_t)104); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)108); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C51B8;
L_801C5120:
c->r[5] = LD32(c->r[7]);
c->cr[0] = CMPU(c->r[5], 0x0u);
if ((CRB(2))) { goto L_801C5134; }
c->r[5] = LD32((c->r[5] + (uint32_t)4));
goto L_801C5138;
L_801C5134:
c->r[5] = 0x3u;
L_801C5138:
c->cr[0] = CMPS((int32_t)c->r[5], 1);
if ((CRB(2))) { goto L_801C517C; }
if ((!CRB(0))) { goto L_801C5150; }
c->cr[0] = CMPS((int32_t)c->r[5], 0);
if ((!CRB(0))) { goto L_801C515C; }
goto L_801C51B8;
L_801C5150:
c->cr[0] = CMPS((int32_t)c->r[5], 3);
if ((!CRB(0))) { goto L_801C51B8; }
goto L_801C519C;
L_801C515C:
c->r[5] = LD32((c->r[27] + (uint32_t)144));
;
c->r[6]=p32(DriverData::msDriverData[0].data);
c->r[5] = (uint32_t)((int32_t)c->r[5] * 384);
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)12); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C51B8;
L_801C517C:
c->r[5] = LD32((c->r[27] + (uint32_t)144));
;
c->r[6]=p32(DriverData::msDriverData[0].data);
c->r[5] = (uint32_t)((int32_t)c->r[5] * 384);
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C51B8;
L_801C519C:
c->r[5] = LD32((c->r[27] + (uint32_t)144));
;
c->r[6]=p32(DriverData::msDriverData[0].data);
c->r[5] = (uint32_t)((int32_t)c->r[5] * 384);
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[5] + (uint32_t)56); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)60); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
L_801C51B8:
{ uint32_t x = ~c->r[0], y = c->r[30], r = y - c->r[0]; c->r[0] = r; }
c->r[5] = 0x43300000u;
{ uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[3] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->f[5].d=c->ps1[5]=0x0.0p+0;
c->r[3] = c->r[3] ^ 0x80000000u;
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)36), c->r[3]); 
c->f[4].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)32), c->r[5]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)52), c->r[3]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)48), c->r[5]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[31].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)40), c->r[5]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[2].u = LD64(ea); }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)60), c->r[0]); 
{ double v = (double)(float)(c->f[2].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
ST32((c->r[1] + (uint32_t)56), c->r[5]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[5].d); } 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C5594;
L_801C523C:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[28];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801C5594; }
c->r[4] = LD32((c->r[27] + (uint32_t)148));
c->r[5] = LD32((c->r[4] + (uint32_t)4));
c->r[4] = LD32(c->r[5]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C5264; }
c->r[4] = LD32(c->r[4]);
goto L_801C5268;
L_801C5264:
c->r[4] = 0xFFu;
L_801C5268:
c->r[0] = c->r[4] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[0], 0xAu);
if ((CRB(1))) { goto L_801C52CC; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4]=p32(tab8035B714);
c->r[0] = LD32((c->r[4] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C50E0u: goto L_801C50E0; case 0x801C5100u: goto L_801C5100; case 0x801C5120u: goto L_801C5120; case 0x801C528Cu: goto L_801C528C; case 0x801C52ACu: goto L_801C52AC; case 0x801C52CCu: goto L_801C52CC; case 0x801C5440u: goto L_801C5440; case 0x801C5460u: goto L_801C5460; case 0x801C5480u: goto L_801C5480; case 0x801C55D8u: goto L_801C55D8; case 0x801C55ECu: goto L_801C55EC; case 0x801C5600u: goto L_801C5600; case 0x801C5624u: goto L_801C5624; case 0x801C5634u: goto L_801C5634; default: return; }
L_801C528C:
c->r[0] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)72); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)76); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5364;
L_801C52AC:
c->r[0] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)96); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)100); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5364;
L_801C52CC:
c->r[4] = LD32(c->r[5]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C52E0; }
c->r[0] = LD32((c->r[4] + (uint32_t)4));
goto L_801C52E4;
L_801C52E0:
c->r[0] = 0x3u;
L_801C52E4:
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801C5328; }
if ((!CRB(0))) { goto L_801C52FC; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801C5308; }
goto L_801C5364;
L_801C52FC:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801C5364; }
goto L_801C5348;
L_801C5308:
c->r[0] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t ea = (c->r[4] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5364;
L_801C5328:
c->r[0] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5364;
L_801C5348:
c->r[0] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)48); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)52); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
L_801C5364:
{ uint32_t x = ~c->r[3], y = c->r[28], r = y - c->r[3]; c->r[0] = r; }
c->r[3] = 0x43300000u;
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[28];
c->r[4] = c->r[4] ^ 0x80000000u;
c->f[5].d=c->ps1[5]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)60), c->r[4]); 
c->r[0] = c->r[0] ^ 0x80000000u;
c->f[4].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)56), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)44), c->r[4]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[31].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[2].u = LD64(ea); }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ double v = (double)(float)(c->f[2].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
ST32((c->r[1] + (uint32_t)32), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[5].d); } 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C5594;
L_801C53E4:
c->lr = 0x801C53E8u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)70));
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[3]);
if ((CRB(1))) { 
    // B-to-A already lands at the native pilot anchor inside the BCA.
    // On a lighter kart feed in only the anchor difference during descent.
    // Use the displayed actor/clip, including the staged frame. No timers,
    // no state after interruption and no overwrite of the skid/jump pose.
    const u32 actor170=c->r[27],i170=LD32(actor170+144);
    const int end170=int((int16_t)c->r[30])-1;
    const int span170=end170-int(c->r[3]);
    const int left170=end170-int(c->r[4]);
    if(i170<20 && span170>0 && left170<12){
        const u32 loader170=LD32(actor170+148);
        const u32 info170=loader170?LD32(loader170+4):0;
        const u32 db170=info170?LD32(info170):0;
        const unsigned src170=riderClass170[i170],dst170=db170?LD32(db170+4):3;
        if(dst170<src170){
            const int n170=span170<12?span170:12;
            const float t170=left170<=0?1.f:1.f-float(left170)/float(n170);
            const float smooth170=t170*t170*(3.f-2.f*t170);
            const float *table170=DriverData::msDriverData[i170].data;
            STF32(c->r[1]+12,(table170[6*dst170]-table170[6*src170])*smooth170);
            STF32(c->r[1]+16,(table170[6*dst170+1]-table170[6*src170+1])*smooth170);
        }
    }
    goto L_801C5594;
}
c->r[3] = LD32((c->r[27] + (uint32_t)148));
c->r[5] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[5]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5418; }
c->r[3] = LD32(c->r[3]);
goto L_801C541C;
L_801C5418:
c->r[3] = 0xFFu;
L_801C541C:
c->r[4] = c->r[3] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[4], 0xAu);
if ((CRB(1))) { goto L_801C5480; }
;
c->r[4] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B6E8);
c->r[3] = LD32((c->r[3] + c->r[4]));
c->ctr = c->r[3];
switch (c->ctr) { case 0x801C50E0u: goto L_801C50E0; case 0x801C5100u: goto L_801C5100; case 0x801C5120u: goto L_801C5120; case 0x801C528Cu: goto L_801C528C; case 0x801C52ACu: goto L_801C52AC; case 0x801C52CCu: goto L_801C52CC; case 0x801C5440u: goto L_801C5440; case 0x801C5460u: goto L_801C5460; case 0x801C5480u: goto L_801C5480; case 0x801C55D8u: goto L_801C55D8; case 0x801C55ECu: goto L_801C55EC; case 0x801C5600u: goto L_801C5600; case 0x801C5624u: goto L_801C5624; case 0x801C5634u: goto L_801C5634; default: return; }
L_801C5440:
c->r[3] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 384);
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)80); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)84); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5518;
L_801C5460:
c->r[3] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 384);
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)104); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)108); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5518;
L_801C5480:
c->r[3] = LD32(c->r[5]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5494; }
c->r[3] = LD32((c->r[3] + (uint32_t)4));
goto L_801C5498;
L_801C5494:
c->r[3] = 0x3u;
L_801C5498:
c->cr[0] = CMPS((int32_t)c->r[3], 1);
if ((CRB(2))) { goto L_801C54DC; }
if ((!CRB(0))) { goto L_801C54B0; }
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(0))) { goto L_801C54BC; }
goto L_801C5518;
L_801C54B0:
c->cr[0] = CMPS((int32_t)c->r[3], 3);
if ((!CRB(0))) { goto L_801C5518; }
goto L_801C54FC;
L_801C54BC:
c->r[3] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 384);
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5518;
L_801C54DC:
c->r[3] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 384);
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C5518;
L_801C54FC:
c->r[3] = LD32((c->r[27] + (uint32_t)144));
;
c->r[4]=p32(DriverData::msDriverData[0].data);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 384);
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)60); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
L_801C5518:
{ uint32_t x = ~c->r[29], y = c->r[0], r = y - c->r[29]; c->r[4] = r; }
c->r[3] = 0x43300000u;
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[4];
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->r[4] = c->r[4] ^ 0x80000000u;
c->f[5].d=c->ps1[5]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)60), c->r[4]); 
c->r[0] = c->r[0] ^ 0x80000000u;
c->f[4].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)56), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)44), c->r[4]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[31].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[2].u = LD64(ea); }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ double v = (double)(float)(c->f[2].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
ST32((c->r[1] + (uint32_t)32), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[5].d); } 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
L_801C5594:
c->r[3] = LD32((c->r[27] + (uint32_t)148));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C55B0; }
c->r[3] = LD32(c->r[3]);
goto L_801C55B4;
L_801C55B0:
c->r[3] = 0xFFu;
L_801C55B4:
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[0], 0x11u);
if ((CRB(1))) { goto L_801C5634; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B6A0);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C50E0u: goto L_801C50E0; case 0x801C5100u: goto L_801C5100; case 0x801C5120u: goto L_801C5120; case 0x801C528Cu: goto L_801C528C; case 0x801C52ACu: goto L_801C52AC; case 0x801C52CCu: goto L_801C52CC; case 0x801C5440u: goto L_801C5440; case 0x801C5460u: goto L_801C5460; case 0x801C5480u: goto L_801C5480; case 0x801C55D8u: goto L_801C55D8; case 0x801C55ECu: goto L_801C55EC; case 0x801C5600u: goto L_801C5600; case 0x801C5624u: goto L_801C5624; case 0x801C5634u: goto L_801C5634; default: return; }
L_801C55D8:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
goto L_801C5634;
L_801C55EC:
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+4;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C5634;
L_801C5600:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[2].d=c->ps1[2]=0x1.9000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C5634;
L_801C5624:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+4;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
L_801C5634:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801C5644u; fn_800AA04C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[27] + (uint32_t)12));
c->r[4] = LD32(c->r[4]);
c->r[4] = c->r[4] + (uint32_t)36;
c->lr = 0x801C5670u; fn_800A9740(c);
L_801C5670:
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_801C5694(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[29] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)12));
c->r[30] = c->r[4];
{ uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[4] = LD32(c->r[3]);
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->r[3] = LD32((c->r[29] + (uint32_t)140));
c->r[31] = c->r[4] + (uint32_t)36;
c->lr = 0x801C56E0u; fn_801842A0(c);
c->r[0] = LD32((c->r[29] + (uint32_t)144));
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((CRB(2))) { goto L_801C5708; }
if ((!CRB(0))) { goto L_801C56FC; }
c->cr[0] = CMPS((int32_t)c->r[0], 9);
if ((CRB(2))) { goto L_801C5708; }
goto L_801C570C;
L_801C56FC:
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((CRB(2))) { goto L_801C5708; }
goto L_801C570C;
L_801C5708:
c->r[3] = 0x2u;
L_801C570C:
c->cr[0] = CMPS((int32_t)c->r[3], 1);
if ((CRB(2))) { goto L_801C5740; }
if ((!CRB(0))) { goto L_801C5724; }
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(0))) { goto L_801C5730; }
goto L_801C5754;
L_801C5724:
c->cr[0] = CMPS((int32_t)c->r[3], 3);
if ((!CRB(0))) { goto L_801C5754; }
goto L_801C5748;
L_801C5730:
c->f[0].d=c->ps1[0]=0x1.6800000000000p+4;
{ uint32_t ea = (c->r[30] + (uint32_t)56); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
goto L_801C5754;
L_801C5740:
{ uint32_t ea = (c->r[30] + (uint32_t)48); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
goto L_801C5754;
L_801C5748:
c->f[0].d=c->ps1[0]=0x1.7000000000000p+4;
{ uint32_t ea = (c->r[30] + (uint32_t)52); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[30].d - c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
L_801C5754:
c->f[0].d=c->ps1[0]=0x1.4000000000000p+4;
c->r[0] = LD32((c->r[29] + (uint32_t)164));
{ double v = (double)(float)(c->f[29].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801C576C; }
c->f[31].u = c->f[31].u ^ 0x8000000000000000ull;
L_801C576C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[30].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[29].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)164));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801C57A4; }
{ uint32_t ea = (c->r[30] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)32;
c->f[1].d=c->ps1[1]=0x1.1df46a0000000p-6;
c->r[4] = 0x79u;
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801C57A0u; fn_800A9988(c);
goto L_801C57BC;
L_801C57A4:
c->f[1].d=c->ps1[1]=0x1.1df46a0000000p-6;
c->r[3] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[30] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x79u;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801C57BCu; fn_800A9988(c);
L_801C57BC:
c->r[3] = c->r[31];
c->r[5] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)32;
c->lr = 0x801C57CCu; fn_800A9774(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801C57DCu; fn_800AA04C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[29] + (uint32_t)12));
c->r[4] = LD32(c->r[4]);
c->r[4] = c->r[4] + (uint32_t)36;
c->lr = 0x801C5808u; fn_800A9740(c);
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_801C5834(CPU* c) {
// frameFast132: this virtual frame belongs to a private stack. Preserve
// its bit layout and paired-single quantization; validate the span once.
{const u32 sp132=c->r[1]-112u;
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-120u){
 auto* w=p<u32>(sp132);
 w[0]=c->r[1]; c->r[1]=sp132; c->r[0]=c->lr; w[29]=c->lr;
 w[24]=u32(c->f[31].u>>32); w[25]=u32(c->f[31].u);
 {float a=float(c->f[31].d),b=float(c->ps1[31]); __builtin_memcpy(w+26,&a,4); __builtin_memcpy(w+27,&b,4);}
 w[20]=u32(c->f[30].u>>32); w[21]=u32(c->f[30].u);
 {float a=float(c->f[30].d),b=float(c->ps1[30]); __builtin_memcpy(w+22,&a,4); __builtin_memcpy(w+23,&b,4);}
 w[16]=u32(c->f[29].u>>32); w[17]=u32(c->f[29].u);
 {float a=float(c->f[29].d),b=float(c->ps1[29]); __builtin_memcpy(w+18,&a,4); __builtin_memcpy(w+19,&b,4);}
 w[12]=u32(c->f[28].u>>32); w[13]=u32(c->f[28].u);
 {float a=float(c->f[28].d),b=float(c->ps1[28]); __builtin_memcpy(w+14,&a,4); __builtin_memcpy(w+15,&b,4);}
 __builtin_memcpy(w+9,c->r+29,12);
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
}}
c->r[30] = c->r[3];
c->r[29]=p32(DriverData::mspDriverData);
c->r[4] = LD32((c->r[3] + (uint32_t)12));
c->r[4] = LD32(c->r[4]);
c->r[31] = c->r[4] + (uint32_t)36;
c->lr = 0x801C587Cu; fn_801BEE7C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C5894; }
c->r[3] = c->r[30];
c->r[4] = c->r[29];
c->lr = 0x801C5890u; fn_801C4FB8(c);
goto L_801C64E8;
L_801C5894:
c->r[0] = LD32((c->r[30] + (uint32_t)156));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_801C58B0; }
c->r[3] = c->r[30];
c->r[4] = c->r[29];
c->lr = 0x801C58ACu; fn_801C5694(c);
goto L_801C64E8;
L_801C58B0:
c->r[0] = LD32((c->r[30] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801C5BD4; }
c->r[0] = LD32((c->r[30] + (uint32_t)1704));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_801C5A38; }
if ((!CRB(0))) { goto L_801C58DC; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801C58EC; }
if ((!CRB(0))) { goto L_801C5940; }
goto L_801C5BD4;
L_801C58DC:
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((CRB(2))) { goto L_801C5B48; }
if ((!CRB(0))) { goto L_801C5BD4; }
goto L_801C5AB8;
L_801C58EC:
c->r[3] = c->r[30];
c->lr = 0x801C58F4u; fn_801BF9E8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5934; }
c->r[3] = c->r[30];
{
 const u32 st=LD32(c->r[3]+168),sp=c->r[1];
 if(st!=130&&st!=131&&st!=133&&!(sp&3u)&&sp>=0x100020u&&sp<=0x7ffffff8u){
  auto *w=p<u32>(sp-32);
  w[4]=sp; w[7]=c->r[31]; w[0]=sp;
  w[9]=c->lr=c->r[0]=0x801C5914u;
  c->r[3]=0;c->cr[0]=CMPS(int32_t(st),131);
 }else{
c->lr = 0x801C5904u; fn_801BFA9C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5934; }
c->r[3] = c->r[30];
c->lr = 0x801C5914u; fn_801BFBE8(c);
 }}

c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5934; }
c->r[3] = c->r[30];
c->lr = 0x801C5924u; fn_801BFF90(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5934; }
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)1704), c->r[0]); 
L_801C5934:
c->r[0] = 0x0u;
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
goto L_801C5BD4;
L_801C5940:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.1111120000000p-5;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801C5964; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5964:
c->r[3] = c->r[30];
c->lr = 0x801C596Cu; fn_801BF9E8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C59A4; }
c->r[3] = c->r[30];
{
 const u32 st=LD32(c->r[3]+168),sp=c->r[1];
 if(st!=130&&st!=131&&st!=133&&!(sp&3u)&&sp>=0x100020u&&sp<=0x7ffffff8u){
  auto *w=p<u32>(sp-32);
  w[4]=sp; w[7]=c->r[31]; w[0]=sp;
  w[9]=c->lr=c->r[0]=0x801C598Cu;
  c->r[3]=0;c->cr[0]=CMPS(int32_t(st),131);
 }else{
c->lr = 0x801C597Cu; fn_801BFA9C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C59A4; }
c->r[3] = c->r[30];
c->lr = 0x801C598Cu; fn_801BFBE8(c);
 }}

c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C59A4; }
c->r[3] = c->r[30];
c->lr = 0x801C599Cu; fn_801BFF90(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C59B4; }
L_801C59A4:
c->r[3] = 0x0u;
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
L_801C59B4:
c->r[3] = c->r[30];
c->lr = 0x801C59BCu; fn_801BF3EC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C59D4; }
c->r[3] = 0x3u;
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
L_801C59D4:
c->r[3] = c->r[30];
c->lr = 0x801C59DCu; fn_801BF354(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C59F4; }
c->r[3] = 0x4u;
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
L_801C59F4:
c->r[0] = LD32((c->r[30] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 93);
if ((CRB(2))) { goto L_801C5A1C; }
if ((!CRB(0))) { goto L_801C5A10; }
c->cr[0] = CMPS((int32_t)c->r[0], 32);
if ((CRB(2))) { goto L_801C5A1C; }
goto L_801C5BD4;
L_801C5A10:
c->cr[0] = CMPS((int32_t)c->r[0], 149);
if ((CRB(2))) { goto L_801C5A1C; }
goto L_801C5BD4;
L_801C5A1C:
c->r[3] = 0x2u;
c->r[0] = 0x1u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
goto L_801C5BD4;
L_801C5A38:
c->r[0] = LD32((c->r[30] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 93);
if ((CRB(2))) { goto L_801C5BD4; }
if ((!CRB(0))) { goto L_801C5A68; }
c->cr[0] = CMPS((int32_t)c->r[0], 34);
if ((!CRB(0))) { goto L_801C5A5C; }
c->cr[0] = CMPS((int32_t)c->r[0], 32);
if ((!CRB(0))) { goto L_801C5BD4; }
goto L_801C5AA4;
L_801C5A5C:
c->cr[0] = CMPS((int32_t)c->r[0], 37);
if ((!CRB(0))) { goto L_801C5AA4; }
goto L_801C5A7C;
L_801C5A68:
c->cr[0] = CMPS((int32_t)c->r[0], 149);
if ((CRB(2))) { goto L_801C5BD4; }
if ((!CRB(0))) { goto L_801C5AA4; }
c->cr[0] = CMPS((int32_t)c->r[0], 96);
if ((!CRB(0))) { goto L_801C5AA4; }
L_801C5A7C:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.1111120000000p-5;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801C5BD4; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
goto L_801C5BD4;
L_801C5AA4:
c->r[3] = 0x1u;
c->r[0] = 0x2u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
goto L_801C5BD4;
L_801C5AB8:
c->r[3] = c->r[30];
c->lr = 0x801C5AC0u; fn_801BF3EC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C5ADC; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.1111120000000p-5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
goto L_801C5AEC;
L_801C5ADC:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.1111120000000p-5;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5AEC:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801C5B00; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5B00:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801C5B14; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5B14:
c->r[3] = c->r[30];
c->lr = 0x801C5B1Cu; fn_801BF3EC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5BD4; }
c->r[3] = c->r[30];
c->lr = 0x801C5B2Cu; fn_801BF204(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5BD4; }
c->r[3] = 0x1u;
c->r[0] = 0x3u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
goto L_801C5BD4;
L_801C5B48:
c->r[3] = c->r[30];
c->lr = 0x801C5B50u; fn_801BF448(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C5B6C; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.1111120000000p-4;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
goto L_801C5B7C;
L_801C5B6C:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.1111120000000p-4;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5B7C:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801C5B90; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5B90:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801C5BA4; }
{ uint32_t ea = (c->r[30] + (uint32_t)1712); STF32(ea, c->f[0].d); } 
L_801C5BA4:
c->r[3] = c->r[30];
c->lr = 0x801C5BACu; fn_801BF354(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5BD4; }
c->r[3] = c->r[30];
c->lr = 0x801C5BBCu; fn_801BF204(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C5BD4; }
c->r[3] = 0x1u;
c->r[0] = 0x4u;
ST32((c->r[30] + (uint32_t)1704), c->r[3]); 
ST32((c->r[30] + (uint32_t)1708), c->r[0]); 
L_801C5BD4:
c->r[0] = LD32((c->r[30] + (uint32_t)1704));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801C5D10; }
if ((!CRB(0))) { goto L_801C5E30; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801C5BF0; }
goto L_801C5E30;
L_801C5BF0:
c->r[3] = LD32((c->r[30] + (uint32_t)148));
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5C0C; }
c->r[3] = LD32(c->r[3]);
goto L_801C5C10;
L_801C5C0C:
c->r[3] = 0xFFu;
L_801C5C10:
c->r[0] = c->r[3] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[0], 0xAu);
if ((CRB(1))) { goto L_801C5C74; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B8B4);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C5C34:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)72); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)76); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5C54:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)96); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)100); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5C74:
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5C88; }
c->r[0] = LD32((c->r[3] + (uint32_t)4));
goto L_801C5C8C;
L_801C5C88:
c->r[0] = 0x3u;
L_801C5C8C:
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801C5CD0; }
if ((!CRB(0))) { goto L_801C5CA4; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801C5CB0; }
goto L_801C63FC;
L_801C5CA4:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801C63FC; }
goto L_801C5CF0;
L_801C5CB0:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5CD0:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5CF0:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5D10:
c->r[3] = LD32((c->r[30] + (uint32_t)148));
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5D2C; }
c->r[3] = LD32(c->r[3]);
goto L_801C5D30;
L_801C5D2C:
c->r[3] = 0xFFu;
L_801C5D30:
c->r[0] = c->r[3] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[0], 0xAu);
if ((CRB(1))) { goto L_801C5D94; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B888);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C5D54:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)80); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)84); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5D74:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)104); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)108); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5D94:
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5DA8; }
c->r[0] = LD32((c->r[3] + (uint32_t)4));
goto L_801C5DAC;
L_801C5DA8:
c->r[0] = 0x3u;
L_801C5DAC:
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801C5DF0; }
if ((!CRB(0))) { goto L_801C5DC4; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801C5DD0; }
goto L_801C63FC;
L_801C5DC4:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801C63FC; }
goto L_801C5E10;
L_801C5DD0:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5DF0:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5E10:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)60); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
goto L_801C63FC;
L_801C5E30:
c->r[3] = LD32((c->r[30] + (uint32_t)148));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C5E4C; }
c->r[4] = LD32(c->r[4]);
goto L_801C5E50;
L_801C5E4C:
c->r[4] = 0xFFu;
L_801C5E50:
c->r[5] = c->r[4] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[5], 0xAu);
if ((CRB(1))) { goto L_801C5EB4; }
;
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->r[4]=p32(tab8035B85C);
c->r[4] = LD32((c->r[4] + c->r[5]));
c->ctr = c->r[4];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C5E74:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
;
c->r[5]=p32(DriverData::msDriverData[0].data);
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)80); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)84); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
goto L_801C5F4C;
L_801C5E94:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
;
c->r[5]=p32(DriverData::msDriverData[0].data);
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)104); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)108); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
goto L_801C5F4C;
L_801C5EB4:
c->r[4] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C5EC8; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
goto L_801C5ECC;
L_801C5EC8:
c->r[4] = 0x3u;
L_801C5ECC:
c->cr[0] = CMPS((int32_t)c->r[4], 1);
if ((CRB(2))) { goto L_801C5F10; }
if ((!CRB(0))) { goto L_801C5EE4; }
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((!CRB(0))) { goto L_801C5EF0; }
goto L_801C5F4C;
L_801C5EE4:
c->cr[0] = CMPS((int32_t)c->r[4], 3);
if ((!CRB(0))) { goto L_801C5F4C; }
goto L_801C5F30;
L_801C5EF0:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
;
c->r[5]=p32(DriverData::msDriverData[0].data);
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
goto L_801C5F4C;
L_801C5F10:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
;
c->r[5]=p32(DriverData::msDriverData[0].data);
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)32); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)36); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
goto L_801C5F4C;
L_801C5F30:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
;
c->r[5]=p32(DriverData::msDriverData[0].data);
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)56); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)60); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
L_801C5F4C:
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((CRB(2))) { goto L_801C5F60; }
c->r[0] = LD32((c->r[30] + (uint32_t)1708));
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(2))) { goto L_801C6154; }
L_801C5F60:
c->r[4] = LD32((c->r[30] + (uint32_t)144));
c->cr[0] = CMPS((int32_t)c->r[4], 16);
if ((!CRB(0))) { goto L_801C5F80; }
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(0))) { goto L_801C6148; }
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((!CRB(0))) { goto L_801C5F88; }
goto L_801C6148;
L_801C5F80:
c->cr[0] = CMPS((int32_t)c->r[4], 18);
if ((!CRB(0))) { goto L_801C6148; }
L_801C5F88:
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C5F9C; }
c->r[0] = LD32(c->r[3]);
goto L_801C5FA0;
L_801C5F9C:
c->r[0] = 0xFFu;
L_801C5FA0:
c->cr[0] = CMPU(c->r[0], 0x14u);
if ((CRB(1))) { goto L_801C63E0; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B808);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C5FC0:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)216); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)220); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C5FDC:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)224); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)228); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C5FF8:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)232); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)236); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6014:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)240); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)244); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6030:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)248); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)252); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C604C:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)256); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)260); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6068:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)256); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)260); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6084:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)272); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)276); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C60A0:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)280); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)284); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C60BC:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)288); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)292); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C60D8:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)296); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)300); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C60F4:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)304); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)308); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6110:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)312); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)316); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C612C:
c->r[4] = (uint32_t)((int32_t)c->r[4] * 384);
;
c->r[0]=p32(DriverData::msDriverData[0].data);
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)320); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)324); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C6148:
c->f[31].u = c->f[30].u;
c->f[28].u = c->f[29].u;
goto L_801C63E0;
L_801C6154:
c->r[4] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C6168; }
c->r[0] = LD32(c->r[4]);
goto L_801C616C;
L_801C6168:
c->r[0] = 0xFFu;
L_801C616C:
c->cr[0] = CMPU(c->r[0], 0x14u);
if ((CRB(1))) { goto L_801C634C; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B7B4);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C618C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)88); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)92); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C61AC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)120); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)124); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C61CC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)128); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)132); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C61EC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)136); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)140); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C620C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)144); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)148); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C622C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)152); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)156); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C624C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)152); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)156); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C626C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)168); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)172); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C628C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)176); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)180); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C62AC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)112); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)116); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C62CC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)184); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)188); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C62EC:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)192); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)196); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C630C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)200); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)204); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C632C:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)208); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)212); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C634C:
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801C635C; }
c->r[0] = LD32((c->r[4] + (uint32_t)4));
goto L_801C6360;
L_801C635C:
c->r[0] = 0x3u;
L_801C6360:
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801C63A4; }
if ((!CRB(0))) { goto L_801C6378; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801C6384; }
goto L_801C63E0;
L_801C6378:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801C63E0; }
goto L_801C63C4;
L_801C6384:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C63A4:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_801C63E0;
L_801C63C4:
c->r[0] = LD32((c->r[30] + (uint32_t)144));
;
c->r[3]=p32(DriverData::msDriverData[0].data);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 384);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)64); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)68); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
L_801C63E0:
{ uint32_t ea = (c->r[30] + (uint32_t)1712); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(fma(c->f[3].d, c->f[29].d, c->f[0].d)); c->f[30].d = v; c->ps1[30] = v;  }
L_801C63FC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[30].d); } 
c->r[3] = LD32((c->r[30] + (uint32_t)148));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801C6428; }
c->r[3] = LD32(c->r[3]);
goto L_801C642C;
L_801C6428:
c->r[3] = 0xFFu;
L_801C642C:
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[0], 0x11u);
if ((CRB(1))) { goto L_801C64AC; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B76C);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C5C34u: goto L_801C5C34; case 0x801C5C54u: goto L_801C5C54; case 0x801C5C74u: goto L_801C5C74; case 0x801C5D54u: goto L_801C5D54; case 0x801C5D74u: goto L_801C5D74; case 0x801C5D94u: goto L_801C5D94; case 0x801C5E74u: goto L_801C5E74; case 0x801C5E94u: goto L_801C5E94; case 0x801C5EB4u: goto L_801C5EB4; case 0x801C5FC0u: goto L_801C5FC0; case 0x801C5FDCu: goto L_801C5FDC; case 0x801C5FF8u: goto L_801C5FF8; case 0x801C6014u: goto L_801C6014; case 0x801C6030u: goto L_801C6030; case 0x801C604Cu: goto L_801C604C; case 0x801C6068u: goto L_801C6068; case 0x801C6084u: goto L_801C6084; case 0x801C60A0u: goto L_801C60A0; case 0x801C60BCu: goto L_801C60BC; case 0x801C60D8u: goto L_801C60D8; case 0x801C60F4u: goto L_801C60F4; case 0x801C6110u: goto L_801C6110; case 0x801C612Cu: goto L_801C612C; case 0x801C618Cu: goto L_801C618C; case 0x801C61ACu: goto L_801C61AC; case 0x801C61CCu: goto L_801C61CC; case 0x801C61ECu: goto L_801C61EC; case 0x801C620Cu: goto L_801C620C; case 0x801C622Cu: goto L_801C622C; case 0x801C624Cu: goto L_801C624C; case 0x801C626Cu: goto L_801C626C; case 0x801C628Cu: goto L_801C628C; case 0x801C62ACu: goto L_801C62AC; case 0x801C62CCu: goto L_801C62CC; case 0x801C62ECu: goto L_801C62EC; case 0x801C630Cu: goto L_801C630C; case 0x801C632Cu: goto L_801C632C; case 0x801C6450u: goto L_801C6450; case 0x801C6464u: goto L_801C6464; case 0x801C6478u: goto L_801C6478; case 0x801C649Cu: goto L_801C649C; case 0x801C64ACu: goto L_801C64AC; default: return; }
L_801C6450:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
goto L_801C64AC;
L_801C6464:
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+4;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C64AC;
L_801C6478:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[2].d=c->ps1[2]=0x1.9000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C64AC;
L_801C649C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+4;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
L_801C64AC:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801C64BCu; fn_800AA04C(c);
{
 const u32 q=c->r[1]+20,dst=c->r[31];
 if(!((q|dst)&3u)&&q>=0x100000u&&q<=0x7ffffff4u&&dst>=0x100000u&&dst<=0x7fffffd0u){
  const auto* pos=p<float>(q);auto* mat=p<float>(dst);
  c->r[3]=dst;
  for(unsigned j=0;j<3;j++){
   double v=pos[j];c->f[0].d=c->ps1[0]=v;mat[3+4*j]=float(v);
  }
 }else{
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
 }}
c->r[4] = LD32((c->r[30] + (uint32_t)12));
c->r[4] = LD32(c->r[4]);
c->r[4] = c->r[4] + (uint32_t)36;
c->lr = 0x801C64E8u; if(c->r[3]!=c->r[4])fn_800A9740(c);
L_801C64E8:
{const u32 sp132=c->r[1];
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-120u){
 const auto* w=p<u32>(sp132);
 {float b; __builtin_memcpy(&b,w+27,4); c->ps1[31]=double(b);}
 c->f[31].u=(uint64_t(w[24])<<32)|w[25];
 {float b; __builtin_memcpy(&b,w+23,4); c->ps1[30]=double(b);}
 c->f[30].u=(uint64_t(w[20])<<32)|w[21];
 {float b; __builtin_memcpy(&b,w+19,4); c->ps1[29]=double(b);}
 c->f[29].u=(uint64_t(w[16])<<32)|w[17];
 {float b; __builtin_memcpy(&b,w+15,4); c->ps1[28]=double(b);}
 c->f[28].u=(uint64_t(w[12])<<32)|w[13];
 __builtin_memcpy(c->r+29,w+9,12); c->lr=c->r[0]=w[29]; c->r[1]+=112u;
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)116));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)112;
}}
RET();
}
static void fn_801BE120(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->cr[0] = CMPS((int32_t)c->r[4], 0);
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
if ((CRB(2))) { goto L_801BE138; }
c->r[4] = 0x1u;
L_801BE138:
c->cr[0] = CMPS((int32_t)c->r[5], 0);
if ((CRB(2))) { goto L_801BE144; }
c->r[5] = 0x1u;
L_801BE144:
c->r[4] = ROTL(c->r[4], 1) & 0xFFFFFFFEu;
c->r[4] = c->r[4] + (uint32_t)9;
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[4] = r; }
c->lr = 0x801BE154u; fn_801B6EDC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BE4C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[5]; SET_CR0(c->r[30]);
c->r[29] = c->r[3];
if ((!CRB(1))) { goto L_801BE4E4; }
c->r[30] = 0x1u;
L_801BE4E4:
c->r[0] = LD32((c->r[29] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 96);
if ((!CRB(2))) { goto L_801BE5A0; }
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[3]=p32(tab8033DDC0);
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BE5AC; }
c->r[3] = c->r[29];
c->lr = 0x801BE518u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BE5AC; }
c->lr = 0x801BE524u; fn_801BDCAC(c);
c->r[31] = LD8((c->r[3] + (uint32_t)93));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801BE534u; fn_801BD1D4(c);
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_801BE578; }
c->cr[0] = CMPS((int32_t)c->r[30], 0);
if ((CRB(2))) { goto L_801BE56C; }
c->r[0] = c->r[30] + (uint32_t)106;
ST32((c->r[29] + (uint32_t)220), c->r[0]); 
goto L_801BE5AC;
L_801BE56C:
c->r[0] = 0x6Eu;
ST32((c->r[29] + (uint32_t)220), c->r[0]); 
goto L_801BE5AC;
L_801BE578:
c->cr[0] = CMPS((int32_t)c->r[30], 0);
if ((CRB(2))) { goto L_801BE590; }
c->r[3] = c->r[29];
c->r[4] = c->r[30] + (uint32_t)106;
c->lr = 0x801BE58Cu; fn_801B6EDC(c);
goto L_801BE5AC;
L_801BE590:
c->r[3] = c->r[29];
c->r[4] = 0x6Eu;
c->lr = 0x801BE59Cu; fn_801B6EDC(c);
goto L_801BE5AC;
L_801BE5A0:
c->r[3] = c->r[29];
c->r[4] = c->r[30] + (uint32_t)106;
c->lr = 0x801BE5ACu; fn_801B6EDC(c);
L_801BE5AC:
{ uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801BE5C0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->cr[0] = CMPS((int32_t)c->r[5], 0);
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
if ((CRB(2))) { goto L_801BE5E0; }
c->r[4] = 0x7Du;
c->lr = 0x801BE5DCu; fn_801B6EDC(c);
goto L_801BE5E8;
L_801BE5E0:
c->r[4] = 0x75u;
c->lr = 0x801BE5E8u; fn_801B6EDC(c);
L_801BE5E8:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BE8F8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x76u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->lr = 0x801BE90Cu; fn_801B6EDC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BE91C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x78u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->lr = 0x801BE930u; fn_801B6EDC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BE3B8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[5] = c->r[3];
c->r[3] = 0x43300000u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = 0x20u;
c->f[2].d=0x1.0000080000000p+52;
c->r[4] = LD32((c->r[5] + (uint32_t)160));
ST32((c->r[1] + (uint32_t)8), c->r[3]); 
c->r[3] = c->r[5] + (uint32_t)1304;
c->r[4] = c->r[4] ^ 0x80000000u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)12), c->r[4]); 
ST32((c->r[5] + (uint32_t)168), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ uint32_t ea = (c->r[5] + (uint32_t)1320); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.6666660000000p-1;
{ uint32_t ea = (c->r[5] + (uint32_t)1324); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)1328); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)1332); STF32(ea, c->f[1].d); } 
c->r[12] = LD32((c->r[5] + (uint32_t)1308));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801BE424u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801B66D8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[24]); ST32(ea + 4, c->r[25]); ST32(ea + 8, c->r[26]); ST32(ea + 12, c->r[27]); ST32(ea + 16, c->r[28]); ST32(ea + 20, c->r[29]); ST32(ea + 24, c->r[30]); ST32(ea + 28, c->r[31]); } 
c->r[29] = c->r[5];
;
c->r[27] = c->r[3];
c->r[6] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
c->r[28] = c->r[4];
c->r[0]=p32(tab8033DDC0);
c->r[30] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[6], r = x + y; c->r[31] = r; }
c->r[26] = 0x0u;
c->r[25] = 0x0u;
L_801B6710:
c->r[4] = LD32((c->r[31] + c->r[25]));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801B6854; }
c->r[3] = c->r[27];
c->lr = 0x801B6724u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[0] = c->r[29] + (uint32_t)-10;
ST32((c->r[1] + (uint32_t)8), c->r[3]); 
c->r[3] = c->r[4] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->cr[0] = CMPU(c->r[0], 0x81u);
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
if ((CRB(1))) { goto L_801B67AC; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A1A0);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B6770u: goto L_801B6770; case 0x801B6780u: goto L_801B6780; case 0x801B6790u: goto L_801B6790; case 0x801B679Cu: goto L_801B679C; case 0x801B67ACu: goto L_801B67AC; case 0x801B6854u: goto L_801B6854; default: return; }
L_801B6770:
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[3].d = v; c->ps1[3] = v;  }
goto L_801B67B4;
L_801B6780:
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
goto L_801B67B4;
L_801B6790:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[2].d=c->ps1[2]=0x0.0p+0;
goto L_801B67B4;
L_801B679C:
c->f[2].d=c->ps1[2]=0x1.0000000000000p-2;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[3].d = v; c->ps1[3] = v;  }
goto L_801B67B4;
L_801B67AC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
L_801B67B4:
{ uint32_t x = c->r[28], y = c->r[26], r = x + y; c->r[6] = r; }
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[6] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[24] = c->r[6] + (uint32_t)32;
c->f[1].d=c->ps1[1]=0x1.e000000000000p+5;
c->r[4] = 0x10u;
{ uint32_t ea = (c->r[6] + (uint32_t)44); STF32(ea, c->f[2].d); } 
c->r[0] = 0x1u;
c->r[3] = c->r[24];
{ uint32_t ea = (c->r[6] + (uint32_t)48); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)52); STF32(ea, c->f[0].d); } 
ST32((c->r[6] + (uint32_t)56), c->r[5]); 
{ uint32_t ea = (c->r[6] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[5] = LD32((c->r[1] + (uint32_t)12));
c->r[5] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
ST32((c->r[6] + (uint32_t)60), c->r[5]); 
ST32((c->r[6] + (uint32_t)64), c->r[4]); 
ST32((c->r[6] + (uint32_t)68), c->r[0]); 
c->r[12] = LD32((c->r[24] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)16));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B682Cu; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[24];
c->r[12] = LD32((c->r[24] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6840u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[24];
c->r[12] = LD32((c->r[24] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6854u; if(!ddFrameVirtual(c,t))return; }
L_801B6854:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[25] = c->r[25] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 2);
c->r[26] = c->r[26] + (uint32_t)40;
if ((CRB(0))) {  goto L_801B6710; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[24] = LD32(ea + 0); c->r[25] = LD32(ea + 4); c->r[26] = LD32(ea + 8); c->r[27] = LD32(ea + 12); c->r[28] = LD32(ea + 16); c->r[29] = LD32(ea + 20); c->r[30] = LD32(ea + 24); c->r[31] = LD32(ea + 28); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_801B7000(CPU* c) {
// frameFast132: this virtual frame belongs to a private stack. Preserve
// its bit layout and paired-single quantization; validate the span once.
{const u32 sp132=c->r[1]-112u;
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-120u){
 auto* w=p<u32>(sp132);
 w[0]=c->r[1]; c->r[1]=sp132; c->r[0]=c->lr; w[29]=c->lr;
 w[24]=u32(c->f[31].u>>32); w[25]=u32(c->f[31].u);
 {float a=float(c->f[31].d),b=float(c->ps1[31]); __builtin_memcpy(w+26,&a,4); __builtin_memcpy(w+27,&b,4);}
 __builtin_memcpy(w+9,c->r+17,60);
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[17]); ST32(ea + 4, c->r[18]); ST32(ea + 8, c->r[19]); ST32(ea + 12, c->r[20]); ST32(ea + 16, c->r[21]); ST32(ea + 20, c->r[22]); ST32(ea + 24, c->r[23]); ST32(ea + 28, c->r[24]); ST32(ea + 32, c->r[25]); ST32(ea + 36, c->r[26]); ST32(ea + 40, c->r[27]); ST32(ea + 44, c->r[28]); ST32(ea + 48, c->r[29]); ST32(ea + 52, c->r[30]); ST32(ea + 56, c->r[31]); } 
}}
c->r[31] = c->r[5];
c->r[30] = c->r[4];
c->r[29] = c->r[3];
c->r[17] = 0x0u;
c->r[4] = c->r[31];
c->lr = 0x801B7030u; fn_801C4D1C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B71C0; }
;
c->r[18] = 0x0u;
c->r[4] = ROTL(c->r[31], 3) & 0xFFFFFFF8u;
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[0]=p32(tab8033DDC0);
c->r[19] = c->r[18];
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[17] = r; }
// J136: PAL 801B7054..710C. Materialize the two clip cursors once each.
 // The next two catalog lookups hit the same pointer, and the only writes
 // between them target the private PPC scratch frame. Keep rounding, wrap,
 // both PS halves, scratch words and the live-out registers.
 if(frameCtx && c->r[29]==p32(frameCtx->raw) && c->r[31]<152 &&
    !(c->r[1]&3u) && c->r[1]>=0x100000u && c->r[1]<=0x80000000u-32u &&
    p32(tab8033DDC0)>=0x100000u && p32(tab8033DDC0)<=0x80000000u-sizeof(tab8033DDC0)){
    auto*scratch=p<u32>(c->r[1]);
    for(unsigned j=0;j<2;++j){
        unsigned id=tab8033DDC0[2*c->r[31]+j];
        c->r[4]=id;wr(c->r[29]+616,id);
        if(!id)continue;
        c->r[3]=c->r[29];c->lr=0x801B7070u;fn_801BD1D4(c);
        if(!c->r[3])continue;
        const int length=LDS16(c->r[3]+6);
        const int index=FCTIWZ(float(fma(c->f[31].d,double(length),0.5)));
        const int cursor=index==length ? 0 : index;
        scratch[2]=0x43300000u;scratch[3]=u32(length)^0x80000000u;
        scratch[4]=0xfff80000u;scratch[5]=u32(index);
        scratch[6]=0x43300000u;scratch[7]=u32(cursor)^0x80000000u;
        c->f[2].d=c->f[1].d=0x1.0000080000000p+52;
        c->ps1[1]=double(length);
        c->f[0].d=c->ps1[0]=float(cursor);
        c->r[20]=u32(cursor);c->r[3]=4*id;c->lr=0x801B70C4u;
        wr(c->r[29]+288+4*id,float(cursor));
    }
    c->r[18]=2;c->r[19]=8;
 }else{
L_801B7054:
c->r[0] = LD32((c->r[17] + c->r[19]));
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801B7100; }
c->r[3] = c->r[29];
c->lr = 0x801B7070u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B7100; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B7084u; fn_801BD1D4(c);
c->r[4] = LDS16((c->r[3] + (uint32_t)6));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[3] = c->r[29];
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[20] = LD32((c->r[1] + (uint32_t)20));
c->lr = 0x801B70C4u; fn_801BD1D4(c);
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[20], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B70D4; }
c->r[20] = 0x0u;
L_801B70D4:
c->r[0] = c->r[20] ^ 0x80000000u;
c->r[3] = 0x43300000u;
ST32((c->r[1] + (uint32_t)28), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)616));
ST32((c->r[1] + (uint32_t)24), c->r[3]); 
c->f[1].d=0x1.0000080000000p+52;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
c->r[0] = c->r[3] + (uint32_t)288;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B7100:
c->r[18] = c->r[18] + (uint32_t)1;
c->r[19] = c->r[19] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[18], 2);
if ((CRB(0))) {  goto L_801B7054; }
 }
c->r[0] = c->r[29] + (uint32_t)1304;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B71BC; }
c->r[3] = c->r[29];
{
 const u32 st=LD32(c->r[3]+168),sp=c->r[1];
 if(st!=130&&st!=131&&st!=133&&!(sp&3u)&&sp>=0x100020u&&sp<=0x7ffffff8u){
  auto *w=p<u32>(sp-32);
  w[4]=sp; w[7]=c->r[31]; w[0]=sp;
  w[9]=c->lr=c->r[0]=0x801B7134u;
  c->r[3]=0;c->cr[0]=CMPS(int32_t(st),131);
 }else{
c->lr = 0x801B7124u; fn_801BFA9C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 2);
if ((CRB(2))) { goto L_801B713C; }
c->r[3] = c->r[29];
c->lr = 0x801B7134u; fn_801BFBE8(c);
 }}

c->cr[0] = CMPS((int32_t)c->r[3], 2);
if ((!CRB(2))) { goto L_801B716C; }
L_801B713C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B716C; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B716C; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B716C; }
c->r[0] = 0x78u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
L_801B716C:
c->r[3] = c->r[29];
c->lr = 0x801B7174u; fn_801BFB0C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 2);
if ((CRB(2))) { goto L_801B718C; }
c->r[3] = c->r[29];
c->lr = 0x801B7184u; fn_801BFCA4(c);
c->cr[0] = CMPS((int32_t)c->r[3], 2);
if ((!CRB(2))) { goto L_801B71BC; }
L_801B718C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B71BC; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B71BC; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B71BC; }
c->r[0] = 0x6Fu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
L_801B71BC:
c->r[17] = 0x1u;
L_801B71C0:
c->r[3] = c->r[30];
c->r[12] = LD32((c->r[30] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B71D4u; if(!ddFrameVirtual(c,t))return; }
c->cr[0] = CMPS((int32_t)c->r[17], 0);
if ((!CRB(2))) { goto L_801B87E8; }
c->r[0] = c->r[31] + (uint32_t)-136;
;
c->r[3] = (uint32_t)((int32_t)c->r[0] * 3);
c->r[0] = ROTL(c->r[31], 3) & 0xFFFFFFF8u;
c->r[28]=p32(tab8033DDC0);
c->r[19] = c->r[31] + (uint32_t)-106;
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[27] = r; }
c->r[26] = c->r[31] + (uint32_t)-63;
c->r[25] = c->r[31] + (uint32_t)1;
c->r[24] = c->r[3] + (uint32_t)50;
c->r[21] = 0x0u;
c->r[20] = 0x0u;
c->r[22] = 0x0u;
c->r[18]=p32(tab803D8EF0);
L_801B7214:
c->r[4] = LD32((c->r[27] + c->r[22]));
c->r[3] = c->r[29];
c->lr = 0x801B7220u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B84C8; }
c->r[3] = c->r[29];
c->r[4] = c->r[31];
c->lr = 0x801B7234u; fn_801BFE70(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B84C8; }
c->r[3] = c->r[29];
c->r[4] = c->r[31];
c->lr = 0x801B7248u; fn_801BF9BC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B84C8; }
c->cr[0] = CMPS((int32_t)c->r[31], 73);
if ((CRB(2))) { goto L_801B84C8; }
if ((!CRB(0))) { goto L_801B7264; }
c->cr[0] = CMPS((int32_t)c->r[31], 70);
if ((CRB(2))) { goto L_801B84C8; }
L_801B7264:
{ uint32_t x = c->r[30], y = c->r[20], r = x + y; c->r[23] = r; }
c->r[0] = LD32((c->r[27] + c->r[22]));
{ uint32_t ea = (c->r[23] + (uint32_t)32); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B7280u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B72EC; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B7294u; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[5] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B72EC:
c->r[0] = LD32((c->r[23] + (uint32_t)68));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801B7A24; }
c->r[0] = c->r[29] + (uint32_t)1304;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = c->r[29];
c->r[4] = c->r[31];
c->lr = 0x801B7310u; fn_801BA04C(c);
c->r[0] = c->r[31] + (uint32_t)-96;
c->r[3] = LD32(c->r[27]);
c->cr[0] = CMPU(c->r[0], 0x1Fu);
ST32((c->r[29] + (uint32_t)616), c->r[3]); 
if ((CRB(1))) { goto L_801B84B4; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A868);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B733Cu: goto L_801B733C; case 0x801B741Cu: goto L_801B741C; case 0x801B7478u: goto L_801B7478; case 0x801B751Cu: goto L_801B751C; case 0x801B75ECu: goto L_801B75EC; case 0x801B7684u: goto L_801B7684; case 0x801B771Cu: goto L_801B771C; case 0x801B78C0u: goto L_801B78C0; case 0x801B7A80u: goto L_801B7A80; case 0x801B7AB4u: goto L_801B7AB4; case 0x801B7BB4u: goto L_801B7BB4; case 0x801B7CB4u: goto L_801B7CB4; case 0x801B7CE8u: goto L_801B7CE8; case 0x801B7D1Cu: goto L_801B7D1C; case 0x801B7DD8u: goto L_801B7DD8; case 0x801B7E0Cu: goto L_801B7E0C; case 0x801B7F14u: goto L_801B7F14; case 0x801B7F48u: goto L_801B7F48; case 0x801B8050u: goto L_801B8050; case 0x801B810Cu: goto L_801B810C; case 0x801B8140u: goto L_801B8140; case 0x801B81FCu: goto L_801B81FC; case 0x801B8230u: goto L_801B8230; case 0x801B8264u: goto L_801B8264; case 0x801B82D0u: goto L_801B82D0; case 0x801B8344u: goto L_801B8344; case 0x801B83B0u: goto L_801B83B0; case 0x801B83E4u: goto L_801B83E4; case 0x801B8418u: goto L_801B8418; case 0x801B844Cu: goto L_801B844C; case 0x801B84B4u: goto L_801B84B4; case 0x801B8500u: goto L_801B8500; case 0x801B85A0u: goto L_801B85A0; case 0x801B863Cu: goto L_801B863C; case 0x801B86DCu: goto L_801B86DC; case 0x801B8764u: goto L_801B8764; case 0x801B87E8u: goto L_801B87E8; default: return; }
L_801B733C:
c->lr = 0x801B7340u; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)79));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B7350u; fn_801BD1D4(c);
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = 0x43300000u;
c->r[4] = c->r[17] ^ 0x80000000u;
c->r[5] = LD32((c->r[29] + (uint32_t)616));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[4]); 
c->r[4] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[3]); 
c->r[4] = c->r[4] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[4]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
ST32((c->r[1] + (uint32_t)16), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[4].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->r[4] = LD8((c->r[18] + c->r[19]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[4];
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B7414; }
c->cr[0] = CMPS((int32_t)c->r[4], 104);
if ((!CRB(0))) { goto L_801B7400; }
c->cr[0] = CMPS((int32_t)c->r[4], 7);
if ((!CRB(0))) { goto L_801B73F4; }
c->cr[0] = CMPS((int32_t)c->r[4], 5);
if ((!CRB(0))) { goto L_801B7414; }
goto L_801B84B4;
L_801B73F4:
c->cr[0] = CMPS((int32_t)c->r[4], 96);
if ((!CRB(0))) { goto L_801B7414; }
goto L_801B84B4;
L_801B7400:
c->cr[0] = CMPS((int32_t)c->r[4], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[4], 121);
if ((!CRB(0))) { goto L_801B7414; }
goto L_801B84B4;
L_801B7414:
ST32((c->r[29] + (uint32_t)1288), c->r[4]); 
goto L_801B84B4;
L_801B741C:
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)28));
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)140));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801B84B4; }
c->r[4] = LD32((c->r[29] + (uint32_t)1248));
c->r[0] = 0x0u;
c->r[3] = LD8((c->r[4] + (uint32_t)112));
c->r[3] = c->r[3] | 0x2u;
ST8((c->r[4] + (uint32_t)112), c->r[3]); 
c->r[3] = LD8((c->r[4] + (uint32_t)112));
c->r[3] = c->r[3] | 0x4u;
ST8((c->r[4] + (uint32_t)112), c->r[3]); 
c->r[3] = LD32((c->r[29] + (uint32_t)1248));
ST32((c->r[3] + (uint32_t)116), c->r[0]); 
goto L_801B84B4;
L_801B7478:
c->lr = 0x801B747Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)88));
c->r[0] = 0x43300000u;
c->r[4] = LD32((c->r[29] + (uint32_t)616));
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
c->r[3] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
c->r[0] = c->r[3] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B7514; }
c->cr[0] = CMPS((int32_t)c->r[26], 104);
if ((!CRB(0))) { goto L_801B7500; }
c->cr[0] = CMPS((int32_t)c->r[26], 7);
if ((!CRB(0))) { goto L_801B74F4; }
c->cr[0] = CMPS((int32_t)c->r[26], 5);
if ((!CRB(0))) { goto L_801B7514; }
goto L_801B84B4;
L_801B74F4:
c->cr[0] = CMPS((int32_t)c->r[26], 96);
if ((!CRB(0))) { goto L_801B7514; }
goto L_801B84B4;
L_801B7500:
c->cr[0] = CMPS((int32_t)c->r[26], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[26], 121);
if ((!CRB(0))) { goto L_801B7514; }
goto L_801B84B4;
L_801B7514:
ST32((c->r[29] + (uint32_t)1288), c->r[26]); 
goto L_801B84B4;
L_801B751C:
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B7528u; fn_801BD1D4(c);
c->r[17] = LDS16((c->r[3] + (uint32_t)6));
c->lr = 0x801B7530u; fn_801BDCAC(c);
c->r[4] = LD8((c->r[3] + (uint32_t)88));
c->r[3] = 0x43300000u;
c->r[5] = LD32((c->r[29] + (uint32_t)616));
c->r[0] = c->r[17] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[4]); 
c->r[4] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[3]); 
c->r[4] = c->r[4] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[4]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)16), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B75E4; }
c->cr[0] = CMPS((int32_t)c->r[26], 104);
if ((!CRB(0))) { goto L_801B75D0; }
c->cr[0] = CMPS((int32_t)c->r[26], 7);
if ((!CRB(0))) { goto L_801B75C4; }
c->cr[0] = CMPS((int32_t)c->r[26], 5);
if ((!CRB(0))) { goto L_801B75E4; }
goto L_801B84B4;
L_801B75C4:
c->cr[0] = CMPS((int32_t)c->r[26], 96);
if ((!CRB(0))) { goto L_801B75E4; }
goto L_801B84B4;
L_801B75D0:
c->cr[0] = CMPS((int32_t)c->r[26], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[26], 121);
if ((!CRB(0))) { goto L_801B75E4; }
goto L_801B84B4;
L_801B75E4:
ST32((c->r[29] + (uint32_t)1288), c->r[26]); 
goto L_801B84B4;
L_801B75EC:
c->lr = 0x801B75F0u; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)81));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B7600u; fn_801BD1D4(c);
c->r[4] = 0x43300000u;
c->r[5] = c->r[17] ^ 0x80000000u;
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = LD32((c->r[29] + (uint32_t)616));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = c->r[3] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[3]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x6Fu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7684:
c->lr = 0x801B7688u; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)69));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B7698u; fn_801BD1D4(c);
c->r[4] = 0x43300000u;
c->r[5] = c->r[17] ^ 0x80000000u;
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = LD32((c->r[29] + (uint32_t)616));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = c->r[3] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[3]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x6Eu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B771C:
c->r[0] = LD32((c->r[29] + (uint32_t)220));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801B77D8; }
c->lr = 0x801B772Cu; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)93));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B773Cu; fn_801BD1D4(c);
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)28), c->r[17]); 
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->r[4] = LD32((c->r[29] + (uint32_t)220));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B77CC; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B77CC; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B77C8; }
c->cr[0] = CMPS((int32_t)c->r[4], 104);
if ((!CRB(0))) { goto L_801B77B4; }
c->cr[0] = CMPS((int32_t)c->r[4], 7);
if ((!CRB(0))) { goto L_801B77A8; }
c->cr[0] = CMPS((int32_t)c->r[4], 5);
if ((!CRB(0))) { goto L_801B77C8; }
goto L_801B77CC;
L_801B77A8:
c->cr[0] = CMPS((int32_t)c->r[4], 96);
if ((!CRB(0))) { goto L_801B77C8; }
goto L_801B77CC;
L_801B77B4:
c->cr[0] = CMPS((int32_t)c->r[4], 123);
if ((!CRB(0))) { goto L_801B77CC; }
c->cr[0] = CMPS((int32_t)c->r[4], 121);
if ((!CRB(0))) { goto L_801B77C8; }
goto L_801B77CC;
L_801B77C8:
ST32((c->r[29] + (uint32_t)1288), c->r[4]); 
L_801B77CC:
c->r[0] = 0x0u;
ST32((c->r[29] + (uint32_t)220), c->r[0]); 
goto L_801B84B4;
L_801B77D8:
 // Use the same completion path as the unladen passenger. This only
 // suppresses the early item blend for the weighted return to the rear.
 // Keep both equipment pointers live throughout, and let DoItem select
 // 0x68 from the actual item once BOTH participants have landed.
 if(frameCtx && frameCtx->exchange && c->r[29]==p32(frameCtx->raw) &&
    ddstate::changeBack(rd<int>(c->r[29]+0xa8)))goto L_801B84B4;
c->r[0] = LD8((c->r[29] + (uint32_t)184));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B84B4; }
c->lr = 0x801B77E8u; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)75));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B77F8u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B7808u; fn_801BD1D4(c);
c->r[4] = 0x43300000u;
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
ST32((c->r[1] + (uint32_t)28), c->r[17]); 
c->r[0] = c->r[0] ^ 0x80000000u;
c->f[2].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->f[1].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[31].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[3] = c->r[29];
c->lr = 0x801B7850u; fn_801C4E10(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B788C; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x70u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B788C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x6Fu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B78C0:
c->lr = 0x801B78C4u; fn_801BDCAC(c);
c->r[17] = LD8((c->r[3] + (uint32_t)72));
c->r[3] = c->r[29];
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B78D4u; fn_801BD1D4(c);
c->r[4] = 0x43300000u;
c->r[5] = c->r[17] ^ 0x80000000u;
c->r[0] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = LD32((c->r[29] + (uint32_t)616));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = c->r[3] + (uint32_t)288;
{ uint32_t ea = (c->r[29] + c->r[3]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801B84B4; }
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7934u; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B7988; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x73u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7988:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7998u; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B79F0; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x74u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B79F0:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x70u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7A24:
c->r[0] = c->r[29] + (uint32_t)1416;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B7A40; }
c->r[0] = LD8((c->r[29] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_801B84C8; }
goto L_801B7A5C;
L_801B7A40:
c->r[0] = c->r[29] + (uint32_t)1528;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B7A5C; }
c->cr[0] = CMPS((int32_t)c->r[31], 128);
if ((!CRB(0))) { goto L_801B7A5C; }
c->cr[0] = CMPS((int32_t)c->r[31], 126);
if ((!CRB(0))) { goto L_801B84C8; }
L_801B7A5C:
c->r[0] = c->r[31] + (uint32_t)-5;
c->cr[0] = CMPU(c->r[0], 0x8Fu);
if ((CRB(1))) { goto L_801B84B4; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A628);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B733Cu: goto L_801B733C; case 0x801B741Cu: goto L_801B741C; case 0x801B7478u: goto L_801B7478; case 0x801B751Cu: goto L_801B751C; case 0x801B75ECu: goto L_801B75EC; case 0x801B7684u: goto L_801B7684; case 0x801B771Cu: goto L_801B771C; case 0x801B78C0u: goto L_801B78C0; case 0x801B7A80u: goto L_801B7A80; case 0x801B7AB4u: goto L_801B7AB4; case 0x801B7BB4u: goto L_801B7BB4; case 0x801B7CB4u: goto L_801B7CB4; case 0x801B7CE8u: goto L_801B7CE8; case 0x801B7D1Cu: goto L_801B7D1C; case 0x801B7DD8u: goto L_801B7DD8; case 0x801B7E0Cu: goto L_801B7E0C; case 0x801B7F14u: goto L_801B7F14; case 0x801B7F48u: goto L_801B7F48; case 0x801B8050u: goto L_801B8050; case 0x801B810Cu: goto L_801B810C; case 0x801B8140u: goto L_801B8140; case 0x801B81FCu: goto L_801B81FC; case 0x801B8230u: goto L_801B8230; case 0x801B8264u: goto L_801B8264; case 0x801B82D0u: goto L_801B82D0; case 0x801B8344u: goto L_801B8344; case 0x801B83B0u: goto L_801B83B0; case 0x801B83E4u: goto L_801B83E4; case 0x801B8418u: goto L_801B8418; case 0x801B844Cu: goto L_801B844C; case 0x801B84B4u: goto L_801B84B4; case 0x801B8500u: goto L_801B8500; case 0x801B85A0u: goto L_801B85A0; case 0x801B863Cu: goto L_801B863C; case 0x801B86DCu: goto L_801B86DC; case 0x801B8764u: goto L_801B8764; case 0x801B87E8u: goto L_801B87E8; default: return; }
L_801B7A80:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x3u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7AB4:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7AC4u; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B7B18; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x71u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7B18:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7B28u; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B7B80; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x72u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7B80:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x6Fu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7BB4:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7BC4u; fn_802B15A0(c);
c->r[5] = 0x0u;
c->r[0] = 0x10000u;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B7C18; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x73u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7C18:
c->r[4] = LD32((c->r[29] + (uint32_t)148));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32(c->r[4]);
c->lr = 0x801B7C28u; fn_802B15A0(c);
c->r[5] = 0x10000u;
c->r[6] = 0x0u;
c->r[0] = c->r[5] + (uint32_t)-32768;
c->r[0] = c->r[3] & c->r[0];
c->r[4] = c->r[4] & c->r[6];
c->r[3] = c->r[4] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B7C80; }
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x74u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7C80:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x70u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7CB4:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x6Fu;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7CE8:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x45u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7D1C:
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801B7DD8; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-2;
c->r[17] = c->r[23] + (uint32_t)32;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[23] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[4] = 0x10u;
c->f[0].d=c->ps1[0]=0x1.5555560000000p-4;
c->r[0] = 0x1u;
{ uint32_t ea = (c->r[23] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[17];
c->f[1].d=c->ps1[1]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[23] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[23] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[23] + (uint32_t)52); STF32(ea, c->f[0].d); } 
ST32((c->r[23] + (uint32_t)56), c->r[5]); 
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); } 
c->r[5] = LD32((c->r[1] + (uint32_t)28));
c->r[5] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
ST32((c->r[23] + (uint32_t)60), c->r[5]); 
ST32((c->r[23] + (uint32_t)64), c->r[4]); 
ST32((c->r[23] + (uint32_t)68), c->r[0]); 
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)16));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7DACu; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7DC0u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7DD4u; if(!ddFrameVirtual(c,t))return; }
goto L_801B84B4;
L_801B7DD8:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x3u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7E0C:
c->r[0] = c->r[29] + (uint32_t)1416;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(2))) { goto L_801B84B4; }
c->r[0] = c->r[29] + (uint32_t)1528;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B7EE0; }
c->r[0] = 0x3u;
;
ST32((c->r[29] + (uint32_t)1280), c->r[0]); 
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[29];
c->r[0] = LD32((c->r[29] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B7E48u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = 0x0u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7E64u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[29];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B7E80u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = 0x1u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7E9Cu; if(!ddFrameVirtual(c,t))return; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+4;
c->r[3] = c->r[29];
c->r[5] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = LD32((c->r[28] + (uint32_t)28));
{ uint32_t ea = (c->r[5] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x801B7EB4u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[28] + (uint32_t)24));
c->r[17] = c->r[3];
c->r[3] = c->r[29];
c->lr = 0x801B7EC4u; fn_801BD1D4(c);
c->r[4] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)640));
c->r[5] = c->r[17];
c->r[6] = 0x0u;
c->r[7] = 0x0u;
c->lr = 0x801B7EDCu; fn_801A1800(c);
goto L_801B84B4;
L_801B7EE0:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x3u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7F14:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x4u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B7F48:
c->r[0] = c->r[29] + (uint32_t)1416;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(2))) { goto L_801B84B4; }
c->r[0] = c->r[29] + (uint32_t)1528;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((!CRB(2))) { goto L_801B801C; }
c->r[0] = 0x4u;
;
ST32((c->r[29] + (uint32_t)1280), c->r[0]); 
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[29];
c->r[0] = LD32((c->r[29] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B7F84u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = 0x0u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7FA0u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[29] + (uint32_t)168));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[29];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B7FBCu; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = 0x1u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B7FD8u; if(!ddFrameVirtual(c,t))return; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+4;
c->r[3] = c->r[29];
c->r[5] = LD32((c->r[29] + (uint32_t)1236));
c->r[4] = LD32((c->r[28] + (uint32_t)36));
{ uint32_t ea = (c->r[5] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x801B7FF0u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[28] + (uint32_t)32));
c->r[17] = c->r[3];
c->r[3] = c->r[29];
c->lr = 0x801B8000u; fn_801BD1D4(c);
c->r[4] = c->r[3];
c->r[3] = LD32((c->r[29] + (uint32_t)644));
c->r[5] = c->r[17];
c->r[6] = 0x0u;
c->r[7] = 0x0u;
c->lr = 0x801B8018u; fn_801A1800(c);
goto L_801B84B4;
L_801B801C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x4u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B8050:
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801B810C; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-2;
c->r[17] = c->r[23] + (uint32_t)32;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[23] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[4] = 0x10u;
c->f[0].d=c->ps1[0]=0x1.5555560000000p-4;
c->r[0] = 0x1u;
{ uint32_t ea = (c->r[23] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[17];
c->f[1].d=c->ps1[1]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[23] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[23] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[23] + (uint32_t)52); STF32(ea, c->f[0].d); } 
ST32((c->r[23] + (uint32_t)56), c->r[5]); 
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); } 
c->r[5] = LD32((c->r[1] + (uint32_t)28));
c->r[5] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
ST32((c->r[23] + (uint32_t)60), c->r[5]); 
ST32((c->r[23] + (uint32_t)64), c->r[4]); 
ST32((c->r[23] + (uint32_t)68), c->r[0]); 
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)16));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B80E0u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B80F4u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B8108u; if(!ddFrameVirtual(c,t))return; }
goto L_801B84B4;
L_801B810C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x4u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B8140:
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801B81FC; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-2;
c->r[17] = c->r[23] + (uint32_t)32;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[23] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[4] = 0x10u;
c->f[0].d=c->ps1[0]=0x1.5555560000000p-4;
c->r[0] = 0x1u;
{ uint32_t ea = (c->r[23] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[17];
c->f[1].d=c->ps1[1]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[23] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[23] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[23] + (uint32_t)52); STF32(ea, c->f[0].d); } 
ST32((c->r[23] + (uint32_t)56), c->r[5]); 
{ uint32_t ea = (c->r[23] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); } 
c->r[5] = LD32((c->r[1] + (uint32_t)28));
c->r[5] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
ST32((c->r[23] + (uint32_t)60), c->r[5]); 
ST32((c->r[23] + (uint32_t)64), c->r[4]); 
ST32((c->r[23] + (uint32_t)68), c->r[0]); 
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)16));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B81D0u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B81E4u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[17];
c->r[12] = LD32((c->r[17] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B81F8u; if(!ddFrameVirtual(c,t))return; }
goto L_801B84B4;
L_801B81FC:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x0u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B8230:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x0u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B8264:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B82C8; }
c->cr[0] = CMPS((int32_t)c->r[25], 104);
if ((!CRB(0))) { goto L_801B82B4; }
c->cr[0] = CMPS((int32_t)c->r[25], 7);
if ((!CRB(0))) { goto L_801B82A8; }
c->cr[0] = CMPS((int32_t)c->r[25], 5);
if ((!CRB(0))) { goto L_801B82C8; }
goto L_801B84B4;
L_801B82A8:
c->cr[0] = CMPS((int32_t)c->r[25], 96);
if ((!CRB(0))) { goto L_801B82C8; }
goto L_801B84B4;
L_801B82B4:
c->cr[0] = CMPS((int32_t)c->r[25], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[25], 121);
if ((!CRB(0))) { goto L_801B82C8; }
goto L_801B84B4;
L_801B82C8:
ST32((c->r[29] + (uint32_t)1288), c->r[25]); 
goto L_801B84B4;
L_801B82D0:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->r[4] = LD8((c->r[18] + c->r[19]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[4];
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B833C; }
c->cr[0] = CMPS((int32_t)c->r[4], 104);
if ((!CRB(0))) { goto L_801B8328; }
c->cr[0] = CMPS((int32_t)c->r[4], 7);
if ((!CRB(0))) { goto L_801B831C; }
c->cr[0] = CMPS((int32_t)c->r[4], 5);
if ((!CRB(0))) { goto L_801B833C; }
goto L_801B84B4;
L_801B831C:
c->cr[0] = CMPS((int32_t)c->r[4], 96);
if ((!CRB(0))) { goto L_801B833C; }
goto L_801B84B4;
L_801B8328:
c->cr[0] = CMPS((int32_t)c->r[4], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[4], 121);
if ((!CRB(0))) { goto L_801B833C; }
goto L_801B84B4;
L_801B833C:
ST32((c->r[29] + (uint32_t)1288), c->r[4]); 
goto L_801B84B4;
L_801B8344:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B83A8; }
c->cr[0] = CMPS((int32_t)c->r[26], 104);
if ((!CRB(0))) { goto L_801B8394; }
c->cr[0] = CMPS((int32_t)c->r[26], 7);
if ((!CRB(0))) { goto L_801B8388; }
c->cr[0] = CMPS((int32_t)c->r[26], 5);
if ((!CRB(0))) { goto L_801B83A8; }
goto L_801B84B4;
L_801B8388:
c->cr[0] = CMPS((int32_t)c->r[26], 96);
if ((!CRB(0))) { goto L_801B83A8; }
goto L_801B84B4;
L_801B8394:
c->cr[0] = CMPS((int32_t)c->r[26], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[26], 121);
if ((!CRB(0))) { goto L_801B83A8; }
goto L_801B84B4;
L_801B83A8:
ST32((c->r[29] + (uint32_t)1288), c->r[26]); 
goto L_801B84B4;
L_801B83B0:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x33u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B83E4:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x36u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B8418:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = 0x87u;
ST32((c->r[29] + (uint32_t)1288), c->r[0]); 
goto L_801B84B4;
L_801B844C:
c->r[0] = LD32((c->r[29] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[0] = LD32((c->r[29] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801B84B4; }
c->r[3] = LD32((c->r[29] + (uint32_t)168));
c->r[0] = LD32((c->r[29] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B84B0; }
c->cr[0] = CMPS((int32_t)c->r[24], 104);
if ((!CRB(0))) { goto L_801B849C; }
c->cr[0] = CMPS((int32_t)c->r[24], 7);
if ((!CRB(0))) { goto L_801B8490; }
c->cr[0] = CMPS((int32_t)c->r[24], 5);
if ((!CRB(0))) { goto L_801B84B0; }
goto L_801B84B4;
L_801B8490:
c->cr[0] = CMPS((int32_t)c->r[24], 96);
if ((!CRB(0))) { goto L_801B84B0; }
goto L_801B84B4;
L_801B849C:
c->cr[0] = CMPS((int32_t)c->r[24], 123);
if ((!CRB(0))) { goto L_801B84B4; }
c->cr[0] = CMPS((int32_t)c->r[24], 121);
if ((!CRB(0))) { goto L_801B84B0; }
goto L_801B84B4;
L_801B84B0:
ST32((c->r[29] + (uint32_t)1288), c->r[24]); 
L_801B84B4:
c->r[3] = c->r[23] + (uint32_t)32;
c->r[12] = LD32((c->r[23] + (uint32_t)36));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B84C8u; if(!ddFrameVirtual(c,t))return; }
L_801B84C8:
c->r[21] = c->r[21] + (uint32_t)1;
c->r[22] = c->r[22] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[21], 2);
c->r[20] = c->r[20] + (uint32_t)40;
if ((CRB(0))) {  goto L_801B7214; }
c->r[0] = c->r[31] + (uint32_t)-38;
c->cr[0] = CMPU(c->r[0], 0x4Eu);
if ((CRB(1))) { goto L_801B87E8; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A4EC);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B733Cu: goto L_801B733C; case 0x801B741Cu: goto L_801B741C; case 0x801B7478u: goto L_801B7478; case 0x801B751Cu: goto L_801B751C; case 0x801B75ECu: goto L_801B75EC; case 0x801B7684u: goto L_801B7684; case 0x801B771Cu: goto L_801B771C; case 0x801B78C0u: goto L_801B78C0; case 0x801B7A80u: goto L_801B7A80; case 0x801B7AB4u: goto L_801B7AB4; case 0x801B7BB4u: goto L_801B7BB4; case 0x801B7CB4u: goto L_801B7CB4; case 0x801B7CE8u: goto L_801B7CE8; case 0x801B7D1Cu: goto L_801B7D1C; case 0x801B7DD8u: goto L_801B7DD8; case 0x801B7E0Cu: goto L_801B7E0C; case 0x801B7F14u: goto L_801B7F14; case 0x801B7F48u: goto L_801B7F48; case 0x801B8050u: goto L_801B8050; case 0x801B810Cu: goto L_801B810C; case 0x801B8140u: goto L_801B8140; case 0x801B81FCu: goto L_801B81FC; case 0x801B8230u: goto L_801B8230; case 0x801B8264u: goto L_801B8264; case 0x801B82D0u: goto L_801B82D0; case 0x801B8344u: goto L_801B8344; case 0x801B83B0u: goto L_801B83B0; case 0x801B83E4u: goto L_801B83E4; case 0x801B8418u: goto L_801B8418; case 0x801B844Cu: goto L_801B844C; case 0x801B84B4u: goto L_801B84B4; case 0x801B8500u: goto L_801B8500; case 0x801B85A0u: goto L_801B85A0; case 0x801B863Cu: goto L_801B863C; case 0x801B86DCu: goto L_801B86DC; case 0x801B8764u: goto L_801B8764; case 0x801B87E8u: goto L_801B87E8; default: return; }
L_801B8500:
c->r[18] = 0x0u;
c->r[17] = 0x0u;
L_801B8508:
c->r[0] = LD32((c->r[27] + c->r[17]));
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B851Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B858C; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B8530u; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[5] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B858C:
c->r[18] = c->r[18] + (uint32_t)1;
c->r[17] = c->r[17] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[18], 2);
if ((CRB(0))) {  goto L_801B8508; }
goto L_801B87E8;
L_801B85A0:
c->r[18] = 0x0u;
c->r[17] = 0x0u;
L_801B85A8:
c->r[0] = LD32((c->r[27] + c->r[17]));
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B85BCu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8628; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B85D0u; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[5] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[2].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B8628:
c->r[18] = c->r[18] + (uint32_t)1;
c->r[17] = c->r[17] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[18], 2);
if ((CRB(0))) {  goto L_801B85A8; }
goto L_801B87E8;
L_801B863C:
c->r[18] = 0x0u;
c->r[17] = 0x0u;
L_801B8644:
c->r[0] = LD32((c->r[27] + c->r[17]));
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B8658u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B86C8; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B866Cu; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[5] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[5]); 
c->r[0] = c->r[3] + (uint32_t)288;
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B86C8:
c->r[18] = c->r[18] + (uint32_t)1;
c->r[17] = c->r[17] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[18], 2);
if ((CRB(0))) {  goto L_801B8644; }
goto L_801B87E8;
L_801B86DC:
c->r[0] = LD32(c->r[27]);
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B86F0u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B87E8; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B8704u; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
{ uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[3] = r; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)288); STF32(ea, c->f[0].d); } 
goto L_801B87E8;
L_801B8764:
c->r[0] = LD32(c->r[27]);
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B8778u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B87E8; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B878Cu; fn_801BD1D4(c);
c->r[3] = LDS16((c->r[3] + (uint32_t)6));
c->r[4] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)24), c->r[4]); 
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
{ uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[3] = r; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[4]); 
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)288); STF32(ea, c->f[0].d); } 
L_801B87E8:
{const u32 sp132=c->r[1];
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-120u){
 const auto* w=p<u32>(sp132);
 {float b; __builtin_memcpy(&b,w+27,4); c->ps1[31]=double(b);}
 c->f[31].u=(uint64_t(w[24])<<32)|w[25];
 __builtin_memcpy(c->r+17,w+9,60); c->lr=c->r[0]=w[29]; c->r[1]+=112u;
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); c->r[17] = LD32(ea + 0); c->r[18] = LD32(ea + 4); c->r[19] = LD32(ea + 8); c->r[20] = LD32(ea + 12); c->r[21] = LD32(ea + 16); c->r[22] = LD32(ea + 20); c->r[23] = LD32(ea + 24); c->r[24] = LD32(ea + 28); c->r[25] = LD32(ea + 32); c->r[26] = LD32(ea + 36); c->r[27] = LD32(ea + 40); c->r[28] = LD32(ea + 44); c->r[29] = LD32(ea + 48); c->r[30] = LD32(ea + 52); c->r[31] = LD32(ea + 56); }
c->r[0] = LD32((c->r[1] + (uint32_t)116));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)112;
}}
RET();
}
static void fn_801BA04C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->cr[0] = CMPU(c->r[4], 0x95u);
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
if ((CRB(1))) { goto L_801BA2AC; }
;
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[4]=p32(tab8035AA98);
c->r[0] = LD32((c->r[4] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801BA078u: goto L_801BA078; case 0x801BA084u: goto L_801BA084; case 0x801BA08Cu: goto L_801BA08C; case 0x801BA098u: goto L_801BA098; case 0x801BA0A4u: goto L_801BA0A4; case 0x801BA0C8u: goto L_801BA0C8; case 0x801BA0D4u: goto L_801BA0D4; case 0x801BA0E0u: goto L_801BA0E0; case 0x801BA0ECu: goto L_801BA0EC; case 0x801BA0F8u: goto L_801BA0F8; case 0x801BA104u: goto L_801BA104; case 0x801BA110u: goto L_801BA110; case 0x801BA11Cu: goto L_801BA11C; case 0x801BA128u: goto L_801BA128; case 0x801BA134u: goto L_801BA134; case 0x801BA140u: goto L_801BA140; case 0x801BA14Cu: goto L_801BA14C; case 0x801BA158u: goto L_801BA158; case 0x801BA164u: goto L_801BA164; case 0x801BA170u: goto L_801BA170; case 0x801BA17Cu: goto L_801BA17C; case 0x801BA21Cu: goto L_801BA21C; case 0x801BA228u: goto L_801BA228; case 0x801BA258u: goto L_801BA258; case 0x801BA264u: goto L_801BA264; case 0x801BA270u: goto L_801BA270; case 0x801BA27Cu: goto L_801BA27C; case 0x801BA288u: goto L_801BA288; case 0x801BA294u: goto L_801BA294; case 0x801BA2A0u: goto L_801BA2A0; case 0x801BA2ACu: goto L_801BA2AC; default: return; }
L_801BA078:
c->lr = 0x801BA07Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)52));
goto L_801BA2B0;
L_801BA084:
c->r[3] = 0xAu;
goto L_801BA2B0;
L_801BA08C:
c->lr = 0x801BA090u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)53));
goto L_801BA2B0;
L_801BA098:
c->lr = 0x801BA09Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)54));
goto L_801BA2B0;
L_801BA0A4:
c->r[0] = LD32((c->r[3] + (uint32_t)224));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA0BC; }
c->lr = 0x801BA0B4u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)55));
goto L_801BA2B0;
L_801BA0BC:
c->lr = 0x801BA0C0u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)56));
goto L_801BA2B0;
L_801BA0C8:
c->lr = 0x801BA0CCu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)57));
goto L_801BA2B0;
L_801BA0D4:
c->lr = 0x801BA0D8u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)58));
goto L_801BA2B0;
L_801BA0E0:
c->lr = 0x801BA0E4u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)59));
goto L_801BA2B0;
L_801BA0EC:
c->lr = 0x801BA0F0u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)77));
goto L_801BA2B0;
L_801BA0F8:
c->lr = 0x801BA0FCu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)79));
goto L_801BA2B0;
L_801BA104:
c->lr = 0x801BA108u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)64));
goto L_801BA2B0;
L_801BA110:
c->lr = 0x801BA114u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)66));
goto L_801BA2B0;
L_801BA11C:
c->lr = 0x801BA120u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)67));
goto L_801BA2B0;
L_801BA128:
c->lr = 0x801BA12Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)68));
goto L_801BA2B0;
L_801BA134:
c->lr = 0x801BA138u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)70));
goto L_801BA2B0;
L_801BA140:
c->lr = 0x801BA144u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)69));
goto L_801BA2B0;
L_801BA14C:
c->lr = 0x801BA150u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)71));
goto L_801BA2B0;
L_801BA158:
c->lr = 0x801BA15Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)73));
goto L_801BA2B0;
L_801BA164:
c->lr = 0x801BA168u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)76));
goto L_801BA2B0;
L_801BA170:
c->lr = 0x801BA174u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)80));
goto L_801BA2B0;
L_801BA17C:
c->r[0] = LD32((c->r[3] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 108);
if ((!CRB(0))) { goto L_801BA1B4; }
c->cr[0] = CMPS((int32_t)c->r[0], 74);
if ((CRB(2))) { goto L_801BA1F8; }
if ((!CRB(0))) { goto L_801BA1A0; }
c->cr[0] = CMPS((int32_t)c->r[0], 71);
if ((CRB(2))) { goto L_801BA1F8; }
goto L_801BA210;
L_801BA1A0:
c->cr[0] = CMPS((int32_t)c->r[0], 93);
if ((!CRB(0))) { goto L_801BA210; }
c->cr[0] = CMPS((int32_t)c->r[0], 91);
if ((!CRB(0))) { goto L_801BA1F8; }
goto L_801BA210;
L_801BA1B4:
c->cr[0] = CMPS((int32_t)c->r[0], 117);
if ((CRB(2))) { goto L_801BA1E0; }
if ((!CRB(0))) { goto L_801BA1CC; }
c->cr[0] = CMPS((int32_t)c->r[0], 110);
if ((!CRB(0))) { goto L_801BA210; }
goto L_801BA1EC;
L_801BA1CC:
c->cr[0] = CMPS((int32_t)c->r[0], 125);
if ((!CRB(0))) { goto L_801BA210; }
c->cr[0] = CMPS((int32_t)c->r[0], 123);
if ((!CRB(0))) { goto L_801BA204; }
goto L_801BA210;
L_801BA1E0:
c->lr = 0x801BA1E4u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)81));
goto L_801BA2B0;
L_801BA1EC:
c->lr = 0x801BA1F0u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)78));
goto L_801BA2B0;
L_801BA1F8:
c->lr = 0x801BA1FCu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)65));
goto L_801BA2B0;
L_801BA204:
c->lr = 0x801BA208u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)85));
goto L_801BA2B0;
L_801BA210:
c->lr = 0x801BA214u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)78));
goto L_801BA2B0;
L_801BA21C:
c->lr = 0x801BA220u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)78));
goto L_801BA2B0;
L_801BA228:
c->r[0] = LD32((c->r[3] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 125);
if ((!CRB(0))) { goto L_801BA24C; }
c->cr[0] = CMPS((int32_t)c->r[0], 123);
if ((!CRB(0))) { goto L_801BA240; }
goto L_801BA24C;
L_801BA240:
c->lr = 0x801BA244u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)85));
goto L_801BA2B0;
L_801BA24C:
c->lr = 0x801BA250u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)78));
goto L_801BA2B0;
L_801BA258:
c->lr = 0x801BA25Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)82));
goto L_801BA2B0;
L_801BA264:
c->lr = 0x801BA268u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)83));
goto L_801BA2B0;
L_801BA270:
c->lr = 0x801BA274u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)84));
goto L_801BA2B0;
L_801BA27C:
c->lr = 0x801BA280u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)86));
goto L_801BA2B0;
L_801BA288:
c->lr = 0x801BA28Cu; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)87));
goto L_801BA2B0;
L_801BA294:
c->lr = 0x801BA298u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)87));
goto L_801BA2B0;
L_801BA2A0:
c->lr = 0x801BA2A4u; fn_801BDCAC(c);
c->r[3] = LD8((c->r[3] + (uint32_t)90));
goto L_801BA2B0;
L_801BA2AC:
c->r[3] = 0x5u;
L_801BA2B0:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BFF44(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 69);
if ((!CRB(0))) { goto L_801BFF60; }
c->cr[0] = CMPS((int32_t)c->r[4], 65);
if ((!CRB(0))) { goto L_801BFF58; }
goto L_801BFF60;
L_801BFF58:
c->r[3] = 0x1u;
RET();
L_801BFF60:
c->r[3] = 0x0u;
RET();
}
static void fn_801BFB0C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 132);
if ((CRB(2))) { goto L_801BFB50; }
if ((!CRB(0))) { goto L_801BFB3C; }
c->cr[0] = CMPS((int32_t)c->r[0], 128);
if ((CRB(2))) { goto L_801BFB50; }
goto L_801BFB78;
L_801BFB3C:
c->cr[0] = CMPS((int32_t)c->r[0], 136);
if ((!CRB(0))) { goto L_801BFB78; }
c->cr[0] = CMPS((int32_t)c->r[0], 134);
if ((!CRB(0))) { goto L_801BFB50; }
goto L_801BFB78;
L_801BFB50:
c->lr = 0x801BFB54u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)92));
c->r[5] = LDS16((c->r[31] + (uint32_t)194));
c->r[0] = (uint32_t)((int32_t)c->r[0] * 60);
{ int32_t x = (int32_t)c->r[5]; c->r[4] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
c->r[3] = ROTL(c->r[0], 1) & 0x1u;
{ uint32_t x = (uint32_t)~c->r[0], y = c->r[5]; uint64_t t = (uint64_t)x + y + 1; uint32_t r = (uint32_t)t; c->r[0] = r; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = c->r[4], y = c->r[3]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
c->r[3] = c->r[3] + (uint32_t)1;
goto L_801BFB7C;
L_801BFB78:
c->r[3] = 0x0u;
L_801BFB7C:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BFE70(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 85);
if ((!CRB(0))) { goto L_801BFE98; }
c->cr[0] = CMPS((int32_t)c->r[4], 5);
if ((!CRB(0))) { goto L_801BFE8C; }
c->cr[0] = CMPS((int32_t)c->r[4], 3);
if ((!CRB(0))) { goto L_801BFEAC; }
goto L_801BFEB4;
L_801BFE8C:
c->cr[0] = CMPS((int32_t)c->r[4], 79);
if ((!CRB(0))) { goto L_801BFEAC; }
goto L_801BFEB4;
L_801BFE98:
c->cr[0] = CMPS((int32_t)c->r[4], 113);
if ((!CRB(0))) { goto L_801BFEB4; }
c->cr[0] = CMPS((int32_t)c->r[4], 111);
if ((!CRB(0))) { goto L_801BFEAC; }
goto L_801BFEB4;
L_801BFEAC:
c->r[3] = 0x1u;
RET();
L_801BFEB4:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF9BC(CPU* c) {
c->cr[0] = CMPS((int32_t)c->r[4], 118);
if ((!CRB(0))) { goto L_801BF9D0; }
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BF9D8; }
goto L_801BF9E0;
L_801BF9D0:
c->cr[0] = CMPS((int32_t)c->r[4], 121);
if ((!CRB(0))) { goto L_801BF9E0; }
L_801BF9D8:
c->r[3] = 0x1u;
RET();
L_801BF9E0:
c->r[3] = 0x0u;
RET();
}
static void fn_801C4E10(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)180));
c->r[3] = LD32((c->r[3] + (uint32_t)124));
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[0], 0xFu);
if ((CRB(1))) { goto L_801C4E44; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035B660);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C4E3Cu: goto L_801C4E3C; case 0x801C4E44u: goto L_801C4E44; default: return; }
L_801C4E3C:
c->r[3] = 0x1u;
RET();
L_801C4E44:
c->r[3] = 0x0u;
RET();
}
static void fn_801B4F10(CPU* c) {
c->r[4] = 0x0u;
c->r[0] = 0x1u;
ST32((c->r[3] + (uint32_t)24), c->r[4]); 
ST32((c->r[3] + (uint32_t)36), c->r[0]); 
RET();
}
static void fn_801B687C(CPU* c) {
c->r[0] = 0x0u;
ST32((c->r[3] + (uint32_t)36), c->r[0]); 
RET();
}
static void fn_801BDE7C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = LD32((c->r[3] + (uint32_t)36));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BDF00; }
c->r[4] = LD32((c->r[3] + (uint32_t)24));
c->r[0] = LD32((c->r[3] + (uint32_t)32));
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[0] = r; }
ST32((c->r[3] + (uint32_t)24), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)24));
c->r[0] = LD32((c->r[3] + (uint32_t)28));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BDEF0; }
c->r[4] = c->r[4] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)12), c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p-4;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); } 
goto L_801BDF00;
L_801BDEF0:
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x1u;
{ uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); } 
ST32((c->r[3] + (uint32_t)36), c->r[0]); 
L_801BDF00:
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801CBF10(CPU* c) {
c->r[0] = 0x0u;
ST32((c->r[3] + (uint32_t)12), c->r[0]); 
ST32((c->r[3] + (uint32_t)8), c->r[0]); 
RET();
}
static void fn_801CBF20(CPU* c) {
 const u32 sp132=c->r[1]-32,ob132=c->r[3];
 if (!((sp132|ob132)&3u) && sp132>=0x100000u && sp132<=0x7fffffe0u &&
     ob132>=0x100000u && ob132<=0x7fffffe0u){
 auto* w=p<u32>(sp132);
 auto* o=p<u32>(ob132);
 // Clock181. Empty sidecar clocks are zero-initialized at restart.
 // Equipment and normal playback use the unit interval. The public
 // sample belongs to the prior tick. Preserve the private CPU and stack
 // exactly for the later command and publication passes as well.
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
 if(sp132+32u<=ob132||ob132+32u<=sp132){
    if((o[2]|o[3]|o[4]|o[5]|o[7])==0){
        unsigned fps;
        __asm__ volatile("vmrs %0,fpscr":"=r"(fps));
        if((fps&0xc00000u)!=0x800000u){
            w[0]=c->r[1];w[2]=0x43300000u;w[3]=0x80000000u;
            c->r[0]=c->r[4]=o[0]=0;c->cr[0]=8;
            static_assert(__builtin_offsetof(CPU,f)==128&&__builtin_offsetof(CPU,ps1)==384);
            __asm__ volatile("vstr %P0,[%1,#128]\n"
                             "vstr %P0,[%1,#136]\n"
                             "vstr %P0,[%1,#144]\n"
                             "vstr %P0,[%1,#152]\n"
                             "vstr %P0,[%1,#160]\n"
                             "vstr %P0,[%1,#168]\n"
                             "vstr %P0,[%1,#384]\n"
                             "vstr %P0,[%1,#392]\n"
                             "vstr %P0,[%1,#400]\n"
                             "vstr %P0,[%1,#408]\n"
                             "vstr %P0,[%1,#416]\n"
                             "vstr %P0,[%1,#424]\n"
                             "vcmp.f64 %P0,#0.0"::"w"(0.),"r"(c):"cc","memory");
            return;
        }
    }else if(o[3]==1u && !o[4] && o[5]==0x3f800000u && !o[7] &&
             o[2]<0x00ffffffu && o[6]-0x3a800000u<=0x43000000u-0x3a800000u){
        // tick fits s24; rate in [2^-10,128] keeps the integral
        // quotient below 2^26. Keep the original float rounding points.
        const u32 tick=o[2]+1;
        float rate;__builtin_memcpy(&rate,o+6,4);
        const double seconds=float(int(tick))/60.f;
        const double period=float(1.0/double(rate));
        const int turn=int(float(seconds/period));
        double rem=float(-fma(period,double(float(turn)),-seconds));
        unsigned cr;
        __asm__ volatile("vcmpe.f64 %P1,%P2\n"
                         "vmrs APSR_nzcv,fpscr\n"
                         "movhi %0,#8\n"
                         "movmi %0,#4\n"
                         "moveq %0,#2":"=&r"(cr):"w"(0.),"w"(rem):"cc");
        if(cr==8)rem=float(rem+period);
        const float sample=float(double(rate)*rem);
        w[0]=c->r[1];w[2]=0xfff80000u;w[3]=turn;w[4]=0x43300000u;
        w[5]=c->r[0]=u32(turn)^0x80000000u;
        o[2]=c->r[4]=tick;c->cr[0]=cr;
        c->f[0].d=c->ps1[0]=sample;
        c->f[1].d=0x1.000008p+52;c->ps1[1]=float(int(tick));
        c->f[2].d=c->ps1[2]=0.;
        c->f[3].d=c->ps1[3]=rate;
        c->f[4].d=c->ps1[4]=period;
        c->f[5].d=c->ps1[5]=seconds;
        __builtin_memcpy(o,&sample,4);
        return;
    }
 }
#endif
 w[0]=c->r[1];
 if(o[3]==1)++o[2];
 c->r[4]=o[2]; w[2]=0x43300000u; w[3]=o[2]^0x80000000u;
 c->f[1].u=(uint64_t(w[2])<<32)|w[3];
 c->f[2].d=0x1.0000080000000p+52;
 c->f[0].d=c->ps1[0]=60.;
{ float x;__builtin_memcpy(&x,o+7,4); double v=x; c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ float x;__builtin_memcpy(&x,o+4,4); double v=x; c->f[2].d = v; c->ps1[2] = v; }
{ float x;__builtin_memcpy(&x,o+5,4); double v=x; c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[4].d);
{ double v = (double)(float)(c->f[3].d + c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
if ((!CRB(1))) { goto F132_801CBF84; }
c->f[0].u = c->f[4].u;
goto F132_801CBF88;
F132_801CBF84:
c->f[0].u = c->f[2].u;
F132_801CBF88:
c->cr[0] = FCMP(c->f[2].d, c->f[4].d);
if ((!CRB(0))) { goto F132_801CBF94; }
goto F132_801CBF98;
F132_801CBF94:
c->f[4].u = c->f[2].u;
F132_801CBF98:
c->r[0] = o[3];
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto F132_801CC010; }
c->cr[0] = FCMP(c->f[0].d, c->f[4].d);
if ((CRB(2))) { goto F132_801CC010; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ float x;__builtin_memcpy(&x,o+6,4); double v=x; c->f[3].d = v; c->ps1[3] = v; }
c->cr[0] = FCMP(c->f[2].d, c->f[3].d);
if ((CRB(2))) { goto F132_801CC010; }
{ double v = (double)(float)(c->f[4].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[0] = 0x43300000u;
w[4]=c->r[0]; 
c->f[1].d=0x1.0000080000000p+52;
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[5].d / c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
w[2]=0xfff80000u; w[3]=u32(c->f[0].u); w[5]=c->r[0]=w[3]^0x80000000u;
 c->f[0].u=(uint64_t(w[4])<<32)|w[5];
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[0].d, -c->f[5].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(0))) { goto F132_801CC004; }
{ double v = (double)(float)(c->f[0].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
F132_801CC004:
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{float out=c->f[0].d;__builtin_memcpy(o,&out,4);return;} 

F132_801CC010:
{float out=c->f[0].d;__builtin_memcpy(o,&out,4);return;} 
}
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = LD32((c->r[3] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_801CBF3C; }
c->r[4] = LD32((c->r[3] + (uint32_t)8));
c->r[0] = c->r[4] + (uint32_t)1;
ST32((c->r[3] + (uint32_t)8), c->r[0]); 
L_801CBF3C:
c->r[4] = LD32((c->r[3] + (uint32_t)8));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ uint32_t ea = (c->r[3] + (uint32_t)28); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[4].d);
{ double v = (double)(float)(c->f[3].d + c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
if ((!CRB(1))) { goto L_801CBF84; }
c->f[0].u = c->f[4].u;
goto L_801CBF88;
L_801CBF84:
c->f[0].u = c->f[2].u;
L_801CBF88:
c->cr[0] = FCMP(c->f[2].d, c->f[4].d);
if ((!CRB(0))) { goto L_801CBF94; }
goto L_801CBF98;
L_801CBF94:
c->f[4].u = c->f[2].u;
L_801CBF98:
c->r[0] = LD32((c->r[3] + (uint32_t)12));
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_801CC010; }
c->cr[0] = FCMP(c->f[0].d, c->f[4].d);
if ((CRB(2))) { goto L_801CC010; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->cr[0] = FCMP(c->f[2].d, c->f[3].d);
if ((CRB(2))) { goto L_801CC010; }
{ double v = (double)(float)(c->f[4].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
c->f[1].d=0x1.0000080000000p+52;
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[5].d / c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[0].d, -c->f[5].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(0))) { goto L_801CC004; }
{ double v = (double)(float)(c->f[0].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
L_801CC004:
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); } 
goto L_801CC014;
L_801CC010:
{ uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); } 
L_801CC014:
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801CBEF8(CPU* c) {
c->r[0] = 0x1u;
ST32((c->r[3] + (uint32_t)12), c->r[0]); 
RET();
}
static void fn_801CBF04(CPU* c) {
c->r[0] = 0x2u;
ST32((c->r[3] + (uint32_t)12), c->r[0]); 
RET();
}
static void fn_801B6888(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[29] = c->r[3];
;
c->r[27] = 0x0u;
c->r[0]=p32(tab8033DDC0);
c->r[28] = 0x0u;
c->r[30] = LD32((c->r[29] + (uint32_t)168));
c->r[3] = ROTL(c->r[30], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[31] = r; }
L_801B68B8:
c->r[4] = LD32((c->r[31] + c->r[28]));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801B68D4; }
c->r[3] = c->r[29];
c->lr = 0x801B68CCu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B6EC8; }
L_801B68D4:
c->r[27] = c->r[27] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[27], 2);
if ((CRB(0))) {  goto L_801B68B8; }
c->r[0] = LD8((c->r[29] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B6938; }
;
c->r[26] = 0x0u;
c->r[27]=p32(tab8033DDC0);
c->r[28] = 0x0u;
L_801B6900:
c->r[0] = LD32((c->r[29] + (uint32_t)1276));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[27], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + c->r[28]));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801B6928; }
c->r[3] = c->r[29];
c->lr = 0x801B6920u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B6EC8; }
L_801B6928:
c->r[26] = c->r[26] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[26], 2);
if ((CRB(0))) {  goto L_801B6900; }
L_801B6938:
c->r[0] = LD32((c->r[29] + (uint32_t)212));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801B6EC8; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_801B6AE8; }
if ((!CRB(0))) { goto L_801B6EC0; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(0))) { goto L_801B695C; }
goto L_801B6EC0;
L_801B695C:
c->r[3] = c->r[29];
c->r[4] = c->r[30];
c->lr = 0x801B6968u; fn_801BFF44(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801B69E8; }
c->r[0] = LD32(c->r[31]);
c->r[3] = c->r[29];
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->lr = 0x801B6984u; fn_801BD1D4(c);
c->r[5] = LDS16((c->r[3] + (uint32_t)6));
c->r[6] = 0x43300000u;
c->r[0] = LD32((c->r[29] + (uint32_t)164));
c->r[3] = c->r[29];
c->r[5] = c->r[5] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)8), c->r[6]); 
c->r[0] = c->r[0] ^ 0x80000000u;
c->f[5].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[5]); 
c->r[4] = c->r[30];
c->f[2].d=c->ps1[2]=0x1.e000000000000p+5;
c->r[5] = c->r[29] + (uint32_t)1304;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].d=c->ps1[4]=0x1.3333340000000p-2;
ST32((c->r[1] + (uint32_t)16), c->r[6]); 
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
c->lr = 0x801B69E4u; fn_801BE334(c);
goto L_801B6EC0;
L_801B69E8:
c->cr[0] = CMPS((int32_t)c->r[30], 63);
if ((!CRB(0))) { goto L_801B6A04; }
c->cr[0] = CMPS((int32_t)c->r[30], 21);
if ((!CRB(0))) { goto L_801B6AD4; }
c->cr[0] = CMPS((int32_t)c->r[30], 13);
if ((!CRB(0))) { goto L_801B6A0C; }
goto L_801B6AD4;
L_801B6A04:
c->cr[0] = CMPS((int32_t)c->r[30], 65);
if ((!CRB(0))) { goto L_801B6AD4; }
L_801B6A0C:
{ uint32_t ea = (c->r[29] + (uint32_t)1304); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1528); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[29] + (uint32_t)1312));
c->r[0] = LD32((c->r[29] + (uint32_t)1316));
ST32((c->r[29] + (uint32_t)1536), c->r[3]); 
ST32((c->r[29] + (uint32_t)1540), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1320); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1544); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1548); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1552); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1556); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1336); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1560); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1568); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1572); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1576); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1580); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1360));
ST32((c->r[29] + (uint32_t)1584), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1364));
ST32((c->r[29] + (uint32_t)1588), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1368));
ST32((c->r[29] + (uint32_t)1592), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1372));
ST32((c->r[29] + (uint32_t)1596), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1376); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1600); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1620); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1400));
ST32((c->r[29] + (uint32_t)1624), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1404));
ST32((c->r[29] + (uint32_t)1628), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1408));
ST32((c->r[29] + (uint32_t)1632), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1412));
ST32((c->r[29] + (uint32_t)1636), c->r[0]); 
L_801B6AD4:
c->r[5] = LD32((c->r[29] + (uint32_t)168));
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)1304;
c->lr = 0x801B6AE4u; fn_801B66D8(c);
goto L_801B6EC0;
L_801B6AE8:
c->r[0] = c->r[30] + (uint32_t)-69;
c->cr[0] = CMPU(c->r[0], 0x50u);
if ((CRB(1))) { goto L_801B6DE8; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A3A8);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801B6B0Cu: goto L_801B6B0C; case 0x801B6C7Cu: goto L_801B6C7C; case 0x801B6D08u: goto L_801B6D08; case 0x801B6DD4u: goto L_801B6DD4; case 0x801B6DE8u: goto L_801B6DE8; default: return; }
L_801B6B0C:
{ uint32_t ea = (c->r[29] + (uint32_t)1304); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)1304;
c->r[0] = LD32(c->r[31]);
{ uint32_t ea = (c->r[29] + (uint32_t)1416); STF32(ea, c->f[0].d); } 
c->r[5] = LD32((c->r[29] + (uint32_t)1312));
c->r[4] = LD32((c->r[29] + (uint32_t)1316));
ST32((c->r[29] + (uint32_t)1424), c->r[5]); 
ST32((c->r[29] + (uint32_t)1428), c->r[4]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1320); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1444); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1336); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1448); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1460); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1464); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1468); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[29] + (uint32_t)1360));
ST32((c->r[29] + (uint32_t)1472), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1364));
ST32((c->r[29] + (uint32_t)1476), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1368));
ST32((c->r[29] + (uint32_t)1480), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1372));
ST32((c->r[29] + (uint32_t)1484), c->r[4]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1376); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1496); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1508); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[29] + (uint32_t)1400));
ST32((c->r[29] + (uint32_t)1512), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1404));
ST32((c->r[29] + (uint32_t)1516), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1408));
ST32((c->r[29] + (uint32_t)1520), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1412));
ST32((c->r[29] + (uint32_t)1524), c->r[4]); 
ST32((c->r[29] + (uint32_t)616), c->r[0]); 
c->r[12] = LD32((c->r[29] + (uint32_t)1308));
c->r[12] = LD32((c->r[12] + (uint32_t)16));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6BF0u; if(!ddFrameVirtual(c,t))return; }
c->r[4] = LD32((c->r[29] + (uint32_t)616));
c->r[3] = c->r[29];
c->lr = 0x801B6BFCu; fn_801BD1D4(c);
c->r[5] = LDS16((c->r[3] + (uint32_t)6));
c->r[0] = 0x43300000u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[29];
c->r[5] = c->r[5] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
c->f[3].d=0x1.0000080000000p+52;
c->f[4].u = c->f[1].u;
ST32((c->r[1] + (uint32_t)20), c->r[5]); 
c->r[4] = c->r[29] + (uint32_t)1304;
c->f[5].d=c->ps1[5]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x801B6C3Cu; fn_801BE378(c);
c->r[3] = c->r[29] + (uint32_t)1304;
c->r[12] = LD32((c->r[29] + (uint32_t)1308));
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6C50u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[29] + (uint32_t)1304;
c->r[12] = LD32((c->r[29] + (uint32_t)1308));
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6C64u; if(!ddFrameVirtual(c,t))return; }
c->r[3] = c->r[29] + (uint32_t)1304;
c->r[12] = LD32((c->r[29] + (uint32_t)1308));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B6C78u; if(!ddFrameVirtual(c,t))return; }
goto L_801B6EC0;
L_801B6C7C:
c->r[0] = LD32((c->r[29] + (uint32_t)1276));
c->cr[0] = CMPS((int32_t)c->r[0], 72);
if ((CRB(2))) { goto L_801B6CAC; }
if ((!CRB(0))) { goto L_801B6C98; }
c->cr[0] = CMPS((int32_t)c->r[0], 69);
if ((CRB(2))) { goto L_801B6CAC; }
goto L_801B6CE8;
L_801B6C98:
c->cr[0] = CMPS((int32_t)c->r[0], 77);
if ((!CRB(0))) { goto L_801B6CE8; }
c->cr[0] = CMPS((int32_t)c->r[0], 75);
if ((!CRB(0))) { goto L_801B6CAC; }
goto L_801B6CE8;
L_801B6CAC:
{ uint32_t ea = (c->r[29] + (uint32_t)1304); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[29] + (uint32_t)1312));
c->r[0] = LD32((c->r[29] + (uint32_t)1316));
ST32((c->r[29] + (uint32_t)1424), c->r[3]); 
ST32((c->r[29] + (uint32_t)1428), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1320); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1444); STF32(ea, c->f[0].d); } 
goto L_801B6EC0;
L_801B6CE8:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[29];
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
c->r[4] = c->r[29] + (uint32_t)1416;
c->f[4].u = c->f[1].u;
c->f[3].u = c->f[2].u;
c->lr = 0x801B6D04u; fn_801BE378(c);
goto L_801B6EC0;
L_801B6D08:
{ uint32_t ea = (c->r[29] + (uint32_t)1304); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[29] + (uint32_t)1312));
c->r[0] = LD32((c->r[29] + (uint32_t)1316));
ST32((c->r[29] + (uint32_t)1424), c->r[3]); 
ST32((c->r[29] + (uint32_t)1428), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1320); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1444); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1336); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1448); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1460); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1464); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1468); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1360));
ST32((c->r[29] + (uint32_t)1472), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1364));
ST32((c->r[29] + (uint32_t)1476), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1368));
ST32((c->r[29] + (uint32_t)1480), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1372));
ST32((c->r[29] + (uint32_t)1484), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1376); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1496); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1508); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1400));
ST32((c->r[29] + (uint32_t)1512), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1404));
ST32((c->r[29] + (uint32_t)1516), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1408));
ST32((c->r[29] + (uint32_t)1520), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1412));
ST32((c->r[29] + (uint32_t)1524), c->r[0]); 
goto L_801B6EC0;
L_801B6DD4:
c->r[3] = c->r[29];
c->r[5] = c->r[30];
c->r[4] = c->r[29] + (uint32_t)1304;
c->lr = 0x801B6DE4u; fn_801B66D8(c);
goto L_801B6EC0;
L_801B6DE8:
{ uint32_t ea = (c->r[29] + (uint32_t)1304); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29];
c->r[5] = c->r[30];
c->r[4] = c->r[29] + (uint32_t)1304;
{ uint32_t ea = (c->r[29] + (uint32_t)1416); STF32(ea, c->f[0].d); } 
c->r[6] = LD32((c->r[29] + (uint32_t)1312));
c->r[0] = LD32((c->r[29] + (uint32_t)1316));
ST32((c->r[29] + (uint32_t)1424), c->r[6]); 
ST32((c->r[29] + (uint32_t)1428), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1320); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1444); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1336); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1448); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1460); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1464); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1468); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1360));
ST32((c->r[29] + (uint32_t)1472), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1364));
ST32((c->r[29] + (uint32_t)1476), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1368));
ST32((c->r[29] + (uint32_t)1480), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1372));
ST32((c->r[29] + (uint32_t)1484), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)1376); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1496); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)1508); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1400));
ST32((c->r[29] + (uint32_t)1512), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1404));
ST32((c->r[29] + (uint32_t)1516), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1408));
ST32((c->r[29] + (uint32_t)1520), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1412));
ST32((c->r[29] + (uint32_t)1524), c->r[0]); 
c->lr = 0x801B6EC0u; fn_801B66D8(c);
L_801B6EC0:
c->r[0] = 0x0u;
ST32((c->r[29] + (uint32_t)212), c->r[0]); 
L_801B6EC8:
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_801BE334(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[3] + (uint32_t)168), c->r[4]); 
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[5] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)28); STF32(ea, c->f[4].d); } 
c->r[12] = LD32((c->r[5] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801BE368u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BE378(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[3] = c->r[4];
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[4].d); } 
c->r[12] = LD32((c->r[4] + (uint32_t)4));
c->r[12] = LD32((c->r[12] + (uint32_t)8));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801BE3A8u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801B8804(CPU* c) {
// frameFast132: this virtual frame belongs to a private stack. Preserve
// its bit layout and paired-single quantization; validate the span once.
{const u32 sp132=c->r[1]-48u;
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-56u){
 auto* w=p<u32>(sp132);
 w[0]=c->r[1]; c->r[1]=sp132; c->r[0]=c->lr; w[13]=c->lr;
 w[8]=u32(c->f[31].u>>32); w[9]=u32(c->f[31].u);
 {float a=float(c->f[31].d),b=float(c->ps1[31]); __builtin_memcpy(w+10,&a,4); __builtin_memcpy(w+11,&b,4);}
 __builtin_memcpy(w+4,c->r+28,16);
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
}}
c->r[31] = c->r[3];
// ddPublish166: keep the PAL slot order, including zero and duplicate
// IDs. Only the first catalog lookup can load. The next only returns
// that same pointer. Item and extra layers continue in the original tail.
if(frameCtx && frameOwner && c->r[31]==p32(frameCtx->raw) &&
   !(c->r[31]&3u) && c->r[31]>=0x100000u && c->r[31]<=0x80000000u-1960u &&
   p32(tab8033DDC0)>=0x100000u && p32(tab8033DDC0)<=0x80000000u-sizeof(tab8033DDC0)){
    const u32 actor=c->r[31];
    auto *words=p<u32>(actor);
    const unsigned state=words[168/4];
    const bool blend=frameCtx->raw[172]!=0;
    const bool root=(state>=13&&state<=20)||(state>=63&&state<=64);
    if(state<152 && (!blend||words[1276/4]<152) && (!root||words[1280/4]<152) &&
       words[1956/4]<=2){
        // J165b narrows the clip value through double, but may copy the
        // record as raw bits. Keep exceptional encodings on the old path.
        auto ordinary166=[&](unsigned s){
            for(unsigned k=0;k<2;++k){
                const u32 mag=words[72+tab8033DDC0[2*s+k]]&0x7fffffffu;
                if(mag && mag-0x00800000u>=0x7f000000u)return false;
            }
            return true;
        };
        if(!ordinary166(state)||(blend&&!ordinary166(words[1276/4]))||
           (root&&!ordinary166(words[1280/4])))goto original166;
        for(unsigned layer=0;layer<3;++layer){
            if(layer==1&&!blend)continue;
            if(layer==2&&!root)break;
            const unsigned slot=layer?words[1276/4+layer-1]:state;
            for(unsigned j=0;j<2;++j){
                const unsigned id=tab8033DDC0[slot*2+j];
                c->r[4]=words[616/4]=id;
                c->r[3]=actor;
                // publish183. Only a checked resident clip is a direct lookup.
                // Re-read on every ID, including zero, duplicates and missing slots.
                auto cat183=rig(frameOwner).catalog;
                if(id<82 && cat183 && cat183->checked[id])
                    c->r[3]=p32(cat183->clip[id]);
                else fn_801BD1D4(c);
                const u32 clip=c->r[3];
                if(!clip)continue;
                c->r[5]=id*4;
                // ordinary166 proved the frame value and actor range above.
                // Keep the original load/store order even if clip aliases raw.
                float src183;__builtin_memcpy(&src183,words+72+id,4);
                const double frame=src183;
                c->f[31].d=c->ps1[31]=frame;
                STF32(clip+8,frame);
                const unsigned n=words[1956/4];
                __builtin_memcpy(&src183,words+72+id,4);
                const double sample=src183;
                c->f[0].d=c->ps1[0]=sample;
                STF32(actor+1892+n*4,sample);
                words[1924/4+n]=id;
                words[1956/4]=n+1;
            }
        }
        goto L_801B8AF4;
    }
}
original166:
;
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[30] = 0x0u;
c->r[0]=p32(tab8033DDC0);
c->r[3] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[28] = c->r[30];
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[29] = r; }
L_801B883C:
c->r[0] = LD32((c->r[29] + c->r[28]));
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B8850u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B88B4; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B8870u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B88B4:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 2);
if ((CRB(0))) {  goto L_801B883C; }
c->r[0] = LD8((c->r[31] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B8974; }
c->r[4] = LD32((c->r[31] + (uint32_t)1276));
;
c->r[0]=p32(tab8033DDC0);
c->r[30] = 0x0u;
c->r[3] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[28] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[29] = r; }
L_801B88EC:
c->r[0] = LD32((c->r[29] + c->r[28]));
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B8900u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8964; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B8920u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B8964:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 2);
if ((CRB(0))) {  goto L_801B88EC; }
L_801B8974:
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 21);
if ((!CRB(0))) { goto L_801B8994; }
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(0))) { goto L_801B8A50; }
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(0))) { goto L_801B89A8; }
goto L_801B8AF4;
L_801B8994:
c->cr[0] = CMPS((int32_t)c->r[0], 65);
if ((!CRB(0))) { goto L_801B8AF4; }
c->cr[0] = CMPS((int32_t)c->r[0], 63);
if ((!CRB(0))) { goto L_801B89A8; }
goto L_801B8AF4;
L_801B89A8:
c->r[4] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[0]=p32(tab8033DDC0);
c->r[30] = 0x0u;
c->r[3] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[28] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[29] = r; }
L_801B89C4:
c->r[0] = LD32((c->r[29] + c->r[28]));
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B89D8u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8A3C; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B89F8u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B8A3C:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 2);
if ((CRB(0))) {  goto L_801B89C4; }
goto L_801B8AF4;
L_801B8A50:
c->r[4] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[0]=p32(tab8033DDC0);
c->r[30] = 0x0u;
c->r[3] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
c->r[28] = 0x0u;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[29] = r; }
L_801B8A6C:
c->r[0] = LD32((c->r[29] + c->r[28]));
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B8A80u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8AE4; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B8AA0u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B8AE4:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 2);
if ((CRB(0))) {  goto L_801B8A6C; }
L_801B8AF4:
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8BB4; }
c->r[0] = LD8((c->r[31] + (uint32_t)184));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B8BB4; }
c->lr = 0x801B8B10u; fn_80215174(c);
c->cr[0] = CMPS((int32_t)c->r[3], 1);
if ((!CRB(1))) { goto L_801B8BB4; }
;
c->r[29] = 0x0u;
c->r[30]=p32(tab8033DDC0);
c->r[28] = 0x0u;
L_801B8B28:
{ uint32_t x = c->r[30], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[3] = c->r[31];
c->r[0] = LD32((c->r[4] + (uint32_t)1200));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B8B40u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8BA4; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B8B60u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B8BA4:
c->r[29] = c->r[29] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[29], 2);
if ((CRB(0))) {  goto L_801B8B28; }
L_801B8BB4:
c->r[0] = LD8((c->r[31] + (uint32_t)185));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B8C5C; }
;
c->r[29] = 0x0u;
c->r[30]=p32(tab8033DDC0);
c->r[28] = 0x0u;
L_801B8BD0:
{ uint32_t x = c->r[30], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[3] = c->r[31];
c->r[0] = LD32((c->r[4] + (uint32_t)1208));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B8BE8u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B8C4C; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->r[5] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[5] + (uint32_t)288;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x801B8C08u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)616));
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[3] + (uint32_t)288;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)1892;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1956));
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)1924;
ST32((c->r[31] + c->r[0]), c->r[4]); 
c->r[3] = LD32((c->r[31] + (uint32_t)1956));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)1956), c->r[0]); 
L_801B8C4C:
c->r[29] = c->r[29] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[29], 2);
if ((CRB(0))) {  goto L_801B8BD0; }
L_801B8C5C:
{const u32 sp132=c->r[1];
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-56u){
 const auto* w=p<u32>(sp132);
 {float b; __builtin_memcpy(&b,w+11,4); c->ps1[31]=double(b);}
 c->f[31].u=(uint64_t(w[8])<<32)|w[9];
 __builtin_memcpy(c->r+28,w+4,16); c->lr=c->r[0]=w[13]; c->r[1]+=48u;
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
}}
RET();
}
static void fn_801B97E0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)184));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B983C; }
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->r[0] = LD32((c->r[3] + (uint32_t)280));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_801B981C; }
c->r[0] = LD32((c->r[3] + (uint32_t)124));
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((CRB(2))) { goto L_801B983C; }
L_801B981C:
c->lr = 0x801B9820u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)52));
c->r[3] = LD8((c->r[31] + (uint32_t)186));
c->cr[0] = CMPU(c->r[0], c->r[3]);
if ((!CRB(1))) { goto L_801B9850; }
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)186), c->r[0]); 
goto L_801B9850;
L_801B983C:
c->r[3] = LD8((c->r[31] + (uint32_t)186));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B9850; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)186), c->r[0]); 
L_801B9850:
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[3] = c->r[31];
c->lr = 0x801B985Cu; fn_801BA04C(c);
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = c->r[3] & 0xFFu;
c->r[4] = c->r[4] + (uint32_t)-42;
c->cr[0] = CMPU(c->r[4], 0x6Bu);
if ((CRB(1))) { goto L_801BA038; }
;
c->r[4] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035A8E8);
c->r[3] = LD32((c->r[3] + c->r[4]));
c->ctr = c->r[3];
switch (c->ctr) { case 0x801B9888u: goto L_801B9888; case 0x801B98A8u: goto L_801B98A8; case 0x801B98FCu: goto L_801B98FC; case 0x801B9A14u: goto L_801B9A14; case 0x801B9AECu: goto L_801B9AEC; case 0x801B9B7Cu: goto L_801B9B7C; case 0x801B9C14u: goto L_801B9C14; case 0x801B9CD4u: goto L_801B9CD4; case 0x801B9D94u: goto L_801B9D94; case 0x801B9E54u: goto L_801B9E54; case 0x801B9F14u: goto L_801B9F14; case 0x801B9FA4u: goto L_801B9FA4; case 0x801BA038u: goto L_801BA038; default: return; }
L_801B9888:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801B98A0; }
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B98A0:
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B98A8:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[3] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B98FC:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801B9A0C; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[3] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[3], 72);
if ((CRB(2))) { goto L_801BA038; }
if ((!CRB(0))) { goto L_801B993C; }
c->cr[0] = CMPS((int32_t)c->r[3], 70);
if ((CRB(2))) { goto L_801B994C; }
if ((!CRB(0))) { goto L_801B99AC; }
goto L_801BA038;
L_801B993C:
c->cr[0] = CMPS((int32_t)c->r[3], 74);
if ((CRB(2))) { goto L_801B99DC; }
if ((!CRB(0))) { goto L_801BA038; }
goto L_801B997C;
L_801B994C:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x3u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B997C:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x4u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B99AC:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x6Fu;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B99DC:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x70u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B9A0C:
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9A14:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801B9A24; }
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
L_801B9A24:
c->r[3] = LD32((c->r[31] + (uint32_t)224));
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B9A48; }
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9A48:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B9A5C; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
L_801B9A5C:
c->r[0] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)224), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[3], 76);
if ((CRB(2))) { goto L_801B9ABC; }
if ((!CRB(0))) { goto L_801BA038; }
c->cr[0] = CMPS((int32_t)c->r[3], 75);
if ((!CRB(0))) { goto L_801B9A8C; }
goto L_801BA038;
L_801B9A8C:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x3u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B9ABC:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x4u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B9AEC:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->r[3] = c->r[4] + (uint32_t)-76;
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B9B74; }
c->cr[0] = CMPS((int32_t)c->r[3], 104);
if ((!CRB(0))) { goto L_801B9B60; }
c->cr[0] = CMPS((int32_t)c->r[3], 7);
if ((!CRB(0))) { goto L_801B9B54; }
c->cr[0] = CMPS((int32_t)c->r[3], 5);
if ((!CRB(0))) { goto L_801B9B74; }
goto L_801BA038;
L_801B9B54:
c->cr[0] = CMPS((int32_t)c->r[3], 96);
if ((!CRB(0))) { goto L_801B9B74; }
goto L_801BA038;
L_801B9B60:
c->cr[0] = CMPS((int32_t)c->r[3], 123);
if ((!CRB(0))) { goto L_801BA038; }
c->cr[0] = CMPS((int32_t)c->r[3], 121);
if ((!CRB(0))) { goto L_801B9B74; }
goto L_801BA038;
L_801B9B74:
ST32((c->r[31] + (uint32_t)1288), c->r[3]); 
goto L_801BA038;
L_801B9B7C:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_801BA038; }
c->r[3] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[3], 83);
if ((!CRB(0))) { goto L_801B9BE4; }
c->cr[0] = CMPS((int32_t)c->r[3], 81);
if ((!CRB(0))) { goto L_801B9BB4; }
goto L_801B9BE4;
L_801B9BB4:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x3u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B9BE4:
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = 0x4u;
ST32((c->r[31] + (uint32_t)1288), c->r[0]); 
goto L_801BA038;
L_801B9C14:
c->r[4] = LD8((c->r[31] + (uint32_t)187));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = c->r[4] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BA038; }
c->r[3] = c->r[31];
c->lr = 0x801B9C4Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BA038; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->lr = 0x801B9C60u; fn_801BD1D4(c);
c->r[28] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B9C70u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[29] = LD32((c->r[1] + (uint32_t)12));
c->lr = 0x801B9C8Cu; fn_801BDCAC(c);
c->r[30] = LD8((c->r[3] + (uint32_t)60));
c->lr = 0x801B9C94u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)61));
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[29];
{ uint32_t x = ~c->r[4], y = c->r[28], r = y - c->r[4]; c->r[3] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801B9CBC; }
{ uint32_t x = ~c->r[0], y = c->r[28], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; }
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9CBC:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30];
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9CD4:
c->r[4] = LD8((c->r[31] + (uint32_t)187));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = c->r[4] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BA038; }
c->r[3] = c->r[31];
c->lr = 0x801B9D0Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BA038; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->lr = 0x801B9D20u; fn_801BD1D4(c);
c->r[28] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B9D30u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[30] = LD32((c->r[1] + (uint32_t)12));
c->lr = 0x801B9D4Cu; fn_801BDCAC(c);
c->r[29] = LD8((c->r[3] + (uint32_t)62));
c->lr = 0x801B9D54u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)63));
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[30];
{ uint32_t x = ~c->r[4], y = c->r[28], r = y - c->r[4]; c->r[3] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801B9D7C; }
{ uint32_t x = ~c->r[0], y = c->r[28], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; }
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9D7C:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9D94:
c->r[4] = LD8((c->r[31] + (uint32_t)187));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = c->r[4] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BA038; }
c->r[3] = c->r[31];
c->lr = 0x801B9DCCu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BA038; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->lr = 0x801B9DE0u; fn_801BD1D4(c);
c->r[28] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B9DF0u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[30] = LD32((c->r[1] + (uint32_t)12));
c->lr = 0x801B9E0Cu; fn_801BDCAC(c);
c->r[29] = LD8((c->r[3] + (uint32_t)69));
c->lr = 0x801B9E14u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)70));
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[30];
{ uint32_t x = ~c->r[4], y = c->r[28], r = y - c->r[4]; c->r[3] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801B9E3C; }
{ uint32_t x = ~c->r[0], y = c->r[28], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; }
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9E3C:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9E54:
c->r[4] = LD8((c->r[31] + (uint32_t)187));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = c->r[4] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[31] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BA038; }
c->r[3] = c->r[31];
c->lr = 0x801B9E8Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BA038; }
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->r[3] = c->r[31];
c->lr = 0x801B9EA0u; fn_801BD1D4(c);
c->r[28] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[31] + (uint32_t)616));
c->lr = 0x801B9EB0u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[30] = LD32((c->r[1] + (uint32_t)12));
c->lr = 0x801B9ECCu; fn_801BDCAC(c);
c->r[29] = LD8((c->r[3] + (uint32_t)73));
c->lr = 0x801B9ED4u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)74));
c->r[4] = (uint32_t)(int32_t)(int16_t)c->r[30];
{ uint32_t x = ~c->r[4], y = c->r[28], r = y - c->r[4]; c->r[3] = r; }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[0];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(1))) { goto L_801B9EFC; }
{ uint32_t x = ~c->r[0], y = c->r[28], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; }
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9EFC:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801BA038; }
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)187), c->r[0]); 
goto L_801BA038;
L_801B9F14:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->r[3] = c->r[4] + (uint32_t)-108;
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801B9F9C; }
c->cr[0] = CMPS((int32_t)c->r[3], 104);
if ((!CRB(0))) { goto L_801B9F88; }
c->cr[0] = CMPS((int32_t)c->r[3], 7);
if ((!CRB(0))) { goto L_801B9F7C; }
c->cr[0] = CMPS((int32_t)c->r[3], 5);
if ((!CRB(0))) { goto L_801B9F9C; }
goto L_801BA038;
L_801B9F7C:
c->cr[0] = CMPS((int32_t)c->r[3], 96);
if ((!CRB(0))) { goto L_801B9F9C; }
goto L_801BA038;
L_801B9F88:
c->cr[0] = CMPS((int32_t)c->r[3], 123);
if ((!CRB(0))) { goto L_801BA038; }
c->cr[0] = CMPS((int32_t)c->r[3], 121);
if ((!CRB(0))) { goto L_801B9F9C; }
goto L_801BA038;
L_801B9F9C:
ST32((c->r[31] + (uint32_t)1288), c->r[3]); 
goto L_801BA038;
L_801B9FA4:
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_801BA038; }
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)187), c->r[3]); 
c->r[3] = LD8((c->r[31] + (uint32_t)187));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BA038; }
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[0] = LD32((c->r[31] + (uint32_t)232));
c->r[3] = c->r[4] + (uint32_t)-113;
c->r[3] = (uint32_t)((int32_t)c->r[3] * 3);
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->r[3] = c->r[3] + (uint32_t)50;
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1284));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_801BA038; }
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_801BA034; }
c->cr[0] = CMPS((int32_t)c->r[3], 104);
if ((!CRB(0))) { goto L_801BA020; }
c->cr[0] = CMPS((int32_t)c->r[3], 7);
if ((!CRB(0))) { goto L_801BA014; }
c->cr[0] = CMPS((int32_t)c->r[3], 5);
if ((!CRB(0))) { goto L_801BA034; }
goto L_801BA038;
L_801BA014:
c->cr[0] = CMPS((int32_t)c->r[3], 96);
if ((!CRB(0))) { goto L_801BA034; }
goto L_801BA038;
L_801BA020:
c->cr[0] = CMPS((int32_t)c->r[3], 123);
if ((!CRB(0))) { goto L_801BA038; }
c->cr[0] = CMPS((int32_t)c->r[3], 121);
if ((!CRB(0))) { goto L_801BA034; }
goto L_801BA038;
L_801BA034:
ST32((c->r[31] + (uint32_t)1288), c->r[3]); 
L_801BA038:
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801B91C8(CPU* c) {
    // ddResident164: the empty request table returns 0 from 801C0574.
    // With no rebind pending the caller only restores its two PPC frames.
    // Retain the stack image for later translated fragments.
    const u32 sp164=c->r[1]-64u, a164=c->r[3];
    if(frameCtx && a164==p32(frameCtx->raw) &&
       !((sp164|a164)&3u) && sp164>=0x100000u && sp164<=0x80000000u-72u &&
       a164>=0x100000u && a164<=0x80000000u-sizeof(DDHitFrame) &&
       (sp164+72u<=a164 || sp164>=a164+sizeof(DDHitFrame)) &&
       rd<u32>(a164+240)==p32(frameCtx->resident) &&
       !rd<u32>(p32(frameCtx->resident)) && !rd<u32>(a164+204)){
        auto *s164=p<u32>(sp164);
        s164[8]=c->r[1]; s164[17]=c->lr;
        s164[12]=c->r[28]; s164[13]=c->r[29]; s164[14]=c->r[30]; s164[15]=c->r[31];
        s164[0]=sp164+32; s164[9]=0x801B91E4u;
        s164[5]=c->r[29]; s164[6]=c->r[30]; s164[7]=a164;
        wr<u32>(a164+204,0u);
        c->r[0]=c->lr; c->r[3]=1; c->cr[0]=CMPS(0,0);
        return;
    }
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)240));
c->lr = 0x801B91E4u; fn_801C0574(c);
c->cr[0] = CMPS((int32_t)c->r[3], -1);
if ((!CRB(2))) { goto L_801B91F4; }
c->r[3] = 0x0u;
goto L_801B96F0;
L_801B91F4:
c->cr[0] = CMPS((int32_t)c->r[3], 1);
if ((CRB(2))) { goto L_801B9208; }
c->r[0] = LD32((c->r[31] + (uint32_t)204));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801B96E4; }
L_801B9208:
c->r[0] = LD8((c->r[31] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801B9350; }
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = c->r[4] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[30] + c->r[0]));
c->lr = 0x801B9234u; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[28] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B9254u; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1276));
c->r[29] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[30] + c->r[0]));
c->lr = 0x801B926Cu; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1276));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B928Cu; fn_801BD1D4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[7] = c->r[29];
c->r[8] = c->r[28];
c->lr = 0x801B92A8u; fn_801B59E4(c);
;
c->r[3] = c->r[31];
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + (uint32_t)1204));
c->lr = 0x801B92BCu; fn_801BD1D4(c);
;
c->r[30] = c->r[3];
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[4] + (uint32_t)1200));
c->lr = 0x801B92D4u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[4] = 0x96u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B92F0u; fn_801B59E4(c);
;
c->r[3] = c->r[31];
c->r[30]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[30] + (uint32_t)1208));
c->lr = 0x801B9304u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B96E4; }
;
c->r[3] = c->r[31];
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + (uint32_t)1212));
c->lr = 0x801B9320u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[30] + (uint32_t)1208));
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->lr = 0x801B9330u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[4] = 0x97u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B934Cu; fn_801B59E4(c);
goto L_801B96E4;
L_801B9350:
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 21);
if ((!CRB(0))) { goto L_801B937C; }
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(0))) { goto L_801B9370; }
c->cr[0] = CMPS((int32_t)c->r[0], 9);
if ((!CRB(0))) { goto L_801B94BC; }
goto L_801B95E8;
L_801B9370:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(0))) { goto L_801B94BC; }
goto L_801B9390;
L_801B937C:
c->cr[0] = CMPS((int32_t)c->r[0], 65);
if ((!CRB(0))) { goto L_801B95E8; }
c->cr[0] = CMPS((int32_t)c->r[0], 63);
if ((!CRB(0))) { goto L_801B9390; }
goto L_801B95E8;
L_801B9390:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B93ACu; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[31] + (uint32_t)1236));
c->r[4] = 0x0u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B93C8u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B93E4u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[31] + (uint32_t)1236));
c->r[4] = 0x1u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B9400u; if(!ddFrameVirtual(c,t))return; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+4;
;
c->r[4] = LD32((c->r[31] + (uint32_t)1236));
c->r[3]=p32(tab8033DDC0);
c->r[28] = c->r[3] + (uint32_t)4;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[28] + c->r[0]));
c->lr = 0x801B942Cu; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B944Cu; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[4] = 0x3u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B9468u; fn_801B59E4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[28] + c->r[0]));
c->lr = 0x801B947Cu; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B949Cu; fn_801BD1D4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B94B8u; fn_801B59E4(c);
goto L_801B96E4;
L_801B94BC:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B94D8u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[31] + (uint32_t)1236));
c->r[4] = 0x0u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B94F4u; if(!ddFrameVirtual(c,t))return; }
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B9510u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = LD32((c->r[31] + (uint32_t)1236));
c->r[4] = 0x1u;
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)20));
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801B952Cu; if(!ddFrameVirtual(c,t))return; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+4;
;
c->r[4] = LD32((c->r[31] + (uint32_t)1236));
c->r[3]=p32(tab8033DDC0);
c->r[28] = c->r[3] + (uint32_t)4;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[28] + c->r[0]));
c->lr = 0x801B9558u; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B9578u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)1280));
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B9594u; fn_801B59E4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4] = LD32((c->r[28] + c->r[0]));
c->lr = 0x801B95A8u; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B95C8u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B95E4u; fn_801B59E4(c);
goto L_801B96E4;
L_801B95E8:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->lr = 0x801B9604u; fn_801BD1D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)168));
;
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x801B9624u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)168));
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B9640u; fn_801B59E4(c);
;
c->r[3] = c->r[31];
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + (uint32_t)1204));
c->lr = 0x801B9654u; fn_801BD1D4(c);
;
c->r[30] = c->r[3];
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[4] + (uint32_t)1200));
c->lr = 0x801B966Cu; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[4] = 0x96u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B9688u; fn_801B59E4(c);
;
c->r[3] = c->r[31];
c->r[30]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[30] + (uint32_t)1208));
c->lr = 0x801B969Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801B96E4; }
;
c->r[3] = c->r[31];
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + (uint32_t)1212));
c->lr = 0x801B96B8u; fn_801BD1D4(c);
c->r[4] = LD32((c->r[30] + (uint32_t)1208));
c->r[30] = c->r[3];
c->r[3] = c->r[31];
c->lr = 0x801B96C8u; fn_801BD1D4(c);
c->r[5] = c->r[3];
c->r[3] = c->r[31];
c->r[6] = c->r[30];
c->r[4] = 0x97u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x801B96E4u; fn_801B59E4(c);
L_801B96E4:
c->r[0] = 0x0u;
c->r[3] = 0x1u;
ST32((c->r[31] + (uint32_t)204), c->r[0]); 
L_801B96F0:
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801C0574(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[29] = c->r[3];
c->r[3] = 0x0u;
c->r[0] = LD32(c->r[29]);
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801C05F0; }
c->r[30] = 0x0u;
c->r[31] = 0x0u;
L_801C05A0:
c->r[4] = c->r[31] + (uint32_t)8;
{ uint32_t x = c->r[29], y = c->r[4], r = x + y; c->r[4] = r; }
c->r[0] = LD32((c->r[4] + (uint32_t)16));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801C05D4; }
c->r[0] = LD32((c->r[4] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_801C05C8; }
c->r[3] = 0xFFFFFFFFu;
goto L_801C05F0;
L_801C05C8:
c->r[3] = LD32((c->r[4] + (uint32_t)20));
c->r[4] = LD32(c->r[4]);
c->lr = 0x801C05D4u; fn_80063760(c);
L_801C05D4:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[31] = c->r[31] + (uint32_t)24;
c->cr[0] = CMPS((int32_t)c->r[30], 4);
if ((CRB(0))) {  goto L_801C05A0; }
c->r[0] = 0x0u;
c->r[3] = 0x1u;
ST32(c->r[29], c->r[0]); 
L_801C05F0:
{ uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801B59E4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = LD32((c->r[3] + (uint32_t)144));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((!CRB(2))) { goto L_801B5B4C; }
ddPeteyMouth(c);goto L_801B5B4C;
if ((CRB(2))) { goto L_801B5A50; }
c->r[9] = LD32((c->r[3] + (uint32_t)236));
c->r[12] = LD32((c->r[5] + (uint32_t)32));
c->r[0] = LD16((c->r[9] + (uint32_t)50));
c->f[1].d=c->ps1[1]=-0x1.6bae140000000p+4;
c->r[10] = (uint32_t)((int32_t)c->r[0] * 36);
c->r[11] = LD32((c->r[5] + (uint32_t)20));
c->f[0].d=c->ps1[0]=-0x1.4433340000000p+6;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 3);
c->r[0] = c->r[10] + (uint32_t)10;
c->r[10] = LD16((c->r[12] + c->r[0]));
c->r[0] = c->r[9] + (uint32_t)1;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = ROTL(c->r[10], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[11] + c->r[0]); STF32(ea, c->f[1].d); } 
c->r[0] = c->r[9] + (uint32_t)10;
c->r[9] = LD32((c->r[5] + (uint32_t)20));
c->r[0] = LD16((c->r[12] + c->r[0]));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[9] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B5A50:
c->cr[0] = CMPU(c->r[6], 0x0u);
if ((CRB(2))) { goto L_801B5AA4; }
c->r[9] = LD32((c->r[3] + (uint32_t)236));
c->r[12] = LD32((c->r[6] + (uint32_t)32));
c->r[0] = LD16((c->r[9] + (uint32_t)50));
c->f[1].d=c->ps1[1]=-0x1.6bae140000000p+4;
c->r[10] = (uint32_t)((int32_t)c->r[0] * 36);
c->r[11] = LD32((c->r[6] + (uint32_t)20));
c->f[0].d=c->ps1[0]=-0x1.4433340000000p+6;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 3);
c->r[0] = c->r[10] + (uint32_t)10;
c->r[10] = LD16((c->r[12] + c->r[0]));
c->r[0] = c->r[9] + (uint32_t)1;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = ROTL(c->r[10], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[11] + c->r[0]); STF32(ea, c->f[1].d); } 
c->r[0] = c->r[9] + (uint32_t)10;
c->r[9] = LD32((c->r[6] + (uint32_t)20));
c->r[0] = LD16((c->r[12] + c->r[0]));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[9] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B5AA4:
c->cr[0] = CMPU(c->r[7], 0x0u);
if ((CRB(2))) { goto L_801B5AF8; }
c->r[9] = LD32((c->r[3] + (uint32_t)236));
c->r[12] = LD32((c->r[7] + (uint32_t)32));
c->r[0] = LD16((c->r[9] + (uint32_t)50));
c->f[1].d=c->ps1[1]=-0x1.6bae140000000p+4;
c->r[10] = (uint32_t)((int32_t)c->r[0] * 36);
c->r[11] = LD32((c->r[7] + (uint32_t)20));
c->f[0].d=c->ps1[0]=-0x1.4433340000000p+6;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 3);
c->r[0] = c->r[10] + (uint32_t)10;
c->r[10] = LD16((c->r[12] + c->r[0]));
c->r[0] = c->r[9] + (uint32_t)1;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = ROTL(c->r[10], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[11] + c->r[0]); STF32(ea, c->f[1].d); } 
c->r[0] = c->r[9] + (uint32_t)10;
c->r[9] = LD32((c->r[7] + (uint32_t)20));
c->r[0] = LD16((c->r[12] + c->r[0]));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[9] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B5AF8:
c->cr[0] = CMPU(c->r[8], 0x0u);
if ((CRB(2))) { goto L_801B5B4C; }
c->r[9] = LD32((c->r[3] + (uint32_t)236));
c->r[12] = LD32((c->r[8] + (uint32_t)32));
c->r[0] = LD16((c->r[9] + (uint32_t)50));
c->f[1].d=c->ps1[1]=-0x1.6bae140000000p+4;
c->r[10] = (uint32_t)((int32_t)c->r[0] * 36);
c->r[11] = LD32((c->r[8] + (uint32_t)20));
c->f[0].d=c->ps1[0]=-0x1.4433340000000p+6;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 3);
c->r[0] = c->r[10] + (uint32_t)10;
c->r[10] = LD16((c->r[12] + c->r[0]));
c->r[0] = c->r[9] + (uint32_t)1;
c->r[9] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = ROTL(c->r[10], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[11] + c->r[0]); STF32(ea, c->f[1].d); } 
c->r[0] = c->r[9] + (uint32_t)10;
c->r[9] = LD32((c->r[8] + (uint32_t)20));
c->r[0] = LD16((c->r[12] + c->r[0]));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[9] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801B5B4C:
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[5];
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[5] = c->r[6];
c->r[3] = LD32((c->r[3] + (uint32_t)628));
c->r[6] = c->r[7];
c->r[7] = c->r[8];
c->lr = 0x801B5B6Cu; fn_801A1800(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801BA2C0(CPU* c) {
// frameFast132: this virtual frame belongs to a private stack. Preserve
// its bit layout and paired-single quantization; validate the span once.
{const u32 sp132=c->r[1]-144u;
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-152u){
 auto* w=p<u32>(sp132);
 w[0]=c->r[1]; c->r[1]=sp132; c->r[0]=c->lr; w[37]=c->lr;
 w[32]=u32(c->f[31].u>>32); w[33]=u32(c->f[31].u);
 {float a=float(c->f[31].d),b=float(c->ps1[31]); __builtin_memcpy(w+34,&a,4); __builtin_memcpy(w+35,&b,4);}
 w[28]=u32(c->f[30].u>>32); w[29]=u32(c->f[30].u);
 {float a=float(c->f[30].d),b=float(c->ps1[30]); __builtin_memcpy(w+30,&a,4); __builtin_memcpy(w+31,&b,4);}
 w[24]=u32(c->f[29].u>>32); w[25]=u32(c->f[29].u);
 {float a=float(c->f[29].d),b=float(c->ps1[29]); __builtin_memcpy(w+26,&a,4); __builtin_memcpy(w+27,&b,4);}
 w[20]=u32(c->f[28].u>>32); w[21]=u32(c->f[28].u);
 {float a=float(c->f[28].d),b=float(c->ps1[28]); __builtin_memcpy(w+22,&a,4); __builtin_memcpy(w+23,&b,4);}
 __builtin_memcpy(w+16,c->r+28,16);
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
}}
// Only the selected, validated DDHitFrame slot may bypass the virtual
// setter. Keep the original path for all other objects and stale vtables.
const u32 actor134=c->r[3], sp134=c->r[1];
// fn_801BA2C0 is private to ddHStep; its stack lies in that call's 2048-byte local.
if(frameCtx&&(sp134<0x100000u||sp134>0x7fffffc0u)){frameFault=true;return;}
auto store134=[&](u32 i,u32 word) __attribute__((always_inline)){__builtin_memcpy(p<void>(sp134+i),&word,4);};
auto load134=[&](u32 i) __attribute__((always_inline)){u32 v;__builtin_memcpy(&v,p<void>(sp134+i),4);return v;};

const u32 state134=LD32(actor134+168);
const u32 index134=actor134+4u*state134;
const u32 data134=LD32(index134+628);
auto* slot134=(frameCtx&&state134<152&&actor134==p32(frameCtx->raw)&&
    data134==p32(frameCtx->slots+state134)&&data134>=0x100000u&&data134<=0x7fffffdcu&&
    frameCtx->slots[state134].vt==frameCalcVT)?frameCtx->slots+state134:nullptr;
// ddWeights167: no pose clock, gameplay or joint solve is skipped.
// The three ordinary steering ratios are the same rounded value. Only
// the diagnostic +758 cursor uses integer division. Keep the two distinct.
if(slot134 && !frameFault && state134<65 && !(sp134&3u) &&
   sp134>=0x100010u && sp134<=0x80000000u-152u &&
   actor134>=0x100000u && actor134<=0x80000000u-1892u &&
   (sp134+152u<=actor134 || sp134-16u>=actor134+sizeof(DDHitFrame))){
    const u32 op=tab8035ACF0[state134];
    const u32 duration=tab8035AA98[state134];
    const bool pair=op==0x801BA380u && duration==0x801BA078u;
    const bool unit=op==0x801BA4A0u && duration==0x801BA2ACu;
    if(pair||unit){
        const u32 manager=p32(DriverManager::ptr());
        const unsigned limit=manager>=0x100000u&&manager<0x80000000u-52u?LD8(manager+52):0;
        const unsigned ticks=LD8(actor134+186);
        if(limit){
            auto *s=p<u32>(sp134);
            s[-4]=sp134;s[1]=0x801BA358u;
            c->r[5]=s[2]=s[4]=0x43300000u;
            c->r[30]=actor134;
            c->ctr=c->r[12]=0x800098a4u;
            c->r[3]=data134;
            c->f[31].u=(uint64_t(0x43300000u)<<32)|ticks;
            const double numerator=float(c->f[31].d-0x1p52);
            const float phase=float(numerator/double(limit));
            const float remain=float(1.0-double(phase));
            if(pair){
                const u32 whole=ticks<limit?0u:ticks/limit;
                s[6]=s[8]=s[10]=s[12]=s[14]=0x43300000u;
                s[3]=s[11]=s[15]=limit^0x80000000u;
                s[5]=s[9]=s[13]=ticks;
                s[7]=whole^0x80000000u;
                c->r[6]=state134;c->r[4]=1;
                c->f[5].d=c->ps1[5]=1.;
                c->f[4].d=0x1p52;c->f[3].d=0x1.000008p52;
                c->f[2].d=c->ps1[2]=numerator;
                c->f[1].d=c->ps1[1]=phase;
                c->f[0].d=c->ps1[0]=limit;
                slot134->weight[0]=remain;slot134->weight[1]=phase;
                STF32(actor134+1876,remain);
                // Reproduce signed zero in round-toward-negative mode.
                c->f[30].u=(uint64_t(0x43300000u)<<32)|s[7];
                STF32(actor134+1880,float(c->f[30].d-0x1.000008p52));
            }else{
                // Retain the initial division and subtraction for FPSCR.
                volatile float status167=remain;(void)status167;
                s[3]=ticks;s[5]=limit;c->r[4]=3;
                c->f[3].d=0x1p52;
                c->f[2].d=c->ps1[2]=numerator;
                c->f[1].d=c->ps1[1]=0.;
                c->f[0].d=c->ps1[0]=0.;
                slot134->weight[0]=1.f;slot134->weight[1]=0.f;
                slot134->weight[2]=slot134->weight[3]=0.f;
                STF32(actor134+1876,1.f);STF32(actor134+1880,0.f);
            }
            STF32(actor134+1884,0.f);STF32(actor134+1888,0.f);
            goto L_801BBC74;
        }
    }
}
c->r[30] = c->r[3];
c->r[0]=state134;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[0]=data134;
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801BBD24; }
c->lr = 0x801BA310u; fn_801BDCAC(c);
c->r[0] = LD8((c->r[3] + (uint32_t)52));
c->r[5] = 0x43300000u;
c->r[4] = LD8((c->r[30] + (uint32_t)186));
c->r[3] = c->r[30];
store134(8,c->r[5]); 
c->f[3].d=0x1.0000000000000p+52;
store134(12,c->r[4]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[1].u=(uint64_t(load134(8))<<32)|load134(12);
store134(20,c->r[0]); 
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[4] = (slot134?state134:LD32(c->r[30]+168));
store134(16,c->r[5]); 
c->f[1].u=(uint64_t(load134(16))<<32)|load134(20);
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[31].d); c->f[30].d = v; c->ps1[30] = v;  }
c->lr = 0x801BA358u; fn_801BA04C(c);
c->r[4] = (slot134?state134:LD32(c->r[30]+168));
c->r[31] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[4], 0x95u);
if ((CRB(1))) { goto L_801BBBD8; }
;
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[3]=p32(tab8035ACF0);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801BA380u: goto L_801BA380; case 0x801BA4A0u: goto L_801BA4A0; case 0x801BA558u: goto L_801BA558; case 0x801BA744u: goto L_801BA744; case 0x801BA93Cu: goto L_801BA93C; case 0x801BAAC0u: goto L_801BAAC0; case 0x801BABE4u: goto L_801BABE4; case 0x801BAF14u: goto L_801BAF14; case 0x801BB2D4u: goto L_801BB2D4; case 0x801BB66Cu: goto L_801BB66C; case 0x801BB9E0u: goto L_801BB9E0; case 0x801BBBD8u: goto L_801BBBD8; default: return; }
L_801BA380:
c->r[5] = LD8((c->r[30] + (uint32_t)186));
c->r[3] = 0x43300000u;
c->r[0] = c->r[31] ^ 0x80000000u;
store134(16,c->r[3]); 
c->f[4].d=0x1.0000000000000p+52;
c->r[4] = 0x0u;
store134(20,c->r[5]); 
c->f[3].d=0x1.0000080000000p+52;
c->f[0].u=(uint64_t(load134(16))<<32)|load134(20);
store134(12,c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[5].d=c->ps1[5]=0x1.0000000000000p+0;
store134(8,c->r[3]); 
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].u=(uint64_t(load134(8))<<32)|load134(12);
store134(24,c->r[3]); 
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
store134(32,c->r[3]); 
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
store134(44,c->r[0]); 
store134(40,c->r[3]); 
c->f[0].u=(uint64_t(load134(40))<<32)|load134(44);
{ double v = (double)(float)(c->f[5].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[2].d); } 
c->r[0] = LD8((c->r[30] + (uint32_t)186));
{ int32_t x = (int32_t)c->r[0], y = (int32_t)c->r[31]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
c->r[0] = c->r[0] ^ 0x80000000u;
store134(28,c->r[0]); 
c->f[2].u=(uint64_t(load134(24))<<32)|load134(28);
{ double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[1].d); } 
c->r[0] = LD8((c->r[30] + (uint32_t)186));
c->r[3] = (slot134?state134:LD32(c->r[30]+168));
store134(36,c->r[0]); 
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->f[1].u=(uint64_t(load134(32))<<32)|load134(36);
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{unsigned j=c->r[4]&255u;c->lr=0x801BA440u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[3] = LD8((c->r[30] + (uint32_t)186));
c->r[5] = 0x43300000u;
c->r[0] = c->r[31] ^ 0x80000000u;
c->r[6] = (slot134?state134:LD32(c->r[30]+168));
store134(52,c->r[3]); 
c->r[4] = 0x1u;
c->r[3] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
c->f[2].d=0x1.0000000000000p+52;
store134(48,c->r[5]); 
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[3] = r; }
c->f[1].d=0x1.0000080000000p+52;
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
store134(60,c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
store134(56,c->r[5]); 
c->r[12] = LD32(c->r[3]);
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
c->r[12] = LD32((c->r[12] + (uint32_t)28));
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->ctr = c->r[12];
{ uint32_t t = c->ctr; c->lr = 0x801BA49Cu; if(!ddFrameVirtual(c,t))return; }
goto L_801BBC74;
L_801BA4A0:
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[4] = 0x0u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA4DCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA504u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA52Cu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA554u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BA558:
c->r[4] = LD8((c->r[30] + (uint32_t)187));
c->r[3] = 0x43300000u;
c->r[0] = c->r[31] ^ 0x80000000u;
store134(56,c->r[3]); 
c->f[1].d=0x1.0000000000000p+52;
store134(60,c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
store134(48,c->r[3]); 
c->f[1].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
if ((!CRB(0))) { goto L_801BA5C0; }
c->lr = 0x801BA5A0u; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801BA5B0u; fn_8010C104(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
goto L_801BA5F4;
L_801BA5C0:
c->lr = 0x801BA5C4u; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ double v = (double)(float)(c->f[29].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(-fma(c->f[3].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801BA5E0u; fn_8010C104(c);
{ double v = (double)(float)c->f[1].d; c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
L_801BA5F4:
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
;
c->r[3]=p32(tab8033DDC0);
{ double v = (double)(float)c->f[0].d; c->f[2].d = v; c->ps1[2] = v;  }
c->r[3] = c->r[3] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[0] = LD32((c->r[3] + c->r[0]));
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BA634; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BA640;
L_801BA634:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BA640:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BA668; }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BA674;
L_801BA668:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BA674:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BA6A0; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BA6A0:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA6C8u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA6F0u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA718u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA740u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BA744:
c->r[4] = LD8((c->r[30] + (uint32_t)187));
c->r[3] = 0x43300000u;
c->r[0] = c->r[31] ^ 0x80000000u;
store134(56,c->r[3]); 
c->f[1].d=0x1.0000000000000p+52;
store134(60,c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
store134(48,c->r[3]); 
c->f[1].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
c->cr[0] = FCMP(c->f[28].d, c->f[0].d);
if ((!CRB(0))) { goto L_801BA7AC; }
c->lr = 0x801BA78Cu; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[28].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801BA79Cu; fn_8010C104(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
goto L_801BA7E0;
L_801BA7AC:
c->lr = 0x801BA7B0u; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ double v = (double)(float)(c->f[28].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(-fma(c->f[3].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801BA7CCu; fn_8010C104(c);
{ double v = (double)(float)c->f[1].d; c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
L_801BA7E0:
{ double v = (double)(float)c->f[0].d; c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x801BA7E8u; fn_801BDCAC(c);
{ uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
c->r[3]=p32(tab8033DDC0);
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[3] = c->r[3] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[0] = LD32((c->r[3] + c->r[0]));
{ double v = (double)(float)(c->f[0].d - c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BA82C; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BA838;
L_801BA82C:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BA838:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BA860; }
{ double v = (double)(float)(c->f[30].d * c->f[28].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BA86C;
L_801BA860:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[28].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BA86C:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BA898; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BA898:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA8C0u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA8E8u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA910u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BA938u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BA93C:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[5] = 0x43300000u;
c->r[4] = c->r[31] ^ 0x80000000u;
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
store134(60,c->r[3]); 
;
c->r[3]=p32(tab8033DDC0);
c->f[1].d=0x1.0000000000000p+52;
store134(56,c->r[5]); 
c->r[3] = c->r[3] + (uint32_t)4;
c->f[2].d=0x1.0000080000000p+52;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[4]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[0] = LD32((c->r[3] + c->r[0]));
store134(48,c->r[5]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->f[1].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
if ((CRB(2))) { goto L_801BA9B0; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BA9BC;
L_801BA9B0:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BA9BC:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BA9E4; }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BA9F0;
L_801BA9E4:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BA9F0:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BAA1C; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BAA1C:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAA44u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAA6Cu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAA94u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAABCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BAAC0:
c->r[4] = LD8((c->r[30] + (uint32_t)187));
c->r[3] = 0x43300000u;
c->r[0] = c->r[31] ^ 0x80000000u;
store134(56,c->r[3]); 
c->f[1].d=0x1.0000000000000p+52;
store134(60,c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x1.0000000000000p+0;
store134(48,c->r[3]); 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[1].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[4].d - c->f[29].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[28].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[29].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[5].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((CRB(2))) { goto L_801BAB44; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[5].d); } 
L_801BAB44:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAB68u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->f[1].u = c->f[28].u;
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAB90u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->f[1].u = c->f[29].u;
c->r[4] = 0x2u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BABB8u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BABE0u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BABE4:
c->lr = 0x801BABE8u; fn_801BDCAC(c);
c->r[31] = LD8((c->r[3] + (uint32_t)60));
c->lr = 0x801BABF0u; fn_801BDCAC(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[4]=p32(tab8033DDC0);
c->r[29] = LD8((c->r[3] + (uint32_t)61));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BAD0C; }
c->r[3] = c->r[30];
c->lr = 0x801BAC24u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BAD0C; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BAC38u; fn_801BD1D4(c);
c->r[28] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801BAC48u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t x = ~c->r[3], y = c->r[28], r = y - c->r[3]; c->r[0] = r; }
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((!CRB(0))) { goto L_801BACBC; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[29], c->r[0]);
if ((!CRB(0))) { goto L_801BAC80; }
ST8((c->r[30] + (uint32_t)187), c->r[29]); 
L_801BAC80:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[29]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BAD0C;
L_801BACBC:
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[31]);
if ((!CRB(0))) { goto L_801BAD08; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[31], c->r[0]);
if ((!CRB(0))) { goto L_801BACD4; }
ST8((c->r[30] + (uint32_t)187), c->r[31]); 
L_801BACD4:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[31]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BAD0C;
L_801BAD08:
c->f[29].d=c->ps1[29]=0x1.0000000000000p+0;
L_801BAD0C:
c->f[4].d=c->ps1[4]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[4].d - c->f[29].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[28].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[29].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[5].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((CRB(2))) { goto L_801BAD58; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[5].d); } 
L_801BAD58:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAD7Cu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->f[1].u = c->f[28].u;
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BADA4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->f[1].u = c->f[29].u;
c->r[4] = 0x2u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BADCCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BADF4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BBC74; }
c->r[3] = c->r[30];
c->lr = 0x801BAE20u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BBC74; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BAE34u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
c->lr = 0x801BAE3Cu; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[0] = LD8((c->r[3] + (uint32_t)60));
{ double v = (double)(float)(c->f[0].d + c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BBC74; }
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->cr[0] = CMPS((int32_t)c->r[0], 144);
if ((!CRB(0))) { goto L_801BAE70; }
goto L_801BAE80;
L_801BAE70:
c->cr[0] = CMPS((int32_t)c->r[0], 146);
if ((!CRB(0))) { goto L_801BAE80; }
c->r[29] = 0x4u;
goto L_801BAE84;
L_801BAE80:
c->r[29] = 0x3u;
L_801BAE84:
;
c->r[28] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[4] + c->r[28]));
c->lr = 0x801BAE9Cu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x0u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAEC4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
;
c->r[3] = c->r[30];
c->r[0]=p32(tab8033DDC0);
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->lr = 0x801BAEDCu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BAF04u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
ST32((c->r[30] + (uint32_t)1276), c->r[29]); 
ST32((c->r[30] + (uint32_t)1272), c->r[29]); 
ST32((c->r[30] + (uint32_t)1292), c->r[29]); 
goto L_801BBC74;
L_801BAF14:
c->cr[0] = CMPS((int32_t)c->r[4], 89);
if ((!CRB(0))) { goto L_801BAF28; }
c->cr[0] = CMPS((int32_t)c->r[4], 85);
if ((!CRB(0))) { goto L_801BAF34; }
goto L_801BB188;
L_801BAF28:
c->cr[0] = CMPS((int32_t)c->r[4], 91);
if ((!CRB(0))) { goto L_801BB188; }
goto L_801BB060;
L_801BAF34:
c->lr = 0x801BAF38u; fn_801BDCAC(c);
c->r[28] = LD8((c->r[3] + (uint32_t)60));
c->lr = 0x801BAF40u; fn_801BDCAC(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[4]=p32(tab8033DDC0);
c->r[29] = LD8((c->r[3] + (uint32_t)61));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB188; }
c->r[3] = c->r[30];
c->lr = 0x801BAF74u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB188; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BAF88u; fn_801BD1D4(c);
c->r[31] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801BAF98u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t x = ~c->r[3], y = c->r[31], r = y - c->r[3]; c->r[0] = r; }
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((!CRB(0))) { goto L_801BB00C; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[29], c->r[0]);
if ((!CRB(0))) { goto L_801BAFD0; }
ST8((c->r[30] + (uint32_t)187), c->r[29]); 
L_801BAFD0:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[29]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB188;
L_801BB00C:
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[28]);
if ((!CRB(0))) { goto L_801BB058; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[28], c->r[0]);
if ((!CRB(0))) { goto L_801BB024; }
ST8((c->r[30] + (uint32_t)187), c->r[28]); 
L_801BB024:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[28]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB188;
L_801BB058:
c->f[29].d=c->ps1[29]=0x1.0000000000000p+0;
goto L_801BB188;
L_801BB060:
c->lr = 0x801BB064u; fn_801BDCAC(c);
c->r[28] = LD8((c->r[3] + (uint32_t)62));
c->lr = 0x801BB06Cu; fn_801BDCAC(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[4]=p32(tab8033DDC0);
c->r[29] = LD8((c->r[3] + (uint32_t)63));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB188; }
c->r[3] = c->r[30];
c->lr = 0x801BB0A0u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB188; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BB0B4u; fn_801BD1D4(c);
c->r[31] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801BB0C4u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t x = ~c->r[3], y = c->r[31], r = y - c->r[3]; c->r[0] = r; }
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((!CRB(0))) { goto L_801BB138; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[29], c->r[0]);
if ((!CRB(0))) { goto L_801BB0FC; }
ST8((c->r[30] + (uint32_t)187), c->r[29]); 
L_801BB0FC:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[29]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB188;
L_801BB138:
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[28]);
if ((!CRB(0))) { goto L_801BB184; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[28], c->r[0]);
if ((!CRB(0))) { goto L_801BB150; }
ST8((c->r[30] + (uint32_t)187), c->r[28]); 
L_801BB150:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[28]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB188;
L_801BB184:
c->f[29].d=c->ps1[29]=0x1.0000000000000p+0;
L_801BB188:
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
;
c->r[3]=p32(tab8033DDC0);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[3] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
{ double v = (double)(float)(c->f[0].d - c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB1C4; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BB1D0;
L_801BB1C4:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BB1D0:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB1F8; }
{ double v = (double)(float)(c->f[30].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BB204;
L_801BB1F8:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[29].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BB204:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BB230; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BB230:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB258u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB280u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB2A8u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB2D0u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BB2D4:
c->lr = 0x801BB2D8u; fn_801BDCAC(c);
c->r[28] = LD8((c->r[3] + (uint32_t)69));
c->lr = 0x801BB2E0u; fn_801BDCAC(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[4]=p32(tab8033DDC0);
c->r[29] = LD8((c->r[3] + (uint32_t)70));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB3FC; }
c->r[3] = c->r[30];
c->lr = 0x801BB314u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB3FC; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BB328u; fn_801BD1D4(c);
c->r[31] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801BB338u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t x = ~c->r[3], y = c->r[31], r = y - c->r[3]; c->r[0] = r; }
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((!CRB(0))) { goto L_801BB3AC; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[29], c->r[0]);
if ((!CRB(0))) { goto L_801BB370; }
ST8((c->r[30] + (uint32_t)187), c->r[29]); 
L_801BB370:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[29]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB3FC;
L_801BB3AC:
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[28]);
if ((!CRB(0))) { goto L_801BB3F8; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[28], c->r[0]);
if ((!CRB(0))) { goto L_801BB3C4; }
ST8((c->r[30] + (uint32_t)187), c->r[28]); 
L_801BB3C4:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[28]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB3FC;
L_801BB3F8:
c->f[29].d=c->ps1[29]=0x1.0000000000000p+0;
L_801BB3FC:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB520; }
c->r[3] = c->r[30];
c->lr = 0x801BB428u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB520; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BB43Cu; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->lr = 0x801BB444u; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[0] = LD8((c->r[3] + (uint32_t)69));
{ double v = (double)(float)(c->f[0].d + c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BB520; }
c->r[0] = LD8((c->r[30] + (uint32_t)184));
c->r[29] = 0x3u;
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801BB494; }
c->r[3] = c->r[30];
c->lr = 0x801BB480u; fn_801C4E10(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801BB490; }
c->r[29] = 0x4u;
goto L_801BB494;
L_801BB490:
c->r[29] = 0x3u;
L_801BB494:
;
c->r[28] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[4] + c->r[28]));
c->lr = 0x801BB4ACu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x0u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB4D4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
;
c->r[3] = c->r[30];
c->r[0]=p32(tab8033DDC0);
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->lr = 0x801BB4ECu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB514u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
ST32((c->r[30] + (uint32_t)1276), c->r[29]); 
ST32((c->r[30] + (uint32_t)1272), c->r[29]); 
ST32((c->r[30] + (uint32_t)1292), c->r[29]); 
L_801BB520:
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
;
c->r[3]=p32(tab8033DDC0);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[3] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
{ double v = (double)(float)(c->f[0].d - c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB55C; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BB568;
L_801BB55C:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BB568:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB590; }
{ double v = (double)(float)(c->f[30].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BB59C;
L_801BB590:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[29].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BB59C:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BB5C8; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BB5C8:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB5F0u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB618u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB640u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB668u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BB66C:
c->lr = 0x801BB670u; fn_801BDCAC(c);
c->r[28] = LD8((c->r[3] + (uint32_t)73));
c->lr = 0x801BB678u; fn_801BDCAC(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[4]=p32(tab8033DDC0);
c->r[29] = LD8((c->r[3] + (uint32_t)74));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB794; }
c->r[3] = c->r[30];
c->lr = 0x801BB6ACu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB794; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BB6C0u; fn_801BD1D4(c);
c->r[31] = LDS16((c->r[3] + (uint32_t)6));
c->r[3] = c->r[30];
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801BB6D0u; fn_801BD1D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t x = ~c->r[3], y = c->r[31], r = y - c->r[3]; c->r[0] = r; }
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((!CRB(0))) { goto L_801BB744; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[29], c->r[0]);
if ((!CRB(0))) { goto L_801BB708; }
ST8((c->r[30] + (uint32_t)187), c->r[29]); 
L_801BB708:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[29]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB794;
L_801BB744:
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[28]);
if ((!CRB(0))) { goto L_801BB790; }
c->r[0] = LD8((c->r[30] + (uint32_t)187));
c->cr[0] = CMPU(c->r[28], c->r[0]);
if ((!CRB(0))) { goto L_801BB75C; }
ST8((c->r[30] + (uint32_t)187), c->r[28]); 
L_801BB75C:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[0] = 0x43300000u;
store134(56,c->r[0]); 
c->f[2].d=0x1.0000000000000p+52;
store134(60,c->r[3]); 
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[28]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
store134(48,c->r[0]); 
c->f[0].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_801BB794;
L_801BB790:
c->f[29].d=c->ps1[29]=0x1.0000000000000p+0;
L_801BB794:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BB894; }
c->r[3] = c->r[30];
c->lr = 0x801BB7C0u; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BB894; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BB7D4u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->lr = 0x801BB7DCu; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[0] = LD8((c->r[3] + (uint32_t)73));
{ double v = (double)(float)(c->f[0].d + c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_801BB894; }
c->r[0] = 0x3u;
;
c->r[28] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[3] = c->r[30];
c->r[4]=p32(tab8033DDC0);
c->r[4] = LD32((c->r[4] + c->r[28]));
c->lr = 0x801BB81Cu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x0u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB844u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
;
c->r[3] = c->r[30];
c->r[0]=p32(tab8033DDC0);
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->lr = 0x801BB85Cu; fn_801BD1D4(c);
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[5] = c->r[3];
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB884u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098b8u;slot134->anm[j]=p<J3DAnmTransform>(c->r[5]);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+20);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = 0x3u;
ST32((c->r[30] + (uint32_t)1276), c->r[0]); 
ST32((c->r[30] + (uint32_t)1272), c->r[0]); 
ST32((c->r[30] + (uint32_t)1292), c->r[0]); 
L_801BB894:
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
;
c->r[3]=p32(tab8033DDC0);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[3] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
{ double v = (double)(float)(c->f[0].d - c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB8D0; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BB8DC;
L_801BB8D0:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BB8DC:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BB904; }
{ double v = (double)(float)(c->f[30].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BB910;
L_801BB904:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[29].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BB910:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BB93C; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BB93C:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB964u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB98Cu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB9B4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BB9DCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
goto L_801BBC74;
L_801BB9E0:
c->r[3] = LD8((c->r[30] + (uint32_t)187));
c->r[5] = 0x43300000u;
c->r[4] = c->r[31] ^ 0x80000000u;
c->r[0] = LD32((c->r[30] + (uint32_t)1276));
store134(60,c->r[3]); 
;
c->r[3]=p32(tab8033DDC0);
c->f[1].d=0x1.0000000000000p+52;
store134(56,c->r[5]); 
c->r[3] = c->r[3] + (uint32_t)4;
c->f[2].d=0x1.0000080000000p+52;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->f[0].u=(uint64_t(load134(56))<<32)|load134(60);
store134(52,c->r[4]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[0] = LD32((c->r[3] + c->r[0]));
store134(48,c->r[5]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = CMPS((int32_t)c->r[0], 0);
c->f[1].u=(uint64_t(load134(48))<<32)|load134(52);
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
if ((CRB(2))) { goto L_801BBA54; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
goto L_801BBA60;
L_801BBA54:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); STF32(ea, c->f[0].d); } 
L_801BBA60:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BBA88; }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
goto L_801BBA94;
L_801BBA88:
{ uint32_t ea = (c->r[30] + (uint32_t)1884); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); STF32(ea, c->f[0].d); } 
L_801BBA94:
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(2))) { goto L_801BBAC0; }
{ uint32_t ea = (c->r[30] + (uint32_t)1876); STF32(ea, c->f[4].d); } 
L_801BBAC0:
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)1876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBAE8u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[30] + (uint32_t)1880); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBB10u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)1884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBB38u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
{ uint32_t ea = (c->r[30] + (uint32_t)1888); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBB60u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
;
c->r[3]=p32(tab8033DDC0);
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[30] + (uint32_t)616), c->r[0]); 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_801BBC74; }
c->r[3] = c->r[30];
c->lr = 0x801BBB8Cu; fn_801BD1D4(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_801BBC74; }
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = c->r[30];
c->lr = 0x801BBBA0u; fn_801BD1D4(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->lr = 0x801BBBA8u; fn_801BDCAC(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[0] = LD8((c->r[3] + (uint32_t)70));
{ double v = (double)(float)(c->f[0].d + c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)60));
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_801BBC74; }
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)186), c->r[0]); 
goto L_801BBC74;
L_801BBBD8:
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->f[1].u = c->f[30].u;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = 0x0u;
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBBFCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->f[1].u = c->f[31].u;
c->r[4] = 0x1u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBC24u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBC4Cu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBC74u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
L_801BBC74:
c->r[3]=p32(DriverData::mspDriverData);
c->r[0] = LD16((c->r[3] + (uint32_t)26));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801BBD24; }
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x0u;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBCACu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x1u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBCD4u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x2u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBCFCu;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
c->r[0] = (slot134?state134:LD32(c->r[30]+168));
c->r[4] = 0x3u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=(slot134&&c->r[3]==index134)?data134:LD32(c->r[3]+628);
{unsigned j=c->r[4]&255u;c->lr=0x801BBD24u;
 if(slot134&&c->r[3]==data134&&j<4){
  c->ctr=c->r[12]=0x800098a4u;slot134->weight[j]=float(c->f[1].d);if(frameFault)return;
 }else{
  c->ctr=c->r[12]=LD32(LD32(c->r[3])+28);
  if(!ddFrameVirtual(c,c->ctr))return;
 }}
L_801BBD24:
{const u32 sp132=c->r[1];
if(!(sp132&3u)&&sp132>=0x100000u&&sp132<=0x80000000u-152u){
 const auto* w=p<u32>(sp132);
 {float b; __builtin_memcpy(&b,w+35,4); c->ps1[31]=double(b);}
 c->f[31].u=(uint64_t(w[32])<<32)|w[33];
 {float b; __builtin_memcpy(&b,w+31,4); c->ps1[30]=double(b);}
 c->f[30].u=(uint64_t(w[28])<<32)|w[29];
 {float b; __builtin_memcpy(&b,w+27,4); c->ps1[29]=double(b);}
 c->f[29].u=(uint64_t(w[24])<<32)|w[25];
 {float b; __builtin_memcpy(&b,w+23,4); c->ps1[28]=double(b);}
 c->f[28].u=(uint64_t(w[20])<<32)|w[21];
 __builtin_memcpy(c->r+28,w+16,16); c->lr=c->r[0]=w[37]; c->r[1]+=144u;
}else{
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
}}
RET();
}
static void fn_801B8C78(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)240));
c->lr = 0x801B8C94u; fn_801C0648(c);
c->r[4] = LD32((c->r[31] + (uint32_t)1288));
c->r[3] = c->r[31];
c->lr = 0x801B8CA0u; fn_801C4CFC(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801B8D88; }
c->r[0] = LD32((c->r[31] + (uint32_t)1292));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8CC8u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8CE0; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8CE0u; fn_801C0368(c);
L_801B8CE0:
c->r[0] = LD32((c->r[31] + (uint32_t)1292));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[29] = c->r[4] + (uint32_t)4;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[29] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8D04u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8D1C; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8D1Cu; fn_801C0368(c);
L_801B8D1C:
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8D3Cu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8D54; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8D54u; fn_801C0368(c);
L_801B8D54:
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[29] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8D6Cu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8D84u; fn_801C0368(c);
goto L_801B90E8;
L_801B8D88:
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
c->cr[0] = CMPS((int32_t)c->r[0], 21);
if ((!CRB(0))) { goto L_801B8DB4; }
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(0))) { goto L_801B8DA8; }
c->cr[0] = CMPS((int32_t)c->r[0], 9);
if ((!CRB(0))) { goto L_801B8F48; }
goto L_801B9078;
L_801B8DA8:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(0))) { goto L_801B8EB0; }
goto L_801B8DC8;
L_801B8DB4:
c->cr[0] = CMPS((int32_t)c->r[0], 65);
if ((!CRB(0))) { goto L_801B9078; }
c->cr[0] = CMPS((int32_t)c->r[0], 63);
if ((!CRB(0))) { goto L_801B8FC0; }
goto L_801B9078;
L_801B8DC8:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8DE4u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8DFC; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8DFCu; fn_801C0368(c);
L_801B8DFC:
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 126);
if ((!CRB(0))) { goto L_801B8E1C; }
c->cr[0] = CMPS((int32_t)c->r[0], 55);
if ((!CRB(0))) { goto L_801B8E30; }
c->cr[0] = CMPS((int32_t)c->r[0], 49);
if ((!CRB(0))) { goto L_801B8E24; }
goto L_801B8E30;
L_801B8E1C:
c->cr[0] = CMPS((int32_t)c->r[0], 128);
if ((!CRB(0))) { goto L_801B8E30; }
L_801B8E24:
c->r[0] = LD32((c->r[31] + (uint32_t)168));
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
goto L_801B8E38;
L_801B8E30:
c->r[0] = 0x3u;
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
L_801B8E38:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8E58u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8E70; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8E70u; fn_801C0368(c);
L_801B8E70:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[30] = LD32((c->r[4] + (uint32_t)4));
c->r[4] = c->r[30];
c->lr = 0x801B8E94u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8EACu; fn_801C0368(c);
goto L_801B90E8;
L_801B8EB0:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8ECCu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8EE4; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8EE4u; fn_801C0368(c);
L_801B8EE4:
c->r[0] = LD32((c->r[31] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 61);
if ((!CRB(0))) { goto L_801B8F04; }
c->cr[0] = CMPS((int32_t)c->r[0], 55);
if ((!CRB(0))) { goto L_801B8EFC; }
goto L_801B8F04;
L_801B8EFC:
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
goto L_801B8F0C;
L_801B8F04:
c->r[0] = 0x4u;
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
L_801B8F0C:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8F2Cu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8F44u; fn_801C0368(c);
goto L_801B90E8;
L_801B8F48:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8F64u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8F7C; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8F7Cu; fn_801C0368(c);
L_801B8F7C:
c->r[0] = 0x0u;
;
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8FA4u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8FBCu; fn_801C0368(c);
goto L_801B90E8;
L_801B8FC0:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B8FDCu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B8FF4; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B8FF4u; fn_801C0368(c);
L_801B8FF4:
c->r[5] = LD32((c->r[31] + (uint32_t)1288));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = c->r[5] + (uint32_t)63;
ST32((c->r[31] + (uint32_t)1280), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B9020u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B9038; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B9038u; fn_801C0368(c);
L_801B9038:
c->r[0] = LD32((c->r[31] + (uint32_t)1280));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[30] = LD32((c->r[4] + (uint32_t)4));
c->r[4] = c->r[30];
c->lr = 0x801B905Cu; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B9074u; fn_801C0368(c);
goto L_801B90E8;
L_801B9078:
;
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[30] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[30];
c->lr = 0x801B9094u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90AC; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B90ACu; fn_801C0368(c);
L_801B90AC:
c->r[0] = LD32((c->r[31] + (uint32_t)1288));
;
c->r[4]=p32(tab8033DDC0);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[30] = LD32((c->r[4] + (uint32_t)4));
c->r[4] = c->r[30];
c->lr = 0x801B90D0u; fn_801BD23C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801B90E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[4] = c->r[30];
c->r[5] = LD32((c->r[31] + (uint32_t)144));
c->lr = 0x801B90E8u; fn_801C0368(c);
L_801B90E8:
{ uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801C0648(CPU* c) {
c->r[4] = 0x0u;
c->r[0] = 0x4u;
c->r[5] = c->r[4];
c->ctr = c->r[0];
L_801C0658:
c->r[0] = c->r[4] + (uint32_t)24;
c->r[4] = c->r[4] + (uint32_t)24;
ST32((c->r[3] + c->r[0]), c->r[5]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_801C0658; }
RET();
}
static void fn_801C066C(CPU* c) {
c->r[0] = 0x0u;
ST32((c->r[3] + (uint32_t)120), c->r[0]); 
RET();
}
static void fn_801C4C6C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)168));
c->lr = 0x801C4C80u; fn_801C4C90(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void frag_801BBD80(CPU*c){
    // ddPoseReset163: ddHStep owns both disjoint buffers. All sixteen
    // sample records and the command mirror remain current every step.
    // Defer to the original code for the exact queued-command expiry.
    const u32 base163=c->r[27];
    if(!(base163&3u) && base163>=0x100000u && base163<=0x80000000u-1960u &&
       c->r[0]==8 && c->r[28]==0 && c->f[0].d==-1.0){
        auto w=p<u32>(base163);
        const u32 locked=w[232/4],ticks=w[1300/4];
        if(locked || ticks!=1){
            #pragma GCC unroll 8
            for(int i=0;i<8;++i){
                w[1892/4+i]=0xbf800000u;
                w[1924/4+i]=~0u;
            }
            w[1956/4]=0;
            if(!locked && s32(ticks)>0)w[1300/4]=ticks-1;
            const u32 state=w[1268/4],previous=w[1272/4];
            const u32 shown=locked?state:w[168/4],last=locked?previous:w[1276/4];
            w[1288/4]=shown;w[1292/4]=last;
            const bool changed=state!=shown;
            w[1284/4]=changed;
            if(locked||changed){w[168/4]=state;w[1276/4]=previous;}
            c->r[0]=changed?previous:0;
            c->r[3]=state;c->r[4]=~0u;c->r[5]=base163+28;
            c->ctr=0;c->cr[0]=CMPS(s32(state),s32(shown));
            return;
        }
    }
L_801BBD80: c->r[3] = 0x0u;
L_801BBD84: c->r[4] = 0xFFFFFFFFu;
L_801BBD88: c->ctr = c->r[0];
L_801BBD8C: { uint32_t x = c->r[27], y = c->r[3], r = x + y; c->r[5] = r; }
L_801BBD90: c->r[3] = c->r[3] + (uint32_t)4;
L_801BBD94: { uint32_t ea = (c->r[5] + (uint32_t)1892); STF32(ea, c->f[0].d); } 
L_801BBD98: ST32((c->r[5] + (uint32_t)1924), c->r[4]); 
L_801BBD9C: c->ctr--; if ((c->ctr != 0)) {  goto L_801BBD8C; }
L_801BBDA0: c->r[0] = 0x0u;
L_801BBDA4: ST32((c->r[27] + (uint32_t)1956), c->r[0]); 
L_801BBDA8: c->r[0] = LD32((c->r[27] + (uint32_t)232));
L_801BBDAC: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BBDB0: if ((!CRB(2))) { goto L_801BBDE8; }
L_801BBDB4: c->r[3] = LD32((c->r[27] + (uint32_t)1300));
L_801BBDB8: c->cr[0] = CMPS((int32_t)c->r[3], 0);
L_801BBDBC: if ((!CRB(1))) { goto L_801BBDE8; }
L_801BBDC0: c->r[0] = c->r[3] + (uint32_t)-1;
L_801BBDC4: ST32((c->r[27] + (uint32_t)1300), c->r[0]); 
L_801BBDC8: c->r[0] = LD32((c->r[27] + (uint32_t)1300));
L_801BBDCC: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BBDD0: if ((!CRB(2))) { goto L_801BBDE8; }
L_801BBDD4: c->r[4] = LD32((c->r[27] + (uint32_t)1296));
L_801BBDD8: c->r[3] = c->r[27];
L_801BBDDC: c->lr = 0x801BBDE0u; fn_801B6EDC(c);
L_801BBDE0: c->r[0] = 0xFFFFFFFFu;
L_801BBDE4: ST32((c->r[27] + (uint32_t)1296), c->r[0]); 
L_801BBDE8: c->r[0] = c->r[28] & 0xFFFFu; SET_CR0(c->r[0]);
L_801BBDEC: if ((CRB(2))) { goto L_801BBE00; }
L_801BBDF0: c->r[3] = c->r[27];
L_801BBDF4: c->r[4] = c->r[28];
L_801BBDF8: c->lr = 0x801BBDFCu; fn_80181C18(c);
L_801BBDFC: goto L_801BCF44;
L_801BBE00: ;
L_801BBE04: c->r[0] = LD32((c->r[27] + (uint32_t)232));
L_801BBE08: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BBE0C: if ((CRB(2))) { goto L_801BBE20; }
L_801BBE10: c->r[0] = LD32((c->r[27] + (uint32_t)1268));
L_801BBE14: ST32((c->r[27] + (uint32_t)168), c->r[0]); 
L_801BBE18: c->r[0] = LD32((c->r[27] + (uint32_t)1272));
L_801BBE1C: ST32((c->r[27] + (uint32_t)1276), c->r[0]); 
L_801BBE20: c->r[0] = LD32((c->r[27] + (uint32_t)168));
L_801BBE24: ST32((c->r[27] + (uint32_t)1288), c->r[0]); 
L_801BBE28: c->r[0] = LD32((c->r[27] + (uint32_t)1276));
L_801BBE2C: ST32((c->r[27] + (uint32_t)1292), c->r[0]); 
L_801BBE30: c->r[3] = LD32((c->r[27] + (uint32_t)1268));
L_801BBE34: c->r[0] = LD32((c->r[27] + (uint32_t)168));
L_801BBE38: c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
L_801BBE3C: if ((CRB(2))) { goto L_801BBE5C; }
L_801BBE40: c->r[0] = 0x1u;
L_801BBE44: ST32((c->r[27] + (uint32_t)1284), c->r[0]); 
L_801BBE48: c->r[0] = LD32((c->r[27] + (uint32_t)1268));
L_801BBE4C: ST32((c->r[27] + (uint32_t)168), c->r[0]); 
L_801BBE50: c->r[0] = LD32((c->r[27] + (uint32_t)1272));
L_801BBE54: ST32((c->r[27] + (uint32_t)1276), c->r[0]); 
L_801BBE58: goto L_801BBE64;
L_801BBE5C: c->r[0] = 0x0u;
L_801BBE60: ST32((c->r[27] + (uint32_t)1284), c->r[0]); 
return;
L_801BBE64: return;
L_801BCF44: frameFault=true;return;
}
static void frag_801BC0F0(CPU*c){
L_801BC0F0: c->r[0] = LD32((c->r[27] + (uint32_t)232));
L_801BC0F4: c->r[30] = c->r[3];
L_801BC0F8: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BC0FC: if ((!CRB(2))) { goto L_801BC108; }
L_801BC100: c->r[3] = c->r[27];
L_801BC104: c->lr = 0x801BC108u; fn_801B97E0(c);
L_801BC108: c->r[0] = LD32((c->r[27] + (uint32_t)212));
L_801BC10C: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BC110: if ((CRB(2))) { goto L_801BC11C; }
L_801BC114: c->r[3] = c->r[27];
L_801BC118: c->lr = 0x801BC11Cu; fn_801B6888(c);
L_801BC11C: c->r[0] = 0x0u;
L_801BC120: ST32((c->r[27] + (uint32_t)212), c->r[0]); 
return;
}
static void frag_801BC314(CPU*c){
    // The PAL command dispatcher restores r27. Keep fallbacks for
    // foreign/unaligned frame banks and re-read fields after each call.
    const u32 bank183=c->r[27];
    const bool ok183=!(bank183&3u)&&bank183-0x100000u<=0x7ff00000u-1284u;
    auto direct183=[&](u32 addr)->u32{
        if(__builtin_expect(!ok183 || bank183!=c->r[27],0))return LD32(addr);
        u32 val;__builtin_memcpy(&val,p<const void>(addr),4);return val;
    };
L_801BC314: c->r[0] = direct183((c->r[27] + (uint32_t)200));
L_801BC318: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BC31C: if ((!CRB(2))) { goto L_801BC388; }
L_801BC320: c->r[5] = direct183((c->r[27] + (uint32_t)168));
L_801BC324: c->r[3] = c->r[27];
L_801BC328: c->r[4] = c->r[27] + (uint32_t)1304;
L_801BC32C: c->lr = 0x801BC330u; fn_801B7000(c);
L_801BC330: c->r[0] = LD8((c->r[27] + (uint32_t)172));
L_801BC334: c->cr[0] = CMPU(c->r[0], 0x0u);
L_801BC338: if ((CRB(2))) { goto L_801BC350; }
L_801BC33C: c->r[5] = direct183((c->r[27] + (uint32_t)1276));
L_801BC340: c->r[3] = c->r[27];
L_801BC344: c->r[4] = c->r[27] + (uint32_t)1416;
L_801BC348: c->lr = 0x801BC34Cu; fn_801B7000(c);
L_801BC34C: goto L_801BC388;
L_801BC350: c->r[0] = direct183((c->r[27] + (uint32_t)168));
L_801BC354: c->cr[0] = CMPS((int32_t)c->r[0], 63);
L_801BC358: if ((!CRB(0))) { goto L_801BC370; }
L_801BC35C: c->cr[0] = CMPS((int32_t)c->r[0], 21);
L_801BC360: if ((!CRB(0))) { goto L_801BC388; }
L_801BC364: c->cr[0] = CMPS((int32_t)c->r[0], 13);
L_801BC368: if ((!CRB(0))) { goto L_801BC378; }
L_801BC36C: goto L_801BC388;
L_801BC370: c->cr[0] = CMPS((int32_t)c->r[0], 65);
L_801BC374: if ((!CRB(0))) { goto L_801BC388; }
L_801BC378: c->r[5] = direct183((c->r[27] + (uint32_t)1280));
L_801BC37C: c->r[3] = c->r[27];
L_801BC380: c->r[4] = c->r[27] + (uint32_t)1528;
L_801BC384: c->lr = 0x801BC388u; fn_801B7000(c);
L_801BC388: c->r[3] = c->r[27];
L_801BC38C: c->lr = 0x801BC390u; fn_801B8804(c);
return;
}
static void frag_801BCD3C(CPU*c){
L_801BCD3C: c->r[0] = LD32((c->r[27] + (uint32_t)168));
L_801BCD40: c->r[3] = LD32((c->r[27] + (uint32_t)1288));
L_801BCD44: c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[3]);
L_801BCD48: if ((CRB(2))) { goto L_801BCDEC; }
L_801BCD4C: c->cr[0] = CMPS((int32_t)c->r[3], 106);
L_801BCD50: if ((!CRB(0))) { goto L_801BCD8C; }
L_801BCD54: c->cr[0] = CMPS((int32_t)c->r[3], 63);
L_801BCD58: if ((!CRB(0))) { goto L_801BCD74; }
L_801BCD5C: c->cr[0] = CMPS((int32_t)c->r[3], 54);
L_801BCD60: if ((CRB(2))) { goto L_801BCDC4; }
L_801BCD64: if ((!CRB(0))) { goto L_801BCDD8; }
L_801BCD68: c->cr[0] = CMPS((int32_t)c->r[3], 51);
L_801BCD6C: if ((CRB(2))) { goto L_801BCDC4; }
L_801BCD70: goto L_801BCDD8;
L_801BCD74: c->cr[0] = CMPS((int32_t)c->r[3], 69);
L_801BCD78: if ((CRB(2))) { goto L_801BCDC4; }
L_801BCD7C: if ((!CRB(0))) { goto L_801BCDD8; }
L_801BCD80: c->cr[0] = CMPS((int32_t)c->r[3], 65);
L_801BCD84: if ((!CRB(0))) { goto L_801BCDD8; }
L_801BCD88: goto L_801BCDC4;
L_801BCD8C: c->cr[0] = CMPS((int32_t)c->r[3], 120);
L_801BCD90: if ((CRB(2))) { goto L_801BCDC4; }
L_801BCD94: if ((!CRB(0))) { goto L_801BCDB8; }
L_801BCD98: c->cr[0] = CMPS((int32_t)c->r[3], 110);
L_801BCD9C: if ((!CRB(0))) { goto L_801BCDAC; }
L_801BCDA0: c->cr[0] = CMPS((int32_t)c->r[3], 108);
L_801BCDA4: if ((!CRB(0))) { goto L_801BCDD8; }
L_801BCDA8: goto L_801BCDC4;
L_801BCDAC: c->cr[0] = CMPS((int32_t)c->r[3], 117);
L_801BCDB0: if ((!CRB(0))) { goto L_801BCDD8; }
L_801BCDB4: goto L_801BCDC4;
L_801BCDB8: c->cr[0] = CMPS((int32_t)c->r[3], 135);
L_801BCDBC: if ((CRB(2))) { goto L_801BCDC4; }
L_801BCDC0: goto L_801BCDD8;
L_801BCDC4: c->r[4] = LD32((c->r[27] + (uint32_t)1288));
L_801BCDC8: c->r[3] = c->r[27];
L_801BCDCC: c->lr = 0x801BCDD0u; fn_801B6EDC(c);
L_801BCDD0: c->r[0] = 0x1u;
L_801BCDD4: ST32((c->r[27] + (uint32_t)1284), c->r[0]); 
L_801BCDD8: c->r[3] = 0x0u;
L_801BCDDC: ST8((c->r[27] + (uint32_t)187), c->r[3]); 
L_801BCDE0: c->r[0] = LD32((c->r[27] + (uint32_t)200));
L_801BCDE4: ST32((c->r[27] + (uint32_t)212), c->r[0]); 
L_801BCDE8: ST32((c->r[27] + (uint32_t)200), c->r[3]); 
L_801BCDEC: c->r[3] = c->r[27];
L_801BCDF0: c->lr = 0x801BCDF4u; fn_801BFF68(c);
L_801BCDF4: c->cr[0] = CMPS((int32_t)c->r[3], 0);
L_801BCDF8: if ((CRB(2))) { goto L_801BCE1C; }
L_801BCDFC: c->r[0] = LD32((c->r[27] + (uint32_t)200));
L_801BCE00: c->cr[0] = CMPS((int32_t)c->r[0], 1);
L_801BCE04: if ((!CRB(2))) { goto L_801BCE1C; }
L_801BCE08: ST32((c->r[27] + (uint32_t)212), c->r[0]); 
L_801BCE0C: c->r[3] = 0x0u;
L_801BCE10: c->r[0] = 0x1u;
L_801BCE14: ST32((c->r[27] + (uint32_t)200), c->r[3]); 
L_801BCE18: ST32((c->r[27] + (uint32_t)1284), c->r[0]); 
L_801BCE1C: c->r[3] = LD32((c->r[27] + (uint32_t)168));
L_801BCE20: c->r[0] = LD32((c->r[27] + (uint32_t)1288));
L_801BCE24: c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
L_801BCE28: if ((!CRB(2))) { goto L_801BCE38; }
L_801BCE2C: c->r[0] = LD32((c->r[27] + (uint32_t)1284));
L_801BCE30: c->cr[0] = CMPS((int32_t)c->r[0], 0);
L_801BCE34: if ((CRB(2))) { goto L_801BCEC0; }
return;
L_801BCE38: return;
L_801BCEC0: return;
}
static void frag_801BCEC0(CPU*c){
L_801BCEC0: c->r[3] = LD32((c->r[27] + (uint32_t)1288));
L_801BCEC4: c->r[0] = 0x0u;
L_801BCEC8: ST32((c->r[27] + (uint32_t)168), c->r[3]); 
L_801BCECC: c->r[3] = LD32((c->r[27] + (uint32_t)1292));
L_801BCED0: ST32((c->r[27] + (uint32_t)1276), c->r[3]); 
L_801BCED4: c->r[3] = LD32((c->r[27] + (uint32_t)168));
L_801BCED8: ST32((c->r[27] + (uint32_t)1268), c->r[3]); 
L_801BCEDC: c->r[3] = LD32((c->r[27] + (uint32_t)1276));
L_801BCEE0: ST32((c->r[27] + (uint32_t)1272), c->r[3]); 
L_801BCEE4: ;
return;
}
static bool ddFrameVirtual(CPU*c,u32 t){
    switch(t){
    case 0x801cbef8:fn_801CBEF8(c);break;case 0x801cbf04:fn_801CBF04(c);break;
    case 0x801cbf10:fn_801CBF10(c);break;case 0x801cbf20:fn_801CBF20(c);break;
    case 0x801b687c:fn_801B687C(c);break;case 0x801b4f10:fn_801B4F10(c);break;
    case 0x801bde7c:fn_801BDE7C(c);break;case 0x801bd318:break;
    case 0x800096d0:case 0x80009700:{
        if(!frameCtx||c->r[3]!=p32(&frameCtx->additive.slot)||(c->r[4]&255)>=4){frameFault=true;return false;}
        unsigned j=c->r[4]&255;if(t==0x800096d0)frameCtx->additive.slot.anm[j]=p<J3DAnmTransform>(c->r[5]);else frameCtx->additive.slot.weight[j]=float(c->f[1].d);break;}
    case 0x800098a4:case 0x800098b8:{
        auto s=p<DDHitSlot>(c->r[3]);unsigned j=c->r[4]&255;
        if(!frameCtx||j>=4||uintptr_t(s)-uintptr_t(frameCtx->slots)>=sizeof frameCtx->slots){frameFault=true;return false;}
        if(t==0x800098a4)s->weight[j]=float(c->f[1].d);else s->anm[j]=p<J3DAnmTransform>(c->r[5]);
        break;
    }
    default:frameFault=true;return false;
    }
    return !frameFault;
}

template<void (*fn)(CPU*)>static void call(DriverModel*d,int cmd,float x=0,float y=0){
    alignas(16) u8 stack[512];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=p32(d);c.r[4]=cmd;
    c.f[1].d=x;c.f[2].d=y;fn(&c);
}
// Unlike call() above this original entry has two independent int arguments.
template<void (*fn)(CPU*)>static void damageCall(DriverModel*d,int facing,int big){
    alignas(16) u8 stack[512];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);
    c.r[3]=p32(d);c.r[4]=facing;c.r[5]=big;fn(&c);
}
// Attached only during original ordered, nonfrozen DriverModel logic; this path never runs on render workers.

static void fn_800571B4(CPU*c){p<J3DFrameCtrl>(c->r[3])->update();}
static void fn_80074FEC(CPU*c){if(c->faceOwner&&rd<u32>(c->faceOwner+0x14)==c->r[4])wr<u32>(c->faceOwner+0x14,0);c->r[3]=0;}
static void fn_80075360(CPU*c){if(c->faceOwner)wr<u32>(c->faceOwner+0x14,c->r[4]);c->r[3]=0;}
static void fn_80112A04(CPU*c){auto*audio=p<GameAudio::CharacterSoundMgr>(c->r[3]);c->r[3]=audio&&audio->handles_&&audio->getNumHandles()>0&&bool(audio->getHandle(0));}
static void fn_801C4304(CPU*c){u32 t=c->r[3];auto*bank=p<J3DAnmObjMatTexPattern>(t+0x50);if(!bank->mAnmBase)return;ddFaceNormalWink(&bank->mFrameCtrl,p<unsigned>(t+0x214),static_cast<J3DAnmTexPattern*>(bank->mAnmBase),stGetRnd(5));}
static void fn_801C4A50(CPU*c){u32 t=c->r[3];u32 mode=rd<u32>(t+0x218);if(mode>=14)return;auto*b=p<J3DAnmObjMatTexPattern>(t+0x50+32*mode);if(b->mAnmBase)ddFaceBasicExpression(&b->mFrameCtrl,static_cast<J3DAnmTexPattern*>(b->mAnmBase));}
static void fn_801C44F0(CPU*c){fn_801C4A50(c);}
static void fn_801C454C(CPU*){}

static void fn_801C38C0(CPU*);
static void fn_801C43DC(CPU*);
static void fn_801C4550(CPU*);
static void fn_801C4658(CPU*);
static void fn_801C4814(CPU*);
static void fn_801C491C(CPU*);
static void fn_801BF96C(CPU*);
static void fn_801BF980(CPU*);
static void fn_801BF994(CPU*);
static void fn_801BF49C(CPU*);
static const uint32_t facet_8035B5C0[]={0x801c4288,0x801c4294,0x801c42a0,0x801c42ac,0x801c42b8,0x801c42c4,0x801c42d0,0x801c42dc,0x801c42e8,0x801c42e8,0x801c42e8,0x801c42e8,0x801c42e8,0x801c42e8};
static const uint32_t facet_8035B5F8[]={0x801c39ec,0x801c4264,0x801c39ec,0x801c4264,0x801c4264,0x801c4264,0x801c4264,0x801c39ec,0x801c394c,0x801c39ec,0x801c39ec,0x801c39ec,0x801c394c,0x801c394c};
static void fn_801C38C0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = c->r[3];
c->r[29] = 0x0u;
c->r[28] = 0x0u;
c->r[30] = LD32((c->r[3] + (uint32_t)540));
c->lr = 0x801C38E4u; fn_801BDCAC(c);
{ uint32_t x = c->r[3], y = c->r[30], r = x + y; c->r[3] = r; }
c->r[0] = LD8((c->r[3] + (uint32_t)1976));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801C3904; }
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_801C3904; }
c->r[29] = 0x1u;
L_801C3904:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->r[3] = LD32((c->r[3] + (uint32_t)1728));
c->lr = 0x801C3910u; fn_80112A04(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801C391C; }
c->r[28] = 0x1u;
L_801C391C:
c->r[4] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C42F0; }
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->cr[0] = CMPU(c->r[0], 0xDu);
if ((CRB(1))) { goto L_801C4264; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(facet_8035B5F8);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C394Cu: goto L_801C394C; case 0x801C39ECu: goto L_801C39EC; case 0x801C4264u: goto L_801C4264; case 0x801C4288u: goto L_801C4288; case 0x801C4294u: goto L_801C4294; case 0x801C42A0u: goto L_801C42A0; case 0x801C42ACu: goto L_801C42AC; case 0x801C42B8u: goto L_801C42B8; case 0x801C42C4u: goto L_801C42C4; case 0x801C42D0u: goto L_801C42D0; case 0x801C42DCu: goto L_801C42DC; case 0x801C42E8u: goto L_801C42E8; default: return; }
L_801C394C:
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((CRB(2))) { goto L_801C39EC; }
c->cr[0] = CMPS((int32_t)c->r[28], 0);
if ((CRB(2))) { goto L_801C39EC; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C39A8; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x2u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3990u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + (uint32_t)172));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C39A8u; fn_80075360(c);
L_801C39A8:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)158));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
goto L_801C4264;
L_801C39EC:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 133);
if ((CRB(2))) { goto L_801C3D00; }
if ((!CRB(0))) { goto L_801C3A20; }
c->cr[0] = CMPS((int32_t)c->r[0], 130);
if ((!CRB(0))) { goto L_801C3A14; }
c->cr[0] = CMPS((int32_t)c->r[0], 128);
if ((!CRB(0))) { goto L_801C3A30; }
goto L_801C3DF0;
L_801C3A14:
c->cr[0] = CMPS((int32_t)c->r[0], 132);
if ((!CRB(0))) { goto L_801C3C10; }
goto L_801C3B20;
L_801C3A20:
c->cr[0] = CMPS((int32_t)c->r[0], 135);
if ((CRB(2))) { goto L_801C3DA0; }
if ((!CRB(0))) { goto L_801C3DF0; }
goto L_801C3D50;
L_801C3A30:
c->cr[0] = CMPS((int32_t)c->r[28], 0);
if ((!CRB(2))) { goto L_801C3A88; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x8u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)340));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3A6Cu; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)340));
c->r[4] = LD32((c->r[31] + (uint32_t)364));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3A84u; fn_80075360(c);
goto L_801C4264;
L_801C3A88:
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((CRB(2))) { goto L_801C4264; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C3ADC; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x2u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3AC4u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + (uint32_t)172));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3ADCu; fn_80075360(c);
L_801C3ADC:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)158));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
goto L_801C4264;
L_801C3B20:
c->cr[0] = CMPS((int32_t)c->r[28], 0);
if ((!CRB(2))) { goto L_801C3B78; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0xCu;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)468));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3B5Cu; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)468));
c->r[4] = LD32((c->r[31] + (uint32_t)492));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3B74u; fn_80075360(c);
goto L_801C4264;
L_801C3B78:
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((CRB(2))) { goto L_801C4264; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C3BCC; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x2u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3BB4u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + (uint32_t)172));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3BCCu; fn_80075360(c);
L_801C3BCC:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)158));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
goto L_801C4264;
L_801C3C10:
c->cr[0] = CMPS((int32_t)c->r[28], 0);
if ((!CRB(2))) { goto L_801C3C68; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0xDu;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)500));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3C4Cu; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)500));
c->r[4] = LD32((c->r[31] + (uint32_t)524));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3C64u; fn_80075360(c);
goto L_801C4264;
L_801C3C68:
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((CRB(2))) { goto L_801C4264; }
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C3CBC; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x2u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3CA4u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + (uint32_t)172));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3CBCu; fn_80075360(c);
L_801C3CBC:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)158));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
goto L_801C4264;
L_801C3D00:
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x9u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)372));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3D34u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)372));
c->r[4] = LD32((c->r[31] + (uint32_t)396));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3D4Cu; fn_80075360(c);
goto L_801C4264;
L_801C3D50:
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0xAu;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)404));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3D84u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)404));
c->r[4] = LD32((c->r[31] + (uint32_t)428));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3D9Cu; fn_80075360(c);
goto L_801C4264;
L_801C3DA0:
c->cr[0] = CMPS((int32_t)c->r[4], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0xBu;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)436));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3DD4u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)436));
c->r[4] = LD32((c->r[31] + (uint32_t)460));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3DECu; fn_80075360(c);
goto L_801C4264;
L_801C3DF0:
c->lr = 0x801C3DF4u; fn_801BF994(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C3E50; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x7u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)308));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3E34u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)308));
c->r[4] = LD32((c->r[31] + (uint32_t)332));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3E4Cu; fn_80075360(c);
goto L_801C4264;
L_801C3E50:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C3E58u; fn_801BF96C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C3EF4; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C3EB0; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x4u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)212));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3E98u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)212));
c->r[4] = LD32((c->r[31] + (uint32_t)236));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3EB0u; fn_80075360(c);
L_801C3EB0:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)222));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)232); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)228); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)221), c->r[0]); 
goto L_801C4264;
L_801C3EF4:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C3EFCu; fn_801BF448(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C3F98; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C3F54; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x5u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3F3Cu; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->r[4] = LD32((c->r[31] + (uint32_t)268));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3F54u; fn_80075360(c);
L_801C3F54:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)254));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)264); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)260); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)253), c->r[0]); 
goto L_801C4264;
L_801C3F98:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C3FA0u; fn_801BF3EC(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C403C; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C3FF8; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x6u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)276));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3FE0u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)276));
c->r[4] = LD32((c->r[31] + (uint32_t)300));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C3FF8u; fn_80075360(c);
L_801C3FF8:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)286));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)285), c->r[0]); 
goto L_801C4264;
L_801C403C:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C4044u; fn_801BF980(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C40E0; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C409C; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x3u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4084u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->r[4] = LD32((c->r[31] + (uint32_t)204));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C409Cu; fn_80075360(c);
L_801C409C:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)190));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)189), c->r[0]); 
goto L_801C4264;
L_801C40E0:
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_801C4200; }
c->r[30] = LD32((c->r[31] + (uint32_t)540));
c->lr = 0x801C40F4u; fn_801BDCAC(c);
{ uint32_t x = c->r[3], y = c->r[30], r = x + y; c->r[3] = r; }
c->r[0] = LD8((c->r[3] + (uint32_t)1976));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801C41AC; }
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->r[3] = LD32((c->r[3] + (uint32_t)1728));
c->lr = 0x801C4110u; fn_80112A04(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801C41AC; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4168; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x2u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4150u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)148));
c->r[4] = LD32((c->r[31] + (uint32_t)172));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4168u; fn_80075360(c);
L_801C4168:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LDS16((c->r[31] + (uint32_t)158));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
goto L_801C4264;
L_801C41AC:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C41E4u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C41FCu; fn_80075360(c);
goto L_801C4264;
L_801C4200:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->r[3] = LD32((c->r[3] + (uint32_t)1728));
c->lr = 0x801C420Cu; fn_80112A04(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_801C4264; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4264; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C424Cu; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4264u; fn_80075360(c);
L_801C4264:
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->cr[0] = CMPU(c->r[0], 0xDu);
if ((CRB(1))) { goto L_801C42F0; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(facet_8035B5C0);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x801C394Cu: goto L_801C394C; case 0x801C39ECu: goto L_801C39EC; case 0x801C4264u: goto L_801C4264; case 0x801C4288u: goto L_801C4288; case 0x801C4294u: goto L_801C4294; case 0x801C42A0u: goto L_801C42A0; case 0x801C42ACu: goto L_801C42AC; case 0x801C42B8u: goto L_801C42B8; case 0x801C42C4u: goto L_801C42C4; case 0x801C42D0u: goto L_801C42D0; case 0x801C42DCu: goto L_801C42DC; case 0x801C42E8u: goto L_801C42E8; default: return; }
L_801C4288:
c->r[3] = c->r[31];
c->lr = 0x801C4290u; fn_801C4304(c);
goto L_801C42F0;
L_801C4294:
c->r[3] = c->r[31];
c->lr = 0x801C429Cu; fn_801C43DC(c);
goto L_801C42F0;
L_801C42A0:
c->r[3] = c->r[31];
c->lr = 0x801C42A8u; fn_801C44F0(c);
goto L_801C42F0;
L_801C42AC:
c->r[3] = c->r[31];
c->lr = 0x801C42B4u; fn_801C4550(c);
goto L_801C42F0;
L_801C42B8:
c->r[3] = c->r[31];
c->lr = 0x801C42C0u; fn_801C4658(c);
goto L_801C42F0;
L_801C42C4:
c->r[3] = c->r[31];
c->lr = 0x801C42CCu; fn_801C4814(c);
goto L_801C42F0;
L_801C42D0:
c->r[3] = c->r[31];
c->lr = 0x801C42D8u; fn_801C491C(c);
goto L_801C42F0;
L_801C42DC:
c->r[3] = c->r[31];
c->lr = 0x801C42E4u; fn_801C454C(c);
goto L_801C42F0;
L_801C42E8:
c->r[3] = c->r[31];
c->lr = 0x801C42F0u; fn_801C4A50(c);
L_801C42F0:
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801C43DC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+3;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[30] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[31], y = c->r[30], r = x + y; c->r[30] = r; }
{ uint32_t ea = (c->r[30] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((CRB(0))) { goto L_801C4420; }
c->f[0].d=c->ps1[0]=0x1.2000000000000p+3;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801C44B4; }
L_801C4420:
c->r[3] = c->r[30];
c->lr = 0x801C4428u; fn_800571B4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C44A8; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C44A8; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4490u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C44A8u; fn_80075360(c);
L_801C44A8:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)532), c->r[0]); 
goto L_801C44DC;
L_801C44B4:
c->r[3] = LD32((c->r[31] + (uint32_t)532));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)532), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)532));
c->r[0]=60u;
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(0))) { goto L_801C44D8; }
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[1].d); } 
goto L_801C44DC;
L_801C44D8:
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
L_801C44DC:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C4550(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[31] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[31] = r; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_801C4594; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801C4620; }
L_801C4594:
c->r[3] = c->r[31];
c->lr = 0x801C459Cu; fn_800571B4(c);
c->r[0] = LD32((c->r[30] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C4644; }
c->r[0] = LD32((c->r[30] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4644; }
c->r[3] = LD32((c->r[30] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[30]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[30]+0x18u+4u*c->r[0])))return; ST32((c->r[30] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[30] + (uint32_t)84));
c->r[4] = LD32((c->r[30] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4604u; fn_80074FEC(c);
c->r[3] = LD32((c->r[30] + (uint32_t)84));
c->r[4] = LD32((c->r[30] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C461Cu; fn_80075360(c);
goto L_801C4644;
L_801C4620:
c->r[3] = LD32((c->r[30] + (uint32_t)528));
c->lr = 0x801C4628u; fn_801BF980(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C463C; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C4644;
L_801C463C:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
L_801C4644:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C4658(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)536));
c->r[3] = LD32((c->r[3] + (uint32_t)528));
c->r[4] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[30] = c->r[4] + (uint32_t)88;
{ uint32_t x = c->r[31], y = c->r[30], r = x + y; c->r[30] = r; }
c->lr = 0x801C4684u; fn_801BF9E8(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C476C; }
{ uint32_t ea = (c->r[30] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_801C46AC; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801C4744; }
L_801C46AC:
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->lr = 0x801C46C0u; fn_800571B4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C4800; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4800; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4728u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4740u; fn_80075360(c);
goto L_801C4800;
L_801C4744:
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C474Cu; fn_801BF96C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C4760; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C4800;
L_801C4760:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C4800;
L_801C476C:
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->lr = 0x801C4780u; fn_800571B4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C4800; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4800; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C47E8u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)84));
c->r[4] = LD32((c->r[31] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C4800u; fn_80075360(c);
L_801C4800:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C4814(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[0].d=c->ps1[0]=0x1.1800000000000p+5;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[31] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[31] = r; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_801C4858; }
c->f[0].d=c->ps1[0]=0x1.2000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801C48E4; }
L_801C4858:
c->r[3] = c->r[31];
c->lr = 0x801C4860u; fn_800571B4(c);
c->r[0] = LD32((c->r[30] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C4908; }
c->r[0] = LD32((c->r[30] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4908; }
c->r[3] = LD32((c->r[30] + (uint32_t)536));
c->r[0] = 0x0u;
if(c->r[30]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[30]+0x18u+4u*c->r[0])))return; ST32((c->r[30] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[30] + (uint32_t)84));
c->r[4] = LD32((c->r[30] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C48C8u; fn_80074FEC(c);
c->r[3] = LD32((c->r[30] + (uint32_t)84));
c->r[4] = LD32((c->r[30] + (uint32_t)108));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C48E0u; fn_80075360(c);
goto L_801C4908;
L_801C48E4:
c->r[3] = LD32((c->r[30] + (uint32_t)528));
c->lr = 0x801C48ECu; fn_801BF448(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_801C4900; }
c->f[0].d=c->ps1[0]=0x1.1800000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_801C4908;
L_801C4900:
c->f[0].d=c->ps1[0]=0x1.2000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
L_801C4908:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801C491C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[30] = c->r[3] + (uint32_t)88;
{ uint32_t x = c->r[31], y = c->r[30], r = x + y; c->r[30] = r; }
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_801C4978; }
c->r[3] = c->r[30];
c->lr = 0x801C4958u; fn_800571B4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[3] = c->r[3] + (uint32_t)80;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[12] = LD32(c->r[3]);
c->r[12] = LD32((c->r[12] + (uint32_t)12));
c->ctr = c->r[12];
p<J3DAnmObjMatTexPattern>(c->r[3])->anmFrameProc();
L_801C4978:
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_801C4A3C; }
c->r[3] = LD32((c->r[31] + (uint32_t)528));
c->lr = 0x801C4990u; fn_801BF49C(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_801C4A3C; }
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C49E8; }
c->r[3] = LD32((c->r[31] + (uint32_t)536));
c->r[0] = 0x4u;
if(c->r[31]==c->faceOwner && (c->r[0]>=14u || !LD32(c->r[31]+0x18u+4u*c->r[0])))return; ST32((c->r[31] + (uint32_t)536), c->r[0]); 
c->r[3] = ROTL(c->r[3], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)108;
c->r[3] = LD32((c->r[31] + (uint32_t)212));
c->r[4] = LD32((c->r[31] + c->r[0]));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C49D0u; fn_80074FEC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)212));
c->r[4] = LD32((c->r[31] + (uint32_t)236));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)88;
c->lr = 0x801C49E8u; fn_80075360(c);
L_801C49E8:
c->r[0] = LD32((c->r[31] + (uint32_t)540));
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_801C4A28; }
c->r[3] = LDS16((c->r[31] + (uint32_t)222));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)232); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)228); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)221), c->r[0]); 
L_801C4A28:
c->r[0] = LD32((c->r[31] + (uint32_t)536));
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
c->r[3] = ROTL(c->r[0], 5) & 0xFFFFFFE0u;
c->r[0] = c->r[3] + (uint32_t)104;
{ uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); } 
L_801C4A3C:
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801BF96C(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
{ uint64_t t = (uint64_t)(uint32_t)~c->r[0] + (uint32_t)118 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[0] = c->r[0] ? (uint32_t)__builtin_clz(c->r[0]) : 32;
c->r[3] = ROTL(c->r[0], 27) & 0x7FFFFFFu;
RET();
}
static void fn_801BF980(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
{ uint64_t t = (uint64_t)(uint32_t)~c->r[0] + (uint32_t)119 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[0] = c->r[0] ? (uint32_t)__builtin_clz(c->r[0]) : 32;
c->r[3] = ROTL(c->r[0], 27) & 0x7FFFFFFu;
RET();
}
static void fn_801BF994(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 125);
if ((!CRB(0))) { goto L_801BF9B4; }
c->cr[0] = CMPS((int32_t)c->r[0], 123);
if ((!CRB(0))) { goto L_801BF9AC; }
goto L_801BF9B4;
L_801BF9AC:
c->r[3] = 0x1u;
RET();
L_801BF9B4:
c->r[3] = 0x0u;
RET();
}
static void fn_801BF49C(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)168));
c->cr[0] = CMPS((int32_t)c->r[0], 48);
if ((!CRB(0))) { goto L_801BF4C8; }
c->cr[0] = CMPS((int32_t)c->r[0], 42);
if ((!CRB(0))) { goto L_801BF4BC; }
c->cr[0] = CMPS((int32_t)c->r[0], 40);
if ((!CRB(0))) { goto L_801BF4D4; }
goto L_801BF4DC;
L_801BF4BC:
c->cr[0] = CMPS((int32_t)c->r[0], 46);
if ((!CRB(0))) { goto L_801BF4D4; }
goto L_801BF4DC;
L_801BF4C8:
c->cr[0] = CMPS((int32_t)c->r[0], 107);
if ((CRB(2))) { goto L_801BF4D4; }
goto L_801BF4DC;
L_801BF4D4:
c->r[3] = 0x1u;
RET();
L_801BF4DC:
c->r[3] = 0x0u;
RET();
}

extern "C" void ddFaceTick79(DriverModel*d){
    u32 t=rd<u32>(p32(d)+0x270);if(!t||rd<u32>(t+0x210)!=p32(d)||rd<u32>(t+0x21c)>=19)return;
    // normalFace174: 801C39EC -> 3DF0 -> 40E0 -> 41AC -> 4288.
    // Only live mode zero. Keep all talk/damage changes in the PAL dispatch.
    if(!frameCtx && rd<u32>(t+0x218)==0) {
        const u32 state=rd<u32>(p32(d)+168);
        if((state<37 || state-48u<58u || state-111u<7u) && rd<u32>(p32(d)+220)!=107) {
            const auto mgr=DriverManager::ptr();
            if(mgr) {
                bool speaking=false;
                if(rd<u8>(p32(mgr)+1976+rd<u32>(t+0x21c))){
                    const auto audio=p<GameAudio::CharacterSoundMgr>(rd<u32>(p32(d)+1728));
                    speaking=audio&&audio->handles_&&audio->getNumHandles()>0&&bool(audio->getHandle(0));
                }
                if(!speaking){
                    if(!rd<u32>(t+0x18))return;
                    // In mode zero the detach and reattach have no observers
                    // and their sole result is the selected pattern pointer.
                    wr<u32>(t+0x14,rd<u32>(t+108));
                    auto* bank=p<J3DAnmObjMatTexPattern>(t+0x50);
                    if(bank->mAnmBase)
                        ddFaceNormalWink(&bank->mFrameCtrl,p<unsigned>(t+0x214),
                            static_cast<J3DAnmTexPattern*>(bank->mAnmBase),stGetRnd(5));
                    return;
                }
            }
        }
    }
    alignas(16) u8 stack[192];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=t;
    c.faceOwner=t;fn_801C38C0(&c);
}

#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
}
namespace{
template<void(*fn)(ddDriverPose::CPU*)>void ddSameControl(DriverModel*d,float x,float y){
 using namespace ddDriverPose;auto h=rig(d).pose;if(!h||!h->active)return;
 auto*prior=frameCtx;auto*owner=frameOwner;bool old=frameFault;
 frameCtx=h;frameOwner=d;frameFault=false;
 alignas(16)u8 st[512];CPU c{};c.r[1]=p32(st+sizeof st-32);c.r[3]=p32(h->raw);c.f[1].d=x;c.f[2].d=y;fn(&c);
 if(frameFault)h->active=h->valid=false;
 frameCtx=prior;frameOwner=owner;frameFault=old;
}}
void DriverModel::setDriveAnm(float x){ddDriverPose::call<ddDriverPose::fn_801B5B9C>(this,0,x);rig(this).retailDriveWritten=true;ddSameControl<ddDriverPose::fn_801B5B9C>(this,x,0);}
__attribute__((always_inline)) void DriverModel::setTandemAnm(float x,float y){
    // pairTandem137. The public model and the active mirror consult the
    // same catalog, but may have DIFFERENT old cursors after an interrupt.
    // Only ordinary tandem states use steeringPair133 and always write +B0.
    using namespace ddDriverPose;
    auto &r137=rig(this);auto h137=r137.pose;auto cat137=r137.catalog;
    const auto d137=p32(this);
    if(r137.kart&&unsigned(r137.kart->mKartNum)-1u<7&&!frameCtx&&
       h137&&h137->active&&cat137&&p32(h137->raw)>=0x100000u&&p32(h137->raw)<0x7ffffd00u){
        const u32 st=LD32(d137+168),a=p32(h137->raw);
        // PAL 801B6384..66B4 also issues transition commands. Never shortcut
        // a lean edge, a bank mismatch or a special kart status.
        const unsigned kart=p32(r137.kart);
        u32 x137;__builtin_memcpy(&x137,&x,4);x137&=0x7fffffffu;
        // pairRear184. PAL 801B5CEC/5EBC uses the same two clips for
        // 77..80. At 6610, 77/78 can enqueue 79/80 on nonzero input.
        // 79/80 have no lean edge. 3/4 with zero lean require BOTH
        // live cooldowns, otherwise the two banks can diverge here.
        const bool steady184=st-77u<4u;
        const bool finite184=x137-0x800000u<0x7f000000u;
        const bool delay184=(st-3u<2u && finite184);
        if((st-1u<4u||steady184)&&LD32(a+168)==st&&
           (steady184?(!x137||(st>=79&&finite184)):
              (st<=2?!x137:(finite184||(!x137&&LD8(a+188)&&LD8(d137+188)))))&&
           LD32(d137+148)==kart&&LD32(a+148)==kart&&GetKartCtrl()&&
           !(GetKartCtrl()->GetCarStatus(r137.kart->mKartNum)&0x1800000000000ULL)&&
           (!delay184||DriverManager::ptr())){
            const u32 id0=st&1?52:58,id1=st&1?55:0;
            const auto valid=[&](unsigned id) __attribute__((always_inline)){
                const u32 ad=p32(cat137->clip[id]);
                return cat137->checked[id]&&(!ad||(ad>=0x100000u&&ad<=0x7ffffff8u));
            };
            u32 y137;__builtin_memcpy(&y137,&y,4);y137&=0x7fffffffu;
            if((!y137||y137-0x800000u<0x7f000000u)&&valid(id0)&&valid(id1)){
                const float v=float(double(y));
                STF32(d137+176,v);STF32(a+176,v);
                for(unsigned j137=0;j137<2;++j137){unsigned id=j137?id1:id0;
                    auto clip=cat137->clip[id];if(!clip)continue;
                    const double frames=float(LDS16(p32(clip)+6));
                    const double half=float(.5*frames);
                    const double target=float(double(x)*half+half);
                    const double step=float(frames/10.);
                    const auto advance=[&](double cur,bool mirror184) __attribute__((always_inline)){
                        const bool down=cur>target;
                        const double diff=float(down?cur-target:target-cur);
                        float result=diff>step?float(down?cur-step:cur+step):float(target);
#if defined(__arm__) && defined(__VFP_FP__)
                        // Match the final VFP compare of the two original
                        // steering handlers as well as the paired 137 path.
                        {
                            const float d184=diff,t184=step;
                            asm volatile("" : "+t"(result));
                            if(st>=79 ? down==(st==79) : (mirror184||down))asm volatile("vcmpe.f32 %0,%1"::"t"(t184),"t"(d184):"cc");
                            else asm volatile("vcmpe.f32 %0,%1"::"t"(d184),"t"(t184):"cc");
                        }
#endif
                        return result;
                    };
                    unsigned i=288+4*id;
                    const u32 u=LD32(d137+i),w=LD32(a+i);
                    STF32(d137+i,advance(LDF32(d137+i),false));
                    if(u==w)ST32(a+i,LD32(d137+i));
                    else STF32(a+i,advance(LDF32(a+i),true));
                }
                ST32(d137+616,id1);ST32(a+616,id1);
                if(delay184){
                    const u8 delay=LD8(p32(DriverManager::ptr())+36);
                    ST8(d137+188,delay);ST8(a+188,delay);
                }
#if defined(__arm__) && defined(__VFP_FP__)
                if(st<79&&st>2&&!x137)asm volatile("vcmp.f32 %0,#0"::"t"(x):"cc");
#endif
                r137.retailTandemWritten=true;
                return;
            }
        }
    }
    ddDriverPose::call<ddDriverPose::fn_801B5C8C>(this,0,x,y);rig(this).retailTandemWritten=true;ddSameControl<ddDriverPose::fn_801B5C8C>(this,x,y);}
static KartBody*ddDriverBody(int k){auto c=GetKartCtrl();return c&&unsigned(k)<8?c->getKartBody(k):nullptr;}
static void freezePair(int k,unsigned value){if(auto b=ddDriverBody(k))for(auto d:b->mDriverModels)if(d)__builtin_memcpy(d->_8c+0x5c,&value,4);}
void KartAnime::DoStopAnime(int k){freezePair(k,1);}
void KartAnime::DoReStopAnime(int k){freezePair(k,0);}
static void rearStart(int k,int cmd){
    auto b=ddDriverBody(k);auto d=b?b->mDriverModels[0]:nullptr;if(!d)return;
    auto &r=rig(d);auto before=ddDriverPose::rd<int>(ddDriverPose::p32(d)+0xa8);
    ddDriverPose::call<ddDriverPose::fn_801B6EDC>(d,cmd);
    bool adopted=before!=cmd&&ddDriverPose::rd<int>(ddDriverPose::p32(d)+0xa8)==cmd;
    if(adopted){
        r.priorState=before;r.startClip=cmd==0x5d?19:18;r.startFrame=0;
    }
    // The original gameplay chapter invokes DoStartRunStart/End even when
    // KartAnime::DoAnime is not called at all that tick.
    if(r.pose&&r.pose->active){r.pose->owed=true;if(adopted)r.pose->cmd=true;}
}
void KartAnime::DoStartRunStartAnime(int k){rearStart(k,0x5d);}
void KartAnime::DoStartRunEndAnime(int k){rearStart(k,0x95);}
// pairedPilot179. Public and mirror controls in the steering states share
// the exact same two resolved clip pointers. No paired update when the
// states disagree, the catalog needs loading, or the mirror can fault.
// Absent or inactive mirror means only the public update is required.
static inline __attribute__((always_inline)) bool plain179(unsigned s){
    return !s || s-9u<4u || s==120;
}
static inline __attribute__((always_inline)) bool validControl179(float f){
    unsigned u;__builtin_memcpy(&u,&f,4);u&=0x7fffffffu;
    return !u || u-0x800000u<0x7f000000u;
}
static inline __attribute__((always_inline)) bool pilot179(DriverModel*d,float x){
    using namespace ddDriverPose;
    auto &r=rig(d);auto h=r.pose;auto cat=r.catalog;
    if(frameCtx||!cat||!cat->checked[1]||!cat->checked[2]||!validControl179(x))return false;
    const u32 a=p32(d),b=h&&h->active?p32(h->raw):0;
    if(b&&(b<0x100000u||b>0x7ffffd00u))return false;
    const u32 st=LD32(a+168);
    if(!plain179(st)||(b&&LD32(b+168)!=st))return false;
    for(unsigned id=1;id<=2;++id){
        const u32 addr=p32(cat->clip[id]);
        if(addr&&(addr<0x100000u||addr>0x7ffffff8u))return false;
    }
    for(unsigned id=1;id<=2;++id){
        auto clip=cat->clip[id];if(!clip)continue;
        union {uint64_t u;double v;} bias;
        bias.u=0x4330000000000000ull|(u32(LDS16(p32(clip)+6))^0x80000000u);
        const double frames=float(bias.v-0x1.000008p+52);
        const double half=float(0.5*frames);
        const float target=float(ddDriverPose::fma(double(x),half,half));
        STF32(a+288+4*id,target);if(b)STF32(b+288+4*id,target);
    }
    ST32(a+616,2u);if(b)ST32(b+616,2u);
    r.retailDriveWritten=true;
    return true;
}
static inline __attribute__((always_inline)) bool tilt179(DriverModel*d,float x,float y){
    using namespace ddDriverPose;auto&r137=rig(d);auto h137=r137.pose;const u32 d137=p32(d);
    // These pilot states take the empty table entry 801B6384. Both
    // command gates and lean edges reject them, leaving only the +B0 write.
    if(!frameCtx && validControl179(x) && validControl179(y)){
        const u32 a=h137&&h137->active?p32(h137->raw):0,st=LD32(d137+168);
        if(plain179(st) && (!a||(a>=0x100000u && a<=0x7ffffd00u && LD32(a+168)==st))){
            const float v=float(double(y));
            STF32(d137+176,v);if(a)STF32(a+176,v);
            r137.retailTandemWritten=true;
            return true;
        }
    }
    return false;
}
void KartAnime::DoDriveAnime(int k){
    if(auto b=ddDriverBody(k)){
        auto d=static_cast<DriverModel*>(b->mExModels[GetKartCtrl()->WhichDriver(k)==1?1:0]);if(d&&!pilot179(d,b->_388))d->setDriveAnm(b->_388);
        for(auto x:b->mExModels)if(x&&!tilt179(static_cast<DriverModel*>(x),b->_398,b->_39c))static_cast<DriverModel*>(x)->setTandemAnm(b->_398,b->_39c);
    }
}

static void ddInitSeatPosture(DriverModel*d){ddDriverPose::call<ddDriverPose::fn_801C4F58>(d,0);}

// A144. Native steady solo posture for CPU drivers. The register file
// has no consumers after a stable pose commit. Keep transitions on PAL.
static __attribute__((noinline)) bool seat144(unsigned a){
    using namespace ddDriverPose;
    if(!a || (a&3) || a<0x100000u || a>0x7ffff900u)return false;
    auto fetch225=[&](unsigned k) __attribute__((always_inline)){
        u32 v;__builtin_memcpy(&v,__builtin_assume_aligned(p<void>(a+k),4),4);return v;
    };
    const unsigned st=fetch225(168), mode=fetch225(1704);
    // B225: steady seat, no mode changes in 801C58EC..801C59F4.
    // 117 -> 111 still invokes the separate posture in 801BF3CC.
    const bool steady225=st<=4u||st-7u<=24u||st-33u<=3u||
       st-48u<=18u||st-68u<=24u||st-94u<=1u||st-104u<=1u||
       st-108u<=1u||st-112u<=4u||(st==111u && fetch225(1276)!=117u);
    if(!steady225||mode>1||fetch225(156)==1||
       fetch225(220)||fetch225(232)||fetch225(1288)!=st||fetch225(1284))return false;
    unsigned i=fetch225(144);
    if(i>=20)return false;
    const u32 kart=fetch225(148),models=fetch225(12);
    if(!kart||!models)return false;
    u32 info=rd<u32>(kart+4),m=rd<u32>(models);
    if(!info||m<0x100000u||m>0x7fffffacu||(m&3))return false;
    u32 desc=rd<u32>(info);
    if(!desc)return false;
    u32 type=rd<u32>(desc),w=rd<u32>(desc+4);
    if(type>20||w>2)return false;
    // PAL 58EC to 59F4. Mode zero is the pilot, one is the passenger.
    // Crossing the role boundary goes through the original state machine.
    if(mode!=(st!=0))return false;
    unsigned offset=(type==5||type==9||type==13||type==15)?72:type==6?96:24*w;
    const u32 data=p32(DriverData::msDriverData[0].data)+i*384+offset+mode*8;
    Vec v={0,rd<float>(data),rd<float>(data+4)};
    switch(type){
    case 3:case 11:v.y+=25.f;break;
    case 5:case 9:case 13:case 15:v.y+=50.f;break;
    case 16:case 17:v.y+=25.f;v.z-=10.f;break;
    case 20:v.z-=25.f;break;
    }
    if(mode){
        float f=float(double(rd<float>(a+1712))-0x1.1111120000000p-5);
        wr(a+1712,f<0.f?0.f:f);
    }else wr(a+1708,0u);
    Vec out;
    auto base=p<float[4]>(m+36);
    PSMTXMultVec(base,&v,&out);
    base[0][3]=out.x;base[1][3]=out.y;base[2][3]=out.z;
    return true;
}

static void ddApplySeatPosture(DriverModel*d){if(rig(d).kart&&rig(d).kart->mKartNum&&seat144(ddDriverPose::p32(d)))return;ddDriverPose::call<ddDriverPose::fn_801C5834>(d,0);}

static bool goalState61(int s){return s==128||s==130||(s>=132&&s<=135);}
// PAL 801B: 0x68/69 can hand off to four directional drift states
// instead of 0x6f/70. The same controller must finish their authored motion.
static inline bool ddDriftExit125(int s){return s>=0x71&&s<=0x74;}
static __attribute__((noinline)) bool ddHitAllowed(int s){
    if(unsigned(s)<=4)return true;
    if(ddDriftExit125(s))return true;
    if(goalState61(s))return true;
    // PAL 802BA86C..802BA8E4. Keep the passenger pose through both fire loops.
    if((s>=140&&s<=145)||s==108||s==109||s==123||s==124)return true;
    if(s==0x83||s==0x92||s==0x93)return true;
    return s==0x5e||s==0x5f||(s>=0x45&&s<=0x4a)||(s>=0x62&&s<=0x67)||s==0x79||s==0x94||(s>=13&&s<=20)||s==0x29||s==0x7d||(s>=0x31&&s<=0x3c)||(s>=0x45&&s<=0x4c)||(s>=0x88&&s<=0x8b)||s==0x68||s==0x69||s==0x5b||s==0x5c||s==0x5e||s==0x5f||s==0x5d||s==0x95||(s>=0x20&&s<=0x22)||(s>=0&&s<=4)||(s>=0x4d&&s<=0x50)||s==0x6a||s==0x6b||s==0x6e||s==0x6f||s==0x70||s==0x75||s==0x76||s==0x78;
}
extern "C" unsigned char *ddHipInspect(unsigned,unsigned);
// These are original driver states, not BCK clip indices. All can be
// interrupted between a steering/heading sample and a normal hit. Losing
// the bank with +a8=117 prevents IsDamage from ever releasing CheckCheange.
static inline bool ddRearTrack125(int s){
    if(ddDriftExit125(s))return true;
    return (s>=0x31&&s<=0x3c)||(s>=0x88&&s<=0x8b)||
           s==0x68||s==0x69||s==0x6a||s==0x6b||s==0x6e||s==0x75||
           s==0x7d||s==0x6f||s==0x70||s==0x5b||s==0x5c||
           s==0x6c||s==0x6d||s==0x94||s==0x4b||s==0x4c;
}
static void ddHBegin(DriverModel *d,bool rescue125=false){
    using namespace ddDriverPose;
    auto &r=rig(d);int initial=rd<int>(p32(d)+0xa8);
    if((!rescue125&&!ddRearTrack125(initial)&&initial!=0x20&&(initial<0||(initial>4&&(initial<0x4d||initial>0x50))))||r.swap||ddDriverFrozen(d)||!d->getModelData()||!r.catalog)return;
    if(!r.pose)r.pose=new DDHitFrame{};
    auto h=r.pose;if(!h||h->active)return;
    h->cmd=h->owed=h->gotControls=h->exchange=false;
    if(r.index==19){h->mouth=d->getModelData()->getJointName()->getIndex("mouth_1");if(h->mouth<0)return;}
    if(!h->blend)h->blend=J3DUNewMtxCalcAnm(d->getModelData()->getMtxCalcType(),r.clips[0],nullptr,nullptr,nullptr,MTXCalc_Blend);
    if(!h->blend)return;
    // PAL 801B5340 -> 801CBF10 resets +520/+524, retaining +518.
    // A newly allocated DDHitFrame{} already has the zero constructor sample.
    u32 waitSample54=0;
    if(r.startWait&&initial==0x20)__builtin_memcpy(&waitSample54,h->raw+0x518,4);
    __builtin_memset(h->raw,0,sizeof h->raw);__builtin_memset(h->resident,0,sizeof h->resident);__builtin_memset(h->slots,0,sizeof h->slots);
    // Actor/loader identity, existing per-motion frame values, previous pose
    // and body control inputs only. No authored track or weight is hard-coded.
    __builtin_memcpy(h->raw,reinterpret_cast<const u8*>(d),0x274);
    __builtin_memcpy(h->raw+0x4f4,reinterpret_cast<const u8*>(d)+0x4f4,0x24);
    __builtin_memcpy(h->raw+0x6a8,reinterpret_cast<const u8*>(d)+0x6a8,12);
    u32 sd=p32(h->raw);wr(sd+0xf0,p32(h->resident));wr(sd+0xcc,1u);
    h->additive={};h->additive.slot.vt=frameAddVT;h->additive.mask=7;wr(sd+0x4d4,p32(&h->additive));
    wr(sd+0x4e0,p32(h->ik));wr(sd+0x510,~0u);wr(sd+0x514,0u);
    wr(sd+0x4f4,initial);wr(sd+0x508,initial);wr(sd+0x4f8,rd<u32>(sd+0x4fc));wr(sd+0x50c,rd<u32>(sd+0x4fc));
    for(unsigned st=0;st<152;st++){
        h->slots[st].vt=frameCalcVT;h->slots[st].weight[0]=1;wr(sd+0x274+4*st,p32(h->slots+st));
    }
    // Bank layout from PAL DriverModel ctor 801b4b64..801b4d58.
    for(unsigned k=0;k<3;k++){
        u32 b=sd+0x518+0x70*k;wr(b+4,p32(frameLoopVT));
        for(unsigned j=0;j<2;j++){u32 a=b+0x20+0x28*j;wr(a+4,p32(frameShotVT));wr(a+0x20,16u);wr(a+0x24,1u);}
    }
    if(r.startWait&&initial==0x20){
        __builtin_memcpy(h->raw+0x518,&waitSample54,4);
        alignas(16) u8 st[256];CPU c={};c.r[1]=p32(st+sizeof st-32);c.r[3]=sd;
        frameCtx=h;frameOwner=d;frameFault=false;fn_801BE3B8(&c);frameCtx=nullptr;frameOwner=nullptr;
        if(frameFault)return;
    }
    h->age=0;h->valid=false;h->active=true;
}
// PAL 801BBF90..801BC090. The displayed state, not a just-queued
// transition, owns the timer. 801B7124..7168 performs the actual handoff.
static inline s16 ddHappyClock(int state,s16 ticks,int index){
    using namespace ddDriverPose;
    if(state!=131&&state!=129)return 0;
    if(ticks<=0)return 1;
    const u32 mgr=p32(DriverManager::ptr());
    const bool front=state==131;
    const s16 end=rd<u16>(mgr+0x838)
        ?rd<s16>(mgr+(front?0x83a:0x83c))
        :s16(FCTIWZ(DriverData::msDriverData[index].data[front?84:85]));
    return ticks<end?s16(ticks+1):ticks;
}
// poseFields182. These accesses point into the two resident pose banks.
// Prove the enclosing address ranges once per tick. Keep rd/wr for any
// unusual layout, foreign object, or source obtained by pointer chasing.
template<class T> static inline __attribute__((always_inline))
T poseRead182(bool ok,u32 a) {
    if(__builtin_expect(!ok,0))return ddDriverPose::rd<T>(a);
    T v;__builtin_memcpy(&v,ddDriverPose::p<const void>(a),sizeof v);return v;
}
template<class T> static inline __attribute__((always_inline))
void poseWrite182(bool ok,u32 a,T v) {
    if(__builtin_expect(!ok,0)){ddDriverPose::wr<T>(a,v);return;}
    __builtin_memcpy(ddDriverPose::p<void>(a),&v,sizeof v);
}
static void ddHStep(DriverModel*d,KartBody*b,bool newCommand,bool activeDriver){
    using namespace ddDriverPose;
    auto &r=rig(d);auto h=r.pose;if(!h||!h->active||ddDriverFrozen(d))return;
    const u32 sd=p32(h->raw),dd=p32(d);
    const bool resident182=!((sd|dd)&3u) && sd-0x100000u<=0x7ff00000u-0xa00u &&
                           dd-0x100000u<=0x7ff00000u-0x518u;
    static_assert(__builtin_offsetof(DDHitFrame,extra)+sizeof(h->extra)<=0xa00u);
    const int before182=poseRead182<int>(resident182,sd+0xa8);
    if(!ddHitAllowed(before182)||r.swap){h->valid=h->active=false;return;}
    // The actual foot callback consumes fresh bit2 on the last real J3D
    // pass. The next original animator may set both 2/4 again at its
    // authored input frame; do not reconstruct the flag from the state ID.
    if(auto rr=ddHipInspect(r.kart->mKartNum,r.seat))h->ik[0x70]=(h->ik[0x70]&~6u)|(rr[0x70]&6u);
    frameOwner=d;frameCtx=h;frameFault=false;
    alignas(16) u8 stack[2048];CPU c={};c.r[1]=p32(stack+sizeof(stack)-64);
    // During the opening the renderer updates even before KartAnime first
    // processes a control sample. Never invent the omitted model-input call.
    poseWrite182(resident182,sd+0xb4,poseRead182<u32>(resident182,dd+0xb4));poseWrite182(resident182,sd+0xb8,poseRead182<u8>(resident182,dd+0xb8));
    if(newCommand){
        // These are the original command handler outputs, not display guesses.
        static const unsigned command[]={0xa8u,0xc8u,0xdcu,0xe0u,0x4fcu,0x500u,0x508u,0x50cu};for(unsigned k:command)poseWrite182(resident182,sd+k,poseRead182<u32>(resident182,dd+k));
        poseWrite182(resident182,sd+0xac,poseRead182<u8>(resident182,dd+0xac));poseWrite182(resident182,sd+0xbb,poseRead182<u8>(resident182,dd+0xbb));
    }
    const int after182=poseRead182<int>(resident182,sd+0xa8);
    if(after182!=before182&&!ddHitAllowed(after182)){frameOwner=nullptr;frameCtx=nullptr;h->valid=h->active=false;return;}
    // PAL 801BBF28. The goal timer is independent of the one-shot cursor.
    s16 goalClock61=poseRead182<s16>(resident182,dd+0xc2);
    if(!poseRead182<u32>(resident182,sd+0xe8)){
        if(!goalState61(after182)){
            if(goalClock61!=1)goalClock61=0;
        }else if(goalClock61<0)goalClock61=0;
        else if(goalClock61>0){
            auto mgr61=DriverManager::ptr();
            if(mgr61&&goalClock61<60*rd<u8>(p32(mgr61)+0x5c))++goalClock61;
        }
    }
    poseWrite182(resident182,sd+0xc2,goalClock61);
    c.r[0]=8;c.r[27]=sd;c.r[28]=0;c.f[0].d=-1;frag_801BBD80(&c);c.r[3]=sd;fn_801C4C6C(&c);
    // The shadow keeps its own exact driver-control history, including
    // the neutral handoff latch (not a held frame count or animation FPS).
    if(!poseRead182<u32>(resident182,sd+0xe8))poseWrite182(resident182,sd+0xc4,ddHappyClock(poseRead182<int>(resident182,sd+0xa8),poseRead182<s16>(resident182,sd+0xc4),poseRead182<int>(resident182,sd+0x90)));
    if(auto cool=poseRead182<u8>(resident182,sd+0xbc))poseWrite182(resident182,sd+0xbc,u8(cool-1));
    c.r[3]=sd;fn_801B91C8(&c);
    if(c.r[3]!=1)frameFault=true;
    if(!frameFault){
        frag_801BC0F0(&c);if(!poseRead182<u32>(resident182,sd+0xe8)){
            // Original 801BC144..BC314: authored global juggle/talk clip
            // cursors side by side, before ordinary body frame processing.
            for(unsigned layer=0;layer<2;layer++){
                u32 ex=p32(h->extra+32*layer),id=80+layer;
                if(!r.catalog->checked[id]){r.catalog->checked[id]=1;r.catalog->clip[id]=motion(r.index,id,r.kart&&r.kart->mKartNum==0);}
                if(auto*asset=r.catalog->clip[id]){int len=asset->getFrameMax();int val=(int)(float)((double)poseRead182<float>(resident182,ex)*len+.5);poseWrite182(resident182,sd+0x120+4*id,(float)(val==len?0:val));}
                c.r[3]=ex;fn_801CBF20(&c);
            }
            frag_801BC314(&c);
        }
        unsigned shown=poseRead182<u32>(resident182,sd+0xa8);
        if(shown>=152||frameFault)frameFault=true;
        else{
            auto &m=h->slots[shown];c.r[3]=sd;fn_801BA2C0(&c);
            float sum=0;
            for(unsigned j=0;j<4;j++){
                h->track[j]=m.anm[j];h->weight[j]=m.weight[j];
                h->sample[j]=m.anm[j]?m.anm[j]->getFrame():0;sum+=m.weight[j];
                if(!isfinite(m.weight[j])||!isfinite(h->sample[j])||m.weight[j]<0||(m.weight[j]>.000001f&&!m.anm[j]&&
                   !(j==1 && !tab8033DDC0[2*shown+1] && m.anm[0] && (m.weight[0]>.005f || (m.anm[2]&&m.weight[2]>.005f) || (m.anm[3]&&m.weight[3]>.005f)))))frameFault=true;
            }
            if(!(sum>.99f&&sum<1.01f))frameFault=true;
            h->rootSlot=-1;
            if(shown>=13&&shown<=20){
                int root=poseRead182<int>(resident182,sd+0x500);
                if(root<0||root>=152)frameFault=true;else{
                 h->rootSlot=root;
                 if(shown<17){
                     auto mgr=DriverManager::ptr();u32 tune=p32(mgr);
                     if(!mgr||!rd<u8>(tune+0x34)){frameFault=true;}
                     else{
                        float w=float(poseRead182<u8>(resident182,sd+0xba))/float(rd<u8>(tune+0x34));
                        auto*g=DriverData::mspDriverData;
                        if(g&&rd<u16>(p32(g)+0x1a))w=0;
                        h->slots[root].weight[0]=1.0f-w;h->slots[root].weight[1]=w;
                     }
                 }
                 for(unsigned i=0;i<4;i++){auto* a=h->slots[root].anm[i];h->rootPhases[i]=a?a->getFrame():0;}
                 for(unsigned i=0;i<2;i++){auto* a=h->additive.slot.anm[i];h->addPhases[i]=a?a->getFrame():0;}
                }
            }
            h->published=shown;
        }
    }
    // Original ordering at 801BCCC4: apply the rigid seat to the *shown*
    // posture before committing the next animation state. Roll back the only
    // externally changed datum (12 floats) if later staging fails.
    float baseBackup[12];u32 matrix=0;
    if(!frameFault&&!PauseManager::tstPause()&&DriverData::mspDriverData){
        u32 level=poseRead182<u32>(resident182,dd+12),model=level?rd<u32>(level):0;
        if(!model)frameFault=true;
        else{matrix=model+0x24;__builtin_memcpy(baseBackup,p<void>(matrix),48);c.r[3]=sd;if(!r.kart->mKartNum || !seat144(sd))fn_801C5834(&c);}
    }
    if(!frameFault){
        // PAL 801BCD0C..BCD18: publish motion from the still-displayed
        // pre-commit state, after seat and actual model draw, before command staging.
        const unsigned displayed=poseRead182<u32>(resident182,sd+0xa8);
        if(displayed<152)poseWrite182(resident182,sd+0x268,tab8033DDC0[displayed*2]);
        else frameFault=true;
        frag_801BCD3C(&c);
        if(poseRead182<u32>(resident182,sd+0xa8)!=poseRead182<u32>(resident182,sd+0x508)||poseRead182<u32>(resident182,sd+0x504)){c.r[3]=sd;fn_801B8C78(&c);c.r[3]=poseRead182<u32>(resident182,sd+0xf0);fn_801C066C(&c);poseWrite182(resident182,sd+0xcc,1u);}
        frag_801BCEC0(&c);
        if(frameFault){if(matrix)__builtin_memcpy(p<void>(matrix),baseBackup,48);h->valid=h->active=false;frameCtx=nullptr;frameOwner=nullptr;return;}
        // B55: publish the same fixed pose fields. Check both ranges once
        // for the aligned native path. Leave unusual addresses to rd/wr.
#if defined(__arm__) && defined(__VFP_FP__)
        if(!((sd|dd)&3u) && sd>=0x100000u && sd<=0x80000000u-0x518u &&
            dd>=0x100000u && dd<=0x80000000u-0x518u){
            auto *dst=reinterpret_cast<u8*>(d);
            const auto *src=h->raw;
            auto copyField=[&](unsigned off,unsigned bytes) __attribute__((always_inline)){
                __builtin_memcpy(dst+off,src+off,bytes);
            };
            copyField(0xa8,4);copyField(0xc8,4);copyField(0xd4,4);
            copyField(0xdc,4);copyField(0x268,4);
            copyField(0xc4,2);copyField(0xbc,1);copyField(0xba,2);copyField(0xac,1);
            // +4f4..+517 are nine words. +120..+267 are 82 motion cursors.
            // Move the bits unchanged, including inactive tracks and NaNs.
            auto *sp55=src+0x120;
            auto *dp55=dst+0x120;
            unsigned chunks55=5;
            asm volatile(
                "vldmia %[from],{s0-s8}\n"
                "vstmia %[to],{s0-s8}\n"
                "1:\n"
                "vldmia %[src]!,{s0-s15}\n"
                "vstmia %[dst]!,{s0-s15}\n"
                "subs %[n],%[n],#1\n"
                "bne 1b\n"
                "vldmia %[src],{s0-s1}\n"
                "vstmia %[dst],{s0-s1}\n"
                : [src] "+&r"(sp55),[dst] "+&r"(dp55),[n] "+&r"(chunks55)
                : [from] "r"(src+0x4f4),[to] "r"(dst+0x4f4)
                : "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","cc","memory");
        }else
#endif
        {
            static const unsigned result[]={0xa8u,0xc8u,0xd4u,0xdcu,0x268u,0x4f4u,0x4f8u,0x4fcu,0x500u,0x504u,0x508u,0x50cu,0x510u,0x514u};for(unsigned k:result)wr(dd+k,rd<u32>(sd+k));
            wr(dd+0xc4,rd<s16>(sd+0xc4));
            wr(dd+0xbc,rd<u8>(sd+0xbc));
            wr(dd+0xba,rd<u8>(sd+0xba));wr(dd+0xbb,rd<u8>(sd+0xbb));wr(dd+0xac,rd<u8>(sd+0xac));
            __builtin_memcpy(reinterpret_cast<u8*>(d)+0x120,h->raw+0x120,82*4);
        }
        if(matrix){__builtin_memcpy(p<void>(dd+0x6a8),p<void>(sd+0x6a8),12);h->seated=true;}
        poseWrite182(resident182,dd+0xc2,poseRead182<s16>(resident182,sd+0xc2));
        h->valid=true;++h->age;
    }else{if(matrix)__builtin_memcpy(p<void>(matrix),baseBackup,48);h->valid=h->active=false;}
    frameCtx=nullptr;frameOwner=nullptr;
}

// Resolve one motion sample per logic tick. A second camera, a skipped
// draw or a different LOD must not change a throw or a seat exchange.
static void sampleDriverPose(Rig &r,KartBody *body){
    if(r.currentClip>=0&&ddDriverFrozen(r.self))return;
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
    const int cmdState=ddDriverPose::rd<int>(ddDriverPose::p32(r.self)+0xa8);
    if(cmdState==0x76)clip=16; // original 8033DDC0 -> BCA 64
    else if(cmdState==0x6a||cmdState==0x75)clip=13; // BCA 44
    else if(cmdState==0x6b)clip=14; // BCA 45
    else if(r.swap)clip=role?5:6;
    else if(r.startClip&&(role||(r.startClip>=27&&r.startClip<=31)))clip=r.startClip;
    else if(!role&&damage)clip=16;
    else if(role){
        if((flags&0x100)&&body->getDamage()->burnActive())clip=17;
        else if(damage&&!(flags&0x100))clip=holding?14:13;
        // 0x8000 alone also covers ground panels and mushrooms.
        // Rocket start sets 0x18000. Cannon uses explicit 69/72 requests.
        else if((body->mCarStatus&0x18000ULL)==0x18000ULL&&r.clips[holding?41:40])clip=holding?41:40;
        else if(r.jumping&&RCMGetManager()->isAbleStart())clip=holding?12:11;
        // Original state 0x4d still resolves b_wait_a/b (GM4P01
        // 8033ddc0) even after the global signal opens. The tandem
        // controller moves to state 0x4f on its own tick.
        else if(ddDriverPose::rd<int>(ddDriverPose::p32(r.self)+0xa8)==0x4d||
                !RCMGetManager()->isAbleStart())clip=holding?15:7;
        else clip=holding?8:2;
    }
    if(!r.clips[clip]){r.swap=0;clip=role?2:1;}
    if(clip!=r.currentClip){r.currentClip=clip;r.phase=0;}
    if(r.swap)r.phase=r.swap-1;
    else if(clip>=18&&clip<40)r.phase=r.startFrame;
    auto anim=r.clips[clip];
    if(anim&&r.calc&&anim->getFrameMax()>0){
        int length=anim->getFrameMax();
        if(clip<=1)r.phase=ddFrameOf(r.self,1+clip);
        else if(clip==2||clip==8)r.phase=r.retailTandemWritten?ddFrameOf(r.self,clip==2?52:55):.5f*length*(1.f+r.tandem[clip==8]);
        else if(r.phase>=length){
            if((clip>=11&&clip<=17)||clip>=40)r.phase=length-1;
            else r.phase=0;
        }
    }
    if(damage&&!r.damaged)r.feelingTicks=30;
    r.damaged=damage;
}
namespace{
// bindings186. change() initializes both entries before the destructor
// can visit them. No need to clear ten unused pointers on every update.
struct DDScopedUpper{J3DJoint*j[5];J3DMtxCalc *previous[5];unsigned n=0;
 void change(J3DJoint*x,J3DMtxCalc*y){if(x&&n<5){j[n]=x;previous[n++]=x->mMtxCalc;x->setMtxCalc(y);}}
 ~DDScopedUpper(){while(n){--n;j[n]->setMtxCalc(previous[n]);}}
 void bind(DriverModel*d,DDHitFrame*h,unsigned level){
   if(n||!h||!h->active||!h->valid||h->rootSlot<0||h->rootSlot>=152||h->published<13||h->published>20||level)return;
   auto*md=d->getModelData();if(!md||!md->getJointName())return;
   if(!h->rootLayer)h->rootLayer=J3DUNewMtxCalcAnm(md->getMtxCalcType(),nullptr,nullptr,nullptr,nullptr,MTXCalc_Blend);
   if(!h->upper)h->upper=new J3DMtxCalcMayaAdditiveAnm(nullptr);if(!h->rootLayer||!h->upper)return;
   if(!h->layerNames){const char*names[]={"spin","arm_l1","arm_r1","face_1"};for(unsigned i=0;i<4;i++)h->layerIds[i]=md->getJointName()->getIndex(names[i]);h->layerNames=true;}
   auto&slot=h->slots[h->rootSlot];for(unsigned i=0;i<4;i++){auto*a=slot.anm[i];if(a)a->setFrame(h->rootPhases[i]);h->rootLayer->setAnmTransform(i,a);h->rootLayer->setWeight(i,slot.weight[i]);}
   for(unsigned i=0;i<2;i++){auto*a=h->additive.slot.anm[i];if(a)a->setFrame(h->addPhases[i]);h->upper->setAnmTransform(i,a);}
   auto*action=h->blend;for(unsigned i=0;i<4;i++){action->setAnmTransform(i,h->track[i]);action->setWeight(i,h->weight[i]);}
   h->upper->_24=h->additive.mask;h->upper->_28=h->additive.reference;
   change(md->getJointNodePointer(0),h->rootLayer);
   for(unsigned i=0;i<4;i++)if(h->layerIds[i]>=0&&h->layerIds[i]<md->getJointNum())change(md->getJointNodePointer(h->layerIds[i]),i?static_cast<J3DMtxCalc*>(action):static_cast<J3DMtxCalc*>(h->upper));
 }};
}
extern "C" void ddIkShown(DriverModel*,int);
// Keep the native actor, its controller and its seat transform at simulation
// rate. Only hold the skeleton between samples. Never chain world deltas.
static inline __attribute__((always_inline)) KartBody *remote190(unsigned k){
    auto rm=RCMGetManager();auto ctrl=GetKartCtrl();
    if(k-1>=7 || !rm || !ctrl || k>=rm->getKartNumber() ||
       rm->getCameraNumber()!=1 || !rm->isRaceModeGp() ||
       rm->getRacePhase()!=PHASE_RUNNING || !rm->isAbleStart())return nullptr;
    auto info=rm->getKartInfo(k);auto cam=rm->getCamera(0);
    auto p=cam?cam->GetCameraPos():nullptr;
    auto b=ctrl->getKartBody(k),player=ctrl->getKartBody(0);
    if(!info||!info->isComKart()||!b||!player||!p)return nullptr;
    auto distant=[&](const auto &o) __attribute__((always_inline)){
        float x=b->mPos.x-o.x,y=b->mPos.y-o.y,z=b->mPos.z-o.z;
        float d=x*x+y*y+z*z;return d>=1600.f*1600.f && __builtin_isfinite(d);
    };
    return distant(*p)&&distant(player->mPos)?b:nullptr;
}
namespace ddPoseLOD {
// B47. The held-item flag clears before the arm finishes its throw.
// Track the published pose through reaction, recovery and celebration.
static inline bool itemPose47(unsigned state){
    return (state>=13 && state<=20) || (state>=104 && state<=107) ||
           (state>=110 && state<=112) || state==117 || state==118 ||
           state==120 || state==131 || state==146 || state==147;
}

struct Saved {
    J3DModel *model;
    unsigned tick, period, count, action47;
    int role;
    Mtx base, joints[96];
};
static Saved poses[16];
struct Carry141 {ItemObj *item; unsigned kind, lastFull;};
static Carry141 carried141[16];
static bool due125[16];
static bool dragHeld139[16];
// Same thresholds as the GP distant tier. Never freeze a nearby opponent
// during a cut or when camera and player have separated.
static __attribute__((noinline)) bool farDrag139(float camera2,float player2,bool held){
    const float limit=held?2800.f:3000.f;
    return __builtin_isfinite(camera2)&&__builtin_isfinite(player2)&&
        camera2>=limit*limit && player2>=limit*limit;
}
// One inverse per saved base. Keep Saved and Sample layout unchanged.
struct Inverse56 { Mtx value; bool ready; };
static Inverse56 inverse56[16];
static J3DModel *reuse;
struct Scope {
    J3DModel *prior=reuse;
    ~Scope(){reuse=prior;}
    Scope(){reuse=nullptr;}
};
static unsigned period(float d2,unsigned last) {
    // Use the single-view kart LOD distance (1500) as the first boundary.
    // A band in each direction prevents toggling on a tracking camera.
    const float near=last==2?1650.f:last==0||last==4?1350.f:1500.f;
    const float far=last==0?5700.f:last==1?6000.f:6300.f;
    if(!(d2>=0.f) || !__builtin_isfinite(d2))return 1;
    return d2<near*near?2:d2<far*far?4:0;
}
static bool inverse(const Mtx m,Mtx result56){ Mtx inv;
    // B53: fixed 3x3 cofactors. Fold cyclic indices without ARM division calls.
    #pragma GCC unroll 3
    for(int i=0;i<3;i++){
        int j=(i+1)%3,k=(i+2)%3;
        for(int v=0;v<3;v++){
            int a=(v+1)%3,b=(v+2)%3;
            inv[v][i]=m[j][a]*m[k][b]-m[j][b]*m[k][a];
        }
    }
    float det=m[0][0]*inv[0][0]+m[0][1]*inv[1][0]+m[0][2]*inv[2][0];
    if(!__builtin_isfinite(det)||__builtin_fabsf(det)<1e-8f)return false;
    float s=1.f/det;
    #pragma GCC unroll 3
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++)result56[i][j]=inv[i][j]*s;
        result56[i][3]=0.f;
    }
    return true;
}
#if defined(__arm__) && defined(__VFP_FP__)
// Dedicated to disjoint 3x4 snapshot and J3DMtxBuffer::mWorldMatrices arrays.
// Keep delta in s12-s23 and base translations in s28-s30 for the whole pose.
// Exactly the scalar instruction and operand order of PSMTXConcat per row.
static __attribute__((noinline)) void rebaseBatch(const Mtx delta,const Saved&c,Mtx *q,unsigned count){
    static_assert(sizeof(Mtx)==48, "3x4 matrices");
    if(!count)return;
    const Mtx *p=c.joints;
    __asm__ volatile(
        "vldmia %[delta],{s12-s23}\n"
        "vldr s28,[%[base],#12]\n"
        "vldr s29,[%[base],#28]\n"
        "vldr s30,[%[base],#44]\n"
        "1:\n"
        "vldmia %[p]!,{s0-s11}\n"
        "vsub.f32 s3,s3,s28\n"
        "vsub.f32 s7,s7,s29\n"
        "vsub.f32 s11,s11,s30\n"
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
        "vstmia %[q]!,{s24-s27}\n"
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
        "vstmia %[q]!,{s24-s27}\n"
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
        "vstmia %[q]!,{s24-s27}\n"
        "subs %[count],%[count],#1\n"
        "bne 1b\n"
        : [p] "+&r"(p),[q] "+&r"(q),[count] "+&r"(count)
        : [delta] "r"(delta),[base] "r"(c.base)
        : "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","s16","s17","s18","s19","s20","s21","s22","s23","s24","s25","s26","s27","s28","s29","s30","cc","memory");
}

// DoLod reads high model joint origins BEFORE the next displayed pose.
// Keep every clipBySphere input along with item hand and wake/face anchors.
struct Slots136 {
    J3DModelData *data;
    u16 slot[16];
    unsigned size;
    bool ready(J3DModelData *md,unsigned n){
        if(data==md)return size&&size<=16&&size<n;
        data=md;size=0;
        auto names=md->getJointName();if(!names)return false;
        bool used[96]={};
        const u8 keys[]={0,1,4,8,16,17,18};
        for(unsigned key:keys){
            int j=names->getIndex(DriverLoader::mscaaJntName[key]);
            if(j>=0&&unsigned(j)<n)used[j]=true;
        }
        for(unsigned j=0;j<n;j++){
            if(!used[j]&&md->getJointNodePointer(j)->getKind()!=0)continue;
            if(size==16){size=17;return false;}
            slot[size++]=u16(j*sizeof(Mtx));
        }
        return size&&size<n;
    }
};
static Slots136 anchors136[16];
static __attribute__((noinline)) void rebaseSlots136(const Mtx delta,const Saved&c,Mtx *out,const u16 *slots,unsigned count){
    static_assert(sizeof(Mtx)==48, "3x4 matrices");
    if(!count)return;
    const Mtx *p;Mtx *q;
    __asm__ volatile(
        "vldmia %[delta],{s12-s23}\n"
        "vldr s28,[%[base],#12]\n"
        "vldr s29,[%[base],#28]\n"
        "vldr s30,[%[base],#44]\n"
        "1:\n"
        "ldrh %[p],[%[idx]],#2\n"
        "add %[q],%[out],%[p]\n"
        "add %[p],%[src],%[p]\n"
        "vldmia %[p]!,{s0-s11}\n"
        "vsub.f32 s3,s3,s28\n"
        "vsub.f32 s7,s7,s29\n"
        "vsub.f32 s11,s11,s30\n"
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
        "vstmia %[q]!,{s24-s27}\n"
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
        "vstmia %[q]!,{s24-s27}\n"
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
        "vstmia %[q]!,{s24-s27}\n"
        "subs %[count],%[count],#1\n"
        "bne 1b\n"
        : [idx] "+&r"(slots),[p] "=&r"(p),[q] "=&r"(q),[count] "+&r"(count)
        : [out] "r"(out),[src] "r"(c.joints),[delta] "r"(delta),[base] "r"(c.base)
        : "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","s16","s17","s18","s19","s20","s21","s22","s23","s24","s25","s26","s27","s28","s29","s30","cc","memory");
}
#endif
struct Sample {
    Saved *save=nullptr;
    bool baseOnly136=false,far190=false;
    unsigned n=0;
    void before(Rig&r,J3DModel *m,unsigned frame,bool fresh,bool hidden136=false){
        auto rm=RCMGetManager();
        if(!r.kart||!rm||!m||!m->mMtxBuffer||!m->mModelData||unsigned(r.seat)>1)return;
        const unsigned k=r.kart->mKartNum;
        if(k>=8||k>=rm->getKartNumber())return;
        auto&c=poses[2*k+r.seat];
        auto info=rm->getKartInfo(k);
        auto ctrl=GetKartCtrl();auto b=ctrl?ctrl->getKartBody(k):nullptr;
        n=m->mModelData->getJointNum();
        auto &held139=dragHeld139[2*k+r.seat];
        const bool wasHeld139=held139;
        held139=false;
        // Fresh world-space drag nodes on return from a fixed local pose.
        // On a cache hit we undo this bit before publication below.
        auto hip=ddHipInspect(k,r.seat);
        const bool resume139=wasHeld139 && hip && (hip[0x70]&6)==4;
        if(resume139)hip[0x70]|=2;
        // Fixed local pose. Seat role is a cache key. Keep the voice, exchange
        // controller and command timers alive even without a displayed motion.
        if(k && n && n<=96 && (fresh?far190:remote190(k)!=nullptr) && !PauseManager::tstPause()){
            const unsigned stamp=0x06000000u | unsigned(b->mDriverModels[1]==r.self);
            auto &cache=inverse56[2*k+r.seat];
            due125[2*k+r.seat]=false;
            carried141[2*k+r.seat]={};
            bool valid=c.model==m && c.count==n && c.role==r.role &&
                frame-c.tick==unsigned(fresh) && c.action47==stamp;
            c.tick=frame;c.period=0;c.role=r.role;c.action47=stamp;
            if(valid && hidden136){
                baseOnly136=true;
                return;
            }
            if(valid && (cache.ready||inverse(c.base,cache.value))){
                cache.ready=true;
                Mtx delta;PSMTXConcat(m->getBaseTRMtx(),cache.value,delta);
                rebaseBatch(delta,c,&m->getAnmMtx(0),n);
                reuse=m;return;
            }
            cache.ready=false;c.model=nullptr;save=&c;return;
        }
        if(c.action47>>24==6){c.model=nullptr;inverse56[2*k+r.seat].ready=false;}
        // Attachments and exchanges always get current physical hand matrices.
        if(!b||!info||!info->isComKart()||rm->getCameraNumber()!=1||
           rm->isRaceModeTA()||!n||n>96||r.swap||ddDriverFrozen(r.self)||
           (b->mCarStatus&0x80)||
           PauseManager::tstPause()){
            c.model=nullptr;return;
        }
        const bool drag139=hip && (hip[0x70]&6);
        if(drag139 && (!k || !rm->isRaceModeGp() || rm->getRacePhase()!=PHASE_RUNNING ||
            !rm->isAbleStart() || b->mDriverModels[0]!=r.self ||
            (!resume139 && (hip[0x70]&6)!=4))){c.model=nullptr;return;}
        auto camera=rm->getCamera(0);auto pos=camera?camera->GetCameraPos():nullptr;
        if(!pos){c.model=nullptr;return;}
        float x=b->mPos.x-pos->x,y=b->mPos.y-pos->y,z=b->mPos.z-pos->z;
        bool same=c.model==m&&c.count==n&&c.role==r.role&&
            (fresh?frame-c.tick==1u:frame==c.tick);
        unsigned p=period(x*x+y*y+z*z,same?c.period:1);
        // Refresh both edges of the action without overriding distance LOD.

        const unsigned shown47=r.pose && r.pose->active && r.pose->valid
            ? r.pose->published
            : ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xa8);
        // B48. The goal clips are selected by the fallback driver path.
        // Refresh both boundaries only. Do not make a looping goal clip
        // defeat ordinary 30/15 Hz or distant-static skeleton scheduling.
        const bool goal48=shown47==128 || shown47==130 ||
                          (shown47>=132 && shown47<=135);
        unsigned action47=0;
        // B130: only the sampled CPU skeleton. The command/physics clocks continue.
        const bool guard130=goal48 || itemPose47(shown47);
        const bool pilot130=b->mDriverModels[1]==r.self;
        const float dist130=x*x+y*y+z*z;
        if(reinterpret_cast<const u8*>(r.self)[0xb8]){
            // Do not skip DriverModel::update, the two clip cursors, real
            // item state or any collision step. Only rebase the saved pose.
            const auto fail141=[&](){c.model=nullptr;};
            if(!k || !rm->isRaceModeGp() || rm->getRacePhase()!=PHASE_RUNNING ||
               !rm->isAbleStart() || drag139 || r.damaged || r.jumping || r.startClip ||
               (b->mCarStatus&0x18000ULL) || (r.pose&&r.pose->exchange) ||
               (pilot130 ? shown47!=0 : (b->mDriverModels[0]!=r.self || shown47<1 || shown47>4)) ||
               ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xa8)!=shown47 ||
               ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xdc))return fail141();
            const bool was141=same&&(c.action47>>24)==5;
            float limit141=was141?5500.f:6000.f;
            if(!(dist130>=limit141*limit141)||!__builtin_isfinite(dist130))return fail141();
            auto player=ctrl->getKartBody(0);if(!player)return fail141();
            float u=b->mPos.x-player->mPos.x,v=b->mPos.y-player->mPos.y,w=b->mPos.z-player->mPos.z;
            float player2=u*u+v*v+w*w;
            if(!(player2>=limit141*limit141)||!__builtin_isfinite(player2))return fail141();
            // Leave enough margin to resume before any kart can interact.
            // Do not enter in a replay cut, handoff, roulette, or disarm.
            if(ctrl->CheckCamera(k)||ctrl->CheckChange(k))return fail141();
            for(unsigned i=1;i<unsigned(rm->getKartNumber());i++)if(i!=k){
                auto other=ctrl->getKartBody(i);
                if(!other)return fail141();
                const float dx=b->mPos.x-other->mPos.x,dy=b->mPos.y-other->mPos.y,dz=b->mPos.z-other->mPos.z;
                float ds=dx*dx+dy*dy+dz*dz;
                if(!(ds>=1000.f*1000.f)||!__builtin_isfinite(ds))return fail141();
            }
            auto im=GetItemObjMgr();if(!im || im->IsRollingSlot(k))return fail141();
            auto obj=im->getKartEquipItem(k,r.seat);
            if(!obj || ddDriverPose::p32(obj)!=ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xb4) ||
               obj->getState()!=1 || obj->getKind()>16 || obj->getOwnerNum()!=int(k) || obj->getDriverNum()!=r.seat)return fail141();
            auto &old=carried141[2*k+r.seat];
            // Solve on every presented tick. A long catch-up is capped at
            // three uses of a snapshot. No integration from a rebased result.
            if(!ddIntermediateStep || !was141 || old.item!=obj || old.kind!=obj->getKind() ||
               frame-old.lastFull>=4u){
                same=false;
                old={obj,obj->getKind(),frame};
            }
            // Distinct tag forces a full solve in both directions. The
            // displayed and intermediate ticks both publish every joint.
            action47=(5u<<24)|(unsigned(pilot130)<<23)|(1u<<20)|shown47;
            p=0;
        }else if(drag139){
            auto player=ctrl->getKartBody(0);
            if(shown47!=41 || !player || (r.pose&&r.pose->exchange)){
                c.model=nullptr;return;
            }
            float dx=b->mPos.x-player->mPos.x,dy=b->mPos.y-player->mPos.y,dz=b->mPos.z-player->mPos.z;
            if(!farDrag139(dist130,dx*dx+dy*dy+dz*dz,wasHeld139)){
                c.model=nullptr;return;
            }
            // Always sample entry. The control clock still runs on every step.
            p=0;action47=(4u<<24)|(1u<<22)|41u;
        }else if(k && (pilot130 || b->mDriverModels[0]==r.self) &&
           __builtin_isfinite(dist130) && rm->isRaceModeGp() &&
           rm->getRacePhase()==PHASE_RUNNING && rm->isAbleStart() &&
           !(b->mCarStatus&0x18000ULL) && !r.startClip &&
           shown47!=77 && shown47!=78 && !ddstate::changeFront(shown47) &&
           !ddstate::changeBack(shown47) && !guard130){
            auto im130=GetItemObjMgr();
            if(im130 && !im130->getKartEquipItem(k,r.seat)){
                const unsigned last130=same ? c.action47>>24 : 0;
                const float near130=last130==1 ? 440.f : 400.f;
                const float mid130=last130==2 ? 1650.f : 1500.f;
                const float far130=last130==4 ? 2800.f : 3000.f;
                const unsigned tier130=dist130<near130*near130 ? 1 :
                    dist130<mid130*mid130 ? 2 : dist130<far130*far130 ? 3 : 4;
                p=tier130==1 ? 2 : (pilot130 || tier130==4 ? 0 : 4);
                // Sample just the repeating rear pose more sparsely, never hand anchors.
                if(ddBudget253>=2 && p==4 && !pilot130 && shown47<=4 && !r.damaged &&
                   !r.jumping && !r.feelingTicks && !drag139 && !(r.pose&&r.pose->exchange) &&
                   dist130>(ddBudget253==2?1100.f*1100.f:850.f*850.f) &&
                   !im130->IsRollingSlot(k) && !im130->getKartEquipItem(k,r.seat^1) &&
                   !ctrl->CheckChange(k) && !ctrl->CheckCamera(k)){
                    auto player=ctrl->getKartBody(0);
                    if(player){
                        float u=b->mPos.x-player->mPos.x,v=b->mPos.y-player->mPos.y,w=b->mPos.z-player->mPos.z;
                        if(u*u+v*v+w*w>900.f*900.f){p=0;++ddHits253[1];}
                    }
                }
                // Re-sample immediately on a band, seat or frozen action edge.
                action47=(tier130<<24)|(unsigned(pilot130)<<23)|
                         (p==0 ? (shown47&0xffffu) : 0u);
            }
        }else if(guard130)action47=shown47;
        const bool transition47=(action47!=c.action47);
        c.action47=action47;
        bool update=!same||transition47||p==1||p!=c.period||(fresh&&p&&(((frame+k)&(p-1u))==0)) /* B53: period() returns 0,1,2,4 */;
        // Only an uninterrupted ordinary CPU pose may defer the periodic
        // joint solve. Preserve the deadline even if this batch always ends
        // on an odd frame. The last tick consumes the newest clip sample.
        bool &deferred=due125[2*k+r.seat];
        const bool plain=shown47<=4 || (shown47>=77 && shown47<=80);
        if(ddIntermediateStep && same && fresh && plain && !transition47 &&
           !(action47&0xffffu) && p==c.period && (p==2||p==4) && rm->isRaceModeGp() &&
           rm->getRacePhase()==PHASE_RUNNING && !r.damaged && !r.jumping){
            deferred=deferred||update;
            update=false;
        }else if(fresh||!same||transition47||p!=c.period){
            update=update||deferred;
            deferred=false;
        }
        c.tick=frame;c.period=p;c.role=r.role;
        // J136. Only a cached non-player ordinary pose in the distant GP
        // bands can wait. The control and PAL clocks have already advanced,
        // and c.tick plus due125 above stay live through every hidden tick.
        // Never replace the real snapshot with a partial/stale skeleton.
        // A143 hidden anchors. A carried action at tier 5 already passed the
        // handoff, kind, ownership, player, camera and all-kart separation gates.
        // The other seat cannot consume this seat's skin. Never change a
        // displayed frame, command clock, snapshot deadline or action transition.
        const unsigned tier143=action47>>24;
        if(hidden136 && !update && same && plain && tier143>=2 && tier143<=5 &&
           !r.damaged && !r.jumping && !m->mCalcCallBack &&
           !(r.pose&&r.pose->exchange) && !r.feelingTicks &&
           !ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xdc)){
            auto items=GetItemObjMgr();
            if(items && !items->IsRollingSlot(k) &&
               (tier143==5 || !items->getKartEquipItem(k,r.seat^1) ||
                (tier143==4 && !ctrl->CheckChange(k) && !ctrl->CheckCamera(k)))){
#if defined(__arm__) && defined(__VFP_FP__)
                baseOnly136=true;
#endif
            }
        }
#if defined(__arm__) && defined(__VFP_FP__)
        // B168. Only split a scheduled rebase, never shift a solve in time.
        // A hidden cached pose needs gameplay anchors, not the entire skin.
        const bool safe168=hidden136 && !update && !baseOnly136 && k && fresh &&
            same && !transition47 && !drag139 && !r.damaged && !r.feelingTicks &&
            !m->mCalcCallBack && !(r.pose&&r.pose->exchange) &&
            ((plain && tier143<2) || shown47==95 || shown47==75) &&
            (!r.jumping || shown47==75) &&
            ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xa8)==shown47 &&
            !ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.self)+0xdc) &&
            rm->isRaceModeGp() && !ctrl->CheckChange(k) && !ctrl->CheckCamera(k);
        if(safe168)if(auto im=GetItemObjMgr())
            baseOnly136=!im->IsRollingSlot(k) && !im->getKartEquipItem(k,0) && !im->getKartEquipItem(k,1);
#endif
        auto &cache56=inverse56[2*k+r.seat];
        if(!update){
            Mtx delta;
            auto &inv=cache56.value;
            if(cache56.ready || inverse(c.base,inv)){
                cache56.ready=true;
                const auto&now=m->getBaseTRMtx();
                PSMTXConcat(now,inv,delta);
#if defined(__arm__) && defined(__VFP_FP__)
                if(baseOnly136){
                    auto &a=anchors136[2*k+r.seat];
                    if(a.ready(m->mModelData,n)){
                        rebaseSlots136(delta,c,&m->getAnmMtx(0),a.slot,a.size);
                        return;
                    }
                    baseOnly136=false;
                }
                rebaseBatch(delta,c,&m->getAnmMtx(0),n);
#else
                for(unsigned j=0;j<n;j++){
                    auto&src=c.joints[j];auto dst=m->getAnmMtx(j);
                    Mtx local;__builtin_memcpy(local,src,sizeof local);
                    for(int a=0;a<3;a++)local[a][3]-=c.base[a][3];
                    PSMTXConcat(delta,local,dst);
                }
#endif
                if(drag139){
                    held139=true;
                    if(resume139)hip[0x70]&=~2u;
                }
                reuse=m;return;
            }
        }
        // This is the only path arming after() to replace the snapshot.
        baseOnly136=false;
        cache56.ready=false;
        c.model=nullptr;save=&c;
    }
    void after(J3DModel *m){
        if(!save)return;
        __builtin_memcpy(save->base,m->getBaseTRMtx(),sizeof(Mtx));
        // B54: J3DMtxBuffer::getAnmMtx indexes the contiguous world matrix array.
        // Keep the zero-count path free of buffer accesses.
        if(n){
            auto *src=&m->getAnmMtx(0);
#if defined(__arm__) && defined(__VFP_FP__)
            auto *dst=save->joints;
            unsigned left=n;
            // 12 consecutive single registers preserve all 48 matrix bytes.
            asm volatile(
                "1:\n"
                "vldmia %[src]!,{s0-s11}\n"
                "vstmia %[dst]!,{s0-s11}\n"
                "subs %[left],%[left],#1\n"
                "bne 1b\n"
                : [src] "+&r"(src),[dst] "+&r"(dst),[left] "+&r"(left)
                :
                : "s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","cc","memory");
#else
            __builtin_memcpy(save->joints,src,sizeof(Mtx)*n);
#endif
        }
        save->count=n;save->model=m;
    }
};
}
extern "C" bool ddFarDrag139(unsigned k,unsigned seat){
    return k<8 && seat<2 && ddPoseLOD::dragHeld139[2*k+seat];
}
extern "C" bool ddReusedDriverPose(J3DModel *m){return m==ddPoseLOD::reuse;}
extern "C" void ddResetCadence(KartLoader*l,int seat){
    if(l&&unsigned(l->mKartNum)<8&&unsigned(seat)<2){
        ddPoseLOD::poses[2*l->mKartNum+seat].model=nullptr;
        ddPoseLOD::dragHeld139[2*l->mKartNum+seat]=false;
        ddPoseLOD::carried141[2*l->mKartNum+seat]={};
#if defined(__arm__) && defined(__VFP_FP__)
        ddPoseLOD::anchors136[2*l->mKartNum+seat].data=nullptr;
#endif
    }
}

// A steering pose may be perfectly still. Measure the PAL controller clock
// after the normal update, never pixel deltas or a count of simulation ticks.
struct DDWatch125 {
    DriverModel *owner;
    unsigned frame,age;
    int state;
    bool live,pilot;
};
static DDWatch125 watch125[2];
static unsigned caught125[2];
#include "Yamamoto/KartScene.h"
extern "C" bool ddHeldBack126(ItemObj*);
struct DDLaunch126 { DriverModel *owner; unsigned frame; };
static DDLaunch126 launch126[2];
static inline bool ddPush126(int state){
    return state==0x20||state==0x21||state==0x5d||state==0x95;
}
// Only chapter 5 owns free driving. Chapter 7 still needs its authored
// 30 ticks of pushing. Neither a frozen frame nor a missed display tick
// is required for a push loop to have outlived the start sequence.
static void ddResume126(Rig &r,KartBody *b,unsigned frame){
    using namespace ddDriverPose;
    auto &last=launch126[r.seat];auto d=r.self;auto h=r.pose;
    const int state=rd<int>(p32(d)+0xa8);
    bool live=h&&h->active&&h->valid;
    bool push=ddPush126(state);
    bool idle=state==1||state==2||state==3||state==4||state==77||state==78||state==79||state==80;
    bool stale=live?ddPush126(h->published):(r.startClip==18||r.startClip==19);
    if(!push&&!(idle&&stale)){last={};return;}
    if(!b||b->mDriverModels[0]!=d||!b->mDriverModels[1]||!b->getScene()||
       b->getScene()->mChapter!=5||!RCMGetManager()||
       RCMGetManager()->getRacePhase()!=PHASE_RUNNING||RCMGetManager()->isWaitDemoMode()||
       !RCMGetManager()->getKartInfo(0)||RCMGetManager()->getKartInfo(0)->isComKart()||
       (b->mCarStatus&(0x80ULL|0x100000ULL))||r.swap||rig(b->mDriverModels[1]).swap||
       ddDriverFrozen(d)||PauseManager::tstPause()||(h&&h->exchange)||
       (b->_584&&b->_584!=8)||(b->getDamage()&&(b->getDamage()->mFlags&0x170))||
       rd<unsigned>(p32(d)+0xdc)){last={};return;}
    if(ddIntermediateStep)return;
    if(last.owner!=d||frame<=last.frame){last={d,frame};return;}
    last={};
    auto items=GetItemObjMgr();
    auto obj=items?items->getKartEquipItem(0,r.seat):nullptr;
    const bool back=ddHeldBack126(obj);
    // Use the current authored pose when just the published layer is
    // obsolete. For a stranded start, request the live tandem transition.
    if(push){
        int next=back?0x68:3;
        call<fn_801B6EDC>(d,next);
        if(rd<int>(p32(d)+0xa8)!=next)return;
    }
    if(r.startClip>=18&&r.startClip<=22)r.startClip=r.startFrame=0;
    if(!live){if(h)h->active=false;ddHBegin(d,true);h=r.pose;}
    if(h&&h->active){h->owed=true;h->cmd=true;}
    ++caught125[r.seat];
    watch125[r.seat]={};
}

static inline bool ddTransient125(int state,bool pilot){
    if(pilot)return state==0x76||state==0x78;
    return ddRearTrack125(state)||(state>=13&&state<=20)||
           state==0x5e||state==0x5f||state==0x21||state==0x22||
           state==123||state==124||(state>=140&&state<=145);
}
static void ddCheckClock125(Rig &r,KartBody *b,unsigned frame,bool attempted){
    using namespace ddDriverPose;
    auto &w=watch125[r.seat];auto d=r.self;
    const int state=rd<int>(p32(d)+0xa8);
    const bool pilot=b&&b->mDriverModels[1]==d;
    if(!ddTransient125(state,pilot)||!b||!b->mDriverModels[0]||!b->mDriverModels[1]||
       b->mDriverModels[pilot?1:0]!=d||r.swap||(b->mCarStatus&0x80)||
       ddDriverFrozen(d)||PauseManager::tstPause()||
       rig(b->mDriverModels[pilot?0:1]).swap||
       (r.pose&&r.pose->exchange)){
        w={};return;
    }
    if(ddIntermediateStep){
        if(w.state!=state||w.pilot!=pilot)w={};
        return;
    }
    auto rm=RCMGetManager();
    if(!rm||rm->getRacePhase()!=PHASE_RUNNING||rm->isWaitDemoMode()||
       !rm->getKartInfo(0)||rm->getKartInfo(0)->isComKart()){w={};return;}
    auto h=r.pose;
    unsigned age=h?h->age:0;
    bool live=h&&h->active&&h->valid;
    const bool stalled=w.owner==d&&w.pilot==pilot&&w.state==state&&
        frame>w.frame&&age==w.age&&(!live||w.live)&&!attempted;
    w={d,frame,age,state,live,pilot};
    if(!stalled)return;
    // Resume the existing bank when possible. A detached bank is seeded
    // only from the live command and per-motion frames. Never release a
    // damage lock by hand or mutate an item, seat, or input buffer.
    if(!live){
        if(h)h->active=false;
        ddHBegin(d,true);h=r.pose;
    }
    if(!h||!h->active){w={};return;}
    ddHStep(d,b,true,pilot);
    h->owed=h->gotControls=h->cmd=false;
    if(!h->active||!h->valid){w={};return;}
    ++caught125[r.seat];
    w.age=h->age;w.live=true;
    if(rd<int>(p32(d)+0xa8)!=state)w={};
}

// B135 passenger motion. Final display step only. No camera, AI or SD work in the sampling path.
struct Drag135 {
    unsigned tick,age;
    unsigned char character,seat,shown,hip;
    unsigned short hits[2];
    short coord[7][3];
    short frame;
};
static_assert(sizeof(Drag135)==60);
static Drag135 bankDrag135[256];
static unsigned countDrag135;
static bool enabledDrag135;
extern "C" unsigned ddLimbCount(unsigned,unsigned,unsigned);
static __attribute__((noinline)) void recordDrag135(DriverModel*d,Rig&r,unsigned frame,unsigned shown){
    auto ctrl=GetKartCtrl();auto b=ctrl?ctrl->getKartBody(0):nullptr;
    if(!b||b->mDriverModels[0]!=d||unsigned(r.seat)>1)return;
    auto m=d->getModel();if(!m||!m->mMtxBuffer||!m->getModelData())return;
    auto data=m->getModelData();auto tab=data->getJointName();if(!tab)return;
    Drag135 &row=bankDrag135[countDrag135++&255];
    row.tick=frame;row.age=r.pose?r.pose->age:0;
    row.character=r.index;row.seat=r.seat;row.shown=shown;
    auto hip=ddHipInspect(0,r.seat);row.hip=hip?hip[0x70]:255;
    row.hits[0]=ddLimbCount(0,r.seat,12);row.hits[1]=ddLimbCount(0,r.seat,18);
    auto quant=[](float x)->short{return x>-32768.f&&x<32768.f?short(x):-32768;};
    row.frame=quant(ddDriverPose::rd<float>(ddDriverPose::p32(d)+0x120+45*4)*16.f);
    auto &base=m->getBaseTRMtx();
    // Dot against the current base columns, relative to its translation. Includes base scale.
    static const unsigned char parts[]={0,4,8,12,16,11,15};
    for(int i=0;i<7;i++){
        int j=tab->getIndex(DriverLoader::mscaaJntName[parts[i]]);
        if(j<0||j>=data->getJointNum()){
            for(auto&v:row.coord[i])v=-32768;
            continue;
        }
        auto &a=m->getAnmMtx(j);
        float x=a[0][3]-base[0][3],y=a[1][3]-base[1][3],z=a[2][3]-base[2][3];
        for(int u=0;u<3;u++)row.coord[i][u]=quant(32.f*(x*base[0][u]+y*base[1][u]+z*base[2][u]));
    }
}
extern "C" void *dragOpen135(const char*,const char*) __asm__("ddRaceOpen184");
extern "C" size_t dragWrite135(const void*,size_t,size_t,void*) __asm__("fwrite");
extern "C" int dragClose135(void*) __asm__("fclose");
static __attribute__((noinline)) void saveDrag135(unsigned course,int ta){
    if(!enabledDrag135)return;
    enabledDrag135=false;
    if(!countDrag135)return;
    char path[76];snprintf(path,sizeof path,"sdmc:/3ds/mkdd/drag135-%s-%02x.bin",ta?"tt":"gp",course);
    auto file=dragOpen135(path,"wb");if(!file)return;
    unsigned size=countDrag135>256?256:countDrag135,at=(countDrag135-size)&255;
    unsigned n=256-at;if(n>size)n=size;
    unsigned hdr[]={0x35334744,course,size,countDrag135};
    if(dragWrite135(hdr,4,4,file)==4&&dragWrite135(bankDrag135+at,sizeof(Drag135),n,file)==n&&size>n)
        dragWrite135(bankDrag135,sizeof(Drag135),size-n,file);
    dragClose135(file);
}



// B143 drift diagnostics. Only the local passenger's non-hidden draw queue
// on the main view. The solver counter is independent of display cadence.
extern "C" unsigned ddHipCount143(unsigned);
namespace {
struct DriftRow143 {
    unsigned tick,update,age,solves;
    unsigned char seat,id,state,shown,level,flags,hip,car;
    short xyz[4][3]; // root, face, solver offset, model base (loader space /64)
};
static_assert(sizeof(DriftRow143)==48);
static DriftRow143 driftRows143[256];
static unsigned driftN143,driftUntil143;
static __attribute__((noinline)) void saveDrift143(unsigned course,int ta){
    if(!enabledDrag135||!driftN143)return;
    char path[80];snprintf(path,sizeof path,"sdmc:/3ds/mkdd/drift143-%s-%02x.bin",ta?"tt":"gp",course);
    auto file=dragOpen135(path,"wb");if(!file)return;
    unsigned count=driftN143<256?driftN143:256,at=(driftN143-count)&255;
    unsigned n=256-at;if(n>count)n=count;
    unsigned hdr[]={0x33314644u,course,count,driftN143};
    if(dragWrite135(hdr,4,4,file)==4&&dragWrite135(driftRows143+at,sizeof(DriftRow143),n,file)==n&&count>n)
        dragWrite135(driftRows143,sizeof(DriftRow143),count-n,file);
    dragClose135(file);
}
}
extern "C" __attribute__((noinline)) void ddDriftDraw143(ExModel* ex,unsigned level){
    if(!enabledDrag135||!ex||level>=ex->mLevelCnt)return;
    auto ctrl=GetKartCtrl();auto b=ctrl?ctrl->getKartBody(0):nullptr;
    if(!b||b->mDriverModels[0]!=ex)return;
    DriverModel *d=b->mDriverModels[0];auto&r=rig(d);
    auto rm=RaceMgr::getCurrentManager();
    if(!rm||!r.kart||r.kart->mKartNum||unsigned(r.seat)>1)return;
    const unsigned frame=rm->getRaceFrame(),state=ddstate::get(d,0xa8);
    auto h=r.pose;bool live=h&&h->active&&h->valid;
    unsigned shown=live?h->published:state;
    auto inDrift=[](unsigned s){return (s>=49&&s<=60)||(s>=136&&s<=139);};
    if((b->mCarStatus&3)||inDrift(shown)||inDrift(state))driftUntil143=frame+24;
    else if(!driftUntil143||unsigned(driftUntil143-frame)>24)return;
    auto m=ex->mModel[level];if(!m||!m->mMtxBuffer||!m->getModelData())return;
    auto md=m->getModelData();auto tab=md->getJointName();if(!tab)return;
    DriftRow143 &v=driftRows143[driftN143++&255];
    v.tick=frame;v.update=r.lastFrame;v.age=live?h->age:~0u;v.solves=ddHipCount143(r.seat);
    v.seat=r.seat;v.id=r.index;v.state=state;v.shown=shown;v.level=level;
    v.flags=(live?1:0)|(r.swap?2:0)|(r.damaged?4:0)|(r.jumping?8:0)|(ddIntermediateStep?16:0)|
      (ddDriverPose::rd<u8>(ddDriverPose::p32(d)+0xb8)?32:0);
    v.car=b->mCarStatus&255;auto hip=ddHipInspect(0,r.seat);v.hip=hip?hip[0x70]:255;
    Mtx basis;__builtin_memcpy(basis,(const unsigned char*)r.kart+0x40,sizeof basis);
    for(int part=0;part<4;part++){
        float q[3];bool valid=true;
        if(part==2){
            valid=hip&&!level&&!(v.hip&4);
            if(valid)__builtin_memcpy(q,hip+0xe4,12);
        }else{
            int idx=part==3?0:tab->getIndex(part?"face_1":"skl_root");
            valid=idx>=0&&idx<md->getJointNum();
            if(valid){
                const auto &a=part==3?m->getBaseTRMtx():m->getAnmMtx(idx);
                for(int k=0;k<3;k++)q[k]=a[k][3]-basis[k][3];
            }
        }
        for(int k=0;k<3;k++){
            float f=valid?64.f*(q[0]*basis[0][k]+q[1]*basis[1][k]+q[2]*basis[2][k]):-32768.f;
            v.xyz[part][k]=f>-32768.f&&f<32768.f?short(f):short(-32768);
        }
    }
}

// B140: accept only an existing stationary CPU passenger pose. This is
// never the authority for item, hit, launch, seat-exchange or drag states.
static __attribute__((noinline)) bool ddIdle140(Rig &r, KartBody *b,J3DModel *model,unsigned frame){
    using namespace ddDriverPose;
    auto h=r.pose;
    const unsigned k=r.kart->mKartNum;
    if(!k||k>=8||unsigned(r.seat)>=2 || !b || b->mDriverModels[0]!=r.self ||
       !h || !h->valid || !h->active || h->exchange || h->cmd || !h->owed ||
       r.damaged || r.jumping || r.swap || r.startClip || r.feelingTicks ||
       (b->mCarStatus&0x18080ULL) || b->_584 || b->_588)return false;
    auto &c=ddPoseLOD::poses[k*2+r.seat];
    if(!model||c.model!=model || !model->mMtxBuffer ||
       !ddPoseLOD::inverse56[2*k+r.seat].ready || ddPoseLOD::due125[2*k+r.seat] || c.period || c.role!=r.role || c.tick+1!=frame ||
       !model->mModelData || c.count!=model->mModelData->getJointNum() ||
       h->published!=1 || c.action47!=((4u<<24)|h->published))return false;
    unsigned d=p32(r.self),a=p32(h->raw);
    if(rd<unsigned>(d+0xa8)!=h->published || rd<unsigned>(a+0xa8)!=h->published ||
       rd<unsigned>(d+0x508)!=h->published || rd<unsigned>(a+0x508)!=h->published ||
       rd<unsigned>(d+0x504)||rd<unsigned>(a+0x504)||rd<unsigned>(d+0xdc)||
       rd<unsigned>(a+0xdc)||rd<u8>(d+0xb8)||rd<u8>(a+0xb8)||rd<unsigned>(a+0xe8)||
       rd<unsigned>(d+0xe8)||rd<s16>(d+0xc2)||rd<s16>(a+0xc4)||
       (h->ik[0x70]&6) || PauseManager::tstPause() || !DriverData::mspDriverData)return false;
    auto rm=RCMGetManager();
    if(!rm || !rm->isRaceModeGp()||rm->getCameraNumber()!=1||rm->getConsoleNumber()!=1||
       rm->getRacePhase()!=PHASE_RUNNING||!rm->isAbleStart()||k>=rm->getKartNumber()||
       !rm->getKartInfo(k)||!rm->getKartInfo(k)->isComKart())return false;
    auto items=GetItemObjMgr();
    if(!items||items->IsRollingSlot(k)||items->getKartEquipItem(k,0)||items->getKartEquipItem(k,1))return false;
    auto hip=ddHipInspect(k,r.seat);
    if(!hip || (hip[0x70]&6))return false;
    auto cam=rm->getCamera(0);
    auto pos=cam?cam->GetCameraPos():nullptr;
    auto player=GetKartCtrl()->getKartBody(0);
    if(!pos||!player)return false;
    float x=b->mPos.x-pos->x,y=b->mPos.y-pos->y,z=b->mPos.z-pos->z;
    float u=b->mPos.x-player->mPos.x,v=b->mPos.y-player->mPos.y,w=b->mPos.z-player->mPos.z;
    auto &slot=h->slots[1];
    if(!slot.anm[0]||!slot.anm[1]||slot.anm[2]||slot.anm[3]||
       h->track[0]!=slot.anm[0]||h->track[1]!=slot.anm[1]||h->track[2]||h->track[3]||
       h->weight[0]!=1||h->weight[1]!=0||h->weight[2]!=0||h->weight[3]!=0||
       rd<u32>(a+0x51c)!=p32(frameLoopVT)||rd<u32>(a+0x514)||rd<u8>(a+0xac)||
       rd<u32>(a+0xc8)||rd<u32>(a+0xd4)||rd<u8>(a+0xba)||rd<u8>(d+0xba)||
       rd<u32>(a+0x4fc)!=rd<u32>(a+0x50c) ||rd<u32>(a+0x4f8)!=rd<u32>(a+0x50c)||
       rd<u32>(a+0x4f4)!=1||
       !r.catalog||!r.catalog->checked[80]||!r.catalog->checked[81])return false;
    if(!ddPoseLOD::farDrag139(x*x+y*y+z*z,u*u+v*v+w*w,r.idle140))return false;
    // Keep PAL looping cursors at the same pre-advance sample. The published
    // tracks are also the source of the outgoing half of a later crossfade.
    alignas(16) u8 stack[96];
    CPU cpu={};cpu.r[1]=p32(stack+64);
    for(unsigned j=0;j<2;++j){
        unsigned ex=p32(h->extra+32*j),id=80+j;
        if(auto *asset=r.catalog->clip[id]){
            int len=asset->getFrameMax();
            int val=(int)(float)((double)rd<float>(ex)*len+.5);
            float sample=float(val==len?0:val);
            wr(a+0x120+4*id,sample);wr(d+0x120+4*id,sample);
        }
        cpu.r[3]=ex;fn_801CBF20(&cpu);
    }
    for(unsigned j=0;j<2;++j){
        const int len=slot.anm[j]->getFrameMax();
        int val=FCTIWZ(float(fma(double(rd<float>(a+0x518)),double(len),.5)));
        float sample=float(val==len?0:val);
        wr(a+0x160+4*j,sample);wr(d+0x160+4*j,sample);
        wr(a+0x764+4*j,sample);
        h->sample[j]=sample;
        slot.anm[j]->setFrame(sample);
    }
    cpu.r[3]=a+0x518;fn_801CBF20(&cpu);
    wr(a+0x268,16u);wr(d+0x268,16u);++h->age;
    return true;

}

extern "C" bool ddMirrorM1(int);
extern "C" { J3DModel *ddM1GripModel=nullptr; }
extern "C" DriverModel *requestedM1;
extern bool ddModern163;
static inline bool finished311(RaceMgr*r){
    if(!r||!r->mRaceInfo||r->getKartNumber()<1||
       !(r->isRaceModeGp()||r->isRaceModeTA()||r->isRaceModeVs()))return false;
    auto ck=r->getKartChecker(0);
    return ck&&ck->isGoal();
}
extern "C" __attribute__((noinline)) bool ddGripItem311(unsigned kind,unsigned state,unsigned towing){
    // The chain is still registered as equipment while pulling.
    return kind==7 && state==2 && towing;
}
namespace m1arm {
static bool eligible(DriverModel*d,KartBody*b,Rig &r,unsigned frame){
    if(!b||b->mDriverModels[0]!=d||unsigned(r.seat)>1)return false;
    if(!ddMirrorM1(2)){
        // The rear pose outlives the input gate as the result camera takes over.
        auto race=RCMGetManager();
        if(!ddModern163||!finished311(race)||race->isReplayMode()||race->isWaitDemoMode()||
           r.swap||r.damaged||ddDriverFrozen(d)||(b->mCarStatus&0x80)||
           (r.pose&&r.pose->exchange)||ddstate::get(d,0xdc))return false;
    }
    auto items=GetItemObjMgr();
    if(!items)return false;
    auto obj=items->getKartEquipItem(0,r.seat);
    if(obj&&!ddGripItem311(obj->getKind(),obj->getState(),(b->mCarStatus&0x1000)!=0))return false;
    auto addr=ddDriverPose::p32(d);
    if(ddDriverPose::rd<u8>(addr+0xb8)){
        auto held=ddDriverPose::rd<u32>(addr+0xb4);
        if(held&&held!=ddDriverPose::p32(obj))return false;
    }

    // The forward empty clips already drive both hands. Only the rear
    // and turn clips reserve the right hand for a non-existent item.
    auto rear=[](unsigned s){
      return s==2||s==4||s==7||s==8||s==0x1d||s==0x1f||
        (s>=0x37&&s<=0x3c)||(s>=0x48&&s<=0x4a)||s==0x4c||
        s==0x4e||s==0x50||s==0x53||s==0x54||s==0x5a||s==0x5c||
        s==0x68||s==0x69||s==0x70||s==0x73||s==0x74||s==0x8a||s==0x8b;
    };
    // Use the same published pose as the original left limb callback.
    unsigned shown=r.pose&&r.pose->active&&r.pose->valid?r.pose->published:ddstate::get(d,0xa8);
    return rear(shown);
}
}
// Single-screen arena back view uses the same rear rail, gaze and turn
// callbacks as racing. Keep ordinary arena actors on their original path.
extern "C" int ddBattle;
extern bool ddRear163;
extern "C" DriverModel *requestedM1;
extern "C" bool ddBattleGrip272(DriverModel *d,void *body){
    if(!ddBattle||!body)return false;
    auto b=static_cast<KartBody*>(body);
    if(b->mMynum||d!=b->mDriverModels[0])return false;
    if(ddRear163||requestedM1==d)return ddMirrorM1(2);
    // Keep the arm constrained during the authored return after X is up.
    return m1arm::eligible(d,b,rig(d),0);
}
extern "C" float ddDriftPhaseM1(DriverModel*d,unsigned s){
    auto &r=rig(d);
    unsigned active=(s>=0x37&&s<=0x39)||s==0x73||s==0x8a?59:57;
    auto clip=r.catalog?r.catalog->clip[active]:nullptr;
    if(!clip||!clip->getFrameMax())return .5f;
    float t=ddFrameOf(d,active)/clip->getFrameMax();
    return t<0.f?1.f:t>1.f?0.f:1.f-t;
}
extern "C" J3DAnmTransform* ddRailEndM1(DriverModel*d,bool drift){
    auto &r=rig(d);
    // Neutral rail end, or the outside end of the full-lean grip animation.
    return drift&&r.catalog&&r.catalog->clip[57]?r.catalog->clip[57]:r.clips[2];
}
extern "C" J3DAnmTransform* ddRailMotionM1(DriverModel*d,unsigned s){
    auto &r=rig(d);
    unsigned id=(s>=0x37&&s<=0x39)||s==0x73||s==0x8a?57:
                (s>=0x3a&&s<=0x3c)||s==0x74||s==0x8b?59:58;
    if(!id||!r.catalog)return nullptr;
    auto &cat=*r.catalog;
    if(!cat.checked[id]){cat.checked[id]=1;cat.clip[id]=motion(r.index,id,true);}
    return cat.clip[id];
}
// PAL 801BC554..590, 801BCB98..CC34. The normal pose uses the
// slot 150 calculator at arm_r1 for a multi-item juggle. The alternate
// upper-body branches and the stack-style multi-item route keep their own
// arms. The existing PAL layer clock at +260 runs independently of view LOD.
static __attribute__((noinline)) void ddBindJuggle237(DDScopedUpper& scope,Rig&r) {
    auto d=r.self;
    auto c=r.catalog;
    if(scope.n||!c||!c->juggle237||!c->arm237)return;
    using namespace ddDriverPose;
    const u32 base=p32(d);
    unsigned shown=(r.pose&&r.pose->active&&r.pose->valid)?r.pose->published:rd<unsigned>(base+0xa8);
    if(shown-9u<12u||shown-63u<2u)return;
    auto obj=p<ItemObj>(rd<u32>(base+0xb4));
    if(!obj||obj->getSuccessionItemNum()<=1)return;
    // The two member-function pointers are smaller on ARM. Read the same
    // field that setSucMultiType() writes, not its numeric PPC address.
    u32 type;
    __builtin_memcpy(&type,static_cast<ItemObjSuc*>(obj)->_2c8+12,sizeof type);
    if(type!=ItemObj::cMultiType_0)return;
    auto a=c->clip[80];
    float cursor=ddFrameOf(d,80);
    if(!a||!(cursor>=0&&cursor<a->getFrameMax()))return;
    a->setFrame(cursor);
    scope.change(c->arm237,c->juggle237);
}
// PAL 8022dc04 reads the current loop fraction, one simulation
// sample ahead of the displayed +0x260 value. Never advance it here.
extern "C" int ddJugglePhase254(DriverModel* d){
    if(!d)return -1;
    auto &r=rig(d);
    auto clip=r.catalog?r.catalog->clip[80]:nullptr;
    if(!r.pose||!clip||!r.catalog->juggle237)return -1;
    const int n=clip->getFrameMax();
    float phase;
    __builtin_memcpy(&phase,r.pose->extra,sizeof phase);
    if(n<18||!(phase>=0.f&&phase<=1.f))return -1;
    int frame=int(float(double(phase)*n+.5));
    return frame<n?frame:0;
}
// PAL Laurel::updateOffset, 801C8C40. The last nine per-driver
// parameters are scale, rotations in degrees and local offset, in that order.
static __attribute__((noinline)) void ddLaurel259(ExModel *model,Mtx spin,const float *p){
    Mtx base,rot;
    PSMTXScale(base,p[0],p[1],p[2]);
    for(int i=0;i<3;i++){
        PSMTXRotRad(rot,char('x'+i),p[3+i]*0.01745329238474369f);
        PSMTXConcat(base,rot,base);
    }
    Vec v={p[6],p[7],p[8]},offset;
    PSMTXMultVec(base,&v,&offset);
    base[0][3]=offset.x;base[1][3]=offset.y;base[2][3]=offset.z;
    PSMTXConcat(spin,base,base);
    model->setBaseTRMtx(base);
    model->show();
    model->update(0);
}
void DriverModel::update(u16 level){
    DDScopedUpper scopedUpper;DDScopedVoiceBone scopedVoice;
    if(level>=mLevelCnt||!mModel[level])return;
    auto &r=rig(this);
    unsigned frame=RCMGetManager()->getRaceFrame();
    auto* ddRequestedCtrl=GetKartCtrl();
    DDScopeIK ddScope={ddIkEnter(this,r.kart,ddRequestedCtrl?ddRequestedCtrl->getKartBody(r.kart->mKartNum):nullptr,ik[r.index],r.kart->mKartNum,r.seat,r.index,frame)};
    ddPoseLOD::Scope lodScope;
    ddPoseLOD::Sample lod;
    bool fresh=frame!=r.lastFrame;
    if(fresh){
        r.lastFrame=frame;
        lod.far190=r.kart && remote190(r.kart->mKartNum);
        if(!ddDriverFrozen(this)){
            // Visual face changes may freeze. Keep all audible voice events.
            if(!lod.far190)ddDriverPose::ddFaceTick79(this);
            // PAL 801BBE6C..BED0 uses the live command state prior to
            // commit. The displayed blend can still be on the previous pose.
            auto raw58=ddDriverPose::p32(this);
            int state58=ddDriverPose::rd<int>(raw58+0xa8);
            if(state58==108||state58==109||state58==61||state58==62){
                if(auto mgr58=DriverManager::ptr()){
                    int ticks58=ddDriverPose::rd<s16>(raw58+0xbe);
                    int limit58=ddDriverPose::rd<u8>(ddDriverPose::p32(mgr58)+0x5b);
                    ddDriverPose::wr(raw58+0xbe,s16(ticks58<=0?1:ticks58<limit58?ticks58+1:ticks58));
                }
            }else if(ddDriverPose::rd<s16>(raw58+0xbe))ddDriverPose::wr(raw58+0xbe,s16(0));
            auto *cool=reinterpret_cast<u8*>(this)+0xbc;
            if(*cool)--*cool; // original 801BC094..C0A4, once per model tick
        }
        if(r.startWait){
            // Original model update also runs during the opening before a kart
            // necessarily issues its first DoAnime call.
            ddHBegin(this);if(r.pose&&r.pose->active)r.pose->owed=true;
            r.startWait=false;
        }
        if(r.pose)r.pose->seated=false;
        if(r.kart->mKartNum==0&&unsigned(r.seat)<2)
            ddResume126(r,ddRequestedCtrl?ddRequestedCtrl->getKartBody(0):nullptr,frame);

        bool hold140=false;
        const bool attempted125=r.pose&&r.pose->active&&r.pose->owed;
        if(r.pose&&r.pose->active&&(r.pose->owed||ddDriverPose::rd<int>(ddDriverPose::p32(this)+0xa8)==0x20)){
            auto*ctrl=GetKartCtrl();auto*b=ctrl?ctrl->getKartBody(r.kart->mKartNum):nullptr;
            if(b && b->mDriverModels[0]==this && r.pose->published==1 && level==0 &&
               unsigned(r.kart->mKartNum-1)<7 && unsigned(r.seat)<2 &&
               ddPoseLOD::poses[2*r.kart->mKartNum+r.seat].action47==((4u<<24)|1u))
                hold140=ddIdle140(r,b,mModel[0],frame);
            // Retain event timers and command transitions. Elide just the
            // idle motion controller when the current seat and state still agree.
            if(!hold140 && lod.far190 && b && r.pose->valid && !r.swap &&
               !r.pose->exchange && !r.damaged && !r.jumping && !r.startClip &&
               unsigned(r.seat)<2 &&
               (r.pose->published<=4 ||
                // B6-191: paired steering already consumed the lean edge.
                // Only steady mirrored tandem banks may reuse the idle layer.
                (unsigned(r.pose->published)-77u<4u && !r.pose->cmd &&
                 !r.feelingTicks && !PauseManager::tstPause() && !ddDriverFrozen(this) &&
                 !(r.pose->ik[0x70]&6) && !b->_584 && !b->_588 &&
                 ddPoseLOD::poses[2*r.kart->mKartNum+r.seat].tick+1==frame &&
                 ddPoseLOD::poses[2*r.kart->mKartNum+r.seat].role==r.role &&
                 ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0x508)==r.pose->published &&
                 ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.pose->raw)+0x508)==r.pose->published &&
                 !ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0x504) &&
                 !ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.pose->raw)+0x504) &&
                 !ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.pose->raw)+0xdc))) &&
               ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0xa8)==r.pose->published &&
               ddDriverPose::rd<unsigned>(ddDriverPose::p32(r.pose->raw)+0xa8)==r.pose->published &&
               !ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0xdc) &&
               !ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0xc8) &&
               !ddDriverPose::rd<u8>(ddDriverPose::p32(this)+0xb8) &&
               ddPoseLOD::poses[2*r.kart->mKartNum+r.seat].action47==
                   (0x06000000u | unsigned(b->mDriverModels[1]==this)))
                hold140=true;
            if(hold140){
                // The command producer and both steering cursors have already run.
                // Keep the shadow cooldown and the seat transform live. The idle layer
                // keeps the same phase even while its bones remain still.
                auto a=ddDriverPose::p32(r.pose->raw);
                if(auto cool=ddDriverPose::rd<u8>(a+0xbc))ddDriverPose::wr(a+0xbc,u8(cool-1));
            }else if(b){ddHStep(this,b,r.pose->cmd,b->mDriverModels[1]==this);}
            r.pose->owed=r.pose->gotControls=r.pose->cmd=false;
        }
        if(r.kart->mKartNum==0&&unsigned(r.seat)<2)
            ddCheckClock125(r,ddRequestedCtrl?ddRequestedCtrl->getKartBody(0):nullptr,frame,attempted125);
        r.idle140=hold140;
        if(r.podium256){
            // Run once per race tick. Retain the normal seat, face and IK hooks.
            auto *anim=r.catalog->clip[r.podium256];
            __builtin_memcpy(reinterpret_cast<u8*>(this)+0x120+4*r.podium256,&r.phase,4);
            anim->setFrame(r.phase);
            r.calc->setAnmTransform(anim);
            getModelData()->getJointNodePointer(0)->setMtxCalc(r.calc);
            if(!ddDriverFrozen(this)&&!PauseManager::tstPause()&&++r.phase>=anim->getFrameMax())
                r.phase=0.f;
        }else if(!hold140){
        if(r.currentClip<0){
            auto ctrl=GetKartCtrl();
            sampleDriverPose(r,ctrl?ctrl->getKartBody(r.kart->mKartNum):nullptr);
        }
        auto anim=r.clips[r.currentClip];
        auto root=getModelData()->getJointNodePointer(0);
        if(r.pose&&r.pose->active&&r.pose->valid&&r.pose->blend){
            auto h=r.pose;
            int unit=-1;bool other=false;
            for(unsigned j=0;j<4;j++){
                if(h->weight[j]==1.f&&h->track[j]){if(unit>=0)other=true;unit=int(j);}
                else if(h->weight[j]!=0.f)other=true;
                if(h->track[j])h->track[j]->setFrame(h->sample[j]);
            }
            // The single path is allowed only for exactly unit / three exact
            // zero weights. No epsilon-dropping: small author weights survive.
            if(unit>=0&&!other&&r.calc){
                r.calc->setAnmTransform(h->track[unit]);root->setMtxCalc(r.calc);
                // A completed pilot hit may relinquish the shadow only once
                // the regular native steering resolver selects the *same*
                // real unit-weight motion and the same sampled frame. Do
                // not do this for the passenger: its idle loop is distinct.
                if(h->published==0&&h->age>=2&&!ddDriverPose::rd<u8>(ddDriverPose::p32(this)+0xb8)&&anim==h->track[unit]&&
                   __builtin_fabsf(r.phase-h->sample[unit])<=0.00001f&&
                   ddDriverPose::rd<int>(ddDriverPose::p32(this)+0xa8)==0){
                    h->active=h->valid=false;
                }
            }else{
            for(unsigned j=0;j<4;j++){h->blend->setAnmTransform(j,h->track[j]);h->blend->setWeight(j,h->weight[j]);}
            root->setMtxCalc(h->blend);
            }
        }else if(anim&&r.calc&&anim->getFrameMax()>0){
            if(r.currentClip>=0&&r.currentClip<=1&&r.retailDriveWritten&&!ddDriverFrozen(this))
                r.phase=ddFrameOf(this,1+r.currentClip);
            anim->setFrame(r.phase);
            r.calc->setAnmTransform(anim);
            root->setMtxCalc(r.calc);
        }
        }
        if(hold140){ddApplySeatPosture(this);r.pose->seated=true;}
        if(!(r.pose&&r.pose->seated)&&!PauseManager::tstPause()&&DriverData::mspDriverData)ddApplySeatPosture(this);
        if(!(r.pose&&r.pose->active&&r.pose->valid)){
            const unsigned shown=ddDriverPose::rd<unsigned>(ddDriverPose::p32(this)+0xa8);
            if(shown<152)ddDriverPose::wr(ddDriverPose::p32(this)+0x268,ddDriverPose::tab8033DDC0[shown*2]);
        }
        ddIkShown(this,r.pose&&r.pose->active&&r.pose->valid?int(r.pose->published):ddDriverPose::rd<int>(ddDriverPose::p32(this)+0xa8));
        if(auto h=r.pose)if(h->active&&h->valid)if(auto rr=ddHipInspect(r.kart->mKartNum,r.seat)){
            rr[0x70]=(rr[0x70]&~6u)|(h->ik[0x70]&6u);
            if(h->ik[0x70]&4)__builtin_memcpy(rr+0x74,h->ik+0x74,4);
        }
        ddVoiceStep(this,r.podium256||(r.currentClip>=0&&r.currentClip<42&&r.clips[r.currentClip]));
        lod.before(r,mModel[0],frame,true,ddIntermediateStep&&
            !DrawBuffer::isValidDrawBuffer(j3dSys.getDrawBuffer(0))&&
            !DrawBuffer::isValidDrawBuffer(j3dSys.getDrawBuffer(1)));
        if(!lod.baseOnly136){
            scopedUpper.bind(this,r.pose,level);
            // ddVoiceStep has just published the current voice gate at B9.
            // An absent sidecar cannot bind even if the prior byte was set.
            if(reinterpret_cast<const u8*>(this)[0xb9])scopedVoice.bind(this);
        }
        if(!lod.baseOnly136&&reinterpret_cast<const u8*>(this)[0xb8])ddBindJuggle237(scopedUpper,r);
        if(level&&!lod.baseOnly136)mModel[0]->calc();
        const auto &m=mModel[0]->getBaseTRMtx();
        r.sound.set(m[0][3],m[1][3],m[2][3]);
        if(lod.baseOnly136){
            // Both active hip flags were excluded by Sample::before.
            // Still publish the new seat transform for non-render users.
            if(!level)setCurMtx();
            extern void ddInvalidatePoseView(J3DModel*);
            ddInvalidatePoseView(mModel[0]);
            if(r.hair)static_cast<braid170::Attachment*>(r.hair)->tick(r,frame,ddDriverFrozen(this)||PauseManager::tstPause());
            return;
        }
    }
    // For fresh high-detail updates the only operation between the two
    // binds is r.sound.set(). Preserve the previous retry on upper-layer
    // allocation failure, and both binds after callbacks at other levels.
    if(!fresh || level){
        scopedUpper.bind(this,r.pose,level);scopedVoice.bind(this);
    }else if(!scopedUpper.n && r.pose && r.pose->published-13u<8u){
        scopedUpper.bind(this,r.pose,level);
    }
    if(!fresh&&!level)lod.before(r,mModel[0],frame,false);
    if(!fresh&&!level&&reinterpret_cast<const u8*>(this)[0xb8])ddBindJuggle237(scopedUpper,r);
    auto savedArmM1=ddM1GripModel;
    if(!level&&r.kart&&!r.kart->mKartNum&&ddRequestedCtrl&&
       m1arm::eligible(this,ddRequestedCtrl->getKartBody(0),r,frame))ddM1GripModel=mModel[0];
    // DriverDB installs two dummy queues only AFTER the first real
    // registration. Intermediate ticks still resolve the full high skeleton,
    // IK, envelopes and base for hand, effect and seat consumers. Only the
    // display-only LOD copies and material packets wait for the final tick.
    if(ddIntermediateStep && !DrawBuffer::isValidDrawBuffer(j3dSys.getDrawBuffer(0)) &&
       !DrawBuffer::isValidDrawBuffer(j3dSys.getDrawBuffer(1))){
        if(level==0)ExModel::calc(0);
    }else{
        ExModel::update(level);
        // Same driver draw buffer and lifetime as this pose, even when
        // the animation interpolates. No packet during hidden substeps.
        if(r.laurel259&&r.laurel259->getModel()&&mModel[0])
            ddLaurel259(r.laurel259,mModel[0]->getAnmMtx(r.spin259),
                        DriverData::msDriverData[r.index].data+86);
    }
    ddM1GripModel=savedArmM1;
    lod.after(mModel[0]);
    if(enabledDrag135&&fresh&&!level&&!ddIntermediateStep&&r.kart&&r.kart->mKartNum==0){
        unsigned shown=r.pose&&r.pose->active&&r.pose->valid?r.pose->published:ddstate::get(this,0xa8);
        if(shown==41||shown==107||shown==125)recordDrag135(this,r,frame,shown);
    }
    // PAL 801BCEE8..CF40. Run AFTER ExModel::update gives both real
    // foot targets, the hip and every child a chance to see the active bit
    // on the final dragged frame. True IsLargeDamage includes cached +DC.
    if(auto rr=ddHipInspect(r.kart->mKartNum,r.seat))if(rr[0x70]&4){
        using namespace ddDriverPose;auto ad=p32(this);unsigned st=rd<u32>(ad+0xa8);
        alignas(16)u8 scratch[384];CPU c{};c.r[1]=p32(scratch+sizeof scratch-32);c.r[3]=ad;fn_801BF3EC(&c);
        if(!c.r[3] && !(st>=9&&st<21) && !(st>=69&&st<77))rr[0x70]&=~6u;
        if(r.pose)r.pose->ik[0x70]=(r.pose->ik[0x70]&~6u)|(rr[0x70]&6u);
    }
    // OsageDrawBuffer performs the actual update in its own draw pass.
    if(r.hair)static_cast<braid170::Attachment*>(r.hair)->tick(r,frame,ddDriverFrozen(this)||PauseManager::tstPause());
}
OsageMgr *OsageMgr::mspOsageMgr;
OsageMgr *OsageMgr::ptr(){if(!mspOsageMgr)mspOsageMgr=new OsageMgr;return mspOsageMgr;}
ExModel *OsageMgr::IsOsageExist(DriverModel *driver){return driver?rig(driver).hair:nullptr;}
AccessoryMgr *AccessoryMgr::mspAccessoryMgr;
AccessoryMgr *AccessoryMgr::ptr(){if(!mspAccessoryMgr)mspAccessoryMgr=new AccessoryMgr;return mspAccessoryMgr;}
// Original PAL 801C8550..8578 and 801C85AC..85F0; slot 0 of driver joint table is skl_root, not face_1.
extern "C" __attribute__((noinline)) bool ddAccessoryCopyPAL(ExModel *model,J3DModel *high,int joint,float scale,bool hidden){
    if(!model||!high||joint<0||unsigned(joint)>=high->getModelData()->getJointNum())return false;
    ddCrownFlickerBegin(model);
    JGeometry::TVec3f sz;sz.set(scale,scale,scale);model->setScale(sz);
    model->setBaseTRMtx(high->getAnmMtx(joint));
    ddCrownFlickerPublish(model);
    if(hidden)model->hide();else model->show();
    model->update(0);return true;
}
void AccessoryMgr::update(){
    auto*ctrl=GetKartCtrl();auto*race=RCMGetManager();
    for(auto d:drivers)if(d&&rig(d).shine&&d->getModel()&&d->getModelData()&&ctrl&&race){
        auto tab=d->getModelData()->getJointName();if(!tab)continue;
        int k=rig(d).kart->mKartNum;auto drawer=race->getKartDrawer(k);if(!drawer)continue;
        int j=tab->getIndex(DriverLoader::mscaaJntName[0]);
        // PAL tests the ENTIRE 16-bit hidden-driver mask, not just this view.
        bool hidden=false;for(unsigned v=0;v<16;v++)if(drawer->isHide(v)){hidden=true;break;}
        ddAccessoryCopyPAL(rig(d).shine,d->getModel(),j,ctrl->GetKartScale(k),hidden);
    }
}
void AccessoryMgr::setCurrentViewNo(u32 view){
    for(auto d:drivers)if(d&&rig(d).shine)rig(d).shine->setCurrentViewNo(view);
}
// Original PAL 801C89C0: construct/drawInit/loadPreDrawSetting for EACH live accessory.
extern "C" __attribute__((noinline)) void ddAccessoryDrawPAL(ExModel *model,u32 view){
    if(!model)return;
    SimpleDrawer drawer;
    drawer.drawInit(model);
    while(drawer.loadPreDrawSetting()){
        if(!drawer.isPhaseCheckHidding()&&J3DShape::sEnvelopeFlag)
            ddCrownPrepareShapeSelector(model,drawer.getDrawingMaterial());
        model->simpleDraw(view,nullptr,1);
    }
}
void AccessoryMgr::simpleDraw(u32 view){
    for(auto d:drivers)if(d&&rig(d).shine)ddAccessoryDrawPAL(rig(d).shine,view);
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

bool KartAnime::IsBurnAnime(int kart){
    // PAL 802B8BA8 -> 801BF994 reads the current passenger, even at a clip boundary.
    if(unsigned(kart)>=8 || !GetKartCtrl())return false;
    auto b=GetKartCtrl()->getKartBody(kart);
    auto d=b?b->mDriverModels[0]:nullptr;
    int state=0;
    if(d)__builtin_memcpy(&state,d->_8c+0x1c,4);
    return state==123 || state==124;
}
// PAL 802b86ec / 802b89ec read the current passenger on every query.
// This pointer can change during an exchange before the next pose update.
namespace {
DriverModel *ddGatePassenger111(int k){
    if(unsigned(k)>=8 || !GetKartCtrl())return nullptr;
    auto b=GetKartCtrl()->getKartBody(k);
    return b?b->mDriverModels[0]:nullptr;
}
int ddGateField111(DriverModel *d,unsigned off){
    int x;
    __builtin_memcpy(&x,reinterpret_cast<const unsigned char*>(d)+off,4);
    return x;
}
}
// PAL 801bf2c8..801bf350
bool KartAnime::IsDamage(int kart){
    auto d=ddGatePassenger111(kart);
    if(!d)return false;
    if(ddGateField111(d,0xdc))return true;
    int s=ddGateField111(d,0xa8);
    return (s>=37&&s<=48)||s==106||s==107||s==110||s==117||
           (s==111&&ddGateField111(d,0x4fc)==117);
}
// PAL 801bf0ec..801bf120
bool KartAnime::IsJump(int kart){
    auto d=ddGatePassenger111(kart);
    if(!d)return false;
    int s=ddGateField111(d,0xa8);
    return (s>=27&&s<=29)||s==89||s==90;
}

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
    auto body=ddDriverBody(kart);auto d=body?body->mDriverModels[0]:nullptr;if(!d)return false;
    ddDriverPose::CPU c{};c.r[3]=ddDriverPose::p32(d);ddDriverPose::fn_801BF3EC(&c);return c.r[3]!=0;
}
bool KartAnime::IsDamageS(int kart){
    auto body=ddDriverBody(kart);auto d=body?body->mDriverModels[0]:nullptr;if(!d)return false;
    ddDriverPose::CPU c{};c.r[3]=ddDriverPose::p32(d);ddDriverPose::fn_801BF354(&c);return c.r[3]!=0;
}

namespace {
int driverState(DriverModel *d){
    int state=0;
    if(d)__builtin_memcpy(&state,d->_8c+0x1c,4);
    return state;
}
void changeState(DriverModel *d,int state){
    if(ddDriverFrozen(d))return;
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
    // Original stores all three words verbatim; the consumer normalizes.
    __builtin_memcpy((u8*)this+0x20,&back,4);__builtin_memcpy((u8*)this+0x24,&reverse,4);
    __builtin_memcpy((u8*)this+0x1c,&multiple,4);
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
// Ahead of the command class: PAL 802B8EA8 updates both real equipment
// handles, first-item overlay clock, tandem-voice event and road release.
// Never aliases native Rig (the original +0x668 scheduler lived there).
static void ddHoldStart(DriverModel*d){
 using namespace ddDriverPose;auto&r=rig(d);if(!r.pose)r.pose=new DDHitFrame{};if(!r.pose||!r.catalog)return;
 if(!r.catalog->checked[80]){r.catalog->checked[80]=1;r.catalog->clip[80]=motion(r.index,80);}
 auto*clip=r.catalog->clip[80];if(!clip||clip->getFrameMax()<=0)return;
 uintptr_t base=(uintptr_t)r.pose->extra;wr(u32(base+4),p32(frameLoopVT));wr(u32(base+16),0.f);wr(u32(base+20),1.f);wr(u32(base+24),60.f/float(clip->getFrameMax()));wr(u32(base+28),0.f);
 alignas(16)u8 stack[128];CPU c{};c.r[1]=p32(stack+96);c.r[3]=u32(base);fn_801CBF10(&c);c.r[3]=u32(base);fn_801CBEF8(&c);
}
static void ddSetRealEquipment(DriverModel*d,ItemObj*obj){
 if(!d)return;using namespace ddDriverPose;u32 x=p32(d);if(obj&&!rd<u8>(x+0xb8))ddHoldStart(d);
 wr(x+0xb8,u8(obj!=nullptr));wr(x+0xb4,p32(obj));
}
static void ddSyncEquipment(KartAnime&anime,KartBody*b,int k){
 if(!b)return;auto*im=GetItemObjMgr();auto*c=GetKartCtrl();if(!im||!c)return;
 unsigned passenger=im->getNowTandemDriverNum(k)&255u;if(passenger>1)return;
 auto*pilot=b->mDriverModels[1];auto*rear=b->mDriverModels[0];auto*po=im->getKartEquipItem(k,u8(1-passenger));auto*ro=im->getKartEquipItem(k,u8(passenger));
 // Unusual PAL branch: when passenger slot==1, slot 0 state7 really
 // performs reset then set; in the swapped ordering it only resets.
 if(po&&po->getState()==7){ddSetRealEquipment(pilot,nullptr);if(passenger)ddSetRealEquipment(pilot,po);}else ddSetRealEquipment(pilot,po);
 if(!ro||ro->getState()==7)ddSetRealEquipment(rear,nullptr);
 else{
  ddSetRealEquipment(rear,ro);u16 f;__builtin_memcpy(&f,(u8*)ro+0x130,2);
  if(ro->getState()!=5&&(f&0x200)){auto snd=c->getKartSound(k);if(snd)snd->DoTandemVoice(0x23);f&=~0x200u;__builtin_memcpy((u8*)ro+0x130,&f,2);}
 }
 if(!rear)return;
 const int state=driverState(rear);auto mgr=DriverManager::ptr();
 if((state==0x3d||state==0x3e||state==0x6c||state==0x6d)&&mgr&&ddDriverPose::rd<short>(ddDriverPose::p32(rear)+0xbe)>=ddDriverPose::rd<u8>(ddDriverPose::p32(mgr)+0x5b)&&b->mBodyGround.getAttribute()!=14&&!b->mBodyGround.getStaggerCode()){
  bool back=anime.IsBack(k);ddDriverPose::call<ddDriverPose::fn_801B6EDC>(rear,back?0x70:0x6f);anime.mFlags&=0xfffffffff9ffffffULL;
  if(auto h=rig(rear).pose)h->cmd=true;
 }
}

static inline unsigned ddStartDashSelect(unsigned long long f,int damageBlocked){
 const unsigned lo=(unsigned)f, hi=(unsigned)(f>>32);
 if(!(lo&0x0181c000u))return 0;
 if((hi&8)||(lo&0xc01e0001u)||damageBlocked)return 0;
 if(lo&(0x20000000u|0x06000000u|2u|0x30u|0x40u|0x200u|0x400u|0x800u))return 0;
 if(!(lo&0x100u)&&(lo&12))return 0;
 if(lo&0x4000u)return 11;if(lo&0x8000u)return 12;if(lo&0x10000u)return 13;
 if(lo&(0x1000u|0x200000u))return 0;
 if(lo&0x800000u)return 19;if(lo&0x1000000u)return 20;return 0;
}
extern "C" DriverModel *requestedM1;
static inline bool ddCannonM1(KartBody*b){
    return (b->mCarStatus&(0x81ULL<<32))!=0;
}
static inline bool ddMirrorOnlyM1(KartBody*b){
    if(b->mMynum||requestedM1!=b->mDriverModels[0])return false;
    auto items=GetItemObjMgr();
    return !items||!ddHeldBack126(items->getKartEquipItem(0));
}
static inline unsigned ddStartDashNext(unsigned sc,int back){
 switch(sc){case 11:return 0x22;case 12:return 0x5e;case 13:return 0x5f;case 19:return back?0x48:0x45;case 20:return back?0x4a:0x47;default:return 0;}}
static inline unsigned ddStartDashSpent(unsigned sc){switch(sc){case 11:return 0x4000;case 12:return 0x8000;case 13:return 0x10000;case 19:return 0x800000;case 20:return 0x1000000;default:return 0;}}
static inline unsigned ddStartDashClass(KartBody*b,u64 f){
 if(!(f&0x0181c000u))return 0;
 bool suppress=false;if(!(b->mCarStatus&(u64(1)<<32))){
  using namespace ddDriverPose;alignas(16)u8 stack[384];CPU c{};c.r[1]=p32(stack+sizeof stack-32);c.r[3]=p32(b->mDriverModels[0]);fn_801BF2C8(&c);suppress=c.r[3]!=0;
 }return ddStartDashSelect(f,suppress);
}
// PAL 802B92C8..802B9854. The heading bits outrank throw, contact,
// lean and appeal. Select once for both the command and its pose bank.
// Bookkeeping bits must remain in the queue for the standard epilogue.
static inline unsigned ddHeadingOrAppeal(u64 flags){
    const unsigned lo=(unsigned)flags,hi=(unsigned)(flags>>32);
    if((hi&8u)||(lo&0xe61e0001u))return 0;
    if(!(lo&0x100u)){
        if(lo&4u)return 1;
        if(lo&8u)return 2;
    }
    // 802B97A0..97BC. After both results classes, before high 0x10
    // and appeal. Suppressed heading bits are bookkeeping once 0x100 is set.
    if((hi&7u)==4u&&!(lo&~(0x18402180u|((lo&0x100u)?12u:0u))))return 29;
    if((hi&0xffu)==0x80u&&!(lo&~(0x18402180u|((lo&0x100u)?12u:0u))))return 34;
    return 0;
}
// GM4P01 801BFD80..801BFE2C. The state of each seat controls its
// own reaction. Physical seat, kart number and item kind are irrelevant.
static inline bool ddCelebratePilotState(int s){
    return s==0||s==6||(s>=9&&s<=12)||s==97||s==99||s==101||s==103||
           (s>=118&&s<=121)||s==130||s==131||s==133;
}
// PAL 802B97E0..9834: hang and landing precede a simultaneous horn.
static inline u64 ddAirSelect58(u64 q){
    q&=~(u64(0x80)<<32);
    q&=~u64((q&0x100)?0x1800010c:0x18000000);
    return (q==(u64(0x20)<<32)||q==(u64(0x40)<<32))?q:0;
}
static void applyDriverCommands(KartAnime &anime,KartBody *body,int k){
    auto &mFlags=anime.mFlags;
    // GM4P01 802B9854, 802BAB74: driver and tandem have independent
    // command queues. Driver damage must also be consumed when a tandem
    // action has priority; the original tests bit 1 before either hit.
    bool frontHit=anime.mDamageFlags&(0x20000|0x40000|2);
    // Original 802B92C8: exchange and high-word bit 3 pre-empt damage.
    // Normal hit > big hit > burn > normal recovery > big recovery.
    unsigned cmd=0;
    if(!(mFlags&(u64(1)|(u64(8)<<32)))){
        if(mFlags&0x20000)cmd=0x20000;
        else if(mFlags&0x80000)cmd=0x80000;
        else if(!(mFlags&0x40000000)) {
            if(mFlags&0x40000)cmd=0x40000;
            else if(mFlags&0x100000)cmd=0x100000;
        }
    }
    if(cmd){
        // DoDriveAnime is inlined into the retail dispatch before either
        // role's damage request. Preserve the actual per-track frame writes.
        anime.DoDriveAnime(k);ddSyncEquipment(anime,body,k);
        auto tandem=body->mDriverModels[0];
        if(body->mCarStatus&0x80)
            tandem=static_cast<DriverModel*>(body->mExModels[GetKartCtrl()->WhichDriver(k)==1?0:1]);
        bool facing=anime.IsBack(k);bool big=cmd==0x80000||cmd==0x100000;
        if(cmd==0x20000||cmd==0x80000)
            ddDriverPose::damageCall<ddDriverPose::fn_801BE4C4>(tandem,facing,big);
        else ddDriverPose::damageCall<ddDriverPose::fn_801BE5C0>(tandem,facing,big);
        mFlags&=~u64(cmd);
        anime.mType=0;
        return;
    }
    // PAL 802B9900..9958: DoAnime samples driver steering and BOTH
    // tandem motion curves before every request, not just on a hit.
    // The early damage branch already sampled these curves once.
    anime.DoDriveAnime(k);ddSyncEquipment(anime,body,k);
    // PAL 802B9DDC / 802B9ED4. A permitted crouch/stand requests the
    // original visible-state transition; it is not a forced current clip.
    // Both commands are consumed even when the passenger state blocks it.
    // PAL 802B9DDC and 802B9ED4. Direction bits 4/8 lose their
    // priority under 0x100. The two persistent stagger markers do not
    // cancel a sit/stand transition after the danger timer has expired.
    const u64 ddSeatReq=mFlags&~u64((mFlags&0x100)?0x1800010c:0x18000000);
    if(ddSeatReq==0x200 || ddSeatReq==0x400){
        using namespace ddDriverPose;
        DriverModel *t=body->mDriverModels[0];
        if(t){
            alignas(16) u8 scratch[384];CPU c{};c.r[1]=p32(scratch+sizeof scratch-32);
            auto pred=[&](void (*method)(CPU*)){c.r[3]=p32(t);method(&c);return c.r[3]!=0;};
            bool stand=ddSeatReq==0x400, sit=pred(fn_801BF124);
            // PAL IsStand (6F/70) and IsSit (1E/1F/5B/5C) are disjoint.
            if(sit==stand&&!pred(fn_801BEE7C)&&!pred(fn_801BEE30)){
                bool back=pred(fn_801BF19C);
                int next=stand?(back?0x70:0x6f):(back?0x5c:0x5b);
                call<fn_801B6EDC>(t,next);
            }
        }
        mFlags&=~ddSeatReq;
        anime.mType=0;
        return;
    }
    // PAL 802BAA40..AADC, StartHang2 / StartDashEnd2: send a real
    // transition; landing only retimes an existing hang, never teleports
    // a non-hanging actor into a guessed landing clip.
    const u64 ddAirReq=ddAirSelect58(mFlags);
    if(ddAirReq==(u64(0x20)<<32)||ddAirReq==(u64(0x40)<<32)){
        using namespace ddDriverPose;
        const bool land=ddAirReq==(u64(0x40)<<32);
        DriverModel *t=body->mDriverModels[0];auto dm=DriverManager::ptr();
        const u32 an=p32(&anime);
        auto trim=[](float x)->int{
            // PPC fctiwz integer-indefinite when no finite int fits.
            return x>=2147483648.f?2147483647:!(x>=-2147483648.f)?(-2147483647-1):(int)x;
        };
        if(t&&dm&&(!land||driverState(t)==0x4b||driverState(t)==0x4c)){
            int duration=trim(rd<float>(an+8));
            float magnitude=rd<float>(an+4);u32 d=p32(t),m=p32(dm);
            if(magnitude>=0.f)wr(m+0x28,magnitude);
            wr(m+(land?0x38:0x37),(u8)duration);
            if(!land){
                alignas(16) u8 stack[384];CPU c{};c.r[1]=p32(stack+sizeof stack-32);c.r[3]=d;
                fn_801BF19C(&c);call<fn_801B6EDC>(t,c.r[3]?0x4c:0x4b);
                wr(d+0xe0,u32(0));
            }else{
                wr(d+0xe0,u32(1));
                float n=(float)rd<u8>(d+0xbb)*(float)rd<u8>(m+0x38);
                float q=n/(float)rd<u8>(m+0x37);
                wr(d+0xbb,(u8)trim(q));
            }
        }
        if(land)wr(an+8,1.f);
        mFlags&=~ddAirReq;anime.mType=0;
        return;
    }
    // PAL 802BA014..A13C: this isolated request (with or without the
    // ordinary 0x100 queue marker) uses the current passenger, not a cached
    // physical seat. Its lean write is a one-time event; consume even when
    // damage/swap/start prevents it. No guessed clip or forced state.
    if((mFlags&~u64(0x18000100))==0x1000){
        using namespace ddDriverPose;
        DriverModel *t=body->mDriverModels[0];
        alignas(16) u8 scratch[384];CPU c{};c.r[1]=p32(scratch+sizeof scratch-32);const u32 ptr=p32(t);
        auto selected=[&](void (*method)(CPU*)){c.r[3]=ptr;method(&c);return (c.r[3]&255u)==1;};
        if(t&&!selected(fn_801BF828)&&!(body->mCarStatus&0x80)&&
           !selected(fn_801BEE7C)&&!selected(fn_801BF2C8)&&!selected(fn_801BF204)){
            // Original 801BE484 calls only a read-only facing predicate.
            int side;__builtin_memcpy(&side,(const u8*)&anime+0x28,sizeof(side));
            float lean=side==1?-1.f:1.f;
            body->_394=body->mLiftframe=body->_39c=body->_398=lean;
        }
        mFlags&=~u64(0x1000);
        anime.mType=0;
        return;
    }
    // PAL 802B9A38..9AB0: an explicit facing request commits the
    // original StartAnimation, then marks the facing queue initialized.
    const unsigned selected=ddHeadingOrAppeal(mFlags);
    if(selected==1||selected==2||mFlags==0x104||mFlags==0x108){
        using namespace ddDriverPose;
        if(auto d=body->mDriverModels[0]){
            
            CPU c{};c.r[3]=p32(d);fn_801BF828(&c);
            if(!(mFlags&0x100)&&!(c.r[3]&255))call<fn_801B6EDC>(d,selected==2?0x68:0x69);
        }
        mFlags|=0x100;anime.mType=0;return;
    }
    if((mFlags&~u64(0x18000100))==2 || (mFlags&~u64(0x18000100))==((u64(0x20)<<32)|2) || (mFlags&~u64(0x18000100))==((u64(0x40)<<32)|2)){
        // Original 802B9AB4/801BE0C8 dispatch the action even though the
        // rear-facing ordinary state differs; commit model request instead
        // of just overwriting the visible state or selecting a fixed BCA.
        using namespace ddDriverPose;const u32 ad=p32(&anime);
        const int which=(rd<u32>(ad+0x20)?4:0)|(rd<u32>(ad+0x24)?2:0)|(rd<u32>(ad+0x1c)?1:0);
        if(auto t=body->mDriverModels[0]){
            const int state=13+which;
            if(driverState(t)!=state){auto &r=rig(t);r.startClip=23+(which>>1);r.startFrame=0;}
            call<fn_801B6EDC>(t,state);
        }
        mFlags&=~u64(2);anime.mType=0;return;
    }
    if(selected==29){
        // 802BA97C..802BA9B8 calls 801BEC28 twice, before the independent
        // pilot queue. Let the original animation controller arbitrate
        // StartAnimation and advance slots, blending and return to idle.
        using namespace ddDriverPose;
        for(auto*d:body->mDriverModels){
            const u32 addr=p32(d),item=rd<u32>(addr+0xb4);
            if(item&&(rd<u16>(item+0x130)&0x40u))continue;
            int next=0x83;
            if(!ddCelebratePilotState(rd<int>(addr+0xa8))){
                CPU c{};c.r[3]=addr;fn_801BF19C(&c);
                next=c.r[3]?0x93:0x92;
            }
            call<fn_801B6EDC>(d,next);
        }
        mFlags&=~(u64(4)<<32);anime.mType=0;return;
    }
    if(selected==34){
        if(auto*d=body->mDriverModels[0])ddDriverPose::call<ddDriverPose::fn_801B6EDC>(d,0x94);
        mFlags&=~(u64(0x80)<<32);anime.mType=0;return;
    }
    // Original selected primary, after DoDriveAnime / item timing, before
    // independent secondary damage epilogue. The live frame bank, not an
    // approximate startClip timer, owns every subsequent transition.
    if(unsigned sc=ddStartDashClass(body,mFlags)){
        using namespace ddDriverPose;DriverModel*d=body->mDriverModels[0];bool back=false;
        if(sc>=19){alignas(16)u8 stack[384];CPU c{};c.r[1]=p32(stack+sizeof stack-32);c.r[3]=p32(d);fn_801BF19C(&c);back=c.r[3]!=0;}
        // The original cannon selector inherits the previous facing.
        // Consume the X request here even if DoItem was skipped.
        if(sc>=19&&!body->mMynum&&requestedM1==d){
            if(ddMirrorOnlyM1(body))back=false;
            requestedM1=nullptr;
        }
        unsigned spent=ddStartDashSpent(sc);call<fn_801B6EDC>(d,ddStartDashNext(sc,back));
        auto &launch=rig(d);
        if(launch.startClip>=18&&launch.startClip<=19&&rd<int>(p32(d)+0xa8)==ddStartDashNext(sc,back))
            launch.startClip=launch.startFrame=0;
        mFlags&=~u64(spent);anime.mType=0;return;
    }
    // PAL 802b998c. Only role pointers change. Equipment stays with
    // the original character throughout the exchange.
    // PAL 802b9b04 / 802ba748. Impact requests belong to one tick,
    // even when swapping or finishing supersedes them.
    unsigned contact=mFlags&0x6000030ULL;
    mFlags&=~0x6000030ULL;
    if(mFlags&1){
        auto pilot=body->mDriverModels[1],tandem=body->mDriverModels[0];
        auto*hp=rig(pilot).pose;auto*ht=rig(tandem).pose;
        if(hp&&ht&&hp->active&&ht->active&&hp->exchange&&ht->exchange){
            using namespace ddDriverPose;const bool trouble=driverState(pilot)==0x77||driverState(tandem)==0x77;
            // PAL 801BDF08 / 801BDFCC: pilot->tandem and tandem->pilot
            // choose their own original weighted motion; 3 is no kart info.
            unsigned w=rig(pilot).kart->mKartInfo->getKartWeight();
            if(!trouble&&w<3){call<fn_801B6EDC>(pilot,0x62+2*w);call<fn_801B6EDC>(tandem,0x63+2*w);}
            else if(trouble){call<fn_801B6EDC>(tandem,0x79);wr(p32(tandem)+0xc0,u16(10));}
            mFlags&=~u64(1);body->mDriver^=1;
            body->mDriverModels[1]=static_cast<DriverModel*>(body->mExModels[body->mDriver]);body->mDriverModels[0]=static_cast<DriverModel*>(body->mExModels[body->mDriver^1]);
            return;
        }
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
            changeState(body->mDriverModels[seat],r.role?3:0);
        }
    }
    if(rig(body->mDriverModels[0]).swap||rig(body->mDriverModels[1]).swap)return;
    auto d=seatModel(k);
    if(!d)return;
    auto &r=rig(d);
    // PAL 801b5cec: track 52 and 55 share the same target. In signed
    // midpoint coordinates one tenth of the duration is a step of 0.2.
    if(!r.retailTandemWritten)for(float &sample:r.tandem)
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
        auto checker61=mgr&&mgr->mRaceInfo&&unsigned(k)<8&&mgr->getKartNumber()==8?mgr->getKartChecker(k):nullptr;
        int rank=checker61?checker61->getRank():0;
        if(rank>=1&&rank<=8){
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
        // A neutral tick is not a retail recover command. The driver pose
        // remains active until the animation controller sends the end request.
        if(!frontHit&&driverState(f)!=0x76&&driverState(f)!=0x78)
            // Rear-only damage has no matching pilot recovery command.
            // sampleDriverPose handles the body reaction visually. Only
            // a real pilot command may latch the pilot damage state.
            changeState(f,0);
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
            using namespace ddDriverPose;const u32 ad=p32(&anime);
            int selector=(rd<u32>(ad+0x20)?4:0)|(rd<u32>(ad+0x24)?2:0)|(rd<u32>(ad+0x1c)?1:0);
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
        if(cmd.flag==0x4000&&r.pose&&r.pose->active){
            ddDriverPose::call<ddDriverPose::fn_801B6EDC>(d,0x22);
        }else changeState(d,cmd.state);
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
    const bool returning=r.startClip!=0;r.startClip=0;
    if(returning||!r.retailTandemWritten||driverState(d)==0||driverState(d)==0x95)changeState(d,3);
}

extern "C" unsigned ddAuthoredSeReady();
extern "C" unsigned ddUseAuthoredVoiceBank(unsigned);
namespace {
// PAL ARAM has a distinct fire BAS per character. b_fire.bas and
// c_fire.bas are byte-identical for each of the 20 pairs. The motion in
// clips[17] is b_fire (68). Keep event storage alive for JAI user data.
struct BurnBas46 {
    JAUSoundAnimation animation;
    JAUSoundAnimationSound extra[3];
    DriverModel *owner;
    unsigned length,frame;
    bool playing;
};
static_assert(sizeof(JAUSoundAnimationSound)==32 && sizeof(JAUSoundAnimation)==40);
static BurnBas46 burnBas46[16];
static unsigned ddBasWord46(const u8 *p){
    unsigned v;__builtin_memcpy(&v,p,4);return __builtin_bswap32(v);
}
static bool ddBasDecode46(BurnBas46 &b,const u8 *p,long bytes){
    if(!p||bytes<8||!b.length)return false;
    unsigned n=ddBasWord46(p)>>16;
    if(!n||n>4||bytes<8+long(32*n)||ddBasWord46(p+4))return false;
    float previous=0.f;
    for(unsigned i=0;i<n;++i){
        auto &e=i?b.extra[i-1]:b.animation.mSounds[0];
        p+=i?32:8;
        unsigned id=ddBasWord46(p);
        if((id>>16)!=3||ddBasWord46(p+16)!=0)return false;
        e.mSoundId.mId.mFullId=id;
        auto val=[&](unsigned k){unsigned word=ddBasWord46(p+k);float v;__builtin_memcpy(&v,&word,4);return v;};
        e._04=val(4);e._08=val(8);e.mPitch=val(12);e.mFlags=0;
        if(!(e._04>=previous&&e._04<b.length&&e._08==0.f&&e.mPitch==1.f))return false;
        previous=e._04;__builtin_memcpy(&e._14,p+20,12);
    }
    b.animation.mControl=nullptr;b.animation.mNumSounds=n;
    return true;
}
static void ddBindBurn46(DriverModel *d){
    auto &r=rig(d);
    unsigned slot=unsigned(r.kart->mKartNum)*2+unsigned(r.seat);
    if(slot>=16)return;
    auto &b=burnBas46[slot];
    b.owner=nullptr;b.playing=false;b.frame=0;
    if(!r.clips[17]||!ResMgr::getArchive(ResMgr::mcArcARAM))return;
    int length=r.clips[17]->getFrameMax();if(length<=0)return;
    b.length=length;
    char name[96];
    snprintf(name,sizeof name,"/DriverAnm/%s/b_fire.bas",DriverLoader::getDriverName(r.index));
    auto *p=static_cast<const u8*>(ResMgr::getPtr(ResMgr::mcArcARAM,name));
    if(p&&ddBasDecode46(b,p,ResMgr::getResSize(ResMgr::mcArcARAM,p)))b.owner=d;
}
static void ddStepBurn46(DriverModel *d,bool burning){
    auto &r=rig(d);
    unsigned slot=unsigned(r.kart->mKartNum)*2+unsigned(r.seat);
    if(slot>=16)return;
    auto &b=burnBas46[slot];if(b.owner!=d||(!burning&&!b.playing))return;
    auto *s=d->getGameAudioCharacterSoundMgr();
    if(!s||!s->mAnimator||!s->mStarter||!s->mSoundPos)return;
    if(!burning){
        s->mAnimator->startAnimation(nullptr,false,0.f,0.f);
        b.playing=false;return;
    }
    if(ddDriverFrozen(d))return;
    auto *kart=s->getKartSound();if(!kart||kart->mKartType==2||s->mKillSw)return;
    if(!b.playing){
        if(!ddAuthoredSeReady()||!ddUseAuthoredVoiceBank(1))return;
        // PAL 801B9784..801B97A8 and 801BCD20..801BCD30.
        s->mStarter->ddPlayer46(kart->mPlayerIndex);
        s->mAnimator->startAnimation(&b.animation,false,0.f,float(b.length));
        b.playing=true;b.frame=0;
    }
    s->frameWork(float(b.frame),0.f);
    if(++b.frame>=b.length)b.frame=0;
}
}
// B55. PAL StartFire selects the passenger BAS during spin, before
// MovingSpinClear commits the 90-step timer. The clock survives that handoff.
static __attribute__((noinline)) void ddBurnAudio55(KartBody *body,u64 request){
    auto *damage=body->getDamage();
    auto *rear=body->mDriverModels[0];
    bool play=damage && damage->burnActive();
    if(damage && damage->mFlags==0x80 && !(request&((u64(8)<<32)|0xa0001u))){
        // A repeated SetBurnAnime while already on fire need not raise
        // StartFire again. Only the same passenger can retain that clock.
        auto &r=rig(rear);
        unsigned slot=unsigned(r.kart->mKartNum)*2+unsigned(r.seat);
        play=(request&0x40000000u) || (slot<16 && burnBas46[slot].owner==rear && burnBas46[slot].playing);
    }
    ddStepBurn46(rear,play);
    ddStepBurn46(body->mDriverModels[1],false);
}
// J123: ddHBegin supports both directions of each PAL waiting pair.
// Rejoin a missing rear bank at a real idle boundary, never based on
// repeated frames. Steering, held poses and a culled model can be static.
static inline bool ddRearIdle123(int state){
    return state==2 || state==4 || state==0x4e || state==0x50;
}
// DoAnime sends the pilot queue separately AFTER applyDriverCommands.
// A pilot-only request must not detach the passenger's original clocks
// or suppress the command copy into its frame bank on a selected action.
static inline bool ddRearCommand123(u64 main,u64 secondary,bool normalStart){
    if(!secondary||(secondary&~u64(0x60002)))return false;
    const u64 q=main&~u64((main&0x100)?0x1800010c:0x18000000);
    const u64 shot=main&~u64(0x18000100);
    return normalStart||q==0x200||q==0x400||ddAirSelect58(main)||
           shot==2||shot==((u64(0x20)<<32)|2)||shot==((u64(0x40)<<32)|2);
}

// Preserve the last 1024 command transitions. No file I/O from the game loop.
struct DDAction125 {
    unsigned tick,carLo,carHi,cmdLo,cmdHi,damageLo,damageHi;
    unsigned char rear,shown,pilot,pilotShown,seat,item,flags,request;
    unsigned char use,other,swapping,clip;
};
static_assert(sizeof(DDAction125)==40,"trace ABI");
static DDAction125 ddActions125[1024];
static unsigned ddCount125;
static bool ddTrace125;
extern "C" void ddStart125(int enable){driftN143=driftUntil143=0;countDrag135=0;enabledDrag135=enable!=0;launch126[0]=launch126[1]={};watch125[0]=watch125[1]={};caught125[0]=caught125[1]=0;ddCount125=0;ddTrace125=enable!=0;}
extern "C" void ddWrite125(const unsigned*,const void*,unsigned,const void*,unsigned,int);
extern "C" void ddEnd125(unsigned course,int ta){saveDrift143(course,ta);saveDrag135(course,ta);
    ddTrace125=false;
    if(!ddCount125)return;
    unsigned size=ddCount125>1024?1024:ddCount125;
    unsigned start=(ddCount125-size)&1023u,first=1024-start;if(first>size)first=size;
    unsigned hdr[]={0x35324144,course,size,ddCount125};
    ddWrite125(hdr,ddActions125+start,first,ddActions125,size-first,ta);
}
extern "C" void ddObserve125(KartBody *b,int edge,int blocked,int automatic){
    if(!ddTrace125||!b||b->mMynum||!b->mDriverModels[0]||!b->mDriverModels[1])return;
    auto c=GetKartCtrl();auto race=RCMGetManager();
    if(!c||!race)return;
    auto a=c->getKartAnime(0);if(!a)return;
    auto rear=b->mDriverModels[0],pilot=b->mDriverModels[1];
    auto &r=rig(rear);auto &p=rig(pilot);
    if(unsigned(r.seat)>1)return;
    DDAction125 v={};
    v.tick=race->getRaceFrame();v.carLo=b->mCarStatus;v.carHi=b->mCarStatus>>32;
    v.cmdLo=a->mFlags;v.cmdHi=a->mFlags>>32;
    v.damageLo=a->mDamageFlags;v.damageHi=a->mDamageFlags>>32;
    v.rear=ddstate::get(rear,0xa8);v.pilot=ddstate::get(pilot,0xa8);
    v.shown=r.pose&&r.pose->active&&r.pose->valid?r.pose->published:255;
    v.pilotShown=p.pose&&p.pose->active&&p.pose->valid?p.pose->published:255;
    v.seat=r.seat;v.item=255;
    if(auto im=GetItemObjMgr())if(auto obj=im->getKartEquipItem(0,r.seat))v.item=obj->getKind();
    v.flags=(r.pose&&r.pose->active?1:0)|(ddDriverFrozen(rear)?2:0)|(ddDriverFrozen(pilot)?4:0)|
        (ddDriverPose::rd<u8>(ddDriverPose::p32(rear)+0xb8)?8:0);
    if(caught125[0]||caught125[1]){
        v.flags|=(caught125[0]?16:0)|(caught125[1]?32:0);
        caught125[0]=caught125[1]=0;
    }
    v.request=(edge?1:0)|(blocked?2:0)|(automatic?4:0);
    v.use=b->_57c;v.other=b->_580;v.swapping=(r.swap?1:0)|(p.swap?2:0);v.clip=r.currentClip;
    if(ddCount125&&!edge&&!(v.flags&48)){
        auto &prev=ddActions125[(ddCount125-1)&1023u];
        if(v.tick-prev.tick<30&&!__builtin_memcmp(&v.carLo,&prev.carLo,sizeof(v)-4))return;
    }
    ddActions125[ddCount125++&1023u]=v;
}

#include "Kaneshige/KartMtx.h"
extern bool ddRear163,ddModern163;
extern "C" int ddM1X,ddM1Y,ddM1HalfW,ddM1HalfH;
extern "C" bool ddMirrorM1(int);
extern "C" bool ddTrackM1(bool open,bool hud){
    static DriverModel *last;
    static float sx,sy;
    static unsigned prevTick,progress;
    static bool alreadyRear,closing;
    // Both release and loss of the rear pose wind down the same CRT.
    if(!hud||(!open&&(!last||!ddMirrorM1(4)))){
        last=nullptr;return false;
    }
    auto race=RCMGetManager();auto cam=race->getCamera(0);
    auto d=GetKartCtrl()->getKartBody(0)->mDriverModels[0];
    // Hold the screen anchor through a hit rather than follow the tumble.
    bool pin=!open&&(ddRear163||!ddMirrorM1(2));
    auto m=(pin||ddFull224)?nullptr:d->getModel();float tx=pin?sx:238.f,ty=pin?sy:(ddFull224?58.f:53.f);
    if(m&&m->mMtxBuffer&&m->getModelData()){
        auto md=m->getModelData();auto names=md->getJointName();
        int head=names?names->getIndex("face_1"):-1;
        if(head<0&&names&&names->getIndex("king_teresa_all_root")>=0)head=names->getIndex("spin");
        const auto &a=(head>=0&&head<md->getJointNum())?m->getAnmMtx(head):m->getBaseTRMtx();
        auto v=cam->GetMtx();Mtx44 projection;
        KartMtxPerspective(projection,cam->GetFovy(),cam->GetAspect(),cam->GetNear(),cam->GetFar(),race->isMirror());
        auto axis=[&](int k){return v[k][0]*a[0][3]+v[k][1]*a[1][3]+v[k][2]*a[2][3]+v[k][3];};
        float depth=-axis(2);
        if(depth>1.f){
            float x=200.f+200.f*projection[0][0]*axis(0)/depth;
            float y=120.f-120.f*projection[1][1]*axis(1)/depth;
            if(__builtin_isfinite(x)&&__builtin_isfinite(y)){
                // Keep actual projected head motion instead of pinning at the edge.
                // A damped shoulder still permits 22 pixels of the scene to leave.
                float shake232=x+51.f;
                tx=shake232<=266.f?shake232:266.f+(shake232-266.f)*.45f;
                ty=y-75.f;
            }
        }
    }
    tx=tx<202.f?202.f:tx>278.f?278.f:tx;
    ty=ty<35.f?35.f:ty>89.f?89.f:ty;
    const unsigned tick=race->getRaceFrame();
    unsigned dt=tick-prevTick;
    if(last!=d||dt>6){
        if(!open){last=nullptr;return false;}
        int state=ddstate::get(d,0xa8);
        alreadyRear=state!=7&&state!=0x68;
        progress=0;
    }else if(open){
        if(closing)alreadyRear=true;
        progress+=dt*(alreadyRear?7:3);
        if(progress>42)progress=42;
    }else if(dt){
        if(!progress){last=nullptr;return false;}
        progress=progress>dt*5?progress-dt*5:0;
    }
    closing=!open;
    prevTick=tick;
    unsigned t=(progress+1)/3;
    // Hold a tiny point for two simulation ticks, then open horizontally
    // and vertically. A repeated draw cannot advance the animation.
    static const unsigned char halfW[]={2,2,9,27,51,69,76};
    static const unsigned char halfH[]={2,6,14,26,37,47,54,57};
    ddM1HalfW=t<7?halfW[t]:76;
    ddM1HalfH=t<7?2:t<15?halfH[t-7]:57;
    if(last!=d){sx=tx;sy=ty;last=d;}
    else{sx+=.45f*(tx-sx);sy+=.45f*(ty-sy);}
    ddM1X=int(sx+.5f);ddM1Y=int(sy+.5f);return true;
}
extern "C" { DriverModel *ddRearTurningM1=nullptr; }
extern "C" bool ddMirrorM1(int requireShown){
    auto race=RCMGetManager();
    if(!ddModern163||(!ddRear163&&requireShown!=2&&requireShown!=4)||!race||race->getRacePhase()!=PHASE_RUNNING||
       !race->isAbleStart()||race->getCameraNumber()!=1||race->isReplayMode()||
       race->isWaitDemoMode()||PauseManager::tstPause()||!GetKartCtrl())return false;
    auto b=GetKartCtrl()->getKartBody(0);
    if(!b||!b->mDriverModels[0]||!b->mDriverModels[1])return false;
    // A live scene can finish drawing a closing CRT even if a hit
    // revoked the passenger pose. Never use this mode for activation.
    if(requireShown==4)return true;
    if(requireShown!=2 && finished311(race))return false;
    if(ddCannonM1(b))return false;
    if((b->mCarStatus&0x80)||
       (b->getDamage()&&(b->getDamage()->mFlags&0x178)))return false;
    auto d=b->mDriverModels[0];auto &r=rig(d);
    if(r.swap||rig(b->mDriverModels[1]).swap||r.damaged||ddDriverFrozen(d)||
       ddstate::get(d,0xdc)||unsigned(r.seat)>1||GetKartCtrl()->CheckChange(0))return false;
    auto hip=ddHipInspect(0,r.seat);
    if((hip&&(hip[0x70]&6))||(r.pose&&r.pose->exchange))return false;
    int state=ddstate::get(d,0xa8);
    // The passenger can enter a rear clip before publishing the new
    // pose bank. Airborne changes and LOD replay can skip the neck callback.
    if(requireShown==3)return ddstate::facingBack(state)||
        (state==0x1d&&ddRearTurningM1==d);
    if(requireShown!=1)return true;
    if(!r.pose||!r.pose->active||!r.pose->valid)return false;
    return ddstate::facingBack(state)&&ddstate::facingBack(r.pose->published);
}

// Suppress alternate targets from the button edge, including the turn.
// Keep the authored turn until the face has cleared the shoulder.
extern "C" int ddRearGazeM1(DriverModel*d,unsigned shown){
    if(!ddModern163||!ddRear163||!GetKartCtrl())return 0;
    auto b=GetKartCtrl()->getKartBody(0);
    if(!b||d!=b->mDriverModels[0]||!ddMirrorM1(0))return 0;
    if(shown==7||shown==8||shown==0x68||shown==0x69)return 1;
    return (ddMirrorM1(1)||ddstate::facingBack(shown)||shown==0x1d||shown==0x5a)?2:1;
}
// Work in kart space before the limb callbacks. Do not change the
// original turn clock, joint rotations or either handle target.
extern "C" { DriverModel *ddShiftOwnerM1=nullptr; float ddShiftM1[3]; }
// For large riders the head sweeps across the kart even while the
// pelvis is nearly still. Track its uncorrected kart-space path.
static struct ReturnPointM1 {
    DriverModel *owner;
    unsigned tick;
    float x,velocity,start,bias;
    bool moving;
} carryM1;
extern "C" void ddReturnPointM1(DriverModel*d,J3DModel*m,float*face,unsigned tick){
    auto &p=carryM1;
    if(p.owner!=d)return;
    auto &base=m->getBaseTRMtx();
    float x=0.f;
    for(int i=0;i<3;i++)x+=base[i][0]*(face[i*4+3]-base[i][3]);
    x-=p.bias;
    p.velocity=tick-p.tick==1?x-p.x:0.f;
    p.x=x;p.tick=tick;
    if(!p.moving)p.start=x;
}
extern "C" bool ddDriftReturnM1(DriverModel*d,unsigned shown,float*m){
    if(ddShiftOwnerM1==d)ddShiftOwnerM1=nullptr;
    auto &p=carryM1;
    static DriverModel *owner;
    static unsigned last,age,pressed;
    static float side,height;
    auto c=GetKartCtrl();auto b=c?c->getKartBody(0):nullptr;
    if(!b||b->mDriverModels[0]!=d)return false;
    bool bank=(shown>=0x37&&shown<=0x3c)||shown==0x8a||shown==0x8b||shown==0x73||shown==0x74;
    bool returning=shown==0x69||shown==8;
    if((!bank&&!returning)||!ddMirrorM1(2)){owner=nullptr;p.owner=nullptr;return false;}
    unsigned now=RCMGetManager()->getRaceFrame();
    if(owner!=d||now-last>1)owner=nullptr;
    last=now;
    if(!owner&&(!bank||!ddRear163))return false;
    auto &base=d->getModel()->getBaseTRMtx();
    float x=0.f,y=0.f;
    for(int i=0;i<3;i++){
        float v=m[4*i+3]-base[i][3];
        x+=base[i][0]*v;y+=base[i][1]*v;
    }
    if(bank){
        if(ddRear163)pressed=now;
        if(!ddRear163&&(age||now-pressed>3)){owner=nullptr;return false;}
        if(riderClass170[rig(d).index]==2){
            if(p.owner!=d||p.moving||now-p.tick>1)p=ReturnPointM1{};
            p.owner=d;p.bias=0.f;
        }else p.owner=nullptr;
        owner=d;side=x;height=y;age=0;return false;
    }
    if(ddRear163||age>=27){owner=nullptr;return false;}
    // The outgoing drift track fades in ten ticks, while the shoulders
    // rotate around tick 16. Ease the lateral bias out through landing.
    float t=age<8?0.f:float(age-8)/19.f;
    ++age;
    float keep=1.f-t*t*(3.f-2.f*t);
    float dx=(side-x)*.82f*keep;
    if(p.owner==d&&now-p.tick==1){
        p.moving=true;
        float f=age<25?float(age-1)/24.f:1.f;
        float target=p.start*(1.f-.55f*f*f*(3.f-2.f*f));
        float residual=target-(p.x+.7f*p.velocity);
        p.bias=.38f*p.bias+.62f*.75f*keep*residual;
        if(p.bias>30.f)p.bias=30.f;
        if(p.bias< -30.f)p.bias=-30.f;
        dx+=p.bias;
    }else p.owner=nullptr;
    float rise=y-height;
    float dy=rise>0.f?-.56f*rise*rise/(rise+5.f):0.f;
    if(age>21)dy*=float(28-age)/7.f;
    ddShiftOwnerM1=d;
    for(int i=0;i<3;i++){
        ddShiftM1[i]=base[i][0]*dx+base[i][1]*dy;
        m[4*i+3]+=ddShiftM1[i];
    }
    return true;
}
extern "C" int ddBattle;
void KartAnime::DoAnime(int k){
    auto body=GetKartCtrl()->getKartBody(k);
    if(!body||!body->mDriverModels[0]||!body->mDriverModels[1])return;
    auto left=body->mDriverModels[0],right=body->mDriverModels[1];
    if(!k&&(rig(left).podium256||rig(right).podium256))return;
    // A queued heading outranks cannon launch. Retire only the
    // synthetic passenger heading before taking the command snapshot.
    if(!k&&(mFlags&(u64(2)<<32))&&ddMirrorOnlyM1(body)){
        // The synthetic direction bits must not outrank the original goal request.
        mFlags&=~u64(0xc);
        requestedM1=nullptr;
    }
    if(!k&&(ddCannonM1(body)||(mFlags&0x01800000u))&&ddMirrorOnlyM1(body))
        mFlags&=~u64(0xc);
    // 802B92C8..9420: exchange/high8, damage/burn/recovery/highest flag
    // pre-empt the restricted-while-damaged mask. In particular the
    // original cancels a true incoming 0x20 at real TT/GP boundaries,
    // it must not abort the original frame bank of a dragging passenger.
    constexpr u64 prio=(u64(8)<<32)|u64(0xc01e0001);
    constexpr u64 keep=(u64(0xffffff1d)<<32)|u64(0xd85e2181);
    if(((mFlags&~keep)||(mDamageFlags&2))&&!(mFlags&prio)&&!(body->mCarStatus&(u64(1)<<32))){
        using namespace ddDriverPose;alignas(16)u8 tmp[256];CPU c{};
        c.r[1]=p32(tmp+sizeof tmp-32);c.r[3]=p32(left);fn_801BF2C8(&c);
        if(c.r[3]){mFlags&=keep;mDamageFlags&=~u64(2);_19[19]=0;}
    }
    // 802BAB74/9C/DC/AC18. Secondary driver queue is committed only
    // *after* primary tandem (or exchange) so the latter sees its input pose.
    const u64 secondary=mDamageFlags,mainRequest=mFlags;
    auto itemManager=GetItemObjMgr();
    // PAL 802B9314..9418: start outranks both recoveries, end follows them.
    // A deferred fire command must not invalidate the winning pose bank.
    const u64 fireBits56=mainRequest&0xc0000000ULL;
    const bool finish56=fireBits56 && !(mainRequest&1) && (mainRequest&(u64(8)<<32));
    const u64 fireCmd56=(!fireBits56 || (mainRequest&((u64(8)<<32)|0xa0001u)))?0:
        (fireBits56&0x40000000u)?0x40000000ULL:(mainRequest&0x140000u)?0:0x80000000ULL;
    // Persistent side markers left by PAL 802BA73C..A7B4 are not commands.
    const u64 actionable=(mainRequest&~fireBits56&~u64(0x18000000))&~u64((mainRequest&0x100)?0x10c:0x100);
    const bool rearIdle=!(actionable&~u64(0x18402080u));
    // Only for determining the authentic priority/eligible class; do not
    // mutate the game-visible request or lose an unsuppressed heading.
    // Actual normal GP requests: 0x104 is a suppressed low bit when
    // 0x100 is present (PAL 802B9500..953C); class11 (0x4100) dispatches
    // exact rear StartAnimation(0x22) at 802BA238..24C.
    const bool quietStart=(mainRequest==0x104||mainRequest==0x108)&&!secondary;
    const bool normalStart=ddStartDashClass(body,mainRequest)!=0;
    const unsigned selected=ddHeadingOrAppeal(mainRequest);
    // PAL 802B92C8: throw and ordinary damage defer lift/landing.
    // Keep the pending air bit for the following DoAnime pass.
    const bool airPending58=(actionable>>32)==0x20||(actionable>>32)==0x40;
    const bool airDamage58=airPending58&&((u32(actionable)&~2u)==0x20000||(u32(actionable)&~2u)==0x40000);
    const bool equipReq=selected==1||selected==2||(!secondary&&(actionable==2||(airPending58&&u32(actionable)==2)));
    // Match exchange priority in applyDriverCommands. Heading, use
    // and contact can coincide with Z. A separate front command still
    // executes in the normal epilogue on its new owner.
    const bool exchangeReq=(mainRequest&1)&&!rig(left).swap&&!rig(right).swap&&
        !ddDriverFrozen(left)&&!ddDriverFrozen(right)&&!PauseManager::tstPause();
    const bool celebrate=selected==29;
    const bool exactAppeal=selected==34;
    const bool keptExchange=(rig(left).pose&&rig(left).pose->exchange)||(rig(right).pose&&rig(right).pose->exchange);
    const bool heavyReq=(actionable==0x80000||actionable==0x100000)&&!(secondary&~u64(0x60000));
    const bool seatReq=!secondary&&(actionable==0x200||actionable==0x400||ddAirSelect58(mainRequest)||actionable==0x1000);
    // PAL 802B92C8: kart contact loses to normal damage/recovery.
    // Preserve the same two pose banks as for that command alone. The
    // independent pilot queue is dispatched below without modification.
    const u64 damage51=actionable&~u64(0x6000030u);
    const bool hitContact51=(actionable&0x6000030u)&&
        (damage51==0x20000||damage51==0x40000)&&
        (secondary==0||secondary==0x20000||secondary==0x40000)&&
        !(body->mCarStatus&0x80)&&!keptExchange;
    // PAL 802B92C8 picks 15 on 0x40002, also with kart contact.
    // Keep the existing passenger and pilot pose banks through recovery.
    // DoItem owns the release countdown and the original dispatch owns flags.
    const bool recoveryUse53=damage51==0x40002u && !secondary &&
        !(body->mCarStatus&0x80) && !keptExchange;
    // PAL 802B9B60 and 802BA73C. A contact while swapping must not
    // discard the original two animation controllers.
    // PAL 802B92C8: selector 5 wins over every remaining command.
    // Damage was filtered above. actionable already suppresses 4/8 under
    // 0x100 and removes fire, so check the two fire bits separately.
    const bool lightContact117=(actionable&0x30)&&!fireBits56&&
        !(actionable&((u64(8)<<32)|u64(0x261e000f)));
    // J113: both exchange banks can outlive the kart's 0x80 by one tick.
    const bool swapContact63=keptExchange&&(lightContact117||
        ((body->mCarStatus&0x80)&&!(actionable&~u64(0x6000030))))&&!secondary&&
        rig(left).pose&&rig(right).pose&&rig(left).pose->active&&rig(right).pose->active&&
        rig(left).pose->exchange&&rig(right).pose->exchange;
    const bool stagger58=(actionable&0x6000000)&&!(actionable&~u64(0x600003e))&&
        !ddDriverFrozen(left)&&!ddDriverFrozen(right)&&!fireCmd56&&(swapContact63||(!keptExchange&&!(body->mCarStatus&0x80)))&&!rig(left).swap&&!rig(right).swap;
    // PAL 802B9B04 keeps the pose advancing across a repeated state.
    // The existing epilogue consumes or retains the other requests.
    const bool minorContact59=lightContact117&&
        !secondary&&!fireCmd56&&(swapContact63||(!keptExchange&&!(body->mCarStatus&0x80)))&&
        !ddDriverFrozen(left)&&!ddDriverFrozen(right)&&!rig(left).swap&&!rig(right).swap;
    int rank61=0;
    if(actionable==(u64(2)<<32)&&!secondary&&!fireCmd56&&!keptExchange&&
        !(body->mCarStatus&0x80)&&!rig(left).swap&&!rig(right).swap&&
        !ddDriverFrozen(left)&&!ddDriverFrozen(right)&&DriverManager::ptr()){
        auto race61=RCMGetManager();
        if(race61&&race61->mRaceInfo&&unsigned(k)<8&&race61->getKartNumber()==8)
            if(auto checker61=race61->getKartChecker(k))rank61=checker61->getRank();
    }
    // Four-kart battle ends never set the eight-kart GP goal request.
    // Select the two existing result tracks without changing score or rank.
    bool ending263=false;
    if(ddBattle&&!(body->mCarStatus&0x80)&&!keptExchange&&!rig(left).swap&&!rig(right).swap){
        auto r=RCMGetManager();
        if(r&&r->getRacePhase()==PHASE_ENDING&&!r->isReplayMode()&&r->getKartNumber()==4){
            auto ck=r->getKartChecker(k);
            if(ck){
                ending263=true;
                rank61=ck->getRank()==1&&(r->getRaceMode()!=BALLOON_BATTLE||ck->getBalloonNumber()>0)?1:4;
            }
        }
    }
    const bool goal61=rank61>=1&&rank61<=8;
    // The selected primary, rather than equality of the entire message
    // with an isolated event, determines which controller needs a tick.
    // Damage in applyDriverCommands wins even with a heading, lean, crouch,
    // or landing in the same tick. A secondary pilot request is independent.
    const bool reaction125=(mainRequest&0x1e0000ULL)&&
        !(mainRequest&((u64(8)<<32)|1u))&&!fireCmd56;
    bool eligible=(goal61||minorContact59||stagger58||airDamage58||fireCmd56||recoveryUse53||hitContact51||!(actionable&~u64(0x60000))||quietStart||normalStart||equipReq||seatReq||heavyReq||exchangeReq||celebrate||exactAppeal)&&!(secondary&~u64(0x60000))&&(!(body->mCarStatus&0x80)||keptExchange||exchangeReq)&&
        !rig(left).swap&&!rig(right).swap;
    if(ending263)eligible=true;
    for(auto d:body->mDriverModels){
        auto &r=rig(d);
        // The independently queued pilot request at +0x30 must not
        // cancel advancement of the passenger (PAL 802BAB74).
        const bool keepPassenger=d==left&&(fireCmd56||rearIdle||equipReq||celebrate||exactAppeal)&&
            !(secondary&~u64(0x60002))&&!(body->mCarStatus&0x80)&&!r.swap&&!rig(right).swap;
        const bool passengerCmd123=d==left&&ddRearCommand123(mainRequest,secondary,normalStart)&&
            !keptExchange&&!(body->mCarStatus&0x80)&&!r.swap&&!rig(right).swap&&
            !ddDriverFrozen(d)&&!PauseManager::tstPause();
        const bool rear125=d==left&&!keptExchange&&!(body->mCarStatus&0x80)&&
            !r.swap&&!rig(right).swap&&!ddDriverFrozen(d)&&!PauseManager::tstPause();
        const bool interrupted125=rear125&&ddRearTrack125(ddDriverPose::rd<int>(ddDriverPose::p32(d)+0xa8));
        const bool carry125=rear125&&(reaction125||interrupted125);
        // A real pilot reaction has its own command queue. Continue it
        // through unrelated requests from the passenger.
        const int pilotState125=d==right?ddDriverPose::rd<int>(ddDriverPose::p32(d)+0xa8):-1;
        const bool pilotHit125=pilotState125==0x76||pilotState125==0x78;
        const bool pilot125=d==right&&((secondary&0x60002)||pilotHit125)&&!keptExchange&&
            !(body->mCarStatus&0x80)&&!r.swap&&!rig(left).swap&&!ddDriverFrozen(d)&&!PauseManager::tstPause();
        if(!exchangeReq&&!eligible&&!keepPassenger&&!passengerCmd123&&!carry125&&!pilot125){if(r.pose)r.pose->active=r.pose->valid=false;continue;}
        bool trigger=(d==right?secondary:mainRequest)&0x20000;
        const int before=ddDriverPose::rd<int>(ddDriverPose::p32(d)+0xa8);
        const bool ordinary=(d==left)&&!secondary&&!actionable&&
                            (before==1||before==3||before==0x20||before==0x4d||before==0x4f||
                             (ddRearIdle123(before)&&(!r.pose||!r.pose->active)&&
                              !keptExchange&&!(body->mCarStatus&0x80)&&
                              !ddDriverFrozen(d)&&!PauseManager::tstPause()));
        const bool enteringEquip=itemManager&&itemManager->getKartEquipItem(k,r.seat)&&!ddDriverPose::rd<u8>(ddDriverPose::p32(d)+0xb8);
        if(carry125||pilot125||passengerCmd123||goal61||minorContact59||stagger58||fireCmd56||(normalStart&&d==left)||trigger||ordinary||equipReq||seatReq||heavyReq||exchangeReq||enteringEquip||celebrate||exactAppeal){
            // The added cold-join states belong only to an eligible rear
            // actor. Do not revive an interrupted bank on pause or exchange.
            // The GP start-run request can leave the passenger in 0x21 or
            // 0x5d without a live bank. Join *before* StartAnimation, while
            // the previous state is still available to the PAL transition.
            // Joining at 0x22 seeds a completed handoff without its clock.
            const bool launch130=rear125&&normalStart&&ddPush126(before)&&
                                 (mainRequest&0x1c000u);
            if(ending263||exchangeReq||carry125||!ddRearTrack125(before))
                ddHBegin(d,exchangeReq||(pilot125&&pilotHit125)||launch130);
        }
        if(r.pose){if(exchangeReq)r.pose->exchange=true;else if(!(body->mCarStatus&0x80))r.pose->exchange=false;}
        if(r.pose&&r.pose->active){r.pose->cmd=r.pose->cmd||(carry125&&reaction125)||pilot125||passengerCmd123||celebrate||exchangeReq||((d==right?secondary:mainRequest)&0x60000)||((minorContact59||stagger58||fireCmd56||normalStart||seatReq||equipReq||heavyReq||exactAppeal)&&d==left);r.pose->owed=true;r.pose->gotControls=true;}
    }
    if(goal61&&rig(left).pose&&rig(left).pose->active&&rig(right).pose&&rig(right).pose->active){
        DoDriveAnime(k);ddSyncEquipment(*this,body,k);
        // PAL 802BA91C / 801BE940. Repeated requests leave both clocks alone.
        auto finish61=[](DriverModel* d,int next){
            using namespace ddDriverPose;
            if(goalState61(rd<int>(p32(d)+0xa8)))return;
            call<fn_801B6EDC>(d,next);
            if(rd<int>(p32(d)+0xa8)!=next)return;
            wr(p32(d)+0xc2,s16(1));
            if(auto h=rig(d).pose)h->cmd=true;
        };
        finish61(left,rank61==1?128:rank61<=3?132:134);
        finish61(right,rank61<=3?130:133);
        mFlags&=~(u64(2)<<32);
    }else if(minorContact59){
        DoDriveAnime(k);ddSyncEquipment(*this,body,k);
        const bool right59=(mFlags&0x10)!=0;
        const bool held59=ddDriverPose::rd<u8>(ddDriverPose::p32(left)+0xb8)!=0;
        // GM4P01 802B9B60 / 802B9C38: 801BEE30 includes 801BEE7C.
        // Its leaves test only rear+0xa8: 5..8, 96..105, 121..122.
        const u32 state67=ddDriverPose::rd<u32>(ddDriverPose::p32(left)+0xa8);
        const bool moveGuard67=state67-5u<4u || state67-96u<10u || state67-121u<2u;
        if(!moveGuard67)ddDriverPose::call<ddDriverPose::fn_801B6EDC>(left,ddstate::facingBack(state67)?144+right59:140+2*right59+held59);
    }else if(stagger58){
        // DoGetAnime may consume both requests when leaving a sustained lean.
        DoDriveAnime(k);ddSyncEquipment(*this,body,k);
        if(mFlags&0x6000000){
            const bool left58=(mFlags&0x2000000)!=0;
            ddDriverPose::call<ddDriverPose::fn_801B6EDC>(left,left58?108:109);
            mFlags|=left58?0x8000000:0x10000000;
        }
    }else if(fireCmd56){
        // 802BA86C..A8E0: select the current passenger, use IsBack, and
        // consume just the dispatched bit even if StartAnimation rejects it.
        DoDriveAnime(k);ddSyncEquipment(*this,body,k);
        using namespace ddDriverPose;
        CPU c{};c.r[3]=p32(left);fn_801BF19C(&c);
        call<fn_801B6EDC>(left,(fireCmd56==0x40000000ULL?123:111)+(c.r[3]!=0));
        mFlags&=~fireCmd56;
    }else if(ddDriverFrozen(left)||ddDriverFrozen(right)){
        // Kart command flags may still be consumed by the simulation; the
        // frozen model must not advance its clip, swap cursor, or pose.
        Rig a=rig(left),b=rig(right);applyDriverCommands(*this,body,k);
        if(ddDriverFrozen(left))rig(left)=a;
        if(ddDriverFrozen(right))rig(right)=b;
    }else applyDriverCommands(*this,body,k);
    auto f=body->mDriverModels[1];
    if(secondary&2){
        int kind=0,rev=0;
        __builtin_memcpy(&kind,_38+4,4);__builtin_memcpy(&rev,_38+8,4);
        ddDriverPose::damageCall<ddDriverPose::fn_801BE120>(f,kind,rev);
    }else if(secondary&0x20000)ddDriverPose::call<ddDriverPose::fn_801BE8F8>(f,0);
    else if(secondary&0x40000)ddDriverPose::call<ddDriverPose::fn_801BE91C>(f,0);
    // GM4P01 802BAC50..802BACA0: both selector bytes are reset and
    // only the game's explicit persistent bits survive, AFTER both roles.
    // An Init request 0x104 still selects class zero, then becomes 0x100.
    mType=0;
    if(finish56)mFlags=0; // 802BA9FC..AA00 discards the entire primary queue.
    mFlags&=0xffffff79d85e2180ULL;
    mDamageFlags&=0xfffffffffff9fffdULL;
    _19[19]=0;
    for(auto model:body->mDriverModels)sampleDriverPose(rig(model),body);
    // Drive sound events on the 60 Hz logic clock. No draw/LOD callback.
    ddBurnAudio55(body,mainRequest);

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
    // PAL 801BF86C uses the previous model action even when the
    // ordinary pose controller changed it without going through changeState.
    if(!d||s<0x6f||s>0x74)return danger(s);
    int previous;
    __builtin_memcpy(&previous,reinterpret_cast<const unsigned char*>(d)+0x4fc,4);
    return danger(previous);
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

f32 DriverDataChild::mDriverDataDefault[20][95]={{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+5f,-0x1.a000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.0000000000000p+3f,-0x1.3000000000000p+6f,-0x1.7000000000000p+4f,-0x1.4000000000000p+2f,-0x1.c000000000000p+5f,-0x1.1000000000000p+4f,-0x1.c000000000000p+5f,-0x1.c000000000000p+2f,-0x1.c000000000000p+2f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.e000000000000p+4f,-0x1.a000000000000p+3f,-0x1.b000000000000p+4f,-0x1.2000000000000p+3f,-0x1.b000000000000p+4f,-0x1.2000000000000p+3f,-0x1.3000000000000p+5f,-0x1.8000000000000p+3f,-0x1.e000000000000p+5f,-0x1.c000000000000p+3f,-0x1.d000000000000p+5f,-0x1.b000000000000p+4f,-0x1.2400000000000p+6f,-0x1.0000000000000p+0f,-0x1.6800000000000p+6f,0x1.c000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,-0x1.0000000000000p+1f,-0x1.2000000000000p+4f,0x1.4000000000000p+4f,-0x1.5000000000000p+4f,0x1.9000000000000p+4f,-0x1.0800000000000p+5f,0x1.b000000000000p+4f,-0x1.7000000000000p+4f,0x1.6000000000000p+4f,-0x1.7000000000000p+4f,0x1.5800000000000p+5f,-0x1.d000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7800000000000p+5f,-0x1.0c00000000000p+6f,0x1.4800000000000p+5f,-0x1.f000000000000p+5f,0x0.0p+0f,-0x1.0400000000000p+6f,0x1.4000000000000p+5f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.19999a0000000p-1f,0x1.0000000000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+3f,0x1.f000000000000p+4f,0x1.9000000000000p+3f,0x0.0p+0f},{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+5f,-0x1.a000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.0000000000000p+3f,-0x1.3000000000000p+6f,-0x1.7000000000000p+4f,-0x1.4000000000000p+2f,-0x1.c000000000000p+5f,-0x1.1000000000000p+4f,-0x1.c000000000000p+5f,-0x1.c000000000000p+2f,-0x1.c000000000000p+2f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.e000000000000p+4f,-0x1.a000000000000p+3f,-0x1.b000000000000p+4f,-0x1.2000000000000p+3f,-0x1.b000000000000p+4f,-0x1.2000000000000p+3f,-0x1.3000000000000p+5f,-0x1.8000000000000p+3f,-0x1.e000000000000p+5f,-0x1.c000000000000p+3f,-0x1.d000000000000p+5f,-0x1.b000000000000p+4f,-0x1.2400000000000p+6f,-0x1.0000000000000p+0f,-0x1.6800000000000p+6f,0x1.c000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,-0x1.0000000000000p+1f,-0x1.2000000000000p+4f,0x1.4000000000000p+4f,-0x1.5000000000000p+4f,0x1.9000000000000p+4f,-0x1.0800000000000p+5f,0x1.b000000000000p+4f,-0x1.7000000000000p+4f,0x1.6000000000000p+4f,-0x1.7000000000000p+4f,0x1.5800000000000p+5f,-0x1.d000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7800000000000p+5f,-0x1.0c00000000000p+6f,0x1.4800000000000p+5f,-0x1.f000000000000p+5f,0x0.0p+0f,-0x1.0400000000000p+6f,0x1.4000000000000p+5f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.19999a0000000p-1f,0x1.0000000000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+3f,0x1.f000000000000p+4f,0x1.9000000000000p+3f,0x0.0p+0f},{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.5000000000000p+4f,-0x1.4000000000000p+2f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+5f,-0x1.c000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.0000000000000p+3f,-0x1.4000000000000p+6f,-0x1.7000000000000p+4f,-0x1.e000000000000p+3f,-0x1.e800000000000p+5f,-0x1.7000000000000p+4f,-0x1.c000000000000p+5f,-0x1.4000000000000p+3f,-0x1.c000000000000p+2f,-0x1.c000000000000p+4f,-0x1.2000000000000p+3f,-0x1.1000000000000p+5f,-0x1.a000000000000p+3f,-0x1.1000000000000p+5f,-0x1.0000000000000p+3f,-0x1.1800000000000p+5f,-0x1.2000000000000p+3f,-0x1.0800000000000p+5f,-0x1.8000000000000p+3f,-0x1.1000000000000p+6f,-0x1.a000000000000p+3f,-0x1.2000000000000p+6f,-0x1.b000000000000p+4f,-0x1.5c00000000000p+6f,-0x1.0000000000000p+0f,-0x1.3800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+2f,-0x1.9000000000000p+4f,0x1.8000000000000p+4f,-0x1.9000000000000p+4f,0x1.4000000000000p+4f,-0x1.e000000000000p+4f,0x1.8000000000000p+4f,-0x1.9000000000000p+4f,0x1.8000000000000p+3f,-0x1.1800000000000p+5f,0x1.6000000000000p+5f,-0x1.0400000000000p+6f,0x1.6000000000000p+5f,-0x1.e000000000000p+5f,0x1.7800000000000p+5f,-0x1.1000000000000p+6f,0x1.6800000000000p+5f,-0x1.1000000000000p+6f,0x1.6000000000000p+5f,-0x1.c000000000000p+5f,0x0.0p+0f,-0x1.0400000000000p+6f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.3333340000000p-1f,0x1.3333340000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+3f,0x1.a800000000000p+5f,0x1.4000000000000p+4f,0x0.0p+0f},{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.5000000000000p+4f,-0x1.4000000000000p+2f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+5f,-0x1.c000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.0000000000000p+3f,-0x1.4000000000000p+6f,-0x1.7000000000000p+4f,-0x1.e000000000000p+3f,-0x1.e800000000000p+5f,-0x1.7000000000000p+4f,-0x1.c000000000000p+5f,-0x1.4000000000000p+3f,-0x1.c000000000000p+2f,-0x1.c000000000000p+4f,-0x1.2000000000000p+3f,-0x1.1000000000000p+5f,-0x1.a000000000000p+3f,-0x1.1000000000000p+5f,-0x1.0000000000000p+3f,-0x1.1800000000000p+5f,-0x1.2000000000000p+3f,-0x1.0800000000000p+5f,-0x1.8000000000000p+3f,-0x1.1000000000000p+6f,-0x1.a000000000000p+3f,-0x1.2000000000000p+6f,-0x1.b000000000000p+4f,-0x1.5c00000000000p+6f,-0x1.0000000000000p+0f,-0x1.3800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+2f,-0x1.9000000000000p+4f,0x1.8000000000000p+4f,-0x1.9000000000000p+4f,0x1.4000000000000p+4f,-0x1.e000000000000p+4f,0x1.8000000000000p+4f,-0x1.9000000000000p+4f,0x1.8000000000000p+3f,-0x1.1800000000000p+5f,0x1.6000000000000p+5f,-0x1.0400000000000p+6f,0x1.6000000000000p+5f,-0x1.e000000000000p+5f,0x1.7800000000000p+5f,-0x1.1000000000000p+6f,0x1.6800000000000p+5f,-0x1.1000000000000p+6f,0x1.6000000000000p+5f,-0x1.c000000000000p+5f,0x0.0p+0f,-0x1.0400000000000p+6f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.3333340000000p-1f,0x1.3333340000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.b800000000000p+4f,0x1.a800000000000p+5f,0x1.a000000000000p+4f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+3f,-0x1.8000000000000p+2f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,-0x1.c000000000000p+3f,-0x1.3000000000000p+5f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.c000000000000p+2f,-0x1.c000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.8000000000000p+2f,-0x1.c000000000000p+3f,-0x1.1000000000000p+4f,-0x1.2000000000000p+3f,-0x1.0000000000000p+3f,-0x1.4000000000000p+3f,-0x1.0000000000000p+3f,-0x1.a000000000000p+3f,-0x1.6800000000000p+5f,-0x1.e000000000000p+3f,-0x1.c000000000000p+5f,-0x1.d000000000000p+4f,-0x1.0000000000000p+6f,-0x1.0000000000000p+1f,-0x1.c000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+3f,-0x1.b800000000000p+5f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.3333340000000p-1f,0x1.8000000000000p-1f,0x1.3d70a40000000p-1f,0x0.0p+0f,0x0.0p+0f,0x1.0800000000000p+4f,0x1.6800000000000p+5f,-0x1.0000000000000p+1f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+3f,-0x1.8000000000000p+2f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,-0x1.c000000000000p+3f,-0x1.3000000000000p+5f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.c000000000000p+2f,-0x1.c000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.8000000000000p+2f,-0x1.c000000000000p+3f,-0x1.1000000000000p+4f,-0x1.2000000000000p+3f,-0x1.0000000000000p+3f,-0x1.4000000000000p+3f,-0x1.0000000000000p+3f,-0x1.a000000000000p+3f,-0x1.6800000000000p+5f,-0x1.e000000000000p+3f,-0x1.c000000000000p+5f,-0x1.d000000000000p+4f,-0x1.0000000000000p+6f,-0x1.0000000000000p+1f,-0x1.c000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+3f,-0x1.9000000000000p+5f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.3333340000000p-1f,0x1.8000000000000p-1f,0x1.3d70a40000000p-1f,0x0.0p+0f,0x0.0p+0f,0x1.0800000000000p+4f,0x1.6800000000000p+5f,-0x1.0000000000000p+1f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x0.0p+0f,-0x1.9000000000000p+4f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.0000000000000p+3f,-0x1.4000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,-0x1.a000000000000p+3f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,-0x1.2000000000000p+3f,-0x1.8000000000000p+1f,-0x1.8000000000000p+3f,-0x1.1800000000000p+5f,-0x1.c000000000000p+3f,-0x1.2800000000000p+5f,-0x1.b000000000000p+4f,-0x1.d000000000000p+5f,-0x1.0000000000000p+1f,-0x1.2800000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.1800000000000p+6f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.cccccc0000000p-1f,0x1.19999a0000000p+0f,0x1.b333340000000p-1f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+3f,0x1.3000000000000p+5f,0x1.8000000000000p+1f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x0.0p+0f,-0x1.9000000000000p+4f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.0000000000000p+3f,-0x1.4000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,-0x1.a000000000000p+3f,0x0.0p+0f,-0x1.2000000000000p+3f,0x0.0p+0f,-0x1.2000000000000p+3f,-0x1.8000000000000p+1f,-0x1.8000000000000p+3f,-0x1.1800000000000p+5f,-0x1.c000000000000p+3f,-0x1.2800000000000p+5f,-0x1.b000000000000p+4f,-0x1.d000000000000p+5f,-0x1.0000000000000p+1f,-0x1.2800000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.2c00000000000p+6f,0x1.4000000000000p+4f,0x1.c000000000000p+4f,0x1.cccccc0000000p-1f,0x1.19999a0000000p+0f,0x1.b333340000000p-1f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+3f,0x1.3000000000000p+5f,0x1.8000000000000p+1f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,-0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.a000000000000p+3f,-0x1.8000000000000p+3f,-0x1.e000000000000p+3f,-0x1.6000000000000p+4f,-0x1.d000000000000p+4f,-0x1.6000000000000p+4f,-0x1.0000000000000p+1f,-0x1.0000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+3f,-0x1.3400000000000p+6f,0x1.e000000000000p+4f,0x1.4000000000000p+5f,0x1.0000000000000p+0f,0x1.b333340000000p+0f,0x1.b333340000000p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.5000000000000p+5f,0x1.3333340000000p+2f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.8000000000000p+1f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+3f,0x1.c000000000000p+4f,-0x1.2000000000000p+4f,0x1.0000000000000p+4f,-0x1.a000000000000p+3f,0x1.9000000000000p+4f,-0x1.a000000000000p+3f,0x1.c000000000000p+2f,-0x1.1000000000000p+4f,-0x1.e000000000000p+3f,-0x1.2000000000000p+4f,-0x1.4000000000000p+3f,-0x1.0000000000000p+5f,-0x1.0000000000000p+4f,-0x1.4000000000000p+2f,-0x1.c000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.2400000000000p+6f,0x1.e000000000000p+4f,0x1.c000000000000p+4f,0x1.99999a0000000p-1f,0x1.3333340000000p+0f,0x1.cccccc0000000p-1f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+4f,0x1.4000000000000p+5f,-0x1.a000000000000p+2f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.0000000000000p+2f,-0x1.c000000000000p+2f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x0.0p+0f,-0x1.9000000000000p+4f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.c000000000000p+2f,-0x1.f000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.9000000000000p+4f,-0x1.c000000000000p+3f,-0x1.6000000000000p+4f,-0x1.4000000000000p+3f,-0x1.0000000000000p+4f,-0x1.4000000000000p+3f,-0x1.4000000000000p+4f,-0x1.a000000000000p+3f,-0x1.8000000000000p+5f,-0x1.e000000000000p+3f,-0x1.c000000000000p+5f,-0x1.d000000000000p+4f,-0x1.3c00000000000p+6f,-0x1.0000000000000p+1f,-0x1.c800000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.0400000000000p+6f,0x1.9000000000000p+5f,0x1.1800000000000p+5f,0x1.99999a0000000p-1f,0x1.0000000000000p+0f,0x1.e666660000000p-1f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.7800000000000p+5f,0x1.0000000000000p+1f,0x0.0p+0f},{-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.0000000000000p+2f,-0x1.c000000000000p+2f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x0.0p+0f,-0x1.9000000000000p+4f,-0x1.7400000000000p+5f,-0x1.7000000000000p+3f,-0x1.6800000000000p+4f,0x1.399999999999ap+2f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,0x1.e000000000000p+4f,0x1.7000000000000p+4f,-0x1.2000000000000p+4f,0x1.c000000000000p+2f,-0x1.f000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,-0x1.9000000000000p+4f,-0x1.c000000000000p+3f,-0x1.6000000000000p+4f,-0x1.4000000000000p+3f,-0x1.0000000000000p+4f,-0x1.4000000000000p+3f,-0x1.4000000000000p+4f,-0x1.a000000000000p+3f,-0x1.8000000000000p+5f,-0x1.e000000000000p+3f,-0x1.c000000000000p+5f,-0x1.d000000000000p+4f,-0x1.3c00000000000p+6f,-0x1.0000000000000p+1f,-0x1.c800000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+4f,-0x1.1800000000000p+6f,0x1.9000000000000p+5f,0x1.1800000000000p+5f,0x1.99999a0000000p-1f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.a000000000000p+5f,0x1.4ccccc0000000p+0f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,-0x1.4000000000000p+3f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.a000000000000p+3f,-0x1.0000000000000p+3f,-0x1.e000000000000p+3f,-0x1.2000000000000p+4f,-0x1.e000000000000p+4f,-0x1.7000000000000p+4f,-0x1.8000000000000p+1f,-0x1.4000000000000p+3f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+2f,-0x1.b800000000000p+5f,0x1.9000000000000p+4f,0x1.0000000000000p+5f,0x1.8000000000000p+0f,0x1.3333340000000p+0f,0x1.3333340000000p+0f,0x0.0p+0f,0x0.0p+0f,0x1.d000000000000p+4f,0x1.2800000000000p+5f,0x1.c000000000000p+2f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66660000000p+4f,-0x1.1800000000000p+4f,0x1.7c00000000000p+5f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.4000000000000p+3f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66660000000p+4f,-0x1.f800000000000p+5f,0x1.4000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,-0x1.5000000000000p+4f,-0x1.9000000000000p+4f,0x1.7800000000000p+5f,-0x1.f800000000000p+5f,0x1.4000000000000p+5f,-0x1.d000000000000p+5f,0x1.4000000000000p+5f,-0x1.0000000000000p+3f,0x1.e000000000000p+4f,-0x1.4000000000000p+3f,0x1.9000000000000p+4f,-0x1.c000000000000p+3f,0x1.9000000000000p+4f,-0x1.2000000000000p+3f,0x1.9000000000000p+4f,-0x1.6000000000000p+3f,0x1.7000000000000p+4f,-0x1.8000000000000p+3f,0x0.0p+0f,-0x1.e000000000000p+3f,0x0.0p+0f,-0x1.d000000000000p+4f,-0x1.0800000000000p+5f,-0x1.0000000000000p+2f,-0x1.0000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+3f,-0x1.b800000000000p+5f,0x1.9000000000000p+4f,0x1.0000000000000p+5f,0x1.99999a0000000p-1f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+4f,0x1.2800000000000p+5f,0x1.0000000000000p+0f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.2000000000000p+4f,-0x1.4000000000000p+4f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,-0x1.4000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.a000000000000p+3f,-0x1.2000000000000p+3f,-0x1.e000000000000p+3f,-0x1.e000000000000p+3f,-0x1.e000000000000p+4f,-0x1.3000000000000p+5f,-0x1.8000000000000p+1f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+2f,-0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.1800000000000p+5f,0x1.0000000000000p+0f,0x1.cccccc0000000p+0f,0x1.8000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x1.1000000000000p+5f,0x1.e000000000000p+5f,-0x1.c000000000000p+4f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66660000000p+4f,-0x1.1800000000000p+4f,0x1.7c00000000000p+5f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.1000000000000p+4f,-0x1.8000000000000p+2f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66660000000p+4f,-0x1.e800000000000p+5f,0x1.4000000000000p+5f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.8000000000000p+2f,-0x1.9000000000000p+4f,-0x1.8000000000000p+4f,0x1.6800000000000p+5f,-0x1.e800000000000p+5f,0x1.3000000000000p+5f,-0x1.c800000000000p+5f,0x1.5800000000000p+5f,-0x1.0000000000000p+3f,0x1.1800000000000p+5f,-0x1.4000000000000p+3f,0x1.4000000000000p+3f,-0x1.c000000000000p+3f,0x1.1000000000000p+4f,-0x1.4000000000000p+3f,0x1.5000000000000p+4f,-0x1.4000000000000p+3f,0x1.2000000000000p+4f,-0x1.a000000000000p+3f,-0x1.8000000000000p+2f,-0x1.c000000000000p+3f,-0x1.0000000000000p+4f,-0x1.c000000000000p+4f,-0x1.3000000000000p+5f,-0x1.0000000000000p+1f,-0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.e000000000000p+3f,-0x1.b800000000000p+5f,0x1.e000000000000p+4f,0x1.1800000000000p+5f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.e000000000000p+4f,0x1.0000000000000p+2f,0x0.0p+0f},{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.f000000000000p+5f,-0x1.a000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.8000000000000p+2f,-0x1.2c00000000000p+6f,-0x1.8000000000000p+4f,0x1.0000000000000p+2f,-0x1.f000000000000p+5f,-0x1.a000000000000p+3f,-0x1.c800000000000p+5f,-0x1.0000000000000p+2f,-0x1.c000000000000p+2f,-0x1.7000000000000p+4f,-0x1.6000000000000p+3f,-0x1.6000000000000p+4f,-0x1.c000000000000p+3f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.6000000000000p+4f,-0x1.a000000000000p+3f,-0x1.c800000000000p+5f,-0x1.e000000000000p+3f,-0x1.9000000000000p+5f,-0x1.b000000000000p+4f,-0x1.2000000000000p+6f,-0x1.0000000000000p+1f,-0x1.0400000000000p+6f,0x1.c000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,-0x1.0000000000000p+1f,-0x1.2000000000000p+4f,0x1.4000000000000p+4f,-0x1.5000000000000p+4f,0x1.9000000000000p+4f,-0x1.0800000000000p+5f,0x1.b000000000000p+4f,-0x1.7000000000000p+4f,0x1.6000000000000p+4f,-0x1.7000000000000p+4f,0x1.5800000000000p+5f,-0x1.d000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7800000000000p+5f,-0x1.0c00000000000p+6f,0x1.4800000000000p+5f,-0x1.f000000000000p+5f,0x1.4000000000000p+2f,-0x1.1800000000000p+6f,0x1.4000000000000p+5f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.3333340000000p-1f,0x1.0000000000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+3f,0x1.f000000000000p+4f,0x1.4000000000000p+3f,0x0.0p+0f},{0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.75999a0000000p+5f,0x1.0800000000000p+4f,0x1.6800000000000p+4f,-0x1.2ccccc0000000p+2f,0x0.0p+0f,-0x1.2400000000000p+5f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x0.0p+0f,-0x1.1800000000000p+6f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.f000000000000p+5f,-0x1.a000000000000p+3f,0x1.ac00000000000p+5f,0x1.4c00000000000p+5f,0x1.6c00000000000p+5f,-0x1.6e66660000000p+4f,0x1.8000000000000p+2f,-0x1.2c00000000000p+6f,-0x1.8000000000000p+4f,0x1.0000000000000p+2f,-0x1.f000000000000p+5f,-0x1.a000000000000p+3f,-0x1.c800000000000p+5f,-0x1.0000000000000p+2f,-0x1.c000000000000p+2f,-0x1.7000000000000p+4f,-0x1.6000000000000p+3f,-0x1.6000000000000p+4f,-0x1.c000000000000p+3f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.6000000000000p+4f,-0x1.2000000000000p+3f,-0x1.6000000000000p+4f,-0x1.a000000000000p+3f,-0x1.c800000000000p+5f,-0x1.e000000000000p+3f,-0x1.9000000000000p+5f,-0x1.b000000000000p+4f,-0x1.2000000000000p+6f,-0x1.0000000000000p+1f,-0x1.0400000000000p+6f,0x1.c000000000000p+2f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,0x1.0000000000000p+2f,0x0.0p+0f,-0x1.0000000000000p+1f,-0x1.2000000000000p+4f,0x1.4000000000000p+4f,-0x1.5000000000000p+4f,0x1.9000000000000p+4f,-0x1.0800000000000p+5f,0x1.b000000000000p+4f,-0x1.7000000000000p+4f,0x1.6000000000000p+4f,-0x1.7000000000000p+4f,0x1.5800000000000p+5f,-0x1.d000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7000000000000p+5f,-0x1.7000000000000p+5f,0x1.7800000000000p+5f,-0x1.0c00000000000p+6f,0x1.4800000000000p+5f,-0x1.f000000000000p+5f,0x1.4000000000000p+2f,-0x1.1800000000000p+6f,0x1.4000000000000p+5f,0x1.c000000000000p+4f,0x1.0000000000000p-1f,0x1.3333340000000p-1f,0x1.0000000000000p-1f,0x0.0p+0f,0x0.0p+0f,-0x1.8000000000000p+3f,0x1.f000000000000p+4f,0x1.4000000000000p+3f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.6000000000000p+3f,-0x1.1000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.e000000000000p+4f,-0x1.1800000000000p+6f,0x1.e000000000000p+4f,0x1.e000000000000p+5f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x1.0000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x1.3000000000000p+6f,-0x1.91999a0000000p+5f,-0x1.7000000000000p+3f,0x0.0p+0f},{-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,-0x1.c000000000000p+2f,-0x1.9000000000000p+4f,-0x1.7000000000000p+4f,0x1.2000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.ac00000000000p+5f,-0x1.4c00000000000p+5f,-0x1.6c00000000000p+5f,0x1.6e66666666666p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x1.c000000000000p+2f,-0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.a000000000000p+3f,-0x1.e000000000000p+3f,-0x1.e000000000000p+3f,-0x1.e000000000000p+3f,-0x1.d000000000000p+4f,-0x1.e000000000000p+3f,-0x1.0000000000000p+1f,-0x1.9000000000000p+4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,-0x1.5400000000000p+7f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.0000000000000p+0f,0x1.19999a0000000p+0f,0x1.0000000000000p+0f,0x0.0p+0f,0x0.0p+0f,0x1.4000000000000p+3f,0x1.4000000000000p+5f,-0x1.8000000000000p+1f,0x0.0p+0f}};

#include <dolphin/os.h>
// Standalone source candidate, not installed in a release. Input precondition:
// the actor's genuine normal TP state dispatch chose wink, original wink.btp
// is loaded and bound for this instance; caller supplies original shared slot 5.
// Run exactly once per original eligible logical actor update (not per view).
#include "JSystem/J3D/J3DFrameCtrl.h"
#include "JSystem/J3D/J3DAnmTexPattern.h"
#include "Sato/stMath.h"
extern "C" __attribute__((noinline)) void ddFaceNormalWink(J3DFrameCtrl *ctrl, unsigned *idle, J3DAnmTexPattern *wink, stRandom *slot5) {
    ctrl->update();
    // PAL 801C4320..4330: publish the resource time BEFORE deciding on a new blink.
    wink->setFrame(ctrl->getFrame());
    if (ctrl->mRate != 0.0f) { *idle = 0; return; }
    if (++*idle > 5 && slot5->getRandomMax(60) == 0) {
        ctrl->mFrame = static_cast<float>(ctrl->mStartFrame);
        ctrl->mRate = 1.0f;
        ctrl->mState = 0;
    }
}
// For speak (2) or post-selection celebration basic modes (8..13), the
// original update body only advances the selected controller and publishes the
// pattern time. Selection, voice trigger/eligibility, exit/priority and
// per-instance binding are separate required parts; do not install stand-alone.
extern "C" __attribute__((noinline)) void ddFaceBasicExpression(J3DFrameCtrl *ctrl,J3DAnmTexPattern *selected) {
    ctrl->update(); selected->setFrame(ctrl->getFrame());
}
// Apply the authored original track target to *a single high-LOD actor's*
// private queued material state after capture and before ddLoadState; do not
// search names (77 actual tracks retain their sibling's authored name).
extern "C" __attribute__((noinline)) unsigned ddFaceBindLockedPacket(J3DAnmTexPattern *selected,unsigned packetMaterial,unsigned texCount,u16 *packetTex) {
    if(!selected || !packetTex || !selected->mAnmTable || !selected->mUpdateMaterialID)return 0;
    unsigned bound=0;
    for(unsigned i=0;i<selected->mUpdateMaterialNum;i++){
        if(selected->mUpdateMaterialID[i]!=packetMaterial)continue;
        const unsigned unit=*reinterpret_cast<const u8*>(selected->mAnmTable[i].mData[1]);
        if(unit>=8)continue;
        u16 id=0xffff;selected->getTexNo(i,&id);
        if(id>=texCount)continue;
        packetTex[unit]=id;++bound;
    }
    return bound;
}

// Non-installed integration component, scoped to the supplied GM4P01 ABI.
#include <dolphin/os.h>
#include "Kawano/driver.h"
#include "Kawano/driverMgr.h"
#include "Sato/J3DAnmObject.h"
#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DAnmTexPattern.h"
#include "Kaneshige/RaceMgr.h"
#include "Osako/ResMgr.h"
#include <stdio.h>
struct DDFaceTP {
    unsigned char reserved[0x18]{};
    J3DAnmTexPattern *pattern[14]{};
    J3DAnmObjMatTexPattern ctrl[14];
    DriverModel *owner;unsigned idle,mode,index;
};
static_assert(sizeof(DDFaceTP)==0x220 && __builtin_offsetof(DDFaceTP,pattern)==0x18 && __builtin_offsetof(DDFaceTP,ctrl)==0x50 && __builtin_offsetof(DDFaceTP,owner)==0x210 && __builtin_offsetof(DDFaceTP,index)==0x21c);
static const char *const files[]={"wink.btp","a_smile.btp","speak.btp","a_kizetsu.btp","a_damage.btp","b_damage_a.btp","b_damage_b.btp","b_fire.btp","e_1st_b.btp","e_bad_a.btp","e_bad_b1.btp","e_bad_b2.btp","e_good_a.btp","e_good_b.btp"};
static constexpr unsigned char attrs[]={1,1,2,1,1,1,0,1,2,2,1,2,2,2};
static inline DDFaceTP *getTP(DriverModel *actor) {
    DDFaceTP *p=nullptr;if(actor)__builtin_memcpy(&p,(unsigned char*)actor+0x270,4);return p;
}
extern "C" void *ddFaceTPCreate(DriverModel *actor,unsigned id,const char *folder) {
    if(!actor||id>=20)return nullptr;
    folder=DriverLoader::getDriverName(id);if(!folder)return nullptr; // Exact 8035B100, not the unrelated /IK aliases.
    if(auto old=getTP(actor)) return old->owner==actor&&old->index==id?old:nullptr;
    auto f=new DDFaceTP{};if(!f)return nullptr;f->owner=actor;f->index=id;f->idle=f->mode=0;
    __builtin_memcpy((unsigned char*)actor+0x270,&f,4);
    for(auto &c:f->ctrl)c.mAnmBase=nullptr;
    if(id==19)return f; // Original constructor 801C33C8 omits BossPakkun's TP resources.
    // Literal per-character primary-file sequence of 801C35F8. No geometry material-name remap.
    for(int m=13;m>=0;--m){
        char path[80];snprintf(path,sizeof path,"/Driver/%s/%s",folder,files[m]);
        auto data=ResMgr::getPtr(ResMgr::mcArcMRAM,path);if(!data)continue;
        auto raw=J3DAnmLoaderDataBase::load(data,J3DLOADER_UNK_FLAG0);
        if(!raw)continue;
        if(raw->getKind()!=J3DAnmKind_TexPattern){delete raw;continue;}
        f->pattern[m]=static_cast<J3DAnmTexPattern*>(raw);
        __builtin_memcpy(f->reserved+0x14,&raw,4); // descending original registrations; current binding
    }
    for(unsigned m=0;m<14;m++){
        auto &c=f->ctrl[m];
        if(f->pattern[m]){c.setExModel(actor);c.mAnmBase=f->pattern[m];c.initFrameCtrl(f->pattern[m]);c.mFrameCtrl.mAttr=1;}
    }
    for(unsigned m=0;m<14;m++)if(attrs[m]!=1)f->ctrl[m].mFrameCtrl.mAttr=attrs[m];
    return f;
}
extern "C" void ddFaceSetPacket(J3DMatPacket*,void*);
extern "C" void ddFaceTPDestroy(DriverModel *actor){
    auto f=getTP(actor);if(!f||f->owner!=actor)return;
    if(actor->getModel()&&actor->getModelData()){
        auto d=actor->getModelData();for(auto p:f->pattern)if(p&&p->mUpdateMaterialID)
            for(unsigned i=0;i<p->mUpdateMaterialNum;i++)if(p->mUpdateMaterialID[i]<d->getMaterialNum())ddFaceSetPacket(actor->getModel()->getMatPacket(p->mUpdateMaterialID[i]),nullptr);
    }
    DDFaceTP *none=nullptr;__builtin_memcpy((unsigned char*)actor+0x270,&none,4);
    for(auto &p:f->pattern){delete p;p=nullptr;}
    delete f;
}
extern "C" unsigned ddFaceBindLockedPacket(J3DAnmTexPattern*,unsigned,unsigned,u16*);
extern "C" void ddFaceConsumePacket(void *binding,unsigned mat,u16*tex){unsigned n=0;J3DAnmTexPattern *p=nullptr;__builtin_memcpy(&n,binding,4);__builtin_memcpy(&p,(unsigned char*)binding+4,4);if(p)ddFaceBindLockedPacket(p,mat,n,tex);}
extern "C" void ddFaceTPBindHigh(DriverModel *actor){
    auto f=getTP(actor);if(!f||f->index>=19||!actor->getModel()||!actor->getModelData())return;
    auto data=actor->getModelData();if(!data->getTexture())return;
    unsigned cap=data->getTexture()->getNum();__builtin_memcpy(f->reserved+0x10,&cap,4);
    for(auto p:f->pattern)if(p&&p->mUpdateMaterialID){
        for(unsigned i=0;i<p->mUpdateMaterialNum;i++){
            unsigned mi=p->mUpdateMaterialID[i];if(mi<data->getMaterialNum())ddFaceSetPacket(actor->getModel()->getMatPacket(mi),f->reserved+0x10);
        }
    }
}


// Optional, separately verified external scene trigger, GM4P01 8020A928, 8020AEA4..AF28.
#include "Kaneshige/KartLoader.h"
extern "C" unsigned ddFaceOnManagedItemHit(int owner,unsigned physicalSeat,unsigned itemKind,int hitKart){
    if(owner<0||owner>=8||owner==hitKart||physicalSeat>=2||itemKind==5||itemKind==6)return 0;
    auto r=RaceMgr::getCurrentManager();if(!r||owner>=r->getKartNumber())return 0;
    auto loader=r->getKartLoader(owner);if(!loader)return 0;
    auto actor=loader->getExModelDriver(physicalSeat);
    auto f=getTP(actor);if(!f||f->owner!=actor||f->index>=19||!f->pattern[2])return 0;
    auto mgr=DriverManager::ptr();if(!mgr||!reinterpret_cast<const unsigned char*>(mgr)[0x7b8+f->index])return 0;
    f->mode=2;__builtin_memcpy(f->reserved+0x14,&f->pattern[2],4);
    f->ctrl[2].mFrameCtrl.reset(); // no premature pattern publication until actual TP update
    return 1;
}


// Narrow BCA81 signed clock, PAL 801BED84 + 801BC240..C30C, 801CBF20.
// The source sounds come from the user archive; no audio is generated here.
#include <dolphin/os.h>
#include <math.h>
extern "C" float fmaf(float,float,float);
struct DDSpeakingClock {float value;unsigned unused;int ticks,run;float start,end,rate,offset;};
extern "C" __attribute__((noinline)) void ddBoneSpeakStart(DDSpeakingClock*c,int maxFrame){
    if(!c||maxFrame<=0)return;
    c->start=0.f;c->end=1.f;c->rate=60.f/static_cast<float>(maxFrame);c->offset=0.f;
    c->ticks=0;c->run=1; // Original does not zero the previously published phase on start.
}
extern "C" __attribute__((noinline)) int ddBoneSpeakStep(DDSpeakingClock*c,int maxFrame){
    if(!c||maxFrame<=0)return -1;
    int sample=static_cast<int>(fmaf(c->value,static_cast<float>(maxFrame),.5f));
    if(sample==maxFrame)sample=0;
    if(c->run==1)++c->ticks;
    const float time=static_cast<float>(c->ticks)/60.f+c->offset;
    const float low=c->start<c->end?c->start:c->end,high=c->start<c->end?c->end:c->start;
    if(c->rate==0.f)c->value=low;
    else {
        float period=(high-low)/c->rate;
        float rounds=static_cast<float>(static_cast<int>(time/period));
        float rest=-fmaf(period,rounds,-time);
        if(rest<0.f)rest+=period;
        c->value=c->rate*rest;
    }
    return sample;
}
struct DDSpeakGateInputs{int state,previous,damage,frozen,resource,voice,previousLatch,maxFrame;};
extern "C" __attribute__((noinline)) int ddBoneSpeakGate(DDSpeakingClock*c,const DDSpeakGateInputs *i){
    if(!c||!i||i->frozen||!i->resource||!i->voice)return 0;
    constexpr unsigned excluded[5]={0x07e00000u,0x60000000u,0x41e01fe0u,0x00003000u,0x0003f0f5u};
    unsigned s=static_cast<unsigned>(i->state);
    if(s<160u&&(excluded[s/32]&(1u<<(s%32))))return 0;
    // Original IsDamage covers the pending damage field even prior to body state publication.
    if(i->damage||(s>=37&&s<=48)||s==106||s==107||s==110||s==117||(s==111&&i->previous==117))return 0;
    if(!i->previousLatch)ddBoneSpeakStart(c,i->maxFrame);return 1;
}

// Original PAL 801BCC70..CCB4: selected high-detail actor's face_1 subtree only.
// Scoped restore is required for the native shared-J3DModelData environment.
// Does not infer that sound is active or generate a motion/texture.
#include <dolphin/os.h>
#include "Kawano/driver.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/J3D/J3DJoint.h"
extern "C" __attribute__((noinline)) unsigned ddBoneSpeakAttach(DriverModel*actor,unsigned face,u32 active,J3DMtxCalc*calc){
    if(!active||!actor||!calc||face==0xffff)return 0;
    auto data=actor->getModelData();if(!data||face>=data->getJointNum())return 0;
    auto joint=data->getJointNodePointer(face);if(!joint)return 0;
    joint->setMtxCalc(calc);return 1;
}

// PAL 801B59E4 prior to the generic slot151 binding. Original Petey alone
// corrects the X,Y translation sample chosen by each mouth track. Clone to
// private per-motion byte storage; never mutate an archive/buffer shared with another actor.
#include <dolphin/os.h>
#include "JSystem/J3D/J3DAnmTransform.h"
extern "C" __attribute__((noinline)) bool ddBonePeteyPrivate(J3DAnmTransformFull*p,int mouth,unsigned char*dst,unsigned bytes){
    if(!p||!p->mTable||!p->mTranslationVals||!dst||mouth<0||unsigned(mouth)>=p->_18)return false;
    unsigned n=p->_1E;if(n==0||bytes<4*n)return false;
    auto k=reinterpret_cast<const unsigned char*>(p->mTable)+36u*unsigned(mouth);
    unsigned ix=(unsigned(k[10])<<8)|k[11],iy=(unsigned(k[22])<<8)|k[23];
    if(ix>=n||iy>=n)return false;
    __builtin_memcpy(dst,p->mTranslationVals,4*n);
    const unsigned char x[]={0xc1,0xb5,0xd7,0x0a},y[]={0xc2,0xa2,0x19,0x9a};
    __builtin_memcpy(dst+4*ix,x,4);__builtin_memcpy(dst+4*iy,y,4);
    p->mTranslationVals=reinterpret_cast<float*>(dst);return true;
}

// Experimental independent 0x51 skeleton sidecar, not part of texture-only release gates.
// Only authored face_1 subtree takes the J3D BCA calculator. Private owner makes one allocation at load.
extern "C" int ddBoneSpeakStep(DDSpeakingClock*,int);
extern "C" int ddBoneSpeakGate(DDSpeakingClock*,const DDSpeakGateInputs*);
extern "C" unsigned ddBoneSpeakAttach(DriverModel*,unsigned,u32,J3DMtxCalc*);
struct DDBoneSide { DDSpeakingClock clock{};J3DAnmTransform *clip=nullptr;J3DMtxCalc *calc=nullptr;int node=-1,frame=0,visible=0;u8 *privatePeteyTr=nullptr;f32 *oldTr=nullptr; };
static DDBoneSide*ddVoiceGet(DriverModel*a){auto f=getTP(a);DDBoneSide*s=nullptr;if(f)__builtin_memcpy(&s,f->reserved+4,4);return s;}
extern "C" void ddVoiceCreate(DriverModel *a,J3DAnmTransform*clip,int node){
    auto f=getTP(a);if(!f||!clip||clip->getFrameMax()<=0)return;
    auto*s=new DDBoneSide{};if(!s)return;s->node=node;s->clip=clip;
    auto data=a->getModelData();
    if(f->index==19&&data&&data->getJointName()){
        auto *full=static_cast<J3DAnmTransformFull*>(clip);unsigned n=full->_1E;int m=data->getJointName()->getIndex("mouth_1");
        if(n&&m>=0){s->privatePeteyTr=new u8[4*n];s->oldTr=full->mTranslationVals;
            if(!s->privatePeteyTr||!ddBonePeteyPrivate(full,m,s->privatePeteyTr,4*n)){delete[] s->privatePeteyTr;s->privatePeteyTr=nullptr;}}
    }
    if(data&&node>=0&&unsigned(node)<data->getJointNum())
        s->calc=J3DUNewMtxCalcAnm(2,clip,nullptr,nullptr,nullptr,MTXCalc_Blend); // retail KartMtxCalcBlendAnm Maya; weights 1,0,0,0.
    __builtin_memcpy(f->reserved+4,&s,4);
}
extern "C" void ddVoiceDestroy(DriverModel*a){
    auto f=getTP(a);auto*s=ddVoiceGet(a);if(!f||!s)return;
    DDBoneSide*none=nullptr;__builtin_memcpy(f->reserved+4,&none,4);
    delete s->calc;if(s->privatePeteyTr){s->clip->mTranslationVals=s->oldTr;delete[] s->privatePeteyTr;}delete s->clip;delete s;
}
extern "C" void ddVoiceStep(DriverModel*a,bool residentReady){
    auto*s=ddVoiceGet(a);if(!s)return;const u8*raw=reinterpret_cast<const u8*>(a);
    int state,previous,damage,freeze;__builtin_memcpy(&state,raw+0xa8,4);__builtin_memcpy(&previous,raw+0x4fc,4);__builtin_memcpy(&damage,raw+0xdc,4);__builtin_memcpy(&freeze,raw+0xe8,4);
    // Original return path 801BC11C..C138 skips publication on asynchronous animation-load failure,
    // freeze or pause. The caller must report an actually resident chosen motion in this resident native port.
    if(!freeze&&!PauseManager::tstPause()&&residentReady){
        s->frame=ddBoneSpeakStep(&s->clock,s->clip->getFrameMax());
        if(s->frame>=0){s->clip->setFrame(static_cast<float>(s->frame));
            const float v=static_cast<float>(s->frame);__builtin_memcpy((unsigned char*)a+0x264,&v,4);}
    }
    auto audio=a->getGameAudioCharacterSoundMgr();bool voice=audio&&audio->handles_&&audio->getNumHandles()>0&&bool(audio->getHandle(0));
    auto f=getTP(a);auto mgr=DriverManager::ptr();
    int has=mgr&&f&&f->index<20?reinterpret_cast<const u8*>(mgr)[0x7cc+f->index]:0;
    DDSpeakGateInputs in={state,previous,damage,freeze,has,int(voice),int(raw[0xb9]),s->clip->getFrameMax()};
    s->visible=ddBoneSpeakGate(&s->clock,&in);*((u8*)a+0xb9)=s->visible;
}
extern "C" bool ddVoiceBoneBind(DriverModel *a,J3DJoint **node,J3DMtxCalc **prior){
    auto*s=ddVoiceGet(a);if(!s||!s->visible||!s->calc||s->node<0||!a->getModelData())return false;
    auto j=a->getModelData()->getJointNodePointer(s->node);if(!j)return false;
    auto prev=j->mMtxCalc;
    if(!ddBoneSpeakAttach(a,s->node,1,s->calc))return false;
    *node=j;*prior=prev;return true;
}


// PAL 801C8734..87B0, 801C8430..84BC, 801C8514 and 801C8588..85A8.
// Keep track binding model-local: the original animator targets shine_tx only.
struct DDCrownFlickerSlot {DriverModel*d=nullptr;ExModel*model=nullptr;J3DAnmTextureSRTKey*btk=nullptr;J3DFrameCtrl master,child;};
static DDCrownFlickerSlot*ddCrownSlots[16];
static DDCrownFlickerSlot*ddCrownFor(ExModel*m){for(auto*s:ddCrownSlots)if(s&&s->model==m)return s;return nullptr;}
extern "C" void ddCrownFlickerDrop(DriverModel*d){
    for(auto&z:ddCrownSlots)if(z&&z->d==d){auto*s=z;z=nullptr;
        if(s->btk&&s->model&&s->model->getModelData())s->model->getModelData()->getMaterialTable().removeTexMtxAnimator(s->btk);
        delete s->btk;delete s;
    }
}
extern "C" void ddCrownFlickerCreate(DriverModel*d,ExModel*m,unsigned slot){
    if(!d||!m||slot>=16||!m->getModelData()||ddCrownSlots[slot])return;
    auto raw=ResMgr::getPtr(ResMgr::mcArcMRAM,"/Driver/KingTeresa/flicker.btk");if(!raw)return;
    auto*s=new DDCrownFlickerSlot{};if(!s)return;s->d=d;s->model=m;
    // Actual J3D API binds authored material remap and real TEXMTX track before publication.
    J3DAnmObjMaterial::setupTexSRTAnmData(&s->btk,m->getModelData(),raw);
    if(!s->btk){delete s;return;}
    int last=s->btk->getFrameMax();s->master.init(last);s->master.setAttribute(2);
    s->child.init(last);s->child.setAttribute(2);s->child.setFrame(0.f);s->child.setRate(0.f);
    ddCrownSlots[slot]=s;
}
extern "C" __attribute__((noinline)) void ddCrownFlickerBegin(ExModel*m){
    if(auto*s=ddCrownFor(m))s->master.update();
}
extern "C" __attribute__((noinline)) void ddCrownFlickerPublish(ExModel*m){
    if(auto*s=ddCrownFor(m)){s->child.setFrame(s->master.getFrame());s->child.update();s->btk->setFrame(s->child.getFrame());}
}


// DD99 original PNMTXIDX: retail 8005143C..4AC picks current-matrix fields
// again only following a PNMTXIDX-positive normal draw and for a PNMTXIDX-free current shape.
// Only this privately registered, actually bound shine material may touch the native GX selector.
extern "C" __attribute__((noinline)) void ddCrownPrepareShapeSelector(ExModel*m,J3DMaterial*mat){
    auto*slot=ddCrownFor(m);
    if(!slot||!slot->btk||!mat||!mat->getShape()||mat->getShape()->_48||!J3DShape::sEnvelopeFlag)return;
    auto*an=mat->getMaterialAnm();
    if(!an||an->getTexMtxAnm(0).getAnmTransform()!=slot->btk)return;
    auto*block=mat->getTexGenBlock();if(!block)return;
    auto*tc=block->getTexCoord(0);if(!tc||tc->getTexGenMtx()>=60)return;
    GXSetTexCoordGen2(GX_TEXCOORD0,(GXTexGenType)tc->getTexGenType(),
        (GXTexGenSrc)tc->getTexGenSrc(),tc->getTexGenMtx(),GX_FALSE,GX_PTIDENTITY);
}

// B132. Keep GCC value-initialization semantics in this unit.
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
__asm__(".set memset,ddLocalSpanFill");
#endif
