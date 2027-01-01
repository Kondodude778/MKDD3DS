// DD_J311
extern "C" int ddIkShownAt(unsigned);extern "C" void ddIKRightHand(float*,const float*,const float*);
/* Experimental standard-race J3D registration. Uses native actor-owned
 * cloth/hip and item/character state; never injects original posed bones. */
#include "Kawano/driver.h"
#include "Kawano/driverMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/J3D/J3DJoint.h"
#include "JSystem/J3D/J3DSys.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <stdint.h>
#include <string.h>
extern "C"{
typedef struct{float root[3],intermediate[3],bend[3];unsigned valid;}DDLimbChain;
typedef struct{float input[12],target[12],lengths[4],hipScale;unsigned hipFlags;}DDLimbInput;
typedef struct{uint32_t id,state,enabled,raceFlag,ghost,ex0,ex1,itemKind,itemActive,itemCompositeCount,hipFlags;}DDLimbRoute;
int ddLimbActor(DDLimbChain*,unsigned,unsigned,const DDLimbInput*,float*);
int ddLimbRoute(const DDLimbRoute*,unsigned,unsigned,unsigned);
int ddLimbEndFast(float*,const float*,const float*);
int ddLimbEndGeneral(float*,const float*,const float*);
uint8_t*ddHipInspect(unsigned,unsigned);
}
extern "C" unsigned ddIkCurrent(J3DModel*);extern "C" int ddIkReplay(unsigned,unsigned,float*,float*);extern "C" void ddIkSave(unsigned,unsigned,const float*);
#include "JSystem/J3D/J3DTransform.h"
#include "JSystem/J3D/J3DAnmTransform.h"
extern "C" J3DModel *ddM1GripModel;
extern "C" DriverModel *ddShiftOwnerM1;
extern "C" float ddShiftM1[3];
extern "C" J3DAnmTransform* ddRailMotionM1(DriverModel*,unsigned);
extern "C" J3DAnmTransform* ddRailEndM1(DriverModel*,bool);
extern "C" float ddDriftPhaseM1(DriverModel*,unsigned);
namespace {
struct DDJointOwner{DriverModel*d;J3DModel*model;uint8_t*hip;unsigned k,seat,id;int ix[18];signed char tag[128];float lens[4];DDLimbChain ctl[4];unsigned visits[12],hits[12],slow;};
DDJointOwner owners[16];
static bool gripPath(J3DJoint*node,int index,J3DAnmTransform*clip,Mtx out){
 if(!node)return false;
 int id=node->getJntNo();
 Mtx child;
 if(id!=index){
    auto ch=node->getChild();
    while(ch&&!gripPath(ch,index,clip,child))ch=ch->getYounger();
    if(!ch)return false;
 }
 J3DTransformInfo t;clip->getTransform(id,&t);
 Mtx local;J3DGetTranslateRotateMtx(t,local);
 if(id==index)PSMTXCopy(local,out);else PSMTXConcat(local,child,out);
 return true;
}
static Mtx gripWorld;
// The root callback consumes this hint immediately after ddGripTargetM1.
static float freePoleM1[3],freeWeightM1;
static bool normalizeHandM1(float*out){
 // Keep interpolated wrist axes orthonormal during release.
 {
   float a=0.f,b=0.f;
   for(int i=0;i<3;i++){a+=out[4*i]*out[4*i];b+=out[4*i]*out[4*i+1];}
   if(a<.0001f)return false;
   float c=0.f;
   for(int i=0;i<3;i++){out[4*i+1]-=out[4*i]*b/a;c+=out[4*i+1]*out[4*i+1];}
   if(c<.0001f)return false;
   for(int i=0;i<3;i++){out[4*i]/=__builtin_sqrtf(a);out[4*i+1]/=__builtin_sqrtf(c);}
   for(int i=0;i<3;i++){int j=(i+1)%3,k=(i+2)%3;out[4*i+2]=out[4*j]*out[4*k+1]-out[4*k]*out[4*j+1];}
 }
 return true;
}
// Reflect the live left attachment in the passenger spine plane.
// Local wrist Z is opposite on the two sides; restoring its sign
// keeps the wrist right-handed without reflecting glove geometry.
extern "C" __attribute__((noinline)) bool ddGripTargetM1(DDJointOwner*o,unsigned ch,float*current,float*out){
 if(ch!=3||o->ix[1]<0||o->ix[13]<0)return false;
 auto &spine=o->model->getAnmMtx(o->ix[1]);
 Mtx left;
 __builtin_memcpy(left,o->model->getAnmMtx(o->ix[13]),48);
 if(o->d==ddShiftOwnerM1)for(int i=0;i<3;i++)left[i][3]+=ddShiftM1[i];
 float n=0.f;
 for(int i=0;i<3;i++)n+=spine[i][2]*spine[i][2];
 if(!(n>.0001f))return false;
 for(int j=0;j<4;j++){
    float dot=0.f;
    for(int i=0;i<3;i++)dot+=spine[i][2]*(left[i][j]-(j==3?spine[i][3]:0.f));
    float k=2.f*dot/n;
    for(int i=0;i<3;i++){
      float v=left[i][j]-k*spine[i][2];
      out[4*i+j]=j==2?-v:v;
    }
 }
 // Release around the spine, but seat the hand relative to the kart.
 unsigned state=ddIkShownAt(2*o->k+o->seat);
 auto &base=o->model->getBaseTRMtx();
 // Thunder scales the TR matrix itself, including the rebound. Use its
 // inverse for stored coordinates and a unit axis for reflections.
 float sq=0.f;
 for(int i=0;i<3;i++)sq+=base[i][0]*base[i][0];
 if(!(sq>.0001f))return false;
 float inv=(sq>.998f&&sq<1.002f)?1.f:1.f/sq;
 auto finish=[&](){
    if(!normalizeHandM1(out))return false;
    if(inv!=1.f)for(int i=0;i<3;i++)for(int j=0;j<3;j++)out[i*4+j]*=__builtin_sqrtf(sq);
    return true;
 };
 // Keep the last kart-space grip during release. The driver's next
 // animation already has the free hand on the other side of the body.
 static J3DModel *owner;
 static unsigned tick,blend,prevState,age;
 static Mtx entry,front;
 static bool haveFront;
 static float lastArc[3],lagged[3];
 static bool sampled;
 static Mtx seatedLocal;
 static int contact;
 static float shoulder0;
 unsigned now=RaceMgr::getCurrentManager()->getRaceFrame();
 bool turning=state==7||state==8||state==0x68||state==0x69;
 if(owner!=o->model||now-tick>1){
   owner=o->model;blend=0;tick=now-1;contact=0;prevState=~0u;sampled=false;haveFront=false;
 }
 bool freshSample=now!=tick;
 if(freshSample){
   age=prevState==state?age+1:0;
   prevState=state;
   tick=now;
   if(turning){contact=0;if(blend&&(state==7||state==0x68||age>=3))blend--;}
   else if(blend<8)blend++;
 }
 // Shorten only the free arc about the right shoulder. Do not
 // shorten the seated reach or alter a single wrist basis column.
 for(int i=3;i<12;i+=4)out[i]=current[i]+.75f*(out[i]-current[i]);
 // The original b2c clip holds the front handle for the initial
 // steering unwind. Follow that phase before starting the free arc.
 bool entering=state==7||state==0x68;
 bool tall=(o->id==10||o->id==15);
 freeWeightM1=0.f;
 // These two b2c motions raise the LEFT glove over the head. Keep the
 // native right lift timing while the shoulder rises, independent of X/Z.
 auto lowerArc=[&](float strength){
    if(!tall||strength<=0.f||o->ix[17]<0)return;
    auto &hand=o->model->getAnmMtx(o->ix[17]);
    float dy=0.f,native=0.f;
    for(int i=0;i<3;i++){
       dy+=(out[i*4+3]-current[i*4+3])*base[i][1]*inv;
       native+=(hand[i][3]-current[i*4+3])*base[i][1]*inv;
    }
    float span=o->lens[0]+o->lens[1];
    float ceiling=-.24f*span;
    float low=-.68f*span;
    float h=native<low?low:native>ceiling?ceiling:native;
    if(!entering&&turning)h=dy<ceiling?dy:ceiling;
    float offset=(h-dy)*strength;
    for(int i=0;i<3;i++)out[i*4+3]+=offset*base[i][1];
    // Waluigi: upper arm 37 degrees below the shoulder line, then a
    // forearm falling outwards by 14 degrees from vertical. The wrist
    // alone cannot distinguish this from an inward-folding elbow.
    if(o->id==10){
       float along=0.f;
       for(int i=0;i<3;i++)along+=spine[i][2]*base[i][1]*inv;
       float radius=0.f,side[3];
       for(int i=0;i<3;i++){
          side[i]=along*base[i][1]-spine[i][2];
          radius+=side[i]*side[i];
       }
       if(radius>.0001f){
          float w=strength;
          if(!turning&&sampled){
             // Blend from the clear swing to the bar over the six
             // remaining settling ticks. Keep the first two in profile.
             float u=blend>2?(blend-2)*(1.f/6.f):0.f;
             w=1.f-u*u*(3.f-2.f*u);
          }
          float scale=__builtin_sqrtf(sq);
          float unit=1.f/__builtin_sqrtf(radius);
          for(int i=0;i<3;i++){
             float lateral=side[i]*unit,up=base[i][1]/scale;
             float upper=.8f*lateral-.6f*up;
             float lower=.24f*lateral-.9707729f*up;
             float goal=current[i*4+3]+scale*(o->lens[0]*upper+o->lens[1]*lower);
             out[i*4+3]+=w*(goal-out[i*4+3]);
             freePoleM1[i]=.84f*lateral+.5425864f*up;
          }
          freeWeightM1=w;
       }
       return;
    }
    // Keep some elbow bend before solving the two-bone chain. In
    // particular, do not let Bowser's short arm trigger reach extension.
    float distance2=0.f;
    for(int i=3;i<12;i+=4){float d=out[i]-current[i];distance2+=d*d;}
    float reach=.79f*span;
    if(distance2*inv>reach*reach){
       float ratio=reach/__builtin_sqrtf(distance2*inv);
       float pull=strength*(1.f-ratio);
       for(int i=3;i<12;i+=4)out[i]+=pull*(current[i]-out[i]);
    }
 };
 if(freshSample&&turning&&age==0&&o->ix[17]>=0){
   auto clip=ddRailEndM1(o->d,false);
   haveFront=false;
   if(clip){
     float save=clip->getFrame();clip->setFrame(clip->getFrameMax()*.5f);
     haveFront=gripPath(o->model->getModelData()->getJointNodePointer(0),o->ix[17],clip,front);
     clip->setFrame(save);
     auto scale=o->model->getBaseScale();
     if(haveFront){front[0][3]*=scale->x;front[1][3]*=scale->y;front[2][3]*=scale->z;}
   }
   auto &right=o->model->getAnmMtx(o->ix[17]);
   for(int k=0;k<3;k++)for(int j=0;j<4;j++){
      entry[k][j]=0.f;
      for(int i=0;i<3;i++)entry[k][j]+=inv*base[i][k]*(right[i][j]-(j==3?base[i][3]:0.f));
   }
 }
 // Retain one sample in kart space only. A world-space delay would
 // trail the vehicle even on a straight. The left hand supplies lift.
 if(entering||(!turning&&blend<8&&sampled)){
   float deltaY=0.f;
   for(int k=0;k<3;k++){
     float x=0.f;
     for(int i=0;i<3;i++)x+=base[i][k]*(out[4*i+3]-base[i][3]);
     x*=inv;
     if(entering&&age==0)lastArc[k]=x;
     if(freshSample){lagged[k]=lastArc[k];lastArc[k]=x;}
     if(k==1)for(int i=0;i<3;i++)deltaY+=base[i][1]*(left[i][3]-base[i][3]);
   }
   sampled=true;
   lagged[1]=deltaY*inv;
   for(int i=0;i<3;i++){
      out[4*i+3]=base[i][3];
      for(int k=0;k<3;k++)out[4*i+3]+=base[i][k]*lagged[k];
   }
 }else sampled=false;
 // Local +X points out through the knuckles. Set the FREE endpoint
 // before the normal handle blend, never overwrite the planted wrist.
 if(o->id==10&&(turning||sampled)){
    for(int i=0;i<3;i++){
       out[4*i]=-base[i][1];
       out[4*i+1]=base[i][0];
       out[4*i+2]=base[i][2];
    }
 }
 if(turning&&haveFront&&((entering&&age<11)||(!entering&&age>=16))){
    float travel=entering?(float(age)-7.f)/4.f:(20.f-float(age))/4.f;
    travel=travel<0.f?0.f:travel>1.f?1.f:travel;
    if(tall&&entering){
      travel=(float(age)-3.f)/7.f;
      travel=travel<0.f?0.f:travel>1.f?1.f:travel;
      travel=travel*travel*(3.f-2.f*travel);
    }
    float settle=entering?float(age)/7.f:1.f;
    if(settle>1.f)settle=1.f;
    if(entering){
      float d2=0.f;
      for(int i=0;i<3;i++){float d=front[i][3]-entry[i][3];d2+=d*d;}
      float span=o->lens[0]+o->lens[1];
      if(d2<span*span*.08f)settle=1.f;
    }
    Mtx local,goal;
    for(int i=0;i<3;i++)for(int j=0;j<4;j++)
      local[i][j]=entry[i][j]+settle*(front[i][j]-entry[i][j]);
    PSMTXConcat(base,local,goal);
    for(int i=0;i<12;i++)out[i]=goal[i/4][i%4]+travel*(out[i]-goal[i/4][i%4]);
    if(!tall&&entering&&age>7){
      float y=0.f;
      for(int i=0;i<3;i++)y+=base[i][1]*(left[i][3]-out[4*i+3]);
      for(int i=0;i<3;i++)out[4*i+3]+=inv*y*base[i][1];
    }
    lowerArc(travel);
    return finish();
 }
 if(!blend){lowerArc(1.f);return true;}
 float f=blend*.125f;
 f=f*f*(3.f-2.f*f);
 Mtx src;
 if(turning)PSMTXConcat(base,seatedLocal,src);
 else{
 auto clip=ddRailMotionM1(o->d,state);
 if(clip){
   Mtx local;
   float old=clip->getFrame();
   // In the original appeal (state 148), the planted wrist stays at
   // its authored kart-space attachment throughout the moving gesture.
   // Use the rear pose's own bar endpoint, never the waving hand, and
   // let the native shoulder/elbow solver absorb the rider's sway.
   bool drift=(state>=0x37&&state<=0x3c)||state==0x73||state==0x74||state==0x8a||state==0x8b;
   clip->setFrame(clip->getFrameMax()*(drift?ddDriftPhaseM1(o->d,state):.5f));
   bool ok=gripPath(o->model->getModelData()->getJointNodePointer(0),o->ix[13],clip,local);
   clip->setFrame(old);
   if(ok){
     auto scale=o->model->getBaseScale();
     local[0][3]*=scale->x;local[1][3]*=scale->y;local[2][3]*=scale->z;
     // A prismatic grip. Slide only on kart X; the animation owns the
     // height, depth and wrist basis. Never integrate deltas across turns.
     int lane=!drift?1:((state>=0x37&&state<=0x39)||state==0x73||state==0x8a?2:3);
     float shoulder=0.f;
     for(int i=0;i<3;i++)shoulder+=(current[4*i+3]-base[i][3])*base[i][0];
     shoulder*=inv;
     float grip=-local[0][3];
     static float endX;
     if(blend<8||contact!=lane){
       shoulder0=shoulder;
       contact=blend==8?lane:0;
       endX=__builtin_fabsf(grip);
       if(contact){
         if(auto endClip=ddRailEndM1(o->d,drift)){
            float prev=endClip->getFrame();
            endClip->setFrame(drift?0.f:endClip->getFrameMax()*.5f);
            Mtx end;
            if(gripPath(o->model->getModelData()->getJointNodePointer(0),o->ix[13],endClip,end)){
              float extent=__builtin_fabsf(end[0][3]*scale->x);
              if(extent>endX)endX=extent;
            }
            endClip->setFrame(prev);
         }
       }
     }
     // No hand-to-hand exclusion. Both wrists can occupy the same rail point.
     float desired=grip+shoulder-shoulder0;
     local[0][3]=-(desired< -endX?-endX:desired>endX?endX:desired);
     // Bowser's non-drift left wrist is animated directly (no limb
     // callback). Follow its displacement, not the stationary bar end.
     if(!drift&&o->id==15&&o->ix[12]>=0&&blend==8){
        auto &wrist=o->model->getAnmMtx(o->ix[12]);
        float x=0.f;
        for(int i=0;i<3;i++)x+=base[i][0]*(wrist[i][3]-base[i][3])*inv;
        float swing=x+grip;
        float limit=endX*.32f;
        if(__builtin_isfinite(swing)){
          local[0][3]=-(grip+(swing< -limit?-limit:swing>limit?limit:swing));
          for(int k=1;k<3;k++){
            float v=0.f;
            for(int i=0;i<3;i++)v+=base[i][k]*(left[i][3]-base[i][3])*inv;
            local[k][3]=v;
          }
        }
     }
     PSMTXConcat(base,local,src);
   }else clip=nullptr;
 }
 if(!clip)return false;
 for(int k=0;k<3;k++)for(int j=0;j<4;j++){
   float val=0.f;
   for(int i=0;i<3;i++)val+=base[i][k]*(src[i][j]-(j==3?base[i][3]:0.f));
   seatedLocal[k][j]=inv*val;
 }
 }
 for(int j=0;j<4;j++){
   float x=0.f;
   for(int i=0;i<3;i++)x+=base[i][0]*(src[i][j]-(j==3?base[i][3]:0.f));
   for(int i=0;i<3;i++){
     float v=(src[i][j]-2.f*x*inv*base[i][0])*(j==2?-1.f:1.f);
     float liftFix=0.f;
     // Keep both hands at the same lift peak before settling onto rails
     // at different heights in a drift.
     if(j==3&&!turning&&blend<8){
       float g=blend<=2?0.f:(blend-2)*(1.f/6.f);
       g=g*g*(3.f-2.f*g);
       float dy=0.f;
       for(int k=0;k<3;k++)dy+=(src[k][3]-left[k][3])*base[k][1];
       liftFix=(g-f)*dy*inv*base[i][1];
     }
     float amount=f;
     if(o->id==10&&j<3&&sampled&&!turning&&blend<8){
        float u=blend<=2?0.f:(blend-2)*(1.f/6.f);
        amount=u*u*(3.f-2.f*u);
     }
     out[i*4+j]+=amount*(v-out[i*4+j])+liftFix;
   }
 }
 // Let the normal rail take over as the turn finishes. A drift
 // or a crouch with established contact never uses the free-hand arc.
 if(turning||sampled)lowerArc(1.f-f);
 if(f<1.f)return finish();
 return true;
}
uint32_t dlRead(const void*p){uint32_t n;__builtin_memcpy(&n,p,4);return n;}
// B183. The two IK callbacks exchange packed 3x4 float matrices.
// Copy bits in one direction, preserving all NaN payloads and signed zero.
// The target is the live animation slot and the recursion mirror. The
// source is the callback-local output, independent of both destinations.
static inline __attribute__((always_inline)) void dlPublish183(float *slot, float *mirror, const float *out) {
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
 if(!((uintptr_t(slot)|uintptr_t(mirror))&3u)){
  __asm__ volatile("vldmia %0,{s0-s11}\n\tvstmia %1,{s0-s11}\n\tvstmia %2,{s0-s11}"
   :: "r"(out),"r"(slot),"r"(mirror) : "memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11");
  return;
 }
#endif
 __builtin_memcpy(slot,out,48);__builtin_memcpy(mirror,out,48);
}
static inline __attribute__((always_inline)) void dlInputs183(DDLimbInput &q,const float *slot,const float *attachment) {
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
 if(!((uintptr_t(slot)|uintptr_t(attachment))&3u)){
  __asm__ volatile("vldmia %0,{s0-s11}\n\tvstmia %1,{s0-s11}\n\tvldmia %2,{s0-s11}\n\tvstmia %3,{s0-s11}"
   :: "r"(slot),"r"(q.input),"r"(attachment),"r"(q.target) : "memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11");
  return;
 }
#endif
 __builtin_memcpy(q.input,slot,48);__builtin_memcpy(q.target,attachment,48);
}
static bool heldTarget(J3DJoint*j,int phase){
 if(phase)return true;auto*m=j3dSys._38;if(!m)return true;unsigned slot=ddIkCurrent(m);if(slot>=16)return true;
 auto&o=owners[slot];if(!o.d||!o.hip||o.ix[17]!=j->getJntNo())return true;
 const auto*d=(const unsigned char*)o.d;auto*dd=(const unsigned char*)DriverData::mspDriverData;
 auto*rm=RaceMgr::getCurrentManager();const auto*ri=(const unsigned char*)(rm?rm->mRaceInfo:nullptr);
 if(!ri||!dd||!d[0xb8]||dlRead(d+0xd8)||dlRead(d+0xe4)||dlRead(d+0xe8)||ri[0]==1)return true;
 uint16_t enabled;__builtin_memcpy(&enabled,dd+0x18,2);int st=ddIkShownAt(slot);static const uint32_t allowed[]={0x0,0xfffff,0xfffff,0xfffff,0xfffff,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xfffff,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xfffff,0xfffff,0xfffff,0xfffff,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0xfffff,0x0,0x0,0x0,0x0,0xfffff,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xfffff,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xfffff,0x0,0x0,0x0};
 if(!enabled||unsigned(st)>=152||!(allowed[st]&(1u<<(o.id-1))))return true;
 float*v=&m->getAnmMtx(o.ix[17])[0][0],out[12];if(ddIkReplay(slot,14,v,&J3DSys::mCurrentMtx[0][0]))return true;
 ddIKRightHand(out,v,(const float*)(o.hip+0xe4));dlPublish183(v,&J3DSys::mCurrentMtx[0][0],out);ddIkSave(slot,14,out);return true;
}
static constexpr unsigned char routeClass153[20]={0,0,1,1,0,0,0,0,2,3,4,4,5,5,6,5,0,0,7,2};
static constexpr unsigned char routeMask153[][152]={
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,255,255,255,255,255,255,255,255,255,255,255,255,119,255,255,255},
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,221,221,221,238,238,238,255,255,255,255,255,255,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,221,238,255,255,255,255,255,255,255,255,255,255,51,255,255,255},
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,251,251,251,247,247,247,255,255,255,187,187,187,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,251,247,255,187,255,255,255,255,255,255,255,255,51,255,255,255},
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,0,0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,0,0,255,119,119,0,51,0,51,0,0,0,0,255,255,255,255,255,255,255,255,255,255,255,255,51,255,255,255},
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,221,221,221,238,238,238,255,255,255,255,255,255,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,221,238,255,255,255,255,255,255,255,255,255,255,119,255,255,255},
{0,255,255,255,255,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,255,255,255,255,255,255,255,255,255,255,255,255,51,255,255,255},
{0,255,187,255,187,255,255,255,255,119,119,119,119,119,119,119,119,119,119,119,119,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,187,187,187,187,187,187,255,255,119,119,255,255,255,255,204,204,204,204,204,204,204,204,255,187,255,187,255,255,187,187,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,187,255,255,255,255,255,0,0,0,255,255,255,255,255,119,119,0,51,0,51,0,0,0,0,255,255,187,187,255,255,255,255,255,255,255,255,51,255,255,255},
{0,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,0,0,0,51,51,51,51,51,51,51,0,51,0,51,0,0,0,0,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51}};
bool dlcallback(J3DJoint*j,int phase){
 if(phase)return true;J3DModel*m=j3dSys._38;if(!m)return true;unsigned slot=ddIkCurrent(m);if(slot>=16)return true;DDJointOwner*o=&owners[slot];
 unsigned idx=j->getJntNo();if(idx>=sizeof(o->tag))return true;
 // One of twelve registered callbacks. The sentinel -1 extends beyond
 // the range. Reuse the order to recover both fields without division.
 const unsigned order=(unsigned char)o->tag[idx]; if(order>=12)return true;
 const unsigned ch=(order*11u)>>5,part=order-3*ch;
 o->visits[order]++;float*source=&m->getAnmMtx(idx)[0][0];if(ddIkReplay(slot,1+order,source,&J3DSys::mCurrentMtx[0][0]))return true;
 // Always visit the official callback/replay first. This is only the original
 // predicate, not pose/clock or matrix caching. All dynamic flags are read live.
 unsigned state153=ddIkShownAt(slot),id153=o->id;
 if(unsigned(id153-1)>=20||state153>=152)return true;
 unsigned b153=routeMask153[routeClass153[id153-1]][state153],bit153=1u<<ch;
 if(ch==3&&m==ddM1GripModel&&id153==10&&(state153==31||state153==92))b153|=8;
 if(!((b153|(b153>>4))&bit153))return true;
 auto*drv=(const uint8_t*)o->d;auto dd=(const uint8_t*)DriverData::mspDriverData;auto*rm=RaceMgr::getCurrentManager();auto*ri=(const uint8_t*)(rm?rm->mRaceInfo:nullptr);
 if(!dd||!ri||!o->hip)return true;
 uint16_t en;__builtin_memcpy(&en,dd+0x18,2);
 if(!en||ri[0]==1||dlRead(drv+0xd8)||dlRead(drv+0xe4)||dlRead(drv+0xe8))return true;
 unsigned hip153=o->hip[0x70];if(ch<2 && part==2 && (hip153&4))return true;
 // The two static nibbles are the exact empty/holding original routes.
 // Only some hand cases depend on item count. No item state is retained.
 const auto*item153=(const uint8_t*)dlRead(drv+0xb4);bool holding153=item153&&drv[0xb8];
 // Only the rail hand of an eligible rear pose may treat a deployed chain as empty.
 if(ch==3&&m==ddM1GripModel)holding153=false;
 if(!((holding153?b153>>4:b153)&bit153))return true;
 if(ch==3 && holding153 && dlRead(item153+0x7c)>16 && (int32_t)dlRead(item153+0x1ac)>1)return true;
 int target=o->ix[5+4*ch];if(target<0)return true;
 float *current=&m->getAnmMtx(idx)[0][0],*attachment=&m->getAnmMtx(target)[0][0],out[12];int ok=0;
 bool seated=ch==3&&m==ddM1GripModel&&!holding153;
 // Attachment nodes are siblings of skl_root. Apply the same
 // translation to local copies only, never to the animated wrist basis.
 float carried[12];
 if(!seated&&o->d==ddShiftOwnerM1){
   __builtin_memcpy(carried,attachment,48);
   for(int i=0;i<3;i++)carried[4*i+3]+=ddShiftM1[i];
   attachment=carried;
 }
 if(seated){
   if(!part&&!ddGripTargetM1(o,ch,current,&gripWorld[0][0]))gripWorld[0][0]=__builtin_nanf("");
   seated=__builtin_isfinite(gripWorld[0][0]);
   if(seated)attachment=&gripWorld[0][0];
 }
 if(part==2){
  ok=ddLimbEndFast(out,attachment,current);if(!ok){o->slow++;ok=ddLimbEndGeneral(out,attachment,current);}
 }else{
  DDLimbInput q;dlInputs183(q,current,attachment);__builtin_memcpy(q.lengths,o->lens,16);__builtin_memcpy(&q.hipScale,o->hip+0xa8,4);q.hipFlags=hip153;
  // Share excess extension between both segments instead of leaving
  // the entire difference at the cuff. Preserve normal bend in reach.
  if(seated&&!part){
    if(id153==10&&freeWeightM1>0.f&&!(hip153&4)){
       // The hinge double cross reverses the negated input Y.
       // Blend direction only; preserve scale and the glove matrix.
       float sq=0.f;
       for(int i=1;i<12;i+=4)sq+=q.input[i]*q.input[i];
       float len=__builtin_sqrtf(sq),v[3],mag=0.f;
       for(int i=0;i<3;i++){
          v[i]=(1.f-freeWeightM1)*q.input[4*i+1]+freeWeightM1*len*freePoleM1[i];
          mag+=v[i]*v[i];
       }
       if(mag>.00001f)for(int i=0;i<3;i++)q.input[4*i+1]=v[i]*len/__builtin_sqrtf(mag);
    }
    float span=(q.lengths[0]+q.lengths[1])*q.hipScale;
    float d2=0.f;
    for(int i=3;i<12;i+=4){float v=current[i]-attachment[i];d2+=v*v;}
    if(span>.01f&&d2>span*span){
      float ratio=__builtin_sqrtf(d2)/span;
      q.lengths[0]*=ratio;q.lengths[1]*=ratio;
    }
  }
  ok=ddLimbActor(&o->ctl[ch],ch,part,&q,out);
 }
 if(ok){dlPublish183(current,&J3DSys::mCurrentMtx[0][0],out);o->hits[order]++;ddIkSave(slot,1+order,current);}return true;
}
}
extern "C" int ddRegisterLimb(DriverModel*d,unsigned k,unsigned seat,unsigned id){
 if(!d||k>=8||seat>=2||id<1||id>20||!d->getModel()||!d->getModelData())return 0;
 auto md=d->getModelData();auto&o=owners[2*k+seat];if(o.d)return o.d==d;DDJointOwner entry={};entry.d=d;entry.k=k;entry.seat=seat;entry.id=id;entry.model=d->getModel();entry.hip=ddHipInspect(k,seat);if(!entry.hip)return 0;
 for(int i=0;i<18;i++){entry.ix[i]=md->getJointName()->getIndex(DriverLoader::mscaaJntName[i]);if(entry.ix[i]>=md->getJointNum())entry.ix[i]=-1;}
 for(unsigned n=0;n<4;n++){int j=entry.ix[DriverLoader::mscaBoneJnt[n]];if(j>=0){const auto &t=md->getJointNodePointer(j)->getTransformInfo().mTranslation;JGeometry::TVec3f v;v.set(t.x,t.y,t.z);entry.lens[n]=v.length();}}
 for(unsigned n=0;n<12;n++){int i=entry.ix[2+4*(n/3)+n%3];if(i<0)continue;auto*j=md->getJointNodePointer(i);if(!j||(j->mFunction&&j->mFunction!=dlcallback))return 0;}
 int hh=entry.ix[17];if(hh>=0){auto*j=md->getJointNodePointer(hh);if(!j||(j->mFunction&&j->mFunction!=heldTarget))return 0;}
 if(md->getJointNum()>128)return 0;__builtin_memset(entry.tag,-1,sizeof entry.tag);for(unsigned n=0;n<12;n++){int i=entry.ix[2+4*(n/3)+n%3];if(i>=0)entry.tag[i]=(signed char)n;}o=entry;if(hh>=0)md->getJointNodePointer(hh)->setCallBack(heldTarget);for(unsigned n=0;n<12;n++){int i=entry.ix[2+4*(n/3)+n%3];if(i>=0)md->getJointNodePointer(i)->setCallBack(dlcallback);}return 1;
}
extern "C" unsigned ddLimbCount(unsigned k,unsigned seat,unsigned part){if(k>=8||seat>=2||part>=25)return 0;auto&o=owners[2*k+seat];return part==24?o.slow:part<12?o.visits[part]:o.hits[part-12];}

