extern "C" {extern int ddPilot,ddCinema,ddHideTop,ddBattle,ddWantAuto; extern unsigned ddEdges; void ddARMStart(int);}
// Whole PAL rival controllers. The public headers keep opaque data arrays.
// Native state lives in those arrays, not at Gekko multiple-inheritance offsets.
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Sato/RivalKart.h"
#include "Sato/stMath.h"
#include "Sato/RivalBodyCtrl.h"
#include "Sato/RivalItemCtrl.h"
#include "Sato/RivalSpeedCtrl.h"
#include "Sato/ObjUtility.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "Osako/kartPad.h"
#include "JSystem/JKernel/JKRHeap.h"
using JGeometry::TVec3f;
namespace {
struct Navigation {
    CLPointController line;
    TVec3f goal;
    float steering,angle;
    bool blocked,unstable;
    unsigned drift,swap,wall;
    bool initialized;
};
struct Drive { float accel,base,limit; bool stopped; RivalKart *kart; };
struct Use { ItemObj *item; unsigned delay,age; bool front,sequence,active; };
static_assert(sizeof(Navigation)<=sizeof(RivalBodyCtrl::_20));
static_assert(sizeof(Drive)<=sizeof(RivalSpeedCtrl::_20));
static_assert(sizeof(Use)<=sizeof(RivalItemCtrl::_20));
Navigation &nav(RivalBodyCtrl *b){return *reinterpret_cast<Navigation*>(b->_20);}
Drive &drive(RivalSpeedCtrl *s){return *reinterpret_cast<Drive*>(s->_20);}
Use &use(RivalItemCtrl *i){return *reinterpret_cast<Use*>(i->_20);}
int rankOrder[8],topPlayer,lowestPlayer;
float distance[8],courseRatio,curveRatio;
int nKarts(){int n=RCMGetManager()->getKartNumber();return n>8?8:n;}
int nPlayers(){return RCMGetManager()->mRaceInfo->getPlayerKartNumber();}
KartGamePad *pad(RivalKart *k){return GetKartCtrl()->GetDriveCont(k->mNo);}
float clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}

void hold(RivalKart *k,u32 mask){if(auto p=pad(k))p->mButtons.mButton|=mask;}
void tap(RivalKart *k,u32 mask){if(auto p=pad(k))p->mButtons.mTrigger|=mask;}
int courseIndex(unsigned id){
    // PAL jump table 803621c0.
    static constexpr u8 index[]={2,1,6,0,5,10,19,4,9,7,12,13,11,19,14,19,15,3,8,19,19,19,19,19,19,19,19,16,17,18,19};
    return id-0x21u<sizeof index?index[id-0x21]:0;
}
int half(const u8 *p){return s16((p[0]<<8)|p[1]);}
}
u32 RivalBodyCtrl::sCommonFlgs;
// Deal by counts, never by menu position. Keep the stock PAL ordering
// (including the random draw for each unseeded CPU).
extern "C" unsigned ddCPU246;
static unsigned char custom246[8];
static unsigned deal246(unsigned bits,int slot){
    int counts[6]={};
    for(int i=0;i<7;++i,bits>>=3){
        unsigned c=bits&7;
        if(!c||c>5)return 0;
        ++counts[c];
    }
    for(int c=1;c<=5;++c)if((slot-=counts[c])<=0)return c;
    return 0;
}
static unsigned char normal246[8];
static int seed246(unsigned color,int slot){
    static constexpr unsigned char rank[]={0,1,1,3,5,7};
    if(color==2&&slot==2)return 2;
    return rank[color];
}
// Keep the second principal rival's increase reversible, including after
// the field was configured with additional high-ranked drivers.
static int initial246(unsigned c,int slot,bool boost){
    return boost&&slot==2&&(c==2||c==3)?1:seed246(c,slot);
}
static unsigned skill246(int id,int current){
    if(unsigned(id)>=8||!custom246[id])return 0;
    if(custom246[id]==1)return 1;
    return current<=2?2:custom246[id];
}
static unsigned itemDelay246(unsigned delay,unsigned skill){
    static constexpr unsigned scale[]={100,70,100,110,125,150};
    return (delay*scale[skill]+50)/100;
}
// PAL RankParam: 8024312c / 80243160. One object per kart, owned by the
// speed actor and read by the body actor (80246cac..80246cc4). Not a
// second per-kart random seed. Race initialization supplies the allocated rank.
namespace ddgp {
struct RankParam { int allocated,base,effective; float adjustment; };
static_assert(sizeof(RankParam)==16,"PPC RankParam payload");
struct RankSlot { RivalKart *owner;RankParam shared; int speedOrder; };
static RankSlot ranks[8];
static unsigned validRankCount215;
static bool primary[8],strengthening[8];
struct RankInput {int count,mode,finished,human,totalOrder,cpuOrder,bodyPhase,blocked,confused,rankByPlace[3];float progress;};
static RankSlot* slot(RivalKart*k){return k&&unsigned(k->mNo)<8?&ranks[k->mNo]:nullptr;}
static RankParam* source(RivalKart*k){auto s=slot(k);return s&&s->owner==k?&s->shared:nullptr;}
}
extern "C" __attribute__((noinline)) void ddRivalRankReset(ddgp::RankParam* r,int allocated){r->allocated=allocated;r->base=allocated;r->effective=allocated;r->adjustment=0.f;}
extern "C" __attribute__((noinline)) void ddRivalRankAttach(RivalKart* kart,int allocated){
    auto s=ddgp::slot(kart);if(!s)return;ddgp::validRankCount215=0;s->owner=kart;s->speedOrder=-1;ddRivalRankReset(&s->shared,allocated);
    auto race=RCMGetManager();int first=RivalSpeedCtrl::sComStrengthState==0&&RivalSpeedCtrl::sComWeakPointSwapFlg?1:0;
    ddgp::primary[kart->mNo]=(ddPilot&&kart->mNo==0)||race&&race->mRaceInfo&&kart->mNo==race->mRaceInfo->mRivalKarts[first];
    ddgp::strengthening[kart->mNo]=RivalSpeedCtrl::sComStrengthState==2;
}
// The retail controller's rank projection only; its separate speed and catch-up
// scalars after 80247b20 are not replaced or silently counted as restored.
extern "C" __attribute__((noinline)) void ddRivalRankStep(ddgp::RankSlot* rows,int id,const ddgp::RankInput* v){
    if(unsigned(id)>=unsigned(v->count)||v->count>8)return;
    auto &slot=rows[id];auto &r=slot.shared;
    slot.speedOrder=v->finished||v->human?v->totalOrder:v->cpuOrder;
    if(v->bodyPhase==3||v->bodyPhase==2||v->blocked||v->confused||v->mode==1)return;
    if((rows!=ddgp::ranks||!custom246[id])&&((r.base>2&&slot.speedOrder>2)||v->finished))r.effective=slot.speedOrder;
    if((rows==ddgp::ranks&&(custom246[id]==1||(ddPilot&&id==0)))||v->progress<.5f||r.base!=1||v->totalOrder<4)return;
    for(int j=0;j<3;j++){
        int rival=v->rankByPlace[j];
        if(rival<0||rival>=v->count)continue;
        auto &other=rows[rival].shared;
        if(other.base!=2)continue;
        r.base=2;r.effective=2;other.base=1;other.effective=1;break;
    }
}
// Live host adapter. Order is reconstructed from individual checkers, rather
// than treating slot number as race position. PAL rankByPlace is keyed by
// official 1-based race rank; the second pass omits human main pads.
namespace ddgp {
struct Drift {int state; bool live;CLPoint* target;unsigned char age,wait;};
static Drift drift[8];
}
extern "C" __attribute__((noinline)) const ddgp::RankParam* ddRivalEffectiveRank(RivalKart*k){return ddgp::source(k);}
extern "C" __attribute__((noinline)) ddgp::Drift* ddRivalDrift(RivalKart*k){return k&&unsigned(k->mNo)<8?&ddgp::drift[k->mNo]:nullptr;}
// PAL 80247d80: the final-lap renewal dissolves the extra rank-one CPU boost.
extern "C" __attribute__((noinline)) void ddRivalRankFinalLap(ddgp::RankParam*r,bool isHuman,bool isPrimary){
    if(!isHuman&&!isPrimary&&r->base==1){r->effective=2;r->base=2;}
}
extern "C" __attribute__((noinline)) void ddRivalRankTick(RivalKart*k,bool navBlocked,bool confused){
    auto rr=RCMGetManager();auto mine=ddgp::slot(k);auto sr=ddgp::source(k);auto ds=ddRivalDrift(k);
    if(!rr||!mine||!sr||!ds)return;int count=rr->getKartNumber();if(count<=0||count>8||k->mNo>=count)return;
    auto own=rr->getKartChecker(k->mNo);if(!own)return;
    ddgp::RankInput in={};in.count=count;in.mode=rr->mRaceInfo->getRaceMode();in.finished=rr->isRaceEnd()||own->isGoal();
    in.human=!(ddPilot&&k->mNo==0)&&rr->getKartInfo(k->mNo)->getPad(0)!=nullptr;
    if(RivalSpeedCtrl::sComStrengthState==2 && own->isFinalLapRenewal()){
        ddgp::strengthening[k->mNo]=false;
        if(custom246[k->mNo]){
            if(sr->allocated==1&&normal246[k->mNo]>1)sr->base=sr->effective=normal246[k->mNo];
        }else ddRivalRankFinalLap(sr,in.human,ddgp::primary[k->mNo]);
    }
    in.totalOrder=own->getRank();in.cpuOrder=-1;
    in.bodyPhase=ds->state;in.blocked=navBlocked;in.confused=confused;in.progress=own->getTotalUnitDist();
    int by[8]={-1,-1,-1,-1,-1,-1,-1,-1};
    for(int j=0;j<count;j++)if(auto c=rr->getKartChecker(j)){int pos=c->getRank();if(pos>0&&pos<=count)by[pos-1]=j;}
    int written=0;
    for(int j=0;j<count;j++){auto id=by[j];if(id<0)continue;auto info=rr->getKartInfo(id);if(!info||info->getPad(0))continue;
        ++written;if(id==k->mNo)in.cpuOrder=written;
    }
    for(int j=0;j<3;j++)in.rankByPlace[j]=by[j];
    if((in.finished||in.human?in.totalOrder:in.cpuOrder)<=0)return;
    ddRivalRankStep(ddgp::ranks,k->mNo,&in);
}

