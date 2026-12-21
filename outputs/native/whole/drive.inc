// Free driving in the existing rigid-body solver. Signal hold must also
// clear accumulated velocity: the countdown can last hundreds of ticks.
#include <math.h>
void KartStrat::DoSignalCrl(){
    // 802a9da8: keep pitch and roll active as the springs settle.
    mBody->mWg.y=0;
    mBody->mVel.zero();
    mBody->_2cc.zero();
}
void KartStrat::DoCalcSpeed(){
    auto b=mBody;
    b->mEffctVel.scale(b->mSpeedScale,b->mVel);
    const auto &v=b->mEffctVel;
    float x2=v.x*v.x,z2=v.z*v.z;
    b->mSpeed=GetKartCtrl()->SpeedySqrtf(x2+z2);
    b->_448=GetKartCtrl()->SpeedySqrtf((v.y*v.y+x2)+z2);
}
// 802a3330 runs at the start of DynamicsStage1, using the previous
// step's 3D speed. GetCarSpeed separately uses the horizontal speed.
void KartStrat::GetBodySpeed(){
    mBody->_454=2.16f*mBody->_448;
    mBody->_458=(mBody->mGameStatus&0x200)?0.f:mBody->_454;
}
void KartStrat::DoVelCrl(float limit){
    float n=mBody->mVel.length();
    if(n>limit&&n>0)mBody->mVel.scale(limit/n);
}
void KartStrat::DoWgCrl(float limit){
    float n=mBody->mWg.length();
    if(n>limit&&n>0)mBody->mWg.scale(limit/n);
}
// PAL 802aa8c8..802aa950: reduce the lateral component in kart space.
void KartStrat::DoCutSlide(){
    auto b=mBody;
    if(b->mCarStatus&0x100500007ULL)return;
    Vec local;
    GetKartCtrl()->DevMatrixByVector(&local,&b->mVel,b->_110);
    local.x*=1.f-((b->mGameStatus&8)?.01f:.9f*.0001f);
    PSMTXMultVecSR(b->_110,&local,&b->mVel);
}
// 802aa960..802aaa18 limits world yaw after the tire forces have
// generated torque. The relaxed bound applies only on the rear axle.
void KartStrat::DoYawCrl(){
    auto b=mBody;
    if(b->getChecker()->CheckCrash())return;
    bool rear=(b->getSus(2)->_124|b->getSus(3)->_124)&1;
    bool front=(b->getSus(0)->_124|b->getSus(1)->_124)&1;
    const float limit=rear&&!front?.226777f:.174444f;
    if(b->_2c0.y>limit)b->_2c0.y=limit;
    if(b->_2c0.y< -limit)b->_2c0.y=-limit;
}

