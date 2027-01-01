// PAL multi-item lifecycle, 8022d4f4..8022fea0. The recovered header
// names the layout blocks but leaves the animation fields opaque.
#include "Sato/ItemSuccession.h"
#include "Sato/stMath.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartCtrl.h"
#include "JSystem/JMath/JMath.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/J3D/J3DTransform.h"
using JGeometry::TVec3f;
void ddStartTransfer(ItemObj &);
extern "C" int ddJugglePhase254(DriverModel*);
namespace {
template<typename T> T load(const u8 *p){T v;__builtin_memcpy(&v,p,sizeof v);return v;}
template<typename T> void store(u8 *p,T v){__builtin_memcpy(p,&v,sizeof v);}
template<class Fn> void each(ItemObjSuc &s,Fn f){
    for(auto link=s._1a4.getFirst();link;){
        auto next=link->getNext();
        f(*link->getObject());
        link=next;
    }
}
void transfer(ItemObj &item){
    unsigned duration=item._260[24];
    item.doHandOneEquip(true,duration?float(item.mWaitFrame)/duration:1.f);
    if(item.mWaitFrame>=duration){
        // PAL 8022d990 / 8022f3ec: both arguments are zero. The new
        // hand has already been bound by ddStartTransfer. Reinitialising
        // a child here would clear its toss duration or stack predecessor.
        item.setStateEquip(false,false);
    }
}
void multiPose(ItemObj &item,const TVec3f &offset){
    if(!item.mpHandAnmMtx)return;
    item.mPos.add(offset);
    Mtx m;
    PSMTXCopy(item.mModel.getBaseTRMtx(),m);
    m[0][3]=item.mPos.x;m[1][3]=item.mPos.y;m[2][3]=item.mPos.z;
    item.mModel.setBaseTRMtx(m);
}
}
float ItemObjSuc::sJuggleXLength=35.f;
float ItemObjSuc::sJuggleGravity=-.45f;
float ItemObjSuc::sJuggleGravityUpRatio=2.1f;
float ItemObjSuc::sJuggleAnmOverFrame=16.5f;

void ItemObjSuc::reset(){
    ItemObj::reset();
    _2dc=_2e0=_2f0=0;
    _2e4=_2e8=_2ec=_2fc=0;
    _2f4=1;_2f8=1;
}
void ItemObjSuc::setSucMultiType(cMultiType type){
    store(_2c8+12,u32(type));
    mEquipInitFunc=type==cMultiType_1?&ItemObjSuc::initBuildEquip:&ItemObjSuc::initJuggleEquip;
    mEquipDoFunc=type==cMultiType_1?&ItemObjSuc::doBuildEquip:&ItemObjSuc::doJuggleEquip;
}
void ItemObjSuc::initEquip(){(this->*mEquipInitFunc)();}
void ItemObjSuc::doEquip(){(this->*mEquipDoFunc)();}
void ItemObjSuc::initJuggleEquip(){
    unsigned count=_1fc?_1fc:1;
    _2e8=58/count-8;
    _2dc=sJuggleXLength;_2e0=sJuggleGravity;_2e4=count-1;
    unsigned delay=8;
    each(*this,[&](ItemObj &child){
        auto j=child.mJuggle->_8;
        store(j+20,delay);delay+=58/count;
        j[5]=50;j[12]=8;store(j+8,0u);
        store(j+36,_2dc);store(j+40,float(_2e4));store(j+44,_2e0);
        store(j+16,sJuggleAnmOverFrame);
    });
    _2ec=0;store(_2c8+16,count);
}
void ItemObjSuc::doJuggleEquip(){
    unsigned n=getSuccessionItemNum();
    if(n==load<u32>(_2c8+16))return;
    _2dc=sJuggleXLength*float(n)/(_1fc?_1fc:1);
    _2e0*=sJuggleGravityUpRatio;
    _2e4=n?n-1:0;
    _2ec=n==1;
    each(*this,[&](ItemObj &child){
        auto j=child.mJuggle->_8;
        store(j+8,n*_2e8+_2e4*j[12]);
    });
    store(_2c8+16,n);
}
void ItemObjSuc::initBuildEquip(){
    _2ec=getSuccessionItemNum()==1;
    ItemBuild *prev=nullptr;
    u8 i=0;
    each(*this,[&](ItemObj &child){
        auto b=child.mBuild->_8;
        b[36]=i;b[37]=_2fc?10:10*i;b[38]=_2ec;
        store(b+40,prev);prev=child.mBuild;++i;
    });
    store(_2c8+16,u32(i));
}
void ItemObjSuc::setInitBuildAppend(){
    auto last=load<u32>(_2c8+16);
    initBuildEquip();
    store(_2c8+16,last);
}
void ItemObjSuc::doBuildEquip(){
    unsigned n=getSuccessionItemNum(),old=load<u32>(_2c8+16);
    if(n==old)return;
    u8 index=0;
    ItemBuild *prev=nullptr;
    each(*this,[&](ItemObj &child){
        auto b=child.mBuild->_8;
        b[36]=index++;
        store(b+40,prev);prev=child.mBuild;
        b[38]=n==1;
        if(n==1&&old>1&&RCMGetManager()->getRaceMode()!=6)child.setHandOffsetData();
    });
    store(_2c8+16,n);
}
JSUListIterator<ItemObj> ItemObjSuc::selectSucChild(){
    auto best=_1a4.getFirst();
    if(load<u32>(_2c8+12)==1||!best)return best;
    for(auto l=best;l;l=l->getNext()){
        auto j=l->getObject()->mJuggle->_8;
        if(load<u32>(j+48)==1)return l;
        if(load<float>(j+56)<load<float>(best->getObject()->mJuggle->_8+56))best=l;
    }
    return best;
}
void ItemObjSuc::initDivested(){
    ddStartTransfer(*this);
    _2f4=0;
}
void ItemObjSuc::doDivested(){
    doEquip();
    bool equipped=false;
    each(*this,[&](ItemObj &child){if(child.mState==StateEquip)equipped=true;});
    if(equipped){_2f4=1;mTransferFlags&=~0x40;setStateEquip(false,false);}
}
// PAL 8022fe28 returns immediately. The children own the disappearance.
void ItemObjSuc::initForceDisappear(){}
void ItemObjSuc::doForceDisappear(){
    doEquip();
    if(mWaitFrame>80&&disappearAllChild(false)){mState=10;initEnd();}
}

