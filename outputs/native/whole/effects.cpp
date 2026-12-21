// Native race effects. Managers and their model pools live in the race heap.
#include "Kaneshige/RaceMgr.h"
#include "Sato/J3DEfctHeart.h"
#include "Sato/ItemHeart.h"
#include "Sato/ObjUtility.h"
#include "Sato/EffectScreen.h"
#include "Sato/stEffectMgr.h"
#include "Kaneshige/KartLoader.h"
#include "JSystem/J3D/J3DTransform.h"
#include "Sato/JPEffectPerformer.h"
#include "Yamamoto/kartPad.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartBody.h"
#include "Osako/ResMgr.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "JSystem/J2D/J2DPicture.h"
#include <stdio.h>
#include <math.h>
using JGeometry::TVec3f;
namespace {
void *resource(const char *name){return ResMgr::getPtr(ResMgr::mcArcMRAM,name);}
struct Brks {void *files[2][3][3];};
template<class T> T &state(u8 *p){return *reinterpret_cast<T*>(p);}
struct Flight {
    MtxPtr body;
    ItemObj *item;
    TVec3f pos,start;
    bool active;
};
static_assert(sizeof(Flight)<=sizeof(J3DEfctHeart::_f5)-3);
Flight &flight(J3DEfctHeart *h){return state<Flight>(h->_f5+3);}
void finish(J3DEfctHeart *h){
    if(h->mHeartLink&&h->mHeartLink->mLostNum>0)--h->mHeartLink->mLostNum;
    h->mHeartLink=nullptr;
    flight(h).active=false;
}
struct Ice final:J3DEffectObj {
    MtxPtr body;
    unsigned age;
    bool active;
    Ice(){onlyinit();}
    void onlyinit()override{body=nullptr;init();}
    void init()override{age=0;active=false;}
    void calc()override{
        if(!body||++age>300){active=false;return;}
        mModel.setBaseTRMtx(body);
    }
    void setTrigger()override{active=false;}
};
struct Pool {
    Ice *ice;
    J3DEfctHeart *hearts;
    J3DModelData *iceData,*heartData;
    unsigned count;
    template<class F> void each(F visit,bool all=false){
        for(unsigned i=0;i<count;i++)
            if(all||ice[i].active)visit(ice[i]);
        for(unsigned i=0;i<count*2;i++)
            if(all||flight(&hearts[i]).active)visit(hearts[i]);
    }
};
J3DModelData *modelData(const char *name){
    auto src=resource(name);
    auto data=src?J3DModelLoaderDataBase::load(src,0x11020030):nullptr;
    if(data)ExModel::patchModelData(data);
    return data;
}
}
J3DEfctKartAnmMgr *J3DEfctKartAnmMgr::sJ3DKartAnmMgr;
J3DEfctKartAnmMgr::J3DEfctKartAnmMgr():_00{}{
    auto table=new Brks{};
    new(_00) Brks*(table);
    const char *suffix[]={"star","dark","frez"};
    for(int kart=0;kart<=1;kart++)for(int id=0;id<3;id++)for(int n=0;n<3;n++){
        // MRAM contains three dark variants but only drv0_frez and no kart freeze.
        if((id!=1&&n)||(kart&&id==2))continue;
        char name[48];
        snprintf(name,sizeof name,"/%s/%s%d_%s.brk",kart?"Kart":"Driver",kart?"krt":"drv",n,suffix[id]);
        table->files[kart][id][n]=resource(name);
    }
}
void *J3DEfctKartAnmMgr::getSimpleCharBrkAnm(u32 id,u8 n){
    return id<3&&n<3?state<Brks*>(_00)->files[0][id][n]:nullptr;
}
void *J3DEfctKartAnmMgr::getSimpleKartBrkAnm(u32 id,u8 n){
    return id<3&&n<3?state<Brks*>(_00)->files[1][id][n]:nullptr;
}

