extern bool ddPerformance191;
// PAL JPA scene integration. Keep the original +0x18 manager independent:
// DemoTimeKeeper clears all HUD emitters without touching world emitters.
#include "Sato/JPEffectMgr.h"
#include "Sato/ItemObjMgr.h"
#include "Kawano/driver.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include "Sato/JPEffectPerformer.h"
#include "Sato/ObjUtility.h"
#include "Sato/stMath.h"
#include "Kaneshige/Course/CrsArea.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartThunder.h"
#include "Osako/kartPad.h"
#include "Osako/System.h"
#include "Osako/ResMgr.h"

// Original 8 x 22 PermissionCounter entries (8021ea04, 8022be80,
// 8022c0b4 and 8022c340). Store age+1 for live entries so an age-zero
// admission is distinguishable before the first tick. As on PAL the
// JSU removal clears the owner but preserves its next pointer. All later
// entries still age on that same tick (8022c10c..18).
namespace { u8 fxAge[176]{},fxQueue[176]{},fxUsed=0; }
extern "C" __attribute__((noinline)) void ddParticlePermissionReset(){
    __builtin_memset(fxAge,0,sizeof fxAge);fxUsed=0;
}
extern "C" bool ddParticlePermit(unsigned kart,unsigned type){
    if(kart>=8)return false;
    if(type>=22)return true; // PAL only allocates/adopts counters below 22
    const unsigned idx=kart*22+type;if(fxAge[idx])return false;
    fxAge[idx]=1;fxQueue[fxUsed++]=u8(idx);return true;
}
extern "C" __attribute__((noinline)) void ddParticlePermissionTick(){
    unsigned keep=0;
    for(unsigned j=0;j<fxUsed;++j){
        const auto idx=fxQueue[j];unsigned t=idx%22;
        unsigned limit=t==16||t==17?60:t==19?210:t>=20?30:20;
        if(++fxAge[idx]>limit+1)fxAge[idx]=0;else fxQueue[keep++]=idx;
    }fxUsed=u8(keep);
}
extern "C" void ddRetailLandFromJPA(int type,int kart,const JGeometry::TVec3f*);
extern "C" int ddParticleConvert(u8*, const u8*, unsigned);
JPEffectMgr *JPEffectMgr::mThis;

// A finished JPA emitter returns to the fixed pool. The next thunder bolt
// can reuse the very same pointer. Track identity out-of-band so item
// logic never updates a recycled emitter or changes guest JPA state.
namespace {
struct ThunderHandle {const JPABaseEmitter *p;unsigned generation;} thunderHandle[256]{};
static unsigned thunderGeneration=0;
static const JPAEmitterManager *thunderManager=nullptr;
// One entry per live projectile layer, in creation order, bounded by the
// 256-slot scene pool. A recycled emitter never inherits this registration.
static JPABaseEmitter *fire237[256];
static unsigned nFire237;
constexpr unsigned hash237(const char *s,unsigned h=0){
    return *s ? hash237(s+1,(31*h+unsigned(*s))&65535u) : h;
}
static bool flight237(u16 id){
    return id==hash237("mk_fireball_nage_b")||id==hash237("mk_fireball_nage_c")||
           id==hash237("mk_fireballG_nage_b")||id==hash237("mk_fireballG_nage_c");
}
// Manager initialises one contiguous array and prepends each element to
// the free list. Its tail at construction is slot zero. Pinning is opt-in.
static const JPABaseEmitter *sceneBase=nullptr;
static unsigned sceneTicket[256]{},sceneGen=0;
static unsigned slotOf(const JPABaseEmitter *e){
    const auto delta=(unsigned long)e-(unsigned long)sceneBase;
    if(!sceneBase||delta>=256*sizeof(*e)||delta%sizeof(*e))return 256;
    return delta/sizeof(*e);
}
void tagThunder(JPABaseEmitter *e){
    if(!e)return;
    for(unsigned i=0;i<256;i++)if(!thunderHandle[i].p){
        thunderGeneration=(thunderGeneration+1)&0xffffff;
        if(!thunderGeneration)++thunderGeneration;
        thunderHandle[i]={e,thunderGeneration};
        return;
    }
}
}
extern "C" unsigned ddThunderEmitterToken(const JPABaseEmitter *e){
    if(e)for(unsigned i=0;i<256;i++)if(thunderHandle[i].p==e)
        return thunderHandle[i].generation*256u+i;
    return 0;
}
extern "C" bool ddThunderEmitterLive(const JPABaseEmitter *e,unsigned ticket){
    if(!e||!ticket)return false;
    const auto &h=thunderHandle[ticket&255u];
    return h.p==e&&h.generation==(ticket>>8);
}
extern "C" unsigned ddSceneEmitterTicket(const JPABaseEmitter *e){
    auto i=slotOf(e);if(i>=256||!thunderManager||e->mManager!=thunderManager)return 0;
    auto &t=sceneTicket[i];if(!t){if(!++sceneGen)++sceneGen;t=sceneGen;}
    return t;
}
extern "C" bool ddSceneEmitterLive(const JPABaseEmitter *e,unsigned t){
    auto i=slotOf(e);return t&&i<256&&sceneTicket[i]==t;
}
// B47 box owner. A freed world slot can be reused before the next box tick.
static const void *ddBoxOwners47[256]{};
extern "C" void ddBoxBind47(JPABaseEmitter* e,const void* owner){
    unsigned i=slotOf(e);
    if(i<256)ddBoxOwners47[i]=owner;
}
extern "C" bool ddBoxOwns47(const JPABaseEmitter* e,const void* owner){
    unsigned i=slotOf(e);
    return i>=256 || ddBoxOwners47[i]==owner;
}
extern "C" void ddThunderRetire(const JPAEmitterManager *manager,const JPABaseEmitter *e){
    if(manager!=thunderManager||!e)return;
    if(nFire237 && e->mGroupID==0 && e->mResource && flight237(e->mResource->getUsrIdx())){
        for(unsigned i=0;i<nFire237;++i)if(fire237[i]==e){
            --nFire237;
            for(;i<nFire237;++i)fire237[i]=fire237[i+1];
            fire237[nFire237]=nullptr;
            break;
        }
    }
    auto i=slotOf(e);if(i<256){sceneTicket[i]=0;ddBoxOwners47[i]=nullptr;}
    if(e->mGroupID==1)for(auto &h:thunderHandle)if(h.p==e){h.p=nullptr;return;}
}

extern "C" bool ddRetailExhaustMatrix(int,int,Mtx);

