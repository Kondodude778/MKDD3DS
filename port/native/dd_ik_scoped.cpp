#include "Kaneshige/KartInfo.h"
/* Source stage — ordinary GP/TT single-player racing, main LOD only.
 * No animation/mesh calculation, draw or extra frame scheduling here.
 * One scoped owner for existing recursive J3D walk; callback ownership is
 * never inferred by casting an arbitrary model's user area. */
#include "Kawano/driver.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/J3D/J3DJoint.h"
#include "JSystem/J3D/J3DModel.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <stdint.h>
#include <string.h>
extern "C"{
int ddRegisterHip(DriverModel*,void*,void*,const uint8_t*,unsigned,unsigned,unsigned);
int ddRegisterLimb(DriverModel*,unsigned,unsigned,unsigned);
int ddRegisterNeck(DriverModel*,const uint8_t*,const uint8_t*,unsigned,unsigned,unsigned);
int ddHipReady(DriverModel*);int ddLimbReady(DriverModel*);int ddHeadReady(DriverModel*);
void ddReleaseHip(unsigned,int);void ddReleaseLimb(unsigned,int);void ddReleaseHead(unsigned,int);
void ddResetHipSlot(unsigned);void ddResetHeadSlot(unsigned,unsigned);void ddResetChainSlot(unsigned);
}
namespace {
struct Owner{DriverModel*d;J3DModel*m;J3DModelData*data;unsigned frame;bool started;};
Owner own[16];unsigned active=16;
struct Cache{float before[12],after[12];};
// Keep all per-joint flags together so a new frame invalidates the whole
// seat in one fixed-size clear, including on an unsampled hidden pose.
struct Repeat170{Cache joint[17];bool valid[17];};
Repeat170 repeat[16];int displayed[16];bool repeated[16];
}
extern "C" unsigned ddIkCurrent(J3DModel*m){
 return active<16&&own[active].m==m&&own[active].d&&(uint32_t)own[active].d==m->getUserArea()?active:16;
}
// ddSnapshot167: record and replay exactly the same twelve words.
// VFP load/store multiple transfers bits, including NaNs and signed zero.
static inline __attribute__((always_inline)) void ddSnapshot167(float* dst,const float* src){
#if defined(__arm__) && defined(__VFP_FP__)
 if(!((uintptr_t(dst)|uintptr_t(src))&3u)){
  __asm__ volatile("vldmia %0,{s0-s11}\n\tvstmia %1,{s0-s11}"
      : : "r"(src),"r"(dst) : "memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11");
  return;
 }
#endif
 __builtin_memcpy(dst,src,48);
}
extern "C" int ddIkReplay(unsigned slot,unsigned joint,float*matrix,float*recursive){
 if(slot>=16||joint>=17)return 1;
 auto&row=repeat[slot];auto&v=row.joint[joint];
 if(!repeated[slot]){ddSnapshot167(v.before,matrix);row.valid[joint]=false;return 0;}
 if(row.valid[joint]&&!__builtin_memcmp(v.before,matrix,48)){
  ddSnapshot167(matrix,v.after);ddSnapshot167(recursive,v.after);
 }
 return 1; // never advance temporal state twice during one manager frame.
}
extern "C" void ddIkSave(unsigned slot,unsigned joint,const float*output){
 if(slot<16&&joint<17&&!repeated[slot]){auto&row=repeat[slot];auto&v=row.joint[joint];ddSnapshot167(v.after,output);row.valid[joint]=true;}
}
extern "C" void ddIkLeave(unsigned prev){active=prev;}
extern "C" bool ddBattleGrip272(DriverModel*,void*);
extern "C" unsigned ddIkEnter(DriverModel*d,void*ldr,void*body,const uint8_t*ik,unsigned k,unsigned seat,unsigned ix,unsigned frame){
 unsigned prev=active;active=16;if(!d||!ldr||!body||!ik||k>=8||seat>1||ix>=20||!d->getModel()||!d->getModelData())return prev;
 auto*rm=RaceMgr::getCurrentManager();if(!rm||!rm->mRaceInfo||(!rm->isRaceModeGp()&&!rm->isRaceModeTA()&&
    !(k==0 && rm->getKartNumber()==4 && rm->getCameraNumber()==1 &&
      rm->getKartLoader(0)==ldr && ddBattleGrip272(d,body)))||
 *(int*)((uint8_t*)d+0x9c))return prev;
 if(rm->isRaceModeTA()){
  if(k!=0 || rm->getKartNumber()<1 || rm->getKartLoader(k)!=ldr)return prev;
  auto *kart=rm->getKartInfo(k);
  if(!kart||!kart->isRealPlayerKart())return prev;
 }else if(((uint8_t*)d)[0x98])return prev;
 unsigned idx=2*k+seat;auto&o=own[idx];
 if(!o.d){
  if(!ddHipReady(d)||!ddLimbReady(d)||!ddHeadReady(d))return prev;
  if(!ddRegisterHip(d,ldr,body,ik,k,seat,ix)||!ddRegisterLimb(d,k,seat,ix+1)||!ddRegisterNeck(d,(const uint8_t*)body,ik,k,seat,ix+1)){
   // No active owner published on failure. Revert only ours; sharing tracked
   // at setup/teardown, never scanned inside a joint.
   bool last=true;for(auto&other:own)if(other.d&&other.data==d->getModelData())last=false;
   ddReleaseHead(idx,last);ddReleaseLimb(idx,last);ddReleaseHip(idx,last);return prev;
  }
  o.d=d;o.m=d->getModel();o.data=d->getModelData();o.started=false;
 }
 if(o.d!=d||o.m!=d->getModel())return prev;
 repeated[idx]=o.started&&o.frame==frame;if(!repeated[idx]){__builtin_memset(repeat[idx].valid,0,sizeof(repeat[idx].valid));}
 o.started=true;o.frame=frame;active=idx;return prev;
}
extern "C" void ddIkReset(DriverModel*d,unsigned idx,unsigned mode){
 if(idx>=16||own[idx].d!=d)return;
 ddResetHipSlot(idx);ddResetHeadSlot(idx,mode);ddResetChainSlot(idx);own[idx].started=false;__builtin_memset(repeat[idx].valid,0,sizeof(repeat[idx].valid));
}
extern "C" void ddIkRelease(DriverModel*d,unsigned idx){
 if(idx>=16||own[idx].d!=d)return;auto&o=own[idx];bool last=true;
 for(unsigned j=0;j<16;j++)if(idx!=j&&own[j].d&&own[j].data==o.data)last=false;
 ddReleaseHead(idx,last);ddReleaseLimb(idx,last);ddReleaseHip(idx,last);o=Owner{};if(active==idx)active=16;
}
// The RaceApp arena may be discarded without invoking ~DriverModel.
// Release while joint data and the drag nodes still belong to the live heap.
// The normal release path keeps shared joint callbacks until the last owner.
extern "C" void ddIkEndRace138(){
    active=16;
    for(unsigned i=0;i<16;++i){
        if(own[i].d)ddIkRelease(own[i].d,i);
        displayed[i]=0;
        repeated[i]=false;
        __builtin_memset(repeat[i].valid,0,sizeof(repeat[i].valid));
    }
}
extern "C" int ddIkIsRepeat(unsigned slot){return slot<16&&repeated[slot];}