extern "C" int ddLimbReady(DriverModel*d){auto*md=d->getModelData();int hh=md->getJointName()->getIndex(DriverLoader::mscaaJntName[17]);if(hh>=0){if(hh>=md->getJointNum())return 0;auto*j=md->getJointNodePointer(hh);if(!j||(j->mFunction&&j->mFunction!=heldTarget))return 0;}if(md->getJointNum()>128)return 0;for(int n=0;n<12;n++){int k=md->getJointName()->getIndex(DriverLoader::mscaaJntName[2+4*(n/3)+n%3]);if(k<0)continue;if(k>=md->getJointNum())return 0;auto*j=md->getJointNodePointer(k);if(!j||(j->mFunction&&j->mFunction!=dlcallback))return 0;}return 1;}
extern "C" void ddReleaseLimb(unsigned i,int unbind){if(i>=16)return;auto&o=owners[i];if(!o.d)return;if(unbind&&o.ix[17]>=0){auto*j=o.model->getModelData()->getJointNodePointer(o.ix[17]);if(j&&j->mFunction==heldTarget)j->setCallBack(nullptr);}if(unbind)for(unsigned n=0;n<12;n++){int k=o.ix[2+4*(n/3)+n%3];if(k>=0){auto*j=o.model->getModelData()->getJointNodePointer(k);if(j&&j->mFunction==dlcallback)j->setCallBack(nullptr);}}o=DDJointOwner{};}
extern "C" void ddResetChainSlot(unsigned i){if(i<16)__builtin_memset(owners[i].ctl,0,sizeof owners[i].ctl);}
