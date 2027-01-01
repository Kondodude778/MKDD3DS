extern "C" bool ddParticlePermit(unsigned,unsigned);
#include "Sato/AnmController.h"
#include "Sato/JPEffectMgr.h"
#include "Sato/stMath.h"
#include "Sato/RivalKart.h"
#include "Osako/kartPad.h"
#include "JSystem/JMath/JMath.h"
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" float fmaf(float,float,float);
extern "C" bool ddRetailExhaustRivalAccel(RivalKart*);
#include <stdint.h>
#include <string.h>
#include <math.h>
extern "C" void ddSnpFullVertex(float,float,float,u32,float,float);
namespace ddSt {
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)

static inline __attribute__((always_inline)) float exactSnpFma(float a,float b,float c){
 if(!(true))return fmaf(a,b,c);
 double x,y,z;float o;
 __asm__ volatile(
  "vcvt.f64.f32 %P0,%4\n"
  "vcvt.f64.f32 %P1,%5\n"
  "vcvt.f64.f32 %P2,%6\n"
  "vmla.f64 %P2,%P0,%P1\n"
  "vcvt.f32.f64 %3,%P2"
  :"=&w"(x),"=&w"(y),"=&w"(z),"=t"(o):"t"(a),"t"(b),"t"(c));
 return o;
}

#else
static inline float exactSnpFma(float a,float b,float c){return fmaf(a,b,c);}
#endif
inline unsigned be16(const uint8_t *p){return unsigned(p[0])<<8|p[1];}
inline float beF(const uint8_t *p){uint32_t u=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];float x;if(true)__builtin_memcpy(&x,&u,4);else memcpy(&x,&u,4);return x;}
inline void put16(uint8_t *p,unsigned x){p[0]=x>>8;p[1]=x;}
inline void putF(uint8_t *p,float x){uint32_t u;if(true)__builtin_memcpy(&u,&x,4);else memcpy(&u,&x,4);p[0]=u>>24;p[1]=u>>16;p[2]=u>>8;p[3]=u;}
// B130. Use exact bit copies for PAL particle scalar IO, including packed slots.
inline float readSt130(const uint8_t *p){uint32_t u=uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];float x;__builtin_memcpy(&x,&u,4);return x;}
inline void writeSt130(uint8_t *p,float x){uint32_t u;__builtin_memcpy(&u,&x,4);p[0]=u>>24;p[1]=u>>16;p[2]=u>>8;p[3]=u;}
// Original PAL stEmitterParamLineIP 80202724..802029D0. The
// byte fields truncate the delta before adding the lower endpoint.
inline void interpolate(uint8_t *dst,const uint8_t *a,const uint8_t *b,float t,unsigned mask){
    if(mask&1){int l=int16_t(be16(a+34)),r=int16_t(be16(b+34));put16(dst+34,int(ddSt::exactSnpFma(t,float(r-l),float(l))));}
    if(mask&2)dst[24]=uint8_t(int(a[24])+int(t*float(int(b[24])-int(a[24]))));
    if(mask&4)dst[32]=uint8_t(int(a[32])+int(t*float(int(b[32])-int(a[32]))));
    static const uint8_t offsets[]={56,96,100,108,112,36,52,124,64,68};
    static const uint8_t bits[]={3,4,4,5,6,7,8,9,10,11};
    for(unsigned i=0;i<10;i++)if(mask&(1u<<bits[i])){
        unsigned o=offsets[i];float l=readSt130(a+o),r=readSt130(b+o),d=r-l;writeSt130(dst+o,ddSt::exactSnpFma(t,d,l));
    }
}
}
#include <stdint.h>
#include <string.h>
namespace ddSt {
struct Rng {
    uint32_t seed;
    // Original stRand stream 3 uses this LCG and the upper 23 bits.
    float next(){seed=seed*1664525u+1013904223u;uint32_t bits=(seed>>9)|0x3f800000u;float f;memcpy(&f,&bits,4);return f-1.f;}
};
template<class Random> inline unsigned spawnCount(uint16_t flags,uint16_t &clock,uint8_t interval,uint8_t rate,float distribution,Random &r){
    if(flags&0x2600)return 0;
    if(clock<interval){++clock;return 0;}
    float sample=r.next();unsigned n=rate;
    if(distribution<=.5f){
        if(double(sample)>2.0*(double(1.f-distribution)-.5))n=uint8_t(unsigned(float(unsigned(rate)+1)*r.next()));
    }else{
        if(sample<2.f*(1.f-distribution))n=uint8_t(unsigned(float(unsigned(rate)+1)*r.next()));
        else n=0;
    }
    clock=0;return n;
}
}
#include <math.h>
namespace ddSt {
template<class Random> inline int16_t vectorAngle(Random &r,float spread) {
    return int16_t(int(spread*(32767.f*ddSt::exactSnpFma(2.f,r.next(),-1.f))));
}
template<class Random,class Table> inline void sphere(Random &r,float spread,const Table &t,float v[3]){
    auto a=uint16_t(vectorAngle(r,spread))>>5;
    auto b=uint16_t(vectorAngle(r,1.f))>>5;
    float si=t.sinAt(a);
    v[0]=si*t.cosAt(b);v[1]=si*t.sinAt(b);v[2]=t.cosAt(a);
}
template<class Random,class Table> inline void planar(Random&r,float spread,const Table&t,float v[3]){
    auto a=uint16_t(vectorAngle(r,spread))>>5;
    v[0]=t.sinAt(a);v[1]=0.f;v[2]=t.cosAt(a);
}
}
namespace ddSt {
// Specialized original emitter quaternion: rotates the sampled cone from +Z
// toward authored direction. Seed provider supplies 25-bit Gekko estimate.
// No general camera or physics math is changed.
template<class Random,class Table,class Seed>
inline void emitterDirection(Random&r,const uint8_t*e,const Table&t,const Seed &seed,float out[3]){
    for(unsigned i=0;i<3;i++)out[i]=readSt130(e+40+4*i);
    float spread=readSt130(e+52);
    if(!(spread>0.f))return;
    float v[3];sphere(r,spread,t,v);
    float len=2.f*(1.f+out[2]);
    if(len>0.f)len=float(seed(len)*double(len));
    if(!(len>0.f))return;
    float x=-out[1]/len,y=out[0]/len,z=-0.f,w=.5f*len;
    float n=((z*z+y*y)+x*x)+w*w;
    // Original square sum actually (z*z + y*y) then x*x then w*w.
    float k=n==0.f?1.f:2.f/n;
    float a=x*k,b=y*k,c=z*k;
    float aa=x*a,bb=y*b,cc=z*c,wx=w*a,wy=w*b,wz=w*c,ab=x*b,ac=x*c,bc=y*c;
    const float mat[3][3]={{1.f-(bb+cc),ab-wz,wy+ac},{ab+wz,1.f-(cc+aa),bc-wx},{ac-wy,bc+wx,1.f-(aa+bb)}};
    for(unsigned j=0;j<3;j++)out[j]=ddSt::exactSnpFma(mat[j][2],v[2],mat[j][0]*v[0])+mat[j][1]*v[1];
}
}
namespace ddSt {
// Source-derived numeric part of 801FE6E0. The caller supplies the actual
// engine's direction generator; the test fixture fixes its vector boundary.
// Reading/writing fields by offset keeps the serialized original SNP layout
// explicit. This kernel does not publish to an emitter list or draw.
struct SpawnVectors{
    float direction[3],sphere[3],planar[3];
    template<class Random> void unit(Random&,const uint8_t*,float out[3])const{for(unsigned i=0;i<3;i++)out[i]=direction[i];}
    template<class Random> void area(Random&,bool planarFlag,float out[3])const{for(unsigned i=0;i<3;i++)out[i]=planarFlag?planar[i]:sphere[i];}
};
template<class Random> inline float signedUnit(Random &rng){return ddSt::exactSnpFma(2.f,rng.next(),-1.f);}
template<class Random,class VectorSource> inline void spawnParticle(uint8_t *p,const uint8_t *e,float kartScale,float emitterScale,Random &rng,const VectorSource &v){
    float scale=kartScale*emitterScale;writeSt130(p+64,kartScale);writeSt130(p+60,scale);
    float direction[3];v.unit(rng,e,direction);
    float speed=readSt130(e+56)*scale;speed*=ddSt::exactSnpFma(readSt130(e+60),signedUnit(rng),1.f);
    for(unsigned i=0;i<3;i++)writeSt130(p+i*4,direction[i]*speed);
    unsigned flags=be16(e+182);
    float factor=0.f,dir[3]={};bool spread=false;
    if(flags&0x800){v.area(rng,false,dir);spread=true;factor=readSt130(e+188)*signedUnit(rng);}
    else if(flags&0x1000){v.area(rng,true,dir);spread=true;factor=readSt130(e+188)*signedUnit(rng);}
    for(unsigned i=0;i<3;i++){float x=readSt130(e+12+4*i);if(spread)x+=dir[i]*factor;writeSt130(p+12+4*i,x);writeSt130(p+36+4*i,x);}
    put16(p+48,0);
    put16(p+50,int(float(int16_t(be16(e+34)))*ddSt::exactSnpFma(-readSt130(e+36),rng.next(),1.f)));
    constexpr float pi=0x1.921fb6p+1f;
    writeSt130(p+72,pi*ddSt::exactSnpFma(readSt130(e+88),signedUnit(rng),readSt130(e+84)));
    float sign=signedUnit(rng)>=readSt130(e+92)?-1.f:1.f;
    writeSt130(p+76,(pi*sign)*ddSt::exactSnpFma(readSt130(e+80),rng.next(),readSt130(e+76)));
    writeSt130(p+68,ddSt::exactSnpFma(readSt130(e+72),rng.next(),readSt130(e+68)));
    float sizeMag=ddSt::exactSnpFma(readSt130(e+104),signedUnit(rng),1.f);
    if(readSt130(e+96)>0)writeSt130(p+52,readSt130(e+96)*sizeMag);
    if(readSt130(e+100)>0){if(flags&0x8000)(void)rng.next();writeSt130(p+56,readSt130(e+100)*sizeMag);}
    for(unsigned i=0;i<3;i++){p[80+i]=e[168+i];p[83+i]=e[174+i];}
}
}
#include <stdint.h>
namespace ddSt {
struct ParticleState {
    float vel[3],pos[3],previous[3];
    uint16_t age,life;
    float friction,angle,angularSpeed;
};
// Original PAL stParticleDynamics::update ordering (801FE67C):
// expiration -> per-particle air friction -> emitter gravity -> velocity plus
// emitter drift -> rotation. Spawn and draw are distinct operations.
inline bool advance(ParticleState &p,const float emitterDrift[3],float gravity){
    if(++p.age>=p.life)return false;
    for(unsigned i=0;i<3;i++)p.vel[i]*=p.friction;
    p.vel[1]+=gravity;
    for(unsigned i=0;i<3;i++){float delta=p.vel[i]+emitterDrift[i];p.pos[i]+=delta;}
    p.angle+=p.angularSpeed;
    constexpr float pi=0x1.921fb6p+1f,tau=0x1.921fb6p+2f;
    if(p.angle>=pi)p.angle-=tau;
    else if(p.angle<=-pi)p.angle+=tau;
    return true;
}
// 801FF014, the original optional 60Hz position-publish phase.
inline void publish(ParticleState &p){for(unsigned i=0;i<3;i++)p.previous[i]=p.pos[i];}
}
namespace ddSt {
// Storage and original JSUList transfer semantics without heap traffic.
// New particles prepend, expired particles append to the common free list.
// The same per-emitter RNG object is used for both decisions and spawn.
template<unsigned N,unsigned E> struct Pool {
    static_assert(N<65535 && E<65535);
    static constexpr uint16_t nil=65535;
    struct Slot { uint8_t bytes[92];uint16_t next; };
    struct Emitter { uint16_t head=nil,clock=0; };
    // B130: the PAL payload ends at byte 85. Reserve byte 91 of our
    // private slot for smoke born out of range, never packet data.
    void retire247(unsigned owner){
        if(owner>=E)return;
        auto &e=emitter[owner];
        if(e.head!=nil){
            auto tail=e.head;
            while(slots[tail].next!=nil)tail=slots[tail].next;
            if(freeTail==nil)freeHead=e.head;else slots[freeTail].next=e.head;
            freeTail=tail;
        }
        e={};
    }
    bool hidden130(uint16_t i)const{return slots[i].bytes[91]!=0;}
    uint16_t visible130(uint16_t i)const{
        while(i!=nil && hidden130(i))i=slots[i].next;
        return i;
    }
    Slot slots[N]{};
    Emitter emitter[E]{};
    uint16_t freeHead=nil,freeTail=nil;
    void reset(){
        for(unsigned i=0;i<N;i++){slots[i]={};slots[i].next=i+1<N?i+1:nil;}
        for(auto &e:emitter)e={};
        freeHead=0;freeTail=N-1;
    }
    template<class Random,class Vectors>
    void step(unsigned owner,const uint8_t *param,float kartScale,float emitterScale,Random&r,const Vectors &vectors,bool farSmoke130=false){
        if(owner>=E)return;
        Emitter &e=emitter[owner];
        uint16_t *link=&e.head;
        const float drift[3]={readSt130(param),readSt130(param+4),readSt130(param+8)};
        for(uint16_t i=*link;i!=nil;i=*link){
            auto &slot=slots[i];auto p=slot.bytes;ParticleState q{};
            if(hidden130(i)){
                // Keep the precise allocation, order and release tick. A
                // hidden puff can never reappear when the camera returns.
                uint16_t age=uint16_t(be16(p+48)+1);put16(p+48,age);
                if(age<be16(p+50)){link=&slot.next;continue;}
            }else{
            for(unsigned j=0;j<3;j++){q.vel[j]=readSt130(p+4*j);q.pos[j]=readSt130(p+12+4*j);}
            q.age=be16(p+48);q.life=be16(p+50);q.friction=readSt130(p+68);q.angle=readSt130(p+72);q.angularSpeed=readSt130(p+76);
            bool active=advance(q,drift,readSt130(param+64));put16(p+48,q.age);
            if(active){
                for(unsigned j=0;j<3;j++){writeSt130(p+4*j,q.vel[j]);writeSt130(p+12+4*j,q.pos[j]);}
                writeSt130(p+72,q.angle);link=&slot.next;
                continue;
            }
            }
            {
                *link=slot.next;slot.next=nil;
                if(freeTail!=nil)slots[freeTail].next=i;else freeHead=i;
                freeTail=i;
            }
        }
        unsigned count=spawnCount(be16(param+182),e.clock,param[32],param[24],readSt130(param+28),r);
        while(count--&&freeHead!=nil){
            uint16_t i=freeHead;auto &slot=slots[i];freeHead=slot.next;if(freeHead==nil)freeTail=nil;
            slot.next=e.head;e.head=i;slot.bytes[91]=farSmoke130;spawnParticle(slot.bytes,param,kartScale,emitterScale,r,vectors);
        }
        // PAL stParticleDynamics default post-step PTMF doInterpolation60.
        for(uint16_t i=e.head;i!=nil;i=slots[i].next)
            memcpy(slots[i].bytes+24,slots[i].bytes+12,12);
    }
};
}
namespace ddSt {
struct DrawParams{float width,height;uint8_t alpha;};
// Exact three-phase original lifetime envelope 801FF710.
// Thresholds are authored fractional life times; fade-out fraction is
// (life-age)/(life-end*life), not a fixed 16-frame fade.
inline float lifeEnvelope(float age,float life,float in,float out,float first,float last){
    float a=in*life,b=out*life;
    if(age<a)return ddSt::exactSnpFma(1.f-first,age/a,first);
    if(age>b)return ddSt::exactSnpFma(1.f-last,(life-age)/(life-b),last);
    return 1.f;
}
inline DrawParams drawParams(const uint8_t *particle,const uint8_t *emitter){
    float age=be16(particle+48),life=be16(particle+50),scale=beF(particle+60);
    float x=beF(particle+52),y=beF(particle+56);
    float xEnvelope=lifeEnvelope(age,life,beF(emitter+116),beF(emitter+120),beF(emitter+108),beF(emitter+112));x*=xEnvelope;
    bool separate=(be16(emitter+182)&0x8000)!=0;
    if(!separate && true)y*=xEnvelope;else y*=lifeEnvelope(age,life,beF(emitter+(separate?208:116)),beF(emitter+(separate?212:120)),beF(emitter+(separate?200:108)),beF(emitter+(separate?204:112)));
    unsigned a=uint8_t(int(255.f*beF(emitter+124)));
    float af=lifeEnvelope(age,life,beF(emitter+136),beF(emitter+140),beF(emitter+128),beF(emitter+132));
    #if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__)
    float outWidth,outHeight;
    // Formal J202 multiplies scale as Vmuls's first source on both axes.
    // ARM NaN payload priority makes this deliberately noncommutative.
    __asm__ volatile("vmul.f32 %0,%2,%3\nvmul.f32 %1,%2,%4":"=&t"(outWidth),"=&t"(outHeight):"t"(scale),"t"(x),"t"(y));
    return {outWidth,outHeight,uint8_t(int(float(a)*af))};
#else
    return{scale*x,scale*y,uint8_t(int(float(a)*af))};
#endif
}
}
namespace ddSt {
// Per-particle original dual-colour interpolation in common billboard.
// Delta truncates before the initial component is added.
inline void billboardColors(uint8_t *p,const uint8_t *e,uint8_t rgba[8],bool interpolateColors,uint8_t alpha){
    if(interpolateColors){
        unsigned life=be16(p+50);
        float r=life?float(be16(p+48))/float(life):0.f;
        for(unsigned c=0;c<3;c++){
            p[80+c]=uint8_t(int(e[168+c])+int(float(int(e[171+c])-int(e[168+c]))*r));
            p[83+c]=uint8_t(int(e[174+c])+int(float(int(e[177+c])-int(e[174+c]))*r));
        }
    }
    for(unsigned i=0;i<3;i++){rgba[i]=p[80+i];rgba[4+i]=p[83+i];}
    rgba[3]=alpha;
}
inline void billboardTranslation(float out[12],const float view[12],const uint8_t *p){
    const float x=beF(p+24),y=beF(p+28),z=beF(p+32);
    for(unsigned i=0;i<3;i++){unsigned r=i*4;
        for(unsigned c=0;c<3;c++)out[r+c]=view[r+c];
        out[r+3]=ddSt::exactSnpFma(1.f,view[r+3],ddSt::exactSnpFma(z,view[r+2],ddSt::exactSnpFma(y,view[r+1],x*view[r])));
    }
}
}
namespace ddSt {
// Actual PAL stParticleDraw::drawParentDirectional 0x802001F8 uses particle
// velocity, not the old temporary XZ billboard. Separate normalization and
// Rodrigues rotation preserve its authored 0x821/c021 flag-dependent state.
inline float dirSq(const float *v){return ddSt::exactSnpFma(v[2],v[2],v[0]*v[0])+v[1]*v[1];}
template<class Seed> inline float dirInv(float n,const Seed&s){
 float r=float(s(n));return (.5f*r)*(-ddSt::exactSnpFma(n,r*r,-3.f));
}
template<class Seed> inline bool dirNormalize(float *v,const Seed&s){
 const float n=dirSq(v);
 if(n<=32.f*1.1920928955078125e-7f)return false;
 float r=dirInv(n,s);
 for(int i=0;i<3;i++)v[i]*=r;
 return true;
}
inline void dirCross(const float*a,const float*b,float*out){
 out[0]=ddSt::exactSnpFma(a[1],b[2],-(b[1]*a[2]));
 out[1]=-ddSt::exactSnpFma(a[0],b[2],-(b[0]*a[2]));
 out[2]=-ddSt::exactSnpFma(a[1],b[0],-(b[1]*a[0]));
}
inline void dirIdentity(float*m){for(int i=0;i<12;i++)m[i]=(i==0||i==5||i==10)?1.f:0.f;}
inline void dirConcat(const float*a,const float*b,float*out){
 float m[12];
 for(int r=0;r<3;r++){int i=r*4;
  for(int c=0;c<4;c++){
   float q=ddSt::exactSnpFma(a[i+2],b[8+c],ddSt::exactSnpFma(a[i+1],b[4+c],a[i]*b[c]));
   m[i+c]=(c==3)?ddSt::exactSnpFma(1.f,a[i+3],q):q;
  }
 }
 for(int i=0;i<12;i++)out[i]=m[i];
}
template<class Seed> inline void dirAxisRotate(float*m,const float*input,float radians,const Seed&seed){
 float v[3]{input[0],input[1],input[2]};
 if(!dirNormalize(v,seed))v[0]=v[1]=v[2]=0.f;
 float x=v[0],y=v[1],z=v[2],s=float(__builtin_sin(double(radians))),c=float(__builtin_cos(double(radians))),q=1.f-c;
 float qx=q*x,qy=q*y,xy=y*qx,xz=z*qx,yz=z*qy,sx=s*x,sy=s*y,sz=s*z;
 m[0]=ddSt::exactSnpFma(q,x*x,c);m[1]=xy-sz;m[2]=xz+sy;m[3]=0.f;
 m[4]=xy+sz;m[5]=ddSt::exactSnpFma(q,y*y,c);m[6]=yz-sx;m[7]=0.f;
 m[8]=xz-sy;m[9]=yz+sx;m[10]=ddSt::exactSnpFma(q,z*z,c);m[11]=0.f;
}
template<class Seed> inline void directionalMatrix(float*out,const float*view,const uint8_t*p,float width,float height,bool rotate,const Seed&s){
 float x[3]{1.f,0.f,0.f},y[3]{beF(p),beF(p+4),beF(p+8)},z[3]{0.f,0.f,1.f};
 const float up[3]{0.f,1.f,0.f};
 auto mag=[&](const float*v){return dirSq(v)>0.f;};
 if(mag(y)){
   dirNormalize(y,s);dirCross(y,up,x);
   if(mag(x)){
     dirNormalize(x,s);dirCross(x,y,z);
     if(mag(z))dirNormalize(z,s);
     else{x[0]=1.f;x[1]=x[2]=0.f;y[0]=0.f;y[1]=1.f;y[2]=0.f;z[0]=z[1]=0.f;z[2]=1.f;}
   }else{x[0]=1.f;x[1]=x[2]=0.f;y[0]=0.f;y[1]=1.f;y[2]=0.f;}
 }else{y[0]=0.f;y[1]=1.f;y[2]=0.f;}
 float basis[12],rot[12],local[12],trans[12],world[12];
 for(int i=0;i<3;i++){basis[4*i]=x[i]*width;basis[4*i+1]=y[i]*height;basis[4*i+2]=z[i]*width;basis[4*i+3]=0.f;}
 if(rotate)dirAxisRotate(rot,y,beF(p+72),s);else dirIdentity(rot);
 dirConcat(rot,basis,local);dirIdentity(trans);
 trans[3]=beF(p+24);trans[7]=beF(p+28);trans[11]=beF(p+32);
 dirConcat(trans,local,world);dirConcat(view,world,out);
}
// Common PAL rotation helper uses 10435 radian-to-short conversion;
// numerical table comes from the game's own JMath initializer at runtime.
template<class Table> inline void billboardMatrix(float out[12],const float view[12],const uint8_t *p,const Table &t,float width,float height,bool xz){
    billboardTranslation(out,view,p);
    unsigned i=uint16_t(int(beF(p+72)*10435.f))>>5;
    float cs=t.cosAt(i),sn=t.sinAt(i);
    if(!xz){
        out[0]=cs*width;out[4]=sn*width;out[8]=0.f*width;
        out[1]=-sn*height;out[5]=cs*height;out[9]=0.f*height;
        out[2]=out[6]=out[10]=0.f;
    }else{
        float scale[3][3]={{cs*width,0.f,sn*height},{0.f*width,1.f,0.f*height},{-sn*width,0.f,cs*height}};
        for(unsigned r=0;r<3;r++)for(unsigned c=0;c<3;c++)out[r*4+c]=ddSt::exactSnpFma(view[r*4+2],scale[2][c],ddSt::exactSnpFma(view[r*4+1],scale[1][c],view[r*4]*scale[0][c]));
    }
}
}
namespace ddSt {
// PAL 80207670; initial ratio normalization in 80207B48..80207B64.
inline float exhaustRpmFactor(float rpm,bool goalDemo,bool ghost){
    constexpr float low=.01f,high=.8f;
    if(goalDemo||ghost)return 1.f;
    if(rpm<low)return 0.f;
    if(rpm>=high)return 1.f;
    return (rpm-low)*(1.f/(high-low));
}
}