namespace {
using Pos = JGeometry::TVec3f;
enum { World, Thunder, View, Before=View+4, BeforeView, Groups=BeforeView+4 };
// GM4P01 801fcd40 (snow callback), 801fd2ac and 801fdfb4. The
// single-view snow emitter belongs to its camera's group, not World.
// Run in the JPA emitter callback before particle calculation. This keeps
// one roof lookup per active emitter tick; no per-particle/per-draw work.
struct SnowCallback final : JPAEmitterCallBack {
    int alpha = 255;
    void execute(JPABaseEmitter *e) override {
        auto race = RCMGetManager();
        const unsigned view = unsigned(e->mpUserWork);
        if (!race || view >= unsigned(race->getCameraNumber()) || view >= 4 || !GetKartCtrl()) return;
        auto camera = RCMGetCamera(int(view));
        if (!camera) return;
        const Pos &eye = *camera->GetCameraPos();
        const Pos &look = *camera->GetCameraLookPos();
        Pos heading(look.x-eye.x, 0.f, look.z-eye.z);
        stVecNormalize(heading);
        JGeometry::TPos3f facing;
        stMakeDirectionMtx(&facing, heading, 'Z');
        e->setGlobalRMatrix(facing);
        e->setGlobalTranslation(eye);

        const bool intro = race->isCrsDemoMode();
        Pos probe = eye;
        if (!intro) {
            // PAL 8022581c: use the target kart's body-model translation,
            // not the camera, to decide when racing under cover.
            const unsigned kart = camera->GetTargetNum();
            if (kart >= unsigned(race->getKartNumber()) || !race->getKartLoader(int(kart))) return;
            ObjUtility::getKartPos(int(kart), &probe);
        }
        CrsArea roof;
        roof.searchRoof(probe);
        const int step = intro ? 255 : 5;  // PAL 803d3bdc
        alpha += roof.isInside() ? -step : step;
        if (alpha < 0) alpha = 0;
        if (alpha > 255) alpha = 255;
        e->setGlobalAlpha(u8(alpha));
    }
};
SnowCallback snow;
// PAL 8022ac04, 80228aa4, 8022c18c. Each kart holds a left/right pair.
struct SandRef {JPABaseEmitter *e;unsigned ticket;} sandRefs[8][2]{};
struct TireSandCallback final:JPAEmitterCallBack {
    void execute(JPABaseEmitter *e)override{
        if(!e||!GetKartCtrl()||!RCMGetManager())return;
        const unsigned id=unsigned(e->mpUserWork)>>4,side=unsigned(e->mpUserWork)&15;
        if(id>=unsigned(RCMGetManager()->getKartNumber())||!RCMGetKartLoader(id))return;
        Pos pos;auto ctrl=GetKartCtrl();
        if(side)ctrl->GetRightTirePos(id,&pos);else ctrl->GetLeftTirePos(id,&pos);
        e->setGlobalRMatrix(ObjUtility::getKartBodyMtx(id));e->setGlobalTranslation(pos);
        if(auto b=ctrl->getKartBody(id))if(auto t=b->getThunder())e->setScale(t->getScale());
    }
} tireSand;
static void makeSand(int kart,const Pos &initial){
    if(unsigned(kart)>=8)return;
    for(unsigned i=0;i<2;i++){
        auto &s=sandRefs[kart][i];if(ddSceneEmitterLive(s.e,s.ticket))continue;
        s={};auto a=GetJPAMgr()->createEmt("mk_sunamakiage_a",initial);if(!a)continue;
        if(!RCMGetManager()->isLANMode()&&a->mResource&&a->mResource->getDyn()){
            auto m=a->mResource->getDyn()->getResUserWork();unsigned n=RCMGetManager()->getStatusNumber();
            if(((m&2)&&n>1)||(n<29&&(m&(1u<<(n+3)))&&!GetKartCtrl()->CheckCamera(kart))){GetJPAMgr()->deleteEmt(a);continue;}
        }
        a->mpUserWork=(kart<<4)|i;a->mEmitterCallback=&tireSand;s={a,ddSceneEmitterTicket(a)};
    }
}

// GM4P01 8022b3e8, 80228b58 and 8022c818. Only the kart-attached
// wet emitter is persistent. The ground mark stays at the contact point.
static SandRef wetRefs[8]{};
static bool wetVisible(int k){
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();
    if(race->getKartInfo(k)->isPlayerKart()||ctrl->CheckCamera(k))return true;
    Pos a,b;ObjUtility::getKartPos(k,&a);
    for(int i=0;i<race->getKartNumber();++i)if(ctrl->CheckCamera(i)&&race->getKartLoader(i)){
        ObjUtility::getKartPos(i,&b);
        if(PSVECDistance(&a,&b)<=5000.f)return true;
    }return false;
}
// GM4P01 80228f30..80229790: kart/cartoon impact and spin groups.
// Scope follows the original: check the first emitter, then append the other
// members (5/6 remain fixed in world space; 0/4 follow the body).
static unsigned fxFlags(JPABaseEmitter *e){
    return e&&e->mResource&&e->mResource->getDyn()?e->mResource->getDyn()->getResUserWork():0;
}
// PAL 80227c0c / 8022822c / 80228cc0. Authored particles use local
// exhaust outlets, not ground contact positions. Lifetime of one-shots
// belongs to JPC; wheel spin alone stops on its own 0x800 status.
struct ExhaustCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e) override {
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();unsigned k=(e->mpUserWork>>4)&15;
    if(!ctrl||!race||k>=unsigned(race->getKartNumber()))return;
    if((fxFlags(e)&1)&&!wetVisible(k)){GetJPAMgr()->deleteEmt(e);return;}
    Mtx m;if(!ddRetailExhaustMatrix(k,(e->mpUserWork&15)!=0,m))return;
    for(unsigned r=0;r<3;++r){m[r][0]=-m[r][0];m[r][2]=-m[r][2];}
    e->setGlobalRTMatrix(m);
    if(auto b=ctrl->getKartBody(k))if(auto t=b->getThunder())e->setScale(t->getScale());
 }
} exhaustCb;
struct ExhaustTrace final:JPAParticleCallBack{
 void execute(JPABaseEmitter*e,JPABaseParticle*p) override {
    if(p->getAge()<=0||!GetKartCtrl())return;
    const unsigned k=(e->mpUserWork>>4)&15;
    if(!RCMGetManager()||k>=unsigned(RCMGetManager()->getKartNumber()))return;
    Pos delta;GetKartCtrl()->GetKartEffctVel(k,&delta);
    delta.scale(.01f*float(e->mpUserWork>>8));p->mOffsetPosition.add(delta);
 }
} exhaustTrace;
// 80227A5C: matrix decomposition, not uniform thunder scale. The
// skid print and invincibility glow follow the entire model pose.
struct RotateCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter *e) override{
    unsigned k=e->mpUserWork;auto r=RCMGetManager();
    if(!r||!GetKartCtrl()||k>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
    if((fxFlags(e)&1)&&!wetVisible(k)){GetJPAMgr()->deleteEmt(e);return;}
    JPASetRMtxSTVecfromMtx(ObjUtility::getKartBodyMtx(k),e->mGlobalRot,&e->mGlobalScl,&e->mGlobalTrs);
    e->setGlobalParticleScale(e->mGlobalScl);
 }
} rotateCb;
// PAL 8022b81c and 80227b14. Parade Kart sparkles use a different
// JPAC resource in the podium scene; the body owns the full SRT.
struct ParadeCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter *e) override{
    unsigned k=e->mpUserWork;auto r=RCMGetManager();auto c=GetKartCtrl();
    if(!r||!c||k>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
    if((fxFlags(e)&1)&&!wetVisible(k)){GetJPAMgr()->deleteEmt(e);return;}
    JPASetRMtxSTVecfromMtx(ObjUtility::getKartBodyMtx(k),e->mGlobalRot,&e->mGlobalScl,&e->mGlobalTrs);
    e->setGlobalParticleScale(e->mGlobalScl);
    if(c->GetGameStatus(k)&0x2000)e->playCreateParticle();else e->stopCreateParticle();
 }
} paradeCb;
static void makeParade(unsigned k,const Pos &p){
 auto r=RCMGetManager();auto c=GetKartCtrl();if(!r||!c)return;
 if(auto e=GetJPAMgr()->createEmt(r->getRaceMode()==8?"mk_extra_kira_demo":"mk_extra_kira",p)){
    const unsigned f=fxFlags(e),v=r->getStatusNumber();
    if(!r->isLANMode()&&(((f&2)&&v>1)||(v<29&&(f&(1u<<(v+3)))&&!c->CheckCamera(k)))){
        GetJPAMgr()->deleteEmt(e);return;
    }
    e->mpUserWork=k;e->mEmitterCallback=&paradeCb;
 }
}
// PAL 8022bdf0/dfc/e08. The default switch arm does not clear the
// previous material family (for example other cutscene/test courses).
static unsigned footFamily=0;
static void selectFootFamily(unsigned course){
 static const signed char family[19]={0,2,2,0,0,0,-1,0,0,1,0,1,1,-1,1,-1,2,1,2};
 if(course>=0x21&&course<=0x33&&family[course-0x21]>=0)footFamily=family[course-0x21];
}
struct StartFootCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e)override{
    const unsigned k=e->mpUserWork;auto c=GetKartCtrl();if(!c||k>=8)return;
    auto pad=c->GetCoDriveCont(k);auto mapping=c->getKartPad(k);auto b=c->getKartBody(k);
    if(pad&&mapping&&pad->testButton(mapping->mAccelBtn))e->playCreateParticle();else e->stopCreateParticle();
    if(b&&(b->mCarStatus&0x2000000ULL))e->becomeInvalidEmitter();
 }
} startFootCb;
static void makeStartFoot(unsigned k,const Pos&p){
 auto r=RCMGetManager();if(!r||!r->getCourse()||!GetKartCtrl()||k>=8)return;
 unsigned seat=ItemObjMgr::getNowTandemDriverNum(k);
 if(seat>=2)return;unsigned ch=r->getKartInfo(k)->getDriverCharID(seat);
 if(ch>20||ch==19)return; // Petey has a different skeleton and no starting-foot smoke.
 auto loader=r->getKartLoader(k);auto d=loader?loader->getExModelDriver(seat):nullptr;
 if(!d||!d->mModelData||!d->mModel||!d->getModel()||!d->getModel()->mMtxBuffer)return;
 auto md=d->getModelData();if(!md||!md->getJointName())return;int j=md->getJointName()->getIndex("skl_root");
 if(j<0||unsigned(j)>=md->getJointNum())return;
 selectFootFamily(r->getCourse()->getCourseID());
 auto e=GetJPAMgr()->createEmt(footFamily==2?"mk_ashikemu_c":footFamily==1?"mk_ashikemu_b":"mk_ashikemu_a",p);
 if(!e)return;
 auto bm=d->getModel()->getAnmMtx(j);Pos w(bm[0][3],bm[1][3],bm[2][3]);CrsGround ground(r->getCourse());ground.search(w);w.y=ground.getHeight();
 // GM4P01 80360bbc: scale, positive Y-axis clearance. Use both LIVE
 // normalized axes; Y and Z need not be cardinal on sloped grids.
 static const float sc[21]={0,.6f,.6f,.6f,.6f,.6f,.6f,.8f,.8f,1,1,.8f,.8f,1,1,1,.6f,.6f,.6f,0,.8f};
 float dy=ch==0?0:sc[ch]==.6f?10.f:20.f,dz=(ch==5||ch==6)?-30.f:0.f;
 Pos y,z;ObjUtility::getKartYdir(k,&y);ObjUtility::getKartZdir(k,&z);y.scale(dy);z.scale(dz);w.add(y);w.add(z);
 e->mpUserWork=k;e->mEmitterCallback=&startFootCb;e->setGlobalTranslation(w);e->setGlobalRMatrix(ObjUtility::getKartBodyMtx(k));e->setScale(sc[ch]);
}
static SandRef starRef[8]{};
template<bool star> struct BodyParticleCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter *e) override{
    auto r=RCMGetManager();auto ctrl=GetKartCtrl();const unsigned k=(e->mpUserWork>>4)&15;
    if(!r||!ctrl||k>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
    auto b=ctrl->getKartBody(k);if(!b)return;
    auto m=ObjUtility::getKartBodyMtx(k);e->setGlobalTranslation(m[0][3],m[1][3],m[2][3]);
    if(auto t=b->getThunder())e->setScale(t->getScale());
    if(b->mGameStatus&0x2000)e->playCreateParticle();else e->stopCreateParticle();
    if(star&&!(b->mCarStatus&0x40000ULL)){
        e->becomeInvalidEmitter();auto &s=starRef[k];if(s.e==e)s={};
    }
 }
};
BodyParticleCb<true> starCb; BodyParticleCb<false> bodyTrace;
static void makeBodyParticle(int type,int k,const Pos &p,u8 variant){
    auto mgr=GetJPAMgr();
    if(type==13||type==27){
        if(auto e=mgr->createEmt(type==13?"mk_muteki_a":(variant?"mk_slideAt_r":"mk_slideAt_l"),p)){
            e->mpUserWork=k;e->mEmitterCallback=&rotateCb;
        }return;
    }
    const char *name;const bool star=type==28;
    if(star){
        if(unsigned(k)>=8)return;
        auto &s=starRef[k];if(ddSceneEmitterLive(s.e,s.ticket))mgr->deleteEmt(s.e);s={};
        name=!ddPerformance191&&RCMGetManager()->getConsoleNumber()<2?"mk_star_a":"mk_star_b";
    }else{
        auto co=RCMGetManager()->getCourse();int n=co?co->getCourseID():-1;
        bool second=n==0x22||n==0x2d||(n>=0x31&&n<=0x33);
        name=second?"mk_pusupusu_b":"mk_pusupusu_a";
    }
    if(auto e=mgr->createEmt(name,p)){
        if(!star&&(fxFlags(e)&1)&&!wetVisible(k)){mgr->deleteEmt(e);return;}
        e->mpUserWork=((star?80u:100u)<<8)|(k<<4);
        e->mEmitterCallback=star?(JPAEmitterCallBack*)&starCb:(JPAEmitterCallBack*)&bodyTrace;
        e->mParticleCallback=&exhaustTrace;
        if(star)starRef[k]={e,ddSceneEmitterTicket(e)};
    }
}
// GM4P01 80228530/8022a860. Exactly one stationary ring group
// belongs to each kart. Stopping particle production while driving fast is
// reversible; leaving the water-height band retires the emitter itself.
static SandRef rippleRef[8]{},fireRef[8]{};
static void forgetCurrent(SandRef &s,JPABaseEmitter*e){if(s.e==e)s={};}
struct RippleCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e)override{
  const unsigned k=e->mpUserWork;auto r=RCMGetManager();auto ctrl=GetKartCtrl();
  if(!r||!ctrl||k>=8||k>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
  auto ground=ctrl->GetBodyGround(k);if(!ground)return;
  const float h=ground->getWaterHeight();Pos p;ObjUtility::getKartPos(k,&p);
  if(ground->getAttribute()!=17||!(h>p.y-20.f&&h<p.y+100.f)){
      forgetCurrent(rippleRef[k],e);e->becomeInvalidEmitter();return;
  }
  if(__builtin_fabsf(ctrl->GetCarSpeed(k))>20.f){e->stopCreateParticle();return;}
  e->playCreateParticle();p.y=ground->getWaterHeight();e->setGlobalTranslation(p);
  if(auto b=ctrl->getKartBody(k))if(auto t=b->getThunder())e->setScale(t->getScale());
 }
} rippleCb;
static void makeRipple(unsigned k,const Pos &p){
 if(k>=8)return;auto &s=rippleRef[k];if(ddSceneEmitterLive(s.e,s.ticket))return;s={};
 if(auto e=GetJPAMgr()->createEmt("mk_hamon_a",p)){
    e->mpUserWork=k;e->mEmitterCallback=&rippleCb;s={e,ddSceneEmitterTicket(e)};
 }
}
// Water wake: 8023f1f8 records the kart-body origin. The surface
// displaces Y only between the kart's lower plane and the modelled rear
// passenger's head. The original DriverLoader maps bone 18 to "face_1"
// and bone 1 (Petey) to "spin" through 8035b1a0.
struct WakeState {SandRef ref;Pos anchor;bool valid;};
struct WakeBone {const J3DModelData*data;const DriverModel*driver;int idx;unsigned jointId;};
static WakeState wake[8]{};static WakeBone wakeBone[8][2]{};
static void updateWaterAnchor(unsigned k){
 auto r=RCMGetManager();auto c=GetKartCtrl();auto l=r?r->getKartLoader(k):nullptr;
 if(!c||!l)return;auto g=c->GetBodyGround(k);if(!g||g->getAttribute()!=17)return;
 auto m=ObjUtility::getKartBodyMtx(k);if(!m)return;
 unsigned seat=ItemObjMgr::getNowTandemDriverNum(k);if(seat>=2)return;
 unsigned ch=r->getKartInfo(k)->getDriverCharID(seat);if(ch>20)return;
 auto d=l->getExModelDriver(seat);
 if(!d||!d->mModelData||!d->mModel||!d->getModel()||!d->getModel()->mMtxBuffer)return;
 auto md=d->getModelData();if(!md||!md->getJointName())return;
 auto &b=wakeBone[k][seat];unsigned jn=ch==19?1:18;
 if(b.data!=md||b.driver!=d||b.jointId!=jn){b={md,d,md->getJointName()->getIndex(jn==1?"spin":"face_1"),jn};}
 if(b.idx<0||unsigned(b.idx)>=md->getJointNum())return;
 static const float top[21]={60,60,49,49,38,36,59,67,69,63,58,46,45,38,53,34,60,60,55,145,0};
 auto j=d->getModel()->getAnmMtx(b.idx);const float h=g->getWaterHeight();
 auto &s=wake[k];s.anchor.set(m[0][3],m[1][3],m[2][3]);
 if(h>s.anchor.y-30.f&&h<j[1][3]+top[ch])s.anchor.y=h;
 s.valid=true;
}
struct WakeCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e) override {
  unsigned k=e->mpUserWork;auto r=RCMGetManager();auto c=GetKartCtrl();if(!r||!c||k>=8||k>=unsigned(r->getKartNumber()))return;
  auto &s=wake[k];if((fxFlags(e)&1)&&!wetVisible(k)){forgetCurrent(s.ref,e);GetJPAMgr()->deleteEmt(e);return;}
  auto b=c->getKartBody(k);if(!b||!s.valid){e->stopCreateParticle();return;}
  float h=c->GetWaterHeight(k),v=__builtin_fabsf(c->GetCarSpeed(k));
  if((b->mCarStatus&3)||!(h>-50.f&&h<30.f)||v<15.f){e->stopCreateParticle();return;}
  if(v>70.f)v=70.f;float scale=1.f-__builtin_expf(-3.f*(v-15.f)/55.f);
  if(auto t=b->getThunder())scale*=t->getScale();
  e->mGlobalPScl.set(scale,scale);e->playCreateParticle();e->setGlobalTranslation(s.anchor);
  e->setGlobalRMatrix(ObjUtility::getKartBodyMtx(k));
 }
} wakeCb;
static void makeWake(unsigned k,const Pos&p){
 if(k>=8)return;updateWaterAnchor(k);auto &s=wake[k].ref;if(ddSceneEmitterLive(s.e,s.ticket))return;s={};
 if(auto e=GetJPAMgr()->createEmt("mk_inWater_nami",p)){e->mpUserWork=k;e->mEmitterCallback=&wakeCb;s={e,ddSceneEmitterTicket(e)};}
}
// GM4P01 802288b8. The position follows the *current tandem seat's*
// actual skl_root. Its rotation is the seat's own ExModel base transform.
// The original queries the name table at execution, including after a swap.
struct RearBurnCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e)override{
  const unsigned k=(e->mpUserWork>>4)&15;auto r=RCMGetManager();auto c=GetKartCtrl();
  if(!r||!c||k>=8||k>=unsigned(r->getKartNumber()))return;
  if((fxFlags(e)&1)&&!wetVisible(k)){forgetCurrent(fireRef[k],e);GetJPAMgr()->deleteEmt(e);return;}
  auto b=c->getKartBody(k);auto l=r->getKartLoader(k);if(!b||!l)return;
  unsigned seat=ItemObjMgr::getNowTandemDriverNum(k);auto d=seat<2?l->getExModelDriver(seat):nullptr;
  if(d&&d->mModel&&d->mModelData&&d->getModel()&&d->getModel()->mMtxBuffer&&d->getModelData()&&d->getModelData()->getJointName()){
      auto md=d->getModelData();int j=md->getJointName()->getIndex("skl_root");
      if(j>=0&&unsigned(j)<md->getJointNum()){
          auto m=d->getModel()->getAnmMtx(j);
          e->setGlobalRMatrix(d->getBaseTRMtx());e->setGlobalTranslation(m[0][3],m[1][3],m[2][3]);
      }
  }
  if(auto t=b->getThunder())e->setScale(t->getScale());
  if(b->mGameStatus&0x2000)e->playCreateParticle();else e->stopCreateParticle();
  if((!b->getDamage()||!c->IsBurn(k))&&ddSceneEmitterLive(fireRef[k].e,fireRef[k].ticket)&&fireRef[k].e==e){
      fireRef[k]={};e->becomeInvalidEmitter();
  }
 }
} burnCb;
static void makeRearBurn(unsigned k,const Pos&p){
 auto r=RCMGetManager();auto c=GetKartCtrl();if(!r||!c||k>=8)return;
 auto &s=fireRef[k];if(ddSceneEmitterLive(s.e,s.ticket))GetJPAMgr()->deleteEmt(s.e);s={};
 const int n=r->getCourse()?r->getCourse()->getCourseID():-1;bool special=n==0x22||n==0x2d||(n>=0x31&&n<=0x33);
 char name[]="mk_ketsumoe_a";name[12]="abcd"[(special?2:0)+(c->getKartAnime(k)&&c->GetTandemDir(k)?1:0)];
 auto e=GetJPAMgr()->createEmt(name,p);if(!e)return;
 if(!r->isLANMode()){unsigned flags=fxFlags(e),nv=r->getStatusNumber();if(((flags&2)&&nv>1)||(nv<29&&(flags&(1u<<(nv+3)))&&!c->CheckCamera(k))){GetJPAMgr()->deleteEmt(e);return;}}
 e->mpUserWork=(93u<<8)|(k<<4);e->mEmitterCallback=&burnCb;e->mParticleCallback=&exhaustTrace;s={e,ddSceneEmitterTicket(e)};
}
struct WheelSpinCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e) override {
    const unsigned k=e->mpUserWork>>4;auto race=RCMGetManager();auto ctrl=GetKartCtrl();
    if(!race||!ctrl||k>=unsigned(race->getKartNumber()))return;
    if(auto b=ctrl->getKartBody(k))if(!(b->mCarStatus&0x800ULL))e->becomeInvalidEmitter();
    tireSand.execute(e);
 }
} wheelSpinCb;
static void makeDash(int type,int kart,const Pos&p,u8 variant){
    const bool accel=type==20||type==21,wheel=type==32;
    const unsigned side=accel?unsigned(type==21):variant;
    const unsigned work=(kart<<4)|side|(accel?(95u<<8):0);
    const unsigned count=(accel||wheel)?2:1;
    for(unsigned j=0;j<count;++j){
        const char*name=accel?(j?"mk_acceleOn_b":"mk_acceleOn_a"):wheel?(j?"mk_wheelSpin_b":"mk_wheelSpin_a"):
            type==29?"mk_kinokoDash_a":type==30?"mk_kinokoDash_b":type==37?"mk_miniDash_a":"mk_miniDash_b";
        auto e=GetJPAMgr()->createEmt(name,p);if(!e)continue;
        if(!accel&&!wheel&&!RCMGetManager()->isLANMode()){
            unsigned flags=fxFlags(e),n=RCMGetManager()->getStatusNumber();
            if(((flags&2)&&n>1)||(n<29&&(flags&(1u<<(n+3)))&&(!GetKartCtrl()||!GetKartCtrl()->CheckCamera(kart)))){
                GetJPAMgr()->deleteEmt(e);continue;
            }
        }
        e->mpUserWork=work;e->mEmitterCallback=wheel?(JPAEmitterCallBack*)&wheelSpinCb:(JPAEmitterCallBack*)&exhaustCb;
        if(accel&&!j)e->mParticleCallback=&exhaustTrace;
    }
}
static const float kartFxTune[21][3]={
            {1,0,0},{1.3f,20,15},{1,0,15},{.8f,-15,0},{1,0,15},
            {.85f,-45,0},{1.4f,20,35},{1.3f,10,0},{1,0,0},{1,0,35},
            {1,0,15},{.8f,-15,0},{1,0,15},{.85f,-45,0},{1.15f,0,0},
            {.95f,-45,20},{.9f,-10,0},{.9f,-10,0},{1.2f,0,0},{1.2f,0,0},{1.4f,10,0}};