// The direct native entrypoints below only select the uploaded PAL single-player
// GP body controller. Award cameras/ending controllers keep their own vtables.
#include <stdint.h>
#include <math.h>
extern "C" double fma(double,double,double);
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" double ddCamGekkoSeedSquare(double);
// Rival route choice, PAL 802462B4 and 80226F00. Bind only the virtual
// dispatch of the rival-owned controller, leaving item paths independent.
static_assert(__builtin_offsetof(CrsData::SCLPoint,groupSetting)==0x15);
extern "C" __attribute__((noinline)) unsigned ddChooseRivalPoint(
    CLPointController *line,CLPoint *at,unsigned state){
    if(state==3 || !line || !at)return 0;
    const bool reverse=line->tstReverse();
    const int count=reverse ? at->getPrevPointNumber() : at->getNextPointNumber();
    if(count<=1 || count>4)return 0;
    unsigned valid[4],n=0;
    for(int j=0;j<count;++j){
        CLPoint *next=reverse ? at->getPrevPoint(j) : at->getNextPoint(j);
        const auto data=next ? next->getPointData() : nullptr;
        if(data && !data->groupSetting)valid[n++]=unsigned(j);
    }
    // 80226FE8..80226FF8: with any blocked exits and fewer than
    // two candidates, PAL clears the index even if slot 1 is eligible.
    if(n<=1)return 0;
    // getRandomMax has an inclusive upper bound. This draw also advances
    // stream 2 for subsequent CPU item and path decisions.
    return valid[stGetRnd(2)->getRandomMax(n-1)];
}
// Compare only paths from this fork to the same rejoin. Exclude nested
// forks, backwards/rescue paths and boost-only cuts with steep approaches.
static float length246(CLPoint *at,int exit,CLPoint **join,bool cut){
    auto p=at->getNextPoint(exit);
    float dist=0.f;
    for(int i=0;i<40&&p&&p->getPointData()&&at->getPointData();++i){
        TVec3f a,b;at->getPosition(&a);p->getPosition(&b);
        float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
        float step=__builtin_sqrtf(x*x+y*y+z*z);
        if(cut&&(step>7000.f||__builtin_fabsf(y)>step*.23f))return 0;
        dist+=step;
        if(p->getPrevPointNumber()>1){*join=p;return dist;}
        if(p->getNextPointNumber()!=1)return 0;
        at=p;p=p->getNextPoint(0);
    }
    return 0;
}
static unsigned route246(CLPoint *at,unsigned stock,unsigned color,bool boost,unsigned roll){
    if(!color||color>=5)return stock;
    static constexpr unsigned threshold[]={0,100,75,45,15,0};
    if(roll>=threshold[color])return stock;
    CLPoint *common=nullptr;
    float best=length246(at,stock,&common,false);
    if(!(best>0)||!common)return stock;
    unsigned choice=stock;
    for(int i=0;i<at->getNextPointNumber();i++){
        if(unsigned(i)==stock)continue;
        auto p=at->getNextPoint(i);
        if(!p||!p->getPointData())continue;
        auto flag=p->getPointData()->groupSetting;
        if(flag&&(!boost||color>2||flag!=1))continue;
        CLPoint *end=nullptr;
        float d=length246(at,i,&end,flag!=0);
        if(end==common&&d>0&&d<best*.98f){choice=i;best=d;}
    }
    return choice;
}
static unsigned select246(CLPointController *line,CLPoint *at,unsigned state,RivalKart *kart){
    unsigned stock=ddChooseRivalPoint(line,at,state);
    // Both Luigi layouts have parallel inner (1,4) and banked (2,5)
    // groups. On Luigi2 a join can occur at the *start* of both alternatives.
    if(kart&&unsigned(kart->mNo)<8&&custom246[kart->mNo]==1&&line&&at&&
       state!=3&&state!=5&&!line->tstReverse()&&at->getNextPointNumber()==2&&
       RCMGetCourse()->getCourseID()==LUIGI_CIRCUIT){
        auto left=at->getNextPoint(0),right=at->getNextPoint(1);
        if(left&&right&&left->getPointData()&&right->getPointData()){
            int a=left->getGroupID(),b=right->getGroupID();
            if((a==1&&b==2)||(a==4&&b==5))return 0;
            if((b==1&&a==2)||(b==4&&a==5))return 1;
        }
    }
    if(!kart||!line||!at||state||line->tstReverse()||at->getNextPointNumber()<2)return stock;
    auto rank=ddgp::source(kart);
    if(!rank||!kart->mBody||!kart->mBody->mTouchNum)return stock;
    unsigned c=skill246(kart->mNo,rank->base);
    if(!c||c==5)return stock;
    bool boost=kart->mBody->mBoostTimer>=35&&GetKartCtrl()->GetCarSpeed(kart->mNo)>100.f;
    return route246(at,stock,c,boost,stGetRnd(2)->getRandomMax(99));
}
namespace ddnav {
struct Actor {alignas(8) u8 ctx[0xc8],rk[0x48],speed[0x4c],item[0x44]; RivalKart* kart; RivalBodyCtrl* owner; bool ready,award,leaderRoute;};
static Actor actors[8];
template<class T> static T* p(uint32_t n){return reinterpret_cast<T*>(uintptr_t(n));}
template<class T> static uint32_t p32(T* v){return uint32_t(uintptr_t(v));}
template<class T> static T rd(uint32_t a){T v;__builtin_memcpy(&v,p<void>(a),sizeof v);return v;}
template<class T> static void wr(uint32_t a,T v){__builtin_memcpy(p<void>(a),&v,sizeof v);}
static uint8_t LD8(uint32_t a){return rd<uint8_t>(a);}
static uint16_t LD16(uint32_t a){return rd<uint16_t>(a);}
static int16_t LDS16(uint32_t a){return rd<int16_t>(a);}
static uint32_t LD32(uint32_t a){return rd<uint32_t>(a);}
static void ST32(uint32_t a,uint32_t v){wr(a,v);}
static uint64_t LD64(uint32_t a){return (uint64_t(LD32(a))<<32)|LD32(a+4);}
static void ST64(uint32_t a,uint64_t v){ST32(a,uint32_t(v>>32));ST32(a+4,uint32_t(v));}
static void ST16(uint32_t a,uint16_t v){wr(a,v);}
static void ST8(uint32_t a,uint8_t v){wr(a,v);}
static float LDF32(uint32_t a){return rd<float>(a);}
static void STF32(uint32_t a,float v){wr(a,v);}
struct CPU{uint32_t r[32];union{uint64_t u;double d;} f[32];double ps1[32];uint32_t lr,ctr;uint8_t cr[8];uint8_t xer_ca;Actor*live;};
static void psq_load(CPU*c,uint32_t ea,int fr,int w,int){c->f[fr].d=LDF32(ea);c->ps1[fr]=w?1.0:LDF32(ea+4);}
static void psq_store(CPU*c,uint32_t ea,int fr,int w,int){STF32(ea,float(c->f[fr].d));if(!w)STF32(ea+4,float(c->ps1[fr]));}
#define GCN_CLZ32(x) ((x)?__builtin_clz(x):32)
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
static unsigned CMPS(int32_t a,int32_t b){return a<b?8:a>b?4:2;}
static unsigned CMPU(uint32_t a,uint32_t b){return a<b?8:a>b?4:2;}
static unsigned FCMP(double a,double b){return a<b?8:a>b?4:a==b?2:1;}
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define RET() return

struct DDTuning {float field[4];const float*chance;};
static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return(int32_t)d;}
#define R(i) c->r[i]
#define SELF(T) p<T>(R(3))
static void ddSpeedReset(CPU*c){auto k=c->live->kart;if(k->getSpeedCtrl())k->getSpeedCtrl()->reset();}
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(c->f[1].d,c->f[2].d);}
static void fn_80178EB4(CPU*c){R(3)=p32(SELF(Course)->getFirstCLPoint(R(4)));}
static void fn_80189684(CPU*c){R(3)=SELF(RaceMgr)->getKartChecker(R(4))->isGoal();}
static void fn_801BFA18(CPU*c){int state=0;if(auto d=SELF(DriverModel))__builtin_memcpy(&state,d->_8c+0x1c,4);
    // Only the !=0 return is read by doChangeDriverCtrl. Original timer changes 1 vs 2, not zero.
    R(3)=state==0x80||state==0x82||(state>=0x84&&state<0x88);
}
static void fn_801ED108(CPU*c){R(3)=SELF(stRandom)->getRandomMax(R(4));}
static void fn_801ED444(CPU*c){R(3)=p32(stGetRnd(R(3)));}
static void fn_802099E8(CPU*c){R(3)=p32(SELF(ItemObjMgr)->getKartEquipItem(R(4),R(5)));}
static void fn_8020B4D8(CPU*c){R(3)=ItemObjMgr::getNowTandemDriverNum(R(3));}
static void fn_8022581C(CPU*c){ObjUtility::getKartPos(R(3),p<TVec3f>(R(4)));}
static void fn_802258E0(CPU*c){ObjUtility::getKartZdir(R(3),p<TVec3f>(R(4)));}
static void fn_8022592C(CPU*c){GetKartCtrl()->GetBodyVel(R(3),p<TVec3f>(R(4)));}
static void fn_80225C7C(CPU*c){int i=*p<int>(R(3));R(3)=!(ddPilot&&!i)&&RCMGetManager()->getKartInfo(i)->getPad(0)!=nullptr;}
static void fn_802B1430(CPU*c){c->f[1].d=SELF(KartCtrl)->GetCarSpeed(R(4));}
static void fn_802B14A0(CPU*c){R(3)=p32(SELF(KartCtrl)->GetDriveCont(R(4)));}
static void fn_802B1AE8(CPU*c){c->f[1].d=60.f;}
static void fn_802B21B0(CPU*c){SELF(KartCtrl)->SetUpMiniTurbo(R(4),R(5));}
static const float chance0[8]={0x1.99999a0000000p-2f,0x1.3333340000000p-2f,0x1.99999a0000000p-3f,0x1.99999a0000000p-4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f};
static const float chance1[8]={0x1.6666660000000p-1f,0x1.3333340000000p-1f,0x1.0000000000000p-1f,0x1.3333340000000p-2f,0x1.99999a0000000p-4f,0x0.0p+0f,0x0.0p+0f,0x0.0p+0f};
static const float chance2[8]={0x1.0000000000000p+0f,0x1.cccccc0000000p-1f,0x1.99999a0000000p-1f,0x1.3333340000000p-1f,0x1.99999a0000000p-2f,0x1.3333340000000p-2f,0x1.99999a0000000p-3f,0x1.99999a0000000p-4f};
static const DDTuning originalTuning[3]={{0x1.3333340000000p-2f,0x1.eb851e0000000p-1f,0x0.0p+0f,0x1.3333340000000p-1f,chance0},{0x1.6666660000000p-1f,0x1.dc28f60000000p-1f,0x1.0000000000000p-1f,0x1.99999a0000000p-3f,chance1},{0x1.0000000000000p+0f,0x1.cccccc0000000p-1f,0x1.0000000000000p+0f,0x0.0p+0f,chance2}};
static const DDTuning*gameTune(CPU*){unsigned lev=unsigned(RCMGetManager()->mRaceInfo->getRaceLevel());return &originalTuning[lev==0?0:lev==1?1:2];}
static void fn_802266E8(CPU*);
static void fn_80226764(CPU*);
static void fn_80226790(CPU*);
static void fn_80226854(CPU*);
static void fn_80226ADC(CPU*);
static void fn_80226B20(CPU*);
static void fn_80226E94(CPU*);
static void fn_80243378(CPU*);
static void fn_80245848(CPU*);
static void fn_802455C8(CPU*);
static void fn_80245548(CPU*);
static void fn_80245190(CPU*);
static void fn_80244E24(CPU*);
static void fn_80243858(CPU*);
static void fn_802439A0(CPU*);
static void fn_802439A4(CPU*);
static void fn_80243B64(CPU*);
static void fn_80243BA8(CPU*);
static void fn_80243CB0(CPU*);
static void fn_80243E58(CPU*);
static void fn_80243ECC(CPU*);
static void fn_80243F98(CPU*);
static void fn_802441B0(CPU*);
static void fn_8024435C(CPU*);
static void fn_8024442C(CPU*);
static void fn_80244978(CPU*);
static void fn_80244C6C(CPU*);
static void fn_80244F58(CPU*);
static void fn_80245BC4(CPU*);
static void fn_80245DB0(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_801EBB10(CPU*);
static void fn_801EBBC0(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA04C(CPU*);
static void fn_80226A4C(CPU*);
static void fn_802463AC(CPU*);
static void fn_80246510(CPU*);
static void fn_802466A4(CPU*);
static void fn_802467DC(CPU*);
static const uint32_t table_80361ecc[]={0x80243420u,0x80243438u,0x80243438u,0x8024342cu,0x80243420u,0x8024342cu,0x80243420u,0x80243438u};
static void fn_802266E8(CPU* c) {
c->r[0] = 0x0u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
ST32((c->r[3] + (uint32_t)8), c->r[0]); 
ST32((c->r[3] + (uint32_t)4), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[0].d); } 
ST8((c->r[3] + (uint32_t)36), c->r[0]); 
RET();
}
static void fn_80226764(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = LD32((c->r[4] + (uint32_t)8));
ST32((c->r[3] + (uint32_t)8), c->r[0]); 
ST32((c->r[3] + (uint32_t)4), c->r[4]); 
c->lr = 0x80226780u; fn_80226B20(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80226790(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->f[31].u = c->f[1].u;
c->r[31] = 0x0u;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802267DC; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_802267EC;
L_802267DC:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_802267EC:
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x80226828u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
if ((!CRB(0))) { goto L_80226834; }
c->r[31] = 0x1u;
L_80226834:
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_80226854(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = 0x0u;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80226898; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
goto L_802268A8;
L_80226898:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
L_802268A8:
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[6] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 0, 0); }
c->r[3] = c->r[30] + (uint32_t)12;
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
c->r[4] = c->r[6];
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)8;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[6]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[6] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->lr = 0x802268E4u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802268ECu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[30] + (uint32_t)16); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[30] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x80226914u; fn_80026AE0(c);
c->f[2].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[1].d = c->ps1[1] = 0x1.ca5dc20000000p+5;
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+6;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80226930; }
c->r[31] = 0x1u;
L_80226930:
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80226ADC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)4));
ST32((c->r[3] + (uint32_t)8), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)8));
c->lr = 0x80226B00u; fn_80226E94(c);
ST32((c->r[31] + (uint32_t)4), c->r[3]); 
c->r[3] = c->r[31];
c->lr = 0x80226B0Cu; fn_80226B20(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80226B20(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80226B74; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
goto L_80226B80;
L_80226B74:
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
L_80226B80:
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80226BAC; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_80226BBC;
L_80226BAC:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_80226BBC:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)12;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x80226BECu; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[31] + (uint32_t)12;
c->r[5] = c->r[31] + (uint32_t)24;
c->lr = 0x80226BFCu; fn_800AA504(c);
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80226E94(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
;
;
;
c->r[3]=select246(p<CLPointController>(c->r[3]),p<CLPoint>(c->r[4]),LD32(p32(c->live->ctx)+0x84),c->live->kart);
c->r[0] = LD8((c->r[30] + (uint32_t)36));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80226ED8; }
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[31], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)8));
goto L_80226EE4;
L_80226ED8:
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[31], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)24));
L_80226EE4:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80243378(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[31] = LD32((c->r[4] + (uint32_t)68));
c->lr = 0x80243398u; fn_80245848(c);
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->lr = 0x802433A0u; fn_802266E8(c);
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = c->r[31];
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->lr = 0x802433B0u; fn_80178EB4(c);
c->r[4] = c->r[3];
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->lr = 0x802433BCu; fn_80226764(c);
c->r[3] = c->r[30];
;
;
;
fn_802455C8(c);
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->r[4]=p32(RCMGetManager());
c->r[0] = LD32((c->r[3] + (uint32_t)56));
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->r[3] = (uint32_t)((int32_t)c->r[0] * 24);
c->r[0] = c->r[3] + (uint32_t)48;
c->r[3] = LD32((c->r[4] + c->r[0]));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802433FC; }
c->r[0] = LD32(c->r[3]);
goto L_80243400;
L_802433FC:
c->r[0] = 0xFFu;
L_80243400:
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((CRB(1))) { goto L_80243440; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_80361ecc);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x80243420u: goto L_80243420; case 0x8024342Cu: goto L_8024342C; case 0x80243438u: goto L_80243438; default: return; }
L_80243420:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+1;
{ uint32_t ea = (c->r[30] + (uint32_t)140); STF32(ea, c->f[0].d); } 
goto L_80243440;
L_8024342C:
c->f[0].d = c->ps1[0] = 0x1.4ccccc0000000p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)140); STF32(ea, c->f[0].d); } 
goto L_80243440;
L_80243438:
c->f[0].d = c->ps1[0] = 0x1.19999a0000000p+1;
{ uint32_t ea = (c->r[30] + (uint32_t)140); STF32(ea, c->f[0].d); } 
L_80243440:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}


static void fn_80245848(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = 0x0u;
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
ST8((c->r[3] + (uint32_t)157), c->r[0]); 
c->r[3] = 0x2u;
ST8((c->r[31] + (uint32_t)156), c->r[0]); 
ST8((c->r[31] + (uint32_t)164), c->r[0]); 
ST8((c->r[31] + (uint32_t)165), c->r[0]); 
ST8((c->r[31] + (uint32_t)166), c->r[0]); 
ST8((c->r[31] + (uint32_t)167), c->r[0]); 
ST32((c->r[31] + (uint32_t)172), c->r[0]); 
ST32((c->r[31] + (uint32_t)184), c->r[0]); 
ST8((c->r[31] + (uint32_t)199), c->r[0]); 
ST32((c->r[31] + (uint32_t)176), c->r[0]); 
c->lr = 0x80245890u; fn_801ED444(c);
c->r[4] = 0x3E8u;
c->lr = 0x80245898u; fn_801ED108(c);
c->r[3] = c->r[3] + (uint32_t)300;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
ST32((c->r[31] + (uint32_t)180), c->r[3]); 
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)180), c->r[3]); 
{ uint32_t ea = (c->r[31] + (uint32_t)188); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)192); STF32(ea, c->f[0].d); } 
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
ST8((c->r[31] + (uint32_t)196), c->r[0]); 
ST8((c->r[31] + (uint32_t)197), c->r[0]); 
ST8((c->r[31] + (uint32_t)198), c->r[0]); 
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802455C8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80245614; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
goto L_80245624;
L_80245614:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
L_80245624:
c->r[4] = LD32((c->r[31] + (uint32_t)36));
c->r[0] = 0x0u;
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)52); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)52); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)76); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)108); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)104); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)120); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)116); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)112); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)124); STF32(ea, c->f[2].d); } 
ST32((c->r[31] + (uint32_t)168), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); STF32(ea, c->f[0].d); } 
ST32((c->r[31] + (uint32_t)128), c->r[0]); 
c->r[4] = LD32((c->r[31] + (uint32_t)36));
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->r[4] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t ea = (c->r[4] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)144); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[2].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)36));
c->r[4] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[5] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = LD32((c->r[4] + (uint32_t)56));
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->lr = 0x802456D4u; fn_80225C7C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80245820; }
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)72;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x802456ECu; fn_8022581C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)12;
c->r[30] = 0x1u;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80245700u; fn_8022581C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80245730; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
goto L_80245740;
L_80245730:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
L_80245740:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)24;
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x80245770u; fn_801EBB10(c);
c->r[6] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = c->r[1] + (uint32_t)60;
c->r[4] = c->r[1] + (uint32_t)24;
c->r[5] = c->r[1] + (uint32_t)36;
{ uint32_t ea = (c->r[6] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
c->lr = 0x80245794u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802457A8; }
c->r[30] = 0x0u;
L_802457A8:
c->cr[0] = CMPS((int32_t)c->r[30], 1);
if ((!CRB(2))) { goto L_802457C8; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
L_802457C8:
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[4] = c->r[1] + (uint32_t)72;
c->lr = 0x802457D4u; fn_80226A4C(c);
c->f[31].u = c->f[1].u;
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_802457E8; }
c->f[31].d = c->ps1[31] = 0x0.0p+0;
L_802457E8:
{ double v = (double)(float)(c->f[31].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_store(c, ea, 0, 1, 0); } 
L_80245820:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)148), c->r[0]); 
ST32((c->r[31] + (uint32_t)152), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_80245548(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
if ((!CRB(2))) { goto L_8024556C; }
c->r[31] = LD32((c->r[4] + (uint32_t)24));
L_8024556C:
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->lr = 0x80245574u; fn_802266E8(c);
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[4] = c->r[31];
c->lr = 0x80245580u; fn_80226764(c);
c->r[3] = c->r[30];
;
;
;
fn_802455C8(c);
c->r[3] = c->r[30];
c->lr = 0x8024559Cu; fn_80245848(c);
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)68));
;
;
;
ddSpeedReset(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}