J3DEffectMgr *J3DEffectMgr::sJ3DMgr;
J3DEffectMgr::J3DEffectMgr():_00{}{
    static_assert(sizeof(Pool)<=sizeof _00);
    new(_00) Pool{};
    loadJ3DdataAll();createAll();
}
void J3DEffectMgr::loadJ3DdataAll(){
    auto &p=state<Pool>(_00);
    p.iceData=modelData("/Effect/IceRock.bmd");
    p.heartData=modelData("/Item/heart.bmd");
}
void J3DEffectMgr::createAll(){
    auto &p=state<Pool>(_00);
    p.count=RCMGetManager()->getKartNumber();
    p.ice=new Ice[p.count];
    p.hearts=new J3DEfctHeart[p.count*2];
    for(unsigned i=0;i<p.count;i++){
        if(p.iceData)p.ice[i].mModel.setModelData(p.iceData);
        if(p.heartData)for(unsigned j=0;j<2;j++)p.hearts[2*i+j].mModel.setModelData(p.heartData);
    }
}
void J3DEffectMgr::createModel(JKRSolidHeap *heap,u32 views){
    state<Pool>(_00).each([&](J3DEffectObj &o){
        if(o.mModel.isAvailable())o.mModel.createModel(heap,views,0x80000);
    },true);
}
void J3DEffectMgr::reset(){state<Pool>(_00).each([](J3DEffectObj &o){o.init();},true);}
void J3DEffectMgr::remove(J3DEffectObj *obj){if(obj)obj->init();}
J3DEffectObj *J3DEffectMgr::setEffectKart(int owner,int type,Mtx m){
    auto &p=state<Pool>(_00);
    if(unsigned(owner)>=p.count)return nullptr;
    if(type==3){
        Ice &i=p.ice[owner];i.init();i.body=m;i.active=true;return &i;
    }
    if(type!=4)return nullptr;
    auto h=p.hearts+2*owner;
    if(flight(h).active){
        if(flight(h+1).active){h->init();h[1].init();}
        else ++h;
    }
    h->init();flight(h).body=m;flight(h).active=true;
    return h;
}
void J3DEffectMgr::calc(){state<Pool>(_00).each([](J3DEffectObj &o){o.calc();});}
void J3DEffectMgr::update(){
    state<Pool>(_00).each([](J3DEffectObj &o){if(o.mModel.getModel())o.update();});
}
void J3DEffectMgr::viewCalc(u32 view){
    state<Pool>(_00).each([&](J3DEffectObj &o){if(o.mModel.getModel())o.mModel.viewCalc(view);});
}
void J3DEffectMgr::setCurrentViewNo(u32 view){
    state<Pool>(_00).each([&](J3DEffectObj &o){if(o.mModel.getModel())o.mModel.setCurrentViewNo(view);});
}
J3DEfctHeart::J3DEfctHeart(){onlyinit();}
J3DEfctHeart::~J3DEfctHeart()=default;
void J3DEfctHeart::onlyinit(){new(_f5+3) Flight{};init();}
void J3DEfctHeart::init(){
    _dc=_dd=_de=_f0=_f4=0;_ec=0;mHeartLink=nullptr;
    flight(this)=Flight{};
}
void J3DEfctHeart::initFunc_Rolling(){_ec=0;_dc=0;}
void J3DEfctHeart::doFunc_Rolling(){
    auto &f=flight(this);
    if(!f.body)return;
    float a=float(_ec%90)*(6.2831853f/90)+(_f4?3.14159265f:0);
    TVec3f local;local.set(110*sinf(a),62+8*sinf(2*a),110*cosf(a));
    PSMTXMultVec(f.body,&local,&f.pos);
}
void J3DEfctHeart::setHitStartPos(const ItemObj &obj){flight(this).start=flight(this).pos=obj.getPos();}
void J3DEfctHeart::initItemHit(const ItemObj &obj){
    setHitStartPos(obj);_dd=_dc;_dc=4;_ec=0;
}
void J3DEfctHeart::setMoveEfct(ItemObj *item,ItemHeart *heart){
    mHeartLink=heart;
    if(!item){finish(this);return;}
    flight(this).item=item;
    _dd=_dc;_dc=1;_ec=0;
}
void J3DEfctHeart::doPosLerp(TVec3f *out,const TVec3f &dest){
    auto &a=flight(this).start;
    float t=_ec<12?_ec/12.f:1.f;
    out->set(a.x+(dest.x-a.x)*t,a.y+(dest.y-a.y)*t+120*t*(1-t),a.z+(dest.z-a.z)*t);
}
void J3DEfctHeart::doFunc_MoveToHand(){
    auto &f=flight(this);
    if(!f.item||f.item->getState()!=9){finish(this);return;}
    doPosLerp(&f.pos,f.item->getPos());
    if(_ec>=12){f.item->setStateEquip(true,true);finish(this);}
}
void J3DEfctHeart::doFunc_ColItemDisappear(){
    if(_ec>=12){finish(this);return;}
    flight(this).pos.y+=3;
}
void J3DEfctHeart::calc(){
    auto &f=flight(this);
    if(!f.active)return;
    switch(_dc){
        case 0:doFunc_Rolling();break;
        case 1:doFunc_MoveToHand();break;
        case 2:f.active=false;return;
        case 3:doFunc_ColItemDisappear();break;
    }
    if(!f.active)return;
    Mtx m;PSMTXRotRad(m,'y',.08f*_ec);
    m[0][3]=f.pos.x;m[1][3]=f.pos.y;m[2][3]=f.pos.z;
    mModel.setBaseTRMtx(m);
    float s=_dc==3?1-_ec/12.f:1.f;
    TVec3f scale;scale.set(s,s,s);mModel.setBaseScale(scale);
    ++_ec;
}
void J3DEfctHeart::update(){if(flight(this).active)mModel.update(0);}

