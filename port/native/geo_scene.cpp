// PAL scene construction. Retain the original slot order across all lists.
// The constructor must publish gMgr before scene objects consult their parent.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Sato/stMath.h"
#include "Kaneshige/RaceMgr.h"

void ddGeoPlaceBoxes(GeographyObjManager &,const CrsData &);
void ddGeoResetObjects(GeographyObjManager &);
void ddGeoLoadModels(GeographyObjManager &);
int ddGeoSlot(unsigned);
GeographyObj *ddGeoCreate(unsigned,const CrsData::SObject &);
GeographyObj *ddGeoCreateSub(unsigned);
void ddGeoCreateBattleObjects(GeographyObjManager &);

GeographyObjManager::GeographyObjManager(const CrsData &course){
    gMgr=this;
    checkMiniGameMode();
    stSetRndPermission(1,false);
    char hitTable[]="/Objects/GeoHitTable.dat";
    mGeoHitTable=ObjUtility::getPtrMainArc(hitTable);
    _490=0;
    mJugem=nullptr;
    animations=nullptr;
    normalCount=132;groundCount=2;generatedCount=24;blockCount=1;specialCount=1;
    modelCount=normalCount+groundCount+generatedCount+blockCount+specialCount;
    sceneModels=new J3DModelData*[modelCount]();
    shadowModels=new J3DModelData*[modelCount]();
    simpleEnabled=new u8[modelCount]();
    representatives=new GeographyObj*[modelCount]();
    clrKartHittingList();
    reset(course);
    ddGeoLoadModels(*this);
    _490=1;
}

namespace {
using Geo=GeographyObjManager;
void keep(Geo &g,GeographyObj *o){
    if(!g.representatives[o->_110])g.representatives[o->_110]=o;
}
void append(JSUList<GeographyObj> &list,GeographyObj *o){
    list.append(&o->mObjLink);
    o->mModel.show();
}
void startSignals(Geo &g){
    auto race=RCMGetManager();
    int views=race->getConsoleNumber();
    g.mJugem=new TJugem*[views]();
    for(int v=0;v<views;v++){
        GeographyObj *parts[11]={};
        for(int i=10;i>=0;i--)parts[i]=ddGeoCreateSub(0xff+i);
        auto signal=static_cast<TJugem*>(parts[0]);
        auto rod=static_cast<TJugemVoidRod*>(parts[2]);
        if(!signal||!rod){OSReport("missing start signal assembly\n");continue;}
        auto board=[&](unsigned i){return static_cast<TJugemRodItem*>(parts[i]);};
        rod->setJugemRodItem(board(7),4);
        rod->setJugemRodItem(board(6),3);
        rod->setJugemRodItem(board(5),1);
        rod->setJugemRodItem(board(8),2);
        signal->setVoidRodPtr(rod);
        signal->setJugemItem(static_cast<TJugemItem*>(parts[3]),2);
        signal->setJugemHeadItem(static_cast<TJugemHeadItem*>(parts[1]),0);
        signal->setCameraNum(v);
        signal->setKartNum(race->getTargetKartNo(v));
        signal->setJugemHeadItem(static_cast<TJugemHeadItem*>(parts[10]),1);
        g.mJugem[v]=signal;
        const int order[]={0,1,10,2,3,8,5,6,7};
        for(int i:order)if(parts[i])append(g.viewLists[0],parts[i]);
    }
}
}

GeographyObj *GeographyObjManager::createSubObj(u32 id){
    auto o=ddGeoCreateSub(id);
    if(o)append(contactLists[0],o);
    return o;
}
GeographyObj *GeographyObjManager::createPrevDrawSubObj(u32 id){
    auto o=ddGeoCreateSub(id);
    if(o)contactLists[1].append(&o->mObjLink);
    return o;
}

void ddGeoPopulate(Geo &g,const CrsData &course){
    auto objects=course.ddObjects();
    if(!objects)return;
    if(g._490){
        ddGeoPlaceBoxes(g,course);
        ddGeoResetObjects(g);
        return;
    }
    auto n=course.ddObjectCount();
    u16 *counts[]={&g.boxCount,&g.groundEntries,&g.generatedEntries,&g.blockEntries,&g.specialEntries};
    for(auto c:counts)*c=0;
    g.randomBoxCount=0;
    auto group=[&](int slot){
        if(slot<0)return -1;
        if(slot<g.normalCount)return 0;
        slot-=g.normalCount;
        if(slot<g.groundCount)return 1;
        slot-=g.groundCount;
        if(slot<g.generatedCount)return 2;
        return slot<g.generatedCount+g.blockCount?3:4;
    };
    for(int i=0;i<n;i++){
        int category=group(ddGeoSlot(objects[i].objID));
        if(category>=0)++*counts[category];
        if(objects[i].objID==1)++g.randomBoxCount;
    }
    auto populate=[&](int category){
        if(!*counts[category])return;
        for(int i=0;i<n;i++){
            auto &entry=objects[i];
            unsigned id=entry.objID;
            if(group(ddGeoSlot(id))!=category)continue;
            if(category<3&&!entry.isAvailableObject())continue;
            bool box=id==0x26b2||id==10||id==0xdae||id==0xfa8;
            if(id==1||(box&&!RCMGetManager()->isItemBoxValid()))continue;
            auto o=ddGeoCreate(id,entry);
            if(!o){OSReport("missing PAL scene constructor %04x\n",id);continue;}
            if(category<3)keep(g,o);
            switch(category){
            case 0:append(box?g.viewLists[1]:g.contactLists[0],o);break;
            case 1:g.contactLists[1].append(&o->mObjLink);break;
            case 2:g.contactLists[2].append(&o->mObjLink);o->createColModel(nullptr);break;
            default:g.viewLists[category-1].append(&static_cast<ExGeographyObj*>(o)->mExLinks);break;
            }
        }
    };
    populate(0);
    populate(1);
    ddGeoPlaceBoxes(g,course);
    populate(2);
    if(g.isMiniGame()&&!g.isBombBattle()&&!g.isEscapeBattle())ddGeoCreateBattleObjects(g);
    unsigned total=g.normalCount+g.groundCount+g.generatedCount;
    for(unsigned i=0;i<total;i++)if(auto o=g.representatives[i])o->initClassCreateNum();
    startSignals(g);
    for(unsigned i=0;i<total;i++)if(auto o=g.representatives[i])
        if(auto s=o->getSupervisor())g.supervisors.append(&s->mLink);
    populate(3);
    populate(4);
}