#include "Osako/shadowModel.h"
#include "Sato/GeographyObj.h"
namespace {
using BodyVec=JGeometry::TVec3f;
float ddInclination(const BodyVec &axis){
    float len=GetKartCtrl()->SpeedySqrtf(axis.x*axis.x+axis.z*axis.z);
    return len?__builtin_atanf(axis.y/len):0.f;
}
bool ddRoadAxes(KartBody *b,BodyVec &right,BodyVec &up,BodyVec &forward){
    right.cross(b->_32c,b->_308);
    if(right.isZero())return false;
    right.normalize();
    forward.cross(right,b->_32c);
    if(forward.isZero())return false;
    forward.normalize();
    up.cross(forward,right);up.normalize();
    return true;
}
void ddPutAxes(Mtx m,const BodyVec &r,const BodyVec &u,const BodyVec &f){
    m[0][0]=r.x;m[1][0]=r.y;m[2][0]=r.z;
    m[0][1]=u.x;m[1][1]=u.y;m[2][1]=u.z;
    m[0][2]=f.x;m[1][2]=f.y;m[2][2]=f.z;
}
}
// GM4P01 802a3368, 802a3530. Contact angles must be renewed before
// integrating impulses. Collisions publish fresh displacements later.
void KartStrat::GetBodyRoll(){
    auto b=mBody;
    b->_460=ddInclination(b->_2f0);
    b->_464=ddInclination(b->_308);
    if(b->mShadowModel)b->mShadowModel->setRoll(b->_460);
    b->_29c.zero();b->_284.zero();b->_290.zero();
    BodyVec velocity=b->mVel,cross;
    if(!velocity.isZero())velocity.normalize();
    cross.cross(velocity,b->_308);
    b->_510=__builtin_fabsf(JMAAtan2Radian(cross.length(),velocity.dot(b->_308)));
}
void KartStrat::GetRoadBodyRoll(){
    auto b=mBody;
    BodyVec pos(b->_1a0[0][3],b->_1a0[1][3],b->_1a0[2][3]);
    auto &g=b->mBodyGround;
    g.search(pos,b->_254);
    b->_58c=g.getObject()?g.getObject()->getKind():0;
    if(g.getAttribute()==10||g.getAttribute()==2)b->_32c.set(0,1,0);
    else g.getNormal(&b->_32c);
    BodyVec r,u,f;
    if(!ddRoadAxes(b,r,u,f)){b->_468=b->_460;return;}
    ddPutAxes(b->_170,r,u,f);
    b->_468=b->_460-ddInclination(r);
    b->_46c=b->_464-ddInclination(f);
}
// PAL 802a5b0c, 802aa730. This acts on local angular velocity, not
// the post-integration world vector used by the tire contact calculation.
void KartStrat::DoTestPitchCrl(){
    auto b=mBody;
    auto flags=b->mCarStatus;
    float limit=.0785f;
    if(flags&8)limit=.226777f;
    else if(flags&2)limit=b->mFrame>=.4f?.174444f:.017444f;
    else if(flags&1)limit=b->mFrame<=-.4f?.174444f:.017444f;
    else if(__builtin_fabsf(b->mFrame)<.1f)limit=.000174444f;
    float &yaw=b->mWg.y;
    if(yaw>limit)yaw=limit;
    if(yaw< -limit)yaw=-limit;
    if(b->_458<=1.f)yaw=0;
    float &pitch=b->mWg.x;
    if(flags&0x300){
        pitch*=.6f;
        if(!b->mTouchNum){
            pitch=0;
            if((flags&0x200)?b->_464<=-.348888f:b->_464>=.261666f)return;
            pitch=3.141f*b->_4c0/180.f;
        }else b->_4c0=0;
    }else b->_4c0=0;
    if(!(flags&0x100000)){
        if(pitch>.174444f)pitch=.174444f;
        if(pitch<-.174444f)pitch=-.174444f;
    }
}
// PAL 802a675c: airborne pitch is absolute, grounded pitch is relative
// to the road. Preserve translation while correcting the orthogonal basis.
void KartStrat::DoPitchLim(){
    auto b=mBody;
    float pitch=b->mTouchNum?b->_46c:b->_464;
    constexpr float limit=.523333333f;
    if(pitch>-limit&&pitch<limit)return;
    BodyVec r,u,f;
    if(!ddRoadAxes(b,r,u,f))return;
    float angle=pitch<0?-limit:limit;
    BodyVec tilted,delta;
    tilted.scale(__builtin_cosf(angle),u);
    delta.scale(-__builtin_sinf(angle),f);
    tilted.add(delta);
    delta.sub(tilted,b->_2fc);
    delta.scale(.05f*b->mSpeedScale);
    u.add(b->_2fc,delta);
    if(u.isZero())return;
    u.normalize();
    r.cross(u,b->_308);
    if(r.isZero())return;
    r.normalize();f.cross(r,u);f.normalize();
    ddPutAxes(b->_110,r,u,f);
    b->_2f0=r;b->_2fc=u;b->_308=f;
    b->mWg.x=0;
}

// Release_eu 802a38ec. The two edges share wheel 1. Only the
// vertical component is folded upwards, even with reversed winding.
#include "Yamamoto/kartSus.h"
void KartStrat::GetBodyNorm(){
    JGeometry::TVec3f a,b;
    auto &p=mBody->getSus(1)->_284;
    a.sub(mBody->getSus(2)->_284,p);
    b.sub(p,mBody->getSus(0)->_284);
    auto &n=mBody->_368;
    n.cross(a,b);
    n.normalize();
    n.scale(-1.f);
    n.normalize();
    n.y=__builtin_fabsf(n.y);
}