namespace ddSt {
// PAL stExhaustAccelCounter state, exact 16-byte representation.
inline void exhaustAccelCounter(uint8_t *s,bool accel,bool brake,float speed){
    static constexpr uint8_t ticks[2]={10,1};
    uint32_t count=(uint32_t(s[4])<<24)|(uint32_t(s[5])<<16)|(uint32_t(s[6])<<8)|s[7];
    float ramp=beF(s);
    auto initMode=[&](){if(!s[13]){s[12]=speed>=20.f;s[13]=1;}};
    if(brake&&!s[9]&&!s[10]){initMode();s[11]=1;s[10]=ticks[s[12]];}
    if((accel||s[11])&&!s[9]){
        initMode();++count;
        if(count>ticks[s[12]]||!s[10]){s[9]=1;count=0;s[8]=10;s[11]=0;}
        if(!s[9])ramp+=s[12]?1.f:.15f;
    }else{
        float decay=s[12]?.9f:.96f;
        if(speed>20.f&&speed<50.f)decay=.96f-((.96f-.9f)*(speed-20.f))/(50.f-20.f);
        ramp*=decay;
        if(s[8])--s[8];
        if(!accel&&!s[8])s[13]=s[9]=0;
    }
    if(ramp>1.f)ramp=1.f;
    if(s[10])--s[10];
    putF(s,ramp);s[4]=count>>24;s[5]=count>>16;s[6]=count>>8;s[7]=count;
}
struct ExhaustCallbackState{
    int16_t initialLife;
    float initialFriction;
    bool fresh=true;
};
struct ExhaustInputs{
    float pos[3],direction[3],velocity[3],speed,rpm,water,accel;
    bool driveFlag,ableStart,stop,raceEnd,ghost;
};
inline void exhaustCallback(uint8_t *e,const uint8_t*a,const uint8_t*z,ExhaustCallbackState &s,const ExhaustInputs &i){
    if(s.fresh){s.initialLife=int16_t(be16(e+34));s.initialFriction=readSt130(e+68);s.fresh=false;}
    for(unsigned axis=0;axis<3;axis++){
        writeSt130(e+12+4*axis,i.pos[axis]);writeSt130(e+40+4*axis,i.direction[axis]);
        float v=i.speed<4.f?0.f:i.velocity[axis];if(axis==1)v*=i.driveFlag?.99f:.8f;writeSt130(e+4*axis,v);
    }
    interpolate(e,a,z,exhaustRpmFactor(i.rpm,i.raceEnd,i.ghost),0xffd);
    uint16_t flags=be16(e+182);
    if(!i.ableStart||i.stop||i.water<0.f)put16(e+182,flags|0x400);
    else{
        put16(e+182,flags&~0x400);
        if(i.accel>=.03f&&!i.raceEnd&&!i.ghost){
            e[32]=uint8_t(int(float(e[32])*(1.f-i.accel)));
            writeSt130(e+56,readSt130(e+56)*ddSt::exactSnpFma(.15f,i.accel,1.f));
            put16(e+34,int(float(s.initialLife)*ddSt::exactSnpFma(.65f,i.accel,1.f)));
            float size=readSt130(e+96)*ddSt::exactSnpFma(1.f,i.accel,1.f);writeSt130(e+96,size);writeSt130(e+100,size);
            writeSt130(e+68,s.initialFriction*(-ddSt::exactSnpFma(.01f,i.accel,-1.f)));
        }
    }
}
}
#include "Kaneshige/Course/Course.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "Sato/GeographyObjMgr.h"
// Native race effects. Managers and their model pools live in the race heap.
#include "Kaneshige/RaceMgr.h"
#include "Sato/J3DEfctHeart.h"
#include "Sato/ItemHeart.h"
#include "Sato/ObjUtility.h"
#include "Sato/EffectScreen.h"
#include "Sato/stEffectMgr.h"
#include "Kaneshige/KartLoader.h"
#include "JSystem/J3D/J3DTransform.h"
#include "Sato/JPEffectPerformer.h"
#include "Yamamoto/kartPad.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/KartThunder.h"
#include "Kaneshige/Objects/GeoSplash.h"
#include "Kaneshige/Objects/GeoWater.h"
#include "Shiraiwa/Objects/MapObjPool.h"
extern "C" u32 ddResidentBytes(const void*);
#include "Osako/ResMgr.h"
namespace ddSt {
struct LineInputs{
    float speed,inherit,maxSpeed,minSpeed,invRange,notGroundPolicy;
    float velocity[3],position[3],up[3];
    bool keepDirection,grounded;
};
inline float lineRate(float speed,float maxSpeed,float minSpeed,float invRange){
    if(speed<minSpeed)return 0.f;
    if(speed>=maxSpeed)return 1.f;
    return (speed-minSpeed)*invRange;
}
// PAL stEmitterCallBack::calc_lineIp (80201E18); getGeneratePos is kept
// as a clearly bounded caller operation, not guessed ground-plane logic.
inline void lineController(uint8_t*e,const uint8_t*a,const uint8_t*z,unsigned mask,const LineInputs&i){
    uint16_t flags=be16(e+182);
    if((i.speed<i.minSpeed&&i.notGroundPolicy<1.f)||(!i.grounded&&i.notGroundPolicy<1.f)){
        put16(e+182,flags|0x400);
        for(unsigned j=0;j<3;j++){float d=beF(e+4*j);if(j==1&&d>0.f)d=0.f;putF(e+4*j,d*i.notGroundPolicy);}
        return;
    }
    for(unsigned j=0;j<3;j++){putF(e+12+4*j,i.position[j]);putF(e+4*j,i.velocity[j]*(i.grounded||i.notGroundPolicy<2.f?i.inherit:1.f));if(!i.keepDirection)putF(e+40+4*j,i.up[j]);}
    interpolate(e,a,z,lineRate(i.speed,i.maxSpeed,i.minSpeed,i.invRange),mask);
    put16(e+182,i.grounded?flags&~0x400:flags|0x400);
}
}
namespace ddSt {
struct SparkKart {float scale,offset,dirX;};
// PAL effect table 80361310 and its two initialized direction vectors.
inline SparkKart sparkKart(unsigned k){
    static constexpr SparkKart t[21]={
     {1.05f,-15.f,.4f},{1.15f,-25.f,.4f},{1.05f,-15.f,.4f},{.95f,-10.f,.4f},
     {1.05f,-20.f,.35f},{.95f,-10.f,.35f},{1.2f,-15.f,.35f},{1.2f,-30.f,.35f},
     {1.05f,-15.f,.4f},{.95f,-10.f,.35f},{1.05f,-15.f,.4f},{.95f,-10.f,.4f},
     {1.05f,-20.f,.35f},{.95f,-10.f,.35f},{1.05f,-20.f,.4f},{.95f,-15.f,.4f},
     {.95f,-15.f,.35f},{.95f,-15.f,.35f},{1.f,-15.f,.4f},{1.f,-15.f,.4f},{1.2f,-15.f,.35f}};
    return k<21?t[k]:t[0];
}
template<class Seed> inline void sparkNormalize(float v[3],const Seed&s){
    float n=ddSt::exactSnpFma(v[2],v[2],v[0]*v[0])+v[1]*v[1];
    if(n<=32.f*1.1920928955078125e-7f)return;
    float r=float(s(n));float corrected=(.5f*r)*(-ddSt::exactSnpFma(n,r*r,-3.f));
    for(unsigned j=0;j<3;j++)v[j]*=corrected;
}
template<class Seed> inline void sparkDirection(float out[3],const float m[12],unsigned kart,bool right,const Seed&s){
    auto p=sparkKart(kart);float x=right?-p.dirX:p.dirX,y=1.f,z=-.4f;
    for(unsigned j=0;j<3;j++){unsigned r=j*4;out[j]=ddSt::exactSnpFma(z,m[r+2],x*m[r])+m[r+1]*y;}
    sparkNormalize(out,s);
}
inline float sparkScale(unsigned kart,unsigned &age){
    float v=sparkKart(kart).scale*(age<4?1.6f:1.f);if(age<4)++age;return v;
}
// 80201CA8: rear tire world position plus up and forward axis offsets,
// scaled by the existing game's kart-lightning scale. General x not used.
inline void driftPosition(float out[3],const float tire[3],const float up[3],const float forward[3],float localY,float localZ,float scale){
    float y=localY*scale,z=localZ*scale;
    for(unsigned j=0;j<3;j++)out[j]=(tire[j]+up[j]*y)+forward[j]*z;
}
}
#include <stdint.h>
namespace ddSt {
// Colored drift emitters have a per-rear-tire active reference. A retired
// emitter stays in the particle list until all of its particles expire.
struct SparkSwitchResult {bool retire,request;unsigned stage;};
inline SparkSwitchResult sparkSwitch(unsigned phase,unsigned prior,bool enabled,bool suppress,bool active){
 bool changed=phase>0&&phase!=prior;
 return {active&&(changed||suppress),enabled&&!suppress,phase};
}
inline bool sparkSuppress(bool enabled,bool goal,uint32_t gameStatus,uint64_t status,bool outer){
 return !enabled||goal||!(gameStatus&0x2000)||(status&(1ULL<<49))||outer;
}
}
namespace ddSt {
inline bool sparkWaterSuppress(unsigned attr,unsigned kart,float depth){
 static constexpr float h[21]={50,55,55,43,60,50,43,65,50,55,55,43,60,50,50,47,27,27,70,70,40};
 return attr==17&&kart<21&&depth<h[kart];
}
}
#include "JSystem/J3D/J3DModelLoader.h"
#include "JSystem/J2D/J2DPicture.h"
#include <stdio.h>
#include <math.h>
using JGeometry::TVec3f;
namespace {
void *resource(const char *name){return ResMgr::getPtr(ResMgr::mcArcMRAM,name);}
struct Brks {void *files[2][3][3];};
template<class T> T &state(u8 *p){return *reinterpret_cast<T*>(p);}
extern "C" unsigned ddSceneEmitterTicket(const JPABaseEmitter *);
extern "C" bool ddSceneEmitterLive(const JPABaseEmitter *,unsigned);
struct HeartEmitter {
    JPABaseEmitter *e=nullptr; unsigned generation=0;
    JPABaseEmitter *get()const{return ddSceneEmitterLive(e,generation)?e:nullptr;}
    void set(JPABaseEmitter *p){e=p;generation=p?ddSceneEmitterTicket(p):0;}
    void release(){if(auto p=get())if(auto mgr=GetJPAMgr())mgr->deleteEmt(p);e=nullptr;generation=0;}
};
struct Flight {
    ItemObj *item=nullptr; TVec3f pos{0,0,0},offset{0,0,0};
    HeartEmitter trails[2],hit;
    unsigned time=0; float jump=0; int owner=-1;u16 angle=0;bool active=false;
};
static_assert(sizeof(Flight)<=sizeof(J3DEfctHeart::_f5)-3);
Flight &flight(J3DEfctHeart *h){return state<Flight>(h->_f5+3);}
Mtx &heartMatrix(J3DEfctHeart *h){return *reinterpret_cast<Mtx*>(h->_90+4);}
void setHeartPhase(J3DEfctHeart *h,int state){
    h->_dd=h->_dc;h->_dc=state;h->_de=1;h->_ec=0;
}
void countLost(ItemHeart *h){if(h)--h->mLostNum;}
bool blockEffect(int owner,JPABaseEmitter *e){
    auto race=RCMGetManager();if(!e||!race||race->isLANMode()||!e->mResource||!e->mResource->getDyn())return false;
    auto mask=e->mResource->getDyn()->getResUserWork();auto count=unsigned(race->getStatusNumber());
    if(!(((mask&2)&&count>1)||(count<29&&(mask&(1u<<(count+3)))&&!GetKartCtrl()->CheckCamera(owner))))return false;
    GetJPAMgr()->deleteEmt(e);return true;
}
struct HeartTrail final:JPAParticleCallBack {
    void execute(JPABaseEmitter *e,JPABaseParticle *p)override{
        auto h=reinterpret_cast<J3DEfctHeart*>(e->mpUserWork);if(!h||!GetKartCtrl())return;
        TVec3f vel;GetKartCtrl()->GetBodyVel(flight(h).owner,&vel);
        p->mOffsetPosition.add(vel); // PAL 802496a4: carried forward with the kart itself.
    }
};
static HeartTrail trailCallback;
void heartPosition(J3DEfctHeart *h, bool shrink=false,float s=1.f){
    auto &f=flight(h);auto &m=heartMatrix(h);
    m[0][3]=f.pos.x;m[1][3]=f.pos.y;m[2][3]=f.pos.z;
    if(shrink){Mtx sc,ready;PSMTXScale(sc,s,s,s);PSMTXConcat(m,sc,ready);h->mModel.setBaseTRMtx(ready);}
    else h->mModel.setBaseTRMtx(m);
    for(auto &t:f.trails)if(auto e=t.get()){e->setGlobalTranslation(f.pos);if(shrink)e->setScale(s);}
}
// GM4P01 8024887c..80248c64. The ice shell belongs to the kart which froze;
// its break is signalled by KartCrash (not a timer in this model).
struct IceData {
    J3DModelData *model=nullptr; J3DAnmTransform *trans=nullptr;
    J3DMtxCalc *calc=nullptr; J3DAnmTextureSRTKey *tex=nullptr;
    bool ready()const{return model&&calc&&trans&&tex;}
};
static const float iceFit[21][5]={
    {0.92f,0.92f,0.92f,-80.00f,-10.00f},
    {1.10f,1.10f,1.30f,-90.00f,10.00f},
    {0.95f,0.95f,1.00f,-70.00f,5.00f},
    {0.90f,0.90f,0.90f,-100.00f,0.00f},
    {0.95f,0.95f,0.95f,-80.00f,5.00f},
    {0.92f,0.92f,0.92f,-60.00f,-10.00f},
    {1.30f,1.30f,1.50f,-90.00f,25.00f},
    {1.25f,1.10f,1.25f,-100.00f,0.00f},
    {0.92f,0.92f,0.92f,-80.00f,-10.00f},
    {0.92f,0.92f,1.05f,-70.00f,25.00f},
    {0.95f,0.95f,1.00f,-70.00f,5.00f},
    {0.90f,0.90f,0.90f,-100.00f,0.00f},
    {0.95f,0.95f,0.95f,-80.00f,5.00f},
    {0.92f,0.92f,0.92f,-60.00f,-10.00f},
    {1.10f,1.00f,1.20f,-80.00f,0.00f},
    {0.92f,0.92f,0.92f,-75.00f,0.00f},
    {0.92f,0.92f,0.92f,-90.00f,0.00f},
    {0.92f,0.92f,0.92f,-90.00f,0.00f},
    {1.10f,1.10f,1.10f,-95.00f,0.00f},
    {1.10f,1.10f,1.10f,-95.00f,0.00f},
    {1.20f,1.20f,1.50f,-90.00f,-20.00f},
};
struct Ice final:J3DEffectObj {
    IceData *data=nullptr;AnmController controller;
    int owner=-1;bool prepared=false,active=false,retiring=false;
    void onlyinit()override{
        if(!data||!data->ready()||!mModel.getModel())return;
        controller.InitRegistration(1,&mModel);controller.RegisterTrans(0,data->trans,data->calc);
        MatAnmInfo info{0,1,0,0};controller.InitRegistrationMat(info,&mModel);
        auto tex=controller.mMatData->mpCtrlSRT->getObj(0);
        tex->mAnmBase=data->tex;tex->initFrameCtrl(data->tex);
        prepared=true;
    }
    void init()override{if(prepared)controller.Reset();active=retiring=false;}
    void calc()override{
        if(!active||!prepared)return;
        controller.FrameProc();
        auto id=RCMGetManager()->getKartInfo(owner)->getKartID();
        if(unsigned(id)<21){
            auto t=iceFit[id];
            Mtx scale,offset,model;PSMTXScale(scale,t[0],t[1],t[2]);
            PSMTXTrans(offset,0.f,t[3],t[4]);PSMTXConcat(offset,scale,model);
            PSMTXConcat(ObjUtility::getKartBodyMtx(owner),model,model);mModel.setBaseTRMtx(model);
        }
        if(retiring)active=false; // PAL manager removes after the final calc.
    }
    void update()override{
        if(!prepared||!active)return;
        controller.SetAnimation();mModel.update(0);
    }
    void setTrigger()override{
        if(!active)return;
        retiring=true;
        auto jp=GetJPAMgr();if(!jp)return;
        TVec3f pos;ObjUtility::getKartPos(owner,&pos);
        static const char *const breaks[]={"mk_freeze_d","mk_freeze_b","mk_freeze_c"};
        for(auto name:breaks){
            blockEffect(owner,jp->createEmt(name,pos));
        }
    }
};

// PAL 80230088 / 802302c0. BCA/BTK/BRKs are shared resource records;
// controllers are per model instance. Bind the current slot's BRK immediately
// before submitting that model or a second explosion can overwrite its color.
struct BombData {
    J3DModelData *model=nullptr;
    J3DAnmTransform *trans=nullptr; J3DMtxCalc *calc=nullptr;
    J3DAnmTextureSRTKey *tex=nullptr; J3DAnmTevRegKey *color[4]{};
    unsigned variants=0,lastColor=0;
    bool loaded=false;
};
struct Bomb:J3DEffectObj {
    BombData *data=nullptr;AnmController controller;
    Mtx matrix;int owner=-1,next=-1;
    unsigned char age=0,colour=0;bool active=false,prepared=false;
    void onlyinit() override{
        if(!data||!data->loaded||!mModel.getModel())return;
        controller.InitRegistration(1,&mModel);
        controller.RegisterTrans(0,data->trans,data->calc);
        MatAnmInfo mat{0,1,0,u8(data->variants)};
        controller.InitRegistrationMat(mat,&mModel);
        auto tex=controller.mMatData->mpCtrlSRT->getObj(0);
        tex->mAnmBase=data->tex;tex->initFrameCtrl(data->tex);
        auto brk=controller.mMatData->mpCtrlTevReg;
        for(unsigned i=0;i<data->variants;i++){
            auto t=brk->getObj(i);t->mAnmBase=data->color[i];t->initFrameCtrl(data->color[i]);
            brk->mNowAnmNo=i;
        }
        prepared=true;
    }
    void init() override{
        age=0;colour=0;
        if(!prepared)return;
        controller.Reset();controller.mMatData->mpCtrlTevReg->changeMatAnm(0,true);data->lastColor=0;
    }
    void change(unsigned color){
        if(!prepared||color>=data->variants)return;
        colour=color;controller.mMatData->mpCtrlTevReg->changeMatAnm(u8(color),true);data->lastColor=colour;
    }
    void calc() override{
        // PAL 802304a4: tick 99 returns the node to its free list without
        // advancing animation or submitting a final extra frame.
        if(!prepared||!active||++age>=99)return;
        controller.FrameProc();TVec3f unit(1,1,1);
        mModel.setBaseScale(unit);mModel.setBaseTRMtx(matrix);
    }
    void update() override{
        if(!prepared||!active||age>=99)return;
        auto &table=data->model->getMaterialTable();
        table.removeTevRegAnimator(data->color[data->lastColor]);
        table.entryTevRegAnimator(data->color[colour]);
        controller.SetAnimation();
        // Snapshot this instance's material parameters before submitting
        // the next instance (the native GX adapter shares model data).
        auto model=mModel.getModel();
        model->calc();model->calcMaterial();model->entry();
        data->lastColor=colour;
    }
};

// GM4P01 80240010..80240738. These two water plumes use the same BCA,
// BTK and one BRK controller types as the bomb, but have their own meshes,
// resource sets, one-shot particles, drop queue and 100-tick lifetime.
struct Splash final:Bomb {
    const char *emitter=nullptr;
    void calc() override{
        if(!prepared||!active||++age>=100)return;
        if(age==1){
            TVec3f pos(matrix[0][3],matrix[1][3],matrix[2][3]);
            if(auto jp=GetJPAMgr())blockEffect(owner,jp->createEmt(emitter,pos));
            if(auto rng=stGetRnd(3)){
                PSMTXRotRad(matrix,'Y',3.14f*rng->get_ufloat_1());
                matrix[0][3]=pos.x;matrix[1][3]=pos.y;matrix[2][3]=pos.z;
            }
        }
        controller.FrameProc();TVec3f unit(1,1,1);mModel.setBaseScale(unit);mModel.setBaseTRMtx(matrix);
    }
    void update() override{if(active&&prepared&&age<100){controller.SetAnimation();mModel.update(0);}}
};
struct SplashSets {
    BombData data[2];const char *name[2]{};Splash *slot[2]{};
    int freeHead[2]{-1,-1},freeTail[2]{-1,-1},head=-1,tail=-1;
    u8 perm[8]{},order[8]{},used=0; // PAL permission observer; each kart's limit is 30.
    Splash &at(int index){return slot[index/8][index&7];}
    bool admit(int owner){
        if(unsigned(owner)>=8)return false;
        for(unsigned j=0;j<used;j++)if(order[j]==owner)return false;
        perm[owner]=0;order[used++]=u8(owner);return true;
    }
    void tick(){
        unsigned keep=0;
        for(unsigned j=0;j<used;j++){const auto k=order[j];if(++perm[k]<=30)order[keep++]=k;}
        used=keep;
    }
    void reset(){
        head=tail=-1;used=0;
        for(int k=0;k<2;k++)if(slot[k]){
            freeHead[k]=8*k;freeTail[k]=8*k+7;
            for(int i=0;i<8;i++){auto &s=slot[k][i];s.active=false;s.next=i<7?8*k+i+1:-1;}
        }
    }
    J3DEffectObj *take(int k,Mtx m,int owner){
        if(!m||!slot[k]||freeHead[k]<0)return nullptr;
        int i=freeHead[k];auto &s=at(i);if(!s.prepared)return nullptr;
        freeHead[k]=s.next;if(freeHead[k]<0)freeTail[k]=-1;
        s.init();PSMTXCopy(m,s.matrix);s.owner=owner;s.active=true;s.next=-1;
        if(tail>=0)at(tail).next=i;else head=i;tail=i;return &s;
    }
    void give(int i,int prev){
        auto &s=at(i);int k=i/8;
        if(prev>=0)at(prev).next=s.next;else head=s.next;if(tail==i)tail=prev;
        if(freeTail[k]>=0)at(freeTail[k]).next=i;else freeHead[k]=i;freeTail[k]=i;s.next=-1;s.active=false;
    }
};

// 8022C020/8022C758: each course entry is ID,count and count rows of
// 0x4b bytes; each row has three 24-byte names for the viewport variants.
static const u8 *landingRows;static unsigned landingN;
static void loadLandingRows(){
    landingRows=nullptr;landingN=0;auto course=RCMGetCourse();if(!course)return;
    const char *name="/Effect/JPAEffectData.pel";
    auto raw=(const u8*)resource(name);if(!raw)return;
    unsigned size=ddResidentBytes(raw);if(!size){auto arc=ResMgr::getArchive(ResMgr::mcArcMRAM);if(arc)size=arc->getExpandedResSize(raw);}
    if(size>0x200000)return;
    const unsigned id=unsigned(course->getCourseID());
    for(unsigned i=0;i+2<=size;){
        unsigned c=raw[i],n=raw[i+1],span=2+75*n;if(c==255||span>size-i)return;
        if(c==id){if(i){landingRows=raw+i+2;landingN=n;}return;}i+=span;
    }
}
static bool nearCamera(int owner){
    auto race=RCMGetManager();auto ctrl=GetKartCtrl();if(!race||!ctrl)return false;
    if(race->getKartInfo(owner)->getPad(0)||ctrl->CheckCamera(owner))return true;
    TVec3f a;ObjUtility::getKartPos(owner,&a);
    for(int i=0;i<race->getKartNumber();i++)if(ctrl->CheckCamera(i)){
        TVec3f b;ObjUtility::getKartPos(i,&b);
        if(PSVECSquareDistance(&a,&b)<=25000000.f)return true;
    }return false;
}
static void landingEffect(unsigned type,KartBody *b,TVec3f pos){
    const int k=b->mMynum;auto mgr=GetJPAMgr();
    if(!mgr||!RCMGetManager()||RCMGetManager()->getKartInfo(k)->isGhostKart()||!ddParticlePermit(k,type))return;
    if(type==3){
        auto &ground=b->mBodyGround;
        for(unsigned j=0;j<landingN;j++){auto row=landingRows+75*j;
            if(row[0]!=int(ground.getAttribute())||row[1]!=ground.getAttrIndex())continue;
            const char* name=(const char*)row+3; // solo
            if(!*name||!__builtin_memchr(name,0,24))return;
            if(auto e=mgr->createEmt(name,pos)){
                TVec3f normal;ground.getNormal(&normal);JGeometry::TPos3f rotation;
                stMakeDirectionMtx(&rotation,normal,'Y');e->setGlobalRMatrix(rotation);
                if(auto thunder=b->getThunder())e->setScale(thunder->getScale());
            }return;
        }
        return;
    }
    static const char*const names[][3]={
        {"mk_landingWtr_a","mk_landingWtr_b","mk_landingWtr_c"},
        {"mk_landingWtr_wa","mk_landingWtr_wb","mk_landingWtr_wc"},
        {"mk_landingWtr_sa","mk_landingWtr_sb","mk_landingWtr_sc"},
        {"mk_landingWtr_ya","mk_landingWtr_yb","mk_landingWtr_yc"},
        {"mk_yougan_a","mk_yougan_b","mk_yougan_c"}};
    if(type<7||type>11)return;
    for(unsigned j=0;j<3;j++)if(auto e=mgr->createEmt(names[type-7][j],pos)){
        if(type==11){blockEffect(k,e);continue;}
        if(j==2&&blockEffect(k,e))continue;
        if(j!=1&&e->mResource&&e->mResource->getDyn()&&(e->mResource->getDyn()->getResUserWork()&1)&&!nearCamera(k))mgr->deleteEmt(e);
    }
}

struct Pool {
    SplashSets *spray;
    BombData bombData; Bomb *bombs; int nBomb, freeHead, freeTail, useHead, useTail;
    Ice *ice;
    J3DEfctHeart *hearts;
    IceData iceData; J3DModelData *heartData;
    unsigned count;
    template<class F> void each(F visit,bool all=false){
        if(spray){
            if(all){for(auto g:spray->slot)if(g)for(int i=0;i<8;i++)visit(g[i]);}
            else for(int i=spray->head;i>=0;i=spray->at(i).next)visit(spray->at(i));
        }
        if(bombs){
            if(all){for(int i=0;i<nBomb;i++)visit(bombs[i]);}
            else{for(int i=useHead;i>=0;i=bombs[i].next)visit(bombs[i]);}
        }
        for(unsigned i=0;i<count;i++)
            if(all||ice[i].active)visit(ice[i]);
        for(unsigned i=0;i<count*2;i++)
            if(all||flight(&hearts[i]).active)visit(hearts[i]);
    }
};
J3DModelData *modelData(const char *name){
    auto src=resource(name);
    auto data=src?J3DModelLoaderDataBase::load(src,0x11020030):nullptr;
    if(data)ExModel::patchModelData(data);
    return data;
}
}
J3DEfctKartAnmMgr *J3DEfctKartAnmMgr::sJ3DKartAnmMgr;
J3DEfctKartAnmMgr::J3DEfctKartAnmMgr():_00{}{
    auto table=new Brks{};
    new(_00) Brks*(table);
    const char *suffix[]={"star","dark","frez"};
    for(int kart=0;kart<=1;kart++)for(int id=0;id<3;id++)for(int n=0;n<3;n++){
        // MRAM contains three dark variants but only drv0_frez and no kart freeze.
        if((id!=1&&n)||(kart&&id==2))continue;
        // GM4P01: resource() searches the MRAM archive from its root.
        // Correct only the two original star clips. No change to darkness/freeze.
        if(id==0){
            table->files[kart][id][n]=resource(kart?"/Effect/kart/krt0_star.brk":"/Effect/driver/drv0_star.brk");
            continue;
        }
        char name[48];
        snprintf(name,sizeof name,"/%s/%s%d_%s.brk",kart?"Kart":"Driver",kart?"krt":"drv",n,suffix[id]);
        table->files[kart][id][n]=resource(name);
    }
}
void *J3DEfctKartAnmMgr::getSimpleCharBrkAnm(u32 id,u8 n){
    return id<3&&n<3?state<Brks*>(_00)->files[0][id][n]:nullptr;
}
void *J3DEfctKartAnmMgr::getSimpleKartBrkAnm(u32 id,u8 n){
    return id<3&&n<3?state<Brks*>(_00)->files[1][id][n]:nullptr;
}

