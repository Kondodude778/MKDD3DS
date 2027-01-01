// Probe only. Clip before this entry: area/edge arithmetic assumes all input
// points are inside 400x240 and depth in [0,1]. Pixel centers are 12.4 fixed,
// with an explicit top-left convention shared by the independent gate.
// Store a winner ID first. Only winning pixels need a later filtered sample.
#include <stdint.h>
typedef struct {int16_t x,y;float z;} P;
static int edge(P a,P b,int x,int y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
static int top(P a,P b){return a.y<b.y||(a.y==b.y&&a.x>b.x);}
static int mn(int a,int b){return a<b?a:b;}static int mx(int a,int b){return a>b?a:b;}
int ddCupWinners(const P*v,unsigned nv,const uint16_t*ix,unsigned n,unsigned w,unsigned h,uint32_t*win,float*depth,unsigned*stats){
 if(!v||!ix||!win||!depth||!stats||!w||!h||w>400||h>240||nv>65536||n%3)return 0;
 for(unsigned k=0;k<nv;k++)if(v[k].x<0||v[k].y<0||v[k].x>16*(int)w||v[k].y>16*(int)h||!(v[k].z>=0&&v[k].z<=1))return 0;
 for(unsigned k=0;k<n;k++)if(ix[k]>=nv)return 0;
 unsigned cover=0,draw=0,probes=0;for(unsigned i=0;i<w*h;i++){win[i]=0;depth[i]=1;}
 for(unsigned t=0;t<n;t+=3){
  P a=v[ix[t]],b=v[ix[t+1]],c=v[ix[t+2]];int ar=edge(a,b,c.x,c.y);if(!ar)continue;if(ar<0){P k=b;b=c;c=k;ar=-ar;}
  int l=mx(0,(mn(a.x,mn(b.x,c.x))-8+15)>>4),r=mn(w-1,(mx(a.x,mx(b.x,c.x))-8)>>4);
  int t0=mx(0,(mn(a.y,mn(b.y,c.y))-8+15)>>4),bot=mn(h-1,(mx(a.y,mx(b.y,c.y))-8)>>4);
  float inv=1.f/ar;const int e0=top(b,c)?0:1,e1=top(c,a)?0:1,e2=top(a,b)?0:1;
  for(int y=t0;y<=bot;y++){int x16=l*16+8,y16=y*16+8;int s0=edge(b,c,x16,y16),s1=edge(c,a,x16,y16),s2=ar-s0-s1;
    for(int x=l;x<=r;x++,s0+=(b.y-c.y)*16,s1+=(c.y-a.y)*16,s2+=(a.y-b.y)*16){
      probes++;if(s0<e0||s1<e1||s2<e2)continue;draw++;
      unsigned p=y*w+x;float z=(s0*a.z+s1*b.z+s2*c.z)*inv;if(z<=depth[p]){cover+=!win[p];win[p]=1+t/3;depth[p]=z;}
    }
  }
 }
 stats[0]=cover;stats[1]=draw;stats[2]=probes;return 1;
}
// Source inputs at the *projected vertex* boundary: positive reciprocal W
// and all four unmodified GX fixed-coordinate numerators (already times iw).
// Geometry/texture matrices, clipper, and depth outside this material remain
// the normal renderer's responsibility. Caller provides a crop, never assumes
// every screen pixel belongs to this cup.
typedef struct {float iw,q[4];} Attr;
typedef struct {int32_t u,v,s,t;} OutUV;
int ddCupFragments(const P*v,const Attr*a,const uint16_t*ix,const uint32_t*win,
                   unsigned w,unsigned h,OutUV*uv,uint32_t*addresses,unsigned lim){
 unsigned n=0;for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++){
  unsigned id=win[j*w+i];if(!id)continue;if(n>=lim)return -1;
  const uint16_t *t=ix+3*(id-1);const P p0=v[t[0]],p1=v[t[1]],p2=v[t[2]];
  const int xx=16*i+8,yy=16*j+8;const float b0=edge(p1,p2,xx,yy),b1=edge(p2,p0,xx,yy),b2=edge(p0,p1,xx,yy);
  const Attr *q0=a+t[0],*q1=a+t[1],*q2=a+t[2];
  const float den=b0*q0->iw+b1*q1->iw+b2*q2->iw;if(den==0)return -1;
  float inv=1.f/den;int32_t f[4];
  for(int k=0;k<4;k++){float x=(b0*q0->q[k]+b1*q1->q[k]+b2*q2->q[k])*inv;if(!(x> -8388608.f&&x<8388608.f))return -1;f[k]=(int32_t)x;}
  uv[n]=(OutUV){f[0],f[1],f[2],f[3]};addresses[n]=j*w+i;n++;
 }
 return (int)n;
}
