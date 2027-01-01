// Source-owned heavy passenger chain, evaluated only on genuine actor callback.
// Caller owns manager lifetime, output publication, and actual flag/phase.
// Character IK parameters are read from provided original BE resource at runtime.
#include "Sato/StringObj.h"
#include "Sato/stMath.h"
#include "Kaneshige/Course/CrsGround.h"
#include "dolphin/mtx.h"
#include <stdint.h>
#include <string.h>
namespace {
float pf(const uint8_t*p,unsigned i){uint32_t w=(uint32_t(p[i])<<24)|(uint32_t(p[i+1])<<16)|(uint32_t(p[i+2])<<8)|p[i+3];float x;memcpy(&x,&w,4);return x;}
float rf(const void*p){float v;memcpy(&v,p,4);return v;}
uint32_t ri(const void*p){uint32_t v;memcpy(&v,p,4);return v;}
Vec col(const float*m,unsigned i){return Vec{m[i],m[4+i],m[8+i]};}
void unit(Vec&v){JGeometry::TVec3f x;x.set(v.x,v.y,v.z);stVecNormalize(&x);v.x=x.x;v.y=x.y;v.z=x.z;}
}
// Fixed-size packet (native floats) is solely external driving input. Fresh
// and mode are read on the actor; do NOT infer them from a screenshot/state.
struct DragInputs {float contact[3], velocity[3], velocityScale, basis[12];};
extern "C" int ddDragAdvance(ExStringNodeManager*m,uint8_t*hip,const uint8_t*param,const DragInputs*in){
 if(!m||!hip||!param||!in)return 0;
 unsigned flag=hip[0x70];bool fresh=flag&2;hip[0x70]=uint8_t(flag&~2u);if(!(flag&4))return 0;
 unsigned n=param[0x58];if(n!=6||m->mStrNodeList.getNumLinks()!=n||!m->mCrsGround||m->mObjSoundMgr)return 0;
 JGeometry::TVec3f p;p.set(in->contact[0]+in->velocity[0]*in->velocityScale,in->contact[1]+in->velocity[1]*in->velocityScale,in->contact[2]+in->velocity[2]*in->velocityScale);
 bool shift=ri(hip+0x74)==1;
 if(shift){JGeometry::TVec3f d;d.set(p.x-rf(hip+0xc0),p.y-rf(hip+0xc4),p.z-rf(hip+0xc8));d.scale(pf(param,0x54));for(unsigned i=1;i+1<n;i++)m->_34[i].mPos+=d;}
 m->_24=pf(param,shift?0x50:0x24);m->_20=shift?.99f:.98f;m->_1c=shift?-.5f:-1.2f;
 m->_14=pf(param,0x28);m->_18=pf(param,0x44);m->_34[0].mPos=p;
 for(unsigned i=0;i+1<n;i++)m->_34[i]._34=pf(param,0x30+4*i);
 if(fresh)m->resetNodeAll(&p);
 Vec f=col(in->basis,2);unit(f);m->_34[n-1].mVel.x+=f.x*.1f;m->_34[n-1].mVel.y+=f.y*.1f;m->_34[n-1].mVel.z+=f.z*.1f;
 m->calc();memcpy(hip+0xc0,&p,12);return 1;
}
struct DragGeometry{float input[12],basis[12];unsigned charId;};
extern "C" int ddDragHip(ExStringNodeManager*m,uint8_t*hip,const uint8_t*param,const DragGeometry*q){
 if(!m||!hip||!param||!q||!(hip[0x70]&4))return 0;
 unsigned n=param[0x58],ix=param[0x2c];if(n!=6||ix>=n||m->mStrNodeList.getNumLinks()!=n)return 0;
 const auto&a=m->_34[0].mPos;const auto&b=m->_34[ix].mPos;const float scale=rf(hip+0xa8);
 Vec p{a.x+(b.x-a.x)*scale,a.y+(b.y-a.y)*scale,a.z+(b.z-a.z)*scale};
 Vec center=col(q->input,3);p.x-=center.x;p.y-=center.y;p.z-=center.z;
 Mtx base,inv;memcpy(base,q->basis,48);base[0][3]=base[1][3]=base[2][3]=0;
 // The formal native runtime has no external PSMTXInverse implementation.
 // Use full 3x3 cofactors, not transpose: the incoming basis may be scaled.
 const Vec c0=col(q->basis,0),c1=col(q->basis,1),c2=col(q->basis,2);Vec u,v,w;
 PSVECCrossProduct(&c1,&c2,&u);PSVECCrossProduct(&c2,&c0,&v);PSVECCrossProduct(&c0,&c1,&w);
 float det=c0.x*u.x+c0.y*u.y+c0.z*u.z;if(det==0)return 0;
 const Vec rows[3]={u,v,w};for(int i=0;i<3;i++){inv[i][0]=rows[i].x/det;inv[i][1]=rows[i].y/det;inv[i][2]=rows[i].z/det;inv[i][3]=0;}
 PSMTXMultVec(inv,&p,&p);float cap=pf(param,0x48);if(p.z>cap)p.z=cap;PSMTXMultVec(base,&p,&p);
 p.x+=center.x;p.y+=center.y;p.z+=center.z;
 Vec x{a.x-p.x,a.y-p.y,a.z-p.z}, y=col(q->basis,0),z;
 if(PSVECMag(&x)==0)x=col(q->basis,2);unit(x);unit(y);PSVECCrossProduct(&y,&x,&y);unit(y);PSVECCrossProduct(&x,&y,&z);unit(z);
 if(q->charId==3||q->charId==4){y.x=-y.x;y.y=-y.y;y.z=-y.z;z.x=-z.x;z.y=-z.y;z.z=-z.z;}
 Mtx rot,orient,scaleMatrix,output;memcpy(orient,q->input,48);memcpy(scaleMatrix,hip+0x78,48);
 orient[0][0]=x.x;orient[1][0]=x.y;orient[2][0]=x.z;orient[0][1]=y.x;orient[1][1]=y.y;orient[2][1]=y.z;orient[0][2]=z.x;orient[1][2]=z.y;orient[2][2]=z.z;
 stMTXRotDeg(rot,'Z',-pf(param,0x5c));PSMTXConcat(orient,rot,output);PSMTXConcat(output,scaleMatrix,output);
 output[0][3]=p.x;output[1][3]=p.y;output[2][3]=p.z;memcpy(hip+4,output,48);return 1;
}