template<bool offset> struct ImpactTrace final:JPAEmitterCallBack {
    void execute(JPABaseEmitter* e)override{
        auto race=RCMGetManager();auto ctrl=GetKartCtrl();int k=e->mpUserWork;
        if(!race||!ctrl||unsigned(k)>=unsigned(race->getKartNumber())||!race->getKartLoader(k))return;
        if((fxFlags(e)&1)&&!wetVisible(k)){GetJPAMgr()->deleteEmt(e);return;}
        auto m=ObjUtility::getKartBodyMtx(k);auto body=ctrl->getKartBody(k);
        float scale=body&&body->getThunder()?body->getThunder()->getScale():1.f;
        if(!offset){e->setGlobalTranslation(Pos(m[0][3],m[1][3],m[2][3]));e->setScale(scale);return;}
        // (scale, local-y, local-z), PAL table 80360ac0.

        unsigned id=race->getKartInfo(k)->getKartID();if(id>=21)return;
        const auto &v=kartFxTune[id];Pos local(0.f,v[1],v[2]),world;PSMTXMultVec(m,&local,&world);
        e->setScale(v[0]*scale);e->setGlobalTranslation(world);e->setGlobalRMatrix(m);
    }
};ImpactTrace<false> impactTrace; ImpactTrace<true> spinTrace;
static void makeImpact(int type,int k,const Pos &pos,u8 variant){
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();auto mgr=GetJPAMgr();MtxPtr camera=nullptr;
    if(type<=2&&ctrl){
        float best=0;
        for(int i=0;i<race->getCameraNumber();++i)if(auto cam=ctrl->getKartCam(i)){
            auto cp=cam->GetCameraPos();if(!cp)continue;Pos delta;delta.sub(*cp,pos);
            float d=delta.squared();if(!camera||d<best){best=d;camera=cam->GetMtx();}
        }
    }
    auto create=[&](const char*n){return camera?mgr->createEmt(n,pos,camera):mgr->createEmt(n,pos);};
    auto first=create("mk_collKart_a");if(!first)return;unsigned flags=fxFlags(first),n=race->getStatusNumber();
    bool gated=!race->isLANMode()&&(((flags&2)&&n>1)||(n<29&&(flags&(1u<<(n+3)))&&(!ctrl||!ctrl->CheckCamera(k))));
    if(gated||((flags&1)&&(!ctrl||!wetVisible(k)))){mgr->deleteEmt(first);return;}
    auto tag=[&](JPABaseEmitter *e){if(e&&type<=4){e->mpUserWork=k;e->mEmitterCallback=type==1||type==2?(JPAEmitterCallBack*)&spinTrace:(JPAEmitterCallBack*)&impactTrace;}};
    tag(first);
    if(type<=2)tag(create("mk_collKart_b"));
    const char*last=type==1?(variant?"mk_kartSpinR":"mk_kartSpinL"):
                 type==2?(variant?"mk_kartSpinR_half":"mk_kartSpinL_half"):"mk_collKart_c";
    tag(create(last));
}
// A lost-place puff is placed exactly once. Unlike spin, it neither
// follows a moving body nor rotates its particles with that body.
// 8022a304 and 8022ae88 share three emitter slots per exhaust per kart.
// These use JPA's original immortal flag: the final particle drains first,
// then the callback retires this member (not an unrelated reused slot).
static SandRef tailRefs[8][2][3]{};
struct MultiDashCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e)override{
  unsigned w=e->mpUserWork,k=w>>8,member=(w>>4)&15,side=(w&15)!=0;auto r=RCMGetManager();auto c=GetKartCtrl();
  if(!r||!c||k>=8||member>=3||k>=unsigned(r->getKartNumber()))return;
  if((e->mFlags&8)&&!e->getParticleNumber()){
    forgetCurrent(tailRefs[k][side][member],e);GetJPAMgr()->deleteEmt(e);return;
  }
  Mtx m;if(!ddRetailExhaustMatrix(k,side,m))return;for(int q=0;q<3;++q){m[q][0]=-m[q][0];m[q][2]=-m[q][2];}
  e->setGlobalRTMatrix(m);auto b=c->getKartBody(k);if(b&&b->getThunder())e->setScale(b->getThunder()->getScale());
 }
} multiDashCb;
struct TeamDashCb final:JPAEmitterCallBack{
 void execute(JPABaseEmitter*e)override{
  unsigned k=e->mpUserWork;auto r=RCMGetManager();auto c=GetKartCtrl();
  if(!r||!c||k>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
  if((fxFlags(e)&1)&&!wetVisible(k)){GetJPAMgr()->deleteEmt(e);return;}
  Pos forward,p;ObjUtility::getKartZdir(k,&forward);forward.y=0.f;
  JGeometry::TPos3f m;stMakeDirectionMtx(&m,forward,'Z');e->setGlobalRMatrix(m);
  ObjUtility::getKartPos(k,&p);e->setGlobalTranslation(p);
  auto b=c->getKartBody(k);unsigned id=r->getKartInfo(k)->getKartID();
  if(b&&b->getThunder()&&id<21)e->setScale(kartFxTune[id][0]*b->getThunder()->getScale());
 }
} teamDashCb;
static void multiDash(unsigned k,unsigned side,const Pos&p,bool tag){
 if(k>=8||side>1)return;auto mgr=GetJPAMgr();auto r=RCMGetManager();auto c=GetKartCtrl();
 for(unsigned j=0;j<3;++j){
  auto &s=tailRefs[k][side][j];if(ddSceneEmitterLive(s.e,s.ticket))mgr->deleteEmt(s.e);s={};
  const char*const ordinary[]={"mk_kinokoDash_e","mk_kinokoDash_f","mk_kinokoDash_g"};
  const char*const team[]={"mk_wDash_a","mk_wDash_b","mk_wDash_c"};
  auto e=mgr->createEmt(tag?team[j]:!j&&(ddPerformance191||r->getConsoleNumber()>=2)?"mk_kinokoDash_el":ordinary[j],p);if(!e)continue;
  auto m=fxFlags(e);unsigned nv=r->getStatusNumber();
  bool no=!r->isLANMode()&&(((m&2)&&nv>1)||(nv<29&&(m&(1u<<(nv+3)))&&(!c||!c->CheckCamera(k))));
  if(no||((m&1)&&(!c||!wetVisible(k)))){mgr->deleteEmt(e);continue;}
  e->mpUserWork=(k<<8)|(j<<4)|side;e->mEmitterCallback=&multiDashCb;e->setStatus(JPAEMIT_Immortal);s={e,ddSceneEmitterTicket(e)};
 }
}
static void tagStartDash(unsigned k,const Pos&p){
 for(int side=0;side<2;++side)if(ddRetailExhaustMatrix(k,side,nullptr))multiDash(k,side,p,true);
 if(auto e=GetJPAMgr()->createEmt("mk_2pDash_a",p)){e->mpUserWork=k;e->mEmitterCallback=&teamDashCb;}
}
static void makeLost(int k,const Pos&p){
    auto r=RCMGetManager();auto c=GetKartCtrl();
    if(!c||!r->getKartLoader(k))return;
    unsigned id=r->getKartInfo(k)->getKartID();if(id>=21)return;
    const auto &z=kartFxTune[id];auto b=c->getKartBody(k);float scale=b&&b->getThunder()?b->getThunder()->getScale():1.f;
    Pos off(0.f,z[1],z[2]),world;PSMTXMultVec(ObjUtility::getKartBodyMtx(k),&off,&world);
    for(unsigned j=0;j<2;++j)if(auto e=GetJPAMgr()->createEmt(j?"mk_lose_b":"mk_lose_a",p)){
        e->setScale(z[0]*scale);e->setGlobalTranslation(world);
    }
}
static void makeHit(int type,int k,const Pos &p,u8 color){
    auto mgr=GetJPAMgr();auto r=RCMGetManager();
    if(type==36&&color>1)return;
    const char *fixed[3]={"mk_starHit_a","mk_starHit_b","mk_starHit_c"};
    const char *const green[2]={"mk_fbgHit_a","mk_fbgHit_b"},*const red[2]={"mk_fbrHit_a","mk_fbrHit_b"};
    for(unsigned j=0;j<unsigned(type==18?3:2);++j){
        auto e=mgr->createEmt(type==18?fixed[j]:color?green[j]:red[j],p);
        if(!e){if(type==36&&!j)return;continue;}
        e->mEmitterCallback=&impactTrace;
        if((type==18||!j)&&!r->isLANMode()){
            unsigned flags=fxFlags(e),n=r->getStatusNumber();
            if(((flags&2)&&n>1)||(n<29&&(flags&(1u<<(n+3)))&&(!GetKartCtrl()||!GetKartCtrl()->CheckCamera(k)))){
                mgr->deleteEmt(e);return;
            }
        }
        e->mpUserWork=k;
    }
}
struct WetCallback final:JPAEmitterCallBack{
    void execute(JPABaseEmitter *e)override{
        int k=e->mpUserWork;auto r=RCMGetManager();
        if(!r||unsigned(k)>=unsigned(r->getKartNumber())||!r->getKartLoader(k))return;
        if(e->mResource&&e->mResource->getDyn()&&(e->mResource->getDyn()->getResUserWork()&1)&&!wetVisible(k)){
            GetJPAMgr()->deleteEmt(e);return;
        }
        static const s8 offsets[21]={-10,0,-15,0,0,20,0,0,-10,0,-15,0,0,20,-10,0,0,0,0,0,-20};
        const unsigned id=r->getKartInfo(k)->getKartID();
        Pos p,up;ObjUtility::getKartPos(k,&p);ObjUtility::getKartYdir(k,&up);
        up.scale(id<21?offsets[id]:0);p.add(up);e->setGlobalTranslation(p);
        e->setGlobalRMatrix(ObjUtility::getKartBodyMtx(k));
    }
} wetCb;
static void makeWet(int k,const Pos &p,u8 variant){
    if(unsigned(k)>=8||!GetKartCtrl())return;
    auto &s=wetRefs[k];if(ddSceneEmitterLive(s.e,s.ticket))return;
    auto r=RCMGetManager();auto info=r->getKartInfo(k);
    auto id=info->getKartID();if(unsigned(id)>20)return;
    const int weight=(id==18||id==19)?1:int(KartInfo::getKartWeight(id));
    if(unsigned(weight)>2)return;
    int course=r->getCourse()->getCourseID();
    char name[]="mk_mizupotaS_a";name[11]="SML"[weight];
    name[13]=variant==1&&course==0x2a?'b':(variant==1&&course==0x2f?'c':'a');
    auto make=[&](const char *n){
        auto e=GetJPAMgr()->createEmt(n,p);
        if(e&&!r->isLANMode()&&e->mResource&&e->mResource->getDyn()){
            unsigned m=e->mResource->getDyn()->getResUserWork(),nv=r->getStatusNumber();
            if(((m&2)&&nv>1)||(nv<29&&(m&(1u<<(nv+3)))&&!GetKartCtrl()->CheckCamera(k))){GetJPAMgr()->deleteEmt(e);return (JPABaseEmitter*)nullptr;}
        }return e;
    };
    s={};if(auto e=make(name)){e->mpUserWork=k;e->mEmitterCallback=&wetCb;s={e,ddSceneEmitterTicket(e)};}
    auto e=make("mk_mizupota_ato");if(!e)return;
    if(auto ground=GetKartCtrl()->GetBodyGround(k)){
        Pos n,hit=p;ground->getNormal(&n);hit.y=ground->getHeight();hit.scaleAdd(5.f,n,hit);
        JGeometry::TPos3f pose;stMakeDirectionMtx(&pose,n,'Y');pose.setTrans(hit);e->setGlobalRTMatrix(pose);
    }
}

JPAResourceManager *load(JKRHeap *heap,ResMgr::ArchiveId arc,const char *path) {
    auto *archive=ResMgr::getArchive(arc);
    if (!archive) return nullptr;
    auto *raw=(const u8*)archive->getResource(path);
    if (!raw) return nullptr;
    unsigned size=archive->getExpandedResSize(raw);
    if (size<16 || size>0x800000) return nullptr;
    u8 *data=new (heap,32) u8[size];
    if (!data) return nullptr;
    if (!ddParticleConvert(data,raw,size)) {
        delete[] data;
        return nullptr;
    }
    return new(heap,0) JPAResourceManager(data,heap);
}
JPAEmitterManager *pool(JKRHeap *heap,JPAResourceManager *res,int particles,int emitters,int groups) {
    if (!res) return nullptr;
    auto *mgr=new(heap,0) JPAEmitterManager(particles,emitters,heap,groups,1);
    if (mgr) mgr->entryResourceManager(res,0);
    return mgr;
}
JPABaseEmitter *spawn(JPAEmitterManager *mgr,u16 id,const Pos &pos,u8 group) {
    return mgr && group<mgr->gidMax ? mgr->createSimpleEmitterID(pos,id,group,0,nullptr,nullptr) : nullptr;
}
void erase(JPABaseEmitter *e) {
    if (e && e->mManager && e->mGroupID<e->mManager->gidMax &&
        e->mLink.getSupervisor()==e->mManager->pEmtrUseList+e->mGroupID)
        e->mManager->forceDeleteEmitter(e);
}
void overlay(JPAEmitterManager *mgr,u8 group) {
    if (!mgr || !mgr->pEmtrUseList[group].getNumLinks()) return;
    Mtx m;
    PSMTXIdentity(m);
    JPADrawInfo info(m,System::getOrthoT(),System::getOrthoB(),System::getOrthoL(),System::getOrthoR());
    mgr->draw(&info,group);
}
void render(JPAEmitterManager *mgr,int i,bool thunder) {
    if (!mgr || i<0 || i>=4 || i>=gRaceInfo.mConsoleNum) return;
    auto *camera=RCMGetCamera(i);
    if (!camera) return;
    JPADrawInfo info(camera->GetMtx(),camera->GetFovy(),camera->GetAspect());
    mgr->draw(&info,thunder?Thunder:World);
    if (!thunder && mgr->pEmtrUseList[View+i].getNumLinks()) mgr->draw(&info,View+i);
}
}
JPEffectMgr::JPEffectMgr(JKRHeap *heap,bool menu,u8 views):_00{},mScene(nullptr),_10{},mEm2DMgr(nullptr),_1C{} {
    mThis=this;nFire237=0;ddParticlePermissionReset();__builtin_memset(wetRefs,0,sizeof wetRefs);__builtin_memset(sandRefs,0,sizeof sandRefs);
    __builtin_memset(thunderHandle,0,sizeof thunderHandle);thunderManager=nullptr;
    __builtin_memset(ddBoxOwners47,0,sizeof ddBoxOwners47);__builtin_memset(sceneTicket,0,sizeof sceneTicket);sceneBase=nullptr;
    if (!heap) heap=JKRHeap::getCurrentHeap();
    auto *main=load(heap,ResMgr::mcArcMRAM,"/Effect/JPAEffect.jpc");
    auto *hud=main;
    if (!menu) {
        if(auto course=RCMGetCourse())selectFootFamily(course->getCourseID());
        mScene=pool(heap,main,1536,256,Groups);thunderManager=mScene;
        if(mScene&&mScene->emtrNum==256&&mScene->mFreeEmtrList.getLast())
            sceneBase=mScene->mFreeEmtrList.getLast()->getObject();
        if (RCMGetCourse()->getCourseID()==0x45) {
            auto *ending=load(heap,ResMgr::mcArcCourse,"JPACrsEndingEffect.jpc");
            if (ending) hud=ending;
        }
    }
    mEm2DMgr=pool(heap,hud,menu?512:256,64,1);
    if (!menu) reset();
}
u16 JPEffectMgr::getHashValue(const char *name) {
    u16 h=0;
    while (name && *name) h=h*31+(signed char)*name++;
    return h;
}
void JPEffectMgr::reset_forMenu() { if (mEm2DMgr) mEm2DMgr->forceDeleteAllEmitter(); }
void JPEffectMgr::reset() {
    ddParticlePermissionReset();for(auto &s:wake){s.ref={};s.valid=false;}__builtin_memset(wakeBone,0,sizeof wakeBone);reset_forMenu();
    auto *world=mScene;
    if (!world) return;
    world->forceDeleteAllEmitter();
    auto *course=RCMGetCourse();
    auto *crs=course->getCrsData();
    if (gRaceInfo.mConsoleNum==1 && crs && crs->isSnowEnabled()) createSnowEmt();
    if (course->getCourseID()==0x31) createRainbowEmt();
}
JPABaseEmitter *JPEffectMgr::createEmt(u16 id,const Pos &p) {
    auto e=spawn(mScene,id,p,World);
    if(e && mScene==thunderManager && flight237(id) && nFire237<256)fire237[nFire237++]=e;
    return e;
}
void ddBeginJPA237(JPAEmitterManager*,const JPADrawInfo*);
extern "C" void ddRearFire237(){
    if(!nFire237)return;
    auto scene=fire237[0]->mManager;
    if(!scene||scene!=thunderManager)return;
    auto cam=RCMGetCamera(0);
    if(!cam)return;
    // RaceDrawer has already installed the rear view. Draw existing red and
    // green fire particles only, without a second calc, spawn or world pass.
    JPADrawInfo info(cam->GetMtx(),cam->GetFovy(),cam->GetAspect());
    ddBeginJPA237(scene,&info);
    for(unsigned i=0;i<nFire237;++i){
        auto e=fire237[i];
        if(e->mManager!=scene||e->mLink.getSupervisor()!=scene->pEmtrUseList+World||
           e->checkStatus(JPAEMIT_StopDraw)||!e->mResource||!flight237(e->mResource->getUsrIdx()))continue;
        scene->pWd->mResourceMgr=scene->pResMgrAry[e->mResMgrID];
        e->mResource->draw(scene->pWd,e);
    }
}
JPABaseEmitter *JPEffectMgr::createEmt(const char *name,const Pos &p) { return createEmt(getHashValue(name),p); }
JPABaseEmitter *JPEffectMgr::createEmt(const char *name,const Pos &p,Mtx m) {
    auto *e=createEmt(name,p);
    if (e) e->setGlobalRMatrix(m);
    return e;
}
JPABaseEmitter *JPEffectMgr::createEmt2D(const char *name,const Pos &p) { return spawn(mEm2DMgr,getHashValue(name),p,0); }
JPABaseEmitter *JPEffectMgr::createEmtCam(const char *name,const Pos &p,u8 i) {
    return i<4 ? spawn(mScene,getHashValue(name),p,View+i) : nullptr;
}
JPABaseEmitter *JPEffectMgr::createEmtThunder(const char *name,const Pos &p) { auto e=spawn(mScene,getHashValue(name),p,Thunder);tagThunder(e);return e; }
void JPEffectMgr::createEmtBefore2DMulti(const char *name,const Pos &p,u8 i) {
    if (i<4) spawn(mScene,getHashValue(name),p,BeforeView+i);
}
void JPEffectMgr::deleteEmt(JPABaseEmitter *e) { erase(e); }
void JPEffectMgr::deleteEmt2D(JPABaseEmitter *e) { erase(e); }
void JPEffectMgr::deleteEmtThunder(JPABaseEmitter *e) { erase(e); }
void JPEffectMgr::deleteEmtCam(JPABaseEmitter *e,u8) { erase(e); }
void JPEffectMgr::deleteEmtBefore2DMulti(JPABaseEmitter *e,u8) { erase(e); }
void JPEffectMgr::calc_forMenu() { if (mEm2DMgr) mEm2DMgr->calc(); }
void JPEffectMgr::calc() {
    ddParticlePermissionTick();
    // All racing attachments now have their actual JPA callbacks. An
    // extra per-emitter owner scan would reinterpret unrelated user-work.
    if(mScene)mScene->calc();
    calc_forMenu();
}
void JPEffectMgr::draw(int i) { render(mScene,i,false); }
void JPEffectMgr::draw_thunder(int i) { render(mScene,i,true); }
void JPEffectMgr::draw_for2D() { overlay(mEm2DMgr,0); }
void JPEffectMgr::draw_forBefore2D() { overlay(mScene,Before); }
void JPEffectMgr::draw_forBefore2D(u8 i) { if (i<4) overlay(mScene,BeforeView+i); }
void JPEffectMgr::createSnowEmt() {
    // reset() already limits snow to the original single-camera course flag.
    snow.alpha = 255;
    if (auto *e = createEmtCam("mk_fallSnow01", Pos(0,0,0), 0)) {
        e->mpUserWork = 0;
        e->setEmitterCallBackPtr(&snow);
    }
}
void JPEffectMgr::createRainbowEmt() { createEmt("mk_rbCannon_a",Pos(0,0,0)); }
void JPEffectMgr::createAwardDemoEmt(bool both) {
    Pos zero(0,0,0);
    if (both) {
        createEmt("mk_kamifubuki_a",zero);
        createEmt("mk_kamifubuki_b",zero);
    } else createEmt("mk_kamifubuki_c",zero);
}
void JPEffectMgr::createCupStartDemoEmt() {
    if (gRaceInfo.mGpStageNo) return;
    Pos zero(0,0,0);
    switch (int(RCMGetCourse()->getCourseID())) {
        case 0x24: createEmt("mk_cdkfLuigi",zero); break;
        case 0x28: createEmt("mk_cdkfKbridge",zero); break;
        case 0x2b: createEmt("mk_cdkfWario",zero); break;
        case 0x33: createEmt("mk_cdkfSnow",zero); break;
    }
}
void JPEffectPerformer::setEffect(EffectType type,int kart,const Pos &pos,u8 variant) {
    auto *mgr=GetJPAMgr();
    if (!mgr) return;
    if(kart<0||kart>=RCMGetManager()->getKartNumber())return;
    // GM4P01 8022c35c..8022c398 compares the producer's player kind
    // against 4 (time trial ghost), not against 2 (AI in single-player GP).
    static const u8 ghostDraw[42]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1,1,1,1,0,0,1,1,1,0,0,0,0,0,1,1,0,0,0};
    if(unsigned(type)>=42||(!ghostDraw[unsigned(type)]&&RCMGetManager()->getKartInfo(kart)->isGhostKart()))return;
    // Landing helpers are also reached by KartStrat's original air branch.
    // They own the same permit check: do not claim the entry twice.
    if(type==3||(type>=7&&type<=11)){ddRetailLandFromJPA(int(type),kart,&pos);return;}
    if(!ddParticlePermit(kart,unsigned(type)))return;
    switch (int(type)) {
        case 14:makeWet(kart,pos,variant);break;
        case 40:makeParade(kart,pos);break;
        case 41:makeStartFoot(kart,pos);break;
        case 39:makeSand(kart,pos);break;
        case 16:case 17:
            if(auto e=mgr->createEmt("mk_dftFirechip_a",pos)){
                e->mpUserWork=(kart<<4)|(type==17);e->mEmitterCallback=&tireSand;
            }break;
        case 12:makeLost(kart,pos);break;
        case Effect_Unknown12:case Effect_Fireball:makeHit(type,kart,pos,variant);break;
        case Effect_Burn:makeRearBurn(kart,pos);break;
        // 8022b238 returns immediately. Boost trails are owned by stEffectMgr.
        case 23:break;
        case 24:case 26:
            for(int side=0;side<2;side++)if(ddRetailExhaustMatrix(kart,side,nullptr)){
                setEffect(EffectType(37),kart,pos,side);setEffect(EffectType(38),kart,pos,side);
            }break;
        case 20:case 21:case 29:case 30:case 32:case 37:case 38:makeDash(type,kart,pos,variant);break;
        case 25:tagStartDash(kart,pos);break;
        case 31:multiDash(kart,variant,pos,false);break;
        case 33:makeWake(kart,pos);break;
        case 34:makeRipple(kart,pos);break;
        case Effect_UnknownD:case Effect_UnknownF:case 27:case Effect_Star:
            makeBodyParticle(int(type),kart,pos,variant);break;
        case Effect_Unknown0:case Effect_Unknown1:case Effect_Unknown2:
        case Effect_Unknown4:case Effect_Unknown5:case Effect_Unknown6:
            makeImpact(int(type),kart,pos,variant);
            break;
    }
}