J3DEffectMgr *J3DEffectMgr::sJ3DMgr;
J3DEffectMgr::J3DEffectMgr():_00{}{
    static_assert(sizeof(Pool)<=sizeof _00);
    new(_00) Pool{};
    loadJ3DdataAll();createAll();
}
void J3DEffectMgr::loadJ3DdataAll(){
    auto &p=state<Pool>(_00);
    const bool battle=RCMGetManager()->getRaceMode()==BOMB_BATTLE;
    p.nBomb=battle?60:5; // GM4P01 803d3e78, 803d3e7c.
    auto &d=p.bombData; d.variants=battle?4:2;
    const char *const files[2][7]={
        {"/Effect/bombhei_bomb.bmd","/Effect/bombhei_bomb.bca","/Effect/bombhei_bomb.btk","/Effect/bombhei_bomb.brk","/Effect/bombhei_bomb_b.brk",nullptr,nullptr},
        {"/Objects/MiniGamebombhei_battle.bmd","/Objects/MiniGamebombhei_battle.bca","/Objects/MiniGamebombhei_battle.btk",
         "/Objects/MiniGamebombhei_battle_1P.brk","/Objects/MiniGamebombhei_battle_2P.brk","/Objects/MiniGamebombhei_battle_3P.brk","/Objects/MiniGamebombhei_battle_4P.brk"}
    };
    auto source=battle?ResMgr::mcArcCourse:ResMgr::mcArcMRAM;
    if(ResMgr::getArchive(source)){
        auto raw=[&](unsigned idx){return ResMgr::getPtr(source,files[battle][idx]);};
        auto bmd=raw(0);auto bca=raw(1);auto btk=raw(2);
        if(bmd&&bca&&btk&&(d.model=J3DModelLoaderDataBase::load(bmd,0x19300010))){
            ExModel::patchModelData(d.model);
            J3DAnmObjTrans::setupTransAnmData(&d.trans,&d.calc,d.model,bca);
            J3DAnmObjMaterial::setupTexSRTAnmData(&d.tex,d.model,btk);
            bool complete=d.trans&&d.calc&&d.tex;
            for(unsigned i=0;i<d.variants;i++){
                if(auto brk=raw(3+i))J3DAnmObjMaterial::setupTevRegAnmData(&d.color[i],d.model,brk);
                complete=complete&&d.color[i];
            }
            d.loaded=complete;d.lastColor=d.variants-1;
        }
    }
    loadLandingRows();p.spray=new SplashSets;
    if(p.spray){
        const bool alternate=RCMGetCourse()&&int(RCMGetCourse()->getCourseID())==0x2f;
        p.spray->name[0]="mk_mizubasira_a";p.spray->name[1]=alternate?"mk_mizubasira_c":"mk_mizubasira_b";
        const char *const res[2][4]={
            {"/Effect/mizubashira.bmd","/Effect/mizubashira.bca","/Effect/mizubashira.btk","/Effect/mizubashira.brk"},
            {"/Effect/mizubashira_mud_a.bmd","/Effect/mizubashira_mud_a.bca","/Effect/mizubashira_mud_a.btk",alternate?"/Effect/mizubashira_mud_b.brk":"/Effect/mizubashira_mud_a.brk"}
        };
        for(int k=0;k<2;k++){
            if(auto raw=resource(res[k][0])){
                auto &d=p.spray->data[k];d.variants=1;
                if(!(d.model=J3DModelLoaderDataBase::load(raw,0x19300010)))continue;
                ExModel::patchModelData(d.model);
                if(auto a=resource(res[k][1]))J3DAnmObjTrans::setupTransAnmData(&d.trans,&d.calc,d.model,a);
                if(auto a=resource(res[k][2]))J3DAnmObjMaterial::setupTexSRTAnmData(&d.tex,d.model,a);
                if(auto a=resource(res[k][3]))J3DAnmObjMaterial::setupTevRegAnmData(&d.color[0],d.model,a);
                d.loaded=d.trans&&d.calc&&d.tex&&d.color[0];
            }
        }
    }
    if(auto raw=resource("/Effect/IceRock.bmd")){
        auto &ice=p.iceData;ice.model=J3DModelLoaderDataBase::load(raw,0x19300010);
        if(ice.model){
            ExModel::patchModelData(ice.model);
            if(auto trans=resource("/Effect/IceRock_app.bca"))
                J3DAnmObjTrans::setupTransAnmData(&ice.trans,&ice.calc,ice.model,trans);
            if(auto tex=resource("/Effect/IceRock.btk"))
                J3DAnmObjMaterial::setupTexSRTAnmData(&ice.tex,ice.model,tex);
        }
    }
    p.heartData=modelData("/Item/heart.bmd");
}
void J3DEffectMgr::createAll(){
    auto &p=state<Pool>(_00);
    p.useHead=p.useTail=p.freeHead=p.freeTail=-1;
    if(p.bombData.loaded&&(p.bombs=new Bomb[p.nBomb])){
        p.freeHead=0;p.freeTail=p.nBomb-1;
        for(int i=0;i<p.nBomb;i++){
            Bomb &b=p.bombs[i]; b.data=&p.bombData;
            b.mModel.setModelData(p.bombData.model); b.next=i+1<p.nBomb?i+1:-1;
        }
    }
    if(p.spray){
        for(int k=0;k<2;k++)if(p.spray->data[k].loaded){
            auto *slots=p.spray->slot[k]=new Splash[8];if(!slots)continue;
            for(int i=0;i<8;i++){auto &v=slots[i];v.data=p.spray->data+k;v.emitter=p.spray->name[k];v.mModel.setModelData(v.data->model);}
        }
        p.spray->reset();
    }
    p.count=RCMGetManager()->getKartNumber();
    p.ice=new Ice[p.count];
    p.hearts=new J3DEfctHeart[p.count*2];
    for(unsigned i=0;i<p.count;i++){
        p.ice[i].owner=i;p.ice[i].data=&p.iceData;
        if(p.iceData.ready())p.ice[i].mModel.setModelData(p.iceData.model);
        if(p.heartData)for(unsigned j=0;j<2;j++)p.hearts[2*i+j].mModel.setModelData(p.heartData);
    }
}
void J3DEffectMgr::createModel(JKRSolidHeap *heap,u32 views){
    auto &p=state<Pool>(_00);
    if(p.spray)for(auto g:p.spray->slot)if(g)for(int i=0;i<8;i++)
        if(g[i].mModel.createModel(heap,views,0)){
            // Splash uses ExModel::update, which only evaluates material
            // animations for a nonzero diff mask. A snapshot of the base
            // material leaves C0.a zero throughout the plume's lifetime.
            // The native method just marks existing packets, no new heap.
            g[i].mModel.getModel()->newDifferedDisplayList(0x1000200);
            g[i].onlyinit();
        }
    for(unsigned i=0;i<p.count;i++)
        if(p.ice[i].mModel.isAvailable()&&p.ice[i].mModel.createModel(heap,views,0))p.ice[i].onlyinit();
    for(unsigned i=0;i<2*p.count;i++)
        if(p.hearts[i].mModel.isAvailable())p.hearts[i].mModel.createModel(heap,views,0x80000);
    if(p.bombs)for(int i=0;i<p.nBomb;i++){
        auto &b=p.bombs[i];
        if(b.mModel.isAvailable()&&b.mModel.createModel(heap,views,0))b.onlyinit();
    }
}
void J3DEffectMgr::reset(){
    auto &p=state<Pool>(_00);p.each([](J3DEffectObj &o){o.init();},true);
    if(p.spray)p.spray->reset();
    if(p.bombs){
        p.useHead=p.useTail=-1;p.freeHead=0;p.freeTail=p.nBomb-1;
        for(int i=0;i<p.nBomb;i++){p.bombs[i].active=false;p.bombs[i].next=i+1<p.nBomb?i+1:-1;}
    }
}
static void returnBomb(Pool &p,int id,int prev){
    Bomb &b=p.bombs[id];if(prev>=0)p.bombs[prev].next=b.next;else p.useHead=b.next;
    if(p.useTail==id)p.useTail=prev;
    if(p.freeTail>=0)p.bombs[p.freeTail].next=id;else p.freeHead=id;
    p.freeTail=id;b.next=-1;b.active=false;
}
J3DEffectObj *J3DEffectMgr::setEffect(int kind,Mtx m,int owner){
    auto &p=state<Pool>(_00);
    if(kind==1||kind==2)return p.spray?p.spray->take(kind-1,m,owner):nullptr;
    if(kind||!m||!p.bombs||p.freeHead<0)return nullptr;
    const int id=p.freeHead;auto &b=p.bombs[id];if(!b.prepared)return nullptr;
    p.freeHead=b.next;if(p.freeHead<0)p.freeTail=-1;
    b.init();PSMTXCopy(m,b.matrix);b.owner=owner;b.active=true;b.next=-1;
    if(p.useTail>=0)p.bombs[p.useTail].next=id;else p.useHead=id;p.useTail=id;
    return &b;
}
// Borrow positions only while this effect pool is live. Splash has the
// same base class but is on a separate list and must never cast light.
extern "C" void ddVisitBlasts266(void *ctx,void (*visit)(void*,unsigned,float,float,float,float,float)){
    auto mgr=GetJ3DEfctMgr();
    if(!mgr)return;
    auto &p=state<Pool>((u8*)mgr);
    if(!p.bombs)return;
    for(int i=p.useHead;i>=0;i=p.bombs[i].next){
        const auto &b=p.bombs[i];
        if(!b.active||!b.prepared||b.age>=64)continue;
        // The effect matrix contains 0.8 * blast scale. Match the initial
        // 200 -> 850 expansion, then let the light die before the smoke.
        const float scale=b.matrix[0][0]*1.25f;
        if(!(scale>0.f))continue;
        const float radius=(200.f+650.f*(b.age<3?b.age/3.f:1.f))*scale;
        const float reach=radius>600.f?4.f*radius:2400.f;
        const float fade=b.age<10?1.f:(64-b.age)/54.f;
        visit(ctx,1u+i,b.matrix[0][3],b.matrix[1][3]+220.f+.45f*radius,
            b.matrix[2][3],reach,1.65f*fade*fade*(3.f-2.f*fade));
    }
}

