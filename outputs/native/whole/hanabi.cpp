// PAL 8028b828..8028bc48. Fireworks are triggered by the demo timeline,
// not by a per-object countdown. Keep the order of the course entries.
#include "Shiraiwa/Objects/MapObjHioNode.h"
#include "Shiraiwa/Objects/MapObjHanabi.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/JPEffectMgr.h"

THanabiSupervisor *TMapObjHanabi::sSupervisor;

THanabiSupervisor::THanabiSupervisor() = default;
THanabiSupervisor::~THanabiSupervisor() = default;

void THanabiSupervisor::entry(TMapObjHanabi *obj) {
    mEntries.append(&obj->mEntryLink);
}

void THanabiSupervisor::fire(s16 id) {
    for (auto link = mEntries.getFirst(); link; link = link->getNext()) {
        auto obj = link->getObject();
        obj->mFire = obj->mObjData->mParam1 == id;
    }
}

s16 THanabiSupervisor::getFireFrame(s16 id) {
    for (auto link = mEntries.getFirst(); link; link = link->getNext()) {
        auto data = link->getObject()->mObjData;
        if (data->mParam1 == id) return data->mParam2;
    }
    return -1;
}

TMapObjHanabi::TMapObjHanabi(const CrsData::SObject &object)
    : TMapObjHioNode(object), mEntryLink(this), mFire(false) {
    if (!sSupervisor) sSupervisor = new THanabiSupervisor;
    if (sSupervisor) sSupervisor->entry(this);
    createSoundMgr();
}

TMapObjHanabi::~TMapObjHanabi() {
    sSupervisor = nullptr;
}

void TMapObjHanabi::reset() {
    resetObject();
    clrObjFlagCheckGeoHitting();
    clrObjFlagCheckItemHitting();
    clrAllCheckKartHitFlag();
    mFire = false;
}

void TMapObjHanabi::calc() {
    if (!mFire) return;
    if (auto effects = GetJPAMgr()) {
        effects->createEmt("mk_hanabi_a", mPos);
        effects->createEmt("mk_hanabi_b", mPos);
        effects->createEmt("mk_hanabi_c", mPos);
    }
    if (RaceMgr::getManager()->isAwardDemoMode()) {
        if (mSoundMgr) mSoundMgr->setSe(0x40077);
        if (MotorManager::getManager()) MotorManager::setAwardMotor(MotorManager::MotorType_24);
    }
    mFire = false;
}

GeographyObj *ddNewHanabi(const CrsData::SObject &object) {
    return new TMapObjHanabi(object);
}