// PAL 802a6388, 802a6e00. Recover the local right axis first,
// then rebuild forward and up without displacing the center of mass.
void KartStrat::DoRollLim(float roll,float limit){
    auto b=mBody;
    Mtx z,delta;
    auto ctrl=GetKartCtrl();
    ctrl->RotZMatrix(z,roll<0?limit:-limit);
    ctrl->MulMatrix(delta,z,b->_170);
    ctrl->AddMatrix(b->_170,delta);
    auto &m=b->_110;
    BodyVec r(m[0][0],m[1][0],m[2][0]),u(m[0][1],m[1][1],m[2][1]),f;
    BodyVec correction(b->_170[0][0],b->_170[1][0],b->_170[2][0]);
    correction.scale(.05f*b->mSpeedScale);
    r.add(correction);
    if(r.isZero())return;
    r.normalize();
    f.cross(r,u);
    if(f.isZero())return;
    f.normalize();
    u.cross(f,r);u.normalize();
    ddPutAxes(m,r,u,f);
    b->_2f0=r;b->_2fc=u;b->_308=f;
    b->mWg.z=0;
}
void KartStrat::DoRollCrash(){
    auto b=mBody;
    float &rate=b->mWg.z;
    if(!(b->mCarStatus&3)&&b->_468*rate>0)rate*=.585f;
    constexpr float initial=3.14f*2/180,cap=3.14f*2.5f/180,limit=3.14f/6;
    if(rate>initial)rate=initial;
    if(rate< -initial)rate=-initial;
    if((b->mCarStatus&3)||b->_4d8!=0||b->mBodyGround.getAttribute()==2||b->mTouchNum<=2){
        float roll=b->mTouchNum?b->_468:b->_460;
        if(roll<=-limit||roll>=limit)DoRollLim(roll,limit);
        else rate+=b->_4d8*3.141f/180.f;
    }
    if(rate>cap)rate=cap;
    if(rate< -cap)rate=-cap;
}

// PAL 802a5978. The false-start timer advances even without throttle.
void KartStrat::DoWheelSpinCrl(){
    auto b=mBody;
    if(b->_588==0||b->_588==1){
        b->mVel.x=b->mVel.z=0;
        b->_3c8=5.f;
        b->mWg.zero();
        for(int i=0;i<4;i++)b->getSus(i)->_10c+=3.14f*2/180;
        if(++b->_594==(b->_588?40:60)){
            ++b->_588;
            b->_594=0;
        }
    }else if(b->_588==2){
        b->_3c8=0;
        for(int i=0;i<4;i++)b->getSus(i)->_10c=b->getSus(i)->_110=0;
        b->mCarStatus&=~0x800ULL;
        b->_584=b->_588=0;
    }
}

#include "Yamamoto/KartDossin.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartGame.h"
// 802a4ee0..802a5114. The upper word of mCarStatus is stored first
// on Gekko. Apply the masks by value so they also work on ARM.
void KartStrat::LiftClear(){mBody->mCarStatus&=~0x1800000000003ULL;}
void KartStrat::PitchClear(){mBody->mCarStatus&=~0x300ULL;}
void KartStrat::GravyClear(){
    auto b=mBody;
    b->_4c0=b->_4c4=b->_4d4=b->_4d8=0;
    b->_35c.zero();
}
void KartStrat::AllGravyClear(){
    mBody->mLiftframe=mBody->_398=0;
    GravyClear();
}
// PAL 802a4c58..802a4e1b. The spin controller calls these on the
// final angular step. Leaving _584 set dispatches the crash forever.
// The extra 802c857c callback only acts in battle mode, outside GP.
static void endKartSpin(KartBody *body,u64 mask){
    body->mCarStatus&=~mask;
    body->_584=body->_588=0;
    body->getDamage()->SetDamager();
    body->getStrat()->AllGravyClear();
}
void KartStrat::MovingSpinClear(){endKartSpin(mBody,0x180000ULL);}
void KartStrat::MovingHalfSpinClear(){endKartSpin(mBody,0x1100000ULL);}
void KartStrat::MovingTornadeClear(){endKartSpin(mBody,0x80000100000ULL);}
void KartStrat::FreezeClear(){endKartSpin(mBody,0x2000080100000ULL);}
void KartStrat::DashClear(){
    auto b=mBody;
    if(b->mCarStatus&0x10000)b->_5b5=15;
    b->mCarStatus&=~0x4002003c000ULL;
    b->mBoostTimer=0;
    b->_52c=0;
    b->mSpeedScale=.313f;
}
void KartStrat::OtherClear(){
    auto b=mBody;
    b->mCarStatus&=~0x2828000080cULL;
    b->getDamage()->ClrAllDamage();
    GetKartCtrl()->getKartAnime(b->mMynum)->mFlags&=~0x201000ULL;
    b->getDossin()->_1c=1;
    b->getDossin()->_14=0;
    b->mDriftSterr=b->mMTState=b->mMTBoost=b->_5b6=b->_5b4=0;
    b->_4a4=b->_564=b->_518=0;
    b->_314.zero();
    b->getGame()->_4[7]=0;
}