/* Normal-only controller: actual solver never dereferences chain/ground in
 * the admitted path. No per-driver heap allocation or leaked object. The
 * public game never receives a fabricated skeleton or pointer. */
#include "Sato/stMath.h"
#include "dolphin/mtx.h"
#include <stdint.h>
#include <string.h>
extern "C" void ddNormalHipReset(uint8_t*h){
 memset(h+0xbc,0,13*4);h[0x70]=0;memset(h+0x74,0,4);float*m=(float*)(h+0x78);PSMTXIdentity((MtxPtr)m);float*v=(float*)(h+0xa8);v[0]=v[1]=v[2]=1.f;
}
extern "C" int ddHipNormalInit(uint8_t*h,int kart,int seat,const uint8_t*param){
 if(!h||!param||(unsigned)kart>=8||(unsigned)seat>1||!param[0x58])return 0;
 memset(h,0,0xf0);PSMTXIdentity((MtxPtr)(h+4));*(int*)(h+0x34)=kart;h[0x38]=seat;memcpy(h+0x3c,&param,4);
 Mtx x,y;stMTXRotDeg(x,'X',-90.f);stMTXRotDeg(y,'Y',-90.f);PSMTXConcat(y,x,(MtxPtr)(h+0x40));ddNormalHipReset(h);return 1;
}

extern "C" void ddIkShown(DriverModel*d,int state){if(active<16&&own[active].d==d)displayed[active]=state;}
extern "C" int ddIkShownAt(unsigned k){return k<16?displayed[k]:-1;}