static void fn_80245190(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(2))) { goto L_802451B8; }
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_802452A0; }
L_802451B8:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
c->r[30] = 0x0u;
if ((!CRB(2))) { goto L_802451C8; }
c->r[30] = 0x4u;
L_802451C8:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)32;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x802451D8u; fn_8022581C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
c->lr = 0x80245208u; fn_801EBB10(c);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
c->f[1].d = c->ps1[1] = 0x1.3333340000000p-2;
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
c->lr = 0x80245228u; fn_80245DB0(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80245238u; fn_802258E0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->lr = 0x80245248u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80245258u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x80245260u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x80245288u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8024539C; }
ST32((c->r[31] + (uint32_t)132), c->r[30]); 
goto L_8024539C;
L_802452A0:
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[6] = 0x0u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->r[8] = c->r[3] + (uint32_t)160;
c->r[0]=uint32_t(0);
c->r[7] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[5]=uint32_t(22546432);
c->r[7] = LD32((c->r[8] + c->r[7]));
c->r[8] = LD32((c->r[7] + (uint32_t)1396));
c->r[7] = LD32((c->r[7] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[8];
c->r[5] = c->r[5] & c->r[7];
c->r[5] = c->r[5] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[5] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80245328; }
c->r[5] = 0x400u;
c->r[0] = c->r[8] & c->r[6];
c->r[5] = c->r[7] & c->r[5];
c->r[5] = c->r[5] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[5] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80245328; }
c->lr = 0x80245304u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80245328; }
c->r[3] = LD32((c->r[31] + (uint32_t)184));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)184), c->r[0]); 
c->r[0]=uint32_t(5);
ST8((c->r[31] + (uint32_t)199), c->r[0]); 
goto L_80245350;
L_80245328:
c->r[3] = LD8((c->r[31] + (uint32_t)199));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80245350; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)199), c->r[0]); 
c->r[0] = LD8((c->r[31] + (uint32_t)199));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_80245350; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)184), c->r[0]); 
L_80245350:
c->r[3] = LD32((c->r[31] + (uint32_t)184));
c->r[0]=uint32_t(120);
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_8024539C; }
c->r[3] = 0x3u;
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)132), c->r[3]); 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
ST8((c->r[3] + (uint32_t)36), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->lr = 0x8024537Cu; fn_80226ADC(c);
c->r[3] = c->r[31];
c->r[4] = 0x1u;
;
;
;
if(c->live->award){if(c->live->leaderRoute)fn_802463AC(c);else c->r[3]=0;}else fn_80243858(c);
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)184), c->r[0]); 
L_8024539C:
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_80244E24(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(2))) { goto L_80244F44; }
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->r[0] = c->r[0] & 0x80u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80244F44; }
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = c->r[1] + (uint32_t)32;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[4] = LD32((c->r[4] + (uint32_t)32));
{ uint32_t ea = (c->r[4] + (uint32_t)608); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->lr = 0x80244E78u; fn_801EBB10(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80244E88u; fn_8022581C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80244EB0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)192); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80244EE0; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_80244EE4;
L_80244EE0:
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_80244EE4:
c->lr = 0x80244EE8u; fn_80226790(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80244F04; }
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80244EFCu; fn_80226854(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80244F24; }
L_80244F04:
c->r[3] = c->r[31];
c->r[4] = 0x0u;
;
;
;
if(c->live->award){if(c->live->leaderRoute)fn_802463AC(c);else c->r[3]=0;}else fn_80243858(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80244F44; }
L_80244F24:
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x80244F2Cu; fn_801EBB10(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)20;
;
;
;
if(c->live->award)fn_80246510(c);else fn_80244F58(c);
L_80244F44:
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80243858(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
c->r[0] = LD32((c->r[3] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(2))) { goto L_80243898; }
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[4] = 0x0u;
c->r[0] = 0x5u;
ST8((c->r[3] + (uint32_t)36), c->r[4]); 
ST32((c->r[30] + (uint32_t)132), c->r[0]); 
L_80243898:
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x802438A8u; fn_8022581C(c);
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x802438B4u; fn_80226A4C(c);
c->f[31].u = c->f[1].u;
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->lr = 0x802438C0u; fn_80226ADC(c);
c->r[5] = LD32((c->r[30] + (uint32_t)36));
c->r[3] = c->r[30];
c->f[1].d = c->ps1[1] = 0x1.0000000000000p-1;
c->r[4] = c->r[30] + (uint32_t)40;
c->r[5] = LD32((c->r[5] + (uint32_t)4));
c->r[5] = LD32((c->r[5] + (uint32_t)4));
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->lr = 0x802438E8u; fn_80243B64(c);
c->r[3] = c->r[30];
c->r[4] = c->r[30] + (uint32_t)144;
c->r[5] = 0x0u;
c->lr = 0x802438F8u; fn_80243F98(c);
c->r[3] = c->r[30];
c->lr = 0x80243900u; fn_80245BC4(c);
c->r[0] = LD32((c->r[30] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80243918; }
c->r[3] = c->r[30];
c->lr = 0x80243914u; fn_802439A0(c);
goto L_80243974;
L_80243918:
c->f[1].u = c->f[31].u;
c->r[3] = c->r[30];
c->lr = 0x80243924u; fn_802439A4(c);
c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80243940; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)88); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)96); STF32(ea, c->f[0].d); } 
goto L_80243960;
L_80243940:
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)64); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)88); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)72); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)96); psq_store(c, ea, 0, 1, 0); } 
L_80243960:
c->r[3] = LD32((c->r[30] + (uint32_t)36));
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)52); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)60); STF32(ea, c->f[0].d); } 
L_80243974:
c->r[3] = c->r[30];
c->r[4] = c->r[30] + (uint32_t)76;
c->lr = 0x80243980u; fn_80243ECC(c);
c->r[3] = 0x1u;
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802439A0(CPU* c) {
RET();
}
static void fn_802439A4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[5] = LD32((c->r[3] + (uint32_t)36));
c->r[4] = LD32((c->r[5] + (uint32_t)4));
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->r[0] = LD8((c->r[4] + (uint32_t)20));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80243A60; }
{ uint32_t ea = (c->r[5] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
if ((!CRB(1))) { goto L_80243A00; }
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_80243A00:
c->r[3] = c->r[0] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
c->f[2].d = 0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 1, 0); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[3].d), v1 = (double)(float)(c->ps1[2] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
goto L_80243B48;
L_80243A60:
c->r[4] = c->r[31] + (uint32_t)64;
c->lr = 0x80243A68u; fn_80243BA8(c);
c->r[3] = LD8((c->r[31] + (uint32_t)157));
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
c->r[3] = LD8((c->r[31] + (uint32_t)157));
c->r[0] = LD8((c->r[31] + (uint32_t)156));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_80243B24; }
c->r[0] = 0x0u;
c->r[3] = 0x2u;
ST8((c->r[31] + (uint32_t)157), c->r[0]); 
c->lr = 0x80243A94u; fn_801ED444(c);
c->r[4]=uint32_t(1);
c->lr = 0x80243A9Cu; fn_801ED108(c);
ST8((c->r[31] + (uint32_t)156), c->r[3]); 
c->r[3] = 0x2u;
c->lr = 0x80243AA8u; fn_801ED444(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
c->f[3].d = c->ps1[3] = 0x1.0000000000000p+1;
c->r[4] = c->r[4] + 0x3C6F0000u;
c->r[0] = c->r[4] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->f[4].d = c->ps1[4] = 0x1.3333340000000p-3;
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[0] | 0x3F800000u;
c->f[5].d = c->ps1[5] = 0x1.6666660000000p-1;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, -c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->cr[0] = FCMP(c->f[0].d, c->f[5].d);
if ((!CRB(1))) { goto L_80243B20; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80243B1C; }
c->f[1].u = c->f[5].u;
goto L_80243B20;
L_80243B1C:
c->f[1].u = c->f[5].u ^ 0x8000000000000000ull;
L_80243B20:
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[1].d); } 
L_80243B24:
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_load(c, ea, 2, 0, 0); }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)72); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); psq_store(c, ea, 0, 1, 0); } 
L_80243B48:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80243B64(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243B94; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
L_80243B94:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
RET();
}
static void fn_80243BA8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)76), c->r[31]); 
c->r[31] = c->r[4];
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->r[4] = LD32((c->r[3] + (uint32_t)36));
c->r[4] = LD32((c->r[4] + (uint32_t)8));
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_80243C00; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_80243C0C;
L_80243C00:
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
L_80243C0C:
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243C3C; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_80243C4C;
L_80243C3C:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_80243C4C:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->lr = 0x80243C7Cu; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x80243C8Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)76));
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_80243CB0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)124), c->r[31]); 
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243D08; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
goto L_80243D14;
L_80243D08:
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
L_80243D14:
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243D44; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
goto L_80243D54;
L_80243D44:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
L_80243D54:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->lr = 0x80243D84u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80243D94u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[0].d); } 
c->lr = 0x80243DB4u; fn_801EBBC0(c);
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243DE4; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); } 
goto L_80243DF4;
L_80243DE4:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
L_80243DF4:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)80;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80243E04u; fn_8022581C(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 1, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 2, 0, 0); } 
c->r[31] = LD32((c->r[1] + (uint32_t)124));
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[0].d), v1 = (double)(float)(c->ps1[3] * c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[2], c->ps1[3])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[0].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_80243E58(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->f[31].u = c->f[1].u;
c->lr = 0x80243E7Cu; fn_80243CB0(c);
c->f[2].d = c->ps1[2] = 0x1.47ae140000000p-7;
c->f[3].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80243EAC; }
c->r[3] = 0x1u;
goto L_80243EB0;
L_80243EAC:
c->r[3] = 0x0u;
L_80243EB0:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80243ECC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->r[5] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->cr[0] = CMPU(c->r[5], 0x0u);
if ((CRB(2))) { goto L_80243F10; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_80243F20;
L_80243F10:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_80243F20:
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80243F48; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_80243F58;
L_80243F48:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_80243F58:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[4];
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
c->lr = 0x80243F88u; fn_801EBBC0(c);
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80243F98(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[5]; SET_CR0(c->r[0]);
ST32((c->r[1] + (uint32_t)108), c->r[31]); 
c->r[31] = c->r[4];
c->r[4] = 0x0u;
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
if ((CRB(0))) { goto L_80244194; }
c->r[5] = (uint32_t)(int32_t)(int16_t)c->r[5];
goto L_80243FD0;
L_80243FC8:
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->r[4] = c->r[4] + (uint32_t)1;
L_80243FD0:
c->r[0] = c->r[4] & 0xFFu;
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[5]);
if ((CRB(0))) {  goto L_80243FC8; }
goto L_80243FF8;
goto L_80243FEC;
L_80243FE4:
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[4] = c->r[4] + (uint32_t)1;
L_80243FEC:
c->r[0] = c->r[4] & 0xFFu;
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[5]);
if ((CRB(0))) {  goto L_80243FE4; }
L_80243FF8:
c->r[5] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = LD32((c->r[3] + (uint32_t)24));
c->cr[0] = CMPU(c->r[5], 0x0u);
c->r[3] = LD32((c->r[3] + (uint32_t)8));
if ((CRB(2))) { goto L_80244028; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
goto L_80244038;
L_80244028:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
L_80244038:
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80244060; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
goto L_80244070;
L_80244060:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
L_80244070:
c->r[3] = LD32((c->r[4] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80244098; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
goto L_802440A8;
L_80244098:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
L_802440A8:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 4, 1, 0); }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 3, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->lr = 0x80244104u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)32;
c->lr = 0x8024410Cu; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x8024411Cu; fn_800AA504(c);
c->cr[0] = CMPU(c->r[31], 0x0u);
if ((CRB(2))) { goto L_80244174; }
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80244134u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x8024413Cu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x80244164u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.ca5dc20000000p+5;
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
L_80244174:
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8024418C; }
c->r[3] = 0x0u;
goto L_8024419C;
L_8024418C:
c->r[3] = 0x1u;
goto L_8024419C;
L_80244194:
c->r[5] = (uint32_t)(int32_t)(int16_t)c->r[5];
 goto L_80243FEC;