#include "Yamamoto/KartRescue.h"
#include "Yamamoto/KartCrash.h"
#include "Yamamoto/KartThunder.h"
#include "Yamamoto/KartSound.h"
// Release_eu 802a4e1c. Leave the crash state only after the chassis
// and the saved direction have converged near the surface.
void KartStrat::RollCrashClear(){
    auto b=mBody;
    if(b->mCarStatus&0x800800000ULL)b->mVel.x=b->mVel.z=0;
    GetKartCtrl()->getKartSound(b->mMynum)->DoRollCrashEndSound();
    b->mCarStatus&=~0x200840b02000ULL;
    b->_584=b->_588=0;
    b->getDamage()->SetDamager();
    AllGravyClear();
    b->getCrash()->DoRabbitMark();
}

// 802a40ac. Read the integrated axes from the matrix. The cached axes
// still describe the previous step until KartBody::DoPose publishes them.
void KartStrat::DoPoseCrl(){
    auto b=mBody;
    auto &m=b->_110;
    BodyVec up(m[0][1],m[1][1],m[2][1]),forward(m[0][2],m[1][2],m[2][2]);
    BodyVec right,delta;
    const auto &road=b->_32c;
    if((b->_584>=2&&b->_584<=6)||b->_584==13){
        if(b->_588!=1||m[1][3]-b->mBodyGround.getHeight()>350.f)return;
        b->mVel.x*=.3f;b->mVel.z*=.3f;
        float upright=up.dot(road);
        if(up.y<0)up=road;
        else{
            delta.scale(.6f*b->mSpeedScale,road);
            up.add(delta);
        }
        up.normalize();
        delta.scale(b->mSpeedScale,b->_338);
        forward.add(delta);
        forward.normalize();
        right.cross(up,forward);
        if(right.isZero())return;
        right.normalize();
        up.cross(forward,right);up.normalize();
        forward.cross(right,up);forward.normalize();
        ddPutAxes(m,right,up,forward);
        BodyVec saved=b->_338;
        right.cross(road,saved);right.normalize();
        up.cross(saved,right);up.normalize();
        saved.cross(right,up);saved.normalize();
        if(forward.dot(saved)>=.8f&&(b->mTouchNum>=1||upright>=.5f))RollCrashClear();
        return;
    }
    if(b->getRescue()->mFlags&0x40)return;
    float alignment=up.y,threshold=1.f,rate;
    bool vertical=false;
    if(!b->mTouchNum){
        vertical=__builtin_fabsf(b->_4c0)>.1f||(b->mCarStatus&0x100000000ULL);
        if(vertical)threshold=.9f;
        rate=(b->mCarStatus&0x1000)?.33f:vertical?.03f:.05f;
    }else if(up.y<0)rate=.4f;
    else{
        alignment=up.dot(road);
        threshold=.348888f;
        rate=0;
    }
    if(alignment>=threshold)return;
    delta=road;
    if(vertical||alignment<.1f)delta.set(0,1,0);
    delta.scale(rate*b->mSpeedScale);
    up.add(delta);
    if(up.isZero())return;
    up.normalize();
    // NormalizeMatrix computes the right column again after this step.
    right.cross(forward,up);
    if(right.isZero())return;
    right.normalize();
    forward.cross(up,right);
    ddPutAxes(m,right,up,forward);
    b->mWg.x=b->mWg.z=0;
}

// 802a5118. A moving platform carries a grounded kart. Its collision
// offset depends on both the chassis and the thunder shrink state.
void KartStrat::ShakeGround(){
    static constexpr u8 clearance[3][21]={
        {60,60,55,40,60,60,40,60,60,40,55,40,60,60,60,60,20,20,70,70,30},
        {60,60,55,40,60,30,40,60,60,40,55,40,60,30,60,30,20,20,30,30,30},
        {30,35,30,20,70,60,40,60,30,30,30,20,70,60,20,20,20,20,70,70,30}
    };
    auto b=mBody;
    if(!b->mTouchNum||unsigned(b->mIdx)>=21||b->getChecker()->CheckSpecialDyn())return;
    auto &ground=b->mBodyGround;
    bool platform=ground.getObject()&&ground.getObject()->getKind()==7;
    if(!platform&&!ground.isShaking())return;
    BodyVec movement;
    ground.getVelocity(&movement);
    if(!platform&&ground.getAttribute()==16){
        if(!(b->mCarStatus&0x40000)){
            movement.scale(b->mSpeedScale);
            b->mVel.add(movement);
        }
        return;
    }
    int k=b->mIdx;
    bool small=b->getThunder()->mFlags&1;
    float height=clearance[platform?2:int(small)][k];
    if(small)height*=b->getThunder()->getScale();
    if(!platform){movement.x*=1.3f;movement.z*=1.3f;}
    float gap=(b->_1a0[1][3]-height)-ground.getHeight();
    movement.y=gap>0?0:-gap;
    if(platform&&small&&(k==18||k==19||k==5||k==13))movement.y*=.1f;
    b->_29c.add(movement);
}

