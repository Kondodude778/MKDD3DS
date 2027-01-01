/* Private ordinary static mesh study. The classifier only produces a source-index subsequence.
   No geometry/texture updates or bit-depth changes. All capacities and owners are checked by the caller. */
#include <stdint.h>
#include <string.h>
enum {D157=16,L157=32};
static const int16_t compass157[D157][2]={{1024,0},{946,392},{724,724},{392,946},{0,1024},{-392,946},{-724,724},{-946,392},{-1024,0},{-946,-392},{-724,-724},{-392,-946},{0,-1024},{392,-946},{724,-724},{946,-392}};
typedef struct{
 uint32_t nt,pitch,first,gen,lastView;int want; unsigned pend,bst,bused,renew;float lo[3],hi[3];int32_t lower[D157],step[D157];uint16_t hist[D157][L157];
 uint8_t *rank;uint16_t*page,*prefix;const uint16_t*src;int key;unsigned pc;
} Bin157;
typedef struct{float d[3],lambda,threshold;int dir;} Half157;
static int rPrep157(Bin157*b,const DDMeshVertex*vs,unsigned nv,const uint16_t*ids,unsigned nt,int32_t*tmp){
 if(!b||!vs||!ids||!tmp||!b->rank||nt<256||nt>21845||nv>65535||!nv)return 0;
 b->nt=nt;b->pitch=(nt+31)&~31u;b->src=ids;b->key=-1;
 for(int a=0;a<3;a++){b->lo[a]=131073.f;b->hi[a]=-131073.f;}
 for(unsigned i=0;i<nt*3;i++){if(ids[i]>=nv)return 0;const float*p=vs[ids[i]].pos;if(p[3]!=0)return 0;for(int a=0;a<3;a++){float v=p[a];if(!(v>=-131072.f&&v<=131072.f))return 0;if(v<b->lo[a])b->lo[a]=v;if(v>b->hi[a])b->hi[a]=v;}}
 for(unsigned k=0;k<D157;k++){
  int lo=0x3fffffff,hi=-0x3fffffff,dx=compass157[k][0],dz=compass157[k][1],slack=(dx>=0?dx:-dx)+(dz>=0?dz:-dz);uint8_t *r=b->rank+k*b->pitch;
  for(unsigned i=0;i<nt;i++){int m=-0x3fffffff;
  #pragma GCC unroll 3
  for(int j=0;j<3;j++){const float*p=vs[ids[3*i+j]].pos;int x=(int)p[0],z=(int)p[2],d=dx*x+dz*z+slack;if(d>m)m=d;}tmp[i]=m;if(m<lo)lo=m;if(m>hi)hi=m;}
  int step=(hi-lo+31)>>5;if(step<=0)step=1;b->lower[k]=lo;b->step[k]=step;unsigned n[33]={};
  // One division per compass direction instead of one per triangle.
  // floor((2^32-1)/step) underestimates 2^32/step by at most one.
  // The high product therefore needs at most one residual correction.
  unsigned stride=(unsigned)step,inv=UINT32_MAX/stride;
  for(unsigned i=0;i<nt;i++){
   unsigned v=(unsigned)(tmp[i]-lo)+stride-1;
   unsigned lev=(unsigned)(((uint64_t)v*inv)>>32);
   lev+=v-lev*stride>=stride;
   r[i]=(uint8_t)lev;n[lev]++;
  }
  unsigned c=0;for(int j=0;j<L157;j++){c+=n[j];b->hist[k][j]=(uint16_t)c;}
 }return 1;
}
/* f and margin use the original 4 certified unmodified lateral clip planes. Only exact dyadic compass directions; residual certificate retested for each chosen bin. */
static int rHalf157(Half157*q,const float f[4],float margin){
 float ax=__builtin_fabsf(f[0]),az=__builtin_fabsf(f[2]);int sector;
 if(az<=ax){sector=az<=ax*0.19921875f?0:az<=ax*0.66796875f?1:2;}
 else{sector=ax<=az*0.19921875f?4:ax<=az*0.66796875f?3:2;}
 int bi=f[0]<0?8-sector:sector;if(f[2]<0)bi=(-bi)&15;
 float best=f[0]*(compass157[bi][0]*(1.f/1024))+f[2]*(compass157[bi][1]*(1.f/1024));
 if(bi<0||!(best>0x1p-10f&&best<=32.f)){q->dir=-1;return 0;}q->dir=bi;q->lambda=best*(1.f/1024);q->d[0]=f[0]-best*(compass157[bi][0]*(1.f/1024));q->d[1]=f[1];q->d[2]=f[2]-best*(compass157[bi][1]*(1.f/1024));q->threshold=-margin-32.f-f[3];return 1;
}
static int rSelect157(const Bin157*b,const Half157 h[4]){
 unsigned winner=0;int key=-1;
 for(int i=0;i<4;i++){const Half157*q=h+i;int k=q->dir;if(k<0)continue;
  float u=q->threshold;for(int a=0;a<3;a++)u-=q->d[a]*(q->d[a]>=0?b->hi[a]:b->lo[a]);
  float a0=(float)b->lower[k]*q->lambda,delta=(float)b->step[k]*q->lambda;
  if(!(a0<u))continue;unsigned lev=0;
  #pragma GCC unroll 5
  for(unsigned adv=16;adv;adv>>=1){unsigned v=lev+adv;if(a0+v*delta<u)lev=v;}
  if(!(q->lambda*(float)(b->lower[k]+(int)lev*b->step[k])<u))continue;
  unsigned count=b->hist[k][lev];if(count>winner){winner=count;key=(k<<5)|lev;}
 }return winner>=64&&winner*16>=b->nt?key:-1;
}
static __attribute__((noinline,noclone)) void copyRefs157(uint16_t *d,const uint16_t*s,unsigned n){
 if(!(((uintptr_t)s^(uintptr_t)d)&2u)){if(((uintptr_t)d&2)&&n){*d++=*s++;--n;}
#if defined(__arm__)&&!defined(__thumb__)
 while(n>=12){__asm__ volatile("ldmia %0!,{r0-r5}\n stmia %1!,{r0-r5}":"+&r"(s),"+&r"(d)::"r0","r1","r2","r3","r4","r5","memory");n-=12;}
#endif
 }
 while(n>=6){unsigned a=s[0],b=s[1],c=s[2],e=s[3],f=s[4],g=s[5];d[0]=a;d[1]=b;d[2]=c;d[3]=e;d[4]=f;d[5]=g;s+=6;d+=6;n-=6;}
 while(n--)*d++=*s++;
}
// rPrep157 stores ranks 0..32. Adding (128-cut) into each byte never
// carries into its neighbour. A set top bit means this triangle survives.
static __attribute__((noinline,noclone)) unsigned partBuild157(Bin157*b,unsigned key,unsigned until){
 if(key>=D157*L157||!b->page||!b->prefix)return 0;
 const uint8_t*r=b->rank+(key>>5)*b->pitch;
 unsigned cut=1+(key&31),bias=0x01010101u*(128-cut),nt=b->nt,used=b->bused;
 for(unsigned st=b->bst;st<until;st+=64){
  unsigned end=st+64;if(end>nt)end=nt;
  b->prefix[st>>6]=(uint16_t)used;
  unsigned run=st,i=st;
  // Advance across homogeneous spans with one decision per 16 ranks.
  while(i+16<=end){
   unsigned a,b1,c,d;
   memcpy(&a,r+i,4);memcpy(&b1,r+i+4,4);memcpy(&c,r+i+8,4);memcpy(&d,r+i+12,4);
   a+=bias;b1+=bias;c+=bias;d+=bias;
   if((~(a&b1&c&d)&0x80808080u)==0){i+=16;continue;}
   if((a|b1|c|d)&0x80808080u)break;
   if(i!=run){copyRefs157(b->page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
   i+=16;run=i;
  }
  while(i+4<=end){
   unsigned u;memcpy(&u,r+i,4);
   unsigned t=u+bias;
   if((~t&0x80808080u)==0){i+=4;continue;}
   if((t&0x80808080u)==0){
    if(i!=run){copyRefs157(b->page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    i+=4;run=i;continue;
   }
   // Mixed quad: each rank is one byte, low lane first on ARM11.
   for(unsigned j=0;j<4;j++,i++,t>>=8)if(!(t&128)){
    if(i==run+1){
     const uint16_t*s=b->src+3*run;uint16_t*d=b->page+used;
     d[0]=s[0];d[1]=s[1];d[2]=s[2];used+=3;
    }else if(i!=run){copyRefs157(b->page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    run=i+1;
   }
  }
  while(i<end){
   if(r[i]<cut){
    if(i==run+1){
     const uint16_t*s=b->src+3*run;uint16_t*d=b->page+used;
     d[0]=s[0];d[1]=s[1];d[2]=s[2];used+=3;
    }else if(i!=run){copyRefs157(b->page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    run=i+1;
   }
   ++i;
  }
  if(end!=run){copyRefs157(b->page+used,b->src+3*run,3*(end-run));used+=3*(end-run);}
 }
 b->bst=until;b->bused=used;
 if(until==nt){b->prefix[(nt+63)>>6]=(uint16_t)used;b->pc=used;}
 return used;
}
static unsigned rPos157(const Bin157*b,unsigned p,unsigned key){
 if(p>=b->nt)return b->pc;
 unsigned count=p&63u,n=b->prefix[p>>6];
 if(!count)return n;
 const uint8_t*r=b->rank+(key>>5)*b->pitch+(p&~63u);
 unsigned lev=key&31,bias=0x01010101u*(127-lev),sum=0;
 // At most 15 complete words, with no carry between lanes when summing.
 while(count>=4){
  unsigned u;memcpy(&u,r,4);
  sum+=((u+bias)>>7)&0x01010101u;
  r+=4;count-=4;
 }
 sum=(sum*0x01010101u)>>24;
 while(count--){sum+=*r++>lev;}
 return n+3*sum;
}