L_8024419C:
c->r[0] = LD32((c->r[1] + (uint32_t)116));
c->r[31] = LD32((c->r[1] + (uint32_t)108));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)112;
RET();
}
static void fn_802441B0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_80244348; }
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->r[0] = c->r[0] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802441FC; }
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_802441EC; }
c->lr = 0x802441ECu; fn_80244C6C(c);
L_802441EC:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
ST32((c->r[31] + (uint32_t)128), c->r[0]); 
goto L_80244348;
L_802441FC:
c->r[6] = LD32((c->r[31] + (uint32_t)132));
{ uint64_t t = (uint64_t)(uint32_t)~c->r[6] + (uint32_t)1 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[5] = c->r[0] ? (uint32_t)GCN_CLZ32(c->r[0]) : 32;
c->r[0] = ROTL(c->r[5], 27) & 0xFFu; SET_CR0(c->r[0]);
c->r[0] = ROTL(c->r[5], 27) & 0x7FFFFFFu;
if ((!CRB(2))) { goto L_8024421C; }
c->cr[0] = CMPS((int32_t)c->r[6], 2);
if ((!CRB(2))) { goto L_802442D0; }
L_8024421C:
c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80244230; }
c->r[3] = LD8((c->r[31] + (uint32_t)164));
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)164), c->r[0]); 
L_80244230:
c->r[3] = LD8((c->r[31] + (uint32_t)164));
c->r[0] = LD8((c->r[31] + (uint32_t)165));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((CRB(1))) { goto L_8024424C; }
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80244348; }
L_8024424C:
c->r[3] = LD32((c->r[31] + (uint32_t)128));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD16((c->r[3] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_8024428C; }
if ((!CRB(0))) { goto L_802442A8; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(0))) { goto L_80244270; }
goto L_802442A8;
L_80244270:
c->r[0] = 0x0u;
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)152), c->r[0]); 
c->r[4] = 0x1u;
c->r[5] = LD32((c->r[31] + (uint32_t)128));
c->lr = 0x80244288u; fn_8024442C(c);
goto L_802442C4;
L_8024428C:
c->r[0] = 0x1u;
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)152), c->r[0]); 
c->r[4] = 0x1u;
c->r[5] = LD32((c->r[31] + (uint32_t)128));
c->lr = 0x802442A4u; fn_8024442C(c);
goto L_802442C4;
L_802442A8:
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_802442BC; }
c->r[3] = c->r[31];
c->lr = 0x802442BCu; fn_80244C6C(c);
L_802442BC:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
L_802442C4:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)128), c->r[0]); 
goto L_80244348;
L_802442D0:
c->lr = 0x802442D4u; fn_8024435C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80244348; }
c->r[3] = LD32((c->r[31] + (uint32_t)128));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD16((c->r[3] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(2))) { goto L_80244328; }
if ((!CRB(0))) { goto L_80244348; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(0))) { goto L_80244300; }
goto L_80244348;
L_80244300:
c->r[3] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)132), c->r[3]); 
c->r[3] = 0x2u;
ST8((c->r[31] + (uint32_t)164), c->r[0]); 
c->lr = 0x80244318u; fn_801ED444(c);
c->r[4]=uint32_t(5);
c->lr = 0x80244320u; fn_801ED108(c);
ST8((c->r[31] + (uint32_t)165), c->r[3]); 
goto L_80244348;
L_80244328:
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_8024433C; }
c->r[3] = c->r[31];
c->lr = 0x8024433Cu; fn_80244C6C(c);
L_8024433C:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
ST32((c->r[31] + (uint32_t)128), c->r[0]); 
L_80244348:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024435C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[4];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[31] = 0x0u;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80244384u; fn_8022581C(c);
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802443AC; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_802443BC;
L_802443AC:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_802443BC:
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x802443F8u; fn_800AA4A0(c);
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80244414; }
c->r[31] = 0x1u;
L_80244414:
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_8024442C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-320); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)324), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)288); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0] = 0x2u;
ST32((c->r[3] + (uint32_t)132), c->r[0]); 
c->r[0] = 0x0u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[31] = c->r[5];
ST8((c->r[3] + (uint32_t)196), c->r[0]); 
ST8((c->r[3] + (uint32_t)197), c->r[0]); 
c->r[0] = LD32((c->r[3] + (uint32_t)172));
c->r[0] = c->r[0] & 0xFFFFFDFFu;
ST32((c->r[3] + (uint32_t)172), c->r[0]); 
c->r[3]=p32(gameTune(c));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(1))) { goto L_80244514; }
c->r[3] = 0x2u;
c->lr = 0x802444A8u; fn_801ED444(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
c->r[4] = c->r[4] + 0x3C6F0000u;
c->r[0] = c->r[4] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
c->r[0] = c->r[0] | 0x3F800000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[27].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80244514; }
c->r[0] = LD32((c->r[30] + (uint32_t)172));
c->r[3] = 0x2u;
c->r[0] = c->r[0] | 0x200u;
ST32((c->r[30] + (uint32_t)172), c->r[0]); 
c->lr = 0x80244500u; fn_801ED444(c);
c->r[4]=uint32_t(5);
c->lr = 0x80244508u; fn_801ED108(c);
c->r[0]=uint32_t(15);
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
ST8((c->r[30] + (uint32_t)198), c->r[0]); 
L_80244514:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[28] = 0xFFFFFFFFu;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[29] = LD16((c->r[3] + (uint32_t)12));
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
ST32((c->r[30] + (uint32_t)168), c->r[29]); 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80244568; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
goto L_80244574;
L_80244568:
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
L_80244574:
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802445A4; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
goto L_802445B4;
L_802445A4:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
L_802445B4:
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)24;
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802445E4u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)24;
c->r[4] = c->r[1] + (uint32_t)36;
c->r[5] = c->r[1] + (uint32_t)12;
c->lr = 0x802445F4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->cr[0] = CMPS((int32_t)c->r[29], 1);
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_80244620; }
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
c->r[28] = 0x1u;
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
L_80244620:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_load(c, ea, 6, 0, 0); }
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[28];
c->r[6] = LD8((c->r[3] + (uint32_t)23));
c->r[4] = c->r[1] + (uint32_t)84;
ST32((c->r[1] + (uint32_t)168), c->r[5]); 
{ double v0 = -c->f[6].d, v1 = -c->ps1[6]; c->f[9].d = v0; c->ps1[9] = v1; }
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
c->r[8] = (uint32_t)((int32_t)c->r[0] * 182);
ST32((c->r[1] + (uint32_t)172), c->r[6]); 
;
c->f[3].d = 0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)168); c->f[0].u = LD64(ea); }
c->r[6]=p32(&JMath::sincosTable_);
c->f[2].u = c->f[5].u ^ 0x8000000000000000ull;
c->f[4].d = c->ps1[4] = 0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[29] = c->r[6] + (uint32_t)4;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = c->r[4];
{ double v = (double)(float)c->f[2].d; c->f[10].d = v; c->ps1[10] = v;  }
c->r[3] = c->r[1] + (uint32_t)120;
{ uint32_t ea = (c->r[30] + (uint32_t)124); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)64); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)72); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)124); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)64); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)72); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[31].d), v1 = (double)(float)(c->ps1[4] * c->f[31].d); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)64); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)72); psq_store(c, ea, 3, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 8, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)64); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)72); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[8].d + c->f[7].d), v1 = (double)(float)(c->ps1[8] + c->ps1[7]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 6, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[5].d); } 
{ uint32_t ea = c->r[4]; psq_store(c, ea, 9, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 9, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[10].d); } 
c->r[7] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 3, 1, 0); } 
c->r[0] = LD8((c->r[7] + (uint32_t)24));
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_store(c, ea, 7, 0, 0); } 
{ int64_t p = (int64_t)(int32_t)c->r[8] * (int32_t)c->r[0]; c->r[0] = (uint32_t)p; }
{ uint32_t ea = (c->r[1] + (uint32_t)140); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)156); STF32(ea, c->f[0].d); } 
c->r[28] = (uint32_t)(int32_t)(int16_t)c->r[0];
{ uint32_t ea = (c->r[1] + (uint32_t)144); STF32(ea, c->f[0].d); } 
c->r[0] = ROTL(c->r[28], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[6] + c->r[0]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].u = c->f[3].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)148); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)164); STF32(ea, c->f[0].d); } 
c->lr = 0x80244738u; fn_800AA04C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)124); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 1, 0); }
c->f[3].d = c->ps1[3] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)112); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)120); psq_store(c, ea, 0, 1, 0); } 
c->r[3]=p32(gameTune(c));
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->cr[0] = FCMP(c->f[28].d, c->f[3].d);
if ((!CRB(1))) { goto L_80244850; }
c->r[3] = c->r[28] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)172), c->r[3]); 
c->r[4] = c->r[1] + (uint32_t)72;
{ uint32_t ea = (c->r[30] + (uint32_t)124); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
;
ST32((c->r[1] + (uint32_t)168), c->r[0]); 
c->r[6]=p32(&JMath::sincosTable_);
c->f[2].d = 0x1.0000080000000p+52;
c->r[5] = c->r[4];
{ uint32_t ea = (c->r[1] + (uint32_t)168); c->f[0].u = LD64(ea); }
c->r[3] = c->r[1] + (uint32_t)120;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 5, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)140); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[29].d), v1 = (double)(float)(c->ps1[5] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[1].d);
{ uint32_t ea = c->r[4]; psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[0].u); } 
c->r[28] = LD32((c->r[1] + (uint32_t)180));
{ uint32_t ea = (c->r[1] + (uint32_t)156); STF32(ea, c->f[3].d); } 
c->r[0] = ROTL(c->r[28], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[6] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[29] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[3].d); } 
c->lr = 0x80244820u; fn_800AA04C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 1, 1, 0); } 
L_80244850:
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[30] + (uint32_t)100;
{ uint32_t ea = (c->r[30] + (uint32_t)112); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)120); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80244878u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[30] + (uint32_t)124); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[30] + (uint32_t)100;
c->lr = 0x80244884u; fn_801EBB10(c);
c->r[0] = 0x0u;
c->r[4] = 0x43300000u;
ST8((c->r[30] + (uint32_t)166), c->r[0]); 
c->f[2].d = 0x1.0000000000000p+52;
c->r[6] = LD32((c->r[31] + (uint32_t)4));
c->r[3]=uint32_t(140);
c->r[0] = LD8((c->r[6] + (uint32_t)24));
c->r[5]=uint32_t(60);
ST32((c->r[1] + (uint32_t)172), c->r[0]); 
c->r[0] = LD8((c->r[6] + (uint32_t)25));
ST32((c->r[1] + (uint32_t)168), c->r[4]); 
c->r[6] = LD8((c->r[30] + (uint32_t)165));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
{ uint32_t ea = (c->r[1] + (uint32_t)168); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)188), c->r[3]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)184), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)184); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)180), c->r[5]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)176), c->r[4]); 
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)196));
{ uint32_t x = ~c->r[6], y = c->r[3], r = y - c->r[6]; c->r[3] = r; }
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; } SET_CR0(c->r[3]);
if ((!CRB(0))) { goto L_80244904; }
c->r[3] = 0x0u;
L_80244904:
c->r[3] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)204), c->r[3]); 
c->r[3]=p32(gameTune(c));
ST32((c->r[1] + (uint32_t)200), c->r[0]); 
c->f[2].d = 0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)200); c->f[1].u = LD64(ea); }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[0].u); } 
c->r[3] = LD32((c->r[1] + (uint32_t)212));
ST8((c->r[30] + (uint32_t)167), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)288); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)324));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)320;
RET();
}
static void fn_80244978(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[5]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[30] = 0x1u;
c->r[3] = LD32((c->r[5] + (uint32_t)24));
c->r[0] = LD8((c->r[3] + (uint32_t)42));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802449C8; }
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = c->r[5];
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->lr = 0x802449BCu; fn_80189684(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802449C8; }
c->r[30] = 0x0u;
L_802449C8:
c->r[0] = c->r[30] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802449F0; }
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80244C50; }
c->r[0] = 0x0u;
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
c->lr = 0x802449ECu; fn_80244C6C(c);
goto L_80244C50;
L_802449F0:
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80244A0C; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80244A0C; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80244C50; }
L_80244A0C:
c->r[3] = c->r[31];
c->lr = 0x80244A14u; fn_802441B0(c);
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80244C50; }
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+6;
c->r[3] = LD32((c->r[3] + (uint32_t)68));
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80244A4C; }
c->r[0] = 0x0u;
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
c->lr = 0x80244A48u; fn_80244C6C(c);
goto L_80244C50;
L_80244A4C:
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80244AE0; }
c->r[4] = LD8((c->r[31] + (uint32_t)197));
c->cr[0] = CMPU(c->r[4], 0x2u);
if ((!CRB(0))) { goto L_80244AE0; }
c->r[3] = LD8((c->r[31] + (uint32_t)196));
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)196), c->r[0]); 
c->r[3] = LD8((c->r[31] + (uint32_t)196));
c->r[0] = LD8((c->r[31] + (uint32_t)198));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_80244A8C; }
c->r[3] = LD8((c->r[31] + (uint32_t)197));
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)197), c->r[0]); 
L_80244A8C:
c->r[5] = LD8((c->r[31] + (uint32_t)197));
c->cr[0] = CMPU(c->r[5], 0x0u);
if ((CRB(2))) { goto L_80244AE0; }
c->cr[0] = CMPU(c->r[4], c->r[5]);
if ((CRB(2))) { goto L_80244AE0; }
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->lr = 0x80244AB0u; fn_802B21B0(c);
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)196), c->r[0]); 
c->r[0] = LD8((c->r[31] + (uint32_t)197));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_80244AE0; }
c->r[3] = 0x2u;
c->lr = 0x80244ACCu; fn_801ED444(c);
c->r[4]=uint32_t(5);
c->lr = 0x80244AD4u; fn_801ED108(c);
c->r[0]=uint32_t(15);
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
ST8((c->r[31] + (uint32_t)198), c->r[0]); 
L_80244AE0:
c->r[3] = LD8((c->r[31] + (uint32_t)166));
c->r[0] = LD8((c->r[31] + (uint32_t)167));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_80244B08; }
c->r[3]=p32(gameTune(c));
{ uint32_t ea = (c->r[31] + (uint32_t)124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)124); STF32(ea, c->f[0].d); } 
goto L_80244B10;
L_80244B08:
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)166), c->r[0]); 
L_80244B10:
{ uint32_t ea = (c->r[31] + (uint32_t)100); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)124); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)72); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)112); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)120); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)72); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->lr = 0x80244B6Cu; fn_802B14A0(c);
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[30] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)20;
c->r[3] = LD32((c->r[5] + (uint32_t)56));
c->lr = 0x80244B80u; fn_8022592C(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->lr = 0x80244B90u; fn_801EBB10(c);
c->r[3] = c->r[31] + (uint32_t)76;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80244BA0u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x80244BA8u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)80); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x80244BD0u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->f[0].d = c->ps1[0] = 0x1.ca5dc20000000p+5;
c->r[0] = c->r[0] & 0x100u; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((!CRB(2))) { goto L_80244C04; }
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_80244C04; }
{ uint32_t ea = (c->r[31] + (uint32_t)124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80244C18; }
L_80244C04:
c->r[0] = 0x0u;
c->r[3] = c->r[31];
ST32((c->r[31] + (uint32_t)132), c->r[0]); 
c->lr = 0x80244C14u; fn_80244C6C(c);
goto L_80244C50;
L_80244C18:
c->r[0] = LD32((c->r[31] + (uint32_t)152));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80244C3C; }
c->r[0] = 0x96u;
ST8((c->r[30] + (uint32_t)39), c->r[0]); 
c->r[0] = LD32((c->r[30] + (uint32_t)24));
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[30] + (uint32_t)24), c->r[0]); 
goto L_80244C50;
L_80244C3C:
c->r[0] = 0x96u;
ST8((c->r[30] + (uint32_t)38), c->r[0]); 
c->r[0] = LD32((c->r[30] + (uint32_t)24));
c->r[0] = c->r[0] | 0x40u;
ST32((c->r[30] + (uint32_t)24), c->r[0]); 
L_80244C50:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80244C6C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)92), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80244C94u; fn_80243CB0(c);
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->f[30].u = c->f[1].u;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80244CDC; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
goto L_80244CE8;
L_80244CDC:
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
L_80244CE8:
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80244D18; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
goto L_80244D28;
L_80244D18:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
L_80244D28:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->lr = 0x80244D58u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80244D68u; fn_800AA504(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[2].d); } 
if ((!CRB(0))) { goto L_80244D94; }
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
L_80244D94:
c->f[1].d = c->ps1[1] = 0x1.6666660000000p-1;
c->f[2].u = c->f[30].u & 0x7FFFFFFFFFFFFFFFull;
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[2].u;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_80244DB4; }
c->f[31].u = c->f[0].u;
L_80244DB4:
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->r[31] = LD32((c->r[1] + (uint32_t)92));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_80244F58(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x80244F90u; fn_802258E0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->lr = 0x80244FA0u; fn_801EBB10(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x80244FB0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80244FC8; }
c->f[31].d = c->ps1[31] = 0x1.0000000000000p+0;
goto L_80244FCC;
L_80244FC8:
c->f[31].d = c->ps1[31] = -0x1.0000000000000p+0;
L_80244FCC:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((!CRB(2))) { goto L_80244FE0; }
c->r[0] = 0x1u;
goto L_80244FE4;
L_80244FE0:
c->r[0] = 0x0u;
L_80244FE4:
ST32((c->r[30] + (uint32_t)148), c->r[0]); 
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80244FF8u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x80245000u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x80245028u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.ca5dc20000000p+5;
c->f[30].d = c->ps1[30] = 0x0.0p+0;
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)188); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[30] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_8024505C; }
{ uint32_t ea = (c->r[30] + (uint32_t)188); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80245060; }
L_8024505C:
c->f[30].u = c->f[31].u;
L_80245060:
{ uint32_t ea = (c->r[30] + (uint32_t)188); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.c000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024507C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)188); STF32(ea, c->f[0].d); } 
L_8024507C:
{ uint32_t ea = (c->r[30] + (uint32_t)188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802450A8; }
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+5;
c->r[3] = LD32((c->r[3] + (uint32_t)68));
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802450B4; }
L_802450A8:
c->f[0].d = c->ps1[0] = 0x1.c000000000000p+2;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_8024510C; }
L_802450B4:
c->r[5] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = 0x40u;
c->r[4] = 0x0u;
c->f[1].d = c->ps1[1] = 0x1.3333340000000p-3;
c->r[5] = LD32((c->r[5] + (uint32_t)32));
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802450F0; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802450F0:
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)20;
{ uint32_t ea = c->r[31]; psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
c->lr = 0x8024510Cu; fn_80245DB0(c);
L_8024510C:
c->r[0] = LD32((c->r[30] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80245130; }
{ uint32_t ea = (c->r[30] + (uint32_t)188); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->f[2].d = c->ps1[2] = 0x1.6666660000000p-1;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
L_80245130:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
if ((!CRB(1))) { goto L_80245144; }
c->f[30].u = c->f[0].u;
goto L_80245154;
L_80245144:
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
if ((!CRB(0))) { goto L_80245154; }
c->f[30].u = c->f[0].u;
L_80245154:
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32((c->r[4] + (uint32_t)32));
c->r[4] = LD8((c->r[4] + (uint32_t)1459));
c->lr = 0x80245168u; fn_802B14A0(c);
{ uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[30].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_80245BC4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[31] = LD16((c->r[3] + (uint32_t)12));
c->cr[0] = CMPU(c->r[31], 0x0u);
if ((CRB(2))) { goto L_80245D94; }
c->r[0] = LD32((c->r[30] + (uint32_t)128));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_80245D94; }
c->r[4] = LD32((c->r[30] + (uint32_t)8));
c->r[3] = 0x2u;
c->r[5]=p32(gameTune(c));
c->r[4] = LD32((c->r[4] + (uint32_t)8));
c->r[5] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] + (uint32_t)-1;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[5] + c->r[0]); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->lr = 0x80245C28u; fn_801ED444(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
c->r[4] = c->r[4] + 0x3C6F0000u;
c->r[0] = c->r[4] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
c->r[0] = c->r[0] | 0x3F800000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((CRB(1))) { goto L_80245D94; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((!CRB(2))) { goto L_80245C78; }
goto L_80245D94;
L_80245C78:
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[0] = c->r[31] & 0xFFFFu;
c->cr[0] = CMPU(c->r[0], 0x3u);
c->r[0] = LD32((c->r[3] + (uint32_t)4));
ST32((c->r[30] + (uint32_t)128), c->r[0]); 
if ((CRB(2))) { goto L_80245D94; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80245CCC; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
goto L_80245CD8;
L_80245CCC:
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
L_80245CD8:
c->r[3] = LD32((c->r[30] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80245D08; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
goto L_80245D18;
L_80245D08:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
L_80245D18:
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)24;
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x80245D48u; fn_801EBB10(c);
c->r[3] = c->r[1] + (uint32_t)24;
c->r[4] = c->r[1] + (uint32_t)36;
c->r[5] = c->r[1] + (uint32_t)12;
c->lr = 0x80245D58u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)100); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)108); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[30] + (uint32_t)128));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD16((c->r[3] + (uint32_t)12));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_80245D94; }
{ uint32_t ea = (c->r[30] + (uint32_t)100); psq_load(c, ea, 0, 0, 0); }
{ double v0 = -c->f[0].d, v1 = -c->ps1[0]; c->f[0].d = v0; c->ps1[0] = v1; }
{ uint32_t ea = (c->r[30] + (uint32_t)100); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[30] + (uint32_t)108); STF32(ea, c->f[0].d); } 
L_80245D94:
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_80245DB0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-176); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)180), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 28, 0, 0); } 
ST32((c->r[1] + (uint32_t)108), c->r[31]); 
c->r[5] = LD32((c->r[3] + (uint32_t)4));
;
c->f[7].d = c->ps1[7] = 0x1.0000000000000p+5;
c->f[5].u = c->f[1].u;
c->r[31] = LD32((c->r[5] + (uint32_t)32));
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[12].d = v; c->ps1[12] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[6].d); } 
c->f[6].d = c->ps1[6] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[11].d); } 
{ double v = (double)(float)(c->f[7].d * c->f[6].d); c->f[6].d = v; c->ps1[6] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[12].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[12].d = v; c->ps1[12] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[10].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[9].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 9, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[7].d); } 
{ double v0 = (double)(float)(c->f[9].d * c->f[9].d), v1 = (double)(float)(c->ps1[9] * c->ps1[9]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[11].d); } 
{ double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[9])); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[12].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[8].d); } 
{ double v0 = (double)(float)(c->f[10].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[10].d = v0; c->ps1[10] = v1;  }
c->cr[0] = FCMP(c->f[10].d, c->f[6].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80245EB4; }
c->f[6].d = c->ps1[6] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[10].d, c->f[6].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80245E78; }
c->f[13].u = c->f[10].u;
goto L_80245E9C;
L_80245E78:
{ double v = 1.0 / sqrt(c->f[10].d); c->f[9].d = v;  }
c->f[8].d = c->ps1[8] = 0x1.0000000000000p-1;
c->f[6].d = c->ps1[6] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[9].d; c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[9].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[9].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(-fma(c->f[10].d, c->f[7].d, -c->f[6].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[6].d); c->f[6].d = v; c->ps1[6] = v;  }
c->f[13].u = c->f[6].u;
L_80245E9C:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 6, 1, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[13].d), v1 = (double)(float)(c->ps1[7] * c->f[13].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[6].d * c->f[13].d), v1 = (double)(float)(c->ps1[6] * c->f[13].d); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 7, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 6, 1, 0); } 
L_80245EB4:
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
;
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[6].d); } 
{ double v0 = (double)(float)(c->f[7].d * c->f[5].d), v1 = (double)(float)(c->ps1[7] * c->f[5].d); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 7, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[5].d), v1 = (double)(float)(c->ps1[6] * c->f[5].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[10].d * c->f[0].d), v1 = (double)(float)(c->ps1[10] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 10, 0, 0); } 
c->f[6].d = c->ps1[6] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 8, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[12].d), v1 = (double)(float)(c->ps1[5] + c->ps1[12]); c->f[8].d = v0; c->ps1[8] = v1;  }
c->f[5].d = c->ps1[5] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ double v = (double)(float)(c->f[6].d * c->f[5].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 7, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[11].d); } 
{ double v0 = (double)(float)(c->f[8].d * c->f[8].d), v1 = (double)(float)(c->ps1[8] * c->ps1[8]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 10, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[11].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 12, 0, 0); } 
{ double v0 = (double)(float)(c->f[7].d + c->f[0].d), v1 = (double)(float)(c->ps1[7] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 12, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 8, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[9])); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[7].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[7].d = v0; c->ps1[7] = v1;  }
c->cr[0] = FCMP(c->f[7].d, c->f[5].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80245FAC; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80245F70; }
c->f[1].u = c->f[7].u;
goto L_80245F94;
L_80245F70:
{ double v = 1.0 / sqrt(c->f[7].d); c->f[6].d = v;  }
c->f[5].d = c->ps1[5] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(-fma(c->f[7].d, c->f[3].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].u = c->f[0].u;
L_80245F94:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[1].d), v1 = (double)(float)(c->ps1[3] * c->f[1].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[1].d), v1 = (double)(float)(c->ps1[0] * c->f[1].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_80245FAC:
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80246048; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024600C; }
c->f[2].u = c->f[5].u;
goto L_80246030;
L_8024600C:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[2].u = c->f[0].u;
L_80246030:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->f[2].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[2].d), v1 = (double)(float)(c->ps1[0] * c->f[2].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_80246048:
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)80;
c->lr = 0x80246058u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802460DC; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802460A0; }
c->f[31].u = c->f[4].u;
goto L_802460C4;
L_802460A0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802460C4:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802460DC:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
c->lr = 0x80246104u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80246188; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024614C; }
c->f[30].u = c->f[4].u;
goto L_80246170;
L_8024614C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80246170:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_80246188:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
c->lr = 0x802461ACu; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802461B8u; fn_802B1AE8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)324); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)332); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)340); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)756); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)760); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[28].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->r[31] = LD32((c->r[1] + (uint32_t)108));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(ddCamGekkoSeedSquare(c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-fma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static void fn_800AA504(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static void fn_801EBB10(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[0] = 0x0u;
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB8; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EBB78; }
c->f[3].u = c->f[5].u;
goto L_801EBB9C;
L_801EBB78:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_801EBB9C:
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBBB4:
c->r[0] = 0x1u;
L_801EBBB8:
c->r[3] = c->r[0];
RET();
}
static void fn_801EBBC0(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[0] = 0x0u;
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBC68; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBC64; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EBC28; }
c->f[3].u = c->f[5].u;
goto L_801EBC4C;
L_801EBC28:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_801EBC4C:
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBC64:
c->r[0] = 0x1u;
L_801EBC68:
c->r[3] = c->r[0];
RET();
}
static void fn_800A9740(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 5, 0, 0); } 
RET();
}
static void fn_800AA04C(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } 
RET();
}
static void fn_80226A4C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[5] = LD32((c->r[3] + (uint32_t)8));
c->r[5] = LD32((c->r[5] + (uint32_t)4));
c->cr[0] = CMPU(c->r[5], 0x0u);
if ((CRB(2))) { goto L_80226A7C; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_80226A8C;
L_80226A7C:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_80226A8C:
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)28); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[1].d), v1 = (double)(float)(c->ps1[4] * c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[0].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[0], c->ps1[4])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[0].d = v0; c->ps1[0] = v1;  }
c->f[1].u = c->f[0].u & 0x7FFFFFFFFFFFFFFFull;
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802463AC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p-1;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->lr = 0x802463E4u; fn_80226ADC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80246414; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
goto L_80246424;
L_80246414:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
L_80246424:
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)52); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)60); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_80246480; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_80246490;
L_80246480:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_80246490:
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802464B8; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_802464C8;
L_802464B8:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_802464C8:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)76;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
c->lr = 0x802464F8u; fn_801EBBC0(c);
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[3] = 0x1u;
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80246510(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[4];
c->lr = 0x8024652Cu; fn_80244F58(c);
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = c->r[31]; psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->f[1].d = c->ps1[1] = 0x1.eb851e0000000p-4;
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
c->lr = 0x8024654Cu; fn_80245DB0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802466A4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x802466BCu; fn_802467DC(c);
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(2))) { goto L_802467C8; }
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->r[0] = c->r[0] & 0x80u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802467C8; }
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[4] = LD32((c->r[4] + (uint32_t)32));
{ uint32_t ea = (c->r[4] + (uint32_t)608); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x802466FCu; fn_801EBB10(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)32;
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->lr = 0x8024670Cu; fn_8022581C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80246734u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)192); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)32;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)132));
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80246764; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_80246768;
L_80246764:
{ uint32_t ea = (c->r[31] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_80246768:
c->lr = 0x8024676Cu; fn_80226790(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80246788; }
c->r[3] = LD32((c->r[31] + (uint32_t)36));
c->r[4] = c->r[1] + (uint32_t)32;
c->lr = 0x80246780u; fn_80226854(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802467A8; }
L_80246788:
c->r[3] = c->r[31];
c->r[4] = 0x0u;
;
;
;
c->r[3]=0;
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802467C8; }
L_802467A8:
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x802467B0u; fn_801EBB10(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)20;
;
;
;
fn_80246510(c);
L_802467C8:
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802467DC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = 0x0u;
c->lr = 0x80246804u; fn_8022581C(c);
c->r[4] = c->r[1] + (uint32_t)32;
c->r[3] = 0x0u;
c->lr = 0x80246810u; fn_802258E0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->lr = 0x80246820u; fn_801EBB10(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)20;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->lr = 0x80246844u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x8024684Cu; fn_801EBB10(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[3] + (uint32_t)56));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80246874; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
L_80246874:
c->f[31].d = c->ps1[31] = 0x1.2c00000000000p+8;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)88); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)96); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static Actor* lookup(RivalBodyCtrl*b,RivalKart*k){
    if(!b||!k||unsigned(k->mNo)>=8)return nullptr;Actor &v=actors[k->mNo];
    return v.ready&&v.owner==b&&v.kart==k?&v:nullptr;
}
static void mirror(Actor&v){
    const uint32_t q=p32(v.ctx);auto k=v.kart;auto &n=nav(v.owner);
    auto &d=ddgp::drift[k->mNo];d.state=int(LD32(q+0x84));d.live=true;d.target=p<CLPoint>(LD32(q+0x80));d.age=LD8(q+0xa4);d.wait=LD8(q+0xa5);
    n.blocked=(LD32(q+0xac)&0x80)!=0;n.drift=d.state==2?1:0;
    n.angle=LDF32(q+0x7c);n.goal=*p<TVec3f>(q+0x58);
}
static inline void prepare(Actor &state){
    STF32(LD32(p32(state.rk)+0x44)+0x34,state.kart->getSpeedCtrl()?state.kart->getSpeedCtrl()->getMaxSpeed():0.f);
    if(auto item=state.kart->mItemCtrl){auto &u=use(item);auto o=p32(state.item);ST32(o+0x30,u.age);ST32(o+0x34,(u.active?2:0)|(u.front?4:0));ST32(o+0x38,u.delay);ST32(o+0x3c,p32(u.item));ST8(o+0x40,u.sequence);}
}
template<void(*F)(CPU*)> static __attribute__((noinline)) void step(Actor&state,uint32_t arg=0,uint32_t arg2=0){
    alignas(16) u8 stk[1792];CPU cpu={};cpu.live=&state;
    cpu.r[1]=p32(stk+sizeof(stk)-32);cpu.r[3]=p32(state.ctx);cpu.r[4]=arg;cpu.r[5]=arg2;
    prepare(state);
    F(&cpu);mirror(state);
}