#include "Yamamoto/KartCannon.h"
#include "Yamamoto/KartPipe.h"
#include "Yamamoto/kartPad.h"
#include "Osako/kartPad.h"
#include "Sato/RivalKart.h"
namespace {
bool moving(const BodyVec &v){return v.x!=0||v.y!=0||v.z!=0;}
float separation(const BodyVec &a,const BodyVec &b){
    BodyVec cross;cross.cross(a,b);
    return __builtin_fabsf(JMAAtan2Radian(cross.length(),a.dot(b)));
}
void limitVector(BodyVec &v,float limit){
    float length=v.length();
    if(length>limit&&length>0)v.scale(limit/length);
}
// 8036bc90, 8036bcdc, 8036bd28. The flattened COM kart still uses
// normal speed control before the final displacement limit.
float specialLimit(KartBody *b,bool movement){
    float limit;
    switch(b->_584){
    case 1:case 2:case 3:case 4:case 5:case 6:case 18:return b->_3f0;
    case 7:return movement?-1.f:b->_3f0;
    case 8:return 60;
    case 9:__builtin_memcpy(&limit,b->getRescue()->_75+0x13,4);return limit;
    case 12:__builtin_memcpy(&limit,b->getCannon()->_9+11,4);return limit;
    case 13:case 15:return 200;
    case 14:return !movement&&(b->mGameStatus&8)?-1.f:b->getDossin()->_20;
    case 16:return b->getPipe()->mSpeed;
    case 17:return 190;
    default:return -1;
    }
}
// PAL 802a6fa0. The boost kinds have priority over the surface limit.
float driveLimit(KartBody *b,float target){
    auto flags=b->mCarStatus;
    if(b->mTouchNum&&b->_3d8!=0){
        float loss=.2f*target*(b->_3cc/b->_3d8);
        if(target>loss)target-=loss;
    }
    if((flags&0x40000)&&!(flags&0x8000))target=1.2f*b->_3f0;
    if(b->getThunder()->mFlags&1)target*=.7f;
    if(flags&8)return 20;
    if(!(flags&0x9000))return flags&0x20000000000ULL?1.3f*target:target;
    b->mMTBoost=0;b->mCarStatus&=~0x20000000000ULL;
    if(flags&0x1000)return 200;
    if(flags&0x20000000)return (b->mClass?1.45f:1.55f)*b->_3f0;
    if(flags&0x24000)return (b->mClass?1.3f:1.2f)*b->_3f0;
    if(flags&0x40000000000ULL)return 1.9f*b->_3f0;
    return flags&0x10000?b->_3f0:target;
}
void rivalSpeed(KartBody *b,float maxSpeed){
    auto ctrl=GetKartCtrl();
    auto enemy=ctrl->getKartEnemy(b->mMynum);
    if(enemy){
        maxSpeed+=enemy->getOffsetMaxSpeed();
        float desired=enemy->getMaxSpeed();
        if(b->mTouchNum&&maxSpeed>desired&&!(b->mCarStatus&0x400))maxSpeed=desired;
    }
    float target=driveLimit(b,maxSpeed);
    Vec local;
    ctrl->DevMatrixByVector(&local,&b->mVel,b->_110);
    if(target!=0&&local.z<0)target=40;
    auto flags=b->mCarStatus;
    if((flags&0x1000)||b->mBodyGround.getAttribute()==6)
        ctrl->ChaseFnumber(&b->_3ec,target,1);
    else if(!b->mTouchNum||(flags&0x40))
        ctrl->ChaseFnumber(&b->_3ec,135,.1f);
    else if((flags&0x48004)||moving(b->_284))
        ctrl->ChaseFnumber(&b->_3ec,target,.2f);
    else{
        ctrl->ChaseFnumber(&b->_3ec,target,.1f);
        if(b->_3ec>200)b->_3ec=200;
        if(local.z<0&&!(flags&3)){
            local.x=0;local.z=1;
            PSMTXMultVecSR(b->_110,&local,&b->mVel);
        }
        if(target==0){
            b->_3c8=b->mVel.x=b->mVel.z=0;
            if(b->mTouchNum==4)b->mVel.y=0;
        }else{
            BodyVec step=b->_308;
            step.scale(ctrl->GetCarSpeed(b->mMynum)<20?1.f+b->mSpeedScale*(.2f*b->mVel.length()):step.length());
            if(b->_3ec/(2.16f*b->mSpeedScale)>step.length()){
                b->mVel.x+=step.x;b->mVel.z+=step.z;
            }
        }
    }
}
void playerSpeed(KartBody *b,float maxSpeed){
    auto ctrl=GetKartCtrl();
    int k=b->mMynum;
    float target=driveLimit(b,maxSpeed),speed=ctrl->GetCarSpeed(k);
    if(speed>=40&&b->_510>2.44222f)target=40;
    bool hit=moving(b->_284)||moving(b->_29c);
    auto flags=b->mCarStatus;
    if(!(flags&0x8040)&&!hit&&!b->mBodyGround.isShaking()&&b->_3c8==0&&b->_3cc==0){
        auto pad=ctrl->getKartPad(k);
        auto driver=ctrl->GetDriveCont(k);
        bool shoulder=driver&&pad&&driver->testButton(pad->mTrigL|pad->mTrigR);
        if(speed<(shoulder?100:40))target=0;
    }
    auto &limit=b->_3ec;
    float hill=ctrl->GetDownSlopeSpeed(k);
    bool air=!b->mTouchNum||(flags&0x40);
    if((flags&0x1000)||b->mBodyGround.getAttribute()==6)ctrl->ChaseFnumber(&limit,target,1);
    else if(speed>=20&&air)ctrl->ChaseFnumber(&limit,135,.1f);
    else if(hit||(flags&0x20000048004ULL))ctrl->ChaseFnumber(&limit,target,.2f);
    else if(air)ctrl->ChaseFnumber(&limit,135,.26f);
    else if(target+hill<b->_454)ctrl->ChaseFnumber(&limit,target+hill,.07f);
    else{
        float acc=ctrl->GetDownSlopeAcc(k);
        if(b->_454<.5f*target){
            if(limit>b->_454&&!((flags&3)&&__builtin_fabsf(b->mFrame)>.2f))limit=b->_454+.1f;
            else ctrl->ChaseFnumber(&limit,.55f*target,b->_520*acc);
        }else if(flags&3)ctrl->ChaseFnumber(&limit,target+3,b->_524*acc);
        else if(limit>b->_454)limit=.1f+(b->_454+hill);
        else ctrl->ChaseFnumber(&limit,target+2+hill,b->_51c*acc);
    }
}
}
void KartStrat::DoSpeedCrl(){
    auto b=mBody;
    if(!(b->mSpeedScale>0))return;
    DoDash();
    float special=specialLimit(b,false);
    if(special>=0){
        limitVector(b->mVel,special/2.16f/b->mSpeedScale);
        b->_3ec=b->_454;
        return;
    }
    float maxSpeed=GetKartCtrl()->GetMaxSpeed(b->mMynum);
    bool cpu=b->mGameStatus&8;
    if(cpu)rivalSpeed(b,maxSpeed);else playerSpeed(b,maxSpeed);
    if(b->_3ec>200)b->_3ec=200;
    limitVector(b->mVel,b->_3ec/2.16f/b->mSpeedScale);
    float rise=!b->mTouchNum?300.f:cpu&&!(b->mCarStatus&0x40020000000ULL)?90.f:200.f;
    if(b->mVel.y>rise)b->mVel.y=rise;
    if(b->mVel.y< -200)b->mVel.y=-200;
}

