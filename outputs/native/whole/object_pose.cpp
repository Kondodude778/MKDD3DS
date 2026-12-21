// PAL ObjUtility, 80225590..8022567c, 80225804..8022595c and 80226090.
#include "Sato/ObjUtility.h"
#include "Sato/stMath.h"
#include "Osako/ResMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartLoader.h"
#include "Yamamoto/kartCtrl.h"

namespace ObjUtility {
using JGeometry::TVec3f;
void *getPtrMainArc(char *name){return ResMgr::getPtr(ResMgr::mcArcMRAM,name);}
void *getPtrCourseArc(char *name){return ResMgr::getPtr(ResMgr::mcArcCourse,name);}

void setRMtx(MtxPtr dst,const TVec3f &up,const TVec3f &forward){
    TVec3f x,z;
    x.cross(up,forward);
    stVecNormalize(x);
    z.cross(x,up);
    stVecNormalize(z);
    stMakeRMtx(dst,x,up,z);
}
Mtx &getKartBodyMtx(int kart){
    return const_cast<Mtx&>(RCMGetKartLoader(kart)->getExModelBody()->getBaseTRMtx());
}
static void direction(int kart,unsigned axis,TVec3f *dst){
    const auto &m=getKartBodyMtx(kart);
    dst->set(m[0][axis],m[1][axis],m[2][axis]);
    stVecNormalize(*dst);
}
void getKartXdir(int kart,TVec3f *dst){direction(kart,0,dst);}
void getKartYdir(int kart,TVec3f *dst){direction(kart,1,dst);}
void getKartZdir(int kart,TVec3f *dst){direction(kart,2,dst);}
void getKartVel(int kart,TVec3f *dst){GetKartCtrl()->GetBodyVel(kart,dst);}

const char *concatSimpleFileName(char *stem,u8 index){
    static char name[64];
    if(!stem||index>=4)return nullptr;
    unsigned i=0;
    while(i<63&&stem[i]){name[i]=stem[i];i++;}
    if(i<63)name[i++]='_';
    if(i<63)name[i++]='a'+index;
    name[i]=0;
    return name;
}
}
