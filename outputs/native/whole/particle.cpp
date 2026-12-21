// PAL JPA scene integration. Keep the original +0x18 manager independent:
// DemoTimeKeeper clears all HUD emitters without touching world emitters.
#include "Sato/JPEffectMgr.h"
#include "Sato/JPEffectPerformer.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartDamage.h"
#include "Osako/System.h"
#include "Osako/ResMgr.h"

extern "C" int ddParticleConvert(u8*, const u8*, unsigned);
JPEffectMgr *JPEffectMgr::mThis;
bool ddExhaustMatrix(int,int,Mtx);

namespace {
using Pos = JGeometry::TVec3f;
enum { World, Thunder, View, Before=View+4, BeforeView, Groups=BeforeView+4 };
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
    mThis=this;
    if (!heap) heap=JKRHeap::getCurrentHeap();
    auto *main=load(heap,ResMgr::mcArcMRAM,"/Effect/JPAEffect.jpc");
    auto *hud=main;
    if (!menu) {
        mScene=pool(heap,main,1536,256,Groups);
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
    reset_forMenu();
    auto *world=mScene;
    if (!world) return;
    world->forceDeleteAllEmitter();
    auto *course=RCMGetCourse();
    auto *crs=course->getCrsData();
    if (gRaceInfo.mConsoleNum==1 && crs && crs->isSnowEnabled()) createSnowEmt();
    if (course->getCourseID()==0x31) createRainbowEmt();
}
JPABaseEmitter *JPEffectMgr::createEmt(u16 id,const Pos &p) { return spawn(mScene,id,p,World); }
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
void JPEffectMgr::createEmtThunder(const char *name,const Pos &p) { spawn(mScene,getHashValue(name),p,Thunder); }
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
    if (auto *world=mScene) {
        for (auto *l=world->pEmtrUseList[World].getFirst(); l; l=l->getNext()) {
            auto *e=l->getObject();
            if (e->mpUserWork==-1) {
                if (auto *cam=RCMGetCamera(0)) e->setGlobalTranslation(*cam->GetCameraPos());
            } else if(e->mpUserWork>=0x300&&e->mpUserWork<0x310&&GetKartCtrl()){
                int n=e->mpUserWork-0x300;
                Mtx m;
                if(!(GetKartCtrl()->getKartBody(n/2)->mCarStatus&0x8000)||!ddExhaustMatrix(n/2,n&1,m)){
                    e->becomeInvalidEmitter();
                }else{
                    e->setGlobalTranslation(Pos(m[0][3],m[1][3],m[2][3]));
                    e->setGlobalRMatrix(m);
                }
            } else if(e->mpUserWork>=0x200&&e->mpUserWork<0x210&&GetKartCtrl()){
                int n=e->mpUserWork-0x200;
                Pos p;
                GetKartCtrl()->GetTirePos(n/2,3-(n&1),&p);
                e->setGlobalTranslation(p);
                if(!e->mMaxFrame&&!(GetKartCtrl()->getKartBody(n/2)->mCarStatus&0x8800))
                    e->becomeInvalidEmitter();
            } else if(e->mpUserWork>=0x100 && e->mpUserWork<0x100+gRaceInfo.mKartNum && GetKartCtrl()){
                auto body=GetKartCtrl()->getKartBody(e->mpUserWork-0x100);
                if(body)e->setGlobalTranslation(body->mPos);
                if(!body||!body->getDamage()||!(body->getDamage()->mFlags&0x100))e->becomeInvalidEmitter();
            } else if (e->mpUserWork>0 && e->mpUserWork<=gRaceInfo.mKartNum && GetKartCtrl()) {
                auto *body=GetKartCtrl()->getKartBody(e->mpUserWork-1);
                if (!body) continue;
                e->setGlobalTranslation(body->mPos);
                if (!e->mMaxFrame && !(body->mCarStatus & 0x40000)) e->becomeInvalidEmitter();
            }
        }
        world->calc();
    }
    calc_forMenu();
}
void JPEffectMgr::draw(int i) { render(mScene,i,false); }
void JPEffectMgr::draw_thunder(int i) { render(mScene,i,true); }
void JPEffectMgr::draw_for2D() { overlay(mEm2DMgr,0); }
void JPEffectMgr::draw_forBefore2D() { overlay(mScene,Before); }
void JPEffectMgr::draw_forBefore2D(u8 i) { if (i<4) overlay(mScene,BeforeView+i); }
void JPEffectMgr::createSnowEmt() {
    if (auto *e=createEmt("mk_fallSnow01",Pos(0,0,0))) e->mpUserWork=-1;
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
    // PAL 80360cb8 dispatch flags. Suppress player-only emitters for AI.
    if(!(type==16||type==17||type==24||type==25||type==26||type==37||type==38||type==29||type==30||type==31)
       &&RCMGetManager()->getKartInfo(kart)->isComKart())return;
    auto follow=[&](const char *name) {
        if (auto *e=mgr->createEmt(name,pos)) e->mpUserWork=kart+1;
    };
    switch (int(type)) {
        case 16:case 17:mgr->createEmt("mk_dftFirechip_a",pos);break;
        case Effect_Unknown12:
            mgr->createEmt("mk_starHit_a",pos);
            mgr->createEmt("mk_starHit_b",pos);
            mgr->createEmt("mk_starHit_c",pos);
            break;
        case Effect_Burn:
            // PAL 8022a8d0, forward-facing rear passenger.
            if(auto e=mgr->createEmt("mk_ketsumoe_a",pos))e->mpUserWork=0x100+kart;
            break;
        // 8022b238 returns immediately. Boost trails are owned by stEffectMgr.
        case 23:break;
        case 24:case 26:
            for(int side=0;side<2;side++){
                Pos wheel;
                if(GetKartCtrl()->GetTirePos(kart,3-side,&wheel)){
                    setEffect(EffectType(37),kart,wheel,side);
                    setEffect(EffectType(38),kart,wheel,side);
                }
            }
            break;
        case 37:case 38:case 32:{
            Pos wheel;
            GetKartCtrl()->GetTirePos(kart,3-(variant&1),&wheel);
            auto emit=[&](const char *name){
                auto e=mgr->createEmt(name,wheel);
                if(e)e->mpUserWork=0x200+kart*2+(variant&1);
            };
            if(type==32){emit("mk_wheelSpin_a");emit("mk_wheelSpin_b");}
            else emit(type==37?"mk_miniDash_a":"mk_miniDash_b");
            break;
        }
        case 25:mgr->createEmt("mk_2pDash_a",pos);break;
        case 29:case 30:
            if(auto e=mgr->createEmt(type==29?"mk_kinokoDash_a":"mk_kinokoDash_b",pos))
                e->mpUserWork=0x300+2*kart+(variant&1);
            break;
        case 31:mgr->createEmt("mk_kinokoDash_el",pos);break;
        case 33:mgr->createEmt("mk_inWater_nami",pos);break;
        case 34:mgr->createEmt("mk_hamon_a",pos);break;
        case Effect_Unknown1: follow(variant?"mk_kartSpinL":"mk_kartSpinR"); break;
        case Effect_Unknown2: follow(variant?"mk_kartSpinL_half":"mk_kartSpinR_half"); break;
        case Effect_UnknownD: follow("mk_muteki_a"); break;
        case Effect_UnknownF:
            follow("mk_pusupusu_a"); follow("mk_pusupusu_b"); break;
        case Effect_Star: follow("mk_star_a"); follow("mk_star_b"); break;
        case Effect_Fireball:
            mgr->createEmt(variant?"mk_fbgHit_a":"mk_fbrHit_a",pos);
            mgr->createEmt(variant?"mk_fbgHit_b":"mk_fbrHit_b",pos);
            break;
        case Effect_Unknown0: case Effect_Unknown4: case Effect_Unknown5:
        case Effect_Unknown6:
            mgr->createEmt("mk_collKart_a",pos);
            if(type==Effect_Unknown0)mgr->createEmt("mk_collKart_b",pos);
            mgr->createEmt("mk_collKart_c",pos);
            break;
    }
}