extern "C" void ddBombChangeColor(J3DEffectObj *o,unsigned color){
    if(!o||!GetJ3DEfctMgr())return;
    // Checked class dispatch without RTTI or Layout casts in item code.
    auto &p=state<Pool>((u8*)GetJ3DEfctMgr());
    for(int i=p.useHead;i>=0;i=p.bombs[i].next)if(&p.bombs[i]==o){p.bombs[i].change(color);return;}
}
void J3DEffectMgr::remove(J3DEffectObj *obj){
    if(!obj)return;auto &p=state<Pool>(_00);int prev=-1;
    for(int i=p.useHead;i>=0;prev=i,i=p.bombs[i].next)if(&p.bombs[i]==obj){returnBomb(p,i,prev);return;}
    if(p.spray){prev=-1;for(int i=p.spray->head;i>=0;prev=i,i=p.spray->at(i).next)
        if(&p.spray->at(i)==obj){p.spray->give(i,prev);return;}}
    obj->init();
}
// Called from DoAirCrl after airborne damping and the initial on-touch jump
// animation branch, before its dry landing path (PAL 802a72c4..802a7610).
extern "C" void ddRetailLandFromJPA(int type,int k,const TVec3f *p){
    if(!p||!GetKartCtrl()||unsigned(k)>=8)return;
    if(auto b=GetKartCtrl()->getKartBody(k))landingEffect(type,b,*p);
}
extern "C" void ddSplashAir(KartBody *b){
    if(!b||!(b->mCarStatus&0x40)||!GetJ3DEfctMgr()||!GetKartCtrl())return;
    auto s=state<Pool>((u8*)GetJ3DEfctMgr()).spray;if(!s)return;
    int k=b->mMynum;if(unsigned(k)>=8)return;
    auto &g=b->mBodyGround;auto &body=b->mPlayerPosMtx;TVec3f pos(body[0][3],body[1][3],body[2][3]);
    const bool marked=b->mCarStatus&0x400000ULL;
    const bool water=g.getAttribute()==CrsGround::Attr_Water;
    if(water){
        auto sup=GeoWater::getStaticSupervisor();if(!sup||!sup->searchWater(0))return;
    }else{
        u8 code=g.getSplashCode();if(!code)return;
        if(code==0xfe){auto sup=GeoWater::getStaticSupervisor();if(!sup||!sup->searchWater(0))return;}
        else if(code==0xff){if(!TMapObjPool::getStaticSupervisor())return;}
        else{auto sup=GeoSplash::getStaticSupervisor();if(!sup||!sup->search(code))return;}
    }
    const float surface=water?g.getWaterHeight():g.getSplashHeight();
    if(!water&&!(surface>0.f))return;
    const float depth=pos.y-surface;const bool deep=depth<(water?-40.f:-100.f);
    const int id=water?1:g.getSplashID();
    if(deep&&!marked){
        pos.y=surface;
        if(!water&&id==5){
            landingEffect(11,b,pos);GetKartCtrl()->getKartSound(k)->DoKartsetSeSound(0x1005e);
        }else{
            Mtx m;PSMTXTrans(m,pos.x,pos.y,pos.z);
            if(water)GetJ3DEfctMgr()->setEffectKart(k,1,m);
            else GetJ3DEfctMgr()->setEffectSplash(&g,k,m);
            GetKartCtrl()->getKartSound(k)->DoKartDiveSound();
        }
        b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(15));
    }else if(b->mTouchNum>=2){
        if(water){
            if(depth>=30.f)landingEffect(3,b,pos);
            else{pos.y=surface;landingEffect(7,b,pos);}
            b->getGame()->_4[4]&=~1u;
        }else if(id!=5){
            unsigned t=id==1||id==2?7:id==3?8:id==4?9:id==6?10:0;
            if(t){pos.y=surface;landingEffect(t,b,pos);}
        }
    }
    if(marked){b->mCarStatus&=~(water?8ULL:0x48ULL);b->getGame()->_4[4]&=~1u;}
}
void J3DEffectMgr::setEffectSplash(CrsGround *ground,int owner,Mtx m){
    auto &p=state<Pool>(_00);
    if(!ground||unsigned(owner)>=p.count||RCMGetManager()->getKartInfo(owner)->isGhostKart()||!p.spray||!p.spray->admit(owner))return;
    int s=ground->getSplashID();if(s==1||s==2)setEffect(1,m,owner);else if(s==3)setEffect(2,m,owner);
}
J3DEffectObj *J3DEffectMgr::setEffectKart(int owner,int type,Mtx m){
    auto &p=state<Pool>(_00);
    if(unsigned(owner)>=p.count)return nullptr;
    if(RCMGetManager()->getKartInfo(owner)->isGhostKart())return nullptr;
    if(type==1){if(p.spray&&p.spray->admit(owner))return setEffect(1,m,owner);return nullptr;}
    if(type==3){
        Ice &i=p.ice[owner];if(!i.prepared)return nullptr;
        i.init();i.active=true;return &i;
    }
    if(type!=4)return nullptr;
    auto h=p.hearts+2*owner;
    if(flight(h).active){
        if(flight(h+1).active){h->init();h[1].init();}
        else ++h;
    }
    h->init();if(!m)return nullptr;PSMTXCopy(m,heartMatrix(h));flight(h).owner=owner;flight(h).active=true;
    return h;
}
void J3DEffectMgr::calc(){
    auto &p=state<Pool>(_00);if(p.spray)p.spray->tick();p.each([](J3DEffectObj &o){o.calc();});
    if(p.spray){int prev=-1;for(int i=p.spray->head;i>=0;){
        auto &s=p.spray->at(i);int next=s.next;if(s.age>=100)p.spray->give(i,prev);else prev=i;i=next;}}
    int prev=-1;for(int i=p.useHead;i>=0;){auto &b=p.bombs[i];int next=b.next;
        if(b.age>=99)returnBomb(p,i,prev);else prev=i;i=next;}
}
void J3DEffectMgr::update(){
    state<Pool>(_00).each([](J3DEffectObj &o){if(o.mModel.getModel())o.update();});
}
void J3DEffectMgr::viewCalc(u32 view){
    state<Pool>(_00).each([&](J3DEffectObj &o){if(o.mModel.getModel())o.mModel.viewCalc(view);});
}
void J3DEffectMgr::setCurrentViewNo(u32 view){
    state<Pool>(_00).each([&](J3DEffectObj &o){if(o.mModel.getModel())o.mModel.setCurrentViewNo(view);});
}
// GM4P01 802497b4..8024a59c. ItemHeart itself selects the colliding item
// and slot; this observer moves the shell, the two traces, and hit sparkle.
J3DEfctHeart::J3DEfctHeart(){onlyinit();}
J3DEfctHeart::~J3DEfctHeart()=default;
void J3DEfctHeart::onlyinit(){new(_f5+3) Flight{};init();}
void J3DEfctHeart::init(){
    auto &f=flight(this);for(auto &p:f.trails)p.release();f.hit.release();
    f=Flight{};_dc=_dd=0;_de=1;_ec=0;_f0=4;_f4=0;mHeartLink=nullptr;
    TVec3f sc(1.2f,1.2f,1.2f);mModel.setBaseScale(sc);
}
void J3DEfctHeart::initFunc_Rolling(){
    auto &f=flight(this);f.angle=u16(unsigned(_f4)<<15);
    auto mgr=GetJPAMgr();if(!mgr)return;
    static const char *const names[2]={"mk_heart_a","mk_heart_b"};
    for(int i=0;i<2;i++)if(auto e=mgr->createEmt(names[i],f.pos)){
        f.trails[i].set(e);e->mpUserWork=(s32)this;e->mParticleCallback=&trailCallback;
    }
}
void J3DEfctHeart::doFunc_Rolling(){
    auto &f=flight(this);f.angle=u16(f.angle+0x708);
    auto &body=ObjUtility::getKartBodyMtx(f.owner);
    const f32 sx=JMASinShort(s16(f.angle)),cz=JMACosShort(s16(f.angle));
    TVec3f radial(150.f*sx,0.f,150.f*cz);
    PSMTXMultVec(body,&radial,&f.pos);
    heartPosition(this);
}
void J3DEfctHeart::setHitStartPos(const ItemObj &obj){
    auto &f=flight(this);TVec3f kart;ObjUtility::getKartPos(f.owner,&kart);
    f.pos=obj.getPos();f.offset.sub(f.pos,kart);
    if(!GetJPAMgr())return;
    auto e=GetJPAMgr()->createEmt("mk_heartHit_a",f.pos);
    if(!e||blockEffect(f.owner,e))return;
    f.hit.set(e);e->setFlag(JPAEMIT_Immortal);e->setScale(obj.mEquipScale*obj.getForceEfctOffsetScale());
}
void J3DEfctHeart::initItemHit(const ItemObj &obj){
    setHitStartPos(obj);auto &f=flight(this);f.time=50;f.jump=.5f*f.time;
}
void J3DEfctHeart::setMoveEfct(ItemObj *item,ItemHeart *heart){
    auto &f=flight(this);
    if(!item){setHeartPhase(this,2);countLost(heart);f.hit.release();return;}
    f.item=item;mHeartLink=heart;setHeartPhase(this,1);
}
void J3DEfctHeart::doPosLerp(TVec3f *out,const TVec3f &dest){
    auto &f=flight(this);TVec3f start;ObjUtility::getKartPos(f.owner,&start);start.add(f.offset);
    float t=float(_ec),u=f.time?t/float(f.time):1.f;if(u>1.f)u=1.f;
    out->set(start.x+(dest.x-start.x)*u,start.y+(dest.y-start.y)*u+(f.jump*t-.5f*t*t),start.z+(dest.z-start.z)*u);
}
void J3DEfctHeart::doFunc_MoveToHand(){
    auto &f=flight(this);
    if(!f.item||f.item->getState()!=9){setHeartPhase(this,2);countLost(mHeartLink);return;}
    doPosLerp(&f.pos,f.item->getPos());heartPosition(this);
    if(_ec>=f.time&&!f.hit.get()){setHeartPhase(this,2);f.item->setStateEquip(true,true);countLost(mHeartLink);}
}
void J3DEfctHeart::doFunc_ColItemDisappear(){
    auto &f=flight(this);f.offset.y+=5.f;ObjUtility::getKartPos(f.owner,&f.pos);f.pos.add(f.offset);
    float sc=1.f-float(_ec)/60.f;heartPosition(this,true,sc>1.f?1.f:sc);
    if(_ec>60&&!f.hit.get()){setHeartPhase(this,2);countLost(mHeartLink);}
}
void J3DEfctHeart::initFunc_Disappear(){
    auto &f=flight(this);for(auto &p:f.trails)p.release();f.active=false;
}
void J3DEfctHeart::calc(){
    auto &f=flight(this);if(!f.active)return;
    if(_de){_de=0;if(_dc==0)initFunc_Rolling();else if(_dc==2)initFunc_Disappear();}
    switch(_dc){case 0:doFunc_Rolling();break;case 1:doFunc_MoveToHand();break;case 3:doFunc_ColItemDisappear();break;}
    ++_ec;
    if(auto e=f.hit.get()){
        TVec3f pos;ObjUtility::getKartPos(f.owner,&pos);pos.add(f.offset);e->setGlobalTranslation(pos);
        if(e->isEnableDeleteEmitter())f.hit.release();
    }
}
void J3DEfctHeart::update(){if(flight(this).active)mModel.update(0);}