// 802a5430. Velocity is sampled again after ShakeGround. Object and
// chassis displacements are already in world units and last one step.
void KartStrat::DoAdjustment(){
    auto b=mBody;
    auto &v=b->mEffctVel;
    v.scale(b->mSpeedScale,b->mVel);
    auto &offset=b->_284;
    offset.add(b->getDossin()->mVelocity);
    offset.add(b->_29c);
    offset.add(b->_314);
    if(moving(b->_2a8)){
        offset.add(v);
        if(separation(b->_2a8,offset)>2.44222f)v=b->_2a8;
        else v.add(offset,b->_2a8);
    }else v.add(offset);
    float cap=specialLimit(b,true);
    if(cap<0){
        cap=b->_3ec;
        if(cap<b->_3f0&&(b->_58c==7||b->mBodyGround.isShaking()))cap=b->_3f0;
    }
    float rise=v.y;
    limitVector(v,cap/2.16f);
    if(moving(b->_2b4)&&!(b->mCarStatus&0x400)){
        v.add(b->_2b4);v.y=0;
        limitVector(v,200.f/2.16f);
        v.y=rise;
    }
    b->_29c.zero();b->_2a8.zero();offset.zero();b->_2b4.zero();
}

// 802a8bbc. Boost acceleration scales the existing velocity only when
// the horizontal speed has headroom. A descent keeps its vertical speed.
void KartStrat::DashSpeedCtrl(float target){
    auto b=mBody;
    auto &v=b->mVel;
    float room=target/2.16f/b->mSpeedScale-__builtin_sqrtf(v.x*v.x+v.z*v.z);
    if(room<=0)return;
    BodyVec add;
    add.set(v.x/room,v.y/room,v.z/room);
    add.y*=b->mTouchNum?.999f:v.y>0?.98f:0.f;
    add.scale(room);
    v.add(add);
}

