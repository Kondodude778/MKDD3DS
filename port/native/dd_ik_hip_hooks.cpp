extern "C" int ddIkShownAt(unsigned);
extern "C" int ddHipOrdinaryMode(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
/* Experimental, explicitly registered real J3D callback for the validated
 * normal-race hip branch. Do not silently take over an existing callback or
 * extrapolate unsupported damage, rescue, ghost, or switch poses. */
#include "Kawano/driver.h"
#include "Sato/StringObj.h"
#include "Kawano/driverMgr.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Sato/stMath.h"
#include "JSystem/J3D/J3DJoint.h"
#include "JSystem/J3D/J3DSys.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include "Kaneshige/RaceMgr.h"
#include <stdint.h>
#include <string.h>
typedef struct{float matrix[12],loader[12],velocity[3]; uint32_t words[5],kart,seat,index,which;} Inputs;
extern "C" int ddHipNormalInit(uint8_t*,int,int,const uint8_t*);
extern "C" int ddNativeHipStep(uint8_t*,const uint8_t*,const Inputs*);
extern "C" void ddIKJointScale(float*,const float*);
extern "C" void ddHipCaptureNative(uint8_t*h,const float*m){
 float scaled[12];ddIKJointScale(scaled,m);__builtin_memcpy(h+0x78,scaled,48);
 for(unsigned i=0;i<3;++i)__builtin_memcpy(h+0xa8+4*i,scaled+5*i,4);
}
extern "C" unsigned ddIkCurrent(J3DModel*);extern "C" int ddIkReplay(unsigned,unsigned,float*,float*);extern "C" void ddIkSave(unsigned,unsigned,const float*);
extern "C" void ddNormalHipReset(uint8_t*);extern "C" int ddIkIsRepeat(unsigned);
extern "C" bool ddDriftReturnM1(DriverModel*,unsigned,float*);
namespace {
struct DragInputs{float contact[3],velocity[3],velocityScale,basis[12];};
 struct DragGeometry{float input[12],basis[12];unsigned selector;};
 extern "C" int ddDragAdvance(ExStringNodeManager*,uint8_t*,const uint8_t*,const DragInputs*);
 extern "C" int ddDragHip(ExStringNodeManager*,uint8_t*,const uint8_t*,const DragGeometry*);
 extern "C" int ddDragFoot(ExStringNodeManager*,uint8_t*,const uint8_t*,const DragGeometry*,float*);
 struct Reg{ExStringNodeManager*nodes;int foot[2],hands[2];DriverModel*d;J3DModel*model;uint8_t*loader,*body;const uint8_t*ikp;unsigned k,j,index,joint;uint8_t h[0xf0] __attribute__((aligned(8)));};Reg rr[16];
uint32_t dw(const void*p){uint32_t n;__builtin_memcpy(&n,p,4);return n;}
unsigned calls,applied[2],playerSolves143[2];
static bool ddFootRoute(unsigned st,unsigned id,int side){if(st>=152||id<1||id>20||(unsigned)side>=2)return false;
 static const unsigned char type[]={0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,3,3,4,4,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,2,2,1,1,1,0,1,0,1,0,0,0,0,3,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
 static const unsigned masks[][2]={{0u,0u},{1048575u,1048575u},{1048063u,1048063u},{1048575u,1045491u},{1045491u,1048575u}};return (masks[type[st]][side]>>(id-1))&1;}

static bool footCB(J3DJoint*joint,int phase){
 if(phase)return true;auto*m=j3dSys._38;if(!m)return true;unsigned slot=ddIkCurrent(m);if(slot>=16)return true;
 auto&r=rr[slot];if(!r.d||!(r.h[0x70]&4))return true;unsigned j=joint->getJntNo();int side=j==unsigned(r.foot[0])?0:j==unsigned(r.foot[1])?1:-1;if(side<0)return true;
 auto*d=(const uint8_t*)r.d;auto*dd=(const uint8_t*)DriverData::mspDriverData;auto*rm=RaceMgr::getCurrentManager();auto*ri=(const uint8_t*)(rm?rm->mRaceInfo:nullptr);
 uint16_t e=0;if(dd)__builtin_memcpy(&e,dd+0x18,2);
 if(!e||!ri||ri[0]==1||dw(d+0xd8)||dw(d+0xe4)||dw(d+0xe8)||!ddFootRoute(ddIkShownAt(slot),r.index+1,side))return true;
 float*mat=&m->getAnmMtx(j)[0][0];if(ddIkReplay(slot,15+side,mat,&J3DSys::mCurrentMtx[0][0]))return true;
 if(!r.nodes){if(r.ikp[0x58]!=6)return true;r.nodes=new ExStringNodeManager(6,20.f,false,true,4);if(!r.nodes)return true;for(int i=0;i<3;i++)r.nodes->_34[i]._30=0;}
 if(!side){
  if(r.hands[0]<0||r.hands[1]<0)return true;
  DragInputs in={};const auto&l=m->getAnmMtx(r.hands[0]);const auto&h=m->getAnmMtx(r.hands[1]);
  for(int y=0;y<3;y++)in.contact[y]=(l[y][3]+h[y][3])*.5f;
  __builtin_memcpy(in.velocity,r.body+0x260,12);__builtin_memcpy(&in.velocityScale,r.body+0x470,4);__builtin_memcpy(in.basis,r.loader+0x40,48);
  if(!ddDragAdvance(r.nodes,r.h,r.ikp,&in))return true;
 }
 DragGeometry q;__builtin_memcpy(q.input,mat,48);__builtin_memcpy(q.basis,r.loader+0x40,48);q.selector=side;float result[12];if(ddDragFoot(r.nodes,r.h,r.ikp,&q,result)){
  __builtin_memcpy(mat,result,48);__builtin_memcpy(J3DSys::mCurrentMtx,result,48);ddIkSave(slot,15+side,mat);
 }return true;
}

bool callback(J3DJoint *joint,int stage){
 J3DModel *model=j3dSys._38;if(!model)return true;unsigned slot=ddIkCurrent(model);if(slot>=16)return true;Reg*r=&rr[slot];
 if(!r||joint!=model->getModelData()->getJointNodePointer(r->joint))return true;
 auto &mx=model->getAnmMtx(r->joint);float *m=&mx[0][0];if(!stage && ddIkReplay(slot,0,m,&J3DSys::mCurrentMtx[0][0]))return true;
 if(stage&&ddIkIsRepeat(slot))return true;
 if(!stage&&!r->k&&ddDriftReturnM1(r->d,ddIkShownAt(slot),m)){
   __builtin_memcpy(J3DSys::mCurrentMtx,m,48);
   ddIkSave(slot,0,m);
 }
 ddHipCaptureNative(r->h,m);
 ++calls;if(stage)return true;
 uint8_t *d=(uint8_t*)r->d,*b=r->body;auto race=RaceMgr::getCurrentManager();const auto*ri=(const uint8_t*)(race?race->mRaceInfo:nullptr);
 const uint8_t*dd=(const uint8_t*)DriverData::mspDriverData;uint16_t en=0;if(dd)__builtin_memcpy(&en,dd+0x18,2);
 if(!ri)return true;int branch=ddHipOrdinaryMode(r->index+1,ddIkShownAt(slot),en,stage,ri[0],dw(d+0xd8),dw(d+0xe4),dw(d+0xe8),r->h[0x70]);
 if(branch==2){if(!r->nodes)return true;DragGeometry q;__builtin_memcpy(q.input,m,48);__builtin_memcpy(q.basis,r->loader+0x40,48);q.selector=r->index+1;
  if(ddDragHip(r->nodes,r->h,r->ikp,&q)){__builtin_memcpy(m,r->h+4,48);__builtin_memcpy(J3DSys::mCurrentMtx,m,48);ddIkSave(slot,0,m);}return true;}
 if(branch!=1)return true;
 Inputs in={};__builtin_memcpy(in.matrix,m,48);__builtin_memcpy(in.loader,r->loader+0x40,48);__builtin_memcpy(in.velocity,b+0x260,12);
 unsigned ofs[5]={0x444,0x470,0x574,0x570,0x578};for(int i=0;i<5;i++)in.words[i]=dw(b+ofs[i]);
 in.kart=r->k;in.seat=r->j;in.index=r->index;in.which=b[0x5b2];
 if(ddNativeHipStep(r->h,r->ikp,&in)){__builtin_memcpy(m,r->h+4,48);__builtin_memcpy(J3DSys::mCurrentMtx,m,48);ddIkSave(slot,0,m);applied[r->j]++;if(!r->k)++playerSolves143[r->j];}
 return true;
}
}
extern "C" int ddRegisterHip(DriverModel*d,void*loader,void*body,const uint8_t*ikp,unsigned k,unsigned seat,unsigned ix){
 if(!d||!loader||!body||!ikp||k>=8||seat>1||ix>=20||!d->getModel()||!d->getModelData())return 0;
 auto md=d->getModelData();auto j=md->getJointName()->getIndex("skl_root");if(j<0||j>=md->getJointNum())return 0;
 auto joint=md->getJointNodePointer(j);if(!joint||(joint->mFunction&&joint->mFunction!=callback))return 0;
 Reg&r=rr[k*2+seat];if(r.d)return r.d==d;
 if(!ddHipNormalInit(r.h,k,seat,ikp))return 0;
 r.d=d;r.model=d->getModel();r.loader=(uint8_t*)loader;r.body=(uint8_t*)body;r.ikp=ikp;r.k=k;r.j=seat;r.index=ix;r.joint=j;for(unsigned a=0;a<2;a++){r.foot[a]=md->getJointName()->getIndex(DriverLoader::mscaaJntName[5+a*4]);r.hands[a]=md->getJointName()->getIndex(DriverLoader::mscaaJntName[13+a*4]);if(r.foot[a]>=0&&r.foot[a]<md->getJointNum())md->getJointNodePointer(r.foot[a])->setCallBack(footCB);}
 joint->setCallBack(callback);return 1;
}
extern "C" unsigned ddHipCount143(unsigned seat){return seat<2?playerSolves143[seat]:0;}
extern "C" unsigned ddHipObserved(unsigned index){return !index?calls:index<=2?applied[index-1]:0;}
extern "C" uint8_t*ddHipInspect(unsigned k,unsigned seat){return k<8&&seat<2&&rr[2*k+seat].d?rr[2*k+seat].h:nullptr;}

extern "C" int ddHipReady(DriverModel*d){
 auto*md=d->getModelData();int k=md->getJointName()->getIndex("skl_root");if(k<0||k>=md->getJointNum())return 0;for(unsigned a=0;a<2;a++){int n=md->getJointName()->getIndex(DriverLoader::mscaaJntName[5+4*a]);if(n<0)continue;if(n>=md->getJointNum())return 0;auto*f=md->getJointNodePointer(n);if(!f||(f->mFunction&&f->mFunction!=footCB))return 0;}
 auto*j=md->getJointNodePointer(k);return j&&(!j->mFunction||j->mFunction==callback);
}
extern "C" void ddReleaseHip(unsigned i,int unbind){if(i>=16)return;auto&r=rr[i];if(!r.d)return;if(r.nodes){delete r.nodes->mCrsGround;r.nodes->mCrsGround=nullptr;delete r.nodes;r.nodes=nullptr;}if(unbind){auto*md=r.model->getModelData();for(int f:r.foot)if(f>=0&&f<md->getJointNum()){auto*j=md->getJointNodePointer(f);if(j&&j->mFunction==footCB)j->setCallBack(nullptr);}auto*j=md->getJointNodePointer(r.joint);if(j&&j->mFunction==callback)j->setCallBack(nullptr);}r=Reg{};}
extern "C" void ddResetHipSlot(unsigned i){if(i<16&&rr[i].d)ddNormalHipReset(rr[i].h);}

extern "C" bool ddFarDrag139(unsigned,unsigned);
// Read-only actual actor bridge. Never create/advance a chain or alter a DriverModel.
extern "C" int ddReadPassengerGround(unsigned kart,unsigned seat,unsigned *attr,unsigned *idx,float *xyz){
 if(kart>=8||seat>=2)return 0;
 if(ddFarDrag139(kart,seat))return 0; // no dust at a stale world-space contact
 const Reg&r=rr[kart*2+seat];if(!r.d||!(r.h[112]&4)||!r.nodes||!r.nodes->mCrsGround||r.nodes->mStrNodeList.getNumLinks()!=6)return 0;
 auto *link=r.nodes->mStrNodeList.getNth(4);auto *nd=link?link->getObject():nullptr;if(!nd)return 0;
 *attr=r.nodes->mCrsGround->getAttribute();*idx=r.nodes->mCrsGround->getAttrIndex();
 if(!nd->_31)return 1;xyz[0]=nd->mPos.x;xyz[1]=nd->mPos.y;xyz[2]=nd->mPos.z;return 2;
}