// PAL 8023195c..802323b4. The manager's pass selector and each view's
// envelope have separate lifetimes; a new event does not blanket-reset
// unselected views. Only original J2D solids are emitted, no images required.
namespace {
enum { Thunder=1,Demo=3,Bomb=2,Inactive=5 };
enum ViewFlash { VOff,VThunder,VBombNear,VBombFar,VDemo };
struct ScreenColor {u8 r,g,b,a;};
struct ScreenView {ViewFlash kind;unsigned age,end;float strength;ScreenColor c;u8 profile;};
struct Screen {int kind,owner;ScreenView view[4];};
static constexpr u8 ddBombProfile[][6]={
    {0,25,255,255,210,150},{0,25,120,150,255,75},
    {40,20,255,100,100,150},{40,20,100,100,255,150},
    {40,20,100,255,100,150},{40,20,255,255,100,150}
};
static bool stepFlash(ScreenView &v){
    if(v.kind==VOff)return false;
    unsigned t=v.age;
    if(v.kind==VDemo){
        // doDemo clamps its scale at 1, and stays active until reset.
        if(v.age<255)++v.age;
        if(v.strength<1.f){v.strength=float(v.age)/v.end;if(v.strength>1.f)v.strength=1.f;}
        v.c={0,0,0,u8(190.f*v.strength)};
        return true;
    }
    if(v.kind==VThunder || v.kind==VBombNear){
        if(t<3)v.c.a=210; // initial RGB is white.
        else{
            bool thunder=v.kind==VThunder;auto p=ddBombProfile[v.profile];
            unsigned hold=thunder?50:p[0], tail=thunder?15:p[1];
            float fade=t>3+hold?1.f-float(t-(3+hold))/tail:1.f;
            if(thunder)v.c={0,0,0,u8(150.f*fade)};
            else v.c={p[2],p[3],p[4],u8(p[5]*fade)};
        }
    }else{
        float q=255.f*(1.f-float(t)/v.end);
        v.c={255,255,u8(q),u8(v.strength*q)};
    }
    if(++v.age>=v.end)v.kind=VOff;
    return v.kind!=VOff;
}
static void drawFlash(Screen &s,u32 view){
    if(view>=4||s.view[view].kind==VOff)return;
    auto camera=RCMGetCamera(view);if(!camera)return;
    float w=camera->GetVpWidth(),h=camera->GetVpHeight();
    if(w<=0||h<=0)return;
    auto c=s.view[view].c;if(!c.a)return;
    J2DOrthoGraph graph(camera->GetVpPosh(),camera->GetVpPosv(),w,h,-1.f,1.f);
    graph.setOrtho(0,0,w,h,-1.f,1.f);graph.setPort();
    J2DFillBox(0,0,w,h,JUtility::TColor(c.r,c.g,c.b,c.a));
}
static bool drawingCamera(RaceMgr *mgr,int n){
    return mgr && n<mgr->getCameraNumber() && mgr->mConsole && mgr->mConsole[n].isDraw();
}
}
EffectScreenMgr *EffectScreenMgr::ThisMgr;
EffectScreenMgr::EffectScreenMgr():_00{}{new(_00) Screen{};reset();}
void EffectScreenMgr::reset(){state<Screen>(_00)=Screen{Inactive,-1,{}};}
void EffectScreenMgr::calc(){
    auto &s=state<Screen>(_00);bool any=false;
    for(auto &v:s.view)any|=stepFlash(v);
    if(!any){s.kind=Inactive;s.owner=-1;}
}
bool EffectScreenMgr::IsContinue(EffectScreen::ScreenKind kind){return state<Screen>(_00).kind==int(kind);}
void EffectScreenMgr::startDemoScreen(){
    auto &s=state<Screen>(_00);s.kind=Demo;
    auto mgr=RCMGetManager();
    for(int i=0;i<4;++i)if(drawingCamera(mgr,i))s.view[i]={VDemo,0,10,0.f,{0,0,0,0},0};
}
void EffectScreenMgr::flashThunder(int owner){
    auto &s=state<Screen>(_00);s.kind=Thunder;s.owner=owner;
    auto mgr=RCMGetManager();
    for(int i=0;i<4;++i)if(drawingCamera(mgr,i))s.view[i]={VThunder,0,68,1.f,{255,255,255,210},0};
}
void EffectScreenMgr::flashBombExplosion(u8 id,const TVec3f &pos){
    auto &s=state<Screen>(_00);s.kind=Bomb;
    auto mgr=RCMGetManager();if(!mgr)return;
    bool battle=mgr->getRaceMode()==BOMB_BATTLE;
    if(id>=(battle?4u:2u))return; // retail callers pass 0..1 or the four battle-team colours.
    unsigned profile=id+(battle?2:0);
    for(int i=0;i<4;++i)if(drawingCamera(mgr,i)){
        auto cam=RCMGetCamera(i);auto eye=cam?cam->GetCameraPos():nullptr;if(!eye)continue;
        TVec3f delta;delta.sub(*eye,pos);float distance=delta.length();
        auto &v=s.view[i];
        if(distance<3000.f){
            auto p=ddBombProfile[profile];
            v={VBombNear,0,unsigned(3+p[0]+p[1]),1.f,{255,255,255,210},u8(profile)};
        }else if(!battle){
            float strength=1.f-distance/20000.f;if(strength<0.f)strength=0.f;
            // Far bursts leave the previous colour untouched until their first calc.
            v={strength<.005f?VOff:VBombFar,0,7,strength,v.c,u8(profile)};
        }
    }
}
void EffectScreenMgr::draw_demoScreen(u32 view){auto &s=state<Screen>(_00);if(s.kind==Demo)drawFlash(s,view);}
void EffectScreenMgr::draw_middle(u32 view){auto &s=state<Screen>(_00);if(s.kind==Thunder)drawFlash(s,view);}
void EffectScreenMgr::draw(u32 view){auto &s=state<Screen>(_00);if(s.kind!=Demo&&s.kind!=Thunder)drawFlash(s,view);}