// 802a9330. Both speed controllers run the boost clock before choosing
// the speed limit. The start launch is injected for the first ten ticks.
void KartStrat::DoDash(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    auto flags=b->mCarStatus;
    float speed=ctrl->GetCarSpeed(b->mMynum);
    bool reverse=speed<=40&&b->_510>2.44222f;
    bool free=!moving(b->_284);
    auto launch=[&](float y){
        Vec impulse={0,y,10};
        PSMTXMultVecSR(b->_110,&impulse,&b->mVel);
    };
    if(flags&0x20000000000ULL){
        if(b->mMTBoost)--b->mMTBoost;
        if(speed>50&&free&&!(flags&0x14008400)&&b->mTouchNum)
            DashSpeedCtrl(1.3f*b->_3f0);
        if(!b->mMTBoost)b->mCarStatus&=~0x20000000000ULL;
    }
    if(b->_5b5)--b->_5b5;
    if((flags&0x400000000ULL)&&!b->_5b5){
        auto anime=ctrl->getKartAnime(b->mMynum);
        if(anime->IsFloatAnime(b->mMynum)){
            b->mCarStatus&=~0x400000000ULL;
            anime->mFlags|=0x1000000;
        }
    }
    if(!(flags&0x8000))return;
    bool start=flags&0x10000;
    bool ordinary=flags&0x24000;
    float target=b->_3f0*(ordinary?(b->mClass?1.3f:1.2f):(b->mClass?1.45f:1.55f));
    if(b->mBoostTimer)--b->mBoostTimer;
    if(b->_52c>0)b->mSpeedScale=b->_52c;
    b->_3c8=b->_3d0;
    if(start){
        if(free&&!(flags&0x4000400)&&b->mTouchNum&&b->mBoostTimer>=int(b->_598)-10){
            launch(1);
            DashSpeedCtrl(target);
        }
    }else if(free&&!(flags&0x14000400)&&b->mTouchNum){
        if(!(flags&0x4000)||(b->mBoostTimer>=70&&!(flags&0x20))){
            if(reverse)launch(0);
            DashSpeedCtrl(flags&0x40000000000ULL?200.f:target);
        }
    }
    if(!b->mBoostTimer){
        if(start)b->mCarStatus|=0x400000000ULL;
        DashClear();
    }
}

// 802a7154, dry track. Landing consumes the high-jump bit once.
void KartStrat::DoAirCrl(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    if(b->mTouchNum)b->_560=.02f;
    if(!(b->mCarStatus&0x500000)&&(b->mCarStatus&0x40)&&b->mVel.y<0&&
       __builtin_fabsf(b->_464)>=.087222f){
        float ratio=b->_464/.348888f;
        if(ratio>1)ratio=1;
        if(ratio< -1)ratio=-1;
        b->_560=ctrl->fcnvge(b->_560,0,.001f,.001f);
        b->mVel.y*=1.f-ratio*b->_560;
    }
    if(!b->mTouchNum)return;
    auto &jump=b->getGame()->_4[4];
    if(jump&1){
        jump&=~1;
        auto anime=ctrl->getKartAnime(b->mMynum);
        if(anime->IsFloatAnime(b->mMynum))anime->mFlags|=0x4000000000ULL;
    }
    if(b->mTouchNum>=2&&(b->mCarStatus&0x400000000000ULL)){
        DoMotor(static_cast<MotorManager::MotorType>(19));
        b->mCarStatus&=~0x400000000000ULL;
    }
    if(!(b->mCarStatus&0x40))return;
    jump&=~1;
    b->mCarStatus&=~0x40ULL;
    float strength=b->mVel.y<0?1.f:b->mVel.y/150.f;
    float motor=5+strength*10;
    DoPowerMotor(1.f,u8(motor>10?10:motor),0);
    float volume=strength*3.8f;
    ctrl->getKartSound(b->mMynum)->DoLandingSound(volume>1?1:volume);
}