void ItemJuggle::ParamInit(const JGeometry::TVec3<s16> &){
    __builtin_memset(_8,0,sizeof _8);
    store(_8+48,1u);
    mObj->mpHandAnmMtx=mObj->getHandAnmMtx();
}
void ItemJuggle::DoEquipScaleUp(float size){
    unsigned tick=load<u32>(_8);
    if(tick<load<u32>(_8+20))mObj->mEquipScale=.2f;
    else if(mObj->mEquipScale<size)mObj->mEquipScale=size*float(mObj->_2a8-tick)/20.f;
    else mObj->mEquipScale=size;
}
void ItemJuggle::InitMoveDivested(){store(_8+72,0u);ddStartTransfer(*mObj);}
void ItemJuggle::MoveDivested(){transfer(*mObj);}

namespace {
// PAL 8022dd2c and 8022de80. A duration in +10 is pending, not the
// current period. Commit the new arc only on the next release from hand.
// All offsets below are relative to ItemJuggle::_8.
// PAL 8022dd80 -> 80218400 -> 801bd170 uses slot 17 in flight.
// Held items and the first tick after a catch use slot 16 (wrist_r1).
// Read the owning rig at handoff, never keep a joint across an owner change.
static MtxPtr ddFlight254(ItemObj& obj){
    auto loader=RCMGetKartLoader(obj.mOwnerNum);
    auto driver=loader?loader->getExModelDriver(obj.mDriverNum):nullptr;
    if(!driver||!driver->getModel())return nullptr;
    auto data=driver->getModelData();
    if(!data||!data->getJointName())return nullptr;
    const int i=data->getJointName()->getIndex("hand_r_pos");
    return i>=0 && i<data->getJointNum()?driver->getModel()->getAnmMtx(i):nullptr;
}
// ItemJuggle::_8[60..75] is free in the native analytic arc path.
// During an abrupt upper-body transition all airborne siblings inherited
// a one-tick jump. Carry the *pivot* in kart-relative coordinates so
// normal kart travel and every sample of the ballistic arc stay intact.
static TVec3f ddPivot254(u8* j,ItemObj& obj,unsigned t,unsigned flight){
    static_assert(sizeof(obj.mJuggle->_8)>=76,"juggle pivot");
    TVec3f kart;ObjUtility::getKartPos(obj.mOwnerNum,&kart);
    TVec3f v;v.sub(obj.mPos,kart);
    TVec3f drawn=obj.mPos;
    if(t && t<flight && load<u32>(j+72)){
        TVec3f prior(load<float>(j+60),load<float>(j+64),load<float>(j+68));
        TVec3f delta;delta.sub(v,prior);
        float d2=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
        // Finish any residual correction by the catch. Large changes
        // (respawn etc.) must not trail from a different coordinate frame.
        if(d2>14.f*14.f && d2<180.f*180.f){
            float ratio=14.f/__builtin_sqrtf(d2);
            float settle=1.f/float(flight-t+1);
            delta.scale(ratio>settle?ratio:settle);
            v.add(prior,delta);drawn.add(kart,v);
        }
    }
    store(j+60,v.x);store(j+64,v.y);store(j+68,v.z);store(j+72,1u);
    return drawn;
}
void launch178(u8 *j,ItemObjSuc &p,ItemObj &obj){
    unsigned queued=load<u32>(j+8);
    if(queued){
        j[5]=u8(queued);
        store(j+8,0u);
        store(j+36,p._2dc);
        store(j+40,float(p._2e4));
        store(j+44,p._2e0);
    }
    // PAL 801ed180 / 8022dda4: one axis per toss. Transform the
    // random world axis into hand space only once, at take-off.
    auto rng=obj.getItemRnd();
    s16 a=s16(32767.f*(2.f*rng->get_ufloat_1()-1.f));
    s16 b=s16(.1f*(32767.f*(2.f*rng->get_ufloat_1()-1.f)));
    TVec3f axis(JMASinShort(a)*JMACosShort(b),JMASinShort(a)*JMASinShort(b),JMACosShort(a));
    if(obj.mpHandAnmMtx)PSMTXMultVecSR(obj.mpHandAnmMtx,&axis,&axis);
    if(!(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z>1.e-8f))axis.set(0.f,0.f,1.f);
    store(j+24,axis.x);store(j+28,axis.y);store(j+32,axis.z);
    ddPivot254(j,obj,0,0);
    if(auto anchor=ddFlight254(obj))obj.mpHandAnmMtx=anchor;
    store(j+48,0u);
    j[4]=0;
}
void toss178(u8 *j,ItemObj &obj,ItemObjSuc &p){
    unsigned tick=load<u32>(j),delay=load<u32>(j+20);
    bool inHand=load<u32>(j+48)!=0;
    obj.doHandOneEquip(false,0);
    if(!obj.mpHandAnmMtx||!p._2f4)return;
    if(tick<delay){store(j,tick+1);return;}
    if(inHand){
        if(p._2ec||p.getSuccessionItemNum()<2)return;
        // PAL 8022dbc4..dd28. The authored toss window is in clip
        // frames. A fixed eight-tick wait drifts by two every cycle.
        unsigned held=++j[4];
        if(held+2<j[12])return;
        auto loader=RCMGetKartLoader(obj.mOwnerNum);
        int phase=loader?ddJugglePhase254(loader->getExModelDriver(obj.mDriverNum)):-1;
        // Legacy timing for unavailable clips. Bound a stalled clock
        // without inventing extra releases during a normal loop.
        if((phase<0 ? held>=j[12] : phase>load<float>(j+16)) || held>=j[12]+20u)
            launch178(j,p,obj);
        return;
    }
    const unsigned t=++j[4],flight=j[5];
    const float span=p.getSuccessionItemNum()==2 ? .88f-.05f : .88f;
    const float lap=float(double(span)*double(float(t)/flight)+double(.02f));
    TVec3f axis(load<float>(j+24),load<float>(j+28),load<float>(j+32));
    Mtx spin,local,pose;
    const float angle=6.28318530718f*load<float>(j+40)*lap*.8f;
    PSMTXRotAxisRad(spin,&axis,angle);
    stQt2Mtx(local,&obj._34);
    PSMTXConcat(spin,local,local);
    PSMTXConcat(obj.mpHandAnmMtx,local,pose);
    TVec3f dx;
    ObjUtility::getKartXdir(obj.mOwnerNum,&dx);
    dx.y=0.f;
    if(dx.x*dx.x+dx.z*dx.z>1.e-8f)stVecNormalize(dx);
    else dx.set(1.f,0.f,0.f);
    float side=load<float>(j+36)*JMASinShort(s16(u16(65535.f*lap)));
    const bool rear=obj.mDriverNum==ItemObjMgr::getNowTandemDriverNum(obj.mOwnerNum);
    if(!rear||!GetKartCtrl()->GetTandemDir(obj.mOwnerNum))side=-side;
    float height=-.5f*load<float>(j+44)*t*(flight-t);
    store(j+56,height);
    dx.scale(side);
    dx.y=height;
    dx.scale(obj.getThunderScale());
    TVec3f draw=ddPivot254(j,obj,t,flight);
    draw.add(dx);obj.mPos.add(dx);
    pose[0][3]=draw.x;pose[1][3]=draw.y;pose[2][3]=draw.z;
    obj.mModel.setBaseTRMtx(pose);
    if(t==flight){
        // Keep the orientation at the catch, not a fresh identity.
        stMtx2Qt(&obj._34,local);
        // PAL 8022e12c. Keep this last airborne sample, restore the wrist
        // for the following tick and clear residual selection height.
        obj.mpHandAnmMtx=obj.getHandAnmMtx();
        store(j+56,0.f);
        store(j+48,1u);j[4]=0;
    }
}
}
void ItemJuggle::MoveEquip(){
    if(!mObj->IsSuccessionChildItem()){mObj->doHandOneEquip(false,0);return;}
    if(mObj->mState==1 && mObj->mDriverNum<2 && unsigned(mObj->mOwnerNum)<8 &&
       _8[5] && _8[12] && mObj->mSuccessionParent){
        auto &p=*mObj->mSuccessionParent;
        if((p.mItemKind==18 && mObj->mItemKind==5) ||
           (p.mItemKind==17 && mObj->mItemKind==0) ||
           (p.mItemKind==19 && mObj->mItemKind==2)){
            toss178(_8,*mObj,p);
            return;
        }
    }
    unsigned tick=load<u32>(_8),delay=load<u32>(_8+20);
    store(_8,tick+1);
    auto parent=mObj->mSuccessionParent;
    if(tick<delay||parent->_2ec){mObj->doHandOneEquip(false,0);return;}
    // Approximate the moving hand and airborne portions with one ballistic
    // arc per cycle. Keep the launch offsets and count-dependent PAL timing.
    unsigned rest=_8[12],flight=load<u32>(_8+8);
    if(!flight)flight=_8[5];
    unsigned phase=(tick-delay)%(flight+rest);
    _8[4]=phase;
    store(_8+48,u32(phase<rest));
    float y=0;
    if(phase>=rest)y=-.5f*parent->_2e0*(phase-rest)*(flight+rest-phase);
    store(_8+56,y);
    TVec3f sideways;
    ObjUtility::getKartXdir(mObj->mOwnerNum,&sideways);
    sideways.y=0;stVecNormalize(sideways);
    const TVec3f axis49=sideways;
    float a=6.28318531f*phase/(flight+rest);
    sideways.scale(-parent->_2dc*__builtin_sinf(a));
    sideways.y=y;
    // Only mushrooms disappear without a projectile. Shells must retain
    // their unmodified model translation at the launch boundary.
    // PAL 8022DB5C keeps the held model on the wrist. 8022DE80 uses
    // a flight-only sine phase, with the first sample after launch at 1.
    const bool triple49=parent->mItemKind==18 && mObj->mItemKind==5 &&
        mObj->mState==1 && parent->_2f4 && mObj->mpHandAnmMtx &&
        unsigned(mObj->mOwnerNum)<8 && mObj->mDriverNum<2 &&
        rest==8 && (flight==50 || flight==30);
    float scale49=mObj->getThunderScale();
    sideways.scale(scale49);
    mObj->doHandOneEquip(false,0);
    if(triple49 && scale49==1.f &&
       mObj->mDriverNum==ItemObjMgr::getNowTandemDriverNum(mObj->mOwnerNum)){
        int count49=parent->getSuccessionItemNum();
        if((count49==3 && flight==50)||(count49==2 && flight==30)){
            // Preserve J47's logical coordinates, child selection and timing.
            // The only different output is the translation used by ExModel.
            TVec3f draw49=mObj->mPos;
            mObj->mPos.add(sideways);
            if(phase>=rest){
                unsigned t=phase-rest+1;
                const float span=count49==2 ? .88f-.05f : .88f;
                float lap=float(double(span)*double(float(t)/flight)+double(.02f));
                float side=parent->_2dc*JMASinShort(s16(u16(65535.f*lap)));
                if(!GetKartCtrl()->GetTandemDir(mObj->mOwnerNum))side=-side;
                draw49.x+=axis49.x*side;
                draw49.z+=axis49.z*side;
                draw49.y+=-.5f*parent->_2e0*t*(flight-t);
            }
            Mtx shown;
            PSMTXCopy(mObj->mModel.getBaseTRMtx(),shown);
            shown[0][3]=draw49.x;shown[1][3]=draw49.y;shown[2][3]=draw49.z;
            mObj->mModel.setBaseTRMtx(shown);
            return;
        }
    }
    multiPose(*mObj,sideways);
}
void ItemBuild::ParamInit(const JGeometry::TVec3<s16> &rot){
    __builtin_memset(_8,0,sizeof _8);
    _35=0;
    __builtin_memset(_36,0,sizeof _36);
    mObj->mpHandAnmMtx=mObj->getHandAnmMtx();
    if(mObj->IsSuccessionChildItem()&&mObj->mSuccessionParent->getSuccessionItemNum()>1)
        J3DGetTranslateRotateMtx(rot.x,rot.y,rot.z,0,0,0,mObj->_210);
}
void ItemBuild::DoEquipScaleUp(float size){mObj->executeEquipScaleUp(_8[37],size);}
void ItemBuild::InitMoveDivested(){ddStartTransfer(*mObj);}
void ItemBuild::MoveDivested(){transfer(*mObj);}
void ItemBuild::MoveEquip(){
    // Bob-omb Blast, 8022e418 / 8022e8e8 / 8022eb20. Stack height is
    // independent of the ordinary collision radius. Keep hand translation
    // and equip scale, but never rotate a held bomb by the driver's wrist.
    if(mObj->mItemKind==8&&!_35&&mObj->IsSuccessionChildItem()&&RCMGetManager()->getRaceMode()==6){
        const unsigned level=_8[36];
        auto anchor=(!level&&_36[0])?mObj->getHandAnmMtx():ddFlight254(*mObj);
        mObj->mpHandAnmMtx=anchor?anchor:mObj->getHandAnmMtx();
        if(!mObj->mpHandAnmMtx)return;
        const bool rear=mObj->mDriverNum==ItemObjMgr::getNowTandemDriverNum(mObj->mOwnerNum);
        const float spacing=level*mObj->getThunderScale()*(rear?1.f:.8f);
        float h=_8[44]?load<float>(_8+12):60.f*spacing;
        _8[44]=1;
        if(mObj->mTransferFlags&0x20)h-=5.f;
        _36[0]=h<=46.f*spacing;
        if(_36[0])h=46.f*spacing;
        store(_8+12,h);
        // 8022e424 uses the original +26c rather than getHandOffsetPos().
        // Only the visual scale (+2a4), not the grip, shrinks in front.
        TVec3f offset;
        __builtin_memcpy(&offset,mObj->_260+12,sizeof offset);
        PSMTXMultVec(mObj->mpHandAnmMtx,&offset,&mObj->mPos);
        TVec3f modelScale=mObj->mDisScaleAnm;
        modelScale.scale(load<float>(mObj->_299+11));
        mObj->mModel.setBaseScale(modelScale);
        mObj->mPos.y+=h;
        TVec3f front,up(0,1,0),right;
        ObjUtility::getKartZdir(mObj->mOwnerNum,&front);
        front.y=0;
        if(front.x*front.x+front.z*front.z<1.e-6f)front.set(0,0,1);
        front.normalize();right.cross(up,front);
        Mtx pose;stMakeRMtx(pose,right,up,front);
        pose[0][3]=mObj->mPos.x;pose[1][3]=mObj->mPos.y;pose[2][3]=mObj->mPos.z;
        mObj->mModel.setBaseTRMtx(pose);
        return;
    }
    if(!mObj->IsSuccessionChildItem()||_35||!_8[36]){
        mObj->doHandOneEquip(false,0);return;
    }
    auto prev=load<ItemBuild*>(_8+40);
    if(!prev){mObj->doHandOneEquip(false,0);return;}
    // The stack follows the previous item's center. Spring and spin are
    // approximate until the per-character angular parameters are restored.
    auto lower=prev->mObj;
    TVec3f target=lower->mPos;
    target.y+=(mObj->mHeightOffset+lower->mHeightOffset)*mObj->getThunderScale();
    mObj->doHandOneEquip(false,0);
    TVec3f delta;
    delta.sub(target,mObj->mPos);
    multiPose(*mObj,delta);
}