// Appended to the typed chain implementation for component/target hook tests.
// Both real foot-target callbacks (side 0,1) preserve incoming rotation and
// use opposite cross order, never a fixed character/kart world-space offset.
// The separate 3rd route has different orientation semantics and is NOT admitted.
extern "C" int ddDragFoot(ExStringNodeManager*m,uint8_t*hip,const uint8_t*param,const DragGeometry*q,float*out){
 if(!m||!hip||!param||!q||!out||!(hip[0x70]&4)||q->charId>1)return 0;
 unsigned n=param[0x58],j=param[0x2d];if(n!=6||j>=n||m->mStrNodeList.getNumLinks()!=n)return 0;
 auto &a=m->_34[0].mPos,&b=m->_34[n-1].mPos,&d=m->_34[j].mPos;
 float sc=rf(hip+0xa8);
 Vec x{a.x+(b.x-a.x)*sc,a.y+(b.y-a.y)*sc,a.z+(b.z-a.z)*sc},
     goal{a.x+(d.x-a.x)*sc,a.y+(d.y-a.y)*sc,a.z+(d.z-a.z)*sc};
 Vec origin=col(q->input,3);x.x-=origin.x;x.y-=origin.y;x.z-=origin.z;
 Mtx base,inv;memcpy(base,q->basis,48);base[0][3]=base[1][3]=base[2][3]=0;
 Vec cx=col(q->basis,0),cy=col(q->basis,1),cz=col(q->basis,2),u,v,w;
 PSVECCrossProduct(&cy,&cz,&u);PSVECCrossProduct(&cz,&cx,&v);PSVECCrossProduct(&cx,&cy,&w);
 float det=cx.x*u.x+cx.y*u.y+cx.z*u.z;if(det==0.f)return 0;
 const Vec rows[3]={u,v,w};for(int i=0;i<3;i++){inv[i][0]=rows[i].x/det;inv[i][1]=rows[i].y/det;inv[i][2]=rows[i].z/det;inv[i][3]=0;}
 PSMTXMultVec(inv,&x,&x);float cap=pf(param,0x4c);if(x.z>cap)x.z=cap;PSMTXMultVec(base,&x,&x);
 x.x+=origin.x;x.y+=origin.y;x.z+=origin.z;
 goal.x-=x.x;goal.y-=x.y;goal.z-=x.z;unit(goal);unit(cy);
 Vec disp;if(!q->charId)PSVECCrossProduct(&cy,&goal,&disp);else PSVECCrossProduct(&goal,&cy,&disp);
 unit(disp);float amt=pf(param,0x20)*sc;
 memcpy(out,q->input,48);out[3]=x.x+disp.x*amt;out[7]=x.y+disp.y*amt;out[11]=x.z+disp.z*amt;return 1;
}