// A134: these entries are called in order by RivalKart::ContempLate.
// Keep the packed navigation state shared with the remaining PAL routines.
static void bodyCondition(Actor &a,bool batch=false){
    if(!batch)prepare(a);
    const auto q=p32(a.ctx);
    const unsigned status=LD32(LD32(p32(a.rk)+32)+1392);
    unsigned flags=LD32(q+172)&~0x180u;
    if(status&0x01580800u)flags|=0x80;
    if(status&0x05580c10u)flags|=0x100;
    ST32(q+172,flags);
    if(!batch)mirror(a);
}
static void wall(Actor &a,bool batch=false){
    const auto q=p32(a.ctx);
    const auto phase=LD32(q+132);
    // Recovery can move to a new route point. Enter it before touching
    // the debounce counter or sampling the vehicle's speed.
    if(phase==3||phase==5||LD32(q+184)>=120){step<fn_80245190>(a);return;}
    if(!batch)prepare(a);
    auto id=a.kart->mNo;
    auto ctrl=GetKartCtrl();
    unsigned status=LD32(LD32(p32(ctrl)+160+4*id)+1392);
    if(!(status&0x01580800u)&&(status&0x400u)&&ctrl->GetCarSpeed(id)<10.f){
        ST32(q+184,LD32(q+184)+1);ST8(q+199,5);
    }else if(unsigned t=LD8(q+199)){
        ST8(q+199,t-1);
        if(t==1)ST32(q+184,0);
    }
    if(!batch)mirror(a);
}
static void swapDrivers(Actor &a){
    prepare(a);
    const auto q=p32(a.ctx);
    const auto id=a.kart->mNo;
    auto item=p32(a.item);
    if(!(LD32(q+172)&0x80u)&&LD32(q+132)!=2&&LD32(item+48)<=LD32(item+56)){
        bool busy=false;
        auto loader=RCMGetKartLoader(id);
        for(int i=0;i<2;i++){
            int state=0;
            if(auto driver=p<DriverModel>(LD32(p32(loader)+12+i*4)))
                __builtin_memcpy(&state,driver->_8c+0x1c,4);
            if(state==0x80||state==0x82||(state>=0x84&&state<0x88)){busy=true;break;}
        }
        if(!busy){
            auto mgr=GetItemObjMgr();
            auto held=mgr->getKartEquipItem(id,ItemObjMgr::getNowTandemDriverNum(id));
            if(!held||LD32(p32(held)+124)!=12){
                const unsigned age=LD32(q+176)+1;
                ST32(q+176,age);
                if(age>LD32(q+180)){
                    ST32(q+176,0);
                    ST32(q+180,stGetRnd(2)->getRandomMax(1000)+300);
                    auto pad=GetKartCtrl()->GetDriveCont(id);
                    pad->mButtons.mTrigger|=LD32(LD32(p32(GetKartCtrl())+96+4*id)+8);
                }
            }
        }
    }
    mirror(a);
}
static void driftTick(Actor &a){
    const auto q=p32(a.ctx);
    // With no scheduled corner and no ongoing drift the original routine
    // only refreshes the shared state. No RNG draws or input changes.
    if(LD32(q+132)!=2&&!LD32(q+128)){prepare(a);mirror(a);return;}
    step<fn_80244978>(a);
}
struct Coord {float x,y,z;};
static inline float product(float a,float b){return float(double(a)*b);}
static inline float sum(float a,float b){return float(double(a)+b);}
static inline float addProduct(float a,float b,float c){return float(fma(double(a),double(b),double(c)));}
static inline float norm2(Coord a){
    return sum(addProduct(a.z,a.z,product(a.x,a.x)),product(a.y,a.y));
}
static float magnitude(Coord a){
    const float n=norm2(a);
    if(n==0.f)return n;
    const double seed=ddCameraGekkoSeedForView(n);
    const float square=float(ddCamGekkoSeedSquare(seed));
    const float scale=product(-addProduct(square,n,-3.f),float(seed*.5));
    return product(n,scale);
}
static Coord flatten(Coord d){
    d.y=0;
    const float n=norm2(d);
    if(n<=32.f*__FLT_EPSILON__)return d;
    float inverse=float(1.0/sqrt(double(n)));
    const float scale=product(product(.5f,inverse),-addProduct(n,product(inverse,inverse),-3.f));
    return {product(d.x,scale),product(d.y,scale),product(d.z,scale)};
}
// Match the paired-single multiply ordering of 800AA504 and the
// subsequent horizontal sum. Preserve one rounding after each operation.
static float degrees(Coord a,Coord b,float &sign){
    Coord cross={addProduct(a.y,b.z,-product(b.y,a.z)),
                 -addProduct(a.x,b.z,-product(b.x,a.z)),
                 -addProduct(a.y,b.x,-product(b.y,a.x))};
    sign=cross.y>0?1.f:-1.f;
    float dot=sum(addProduct(a.x,b.x,product(a.y,b.y)),product(a.z,b.z));
    return product(0x1.ca5dc2p+5f,__builtin_fabsf(JMAAtan2Radian(magnitude(cross),dot)));
}
static __attribute__((noinline)) void pose(Actor &a,Coord dir,float strength){
    // B168: the GP caller supplies a private register file, PAL stack
    // and direction. Only the body matrices and three columns escape.
    // Preserve both forward normalizations (they are not interchangeable).
    auto normal=[](Coord v) __attribute__((always_inline)){
        const float n=norm2(v);
        if(n<=32.f*__FLT_EPSILON__)return v;
        const float r=float(1.0/sqrt(double(n)));
        const float q=product(r,r);
        const float t=float(-fma(double(n),double(q),-3.0));
        const float s=product(product(.5f,r),t);
        return Coord{product(v.x,s),product(v.y,s),product(v.z,s)};
    };
    auto cross=[](Coord a,Coord b) __attribute__((always_inline)){
        return Coord{addProduct(a.y,b.z,-product(b.y,a.z)),
                     -addProduct(a.x,b.z,-product(b.x,a.z)),
                     -addProduct(a.y,b.x,-product(b.y,a.x))};
    };
    const auto k=LD32(LD32(p32(a.ctx)+4)+32);
    const float factor=LDF32(k+1136);
    // Invalid vectors can produce a different NaN sign on ARM. Keep the
    // original path for exceptional values and values beyond world scale.
    auto bounded=[](float x) __attribute__((always_inline)) {
        unsigned bits; __builtin_memcpy(&bits,&x,4);
        return (bits<<1)<0x94000000u;
    };
    if(__builtin_expect(!(bounded(dir.x) && bounded(dir.y) && bounded(dir.z) &&
       bounded(strength) && bounded(factor) &&
       bounded(LDF32(k+276)) && bounded(LDF32(k+280)) && bounded(LDF32(k+284)) &&
       bounded(LDF32(k+292)) && bounded(LDF32(k+296)) && bounded(LDF32(k+300)) &&
       bounded(LDF32(k+308)) && bounded(LDF32(k+312)) && bounded(LDF32(k+316))),0)){
        alignas(16) u8 stack[1792];CPU cpu={};cpu.live=&a;
        cpu.r[1]=p32(stack+sizeof stack-32);cpu.r[3]=p32(a.ctx);cpu.r[4]=p32(&dir);
        cpu.f[1].d=cpu.ps1[1]=strength;
        fn_80245DB0(&cpu);
        return;
    }
    auto mix=[&](float current,float target) __attribute__((always_inline)){
        return sum(current,product(product(target,strength),factor));
    };
    const Coord up={LDF32(k+276),LDF32(k+292),LDF32(k+308)};
    dir=normal(dir);
    Coord forward=normal({mix(LDF32(k+280),dir.x),mix(LDF32(k+296),dir.y),mix(LDF32(k+312),dir.z)});
    const Coord axis=normal(forward);
    const Coord right=normal(cross(up,axis));
    const Coord corrected=normal(cross(axis,right));
    auto row=[&](unsigned i,float x,float y,float z) __attribute__((always_inline)){
        const auto m=k+272+16*i;
        STF32(m,x); STF32(m+4,y); STF32(m+8,z);
        STF32(m+48,x); STF32(m+52,y); STF32(m+56,z);
        STF32(m+60,addProduct(y,60.f,LDF32(m+12)));
    };
    row(0,right.x,corrected.x,forward.x);
    row(1,right.y,corrected.y,forward.y);
    row(2,right.z,corrected.z,forward.z);
    wr(k+752,right);wr(k+764,corrected);wr(k+776,forward);

}
// Ultra only. Cache a private steering aim per kart and CL segment.
// Do not change the shared graph, the point crossing planes or item lines.
struct Aim246 {CLPoint *point;float x,z,weight;};
static Aim246 aims246[8];
static void aim246(Actor &a,Coord &dir,const TVec3f &pos,unsigned phase){
    int id=a.kart->mNo;
    if(custom246[id]!=1||!a.kart->mBody||a.kart->mBody->mTouchNum<2||
       (phase!=0&&phase!=2))return;
    auto line=p<CLPointController>(LD32(p32(a.ctx)+36));
    if(!line||line->tstReverse())return;
    auto pt=line->getNext();
    if(!pt||pt->getKind()!=0||!pt->getPointData())return;
    auto &aim=aims246[id];
    if(aim.point!=pt){
        aim={pt,0,0,0};
        if(pt->getPrevPointNumber()!=1||pt->getNextPointNumber()!=1)return;
        auto prev=pt->getPrevPoint(0),next=pt->getNextPoint(0);
        if(!prev||!next||!prev->getPointData()||!next->getPointData())return;
        TVec3f b,m,e;prev->getPosition(&b);pt->getPosition(&m);next->getPosition(&e);
        float tx=e.x-b.x,tz=e.z-b.z;
        float norm=__builtin_sqrtf(tx*tx+tz*tz);
        if(!(norm>100.f))return;
        float nx=tz/norm,nz=-tx/norm;
        float curvature=nx*(b.x+e.x-2*m.x)+nz*(b.z+e.z-2*m.z);
        if(curvature<0){nx=-nx;nz=-nz;curvature=-curvature;}
        int g=pt->getGroupID();
        bool luigi=RCMGetCourse()->getCourseID()==LUIGI_CIRCUIT&&(g==1||g==4);
        if(luigi){
            float offset=g==1?280.f:170.f;
            if(prev->getKind()==1||next->getKind()==2)offset*=.45f;
            aim={pt,m.x+nx*offset,m.z+nz*offset,.90f};
        }else if(curvature>norm*.08f&&curvature<norm*.45f&&
                 __builtin_fabsf(b.y-e.y)<norm*.10f&&pt->getPointData()->scale>=850.f){
            // Favor a repeatable line over random lateral offsets on broad,
            // shallow corners. Stay inside the authored lane.
            float offset=clamp(curvature*.12f,0.f,75.f);
            aim={pt,m.x+nx*offset,m.z+nz*offset,.50f};
        }
    }
    if(!aim.weight)return;
    float dx=aim.x-pos.x,dz=aim.z-pos.z;
    if(dx*dir.x+dz*dir.z<=0.f)return;
    dir.x+=aim.weight*(dx-dir.x);dir.z+=aim.weight*(dz-dir.z);
}
static void steer(Actor &a,bool batch=false){
    if(a.award){step<fn_80244E24>(a);return;}
    if(!batch)prepare(a);
    const auto q=p32(a.ctx),rk=p32(a.rk);
    unsigned phase=LD32(q+132);
    if(phase==3||(LD32(q+172)&0x80u)){if(!batch)mirror(a);return;}
    TVec3f pos;
    ObjUtility::getKartPos(a.kart->mNo,&pos);
    Coord dir={sum(LDF32(q+88),-pos.x),sum(LDF32(q+92),-pos.y),sum(LDF32(q+96),-pos.z)};
    STF32(q+192,magnitude(dir));
    const auto line=LD32(q+36),data=LD32(LD32(line+4)+4);
    const float dx=sum(data?LDF32(data):0,-pos.x),dz=sum(data?LDF32(data+8):0,-pos.z);
    const float radius=product(LDF32(q+136),phase==2?3.f:1.f);
    float sign;
    if(magnitude({dx,0,dz})<radius||
       degrees(rd<Coord>(line+12),{sum(pos.x,-(data?LDF32(data):0)),0,sum(pos.z,-(data?LDF32(data+8):0))},sign)<90.f){
        if(batch)mirror(a);
        step<fn_80243858>(a,0);return;
    }
    aim246(a,dir,pos,phase);
    dir=flatten(dir);
    TVec3f f;
    ObjUtility::getKartZdir(a.kart->mNo,&f);
    float angle=degrees(dir,flatten({f.x,0.f,f.z}),sign);
    ST32(q+148,sign>0);
    if(angle<=7.f)angle=0;
    STF32(q+188,angle);
    const auto body=LD32(rk+32);
    if((angle>=15.f&&LDF32(LD32(rk+68)+52)>60.f)||angle<7.f)
        pose(a,dir,(LD32(body+1392)&0x40u)?.075f:.15f);
    float stick=phase==2?sign:product(.7f,product(sign,float(double(angle)/15.0)));
    STF32(p32(GetKartCtrl()->GetDriveCont(LD8(body+1459)))+72,clamp(stick,-1.f,1.f));
    if(!batch)mirror(a);
}
// GP has the base body controller. Awards and staff use virtual overrides.
// Leave wall recovery, drift and their PAL callbacks on individual entries.
bool ddGroupedBody215(RivalKart*k){
    auto b=k->mBodyCtrl;
    auto x=lookup(b,k);
    if(!x||x->award||b->mRival!=k)return false;
    const auto q=p32(x->ctx);
    auto phase=LD32(q+132);
    if(phase==3||phase==5||LD32(q+184)>=120)return false;
    prepare(*x);
    bodyCondition(*x,true);
    wall(*x,true);
    steer(*x,true);
    // Steering may have selected a different route. Check the updated state.
    // The idle drift entry would only copy speed, item and navigation fields.
    if(LD32(q+132)==2||LD32(q+128)){
        mirror(*x);
        driftTick(*x);
    }
    swapDrivers(*x);
    return true;
}
static bool initialize(RivalBodyCtrl*b,RivalKart*k){
    if(!b||!k||unsigned(k->mNo)>=8)return false;auto &x=actors[k->mNo];x.ready=false;
    auto race=RCMGetManager();auto rank=ddgp::source(k);
    if(!race||(!race->isRaceModeGp()&&!race->isAwardDemoMode()&&!race->isStaffRoll())||race->getConsoleNumber()!=1||!rank||!k->mBody||!GetKartCtrl()->GetDriveCont(k->mNo)||!stRandom::sRndMgr[2])return false;
    auto course=race->getCourse();if(!course)return false;auto point=course->getFirstCLPoint(k->mNo);
    if(!point||!point->getPrevPointNumber()||!point->getPointData())return false;
    aims246[k->mNo]={};
    __builtin_memset(&x,0,sizeof(x));x.kart=k;x.owner=b;x.ready=true;x.award=race->isAwardDemoMode()||race->isStaffRoll();x.leaderRoute=race->isStaffRoll()||k->mNo==0;
    auto q=p32(x.ctx),r=p32(x.rk);
    ST32(q+4,r);ST32(q+8,p32(rank));ST32(q+0x24,p32(&nav(b).line));
    ST32(r+0x20,p32(k->mBody));for(int j=0;j<4;j++)ST32(r+0x24+4*j,p32(k->mSus[j]));
    ST32(r+0x38,k->mNo);ST32(r+0x3c,q);ST32(r+0x40,p32(x.item));ST32(r+0x44,p32(x.speed));
    step<fn_80243378>(x);nav(b).initialized=true;return true;
}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
#undef R
#undef SELF

