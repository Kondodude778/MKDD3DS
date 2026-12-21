// PAL GeographyObjManager 801f35d4, 801f5348. Keep the contact snapshot
// alive until ItemObjMgr and the vehicle response pass have both consumed it.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCtrl.h"
#include <math.h>

using JGeometry::TVec3f;
using Cursor=JSUListIterator<GeographyObj>;
GeographyObjManager *GeographyObjManager::gMgr=nullptr;

namespace {
// PAL 8035d8b4, 8035d908, 8035d95c, indexed by KartInfo::SKartDB::id.
constexpr float radius[]={75,90,75,65,75,65,90,90,75,65,75,65,75,65,75,65,65,65,90,90,100};
constexpr float height[]={75,75,75,85,110,85,110,95,75,80,75,85,110,85,85,85,100,100,95,95,80};
constexpr float forward[]={0,25,20,10,15,0,30,20,0,30,25,10,15,0,20,10,0,0,5,5,0};

void updateMask(GeographyObjManager &geo,int count){
    auto ctrl=GetKartCtrl();
    if(geo.limitContacts){
        TVec3f cameras[8];
        int n=0;
        for(int k=0;k<count;++k)
            if(ctrl->CheckCamera(k))ObjUtility::getKartPos(k,&cameras[n++]);
        for(int k=0;k<count;++k){
            bool active=RCMGetManager()->getKartInfo(k)->isPlayerKart()||ctrl->CheckCamera(k);
            if(!active){
                TVec3f pos;
                ObjUtility::getKartPos(k,&pos);
                for(int j=0;j<n;++j)
                    if(PSVECDistance(&pos,&cameras[j])<=7000.f){active=true;break;}
            }
            geo.kartContactEnabled[k]=active;
        }
    }
    for(int k=0;k<count;++k)
        if(!(ctrl->GetGameStatus(k)&0x2000))geo.kartContactEnabled[k]=0;
}

void tickNormal(JSUList<GeographyObj> &list,bool mayUnlink=false){
    for(Cursor it(&list);it.isAvailable();){
        // The PAL 0x380 pass saves next before callbacks can detach this object.
        auto next=mayUnlink?it.mLink->getNext():nullptr;
        it->calc_norm();
        if(it->mGeoObjFlag&16){
            it->mModel.hide();
            it->mGeoObjFlag&=~3;
            it->mCheckKartHitFlags=0;
        }
        if(mayUnlink)it.mLink=next;else ++it;
    }
}

void collide(GeographyObjManager &geo,JSUList<GeographyObj> &list,int k){
    auto &adjust=geo.mKartHitRefVec[k];
    for(Cursor it(&list);it.isAvailable();++it){
        if(!(it->mCheckKartHitFlags&(1u<<k))||(it->mObjFlag&0x80))continue;
        if(!it->IsHitKart(geo.kartContactPosition[k],geo.kartContactRadius[k],&adjust)){
            it->clrIsHitKartSoundFlg(k);
            continue;
        }
        it->setIsHitKartFlg(k);
        it->doKartColCallBack(k);
        if((unsigned)it->_58<20)geo.mKartHittingList[k][it->_58]=it.getObject();
        geo.mKartHitDepth[k]=PSVECMag(&adjust);
    }
}
}

void GeographyObjManager::calc(){
    auto race=RCMGetManager();
    const int count=race->getKartNumber();
    updateMask(*this,count);
    __builtin_memset(mKartHittingList,0,sizeof mKartHittingList);
    for(int k=0;k<8;++k){
        mKartHitDepth[k]=0;
        mKartHitRefVec[k].zero();
        mKartHitItemBox[k]=false;
    }
    for(auto link=supervisors.getFirst();link;link=link->getNext())link->getObject()->calc();
    for(Cursor it(&contactLists[2]);it.isAvailable();++it){
        it->calc();
        it->calcBoundsGlPos();
    }
    tickNormal(contactLists[0]);
    tickNormal(viewLists[1],true);
    tickNormal(contactLists[1]);
    tickNormal(viewLists[0]);
    for(int j=2;j<4;++j)
        for(Cursor it(&viewLists[j]);it.isAvailable();++it)it->calc();

    for(int k=0;k<count;++k){
        auto &p=kartContactPosition[k];
        GetKartCtrl()->GetBodyPos(k,&p);
        const auto &m=ObjUtility::getKartBodyMtx(k);
        unsigned id=race->getKartInfo(k)->getKartID();
        if(id>=21){kartContactRadius[k]=0;kartContactEnabled[k]=0;continue;}
        p.x+=m[0][1]*height[id];p.y+=m[1][1]*height[id];p.z+=m[2][1]*height[id];
        p.x+=m[0][2]*forward[id];p.y+=m[1][2]*forward[id];p.z+=m[2][2]*forward[id];
        kartContactRadius[k]=radius[id];
    }
    for(int j=0;j<=2;j+=2)
        for(Cursor it(&contactLists[j]);it.isAvailable();++it){
            it->mIsHitKartFlags=0;
            it->mGeoObjFlag&=~4;
            it->mColItemObj=nullptr;
        }
    for(Cursor it(&viewLists[0]);it.isAvailable();++it)it->mIsHitKartFlags=0;
    for(int k=0;k<count;++k){
        collide(*this,viewLists[1],k);
        if(kartContactEnabled[k]){
            collide(*this,contactLists[0],k);
            collide(*this,contactLists[2],k);
        }
    }
}

ExGeographyObj *GeographyObjManager::search_boundEx(const TVec3f &pos,GeographyObj *skip){
    for(Cursor it(&viewLists[2]);it.isAvailable();++it){
        auto obj=static_cast<ExGeographyObj*>(it.getObject());
        if(obj!=skip && obj->getExBounds()->IsHitBound(obj->mPos,pos))return obj;
    }
    return nullptr;
}
ExGeographyObj *GeographyObjManager::search_boundSp(const TVec3f &pos,GeographyObj *skip){
    for(Cursor it(&viewLists[3]);it.isAvailable();++it){
        auto obj=static_cast<ExGeographyObj*>(it.getObject());
        if(obj!=skip && obj->Search_Bound(pos))return obj;
    }
    return nullptr;
}
ExGeographyObj *GeographyObjManager::search_boundSp(const TVec3f &pos,float r){
    for(Cursor it(&viewLists[3]);it.isAvailable();++it){
        auto obj=static_cast<ExGeographyObj*>(it.getObject());
        if(obj->Search_BoundRadius(pos,r))return obj;
    }
    return nullptr;
}