namespace {
// Short trails live entirely in stEffectMgr. One GX submission per view,
// with eye-space vertices and depth testing against the course.
struct Puff { TVec3f pos; unsigned age; };
struct Sprite {TVec3f eye;float radius;u8 alpha;};
struct ExhaustLive;
struct Smoke {
    ExhaustLive *live;
    JUTTexture *texture;
    unsigned tick,views,view,count;
    bool stopped[8];
    bool scanned[8],present[8][2],boost[8];
    Mtx outlets[8][2];
    Puff trail[8][2][4];
    Sprite batch[64];
};
static bool scanOriginalOutlets(Smoke &s,int k){
    if(s.scanned[k])return true;
    auto race=RCMGetManager();if(!race||k<0||k>=race->getKartNumber())return false;
    auto loader=race->getKartLoader(k);if(!loader)return false;
    auto ex=loader->getExModelBody();if(!ex->mModelData)return false;auto data=ex->getModelData();if(!data||!data->getJointName())return false;
    for(unsigned side=0;side<2;++side){
        const int i=data->getJointName()->getIndex(side?"ef_exh_r":"ef_exh_l");
        s.present[k][side]=i>=0&&unsigned(i)<data->getJointNum();
        if(s.present[k][side])J3DGetTranslateRotateMtx(data->getJointNodePointer(i)->getTransformInfo(),s.outlets[k][side]);
        else PSMTXIdentity(s.outlets[k][side]); // PAL 80203850/802038A8
    }return s.scanned[k]=true;
}
// First stEffectMgr consumer: original A/Z exhaust, original list/dynamics,
// texture, colors, and quad. Other stEffectMgr emitters remain separate work.
struct StLiveRandom{stRandom *r;float next(){return r->get_ufloat_1();}};
struct StLiveTable{
 float sinAt(unsigned i)const{return JMath::sincosTable_.sinShort(s16(i<<5));}
 float cosAt(unsigned i)const{return JMath::sincosTable_.cosShort(s16(i<<5));}
};
struct StLiveSeed{double operator()(double x)const{return ddCameraGekkoSeedForView(x);}};
struct StLiveVectors {
 template<class R> void unit(R&r,const u8*e,float v[3])const{ddSt::emitterDirection(r,e,StLiveTable{},StLiveSeed{},v);}
 template<class R> void area(R&r,bool plane,float v[3])const{if(plane)ddSt::planar(r,1.f,StLiveTable{},v);else ddSt::sphere(r,1.f,StLiveTable{},v);}
};
static float stLiveMagnitude(const TVec3f &v){
 float n=ddSt::exactSnpFma(v.z,v.z,v.x*v.x)+v.y*v.y;if(n<=0.f)return n;
 double r=ddCameraGekkoSeedForView(n);
 uint64_t x;memcpy(&x,&r,8);x=(x&0xfffffffff8000000ULL)+(x&0x8000000ULL);double rounded;memcpy(&rounded,&x,8);
 float sq=float(r*rounded),half=float(r*.5);
 return n*(half*(-ddSt::exactSnpFma(sq,n,-3.f)));
}

// PAL 80204B54/80204F18/80205298. The sustained tyre emission is
// independent of charge and of the JPA one-shot on a fresh button edge.
struct TireInput64 {
    bool held,pressed,allowed;
    float speed;
    bool request()const{return allowed&&(held||pressed)&&__builtin_fabsf(speed)>15.f;}
    bool release()const{return !held||__builtin_fabsf(speed)<=15.f;}
};
static TireInput64 tireInput64(KartCtrl *ctrl,RaceMgr *race,int k,bool water){
    auto body=ctrl->getKartBody(k);auto pad=ctrl->getKartPad(k);
    if(!body||!pad)return {};
    auto cont=ctrl->GetDriveCont(k);if(!cont)return {};
    unsigned mask=pad->mTrigL|pad->mTrigR;
    bool allowed=!water&&!race->isRaceEnd()&&!race->isKartGoal(k)&&
       (body->mGameStatus&0x2000)&&!(body->mCarStatus&(1ULL<<49));
    return {cont->testButton(mask),cont->testTrigger(mask),allowed,ctrl->GetCarSpeed(k)};
}
extern "C" int ddReadPassengerGround(unsigned,unsigned,unsigned*,unsigned*,float*);
struct ExhaustLive{
 const u8 *a=nullptr,*z=nullptr;JUTTexture* tex=nullptr;
 ddSt::Pool<800,200> pool;
 ddSt::ExhaustCallbackState callback[16];
 u8 params[16][216],accel[8][16];
 bool initialized[16]{};
 // The active emitter references are cancelled on a stage switch; old
 // particles stay in the shared pool until their original lifetime ends.
 const u8 *sparkA[19]{},*sparkZ[19]{};JUTTexture *sparkTex=nullptr;
 struct SparkActive{u8 param[216];u8 owner=0,side=0,stage=0,age=0;};
 SparkActive spark[184]{};
 u8 sparkRef[8][2]{},lastStage[8]{};
 u8 sparkOrder[184]{};unsigned sparkN=0;