extern "C" void ddDeleteKartTireSand(int kart){
    if(unsigned(kart)>=8)return;
    for(auto &s:sandRefs[kart]){
        if(GetJPAMgr()&&ddSceneEmitterLive(s.e,s.ticket))GetJPAMgr()->deleteEmt(s.e);
        s={};
    }
}
void JPEffectPerformer::deleteKartEfctTireSand(int kart){ddDeleteKartTireSand(kart);}

extern "C" void ddDeleteKartWet(int k){
    if(unsigned(k)>=8)return;
    auto &s=wetRefs[k];if(ddSceneEmitterLive(s.e,s.ticket))s.e->becomeInvalidEmitter();
    s={};
}
void JPEffectPerformer::deleteKartEfctWet(int k){ddDeleteKartWet(k);}

// PAL 80227540. Use the same split-screen/camera and visibility policy as
// the other scene effects. Do not dereference a retired pool handle.
extern "C" bool ddFakeBoxFiltered(int k,JPABaseEmitter *e){
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();
    if(!race||!ctrl||!e)return false;
    const unsigned f=fxFlags(e),n=race->getStatusNumber();
    return (!race->isLANMode() && (((f&2)&&n>1)||
        (n<29&&(f&(1u<<(n+3)))&&!ctrl->CheckCamera(k)))) ||
        ((f&1)&&!wetVisible(k));
}

