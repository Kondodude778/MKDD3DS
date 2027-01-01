// PAL GeographyObjManager 801f35d4, 801f5348. Keep the contact snapshot
// alive until ItemObjMgr and the vehicle response pass have both consumed it.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCtrl.h"
#include <math.h>

using JGeometry::TVec3f;
extern "C" float ddSceneActorOverlapMagnitude(const TVec3f*);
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

#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
extern "C" void ddSphereMethod125() asm("_ZN12ObjColSphere11IsHitSphereEN9JGeometry5TVec3IfEES2_f");
extern "C" void ddCylinderMethod125() asm("_ZN14ObjColCylinder11IsHitSphereEN9JGeometry5TVec3IfEES2_f");
extern "C" bool ddSceneActorHitSphere(unsigned,void*,const TVec3f*,const TVec3f*,float);
// J135. A negative test can bypass IsHitKart only on a single standard
// bound. Custom overrides must always receive the original callback.
// Keep ddBall129's miss write and the cylinder's exact XZ reduction.
static inline bool ddSceneSolo135(){
    auto r=RCMGetManager();
    return r&&r->mRaceInfo&&r->getConsoleNumber()==1&&(r->isRaceModeGp()||r->isRaceModeTA());
}
static inline __attribute__((always_inline)) int ddTest135(GeographyObj *o,const TVec3f *q,float radius,TVec3f *adjust){
    using Method=void(*)();
    auto b=o->mBounds[0];
    Method *vt;Method fn;
    __builtin_memcpy(&vt,b,sizeof vt);
    __builtin_memcpy(&fn,vt,sizeof fn);
    auto a=o->mBoundsGlPos;
    unsigned miss;
    if(fn==ddSphereMethod125){
    __asm__ volatile(
        "vcvt.f64.f32 d7,%[r]\n"
        "vldr s12,[%[b],#12]\n"
        "vldr s10,[%[b],#4]\n"
        "vcvt.f64.f32 d6,s12\n"
        "vcvt.f64.f32 d5,s10\n"
        "vmla.f64 d7,d5,d6\n"
        "vcvt.f32.f64 s14,d7\n"
        "vldmia %[a],{s2-s4}\n"
        "vldmia %[q],{s5-s7}\n"
        "vmul.f32 s14,s14,s14\n"
        "vsub.f32 s2,s5,s2\n"
        "vsub.f32 s4,s7,s4\n"
        "vsub.f32 s3,s6,s3\n"
        "vmul.f32 s8,s2,s2\n"
        "vcvt.f64.f32 d5,s4\n"
        "vcvt.f64.f32 d6,s8\n"
        "vmla.f64 d6,d5,d5\n"
        "vcvt.f32.f64 s8,d6\n"
        "vmla.f32 s8,s3,s3\n"
        "vsub.f32 s8,s14,s8\n"
        "vcmpe.f32 s8,#0.0\n"
        "vmrs APSR_nzcv,fpscr\n"
        "addle %[o],%[b],#20\n"
        "vstmiale %[o],{s2-s4}\n"
        "movle %[o],#1\n"
        "movgt %[o],#0\n"
        :[o]"=&r"(miss):[r]"t"(radius),[b]"r"(b),[a]"r"(a),[q]"r"(q)
        :"d1","d2","d3","d4","d5","d6","d7","memory","cc");

    }else if(fn==ddCylinderMethod125){
        __asm__ volatile(
            "vcvt.f64.f32 d7,%[r]\n"
            "vldr s12,[%[b],#12]\n"
            "vldr s10,[%[b],#36]\n"
            "vcvt.f64.f32 d6,s12\n"
            "vcvt.f64.f32 d5,s10\n"
            "vmla.f64 d7,d5,d6\n"
            "vcvt.f32.f64 s14,d7\n"
            "vldmia %[a],{s2-s4}\n"
            "vldmia %[q],{s5-s7}\n"
            "vmul.f32 s14,s14,s14\n"
            "vsub.f32 s2,s5,s2\n"
            "vsub.f32 s4,s7,s4\n"
            "vmul.f32 s8,s4,s4\n"
            "vcvt.f64.f32 d5,s2\n"
            "vcvt.f64.f32 d6,s8\n"
            "vmla.f64 d6,d5,d5\n"
            "vcvt.f32.f64 s8,d6\n"
            "vcmpe.f32 s8,s14\n"
            "vmrs APSR_nzcv,fpscr\n"
            "movpl %[o],#1\n"
            "movmi %[o],#0\n"
            :[o]"=&r"(miss):[r]"t"(radius),[b]"r"(b),[a]"r"(a),[q]"r"(q)
            :"d1","d2","d3","d4","d5","d6","d7","memory","cc");
    }else return -1;
    if(miss)return 0;
    // Only stock virtual slots reach this branch. Preserve the original
    // bound depth and position updates before publishing any hit.
    if(!ddSceneActorHitSphere(fn==ddCylinderMethod125,b,a,q,radius))return 0;
    if(o->_58!=2){
        TVec3f delta=b->getPos();
        delta*=b->getBoundDepth();
        *adjust+=delta;
    }
    return 1;
}
#endif
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
static __attribute__((noinline)) void ddOriginal135(GeographyObjManager &geo,JSUList<GeographyObj> &list,int k){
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
        auto race=RCMGetManager();
        geo.mKartHitDepth[k]=race&&race->mRaceInfo&&race->getConsoleNumber()==1&&(race->isRaceModeGp()||race->isRaceModeTA())?ddSceneActorOverlapMagnitude(&adjust):PSVECMag(&adjust);
    }
}
#endif
void collide(GeographyObjManager &geo,JSUList<GeographyObj> &list,int k){
    auto &adjust=geo.mKartHitRefVec[k];
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
    bool solo=ddSceneSolo135();
    if(!solo)return ddOriginal135(geo,list,k);
    const unsigned mask=1u<<k;
    static_assert(__builtin_offsetof(GeographyObj,mIsHitKartSoundPlayedFlg)==
                  __builtin_offsetof(GeographyObj,mIsHitKartSoundFlg)+2);
#endif
    Cursor it(&list);
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
        // B172 consecutive solo misses. Return the first possible hit or
        // unknown bound to the normal loop before calling any game code.
        static_assert(__builtin_offsetof(JSUPtrLink,mData)==0 && __builtin_offsetof(JSUPtrLink,mNext)==12);
        static_assert(__builtin_offsetof(GeographyObj,mCheckKartHitFlags)==240 &&
                      __builtin_offsetof(GeographyObj,mIsHitKartSoundFlg)==248 &&
                      __builtin_offsetof(GeographyObj,mObjFlag)==284 &&
                      __builtin_offsetof(GeographyObj,mBounds)==308 &&
                      __builtin_offsetof(GeographyObj,mBoundsGlPos)==316 &&
                      __builtin_offsetof(GeographyObj,mBoundsNum)==320);
        if(it.isAvailable()){
          unsigned obj172,b172,a172,t174;
          auto p174=&geo.kartContactPosition[k];
          __asm__ volatile(
            "vldmia %[pos],{s5-s7}\n"
            "1: ldr %[o],[%[node]]\n"
            "ldr %[a],[%[o],#240]\n"
            "tst %[a],%[sounds],lsr #16\n"
            "beq 3f\n"
            "ldrb %[a],[%[o],#284]\n"
            "tst %[a],#128\n"
            "bne 3f\n"
            "ldrb %[a],[%[o],#320]\n"
            "cmp %[a],#1\n"
            "bne 5f\n"
            "ldr %[b],[%[o],#308]\n"
            "ldr %[b],[%[b]]\n"
            "ldr %[a],[%[b]]\n"
            "ldr %[a],[%[a]]\n"
            "cmp %[a],%[method]\n"
            "bne 6f\n"
            "ldr %[a],[%[o],#316]\n"
        "vcvt.f64.f32 d7,%[r]\n"
        "vldr s12,[%[b],#12]\n"
        "vldr s10,[%[b],#4]\n"
        "vcvt.f64.f32 d6,s12\n"
        "vcvt.f64.f32 d5,s10\n"
        "vmla.f64 d7,d5,d6\n"
        "vcvt.f32.f64 s14,d7\n"
        "vldmia %[a],{s2-s4}\n"
        "vmul.f32 s14,s14,s14\n"
        "vsub.f32 s2,s5,s2\n"
        "vsub.f32 s4,s7,s4\n"
        "vsub.f32 s3,s6,s3\n"
        "vmul.f32 s8,s2,s2\n"
        "vcvt.f64.f32 d5,s4\n"
        "vcvt.f64.f32 d6,s8\n"
        "vmla.f64 d6,d5,d5\n"
        "vcvt.f32.f64 s8,d6\n"
        "vmla.f32 s8,s3,s3\n"
        "vsub.f32 s8,s14,s8\n"
        "vcmpe.f32 s8,#0.0\n"
        "vmrs APSR_nzcv,fpscr\n"
            "bgt 4f\n"
            "add %[a],%[b],#20\n"
            "vstmia %[a],{s2-s4}\n"
            "2: ldr %[a],[%[o],#248]\n"
            "bic %[a],%[a],%[sounds]\n"
            "str %[a],[%[o],#248]\n"
            "3: ldr %[node],[%[node],#12]\n"
            "cmp %[node],#0\n"
            "bne 1b\n"
            "b 4f\n"
            // B174 bound cursor. Only enter with an unmodified contact snapshot.
            // Repeat stock misses in bound order. Re-enter the original object
            // before the first possible hit or custom call. Prior misses only
            // store identical sphere deltas, so replay is idempotent.
            // B179 single cylinder. Reuse b and the validated method.
            "6: cmp %[a],%[cyl]\n"
            "bne 4f\n"
            "ldr %[a],[%[o],#316]\n"
            "vcvt.f64.f32 d7,%[r]\n"
            "vldr s12,[%[b],#12]\n"
            "vldr s10,[%[b],#36]\n"
            "vcvt.f64.f32 d6,s12\n"
            "vcvt.f64.f32 d5,s10\n"
            "vmla.f64 d7,d5,d6\n"
            "vcvt.f32.f64 s14,d7\n"
            "vldmia %[a],{s2-s4}\n"
            "vmul.f32 s14,s14,s14\n"
            "vsub.f32 s2,s5,s2\n"
            "vsub.f32 s4,s7,s4\n"
            "vmul.f32 s8,s4,s4\n"
            "vcvt.f64.f32 d5,s2\n"
            "vcvt.f64.f32 d6,s8\n"
            "vmla.f64 d6,d5,d5\n"
            "vcvt.f32.f64 s8,d6\n"
            "vcmpe.f32 s8,s14\n"
            "vmrs APSR_nzcv,fpscr\n"
            "bmi 4f\n"
            "b 2b\n"
            "5: blo 2b\n"
            "11: ldr %[pos],[%[o],#316]\n"
            "ldr %[ptr],[%[o],#308]\n"
            "add %[o],%[ptr],%[a],lsl #2\n"
            "7: ldr %[b],[%[ptr]],#4\n"
            "ldr %[a],[%[b]]\n"
            "ldr %[a],[%[a]]\n"
            "cmp %[a],%[method]\n"
            "beq 8f\n"
            "cmp %[a],%[cyl]\n"
            "bne 4f\n"
            "vcvt.f64.f32 d7,%[r]\n"
            "vldr s12,[%[b],#12]\n"
            "vldr s10,[%[b],#36]\n"
            "vcvt.f64.f32 d6,s12\n"
            "vcvt.f64.f32 d5,s10\n"
            "vmla.f64 d7,d5,d6\n"
            "vcvt.f32.f64 s14,d7\n"
            "vldmia %[pos]!,{s2-s4}\n"
            "vmul.f32 s14,s14,s14\n"
            "vsub.f32 s2,s5,s2\n"
            "vsub.f32 s4,s7,s4\n"
            "vmul.f32 s8,s4,s4\n"
            "vcvt.f64.f32 d5,s2\n"
            "vcvt.f64.f32 d6,s8\n"
            "vmla.f64 d6,d5,d5\n"
            "vcvt.f32.f64 s8,d6\n"
            "vcmpe.f32 s8,s14\n"
            "vmrs APSR_nzcv,fpscr\n"
            "bmi 4f\n"
            "b 9f\n"
            "8:\n"
        "vcvt.f64.f32 d7,%[r]\n"
        "vldr s12,[%[b],#12]\n"
        "vldr s10,[%[b],#4]\n"
        "vcvt.f64.f32 d6,s12\n"
        "vcvt.f64.f32 d5,s10\n"
        "vmla.f64 d7,d5,d6\n"
        "vcvt.f32.f64 s14,d7\n"
        "vldmia %[pos]!,{s2-s4}\n"
        "vmul.f32 s14,s14,s14\n"
        "vsub.f32 s2,s5,s2\n"
        "vsub.f32 s4,s7,s4\n"
        "vsub.f32 s3,s6,s3\n"
        "vmul.f32 s8,s2,s2\n"
        "vcvt.f64.f32 d5,s4\n"
        "vcvt.f64.f32 d6,s8\n"
        "vmla.f64 d6,d5,d5\n"
        "vcvt.f32.f64 s8,d6\n"
        "vmla.f32 s8,s3,s3\n"
        "vsub.f32 s8,s14,s8\n"
        "vcmpe.f32 s8,#0.0\n"
        "vmrs APSR_nzcv,fpscr\n"
            "bgt 4f\n"
            "add %[a],%[b],#20\n"
            "vstmia %[a],{s2-s4}\n"
            "9: cmp %[ptr],%[o]\n"
            "blo 7b\n"
            "ldr %[o],[%[node]]\n"
            "b 2b\n"
            "4:\n"
            :[node]"+&r"(it.mLink),[o]"=&r"(obj172),[a]"=&r"(a172),[b]"=&r"(b172),
             [pos]"+&r"(p174),[ptr]"=&r"(t174)
            :[r]"t"(geo.kartContactRadius[k]),
             [sounds]"r"(mask|(mask<<16)),[method]"r"(&ddSphereMethod125),[cyl]"r"(&ddCylinderMethod125)
            :"d1","d2","d3","d4","d5","d6","d7","memory","cc");
          if(!it.isAvailable())return;
        }
#endif
    for(;it.isAvailable();++it){
        if(!(it->mCheckKartHitFlags&(1u<<k))||(it->mObjFlag&0x80))continue;
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
        auto obj=it.getObject();
        int hit=!obj->mBoundsNum?0:obj->mBoundsNum==1&&solo?
            ddTest135(obj,&geo.kartContactPosition[k],geo.kartContactRadius[k],&adjust):-1;
        if(!hit){
            // clrIsHitKartSoundFlg clears precisely these two adjacent u16s.
            unsigned bits;
            auto p=reinterpret_cast<unsigned char*>(obj)+__builtin_offsetof(GeographyObj,mIsHitKartSoundFlg);
            __builtin_memcpy(&bits,p,4);
            bits&=~(mask|(mask<<16));
            __builtin_memcpy(p,&bits,4);
            continue;
        }
        if(hit<0)
#endif
        if(!it->IsHitKart(geo.kartContactPosition[k],geo.kartContactRadius[k],&adjust)){
            it->clrIsHitKartSoundFlg(k);
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
            solo=ddSceneSolo135();
#endif
            continue;
        }
        it->setIsHitKartFlg(k);
        it->doKartColCallBack(k);
        if((unsigned)it->_58<20)geo.mKartHittingList[k][it->_58]=it.getObject();
        auto race=RCMGetManager();
        geo.mKartHitDepth[k]=race&&race->mRaceInfo&&race->getConsoleNumber()==1&&(race->isRaceModeGp()||race->isRaceModeTA())?ddSceneActorOverlapMagnitude(&adjust):PSVECMag(&adjust);
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
        solo=ddSceneSolo135();
#endif
    }
}
}

extern "C" void ddRoadFleetFinish157();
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

    ddRoadFleetFinish157(); // same active owner; before kart contact publication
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