 // Reuse the same 184 dynamic slots and PAL grouped active list. Tag 4 is
 // common type 9, separate from spark phases 1..3. Each rear wheel
 // owns one active reference. Detached nodes retain their live particles.
 struct GroundFx {u8 attr,index,clip;JUTTexture *tex;};GroundFx drag[13]{};u8 dragN=0,dragRef[8]{};
 struct DragObs {unsigned a,i;float p[3];int mode;};DragObs dragObs[8]{};
 int dragCourse=-1;ResTIMG* dragImages[3]{};JUTTexture *dragTextures[3]{};
 bool loadDrag(){
  auto r=RCMGetManager();if(!r||r->getConsoleNumber()!=1||!r->getCourse()){dragCourse=-1;dragN=0;return false;}
  unsigned course=r->getCourse()->getCourseID();if(dragCourse==int(course))return dragN!=0;
  dragN=0;dragCourse=int(course);
  switch(course){case 0x21:case 0x22:case 0x23:case 0x24:case 0x25:case 0x26:case 0x28:case 0x29:case 0x2a:case 0x2b:case 0x2c:case 0x2d:case 0x2f:case 0x31:case 0x32:case 0x33:break;default:return false;}
  auto k=static_cast<const u8*>(resource("/Effect/EffectData.kel"));if(!k)return false;
  unsigned bytes=ResMgr::getResSize(ResMgr::mcArcMRAM,k);const u8* end=k+bytes;
  while(end-k>=2){const unsigned id=k[0],rows=k[1];k+=2;if(id==255||unsigned(end-k)<174*rows)break;
   if(id!=course){k+=174*rows;continue;}

   unsigned n=0;
   auto src=[](const u8*name)->void*{
    char path[33]="/Effect/";unsigned i=0;while(i<24&&name[i]){u8 c=name[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='.'))return nullptr;path[8+i++]=c;}
    if(!i||i==24)return nullptr;path[8+i]=0;return const_cast<void*>(resource(path));
   };
   for(unsigned j=0;j<rows;j++,k+=174){if(k[2]!=20)continue;
    if(n>=13||k[0]>=20||k[1]>=20||k[172]||k[173]>1)return false;
    auto a=static_cast<const u8*>(src(k+3)),z=static_cast<const u8*>(src(k+27));auto img=static_cast<ResTIMG*>(src(k+147));
    if(!img)return false;
    const u8* ends[2]={a,z};for(auto b:ends)if(!b||ResMgr::getResSize(ResMgr::mcArcMRAM,b)!=216||
     ddSt::be16(b+182)!=0x1001||b[184]!=3||b[185]||b[186]||b[187]||memcmp(b+168,b+171,3))return false;
    unsigned t=0;while(t<3&&dragImages[t]&&dragImages[t]!=img)++t;if(t==3)return false;if(!dragImages[t]){auto tx=new JUTTexture(img);if(!tx)return false;dragImages[t]=img;dragTextures[t]=tx;}
    drag[n]={k[0],k[1],k[173],dragTextures[t]};sparkA[6+n]=a;sparkZ[6+n]=z;++n;
   }
   dragN=n;return dragN!=0;
  }return false;
 }
 void prepareGround(KartCtrl *ctrl,RaceMgr*r,unsigned k,bool wet,unsigned physicalSeat){
  if(!dragN)return;
  auto &o=dragObs[k];auto &ref=dragRef[k];o.mode=ddReadPassengerGround(k,physicalSeat,&o.a,&o.i,o.p);
  if(!o.mode){if(ref!=255)release64(ref);return;}
  if(ref!=255){auto &old=drag[spark[ref].stage-7];if(wet||o.a!=old.attr||o.i!=old.index)release64(ref);else return;}
  if(o.i>=20||o.a>=20||(o.a==17&&wet)||r->getKartInfo(k)->isGhostKart())return;
  // Real loader replaces an existing attr/variant index with the last matching KEL record.
  for(unsigned i=dragN;i>0;--i){auto &rec=drag[i-1];if(rec.attr!=o.a||rec.index!=o.i)continue;
   if(!rec.clip||visible68(ctrl,r,k))attach64(k,0,7+i-1,ref);return;}
 }
 void drawGround(unsigned slot,const float* view,unsigned count){
  auto &e=spark[slot];drag[e.stage-7].tex->load(GX_TEXMAP0);auto p=e.param;
  GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_RASC,GX_CC_C0,GX_CC_TEXC,GX_CC_ZERO);
  GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_SET);
  GXSetTevColor(GX_TEVREG0,{p[168],p[169],p[170],255});GXBegin(GX_QUADS,GX_VTXFMT0,4*count);
  for(auto k=pool.emitter[16+slot].head;k!=pool.nil;k=pool.slots[k].next){
   auto b=pool.slots[k].bytes;auto dp=ddSt::drawParams(b,p);u8 c[8]{};ddSt::billboardColors(b,p,c,true,dp.alpha);
   float m[12];ddSt::billboardMatrix(m,view,b,StLiveTable{},dp.width,dp.height,false);
   for(unsigned v=0;v<4;++v){
    const float x=v<2?50.f:-50.f,y=(v==0||v==3)?50.f:-50.f;
    ddSnpFullVertex(ddSt::exactSnpFma(y,m[1],ddSt::exactSnpFma(x,m[0],m[3])),ddSt::exactSnpFma(y,m[5],ddSt::exactSnpFma(x,m[4],m[7])),m[11], ((u32)(c[4])<<24)|((u32)(c[5])<<16)|((u32)(c[6])<<8)|(u8)(dp.alpha),v<2?1.f:0.f,v==1||v==2?1.f:0.f);
   }
  }GXEnd();sparkTex->load(GX_TEXMAP0);
 }

 u8 sideRef103[8][2]{};
 bool side103=false;
 void loadSide103(){
    if(!spinTex101)return; // same original BTI; single-view authored KEL gate already passed.
    auto q=static_cast<const u8*>(resource("/Effect/EffectData.kel"));
    if(!q||ResMgr::getResSize(ResMgr::mcArcMRAM,q)<2+16*174||q[0]||q[1]!=16)return;
    const u8 *r=q+2+174*9;
    if(r[0]!=255||r[1]||r[2]!=14||r[172]||r[173]!=1||
       memcmp(r+3,"tireSpin01_a.snp",17)||memcmp(r+27,"tireSpin01_z.snp",17)||memcmp(r+147,"mk_splash.bti",14))return;
    auto a=static_cast<const u8*>(resource("/Effect/tireSpin01_a.snp"));
    auto z=static_cast<const u8*>(resource("/Effect/tireSpin01_z.snp"));
    const u8 *ends[]={a,z};
    for(auto p:ends)if(!p||ResMgr::getResSize(ResMgr::mcArcMRAM,p)!=216||
        ddSt::be16(p+182)!=0xc821||p[184]!=3||p[185]!=1||p[186]!=1||p[187]||
        memcmp(p+168,p+171,3)||memcmp(p+174,p+177,3))return;
    if(memcmp(a+168,z+168,12))return;
    sparkA[5]=a;sparkZ[5]=z;side103=true;
 }
 u8 spinRef101[8][2]{};
 JUTTexture *spinTex101=nullptr;
 void loadSpin101(){
    auto race=RCMGetManager();if(!race||race->getConsoleNumber()!=1||!clipDrift68)return;
    auto q=static_cast<const u8*>(resource("/Effect/EffectData.kel"));
    if(!q||ResMgr::getResSize(ResMgr::mcArcMRAM,q)<2+16*174||q[0]||q[1]!=16)return;
    const u8 *r=q+2+174*15;
    if(r[0]!=255||r[1]||r[2]!=24||r[172]||r[173]!=1||
      memcmp(r+3,"spinTurn_a.snp",15)||memcmp(r+27,"spinTurn_z.snp",15)||memcmp(r+147,"mk_splash.bti",14))return;
    auto a=static_cast<const u8*>(resource("/Effect/spinTurn_a.snp"));
    auto z=static_cast<const u8*>(resource("/Effect/spinTurn_z.snp"));
    const u8 *ends[]={a,z};
    for(auto p:ends)if(!p||ResMgr::getResSize(ResMgr::mcArcMRAM,p)!=216||
      ddSt::be16(p+182)!=0x4831||p[184]!=3||p[185]!=1||p[186]!=1||p[187]||
      memcmp(p+168,p+171,3)||memcmp(p+174,p+177,3))return;
    if(memcmp(a+168,z+168,12))return;
    auto img=static_cast<ResTIMG*>(resource("/Effect/mk_splash.bti"));
    if(img){spinTex101=new JUTTexture(img);sparkA[4]=a;sparkZ[4]=z;}
 }
 u8 tireRef64[8][2]{};
 JUTTexture *tireTex64=nullptr;
 void loadTire64(){
   if(!RCMGetManager()||RCMGetManager()->getConsoleNumber()!=1)return;
   sparkA[3]=static_cast<const u8*>(resource("/Effect/driftsmoke01_a.snp"));
   sparkZ[3]=static_cast<const u8*>(resource("/Effect/driftsmoke01_z.snp"));
   const u8 *ends[]={sparkA[3],sparkZ[3]};
   for(auto p:ends)if(!p||ResMgr::getResSize(ResMgr::mcArcMRAM,p)<216||
     ddSt::be16(p+182)!=0x821||p[184]!=3||p[185]!=1||p[186]!=1||p[187])return;
   auto img=static_cast<ResTIMG*>(resource("/Effect/mk_particle0.bti"));
   if(img)tireTex64=new JUTTexture(img);
 }
 // PAL 80225F04 cart-to-camera-cart range, not a screen-space cull.
 bool clipDrift68=false;
 unsigned clipCount68=0;
 u8 clipMemo68[8]{}; // zero unknown; 1 visible; 2 distant this tick
 void loadClip68(){
   clipDrift68=false;
   auto race=RCMGetManager();if(!race||race->getConsoleNumber()!=1)return;
   const auto *q=static_cast<const u8*>(resource("/Effect/EffectData.kel"));
   if(!q)return;unsigned sz=ResMgr::getResSize(ResMgr::mcArcMRAM,q);
   if(sz<2||q[0]!=0||q[1]<6||sz<2u+174u*q[1])return;
   const u8 rows[]={1,2,3,5},types[]={3,4,5,9};
   for(unsigned i=0;i<4;++i){const u8 *r=q+2+174*rows[i];
      if(r[0]!=255||r[2]!=types[i]||r[172]!=0||r[173]!=1)return;}
   clipDrift68=true;
 }
 bool visible68(KartCtrl*ctrl,RaceMgr*r,int k){
   if(!clipDrift68||k<0||unsigned(k)>=clipCount68)return true;
   auto &memo=clipMemo68[k];if(memo)return memo==1;
   if(r->getKartInfo(k)->getPad(0)||ctrl->CheckCamera(k)){memo=1;return true;}
   const auto&m=ObjUtility::getKartBodyMtx(k);
   for(unsigned n=0;n<clipCount68;++n)if(ctrl->CheckCamera(n)){
     const auto&c=ObjUtility::getKartBodyMtx(n);
     // Original PSVECDistance vs PSVECMag accumulation order differs. Rotate
     // lanes for stLiveMagnitude to get (dx*dx + dy*dy) fused, then add dz*dz.
     TVec3f delta(m[1][3]-c[1][3],m[2][3]-c[2][3],m[0][3]-c[0][3]);
     if(!(stLiveMagnitude(delta)>5000.f)){memo=1;return true;}
   }
   memo=2;return false;
 }
 void attach64(int k,unsigned side,unsigned tag,u8 &ref){
   if(ref!=255||sparkN>=184)return;
   unsigned slot=0;while(slot<184&&spark[slot].stage)++slot;if(slot>=184)return;
   auto &e=spark[slot];memcpy(e.param,sparkA[tag-1],216);e.owner=k;e.side=side;e.stage=tag;e.age=0;
   pool.emitter[16+slot]={};ref=slot;
   // PAL 80202CA4: equal KEL groups prepend within the group; unseen
   // groups append. All four admitted tags map to distinct KEL groups.
   unsigned pos=0;while(pos<sparkN&&spark[sparkOrder[pos]].stage!=tag)++pos;
   memmove(sparkOrder+pos+1,sparkOrder+pos,sparkN-pos);sparkOrder[pos]=slot;++sparkN;
 }
 void release64(u8 &ref){
   auto p=spark[ref].param;ddSt::put16(p+182,ddSt::be16(p+182)|0x200);ref=255;
 }
 void loadSparks(){
   static const char *const aNames[]={"/Effect/driftYN_a01.snp","/Effect/driftON_a01.snp","/Effect/driftRN_a01.snp"};
   static const char *const zNames[]={"/Effect/driftYN_z01.snp","/Effect/driftON_z01.snp","/Effect/driftRN_z01.snp"};
   for(unsigned i=0;i<3;i++){
      sparkA[i]=static_cast<const u8*>(resource(aNames[i]));sparkZ[i]=static_cast<const u8*>(resource(zNames[i]));
      const u8 *pairs[]={sparkA[i],sparkZ[i]};for(auto p:pairs)if(!p||ResMgr::getResSize(ResMgr::mcArcMRAM,p)<216||p[184]!=3||p[185]!=1||p[186]!=1||p[187]!=2||ddSt::be16(p+182)!=0xc021)return;
   }
   auto img=static_cast<ResTIMG*>(resource("/Effect/mk_bash.bti"));if(img)sparkTex=new JUTTexture(img);
 }
 void resetSparks(){memset(spark,0,sizeof spark);memset(sparkRef,255,sizeof sparkRef);memset(tireRef64,255,sizeof tireRef64);memset(spinRef101,255,sizeof spinRef101);memset(sideRef103,255,sizeof sideRef103);memset(dragRef,255,sizeof dragRef);memset(lastStage,0,sizeof lastStage);sparkN=0;}
 void prepareSparks(KartCtrl *ctrl,RaceMgr *race,int count){
   clipCount68=count<0?0:count>8?8:count;memset(clipMemo68,0,sizeof clipMemo68);
   if(!sparkTex)return;
   for(int k=0;k<count;k++){
     auto body=ctrl->getKartBody(k);if(!body||!body->mBodyModel)continue;
     auto phase=unsigned(ctrl->GetDriftCnt(k));bool enabled=bool(body->mCarStatus&3);
     auto ground=ctrl->GetBodyGround(k);auto kid=unsigned(race->getKartInfo(k)->getKartID());
     bool water=ground&&ddSt::sparkWaterSuppress(ground->getAttribute(),kid,ctrl->GetWaterHeight(k));
     bool suppress=ddSt::sparkSuppress(enabled,race->isKartGoal(k),body->mGameStatus,body->mCarStatus,water);
     // Original side-force sample (802b141c) reads body tire-G X directly.
     const float force103=side103?__builtin_fabsf(body->mTireG.x):0.f;
     const bool driveSpin101=(body->mCarStatus&8)!=0;
     const bool active103=side103&&(force103>=50.f||sideRef103[k][0]!=255||sideRef103[k][1]!=255);
     const bool active101=spinTex101&&(driveSpin101||spinRef101[k][0]!=255||spinRef101[k][1]!=255);
     const bool wheelOwner103=(active101||active103)&&!race->getKartInfo(k)->isGhostKart();
     auto tire64=tireTex64?tireInput64(ctrl,race,k,water):TireInput64{};
     for(unsigned side=0;side<2;side++){
       u8 &ref=sparkRef[k][side];auto r=ddSt::sparkSwitch(phase,lastStage[k],enabled,suppress,ref!=255);
       if(r.retire)release64(ref);
       auto &smoke=tireRef64[k][side];
       if(smoke!=255&&tire64.release())release64(smoke);
       if(r.request&&ref==255&&phase>=1&&phase<=3&&visible68(ctrl,race,k))attach64(k,side,phase,ref);
       if(tire64.request())for(unsigned wheel=0;wheel<2;wheel++){
          auto &target=tireRef64[k][wheel];TVec3f pos;
          if(target==255&&ctrl->GetTirePos(k,3-wheel,&pos)&&visible68(ctrl,race,k))attach64(k,wheel,4,target);
       }
       // 80204d8c,80205184: separate rear-wheel owners; creation isn't view-clipped.
       if(wheelOwner103&&active103){
         auto &sideG=sideRef103[k][side];const bool noSide=water||enabled;
         if(sideG!=255){
           if(noSide||force103<50.f||(body->mCarStatus&(1ULL<<49)))release64(sideG);
         }else if(force103>=50.f&&!noSide&&!race->isKartGoal(k)&&!race->isRaceEnd()){
           attach64(k,side,6,sideG);
         }
       }
       if(wheelOwner103&&active101){
         auto &spin=spinRef101[k][side];
         if((body->mCarStatus&8)&&!water){if(spin==255)attach64(k,side,5,spin);}
         else if(spin!=255)release64(spin);
       }
     }
     prepareGround(ctrl,race,k,water,!body->mDriver);
     lastStage[k]=phase;
   }
 }
 static bool far130(RaceMgr *race,KartCtrl *ctrl,int k){
   if(race->getConsoleNumber()!=1||race->getCameraNumber()!=1||race->isRaceModeTA())return false;
   auto info=race->getKartInfo(k);
   if(!info||!info->isComKart()||info->isGhostKart()||info->getPad(0)||ctrl->CheckCamera(k))return false;
   auto cam=race->getCamera(0);auto eye=cam?cam->GetCameraPos():nullptr;
   auto body=ctrl->getKartBody(k);if(!eye||!body)return false;
   const float x=body->mPos.x-eye->x,y=body->mPos.y-eye->y,z=body->mPos.z-eye->z;
   const float d2=x*x+y*y+z*z;
   return __builtin_isfinite(d2)&&d2>=1500.f*1500.f;
 }
 void stepSparks(KartCtrl *ctrl,RaceMgr *race,const float *speed,const TVec3f *vel,StLiveRandom &rnd){
   if(!sparkTex)return;unsigned out=0;
   for(unsigned i=0;i<sparkN;i++){
     unsigned slot=sparkOrder[i],idx=16+slot;auto &e=spark[slot];auto p=e.param;int k=e.owner;
     float scale=ctrl->GetKartScale(k),emitScale=ddSt::sparkKart(unsigned(race->getKartInfo(k)->getKartID())).scale;
     if(!(ddSt::be16(p+182)&0x200)){
       if(e.stage>=7){
        auto &o=dragObs[k];auto &rec=drag[e.stage-7];ddSt::LineInputs i{};i.speed=speed[k];i.inherit=.9f;i.maxSpeed=30.f;i.minSpeed=5.f;i.invRange=.04f;i.notGroundPolicy=.95f;i.keepDirection=true;i.grounded=o.mode==2;
        memcpy(i.position,o.p,12);i.velocity[0]=vel[k].x;i.velocity[1]=vel[k].y;i.velocity[2]=vel[k].z;
        ddSt::lineController(p,sparkA[e.stage-1],sparkZ[e.stage-1],rec.attr==3?0xe:0x212,i);emitScale=1.f;
       }else{
       auto &m=ObjUtility::getKartBodyMtx(k);unsigned kart=unsigned(race->getKartInfo(k)->getKartID());
       float dir[3],up[3]{m[0][1],m[1][1],m[2][1]},forward[3]{m[0][2],m[1][2],m[2][2]};
       const bool smoke64=e.stage==4||e.stage==6,spin101=e.stage==5;
       ddSt::sparkNormalize(up,StLiveSeed{});ddSt::sparkNormalize(forward,StLiveSeed{});
       TVec3f tire;bool grounded=ctrl->GetTirePos(k,e.side?2:3,&tire)!=0;
       ddSt::LineInputs in{};in.inherit=spin101?.25f:.95f;in.keepDirection=true;in.grounded=grounded;
       // 80232F60 uses tyre force, not the driving-speed admission check.
       in.speed=smoke64?__builtin_fabsf(ctrl->GeTireG(k)):speed[k];
       in.maxSpeed=spin101?10.f:smoke64?80.f:60.f;in.minSpeed=spin101?2.f:smoke64?50.f:15.f;
       in.invRange=spin101?.125f:smoke64?1.f/30.f:1.f/45.f;in.notGroundPolicy=(smoke64||spin101)?1.f:3.f;
       float t[3]{tire.x,tire.y,tire.z};
       ddSt::driftPosition(in.position,t,up,forward,(smoke64||spin101)?5.f:0.f,(smoke64||spin101)?-10.f:ddSt::sparkKart(kart).offset,scale);
       in.velocity[0]=vel[k].x;in.velocity[1]=vel[k].y;in.velocity[2]=vel[k].z;
       if(smoke64||spin101)emitScale=1.f;
       else{
          ddSt::sparkDirection(dir,&m[0][0],kart,e.side==1,StLiveSeed{});
          for(unsigned j=0;j<3;j++)ddSt::putF(p+40+4*j,dir[j]);
          unsigned age=e.age;emitScale=ddSt::sparkScale(kart,age);e.age=age;
       }
       ddSt::lineController(p,sparkA[e.stage-1],sparkZ[e.stage-1],(smoke64||spin101)?0x219:0x215,in);
       }
     }
     // Original active-manager 80202B14..64: stop *new* particles off range.
     // Pool::step still advances and releases particles already alive.
     if(e.stage>=7)emitScale=1.f;
     if(clipDrift68){auto f=ddSt::be16(p+182);
       ddSt::put16(p+182,((e.stage>=7&&!drag[e.stage-7].clip)||visible68(ctrl,race,k))?(f&~0x2000u):(f|0x2000u));}
     pool.step(idx,p,scale,emitScale,rnd,StLiveVectors{},e.stage>=4&&e.stage<=6&&far130(race,ctrl,k));
     if((ddSt::be16(p+182)&0x200)&&pool.emitter[idx].head==pool.nil){e.stage=0;continue;}
     sparkOrder[out++]=slot;
   }
   sparkN=out;
 }

 // 802001F8 directional path. SNP 0821 uses the centered bank and a
 // single additive pass. C0 changes over life, so carry it per quad.
 void drawTire64(unsigned slot,const float *view){
   auto e=spark[slot].param;
   tireTex64->load(GX_TEXMAP0);
   GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_ONE,GX_LO_SET);
   GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_RASC,GX_CC_C0,GX_CC_TEXC,GX_CC_ZERO);
   for(auto k=pool.emitter[16+slot].head;k!=pool.nil;k=pool.slots[k].next){
      if(pool.hidden130(k))continue;
      auto p=pool.slots[k].bytes;auto dp=ddSt::drawParams(p,e);
      u8 c[8]{};ddSt::billboardColors(p,e,c,true,dp.alpha);
      float matrix[12];ddSt::directionalMatrix(matrix,view,p,dp.width,dp.height,true,StLiveSeed{});
      GXSetTevColor(GX_TEVREG0,{c[0],c[1],c[2],255});
      GXBegin(GX_QUADS,GX_VTXFMT0,4);
      for(unsigned v=0;v<4;v++){
         float x=v<2?50.f:-50.f,y=(v==0||v==3)?50.f:-50.f;
         ddSnpFullVertex(ddSt::exactSnpFma(y,matrix[1],ddSt::exactSnpFma(x,matrix[0],matrix[3])),
                        ddSt::exactSnpFma(y,matrix[5],ddSt::exactSnpFma(x,matrix[4],matrix[7])),
                        ddSt::exactSnpFma(y,matrix[9],ddSt::exactSnpFma(x,matrix[8],matrix[11])), ((u32)(c[4])<<24)|((u32)(c[5])<<16)|((u32)(c[6])<<8)|(u8)(dp.alpha),v<2?1.f:0.f,v==1||v==2?1.f:0.f);
      }
      GXEnd();
   }
 }
 struct SparkQuad53 {float pos[4][3];u8 r,g,b,a;};
 SparkQuad53 quad53[16];
 void drawSparks(const float *m){
   if(!sparkTex||!sparkN)return;
   Mtx id;PSMTXIdentity(id);GXLoadPosMtxImm(id,0);GXSetCurrentMtx(0);
   GXSetCullMode(GX_CULL_NONE);GXSetZMode(GX_TRUE,GX_LEQUAL,GX_FALSE);GXSetZCompLoc(GX_FALSE);GXSetAlphaUpdate(GX_FALSE);
   GXSetAlphaCompare(GX_GREATER,0,GX_AOP_OR,GX_GREATER,0);
   GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_ONE,GX_LO_SET);
   GXSetNumChans(1);GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
   GXSetNumIndStages(0);GXSetNumTevStages(1);GXSetNumTexGens(1);
   GXSetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
   GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
   GXSetTevDirect(GX_TEVSTAGE0);GXSetTevSwapModeTable(GX_TEV_SWAP0,GX_CH_RED,GX_CH_GREEN,GX_CH_BLUE,GX_CH_ALPHA);GXSetTevSwapMode(GX_TEVSTAGE0,GX_TEV_SWAP0,GX_TEV_SWAP0);
   GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_RASC,GX_CC_C0,GX_CC_TEXC,GX_CC_ZERO);
   GXSetTevAlphaIn(GX_TEVSTAGE0,GX_CA_ZERO,GX_CA_TEXA,GX_CA_RASA,GX_CA_ZERO);
   GXSetTevColorOp(GX_TEVSTAGE0,GX_TEV_ADD,GX_TB_ZERO,GX_CS_SCALE_1,GX_TRUE,GX_TEVPREV);
   GXSetTevAlphaOp(GX_TEVSTAGE0,GX_TEV_ADD,GX_TB_ZERO,GX_CS_SCALE_1,GX_TRUE,GX_TEVPREV);
   sparkTex->load(GX_TEXMAP0);
   GXClearVtxDesc();GXSetVtxDesc(GX_VA_POS,GX_DIRECT);GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
   GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_F32,0);
   // 801FFC18 uses the 0x4000 flag for two passes per emitter:
   // dark normal-alpha underlay, then additive dual-colour pass. A
   // following emitter may overlap it, so do not reorder passes.
   for(unsigned i=0;i<sparkN;i++){
     unsigned slot=sparkOrder[i];auto &e=spark[slot];unsigned stage=e.stage-1,count=0;
     for(auto k=pool.emitter[16+slot].head;k!=pool.nil;k=pool.slots[k].next)if(!pool.hidden130(k))++count;
     if(!count)continue;
     if(e.stage>=7){drawGround(slot,m,count);continue;}
     if(stage==3){drawTire64(slot,m);sparkTex->load(GX_TEXMAP0);continue;}
     const bool spin101=stage==4||stage==5;
     if(spin101)spinTex101->load(GX_TEXMAP0);
     auto a=sparkA[stage];
     GXSetTevColor(GX_TEVREG0,{a[168],a[169],a[170],255});
     for(unsigned pass=0;pass<2;pass++){
       GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,pass?GX_BL_ONE:GX_BL_INVSRCALPHA,GX_LO_SET);
       if(pass)GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_RASC,GX_CC_C0,GX_CC_TEXC,GX_CC_ZERO);
       else GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_ZERO,GX_CC_ZERO,GX_CC_ZERO,GX_CC_RASC);
       GXBegin(GX_QUADS,GX_VTXFMT0,4*count);
       // 0xC021: Y follows velocity. The bank's local Y spans 0..100.
       // YN/ON/RN have constant C0 over life at both A and Z endpoints.
       // The existing vertex C1/alpha and ordered dual pass remain live.
       auto k53=pool.visible130(pool.emitter[16+slot].head);
       // Same camera and emitter across the two passes. Reuse vertices in
       // order, then continue normally for particles outside the cache.
       if(pass){
         for(unsigned j=0;j<16&&k53!=pool.nil;++j,k53=pool.visible130(pool.slots[k53].next)){
           const auto &q=quad53[j];
           for(unsigned v=0;v<4;v++){
             ddSnpFullVertex(q.pos[v][0],q.pos[v][1],q.pos[v][2], ((u32)(q.r)<<24)|((u32)(q.g)<<16)|((u32)(q.b)<<8)|(u8)(q.a),v<2?1.f:0.f,v==1||v==2?1.f:0.f);
           }
         }
       }
       for(unsigned j=0;k53!=pool.nil;k53=pool.visible130(pool.slots[k53].next),++j){
          auto p=pool.slots[k53].bytes;auto dp=ddSt::drawParams(p,e.param);u8 color[8]{};
          if(pass||j<16)ddSt::billboardColors(p,e.param,color,true,dp.alpha);
          float matrix[12];ddSt::directionalMatrix(matrix,m,p,dp.width,dp.height,true,StLiveSeed{});
          const bool retain=!pass&&j<16;
          if(retain){auto &q=quad53[j];q.r=color[4];q.g=color[5];q.b=color[6];q.a=dp.alpha;}
          for(unsigned v=0;v<4;v++){
            float x=v<2?50.f:-50.f,y=spin101?((v==0||v==3)?50.f:-50.f):((v==0||v==3)?100.f:0.f);
            const float px=ddSt::exactSnpFma(y,matrix[1],ddSt::exactSnpFma(x,matrix[0],matrix[3]));
            const float py=ddSt::exactSnpFma(y,matrix[5],ddSt::exactSnpFma(x,matrix[4],matrix[7]));
            const float pz=ddSt::exactSnpFma(y,matrix[9],ddSt::exactSnpFma(x,matrix[8],matrix[11]));
            if(retain){auto *q=quad53[j].pos[v];q[0]=px;q[1]=py;q[2]=pz;}
            ddSnpFullVertex(px,py,pz, ((u32)(pass?color[4]:e.param[192])<<24)|((u32)(pass?color[5]:e.param[193])<<16)|((u32)(pass?color[6]:e.param[194])<<8)|(u8)(dp.alpha),v<2?1.f:0.f,v==1||v==2?1.f:0.f);
          }
       }
       GXEnd();
     }
     if(spin101)sparkTex->load(GX_TEXMAP0);
   }
   GXSetAlphaUpdate(GX_TRUE);
 }

 bool load(){
   a=static_cast<const u8*>(resource("/Effect/smoke01_a.snp"));
   z=static_cast<const u8*>(resource("/Effect/smoke01_z.snp"));
   auto img=static_cast<ResTIMG*>(resource("/Effect/mk_smoke_s.bti"));
   if(!a||!z||!img||ResMgr::getResSize(ResMgr::mcArcMRAM,a)<216||ResMgr::getResSize(ResMgr::mcArcMRAM,z)<216)return false;
   if(a[184]!=3||a[185]||a[186]||a[187]||ddSt::be16(a+182)!=1||z[184]!=3||z[185]||z[186]||z[187]||ddSt::be16(z+182)!=1)return false;
   for(unsigned j=168;j<174;j++)if(a[j]!=250||z[j]!=250)return false;
   tex=new JUTTexture(img);loadSparks();loadTire64();loadClip68();loadSpin101();loadSide103();return tex!=nullptr;
 }
 void reset(){pool.reset();resetSparks();loadDrag();memset(accel,0,sizeof(accel));memset(initialized,0,sizeof(initialized));for(auto &s:callback)s={};}
 void calc(Smoke &sm){
   auto ctrl=GetKartCtrl();auto race=RCMGetManager();if(!ctrl||!race||!stRandom::sRndMgr[3])return;
   int count=race->getKartNumber();if(count>8)count=8;
   float speed[8]{};TVec3f vel[8];
   for(int k=0;k<count;k++){
     auto body=ctrl->getKartBody(k);if(!body)continue;
     ctrl->GetKartEffctVel(k,&vel[k]);speed[k]=stLiveMagnitude(vel[k]);
     bool aDown=false,bDown=false;
     if(race->getKartInfo(k)->isComKart())aDown=ddRetailExhaustRivalAccel(ctrl->getKartEnemy(k));
     else {auto pad=ctrl->getKartPad(k);if(pad){aDown=(pad->mDriverButton&pad->mAccelBtn)!=0;bDown=(pad->mDriverButton&pad->mBtnB)!=0;}}
     ddSt::exhaustAccelCounter(accel[k],aDown,bDown,speed[k]);
   }
   StLiveRandom rnd{stGetRnd(3)};
   prepareSparks(ctrl,race,count);stepSparks(ctrl,race,speed,vel,rnd);
   // Original common emitter list prepends each exhaust: reverse cart/side order.
   for(int k=count-1;k>=0;k--){
     if(race->getRaceMode()==BALLOON_BATTLE && race->getKartChecker(k)->tstDead()){
       for(unsigned j=2*k;j<2*k+2;++j){
         pool.retire247(j);initialized[j]=false;callback[j]={};
       }
       continue;
     }
     auto body=ctrl->getKartBody(k);if(!body||!body->mBodyModel||!scanOriginalOutlets(sm,k))continue;
     const bool distant130=far130(race,ctrl,k);
     for(int side=1;side>=0;--side){
       if(!sm.present[k][side])continue;int idx=2*k+side;auto *p=params[idx];
       if(!initialized[idx]){memcpy(p,a,216);initialized[idx]=true;callback[idx]={};}
       Mtx m;PSMTXConcat(ObjUtility::getKartBodyMtx(k),sm.outlets[k][side],m);
       ddSt::ExhaustInputs i{};
       for(unsigned j=0;j<3;j++){i.pos[j]=m[j][3];i.direction[j]=m[j][2];}
       i.velocity[0]=vel[k].x;i.velocity[1]=vel[k].y;i.velocity[2]=vel[k].z;
       i.speed=speed[k];i.rpm=ctrl->GetKartRpm(k);i.water=ctrl->GetWaterHeight(k);i.accel=ddSt::beF(accel[k]);
       i.driveFlag=(body->mCarStatus&(1ULL<<32))!=0;i.ableStart=race->isAbleStart();i.stop=sm.stopped[k];i.raceEnd=race->isRaceEnd();i.ghost=race->getKartInfo(k)->isGhostKart();
       ddSt::exhaustCallback(p,a,z,callback[idx],i);
       pool.step(idx,p,ctrl->GetKartScale(k),1.f,rnd,StLiveVectors{},distant130);
     }
   }
 }
 void draw(u32 view){
   auto cam=RCMGetCamera(view);if(!tex||!cam)return;auto m=cam->GetMtx();if(!m)return;
   drawSparks(&m[0][0]);
   unsigned count=0;for(unsigned j=0;j<16;j++)for(auto k=pool.emitter[j].head;k!=pool.nil;k=pool.slots[k].next)if(!pool.hidden130(k))++count;
   if(!count)return;
   Mtx id;PSMTXIdentity(id);GXLoadPosMtxImm(id,0);GXSetCurrentMtx(0);
   GXSetCullMode(GX_CULL_NONE);GXSetZMode(GX_TRUE,GX_LEQUAL,GX_FALSE);
   GXSetZCompLoc(GX_FALSE);GXSetAlphaUpdate(GX_FALSE);
   GXSetAlphaCompare(GX_GREATER,0,GX_AOP_OR,GX_GREATER,0);
   GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_SET);
   GXSetNumChans(1);GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
   GXSetNumIndStages(0);GXSetNumTevStages(1);GXSetNumTexGens(1);
   GXSetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
   GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
   GXSetTevDirect(GX_TEVSTAGE0);GXSetTevSwapModeTable(GX_TEV_SWAP0,GX_CH_RED,GX_CH_GREEN,GX_CH_BLUE,GX_CH_ALPHA);GXSetTevSwapMode(GX_TEVSTAGE0,GX_TEV_SWAP0,GX_TEV_SWAP0);
   GXSetTevColor(GX_TEVREG0,{250,250,250,255});
   // Original color C1+C0 interpolation via the intensity sample. C0 is
   // constant for every smoke particle; variable C1 and A0 move to raster.
   GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_RASC,GX_CC_C0,GX_CC_TEXC,GX_CC_ZERO);
   GXSetTevAlphaIn(GX_TEVSTAGE0,GX_CA_ZERO,GX_CA_TEXA,GX_CA_RASA,GX_CA_ZERO);
   GXSetTevColorOp(GX_TEVSTAGE0,GX_TEV_ADD,GX_TB_ZERO,GX_CS_SCALE_1,GX_TRUE,GX_TEVPREV);
   GXSetTevAlphaOp(GX_TEVSTAGE0,GX_TEV_ADD,GX_TB_ZERO,GX_CS_SCALE_1,GX_TRUE,GX_TEVPREV);
   tex->load(GX_TEXMAP0);
   GXClearVtxDesc();GXSetVtxDesc(GX_VA_POS,GX_DIRECT);GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
   GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
   GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
   GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_F32,0);
   GXBegin(GX_QUADS,GX_VTXFMT0,4*count);
   for(int j=15;j>=0;j--)for(auto k=pool.emitter[j].head;k!=pool.nil;k=pool.slots[k].next){
     if(pool.hidden130(k))continue;
     auto *p=pool.slots[k].bytes;auto *e=params[j];auto dp=ddSt::drawParams(p,e);
     u8 color[8]{};ddSt::billboardColors(p,e,color,true,dp.alpha);
     float matrix[12];ddSt::billboardMatrix(matrix,&m[0][0],p,StLiveTable{},dp.width,dp.height,false);
     // Actual PAL indexed quad 50/-50 and UV order.
     for(unsigned v=0;v<4;v++){
       float x=v<2?50.f:-50.f,y=(v==0||v==3)?50.f:-50.f;
       ddSnpFullVertex(ddSt::exactSnpFma(y,matrix[1],ddSt::exactSnpFma(x,matrix[0],matrix[3])),ddSt::exactSnpFma(y,matrix[5],ddSt::exactSnpFma(x,matrix[4],matrix[7])),matrix[11], ((u32)(color[4])<<24)|((u32)(color[5])<<16)|((u32)(color[6])<<8)|(u8)(dp.alpha),v<2?1.f:0.f,v==1||v==2?1.f:0.f);
     }
   }
   GXEnd();GXSetAlphaUpdate(GX_TRUE);
 }
};