// Native GP longitudinal driver and the driving inputs it owns. This layer is
// only selected for a normal, initialized one-console GP. Award/ending/TT
// controllers do not share this vtable. DOL ranks and speed tables never read
// generated host object-layout offsets; kart references are linked once.
#include <stdint.h>
#include <math.h>
namespace ddspeed {
struct RaceOrder {int all[8],cpu[8],player[8],top,lowest,lastCPU;float dist[8],leader,kmul,course[3];bool ready;};
struct Row {alignas(8) u8 rk[0x48],ctx[0xc8],sp[0x4c];RivalKart*k;RivalSpeedCtrl*s;};
static RaceOrder ds;static Row rows[8];
template<class T> static T* p(uint32_t n){return reinterpret_cast<T*>(uintptr_t(n));}
template<class T> static uint32_t p32(T* v){return uint32_t(uintptr_t(v));}
template<class T> static T rd(uint32_t a){T v;__builtin_memcpy(&v,p<void>(a),sizeof v);return v;}
template<class T> static void wr(uint32_t a,T v){__builtin_memcpy(p<void>(a),&v,sizeof v);}
static uint8_t LD8(uint32_t a){return rd<uint8_t>(a);}
static uint16_t LD16(uint32_t a){return rd<uint16_t>(a);}
static int16_t LDS16(uint32_t a){return rd<int16_t>(a);}
static uint32_t LD32(uint32_t a){return rd<uint32_t>(a);}
static void ST32(uint32_t a,uint32_t v){wr(a,v);}
static uint64_t LD64(uint32_t a){return (uint64_t(LD32(a))<<32)|LD32(a+4);}
static void ST64(uint32_t a,uint64_t v){ST32(a,uint32_t(v>>32));ST32(a+4,uint32_t(v));}
static void ST16(uint32_t a,uint16_t v){wr(a,v);}
static void ST8(uint32_t a,uint8_t v){wr(a,v);}
static float LDF32(uint32_t a){return rd<float>(a);}
static void STF32(uint32_t a,float v){wr(a,v);}
static const float bends[3]={0x1.0000000000000p-2f,0x1.cccccc0000000p-2f,0x1.0000000000000p+0f};
static const float rankBonus[8]={0x1.19999a0000000p+0f,0x1.0000000000000p+0f,0x1.99999a0000000p-1f,0x1.6666660000000p-1f,0x1.6666660000000p-1f,0x1.6666660000000p-1f,0x1.6666660000000p-1f,0x1.6666660000000p-1f};
static const float rankGap[8]={0x0.0p+0f,0x1.eb851e0000000p-6f,0x1.eb851e0000000p-5f,0x1.99999a0000000p-4f,0x1.3333340000000p-3f,0x1.99999a0000000p-3f,0x1.0000000000000p-2f,0x1.3333340000000p-2f};
static const float engines[3][13]={
{0x1.f0a3d80000000p-1f,0x1.f5c2900000000p-1f,0x1.f851ec0000000p-1f,0x0.0p+0f,0x1.4000000000000p+2f,0x1.0624de0000000p-10f,0x1.47ae140000000p-7f,0x1.4000000000000p+2f,0x1.47ae140000000p-8f,0x1.0000000000000p-2f,0x1.3333340000000p-1f,0x1.4000000000000p+3f,0x1.99999a0000000p-5f},
{0x1.f0a3d80000000p-1f,0x1.f5c2900000000p-1f,0x1.f851ec0000000p-1f,-0x1.47ae140000000p-7f,0x1.4000000000000p+4f,0x1.0624de0000000p-10f,0x1.47ae140000000p-7f,0x1.4000000000000p+3f,0x1.47ae140000000p-8f,0x1.0000000000000p-1f,0x1.4ccccc0000000p-1f,0x1.e000000000000p+4f,0x1.99999a0000000p-4f},
{0x1.f0a3d80000000p-1f,0x1.f5c2900000000p-1f,0x1.f851ec0000000p-1f,-0x1.99999a0000000p-3f,0x1.9000000000000p+5f,0x1.47ae140000000p-7f,0x1.99999a0000000p-3f,0x1.e000000000000p+4f,0x1.47ae140000000p-7f,0x1.6666660000000p-1f,0x1.570a3e0000000p-1f,0x1.9000000000000p+5f,0x1.3333340000000p-3f},
}; static const float*eng(){unsigned i=RCMGetManager()->getRaceLevel();return engines[i>2?2:i];}

// A133. PAL 80243530 / 80243710. Keep old slots where ranks are
// unavailable, and let the last player win ties as the original does.
static bool human(int i){if(ddPilot&&!i)return false;return RCMGetManager()->getKartInfo(i)->getPad(0)!=nullptr;}
static void updateOrder(){
    ddgp::validRankCount215=0;
    int worst=1,out=0;
    int n=nKarts();
    for(int i=0;i<n;i++){
        auto checker=RCMGetKartChecker(i);
        int rank=checker->getRank();
        float progress=checker->getTotalUnitDist();
        ds.dist[i]=float(double(progress)*ds.kmul);
        if(rank<=0)continue;
        bool pad=human(i);
        if(!pad&&rank>worst){worst=rank;ds.lastCPU=i;}
        ds.all[rank-1]=i;
        if(i<nPlayers())ds.player[i]=pad?rank:-1;
        if(rank==1)ds.leader=progress>=0.f?clamp(ds.dist[i],.1f,1.f):0.f;
    }
    for(int i=0;i<n;i++)if(ds.all[i]>=0&&!human(ds.all[i]))ds.cpu[out++]=ds.all[i];
}
static void updatePlayers(){
    ds.top=ds.lowest=-1;
    RivalBodyCtrl::sCommonFlgs&=~2u;
    int lowest=1;
    for(int i=0;i<nPlayers();i++){
        int rank=RCMGetKartChecker(i)->getRank();
        if(rank==1){ds.top=i;RivalBodyCtrl::sCommonFlgs|=2;}
        if(rank>=lowest){lowest=rank;ds.lowest=i;}
    }
}
// Truncate exactly once at each PAL single-precision instruction.
// In particular do not replace a fused operation by a rounded product.
static float mul(float a,float b){return float(double(a)*b);}
static float plus(float a,float b){return float(double(a)+b);}
static float divs(float a,float b){return float(double(a)/b);}
static float madd(float a,float b,float c){return float(fma(double(a),double(b),double(c)));}
static float nms(float a,float b,float c){return float(-fma(double(a),double(b),-double(c)));}
static ddgp::RankParam& rankFor(int i){return *p<ddgp::RankParam>(LD32(p32(rows[i].sp)+8));}
static int cpuPlace(int id){
    for(int i=0;i<nKarts();i++)if(ds.cpu[i]==id)return i+1;
    return -1;
}
// 802479dc. Shared seed promotion, distance spacing and speed correction.
static void adjustGap(uint32_t q,int id,int place,bool done,const float* tune){
    if(RCMGetManager()->getRaceMode()==1)return;
    auto &r=rankFor(id);
    if(!custom246[id]&&((r.base>2&&place>2)||done))r.effective=place;
    if(!(ddPilot&&id==0)&&custom246[id]!=1&&ds.dist[id]>=.5f&&r.base==1&&RCMGetKartChecker(id)->getRank()>=4){
        for(int i=0;i<3;i++){
            int other=ds.all[i];
            if(other>=0&&rankFor(other).base==2){
                r.base=r.effective=2;
                auto &second=rankFor(other);
                second.base=second.effective=1;
                break;
            }
        }
    }
    r.adjustment=mul(ds.course[1],rankGap[place-1]);
    const float speed=LDF32(q+52);
    if(speed<LDF32(q+56))return;
    auto slow=[&](float scale){STF32(q+52,mul(speed,scale));ST8(q+74,1);};
    if(place<r.effective){slow(tune[1]);return;}
    if(place!=r.effective)return;
    const int *order=done?ds.all:ds.cpu;
    if(place==1){
        int follower=place+1<nKarts()?order[place+1]:-1;
        if(follower>=0&&plus(ds.dist[id],-ds.dist[follower])>rankFor(follower).adjustment)slow(tune[2]);
        return;
    }
    float gap=nms(r.adjustment,ds.leader,plus(ds.dist[order[0]],-ds.dist[id]));
    if(gap>0.f){
        float extra=mul(gap,300.f);
        if(extra>ds.course[0])extra=tune[11];
        STF32(q+60,plus(LDF32(q+60),extra));
    }else if(place>=2&&order[place-2]>=0){
        int previous=order[place-2];
        auto prev=p32(rows[previous].sp);
        if(LDF32(prev+52)>mul(.8f,LDF32(prev+56))&&
           plus(ds.dist[previous],-ds.dist[id])<mul(r.adjustment,ds.leader))slow(tune[0]);
    }
}
// 80247864: decelerate into the turn by no more than four per tick.
static void turnLimit(uint32_t q,int id,float angle,int turn){
    float speed=LDF32(q+52);
    if(!(angle>10.f&&speed>70.f))return;
    float amount=divs(__builtin_fabsf(GetKartCtrl()->GetCarSpeed(id)),120.f);
    float steer=divs(plus(angle,-10.f),45.f);
    float factor=nms(.6f,mul(amount>1.f?1.f:amount,steer>1.f?1.f:steer),1.f);
    if(turn){
        float cap=nms(.6f,bends[turn-1],1.f);
        if(factor>cap)factor=cap;
    }
    float limit=mul(200.f,factor);
    if(speed>limit){
        float next=plus(speed,-4.f);
        STF32(q+52,plus(limit,-next)>=0.f?limit:next);
    }
}
// 802474a8. The navigation layer still shares this packed actor state.
static void longitudinal(uint32_t q,int id,int bend){
    auto game=RCMGetManager();
    auto checker=RCMGetKartChecker(id);
    auto &rank=rankFor(id);
    const auto ctx=LD32(p32(rows[id].rk)+60);
    const auto tune=eng();
    const int turn=bend<0?-bend:bend;
    STF32(q+60,0.f);
    const float base=GetKartCtrl()->GetMaxSpeed(id);
    STF32(q+44,base);ST8(q+74,0);
    if(RivalSpeedCtrl::sComStrengthState==2&&checker->isFinalLapRenewal()){
        ST8(q+73,0);
        if(custom246[id]){
            if(rank.allocated==1&&normal246[id]>1)rank.base=rank.effective=normal246[id];
        }else if(!human(id)&&!LD8(q+72)&&rank.base==1)rank.base=rank.effective=2;
    }
    auto pad=GetKartCtrl()->GetDriveCont(id);
    pad->mButtons.mButton|=0x100;
    bool done=game->isRaceEnd()||checker->isGoal();
    int place=(done||human(id))?checker->getRank():cpuPlace(id);
    ST32(q+68,place);
    int phase=int(LD32(ctx+132));
    if(phase==3){STF32(q+52,0.f);return;}
    if(LD32(ctx+172)&0x80){STF32(q+52,GetKartCtrl()->GetCarSpeed(id));return;}
    if(phase!=2){
        if(!RivalSpeedCtrl::sConfusedFightModeFlg)adjustGap(q,id,place,done,tune);
        if(phase==4||phase==5)STF32(q+52,30.f);
        else turnLimit(q,id,LDF32(ctx+188),turn);
        if(!RivalSpeedCtrl::sConfusedFightModeFlg&&!done){
            int group=custom246[id]?rank.base-1:rank.base<=2?rank.base-1:(place<3?2:place-1);
            STF32(q+60,madd(ds.course[0],rankBonus[group],LDF32(q+60)));
        }
        float limit=plus(base,LDF32(q+60));
        STF32(q+48,limit);
        STF32(q+56,mul(limit,nms(mul(.1f,float(place-1)),.125f,tune[10])));
    }
    float accel=LDF32(q+36);STF32(q+40,accel);
    if(!LD8(q+74))STF32(q+52,plus(LDF32(q+52),accel));
    if(!done&&turn<2&&ds.lowest>=0){
        float gap=plus(ds.dist[ds.lowest],-ds.dist[id]);
        float bonus=tune[12];
        if(gap>0.f){
            float t=divs(gap,.1f);
            bonus=madd(plus(1.f,-bonus),t>1.f?1.f:t,bonus);
        }
        float cap=mul(plus(1.f,bonus),base);
        if(LDF32(q+48)>cap)STF32(q+48,cap);
    }
    // Ultra adjusts the final target only on an unblocked straight.
    // Leave the retail throttle ramp, bends, hits and post-finish alone.
    if(custom246[id]==1&&!done&&!turn&&phase==0&&!RivalSpeedCtrl::sConfusedFightModeFlg
       &&!LD8(q+74)&&__builtin_fabsf(LDF32(ctx+188))<=10.f)
        STF32(q+48,mul(LDF32(q+48),1.05f));
    if(phase==2||LDF32(q+52)>=LDF32(q+48))STF32(q+52,LDF32(q+48));
}
static bool gp(){auto r=RCMGetManager();return r&&r->mRaceInfo&&r->isRaceModeGp()&&r->getConsoleNumber()==1;}
static void resetOrder(){
    ddgp::validRankCount215=0;
    ds={};for(int j=0;j<8;j++){ds.all[j]=ds.cpu[j]=-1;ds.player[j]=0;}
    ds.top=ds.lowest=ds.lastCPU=-1;
    ds.course[0]=RivalSpeedCtrl::sCrsLevelParam;ds.course[1]=courseRatio;ds.course[2]=curveRatio;
    if(gp()&&RCMGetCourse())ds.kmul=(ds.course[2]*RCMGetCourse()->getTrackSectorDist())/270000.f;
}
static bool rankSources(){if(!gp())return false;int n=nKarts();if(n<1||n>8)return false;
    for(int i=0;i<n;i++){auto c=RCMGetKartChecker(i);if(!c||c->getRank()>n||!RCMGetManager()->getKartInfo(i))return false;}
    return true;
}
static bool buildOrder(){
    if(!rankSources())return false;
    updateOrder();int n=nKarts();
    for(int j=0;j<n;j++){distance[j]=ds.dist[j];rankOrder[j]=ds.all[j];}
    ds.ready=true;return true;
}
static void bind(RivalKart*k,RivalSpeedCtrl*s){
    ddgp::validRankCount215=0;
    if(!k||unsigned(k->mNo)>=8||!s)return;int id=k->mNo;auto&row=rows[id];
    row={};row.k=k;row.s=s;auto r=p32(row.rk),b=p32(row.ctx),q=p32(row.sp);auto rank=ddgp::source(k);
    ST32(q+4,r);ST32(q+8,p32(rank));ST32(q+0x40,p32(rank));ST32(r+0x38,id);
    ST32(r+0x3c,b);ST32(r+0x44,q);ST32(b+4,r);ST32(b+8,p32(rank));
    STF32(q+0x24,drive(s).accel);STF32(q+0x2c,drive(s).base);STF32(q+0x30,drive(s).limit);ST32(q+0x44,~0u);
    ST8(q+0x48,ddgp::primary[id]);ST8(q+0x49,ddgp::strengthening[id]);
}
static bool raceTick(RivalKart*k,RivalSpeedCtrl*s){
    if(!gp()||!ds.ready||!k||unsigned(k->mNo)>=8||!k->mBodyCtrl)return false;
    auto n=ddnav::lookup(k->mBodyCtrl,k);if(!n)return false;auto p0=nav(k->mBodyCtrl).line.getNext();
    if(!p0||!p0->getPointData()||!GetKartCtrl()->GetDriveCont(k->mNo))return false;
    const auto bend=*reinterpret_cast<const signed char*>(reinterpret_cast<const u8*>(p0->getPointData())+0x14);
    if(bend < -3 || bend > 3)return false;
    const unsigned count=nKarts();if(!count||count>8)return false;
    // During startup missing ranks are not a valid original table index.
    if(ddgp::validRankCount215!=count){
        ddgp::validRankCount215=0;
        for(unsigned i=0;i<count;i++){auto o=ds.all[i];if(o<0||unsigned(o)>=count||!rows[o].k||!ddgp::source(rows[o].k))return false;}
        ddgp::validRankCount215=count;
    }
    const int id=k->mNo;auto&row=rows[id];if(row.k!=k||row.s!=s)return false;
    auto q=p32(row.sp);ST32(p32(row.rk)+0x3c,p32(n->ctx));ST32(p32(n->rk)+0x44,q);
    STF32(q+0x34,s->mMaxSpeed);STF32(q+0x3c,s->mOffsetMaxSpeed);
    longitudinal(q,id,bend);
    s->mMaxSpeed=LDF32(q+0x34);s->mOffsetMaxSpeed=LDF32(q+0x3c);
    drive(s).base=LDF32(q+0x2c);drive(s).limit=LDF32(q+0x30);
    if(auto slot=ddgp::slot(k))slot->speedOrder=int(LD32(q+0x44));
    ddgp::strengthening[id]=LD8(q+0x49);return true;
}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
#undef R
#undef SELF

RivalCtrlBase::RivalCtrlBase(RivalKart *kart):mRival(kart){}
bool RivalCtrlBase::isRival()const{
    if(auto r=ddgp::source(mRival))return r->base<=2;
    auto info=RCMGetManager()->mRaceInfo;
    int k=mRival->mNo;
    return (ddPilot&&k==0)||k>=nPlayers()&&(k==info->mRivalKarts[0]||k==info->mRivalKarts[1]);
}

RivalBodyCtrl::RivalBodyCtrl(RivalKart *k):RivalCtrlBase(k){new (_20) Navigation{};}
RivalBodyCtrl::~RivalBodyCtrl(){nav(this).~Navigation();}
void RivalBodyCtrl::reset(){
    ddspeed::resetOrder();
    topPlayer=lowestPlayer=-1;sCommonFlgs=0;
    for(int i=0;i<8;i++){rankOrder[i]=i;distance[i]=0;}
}
void RivalBodyCtrl::chkPlayerKartCondition(){
    if(ddspeed::rankSources()){ddspeed::updatePlayers();topPlayer=ddspeed::ds.top;lowestPlayer=ddspeed::ds.lowest;return;}
    // PAL 80243710 tests rank 1 among player karts and retains the last tie.
    sCommonFlgs&=~2u;topPlayer=lowestPlayer=-1;
    int last=1;
    for(int i=0;i<nPlayers()&&i<8;i++){
        auto c=RCMGetKartChecker(i);
        if(!c)continue;
        int rank=c->getRank();
        if(rank==1){sCommonFlgs|=2;topPlayer=i;}
        if(rank>=last){last=rank;lowestPlayer=i;}
    }
}
void RivalBodyCtrl::setRankArray(){
    if(ddspeed::buildOrder())return;
    int count=nKarts(),rank[8];
    for(int i=0;i<count;i++){
        auto check=RCMGetKartChecker(i);
        rank[i]=check&&check->getRank()>0?check->getRank():9;
        distance[i]=check?check->getTotalUnitDist():0;
        int j=i;
        while(j>0&&rank[rankOrder[j-1]]>rank[i]){rankOrder[j]=rankOrder[j-1];--j;}
        rankOrder[j]=i;
    }
}
void RivalBodyCtrl::resetBodyData(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_80245848>(*x);return;}
    if(auto v=ddRivalDrift(mRival))*v={};
    auto &b=nav(this);
    b.goal.zero();b.steering=b.angle=0;
    b.blocked=b.unstable=false;b.drift=b.swap=b.wall=0;
}
void RivalBodyCtrl::init(){
    if(ddnav::initialize(this,mRival))return;
    resetBodyData();
    auto &b=nav(this);
    b.line.reset();
    auto first=RCMGetCourse()->getFirstCLPoint(mRival->mNo);
    if(first&&first->getPrevPointNumber())b.line.init_ByCLPointPtr(first);
    resetPointData();
    b.initialized=true;
}
void RivalBodyCtrl::resetPointData(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_802455C8>(*x);return;}
    auto &b=nav(this);
    b.drift=0;
    if(auto p=b.line.getNext())p->getPosition(&b.goal);
}
void RivalBodyCtrl::comebackRescure(CLPoint *p,bool advance){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_80245548>(*x,ddnav::p32(p),advance);return;}
    if(!p||!p->getPrevPointNumber())return;
    resetBodyData();
    nav(this).line.init_ByCLPointPtr(p);
    if(advance)doNextPoint(true);
    resetPointData();
}
void RivalBodyCtrl::chkBodyCondition(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::bodyCondition(*x);return;}
    if(!nav(this).initialized)mRival->Init();
    const auto status=mRival->mBody->mCarStatus;
    nav(this).blocked=(status&0x01580800u)!=0;
    nav(this).unstable=(status&0x05580c10u)!=0;
}
void RivalBodyCtrl::doNextPoint(bool force){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_80243858>(*x,force);return;}
    auto &b=nav(this);
    CLPoint *p=b.line.getNext();
    if(!p||!p->getNextPointNumber())return;
    const auto &pos=mRival->mBody->mPos;
    if(force||b.line.chkIsOverFwPoint(pos)||b.line.chkArriveAtFwPoint(pos,100.f)){
        b.line.changeNextPoint();
        b.line.getNext()->getPosition(&b.goal);
    }
}
void RivalBodyCtrl::doColWallCtrl(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::wall(*x);return;}
    auto &b=nav(this);
    if(mRival->mBody->mBodyGround.getAttribute()==CrsGround::Attr_2){
        if(++b.wall>=30){
            if(auto p=GetKartCtrl()->GetKartCenterPtr(mRival->mNo))comebackRescure(p,true);
            b.wall=0;
        }
    }else b.wall=0;
}
// PAL 80245db0: correct the basis as a unit, keeping the physics
// origin and the offset used by the driver and kart meshes distinct.
void RivalBodyCtrl::doRotPose(TVec3f dir,float amount){
    auto body=mRival->mBody;
    if(dir.isZero())return;
    dir.normalize();
    dir.scale(body->mSpeedScale*amount);
    TVec3f forward=body->_308,right,up;
    forward.add(dir);
    if(forward.isZero())return;
    forward.normalize();
    right.cross(body->_2fc,forward);
    if(right.isZero())return;
    right.normalize();
    up.cross(forward,right);
    up.normalize();
    body->_2f0=right;body->_2fc=up;body->_308=forward;
    auto &m=body->_110;
    m[0][0]=right.x;m[1][0]=right.y;m[2][0]=right.z;
    m[0][1]=up.x;m[1][1]=up.y;m[2][1]=up.z;
    m[0][2]=forward.x;m[1][2]=forward.y;m[2][2]=forward.z;
    PSMTXCopy(m,body->mPlayerPosMtx);
    float offset=GetKartCtrl()->GetKartBodyOffset(mRival->mNo);
    for(int i=0;i<3;i++)body->mPlayerPosMtx[i][3]+=offset*m[i][1];
}
void RivalBodyCtrl::doRotPosSterr(const TVec3f &dir){
    TVec3f forward,cross;
    ObjUtility::getKartZdir(mRival->mNo,&forward);
    forward.y=0;forward.normalize();
    cross.cross(dir,forward);
    auto &b=nav(this);
    b.angle=JMAAtan2Radian(cross.length(),dir.dot(forward))*57.2957795f;
    if(b.angle<=7.f)b.angle=0;
    auto speed=mRival->getSpeedCtrl();
    if(b.angle<7.f||(b.angle>=15.f&&speed&&speed->getMaxSpeed()>60.f))
        doRotPose(dir,(mRival->mBody->mCarStatus&0x40)?.075f:.15f);
    b.steering=clamp((cross.y>0.f?1.f:-1.f)*.7f*b.angle/15.f,-1.f,1.f);
    if(auto p=pad(mRival))p->mMainStick.mX=b.steering;
}
void RivalBodyCtrl::doSterrCtrl(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::steer(*x);return;}
    auto &b=nav(this);
    if(!b.line.getNext()||b.blocked)return;
    doNextPoint(false);
    TVec3f dir;
    dir.sub(b.goal,mRival->mBody->mPos);dir.y=0;
    if(!dir.isZero()){dir.normalize();doRotPosSterr(dir);}
}
void RivalBodyCtrl::doDriftCtrl(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::driftTick(*x);return;}
    auto &b=nav(this);
    auto point=b.line.getNext();
    if(!point||!point->getPointData()||b.unstable){b.drift=0;return;}
    auto data=point->getPointData();
    if(data->driftDir&&b.angle>15.f&&mRival->mBody->mTouchNum>=2){
        if(!b.drift)tap(mRival,0x20);
        b.drift=1+data->driftDuration;
    }
    if(b.drift){hold(mRival,0x20);--b.drift;}
}
void RivalBodyCtrl::doChangeDriverCtrl(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::swapDrivers(*x);return;}
    auto &b=nav(this);
    if(b.swap){--b.swap;return;}
    auto mgr=GetItemObjMgr();
    if(!mgr||b.unstable)return;
    int id=mRival->mNo;
    u8 tandem=mgr->getNowTandemDriverNum(id);
    if(tandem<2&&!mgr->getKartEquipItem(id,tandem)&&mgr->getKartEquipItem(id,1-tandem)){
        tap(mRival,0x10);b.swap=60;
    }
}
// PAL 80245544, 802468e0 and 802468e4 are literal blr routines.
void RivalBodyCtrl::doStateFlgCtrl(){}
RivalAwardBodyCtrl::RivalAwardBodyCtrl(RivalKart *k):RivalBodyCtrl(k){}
void RivalAwardBodyCtrl::doDriftCtrl(){}
void RivalAwardBodyCtrl::doChangeDriverCtrl(){}
void RivalAwardBodyCtrl::doNextPoint(bool force){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_802463AC>(*x,force);return;}
    RivalBodyCtrl::doNextPoint(force);
}
void RivalAwardBodyCtrl::doRotPosSterr(const TVec3f &d){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_80246510>(*x,ddnav::p32(&d));return;}
    RivalBodyCtrl::doRotPosSterr(d);doRotPose(d,.12f);
}
RivalAward2ndBodyCtrl::RivalAward2ndBodyCtrl(RivalKart *k):RivalAwardBodyCtrl(k){}
void RivalAward2ndBodyCtrl::doNextPoint(bool){} // 802468D8 returns false, never advances the parade follower CL.
void RivalAward2ndBodyCtrl::doSterrCtrl(){
    if(auto x=ddnav::lookup(this,mRival)){ddnav::step<ddnav::fn_802466A4>(*x);return;}
    // Unloaded course: no original CL input, do not invent a leader route.
}

