extern "C" int ddIkShownAt(unsigned);
/* Diagnostic integration for native J3D::face callback. Uses actual PAL
 * semantic stage, exact kart manager frame and other loader positions.
 * Never reads a pose from a trace in production code. Fail closed on
 * unowned joint, incomplete roster or unsupported race/driver mode. */
#include "Kawano/driver.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartLoader.h"
#include "Sato/GeographyObjMgr.h"
#include "JSystem/J3D/J3DJoint.h"
#include "JSystem/J3D/J3DSys.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <stdint.h>
#include <string.h>
extern "C"{
struct NConf{uint32_t k,s,count,originalFlag,mode,id;};
struct NActor{uint8_t body[280],ages[8];NConf conf;uint32_t valid;};
struct NInput{float face[12],root[12],loader[12],tire;uint32_t words[3],front,rear,which,reverse,flag,rule;};
struct NWorld{uint32_t managerFrame,num;float xyz[8][3];};
int ddNeckWorldTick(NActor*,const uint8_t*,const NInput*,float*,const NWorld*);
int ddNeckActorInit(NActor*,const NConf*);
int ddNeckWorldReset(NActor*,unsigned);
int ddRaceHeadMode(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
}
extern "C" unsigned ddIkCurrent(J3DModel*);extern "C" int ddIkReplay(unsigned,unsigned,float*,float*);extern "C" void ddIkSave(unsigned,unsigned,const float*);
extern "C" int ddRearGazeM1(DriverModel*,unsigned);
extern "C" DriverModel *ddRearTurningM1;
extern "C" void ddReturnPointM1(DriverModel*,J3DModel*,float*,unsigned);
namespace{
// Store orientation in the kart frame, never the previous world position.
struct ViewM1 { DriverModel* owner; unsigned stamp,age; bool active,settled,locked; Quaternion q; };
static ViewM1 viewsM1[2];
static bool rearAxesM1(J3DModel *m,float (&axes)[3][3]){
    auto &raw=m->getBaseTRMtx();
    for(int j=0;j<3;j++){
        float n=0.f;
        for(int i=0;i<3;i++)n+=raw[i][j]*raw[i][j];
        if(!(n>.00001f))return false;
        float inv=__builtin_fabsf(n-1.f)<.00001f?1.f:1.f/__builtin_sqrtf(n);
        for(int i=0;i<3;i++)axes[i][j]=raw[i][j]*inv;
    }
    return true;
}
static bool turnM1(DriverModel*d,J3DModel*m,unsigned slot,unsigned frame,float*face,bool active,bool rear=false){
 auto &v=viewsM1[slot&1];float base[3][3];
 if(!rearAxesM1(m,base)){v.owner=nullptr;return false;}
 bool continuous=v.owner==d&&frame-v.stamp==1;
 if(!continuous||active!=v.active){v.age=0;v.settled=false;}
 if(!continuous||!rear)v.locked=false;
 v.owner=d;v.stamp=frame;v.active=active;
 float a[3][3],len[3];
 for(int j=0;j<3;j++){
   float n=0.f;
   for(int i=0;i<3;i++)n+=face[4*i+j]*face[4*i+j];
   if(!(n>.00001f)){v.owner=nullptr;return false;}
   len[j]=__builtin_sqrtf(n);
   for(int i=0;i<3;i++){
     float p=0.f;
     for(int k=0;k<3;k++)p+=base[k][i]*face[4*k+j];
     a[i][j]=p/len[j];
   }
 }
 // Extract the largest quaternion component for stability near 180 degrees.
 float q[4],trace=a[0][0]+a[1][1]+a[2][2];
 if(trace>0.f){
   q[3]=1.f+trace;
   for(int i=0;i<3;i++)q[i]=a[(i+2)%3][(i+1)%3]-a[(i+1)%3][(i+2)%3];
 }else{
   int i=a[0][0]>a[1][1]?0:1;if(a[2][2]>a[i][i])i=2;
   int j=(i+1)%3,k=(i+2)%3;
   q[i]=1.f+2.f*a[i][i]-trace;
   q[j]=a[i][j]+a[j][i];q[k]=a[i][k]+a[k][i];q[3]=a[k][j]-a[j][k];
 }
 auto normalize=[](float*p){
   float n=0.f;for(int i=0;i<4;i++)n+=p[i]*p[i];
   float s=1.f/__builtin_sqrtf(n);for(int i=0;i<4;i++)p[i]*=s;
 };
 normalize(q);
 if(!continuous||(!active&&v.settled)||v.locked){
   v.q={q[0],q[1],q[2],q[3]};v.settled=!active;
   return !active||v.locked;
 }
 float prev[]={v.q.x,v.q.y,v.q.z,v.q.w},dot=0.f;
 for(int i=0;i<4;i++)dot+=prev[i]*q[i];
 if(dot<0.f){dot=-dot;for(float &c:q)c=-c;}
 if(v.age<12)++v.age;
 float t=float(v.age)/(active?7.f:12.f);if(t>1.f)t=1.f;
 t=t*t*(3.f-2.f*t);
 // Cap the half-angle of the shortest-arc blend; soften the last few degrees.
 float sine=__builtin_sqrtf(dot<1.f?1.f-dot*dot:0.f);
 float limit=.167f/(sine+.167f*(1.f-dot)+.00001f);
 if(t>limit)t=limit;
 if(active&&sine>.04f&&t>.64f)t=.64f;
 if(!active&&v.age<5&&dot<.7f)t*=.12f;
 if(t>=1.f){
   v.q={q[0],q[1],q[2],q[3]};v.settled=true;v.locked=rear;return true;
 }
 for(int i=0;i<4;i++)q[i]=prev[i]+t*(q[i]-prev[i]);
 normalize(q);v.q={q[0],q[1],q[2],q[3]};
 for(int i=0;i<3;i++){
   int j=(i+1)%3,k=(i+2)%3;
   a[i][i]=1.f-2.f*(q[j]*q[j]+q[k]*q[k]);
   a[j][k]=2.f*(q[j]*q[k]-q[i]*q[3]);a[k][j]=2.f*(q[j]*q[k]+q[i]*q[3]);
 }
 for(int i=0;i<3;i++)for(int j=0;j<3;j++){
   float x=0.f;for(int k=0;k<3;k++)x+=base[i][k]*a[k][j];
   face[4*i+j]=x*len[j];
 }
 return false;
}
// face_1 uses local X for sight and local Y for down. Preserve the
// animation's translation, roll and individual column lengths.
// Only smooth the bank, so the line of sight stays exactly rearward.
// A finite window returns to zero even after a sustained turn.
static float bankM1(J3DModel*m,unsigned frame,float target){
 static J3DModel* owner;
 static unsigned tick;
 static float taps[5],value;
 if(owner!=m||frame-tick>1){
    owner=m;
    for(float &v:taps)v=target;
    value=target;
 }else if(frame!=tick){
    for(int i=4;i>0;--i)taps[i]=taps[i-1];
    taps[0]=target;
    float goal=(taps[0]+2.f*taps[1]+3.f*taps[2]+2.f*taps[3]+taps[4])/9.f;
    float delta=goal-value;
    value+=delta<-.052f?-.052f:delta>.052f?.052f:delta;
 }
 tick=frame;
 return value;
}
static bool gazeM1(J3DModel*m,float*face,int mode,int torso,unsigned tick){
 float base[3][3];
 if(!rearAxesM1(m,base))return false;
 float x[3],y[3],z[3],len[3]={};
 for(int j=0;j<3;j++){
   for(int i=0;i<3;i++)len[j]+=face[4*i+j]*face[4*i+j];
   if(!(len[j]>.00001f))return false;
   len[j]=__builtin_sqrtf(len[j]);
 }
 float dot=0.f;
 for(int i=0;i<3;i++)dot-=face[4*i]*base[i][2]/len[0];
 float t=mode==2?1.f:(dot+.50f)*.95f;
 if(t<=0.f)return false;
 if(t>1.f)t=1.f;
 t=t*t*(3.f-2.f*t);
 float norm=0.f;
 for(int i=0;i<3;i++){
   x[i]=(1.f-t)*face[i*4]/len[0]-t*base[i][2];
   norm+=x[i]*x[i];
 }
 if(norm<.00001f)return false;
 float inv=1.f/__builtin_sqrtf(norm),proj=0.f;
 for(int i=0;i<3;i++){x[i]*=inv;proj+=x[i]*face[i*4+1];}
 norm=0.f;
 for(int i=0;i<3;i++){y[i]=face[4*i+1]-proj*x[i];norm+=y[i]*y[i];}
 if(torso>=0&&mode==2){
   // Keep the authored roll while banked. Fade it out with the current
   // hip-to-neck slope, not the steering command or a previous frame.
   auto &hip=m->getAnmMtx(torso);
   float side=0.f,up=0.f,roll=0.f,down=0.f;
   for(int i=0;i<3;i++){
      float d=face[i*4+3]-hip[i][3];
      side+=d*base[i][0];up+=d*base[i][1];
      roll+=y[i]*base[i][0];down-=y[i]*base[i][1];
   }
   float slope=up>.001f?__builtin_fabsf(side)/up:0.f;
   float w=(slope-.055f)/.14f;
   w=w<0.f?0.f:w>1.f?1.f:w;
   w=w*w*(3.f-2.f*w);
   float lean=down>.0001f?roll/down:0.f;
   lean=bankM1(m,tick,w*(lean<-.42f?-.42f:lean>.42f?.42f:lean));
   norm=0.f;
   for(int i=0;i<3;i++){
      y[i]=lean*base[i][0]-base[i][1];
      norm+=y[i]*y[i];
   }
 }
 if(norm<.00001f){
   for(int i=0;i<3;i++)y[i]=-base[i][1];
 }else{
   inv=1.f/__builtin_sqrtf(norm);
   for(int i=0;i<3;i++)y[i]*=inv;
 }
 for(int i=0;i<3;i++){
   int j=(i+1)%3,k=(i+2)%3;
   z[i]=x[j]*y[k]-x[k]*y[j];
   face[4*i]=x[i]*len[0];face[4*i+1]=y[i]*len[1];face[4*i+2]=z[i]*len[2];
 }
 return mode==2;
}

struct NBind{DriverModel*d;J3DModel*m;const uint8_t*body,*ik;NActor actor;unsigned seat,k,id,visits,hit;int j,root;};
NBind nb[16];uint32_t n32(const void*p){uint32_t x;__builtin_memcpy(&x,p,4);return x;}

// Head186. All five transfers use separate stack temporaries. VFP moves
// preserve the exact bits and do not enter the floating-point datapath.
static inline __attribute__((always_inline)) void headMove186(void* d,const void* s){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
 if(!(((uintptr_t)d|(uintptr_t)s)&3u)){
   asm volatile("vldmia %0,{s0-s11}\n\tvstmia %1,{s0-s11}"::"r"(s),"r"(d):
     "memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11");
   return;
 }
#endif
 __builtin_memcpy(d,s,48);
}
bool njoint(J3DJoint*j,int phase){if(phase)return true;auto*m=j3dSys._38;if(!m)return true;unsigned slot=ddIkCurrent(m);if(slot>=16)return true;NBind*o=&nb[slot];if(!o||m->getModelData()->getJointNodePointer(o->j)!=j)return true;++o->visits;float*source=&m->getAnmMtx(o->j)[0][0];if(ddIkReplay(slot,13,source,&J3DSys::mCurrentMtx[0][0]))return true;
 if(ddRearTurningM1==o->d)ddRearTurningM1=nullptr;
 auto*d=(const uint8_t*)o->d;auto*rm=RaceMgr::getCurrentManager();auto*dd=(const uint8_t*)DriverData::mspDriverData;auto*geo=GeographyObjManager::getGeographyObjManager();
 if(!rm||!rm->mRaceInfo||!dd||!geo)return true;
 // ddIkEnter admits only the player's rear passenger here in battle.
 bool race272=rm->isRaceModeGp()||rm->isRaceModeTA();
 if(!race272&&(o->k||rm->getKartNumber()!=4))return true;
 auto*ri=(const uint8_t*)rm->mRaceInfo;uint16_t enable;__builtin_memcpy(&enable,dd+0x18,2);const unsigned shown=(unsigned)ddIkShownAt(slot);int flag=ddRaceHeadMode(o->id,shown,enable,phase,n32(d+0xd8),n32(d+0xe4),n32(d+0xe8),ri[0],n32(d+0xdc));if(flag<0)return true;
 if(!o->k){
   ddReturnPointM1(o->d,m,source,rm->getRaceFrame());
   int mode=ddRearGazeM1(o->d,shown);
   if(mode){
      bool rear=gazeM1(m,source,mode,o->id==10?o->root:-1,rm->getRaceFrame());
      turnM1(o->d,m,slot,rm->getRaceFrame(),source,true,rear);
      ddRearTurningM1=o->d;
      headMove186(J3DSys::mCurrentMtx,source);
      ddIkSave(slot,13,source);
      return true;
   }
 }
 if(!race272)return true;
 // ddNeckWorldTick uses exactly [0,num). All of NInput is
 // assigned below, with the loader selected from a checked roster.
 static_assert(sizeof(NWorld)==104 && sizeof(NInput)==184);
 NWorld w;w.managerFrame=rm->getRaceFrame();w.num=rm->getKartNumber();if(w.num<1||w.num>8||o->k>=w.num)return true;
 NInput s;const uint8_t* self186=nullptr;for(unsigned i=0;i<w.num;i++){auto*l=(const uint8_t*)rm->getKartLoader(i);if(!l)return true;for(int y=0;y<3;y++)__builtin_memcpy(w.xyz[i]+y,l+0x4c+16*y,4);if(i==o->k)self186=l;} if(!self186)return true;headMove186(s.loader,self186+0x40);
 auto*b=o->body;auto*f=(const uint8_t*)n32(b+0x18),*r=(const uint8_t*)n32(b+0x1c);if(!f||!r)return true;s.front=f==d?shown:n32(f+0xa8);s.rear=r==d?shown:n32(r+0xa8);s.which=b[0x5b2];s.reverse=b[0x5c3];__builtin_memcpy(&s.tire,b+0x478,4);s.words[0]=n32(b+0x574);s.words[1]=n32(b+0x570);s.words[2]=n32(b+0x578);s.flag=flag;s.rule=geo->isEscapeBattle();
 float*in=&m->getAnmMtx(o->j)[0][0];headMove186(s.face,in);headMove186(s.root,m->getAnmMtx(o->root));float result[12];if(ddNeckWorldTick(&o->actor,o->ik,&s,result,&w)){if(!o->k)turnM1(o->d,m,slot,rm->getRaceFrame(),result,false);
 headMove186(in,result);headMove186(J3DSys::mCurrentMtx,result);++o->hit;ddIkSave(slot,13,in);}return true;
}}
extern "C" int ddRegisterNeck(DriverModel*d,const uint8_t*body,const uint8_t*ik,unsigned k,unsigned seat,unsigned id){
 if(!d||!body||!ik||k>=8||seat>=2||!id||id>20||!d->getModel()||!d->getModelData())return 0;
 auto&o=nb[2*k+seat];if(o.d)return o.d==d;auto*rm=RaceMgr::getCurrentManager();if(!rm||!rm->mRaceInfo)return 0;auto*md=d->getModelData();int j=md->getJointName()->getIndex("face_1"),root=md->getJointName()->getIndex("skl_root");if(j<0||j>=md->getJointNum()||root<0||root>=md->getJointNum())return 0;
 auto*f=md->getJointNodePointer(j);if(!f||(f->mFunction&&f->mFunction!=njoint))return 0;NConf c={k,seat,(unsigned)rm->getKartNumber(),((const uint8_t*)d)[0x98],(unsigned)rm->getRaceMode(),id};if(!ddNeckActorInit(&o.actor,&c))return 0;o.d=d;o.m=d->getModel();o.k=k;o.seat=seat;o.id=id;o.j=j;o.root=root;o.body=body;o.ik=ik;f->setCallBack(njoint);return 1;
}
extern "C" void *ddNeckNativeInspect(unsigned k,unsigned seat){return k<8&&seat<2&&nb[2*k+seat].d?&nb[2*k+seat].actor:nullptr;}
extern "C" unsigned ddNeckVisit(unsigned k,unsigned seat,int active){return k<8&&seat<2?(active?nb[2*k+seat].hit:nb[2*k+seat].visits):0;}

extern "C" int ddHeadReady(DriverModel*d){auto*md=d->getModelData();int k=md->getJointName()->getIndex("face_1");if(k<0||k>=md->getJointNum())return 0;auto*j=md->getJointNodePointer(k);return j&&(!j->mFunction||j->mFunction==njoint);}
extern "C" void ddReleaseHead(unsigned i,int unbind){if(i>=16)return;auto&o=nb[i];if(!o.d)return;if(unbind){auto*j=o.m->getModelData()->getJointNodePointer(o.j);if(j&&j->mFunction==njoint)j->setCallBack(nullptr);}o=NBind{};}
extern "C" void ddResetHeadSlot(unsigned i,unsigned mode){if(i<16&&nb[i].d)ddNeckWorldReset(&nb[i].actor,mode);}