namespace {
// EffectScreenMgr::IsContinue is also the kart second-pass selector.
enum { Thunder=1,Demo=3,Bomb=2,Inactive=5 };
struct Screen {
    int kind;
    unsigned age,duration;
    u8 alpha[4];
};
void overlay(Screen &s,u32 view,u8 r,u8 g,u8 b,unsigned opacity){
    if(view>=4||!s.alpha[view]||!opacity)return;
    auto camera=RCMGetCamera(view);
    float w=camera->GetVpWidth(),h=camera->GetVpHeight();
    if(w<=0||h<=0)return;
    J2DOrthoGraph graph(camera->GetVpPosh(),camera->GetVpPosv(),w,h,-1.f,1.f);
    graph.setOrtho(0,0,w,h,-1.f,1.f);
    graph.setPort();
    J2DFillBox(0,0,w,h,JUtility::TColor(r,g,b,s.alpha[view]*opacity/255));
}
}
EffectScreenMgr *EffectScreenMgr::ThisMgr;
EffectScreenMgr::EffectScreenMgr():_00{}{new(_00) Screen{};reset();}
void EffectScreenMgr::reset(){state<Screen>(_00)=Screen{Inactive,0,0,{}};}
void EffectScreenMgr::calc(){
    auto &s=state<Screen>(_00);
    if(s.kind==Inactive||s.age>=s.duration)return;
    // PAL doDemo stays active at alpha 190 until a reset or another effect.
    if(++s.age==s.duration&&s.kind!=Demo)reset();
}
bool EffectScreenMgr::IsContinue(EffectScreen::ScreenKind kind){return state<Screen>(_00).kind==int(kind);}
void EffectScreenMgr::startDemoScreen(){state<Screen>(_00)=Screen{Demo,0,10,{190,190,190,190}};}
void EffectScreenMgr::flashThunder(int owner){
    auto &s=state<Screen>(_00);
    s=Screen{Thunder,0,50,{}};
    for(int i=0;i<4&&i<RCMGetManager()->getCameraNumber();i++)
        if(RCMGetCamera(i)->GetTargetNum()!=owner)s.alpha[i]=210;
}
void EffectScreenMgr::flashBombExplosion(u8 id,const TVec3f &pos){
    auto &s=state<Screen>(_00);
    s=Screen{Bomb,0,7,{}};
    for(int i=0;i<4&&i<RCMGetManager()->getCameraNumber();i++){
        auto camera=RCMGetCamera(i);
        TVec3f eye;PSMTXMultVec(camera->GetMtx(),&pos,&eye);
        float dist=eye.length();
        if(dist<1800)s.alpha[i]=u8(245*(1-dist/1800));
    }
}
void EffectScreenMgr::draw_demoScreen(u32 view){
    auto &s=state<Screen>(_00);
    if(s.kind==Demo)overlay(s,view,0,0,0,255*s.age/s.duration);
}
void EffectScreenMgr::draw_middle(u32 view){
    auto &s=state<Screen>(_00);
    if(s.kind==Thunder){
        if(s.age<3)overlay(s,view,255,255,255,255);
        else overlay(s,view,0,0,0,s.age<35?182:182*(s.duration-s.age)/15);
    }
}
void EffectScreenMgr::draw(u32 view){
    auto &s=state<Screen>(_00);
    if(s.kind==Bomb)overlay(s,view,255,192,96,255*(s.duration-s.age)/s.duration);
}