float RivalSpeedCtrl::sCrsLevelParam;
int RivalSpeedCtrl::sComStrengthState;
u8 RivalSpeedCtrl::sConfusedFightModeFlg;
u8 RivalSpeedCtrl::sComWeakPointSwapFlg;
void RivalSpeedCtrl::LoadCrsLevelParam(){
    // PAL 80246f54, 374-byte big-endian table in MRAM.arc.
    sCrsLevelParam=0;courseRatio=curveRatio=1;
    char name[]="/Enemy/EnemyKart.dat";
    auto data=static_cast<const u8*>(ObjUtility::getPtrMainArc(name));
    if(!data||half(data)!=3||half(data+2)!=3||half(data+4)!=20)return;
    unsigned level=unsigned(RCMGetManager()->getRaceLevel());
    int index=courseIndex(RCMGetCourse()->getCourseID());
    data+=6+2*((level>2?2:level)*62+3*index);
    sCrsLevelParam=half(data);
    courseRatio=.01f*half(data+2);
    curveRatio=.01f*half(data+4);
}
namespace {
// PAL 8024704c builds the list once before any speed controller.
// Draw without replacement and retain the assigned rank across a retry.
u8 startRank[8],pool[8];
int available;
void assignRank(int k){
    if(unsigned(k)>=8)return;
    auto info=RCMGetManager()->mRaceInfo;
    if(ddPilot&&k==0){startRank[k]=1;return;}
    if(k<nPlayers()){startRank[k]=nKarts()-k;return;}
    for(int i=0;i<2;i++)if(k==info->mRivalKarts[i]){
        startRank[k]=RivalSpeedCtrl::sComStrengthState==2?1:1+(i^int(RivalSpeedCtrl::sComWeakPointSwapFlg));
        return;
    }
    if(!available){startRank[k]=8;return;}
    int pick=stGetRnd(2)->getRandomMax(available-1);
    startRank[k]=pool[pick];
    --available;
    for(int i=pick;i<available;i++)pool[i]=pool[i+1];
}
}
void RivalSpeedCtrl::ResetInit(){
    auto info=RCMGetManager()->mRaceInfo;
    sComStrengthState=1;
    sComWeakPointSwapFlg=0;
    int human=0,com=0;
    for(int i=0;i<nKarts();i++){
        int &best=i<nPlayers()?human:com;
        if(info->mPointTable[i]>best)best=info->mPointTable[i];
    }
    int a=info->mRivalKarts[0],b=info->mRivalKarts[1];
    if(human-com<=-5){
        sComStrengthState=0;
        if(unsigned(a)<8&&unsigned(b)<8)sComWeakPointSwapFlg=info->mPointTable[a]>info->mPointTable[b];
    }else if(info->getRaceLevel()!=LVL_50CC&&human-com>=4)sComStrengthState=2;
    int reserved=(a>=0)+(b>=0);
    available=0;
    for(int r=reserved+1;r<=nKarts()-nPlayers();r++)pool[available++]=r;
}
void RivalSpeedCtrl::StartInit(){
    sConfusedFightModeFlg=0;
    ResetInit();
}
RivalSpeedCtrl::RivalSpeedCtrl(RivalKart *k):RivalCtrlBase(k),mMaxSpeed(0),mOffsetMaxSpeed(0){
    new (_20) Drive{};drive(this).kart=k;
    assignRank(k->mNo);
    int kartId246=k->mNo;
    if(unsigned(kartId246)<8){
        auto race=RCMGetManager();
        custom246[kartId246]=0;if(ddPilot&&kartId246==0){custom246[0]=2;normal246[0]=startRank[0]=1;}
        if(ddCPU246&&kartId246>0&&nPlayers()==1&&nKarts()==8&&
           race->isRaceModeGp()&&!race->isWaitDemoMode()&&race->getConsoleNumber()==1){
            int slot=startRank[kartId246];
            // The GP points bonus can allocate rank 1 twice. Split that
            // tie for dealing only, otherwise a single red could be doubled.
            if(sComStrengthState==2&&kartId246==race->mRaceInfo->mRivalKarts[1])slot=2;
            unsigned c=deal246(ddCPU246,slot);
            custom246[kartId246]=c;
            if(c){
                normal246[kartId246]=seed246(c,slot);
                startRank[kartId246]=initial246(c,slot,sComStrengthState==2);
            }
        }
    }
    ddRivalRankAttach(k,startRank[k->mNo]);
    // PAL acceleration per kart ID at 80362160.
    static constexpr float rates[]={.75f,.5f,1,1.5f,1,1.5f,.75f,.5f,.75f,.5f,.75f,1.5f,1,1.5f,1,.75f,1,1.5f,.5f,1.5f,.75f};
    unsigned id=RCMGetManager()->getKartInfo(k->mNo)->getKartID();
    drive(this).accel=id<21&&!sConfusedFightModeFlg?rates[id]:2.f;
}
void RivalSpeedCtrl::reset(){
    if(auto r=ddgp::slot(mRival))r->speedOrder=-1;
    Drive &d=drive(this);
    d.stopped=false;d.base=d.limit=GetKartCtrl()->GetMaxSpeed(mRival->mNo);
    mMaxSpeed=mOffsetMaxSpeed=0;ddspeed::bind(mRival,this);
}
void RivalSpeedCtrl::init(){
    reset();
    if(auto r=ddgp::source(mRival))ddRivalRankReset(r,r->allocated);
    if(!sConfusedFightModeFlg)initStartDash();
}
void RivalSpeedCtrl::initStartDash(){
    // 80247348, tables 80361fec..803620ab. Only the two seeded
    // rivals compare a random draw. Other entrants compare against zero.
    static constexpr float dash[3][8]={
        {},{1,.9f,.5f,.2f},{1,1,1,.8f,.6f,.3f}
    };
    static constexpr float spin[3][8]={
        {0,0,0,0,.1f,.3f,.6f,.7f},{0,0,0,0,0,0,.2f,.3f},{}
    };
    int k=mRival->mNo;
    if((k<nPlayers()&&!(ddPilot&&k==0))||unsigned(k)>=8)return;
    unsigned rank=startRank[k]-1;
    if(rank>=8)return;
    unsigned level=RCMGetManager()->getRaceLevel();
    if(level>2)level=2;
    float roll=stGetRnd(2)->get_ufloat_1();
    bool seeded=isRival();
    auto &result=mRival->mBody->_5c2;
    result=0;
    if((seeded?roll:0.f)<dash[level][rank]||dash[level][rank]>=1.f){
        result=1;
        mMaxSpeed=drive(this).limit;
    }else if(!seeded&&spin[level][rank]>0)result=2;
}
void RivalSpeedCtrl::doAccelCtrl(){if(!drive(this).stopped)mMaxSpeed+=drive(this).accel;}
void RivalSpeedCtrl::clampMaxSpeed(){
    if(mMaxSpeed>drive(this).limit)mMaxSpeed=drive(this).limit;
}
void RivalSpeedCtrl::stop(){if(ddspeed::gp())return;drive(this).stopped=true;mMaxSpeed=0;}
void RivalSpeedCtrl::doPlayerDistSpeedCtrl(){
    if(lowestPlayer<0||mRival->mNo<nPlayers())return;
    int target=topPlayer>=0?topPlayer:lowestPlayer;
    mOffsetMaxSpeed=clamp((distance[target]-distance[mRival->mNo])*courseRatio,-1.f,1.f)*sCrsLevelParam;
}
void RivalSpeedCtrl::doCurveDegSpdCtrl(){
    auto &b=nav(mRival->mBodyCtrl);
    drive(this).limit*=1-clamp((b.angle-15.f)/150.f,0,.35f)*clamp(curveRatio,0,1);
}
void RivalSpeedCtrl::doSpeedCtrl(){
    if(ddspeed::raceTick(mRival,this))return;
    ddRivalRankTick(mRival,nav(mRival->mBodyCtrl).blocked,sConfusedFightModeFlg);
    auto &d=drive(this);
    if(d.stopped)return;
    hold(mRival,0x100);
    d.base=GetKartCtrl()->GetMaxSpeed(mRival->mNo);
    mOffsetMaxSpeed=0;
    doPlayerDistSpeedCtrl();
    d.limit=d.base+mOffsetMaxSpeed;
    if(d.limit<0)d.limit=0;
    doCurveDegSpdCtrl();
    if(!nav(mRival->mBodyCtrl).blocked)doAccelCtrl();
    clampMaxSpeed();
}
RivalAwardDemoSpeedCtrl::RivalAwardDemoSpeedCtrl(RivalKart *k):RivalSpeedCtrl(k),_4c{}{}
void RivalAwardDemoSpeedCtrl::reset(){RivalSpeedCtrl::reset();drive(this).accel=0.f;__builtin_memset(_4c,0,sizeof _4c);}
void RivalAwardDemoSpeedCtrl::initStartDash(){drive(this).kart->mBody->_5c2=0;}
void RivalAwardDemoSpeedCtrl::doAccelCtrl(){mMaxSpeed+=drive(this).accel;}
void RivalAwardDemoSpeedCtrl::stop(){_4c[2]=1;}
void RivalAwardDemoSpeedCtrl::stop_immediately(){_4c[3]=1;}
void RivalAwardDemoSpeedCtrl::doAccelMaxSpdCtrl(){
    auto &d=drive(this);d.limit=30.f;d.accel=1.f;
    doAccelCtrl();auto live=ddRivalDrift(drive(this).kart);
    if((live&&live->live&&live->state==2)||mMaxSpeed>=d.limit)mMaxSpeed=d.limit;
}
void RivalAwardDemoSpeedCtrl::doSpeedCtrl(){
    unsigned ticks=_4c[0]+256*_4c[1];
    if(_4c[2]&&!_4c[3]){
        ++ticks;_4c[0]=u8(ticks);_4c[1]=u8(ticks>>8);
        if(ticks>=300)_4c[3]=1;
    }
    if(_4c[3]){mMaxSpeed=0;return;}
    hold(drive(this).kart,0x100);
    // The recovered header omits the virtual qualifier at PAL slot 0x34.
    if(RCMGetManager()->isAwardDemoMode()&&drive(this).kart->mNo!=0)
        static_cast<RivalAwardDemo2ndSpeedCtrl*>(this)->doAccelMaxSpdCtrl();
    else doAccelMaxSpdCtrl();
}
RivalAwardDemo2ndSpeedCtrl::RivalAwardDemo2ndSpeedCtrl(RivalKart *k):RivalAwardDemoSpeedCtrl(k),_50{}{const float gap=500.f;__builtin_memcpy(_50+4,&gap,4);}
RivalAwardDemo2ndSpeedCtrl::~RivalAwardDemo2ndSpeedCtrl()=default;
void RivalAwardDemo2ndSpeedCtrl::reset(){RivalAwardDemoSpeedCtrl::reset();_50[0]=0;} // 80248194 does not reset the desired gap; ctor sets 500.
void RivalAwardDemo2ndSpeedCtrl::set_speeddown(){_50[0]=1;}
void RivalAwardDemo2ndSpeedCtrl::doAccelCtrl(){} // PAL 8024838c
void RivalAwardDemo2ndSpeedCtrl::doAccelMaxSpdCtrl(){
    float gap;__builtin_memcpy(&gap,_50+4,4);
    if(_50[0]){gap=1000.f;__builtin_memcpy(_50+4,&gap,4);_50[0]=0;}
    auto &d=drive(this);TVec3f p,delta;ObjUtility::getKartPos(drive(this).kart->mNo,&p);
    delta.sub(nav(drive(this).kart->mBodyCtrl).goal,p);
    const float e=.01f*(PSVECMag(&delta)-gap),factor=e>1.f?1.f:e,mag=__builtin_fabsf(factor);
    d.limit=30.f;d.accel=2.f*mag;mMaxSpeed+=d.accel;
    if(factor>0.f)d.limit=__builtin_fmaf(25.f,factor,d.limit);
    else mMaxSpeed*=__builtin_fmaf(-.07f,mag,1.f);
    auto live=ddRivalDrift(drive(this).kart);
    if((live&&live->live&&live->state==2)||mMaxSpeed>=d.limit)mMaxSpeed=d.limit;
}
RivalStaffRollDemoSpeedCtrl::RivalStaffRollDemoSpeedCtrl(RivalKart *k):RivalAwardDemoSpeedCtrl(k),_50{}{}
RivalStaffRollDemoSpeedCtrl::~RivalStaffRollDemoSpeedCtrl()=default;
void RivalStaffRollDemoSpeedCtrl::reset(){RivalAwardDemoSpeedCtrl::reset();mMaxSpeed=60;_50[0]=0;}
void RivalStaffRollDemoSpeedCtrl::stop_immediately(){_50[0]=1;}
void RivalStaffRollDemoSpeedCtrl::doSpeedCtrl(){if(_50[0])mMaxSpeed=0;else hold(drive(this).kart,0x100);}