#include "JSystem/JParticle/JPATexture.h"
extern "C" {
#include "texture.h"
void ddWarmImage123(const DDImage*);
}
// Only the active race's shared world/HUD bank. No texture load or GX bind.
extern "C" void ddWarmJPA123(){
    static_assert(sizeof(DDImage)==32 && sizeof(GXTexObj)==32);
    auto fx=JPEffectMgr::getEffectMgr();
    if(!fx||!thunderManager)return;
    auto hud=fx->getEm2DMgr();
    if(!hud||hud->ridMax!=1||!hud->pResMgrAry)return;
    auto bank=hud->getResourceManager(0);
    if(!bank||!bank->pTexAry||bank->texMaxNum!=77||bank->texRegNum!=77||
        bank->resMaxNum!=289||bank->resRegNum!=289||
        thunderManager->ridMax!=1||!thunderManager->pResMgrAry||
        thunderManager->pResMgrAry[0]!=bank)return;
    static const struct Page {u8 index,fmt,w,h;u16 bytes;char name[20];} pages[]={
        {0,2,64,64,4096,"mk_hitmark02"},
        {1,3,64,64,8192,"mk_smoke_m"},
        {14,2,64,64,4096,"mk_hitmark01"},
        {24,3,16,16,512,"mk_firechip01"},
        {47,0,64,64,2048,"mk_cloud01"},
        {54,1,64,64,4096,"mk_star02"},
        {56,3,16,8,256,"mk_particle1"},
        {57,3,64,64,8192,"mk_splash"}
    };
    for(const auto &p:pages){
        auto t=bank->pTexAry[p.index];
        if(!t||!t->mData||t->mTexture.getTexInfo()!=&t->mData->mResTIMG||
           __builtin_memcmp(t->mData->mName,p.name,20))continue;
        const auto raw=(const u8*)t->mData;
        unsigned magic,len;
        __builtin_memcpy(&magic,raw,4);__builtin_memcpy(&len,raw+4,4);
        if(magic!=0x54455831u||len!=64u+p.bytes||t->mTexture.mTexData!=raw+64)continue;
        DDImage im;
        __builtin_memcpy(&im,static_cast<const GXTexObj*>(&t->mTexture),sizeof im);
        if(im.data!=raw+64||im.fmt!=p.fmt||im.w!=p.w||im.h!=p.h||im.assetId||
           im.slot!=255||im.s||im.t||im.mip||im.min!=1||im.mag!=1)continue;
        ddWarmImage123(&im);
    }
}