// PAL 802aa450. Wall steering is a player correction. The COM uses
// its own direction controller when a wall obstructs the racing line.
void KartStrat::DoWallCrl(){
    auto b=mBody;
    if(b->mGameStatus&8)return;
    auto flags=b->mCarStatus;
    if(flags&0x8000420){
        if(!b->mTireAngle||!b->mTouchNum||(!b->_3c8&&(b->mGameStatus&0x200)))return;
        b->mWg.y+=.06977778f*b->mFrame;
    }
    if((flags&0x20000000)&&!(flags&0x14000400)&&b->mTouchNum)b->mWg.y=0;
}

// 802aa594..802aa70c. Lateral lift follows a different pair of
// chassis parameters as the inside wheels lose contact.
void KartStrat::DoLiftCrl(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    if(!(b->mCarStatus&3)&&b->_458<15)b->_4d8=0;
    if((b->mCarStatus&0x300)&&b->mTouchNum)
        ctrl->ChaseFnumber(&b->_4d8,0,.1f);
    else if(b->mCarStatus&3){
        bool loaded=b->mTouchNum>=3;
        ctrl->ChaseFnumber(&b->_4d8,b->_4c4*(loaded?b->_3bc:b->_3c4),loaded?b->_3b8:b->_3c0);
    }else ctrl->ChaseFnumber(&b->_4d8,b->_4d4,.75f);
    DoLiftYawCrl();
}

// Release_eu 802a5ca8. mSterrFrame is the pad direction. mFrame
// approaches its negative, and determines yaw sign when the kart backs up.
void KartStrat::DoLiftYawCrl(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    auto flags=b->mCarStatus;
    auto &yaw=b->mWg.y;
    bool grounded=b->mTouchNum!=0;
    float speed=ctrl->GetCarSpeed(b->mMynum);
    float steer=b->mFrame;
    if(flags&3){
        if(grounded)yaw=.06977778f*b->mSterrFrame;
        if(flags&1)yaw=-yaw;
        if(grounded){
            yaw+=.00174444f*b->mLiftframe*b->mYawSterr;
            if(speed<=50)yaw*=1.2f;
        }
    }else if(speed>0){
        float step=flags&0x4000?.1f:float(.075*b->_484);
        float input=ctrl->fcnvge(b->mSterrFrameChase,-b->mSterrFrame,step,step);
        b->mSterrFrameChase=input;
        if(flags&8)yaw=.22677778f*input;
        else if(grounded){
            yaw=.08722222f*input;
            if(speed<=60)yaw+=.1f*input;
            else yaw+=.15f*(input*(flags&0x4000?.3488889f:.1918889f));
        }
        float a=__builtin_fabsf(steer);
        if(grounded)yaw*=a>=.9f?1.f:a>=.8f?.95f:a>=.6f?.9f:a>=.3f?.8f:a>=.2f?.35f:a>=.1f?.18f:.15f;
    }
    if(flags&3){
        b->mSterrNorm=ctrl->fcnvge(b->mSterrNorm,.00174444f,.00872222f,.00872222f);
        bool right=flags&2;
        yaw=__builtin_fabsf(yaw);
        if(grounded)yaw+=(speed<=60?3:1)*b->mSterrNorm;
        if(!right)yaw=-yaw;
        if(grounded){
            bool counter=right?steer<.2f:steer>=-.2f;
            yaw*=steer==0?.2695f:counter?b->mBtnMinusLiftSterr:.77f;
        }
    }else{
        b->mSterrNorm=0;
        bool reverse=b->_510>2.44222f||(b->_5c3&2);
        if(reverse?steer*yaw>0:steer*yaw<0)yaw=-yaw;
    }
    if(!grounded&&(flags&0x40020000000ULL))yaw=0;
}