RivalItemCtrl::RivalItemCtrl(RivalKart *k):RivalCtrlBase(k){new (_20) Use{};}
RivalItemCtrl::~RivalItemCtrl()=default;
void RivalItemCtrl::reset(){use(this)={};}
void RivalItemCtrl::init(){reset();}
// Same shared race RNG (stGetRnd(2)), not an independent per-CPU seed.
extern "C" __attribute__((noinline)) bool ddRivalThrowDirection(stRandom *rng,bool rule,bool easiest,int rank,unsigned humanRanks) {
    // Human rank r contributes bit r; PAL 80243530 excludes absent pads.
    const auto has=[&](int r){return r>=1&&r<=8&&(humanRanks&(1u<<r));};
    if(!rule)return !easiest&&has(rank-1);
    if(!easiest && (rank==1 || has(rank+1)))return false;
    return rng->get_ufloat_1()>=.2f;
}
extern "C" __attribute__((noinline)) unsigned ddRivalAwardDelay(stRandom *rng,unsigned id,bool *sequence){
    *sequence=false;
    // Original 80361d18 acquisition dispatch. The order of draws matters
    // across every CPU kart sharing stream 2, especially triple items.
    if(id==17||id==19){*sequence=rng->get_ufloat_1()>.7f;return 30+rng->getRandomMax(90);}
    if(id==18){auto d=60+rng->getRandomMax(180);*sequence=rng->get_ufloat_1()>.7f;return d;}
    switch(id){
    case 3:case 4:case 15:return rng->getRandomMax(240);
    case 2:case 10:case 11:case 13:case 14:return 30+rng->getRandomMax(30);
    case 5:case 6:case 7:return 60+rng->getRandomMax(180);
    case 12:return 60+rng->getRandomMax(60);
    default:return 30+rng->getRandomMax(90);
    }
}
void RivalItemCtrl::setThrowFlg(bool canThrowBack){
    auto r=RCMGetManager();auto rng=stRandom::sRndMgr[2];if(!r||!rng)return;
    unsigned hr=0;
    for(int i=0;i<r->mRaceInfo->getPlayerKartNumber()&&i<8;++i){
        auto entry=r->getKartInfo(i);auto ck=r->getKartChecker(i);
        if(entry&&entry->getPad(0)&&ck){int rank=ck->getRank();if(rank>=1&&rank<=8)hr|=1u<<rank;}
    }
    auto mine=r->getKartChecker(mRival->mNo);
    use(this).front=ddRivalThrowDirection(rng,canThrowBack,r->mRaceInfo->getRaceLevel()==0,mine?mine->getRank():0,hr);
}
void RivalItemCtrl::startItem(ItemObj *item){
    auto &u=use(this);auto rng=stRandom::sRndMgr[2];if(!rng||!item)return;
    u.item=item;u.age=0;u.active=true;
    const unsigned id=item->getKind();
    setThrowFlg(id!=3&&id!=4);
    u.delay=ddRivalAwardDelay(rng,id,&u.sequence);
    if(auto rank=ddgp::source(mRival)){
        unsigned tier=skill246(mRival->mNo,rank->base);
        if(tier)u.delay=itemDelay246(u.delay,tier);
    }
}
void RivalItemCtrl::triggerButton(){tap(mRival,GetKartCtrl()->getKartPad(mRival->mNo)->mItemMask);}
void RivalItemCtrl::triggerButtonStickFront(float amount){triggerButton();if(auto p=pad(mRival))p->mMainStick.mY=amount;}
void RivalItemCtrl::triggerButtonStickBack(float amount){triggerButtonStickFront(-amount);}
// PAL 80243cb0 and 80243e58. The center test uses the *course*'s width,
// not an arbitrary screen distance or a fitted CPU steering angle.
extern "C" __attribute__((noinline)) bool ddRivalCenterTest(const TVec3f *prev,const TVec3f *next,const TVec3f *body,float width,float threshold){
    TVec3f d,lat;d.set(next->x-prev->x,0.f,next->z-prev->z);stVecNormalize(d);
    lat.set(-d.z,0.f,d.x);stVecNormalize(&lat);
    const float side=lat.x*(body->x-next->x)+lat.z*(body->z-next->z);
    return (1.f-__builtin_fabsf(side)/(width+.01f))>=threshold;
}
extern "C" __attribute__((noinline)) bool ddRivalIsCourseCenter(RivalBodyCtrl* ctrl,int k){
    auto &n=nav(ctrl);auto prev=n.line.getPrev();auto next=n.line.getNext();
    if(!prev||!next||!next->getPointData())return false;
    TVec3f a,b,c;prev->getPosition(&a);next->getPosition(&b);ObjUtility::getKartPos(k,&c);
    return ddRivalCenterTest(&a,&b,&c,.5f*next->getPointData()->scale,.5f);
}
// PAL 80243f98, positive lookahead 2: use indexed successor zero;
// project into XZ, then use the game's own atan lookup (not degrees fitted to a track).
extern "C" __attribute__((noinline)) float ddRivalRoadInterior(const TVec3f*p,const TVec3f*here,const TVec3f*n){
    TVec3f in,out,cross;in.set(p->x-here->x,0.f,p->z-here->z);
    out.set(n->x-here->x,0.f,n->z-here->z);stVecNormalize(in);stVecNormalize(out);
    cross.cross(out,in);float dot=out.x*in.x+out.z*in.z;
    return 57.295780181884766f*JMAAtan2Radian(cross.length(),dot);
}
extern "C" __attribute__((noinline)) bool ddRivalKnownBoostRule(unsigned kind,int mode,int swerve,int forbidden,unsigned carLow,float angle){
    if(mode==2)return false;
    if(kind==5||kind==12){
        if(forbidden)return false;
        if(!swerve)return true;
        if(swerve< -1||swerve>1)return false;
    }
    return !(carLow&0x2002c000U)&&(180.f-angle)<30.f;
}
static bool ddRivalBoostRouteAllows(RivalBodyCtrl*ctrl,KartBody*b,int kind){
    auto first=nav(ctrl).line.getNext();if(!first||!first->getPointData())return false;
    auto data=first->getPointData();int sw=(signed char)data->swerve,no=data->isNoMushroomZone;
    // A known necessary condition is safe even if the earlier CPU steering
    // port has no exact original phase provider. Do not substitute nav.drift
    // (a remaining-input counter) for the retail discriminator.
    if((kind==5||kind==12)&&(no||!sw||sw>1||sw< -1))
        return ddRivalKnownBoostRule(kind,-1,sw,no,(unsigned)b->mCarStatus,0.f);
    if(b->mCarStatus&0x2002c000ULL)return false;
    CLPoint *q=first;for(int j=0;j<2;j++){if(!q->getNextPointNumber())return false;q=q->getNextPoint(0);if(!q)return false;}
    if(!q->getPrevPointNumber()||!q->getNextPointNumber())return false;
    auto pp=q->getPrevPoint(0),nn=q->getNextPoint(0);if(!pp||!nn)return false;
    TVec3f prev,center,next;pp->getPosition(&prev);q->getPosition(&center);nn->getPosition(&next);
    return ddRivalKnownBoostRule(kind,-1,sw,no,(unsigned)b->mCarStatus,ddRivalRoadInterior(&prev,&center,&next));
}
void RivalItemCtrl::doItemCtrl(){
    if((mRival->mBody->mGameStatus&0x20)||nav(mRival->mBodyCtrl).blocked)return;
    auto mgr=GetItemObjMgr();if(!mgr)return;
    auto item=mgr->getKartEquipItem(mRival->mNo,mgr->getNowTandemDriverNum(mRival->mNo));
    auto &u=use(this);
    if(!item){u.item=nullptr;u.active=false;return;}
    if(item!=u.item && !u.active)startItem(item);
    if(!u.active||!u.item)return;
    if(GetKartCtrl()->CheckChange(mRival->mNo))return;
    const unsigned kind=u.item->getKind();
    if(kind==7||kind==10||kind==13||kind==14){
        // 80242c5c and 80242ce8 have exactly the same readiness test.
        if(++u.age>u.delay){triggerButton();u.age=u.delay=0;u.active=false;}
        return;
    }
    // 80241e24, 8024221c, 80242368, 80242448, 8024257c.
    // A rear throw waits for the central half of the road, up to tick 360.
    const bool shell=kind==0||kind==1||kind==2||kind==9||kind==16||kind==20||kind==21;
    const bool banana=kind==3||kind==4||kind==15;
    if(shell||banana||kind==8||kind==11){
        if(++u.age<=u.delay)return;
        if(u.front){
            if(shell)triggerButton();
            else {
                auto rng=stRandom::sRndMgr[2];if(!rng)return;
                const float x=rng->get_ufloat_1();
                triggerButtonStickFront(banana?__builtin_fmaf(.5f,x,.5f):__builtin_fmaf(.8f,x,.2f));
            }
        }else{
            if(!ddRivalIsCourseCenter(mRival->mBodyCtrl,mRival->mNo)&&u.age<=360)return;
            triggerButtonStickBack(1.f);
        }
        u.age=u.delay=0;u.active=false;return;
    }
    // PAL 80241f68..421ac: subsequent green/red shell volley.
    if(kind==17||kind==19){
        if(++u.age<=u.delay)return;
        if(u.front)triggerButton();
        else {
            if(!ddRivalIsCourseCenter(mRival->mBodyCtrl,mRival->mNo)&&u.age<=360&&!u.sequence)return;
            triggerButtonStickBack(1.f);
        }
        // triggerButton clears the active bit when the manager reports no
        // children. The retail caller still updates the next direction/timer.
        u.active=u.item->getSuccessionItemNum()!=0;u.age=u.delay=0;
        setThrowFlg(true);
        if(!u.sequence)if(auto r=stRandom::sRndMgr[2])u.delay=60+r->getRandomMax(60);
        return;
    }
    // The four remaining strategies need upstream RivalBodyCtrl mode 2.
    // Until its producer is recovered, keep the old port's conservative
    // eligibility and apply the original course/status veto to it. This is
    // not full positive-frame parity for these four.
    auto original=ddRivalDrift(mRival);
    if((!original||!original->live)&&(u.item->getState()!=ItemObj::StateEquip||nav(mRival->mBodyCtrl).swap>30))return;
    if(++u.age<=u.delay)return;
    if(original&&original->live&&original->state==2)return;
    if(!ddRivalBoostRouteAllows(mRival->mBodyCtrl,mRival->mBody,kind))return;
    triggerButton();u.age=0;u.delay=0;
    if(kind==12){if(auto rng=stRandom::sRndMgr[2])u.delay=30+rng->getRandomMax(40);}
    else if(kind==18)u.active=u.item->getSuccessionItemNum()!=0;
    else u.active=false;

}

extern "C" bool ddRetailExhaustRivalAccel(RivalKart*k){return k&&k->mBodyCtrl&&!nav(k->mBodyCtrl).blocked;}

// B129. Local to this TU, same zero-fill helper as the kart units.
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
__asm__(".set memset,ddLocalSpanFill");
#endif