static_assert(sizeof(Smoke)<=sizeof(stEffectMgr::_00));
}
stEffectMgr *stEffectMgr::mMgr;
stEffectMgr::stEffectMgr():_00{}{new(_00) Smoke{};}
void stEffectMgr::init(){
    auto &s=state<Smoke>(_00);
    if(!s.texture){
        auto image=static_cast<ResTIMG*>(resource("/Effect/mk_smoke.bti"));
        if(image)s.texture=new JUTTexture(image);
    }
    if(!s.live){auto p=new ExhaustLive();if(p&&p->load())s.live=p;else delete p;}
    reset();
}
void stEffectMgr::createModel(JKRSolidHeap *,u32 views){
    auto &s=state<Smoke>(_00);
    s.views=views?views:1;if(s.live)s.live->loadDrag();
    s.view=~0u;
    s.count=0;
}
void stEffectMgr::reset(){
    auto &s=state<Smoke>(_00);
    s.count=s.tick=0;s.view=~0u;if(s.live)s.live->reset();
    for(auto &b:s.stopped)b=false;
    for(auto &t:s.trail)for(auto &side:t)for(auto &p:side)p.age=0;
    for(auto &x:s.scanned)x=false;
    for(auto &x:s.boost)x=false;
}
void stEffectMgr::setExhaustStopFlg(int kart,bool stop){
    if(unsigned(kart)<8)state<Smoke>(_00).stopped[kart]=stop;
}
void stEffectMgr::calc(){
    auto &s=state<Smoke>(_00);
    ++s.tick;
    // PAL 802048fc precedes 80204b54 for each kart; share the loop,
    // checking water admission before its own drift-trigger event.
    if(auto ctrl=GetKartCtrl())if(auto race=RCMGetManager()){
        const TVec3f zero(0.f,0.f,0.f);
        for(int k=0;k<race->getKartNumber();++k){
            auto body=ctrl->getKartBody(k);if(!body)continue;
            if(!race->getKartInfo(k)->isGhostKart()){
                auto g=ctrl->GetBodyGround(k);if(g&&g->getAttribute()==17){
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(33),k,zero,0);
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(34),k,zero,0);
                }
            }
            // 80204cd4..80204f90: fresh L/R press above 15 km/h on a grounded rear tire.
            auto pad=ctrl->getKartPad(k);
            if(!pad||!body||!(body->mGameStatus&0x2000)||
               (body->mCarStatus&0x2000000000000ULL)||
               (race->getConsoleNumber()!=1&&(race->getKartInfo(k)->isComKart()||
                  __builtin_fabsf(ctrl->GetCarSpeed(k))<=15.f)))continue;
            auto input=ctrl->GetDriveCont(k);
            if(!input||!input->testTrigger(pad->mTrigL|pad->mTrigR))continue;
            // PAL: fresh 16/17 uses the live driving pad, not the roster pad.
            // Goal, race end and the authored water-height gate also apply to the one-shot.
            if(race->getConsoleNumber()==1){
                if(!(__builtin_fabsf(ctrl->GetCarSpeed(k))>15.f)||race->isKartGoal(k)||race->isRaceEnd())continue;
                auto *g=ctrl->GetBodyGround(k);
                if(g&&g->getAttribute()==17&&ddSt::sparkWaterSuppress(17,
                    unsigned(race->getKartInfo(k)->getKartID()),ctrl->GetWaterHeight(k)))continue;
            }
            for(int side=0;side<2;side++){
                TVec3f pos;
                if(ctrl->GetTirePos(k,3-side,&pos))
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(16+side),k,pos,side);
            }
        }
    }
    if(!GetKartCtrl())return;
    // PAL 80203800 and 8020483c. Some karts have only one outlet.
    for(int k=0;k<8&&k<RCMGetManager()->getKartNumber();k++){
        auto body=GetKartCtrl()->getKartBody(k);
        if(!body||!body->mBodyModel)continue;
        if(!scanOriginalOutlets(s,k))continue;
        bool boost=(body->mCarStatus&0x8000)&&!s.stopped[k];
        // With the live pool, reset clears the fallback puffs and no code
        // reopens them. Only the boost rising edge consumes these matrices.
        if(s.live&&(!boost||s.boost[k])){s.boost[k]=boost;continue;}
        for(int side=0;side<2;side++){
            if(!s.present[k][side])continue;
            auto &trail=s.trail[k][side];
            for(auto &p:trail)if(p.age){
                if(++p.age>16)p.age=0;
                else p.pos.y+=1.8f;
            }
            if(s.stopped[k]||(!boost&&((s.tick+k)&3)))continue;
            Mtx outlet;
            PSMTXConcat(ObjUtility::getKartBodyMtx(k),s.outlets[k][side],outlet);
            TVec3f pos(outlet[0][3],outlet[1][3],outlet[2][3]);
            if(boost&&!s.boost[k]){
                for(int type=29;type<=30;type++)
                    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(type),k,pos,side);
            }
            if(s.live||!s.texture||boost||__builtin_fabsf(body->mSpeed)<1)continue;
            auto &p=trail[(s.tick>>2)&3];
            p.pos=pos;
            p.age=1;
        }
        s.boost[k]=boost;
    }
    if(s.live)s.live->calc(s);
}
void stEffectMgr::update(){
    auto &s=state<Smoke>(_00);
    s.view=~0u;s.count=0;
}
void stEffectMgr::viewCalc(u32 view){
    auto &s=state<Smoke>(_00);
    s.count=0;s.view=view;
    if(!s.texture||view>=s.views)return;
    auto m=RCMGetCamera(view)->GetMtx();
    for(auto &t:s.trail)for(auto &side:t)for(auto &p:side)if(p.age){
        Sprite &b=s.batch[s.count];
        PSMTXMultVec(m,&p.pos,&b.eye);
        if(b.eye.z>=-40||b.eye.z<-4000||__builtin_fabsf(b.eye.x)>-b.eye.z||__builtin_fabsf(b.eye.y)>-b.eye.z)continue;
        b.radius=8+p.age;
        b.alpha=5*(17-p.age);
        ++s.count;
    }
}
void stEffectMgr::setCurrentViewNo(u32 view){
    if(state<Smoke>(_00).view!=view)viewCalc(view);
}
void stEffectMgr::draw(u32 view){
    setCurrentViewNo(view);
    auto &s=state<Smoke>(_00);
    if(s.live){s.live->draw(view);return;}
    if(!s.count)return;
    Mtx m;PSMTXIdentity(m);
    GXLoadPosMtxImm(m,0);GXSetCurrentMtx(0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE,GX_LEQUAL,GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_SET);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
    GXSetNumIndStages(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0,GX_MODULATE);
    s.texture->load(GX_TEXMAP0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS,GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_U8,0);
    GXBegin(GX_QUADS,GX_VTXFMT0,4*s.count);
    for(unsigned i=0;i<s.count;i++){
        auto &b=s.batch[i];
        for(unsigned j=0;j<4;j++){
            bool u=j==1||j==2,v=j>=2;
            GXPosition3f32(b.eye.x+(u?b.radius:-b.radius),b.eye.y+(v?-b.radius:b.radius),b.eye.z);
            GXColor4u8(255,255,255,b.alpha);
            GXTexCoord2u8(u,v);
        }
    }
    GXEnd();
}

// GM4P01 80203758/8020483c. Null output tests authored outlet
// presence; non-null retrieves the actual matrix (absent = identity local).
// setExhaustStopFlg suppresses the smoke producer, never this pose.
extern "C" bool ddRetailExhaustMatrix(int k,int side,Mtx out){
    auto mgr=GetStEfctMgr();if(!mgr||unsigned(k)>=8||unsigned(side)>1)return false;
    auto &s=state<Smoke>(mgr->_00);if(!scanOriginalOutlets(s,k))return false;
    if(!out)return s.present[k][side];
    const auto m=ObjUtility::getKartBodyMtx(k);if(!m)return false;
    PSMTXConcat(m,s.outlets[k][side],out);return true;
}

// PAL 8020646c: called by normal & golden mushroom before the race-state
// boost gate. Use the authored outlet world translations and skip absences.
void stEffectMgr::createKinokoDashEmt(int k){
 for(int side=0;side<2;++side)if(ddRetailExhaustMatrix(k,side,nullptr)){
  Mtx m;if(!ddRetailExhaustMatrix(k,side,m))continue;
  TVec3f p(m[0][3],m[1][3],m[2][3]);JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(31),k,p,u8(side));
 }
}