namespace {
// Short trails live entirely in stEffectMgr. One GX submission per view,
// with eye-space vertices and depth testing against the course.
struct Puff { TVec3f pos; unsigned age; };
struct Sprite {TVec3f eye;float radius;u8 alpha;};
struct Smoke {
    JUTTexture *texture;
    unsigned tick,views,view,count;
    bool stopped[8];
    bool scanned[8],present[8][2],boost[8];
    Mtx outlets[8][2];
    Puff trail[8][2][4];
    Sprite batch[64];
};
static_assert(sizeof(Smoke)<=sizeof(stEffectMgr::_00));
}
stEffectMgr *stEffectMgr::mMgr;
stEffectMgr::stEffectMgr():_00{}{new(_00) Smoke{};}
void stEffectMgr::init(){
    auto &s=state<Smoke>(_00);
    if(!s.texture){
        auto image=static_cast<ResTIMG*>(resource("/Effect/mk_smoke.bti"));
        if(image)s.texture=new JUTTexture(image);
    }
    reset();
}
void stEffectMgr::createModel(JKRSolidHeap *,u32 views){
    auto &s=state<Smoke>(_00);
    s.views=views?views:1;
    s.view=~0u;
    s.count=0;
}
void stEffectMgr::reset(){
    auto &s=state<Smoke>(_00);
    s.count=s.tick=0;s.view=~0u;
    for(auto &b:s.stopped)b=false;
    for(auto &t:s.trail)for(auto &side:t)for(auto &p:side)p.age=0;
    for(auto &x:s.scanned)x=false;
    for(auto &x:s.boost)x=false;
}
void stEffectMgr::setExhaustStopFlg(int kart,bool stop){
    if(unsigned(kart)<8)state<Smoke>(_00).stopped[kart]=stop;
}
void stEffectMgr::calc(){
    auto &s=state<Smoke>(_00);
    ++s.tick;
    // PAL 80204cd4..80204f90: a fresh L/R press, above 15 km/h.
    // The flash belongs at each grounded rear tire, not the kart origin.
    if(auto ctrl=GetKartCtrl()){
        for(int k=0;k<RCMGetManager()->getKartNumber();++k){
            auto body=ctrl->getKartBody(k);
            auto pad=ctrl->getKartPad(k);
            if(!pad||!body||!(body->mGameStatus&0x2000)||
               (body->mCarStatus&0x2000000000000ULL)||
               RCMGetManager()->getKartInfo(k)->isComKart()||
               __builtin_fabsf(ctrl->GetCarSpeed(k))<=15.f)continue;
            auto input=ctrl->GetDriveCont(k);
            if(!input||!input->testTrigger(pad->mTrigL|pad->mTrigR))continue;
            for(int side=0;side<2;side++){
                TVec3f pos;
                if(ctrl->GetTirePos(k,3-side,&pos))
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(16+side),k,pos,side);
            }
        }
    }
    if(!GetKartCtrl())return;
    // PAL 80203800 and 8020483c. Some karts have only one outlet.
    for(int k=0;k<8&&k<RCMGetManager()->getKartNumber();k++){
        auto body=GetKartCtrl()->getKartBody(k);
        if(!body||!body->mBodyModel)continue;
        if(!s.scanned[k]){
            auto model=body->mBodyModel->getModelData();
            if(!model||!model->getJointName())continue;
            for(int side=0;side<2;side++){
                int i=model->getJointName()->getIndex(side?"ef_exh_r":"ef_exh_l");
                s.present[k][side]=i>=0;
                if(i>=0)J3DGetTranslateRotateMtx(model->getJointNodePointer(i)->getTransformInfo(),s.outlets[k][side]);
            }
            s.scanned[k]=true;
        }
        bool boost=(body->mCarStatus&0x8000)&&!s.stopped[k];
        for(int side=0;side<2;side++){
            if(!s.present[k][side])continue;
            auto &trail=s.trail[k][side];
            for(auto &p:trail)if(p.age){
                if(++p.age>16)p.age=0;
                else p.pos.y+=1.8f;
            }
            if(s.stopped[k]||(!boost&&((s.tick+k)&3)))continue;
            Mtx outlet;
            PSMTXConcat(ObjUtility::getKartBodyMtx(k),s.outlets[k][side],outlet);
            TVec3f pos(outlet[0][3],outlet[1][3],outlet[2][3]);
            if(boost&&!s.boost[k]){
                for(int type=29;type<=30;type++)
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(type),k,pos,side);
            }
            if(!s.texture||boost||__builtin_fabsf(body->mSpeed)<1)continue;
            auto &p=trail[(s.tick>>2)&3];
            p.pos=pos;
            p.age=1;
        }
        s.boost[k]=boost;
    }
}
void stEffectMgr::update(){
    auto &s=state<Smoke>(_00);
    s.view=~0u;s.count=0;
}
void stEffectMgr::viewCalc(u32 view){
    auto &s=state<Smoke>(_00);
    s.count=0;s.view=view;
    if(!s.texture||view>=s.views)return;
    auto m=RCMGetCamera(view)->GetMtx();
    for(auto &t:s.trail)for(auto &side:t)for(auto &p:side)if(p.age){
        Sprite &b=s.batch[s.count];
        PSMTXMultVec(m,&p.pos,&b.eye);
        if(b.eye.z>=-40||b.eye.z<-4000||__builtin_fabsf(b.eye.x)>-b.eye.z||__builtin_fabsf(b.eye.y)>-b.eye.z)continue;
        b.radius=8+p.age;
        b.alpha=5*(17-p.age);
        ++s.count;
    }
}
void stEffectMgr::setCurrentViewNo(u32 view){
    if(state<Smoke>(_00).view!=view)viewCalc(view);
}
void stEffectMgr::draw(u32 view){
    setCurrentViewNo(view);
    auto &s=state<Smoke>(_00);
    if(!s.count)return;
    Mtx m;PSMTXIdentity(m);
    GXLoadPosMtxImm(m,0);GXSetCurrentMtx(0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE,GX_LEQUAL,GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_SET);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
    GXSetNumIndStages(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0,GX_MODULATE);
    s.texture->load(GX_TEXMAP0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS,GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_U8,0);
    GXBegin(GX_QUADS,GX_VTXFMT0,4*s.count);
    for(unsigned i=0;i<s.count;i++){
        auto &b=s.batch[i];
        for(unsigned j=0;j<4;j++){
            bool u=j==1||j==2,v=j>=2;
            GXPosition3f32(b.eye.x+(u?b.radius:-b.radius),b.eye.y+(v?-b.radius:b.radius),b.eye.z);
            GXColor4u8(255,255,255,b.alpha);
            GXTexCoord2u8(u,v);
        }
    }
    GXEnd();
}

bool ddExhaustMatrix(int k,int side,Mtx out){
    auto mgr=GetStEfctMgr();
    if(!mgr||unsigned(k)>=8||unsigned(side)>=2)return false;
    auto &s=state<Smoke>(mgr->_00);
    if(s.stopped[k]||!s.scanned[k]||!s.present[k][side])return false;
    PSMTXConcat(ObjUtility::getKartBodyMtx(k),s.outlets[k][side],out);
    return true;
}
