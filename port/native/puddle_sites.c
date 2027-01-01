/* Numerical site generator for the original Waluigi water path. No GPU draws here.
 * Clip coordinates are supplied only after the caller evaluates the actual frame's
 * view/projection; preserve the original continuous UV per triangle when clipping.
 * One-pixel conservative domain can be requested for a projected-page guard. */
#include <stdint.h>
#include <math.h>
#include "puddle_api.h"
#include <string.h>
typedef DDPuddleV WV;typedef DDPuddleSite WSite;
typedef struct{double a,b,c;} Triple;
typedef struct{double c[4];} Clip;
typedef struct{double x,y;} XY;
static Triple cr(Triple a,Triple b){return (Triple){a.b*b.c-a.c*b.b,a.c*b.a-a.a*b.c,a.a*b.b-a.b*b.a};}
static double dot(Triple a,Triple b){return (a.a*b.a+a.b*b.b)+a.c*b.c;}
static double dist(Clip a,int p){if(p<4)return a.c[3]+a.c[p/2]*(p%2?-1.:1.);return p==4?a.c[3]+a.c[2]:-a.c[2];}
static int poly(const WV *v[3],Clip*p){
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)p[i].c[j]=v[i]->c[j];int n=3;Clip t[12];
 for(int b=0;b<6;b++){
  /* J217 plane classification. Preserve polygon ordering and the original mixed-plane math. */
  double ds[12]; int in=0;
  for(int j=0;j<n;j++){ds[j]=dist(p[j],b);in+=ds[j]>=0;}
  if(in==n)continue;
  int used=0;for(int j=0;j<n;j++){int next=(j+1==n?0:j+1);Clip a=p[j],z=p[next];double d=ds[j],e=ds[next];
   if(d>=0)t[used++]=a;if((d<0)!=(e<0)){double k=d/(d-e);for(int l=0;l<4;l++)t[used].c[l]=a.c[l]+k*(z.c[l]-a.c[l]);++used;}
   if(used>10)return -1;
  }n=used;if(n<3)return 0;for(int j=0;j<n;j++)p[j]=t[j];
 }return n;
}
static int walkPuddle(const WV*vertices,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,
 unsigned W,unsigned H,unsigned halo,WSite*out,unsigned cap,DDPuddleStream*stream,unsigned ymin,unsigned ymax){
 if(!vertices||!ix||!srt||W<1||W>400||H<1||H>240||nt>640||halo>16)return -1;unsigned sz=0;const double guard=(double)halo/16.;const unsigned boxHalo=halo?1:0;
 for(unsigned tri=0;tri<nt;tri++){
  const WV*v[3];Triple screen[3],co[3];for(unsigned j=0;j<3;j++){
   unsigned id=ix[3*tri+j];if(id>=nv)return -1;v[j]=vertices+id;const double*c=v[j]->c;screen[j]=(Triple){(c[3]+c[0])*(.5*W),(c[3]-c[1])*(.5*H),c[3]};}
  for(int j=0;j<3;j++)co[j]=cr(screen[(j+1)%3],screen[(j+2)%3]);
  double ar=dot(screen[0],co[0]);int behind=!(ar>1e-12);if(behind&&(!halo||!(ar< -1e-12)))continue; /* PAL original backface cull2 and positive screen winding */
  Clip clipped[12];int n=poly(v,clipped);if(n<0)return -1;if(!n)continue;XY p[12];double xl=W,xr=0,yt=H,yb=0;
  for(int j=0;j<n;j++){if(!(clipped[j].c[3]>0))return -1;double x=(1+clipped[j].c[0]/clipped[j].c[3])*.5*W,y=(1-clipped[j].c[1]/clipped[j].c[3])*.5*H;p[j]=(XY){x,y};if(x<xl)xl=x;if(x>xr)xr=x;if(y<yt)yt=y;if(y>yb)yb=y;}
  if(behind){
   /* A 1/16 snapped triangle can change orientation when projected almost edge-on.
      The real GPU still owns winding/cull. Provision an independent halo only
      if a conservative quarter-pixel perturbation could flip the original projected polygon.
      This also repairs a witnessed tiny Waluigi shape19 face13 on the starting camera. */
   double twice=0,edge=0;for(int j=0;j<n;j++){XY a=p[j],b=p[j+1==n?0:j+1];twice+=a.x*b.y-a.y*b.x;edge+=fabs(a.x-b.x)+fabs(a.y-b.y);}
   if(fabs(twice)>.5*edge+.5*n)continue;
   for(int j=0;j<n/2;j++){XY a=p[j];p[j]=p[n-1-j];p[n-1-j]=a;}
   for(int j=0;j<3;j++){co[j].a=-co[j].a;co[j].b=-co[j].b;co[j].c=-co[j].c;}
  }
  Triple us={0},vt={0},dn={0};for(int j=0;j<3;j++){
   us.a+=co[j].a*v[j]->u;us.b+=co[j].b*v[j]->u;us.c+=co[j].c*v[j]->u;
   vt.a+=co[j].a*v[j]->v;vt.b+=co[j].b*v[j]->v;vt.c+=co[j].c*v[j]->v;
   dn.a+=co[j].a;dn.b+=co[j].b;dn.c+=co[j].c;
  }
  int y0=(int)floor(yt-.5)-boxHalo,y1=(int)ceil(yb+.5)+boxHalo,x0=(int)floor(xl-.5)-boxHalo,x1=(int)ceil(xr+.5)+boxHalo;
  if(y0<0)y0=0;if(y1>(int)H)y1=H;if(x0<0)x0=0;if(x1>(int)W)x1=W;
  if(y0<(int)ymin)y0=(int)ymin;if(y1>(int)ymax)y1=(int)ymax;
  if(y0>=y1)continue;
  /* Reuse dead clip storage for invariant edge deltas and guard. */
  for(int j=0;j<n;j++){
   XY a=p[j],b=p[j+1==n?0:j+1];double dx=b.x-a.x,dy=b.y-a.y;
   clipped[j].c[0]=dx;clipped[j].c[1]=dy;clipped[j].c[2]=guard*(fabs(dx)+fabs(dy));
  }
  for(int y=y0;y<y1;y++){
   double py=y+.5,lower=x0+.5,upper=x1-.5;int none=0;
   for(int j=0;j<n;j++){
    XY a=p[j];double dx=clipped[j].c[0],dy=clipped[j].c[1];
    if(dx==0&&dy==0)continue;double c=dx*(py-a.y)+clipped[j].c[2];
    if(!dy){if(c<0||(!halo&&c==0&&dx<0)){none=1;break;}continue;}
    double bound=a.x+c/dy;
    if(dy>0){if(bound<upper)upper=bound;}else{if(bound>lower)lower=bound;}
   }
   if(none||lower>upper)continue;int l=(int)ceil(lower-.5),r=(int)floor(upper-.5);
   if(l<x0)l=x0;if(r>=x1)r=x1-1;
   /* During a guarded survey every center on this integer span is covered
    * except for the positive reciprocal-W cut. Its affine form on a fixed row
    * is monotone: retain the same per-pixel predicate, binary-search at most
    * one crossing. The bounding rectangle needs only the surviving endpoints. */
   if(halo&&stream&&!stream->out&&!out&&l<=r){
    int A=l,B=r;
    int la=dn.a*(A+.5)+dn.b*py+dn.c>0,lb=dn.a*(B+.5)+dn.b*py+dn.c>0;
    if(!la&&!lb)continue;
    if(la!=lb){int a=A,b=B;while(b-a>1){int mid=a+(b-a)/2;if((dn.a*(mid+.5)+dn.b*py+dn.c>0)==la)a=mid;else b=mid;}if(la)B=a;else A=b;}
    if(stream->plan){
     DDPuddlePlan*plan=stream->plan;if(plan->n<plan->cap)plan->items[plan->n++]=(DDPuddleSpan){tri,y,A,B};else plan->overflow=1;
    }
    ddPuddleAtlasExpand(stream->rect+tri,A,y);if(B!=A)ddPuddleAtlasExpand(stream->rect+tri,B,y);sz+=(unsigned)(B-A+1);continue;
   }
   if(halo&&stream&&stream->out&&!out&&l<=r){
    int A=l,B=r;const double yW=dn.b*py,yU=us.b*py,yV=vt.b*py;
    double aW=dn.a*(A+.5)+yW+dn.c,bW=dn.a*(B+.5)+yW+dn.c;
    int la=aW>0,lb=bW>0;if(!la&&!lb)continue;
    if(la!=lb){int a=A,b=B;while(b-a>1){int mid=a+(b-a)/2;if((dn.a*(mid+.5)+yW+dn.c>0)==la)a=mid;else b=mid;}
      if(la)B=a;else A=b;aW=dn.a*(A+.5)+yW+dn.c;bW=dn.a*(B+.5)+yW+dn.c;}
    /* Vertical clipping can put a halo center just across the projective horizon.
       Certify over the full row, not merely one sample: affine extrema lie at
       endpoints; enlarge the numerator bound and deflate denominator with a
       conservative binary64 rounding allowance before taking a coarse 32-K ratio. */
    const double E=0x1p-48,pxA=A+.5,pxB=B+.5;
    const double wLow=fmin(aW,bW)-E*(fabs(dn.a)*pxB+fabs(yW)+fabs(dn.c)+1);
    const double uHigh=fmax(fabs(us.a*pxA+yU+us.c),fabs(us.a*pxB+yU+us.c))+E*(fabs(us.a)*pxB+fabs(yU)+fabs(us.c)+1);
    const double vHigh=fmax(fabs(vt.a*pxA+yV+vt.c),fabs(vt.a*pxB+yV+vt.c))+E*(fabs(vt.a)*pxB+fabs(yV)+fabs(vt.c)+1);
    const DDPuddleRect*q=stream->rect+tri;const DDPuddleAtlas*pg=stream->page;
    if(wLow>0&&uHigh<32760.*wLow&&vHigh<32760.*wLow&&fabs(srt[0])+fabs(srt[4])<=1.5&&fabs(srt[1])+fabs(srt[5])<=1.5&&fabs(srt[2])<=16000.&&fabs(srt[3])<=16000.){
      if(!q->used||A<q->x0||B>q->x1||y<q->y0||y>q->y1)return -3;
      unsigned tx=(unsigned)A-q->x0+q->ax,ty=(unsigned)y-q->y0+q->ay;if(tx+(B-A)>=pg->W||ty>=pg->H)return -3;
      uint8_t*d=stream->out+(((ty>>2)*(pg->W>>3)+(tx>>3))*32)+(ty&3)*8+(tx&7);
      if((q->x1-q->x0)>=191 && (unsigned)(1+q->x1-q->x0)*(1+q->y1-q->y0)>=32768){
      /* Exact endpoint intervals for affine / positive-affine texture coordinates:
         roundoff bound includes numerator and denominator cancellation, plus the bound on actual ratios.
         If the rounded continuous endpoints could differ by >=1 half fixed tick, keep the original path. */
      double eN=E*(fmax(fabs(us.a)*pxB+fabs(yU)+fabs(us.c),fabs(vt.a)*pxB+fabs(yV)+fabs(vt.c))+1);
      double eD=E*(fabs(dn.a)*pxB+fabs(yW)+fabs(dn.c)+1);
      int cert=(B-A>=31 && (eN+32760*eD)<wLow*0x1p-18);
      int x=A;unsigned left=8-(tx&7);while(x<=B){
       unsigned n=(unsigned)(B-x+1),block=cert&&n>=16?(n>32?32:n):(n<left?n:left);int solid=-1;
       if(cert&&block>=16){
        DDPuddleST ends[2];for(unsigned end=0;end<2;end++){double px=x+.5+(end?block-1:0),den=dn.a*px+yW+dn.c;
         double u=(us.a*px+yU+us.c)/den,t=(vt.a*px+yV+vt.c)/den;
         double ws=u*srt[0]+t*srt[4]+srt[2],wt=t*srt[1]+u*srt[5]+srt[3];
         ends[end]=(DDPuddleST){(int32_t)(u*16384),(int32_t)(t*16384),(int32_t)(ws*8192),(int32_t)(wt*8192)};
        }solid=ddPuddleCertify(stream->base,stream->warp,stream->coeff,ends,ends+1);
       }
       unsigned remain=block;while(remain){
        unsigned len=remain<left?remain:left;
        if(solid>=0){memset(d,solid,len);x+=(int)len;d+=len;}
        else for(unsigned j=0;j<len;j++,x++){double px=x+.5,den=dn.a*px+yW+dn.c;
         double u=(us.a*px+yU+us.c)/den,t=(vt.a*px+yV+vt.c)/den;
         double ws=u*srt[0]+t*srt[4]+srt[2],wt=t*srt[1]+u*srt[5]+srt[3];
         DDPuddleST st={(int32_t)(u*16384),(int32_t)(t*16384),(int32_t)(ws*8192),(int32_t)(wt*8192)};
         *d++=ddPuddleOriginalLuma(stream->base,stream->warp,&st,stream->coeff);
        }
        remain-=len;left-=len;if(!left&&x<=B){d+=24;left=8;}
       }
      }
      }else{
      int x=A;unsigned left=8-(tx&7);
      for(;;){unsigned len=(unsigned)(B-x+1);if(len>left)len=left;
       for(unsigned j=0;j<len;j++,x++){double px=x+.5;double den=dn.a*px+yW+dn.c;
        double u=(us.a*px+yU+us.c)/den,t=(vt.a*px+yV+vt.c)/den;
        double wS=u*srt[0]+t*srt[4]+srt[2],wT=t*srt[1]+u*srt[5]+srt[3];
        DDPuddleST st={(int32_t)(u*16384),(int32_t)(t*16384),(int32_t)(wS*8192),(int32_t)(wT*8192)};
        *d++=ddPuddleOriginalLuma(stream->base,stream->warp,&st,stream->coeff);
       }
       if(x>B)break;d+=24;left=8;
      }
      }
      sz+=(unsigned)(B-A+1);continue;
    }
   }
   for(int x=l;x<=r;x++){
    double px=x+.5;if(!halo&&(x==l||x==r)){
     int cover=1;for(int j=0;j<n;j++){XY a=p[j],b=p[(j+1)%n];double dx=b.x-a.x,dy=b.y-a.y; if(!dx&&!dy)continue;
      double e=dx*(py-a.y)-dy*(px-a.x);if(e<0||(!e&&!(a.y>b.y||(a.y==b.y&&a.x<b.x)))){cover=0;break;}}
     if(!cover)continue;
    }
    double w=dn.a*px+dn.b*py+dn.c;if(!(w>0))continue;
    if(stream&&!stream->out){ddPuddleAtlasExpand(stream->rect+tri,x,y);++sz;continue;}
    if(out||stream){
     if(out&&sz>=cap)return -2;
     double u=(us.a*px+us.b*py+us.c)/w,t=(vt.a*px+vt.b*py+vt.c)/w;
     double a=u*srt[0]+t*srt[4]+srt[2],b=t*srt[1]+u*srt[5]+srt[3];if(!(fabs(u)<65535&&fabs(t)<65535&&fabs(a)<65535&&fabs(b)<65535))return -1;
     WSite s={{(int32_t)(u*16384),(int32_t)(t*16384),(int32_t)(a*8192),(int32_t)(b*8192)},(uint16_t)tri,(uint16_t)x,(uint16_t)y,0};
     if(out)out[sz]=s;
     if(stream){
      const DDPuddleRect*r=stream->rect+tri;const DDPuddleAtlas*pg=stream->page;
      if(!r->used||x<r->x0||x>r->x1||y<r->y0||y>r->y1)return -3;
      unsigned tx=(unsigned)x-r->x0+r->ax,ty=(unsigned)y-r->y0+r->ay;if(tx>=pg->W||ty>=pg->H)return -3;
      unsigned adr=(((ty>>2)*(pg->W>>3)+(tx>>3))*32)+(ty&3)*8+(tx&7);
      stream->out[adr]=ddPuddleOriginalLuma(stream->base,stream->warp,&s.st,stream->coeff);
     }
    }++sz;
   }
  }
 }return (int)sz;
}

int ddPuddleSites(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,WSite*out,unsigned cap){
 return walkPuddle(v,nv,ix,nt,srt,w,h,halo,out,cap,0,0,h);
}
int ddPuddleStreamRect(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,DDPuddleRect*r,DDPuddleAtlas*pg){
 if(!r||!pg||nt>160)return -1;ddPuddleAtlasClear(r,nt);DDPuddleStream stream={.rect=r};int n=walkPuddle(v,nv,ix,nt,srt,w,h,halo,0,0,&stream,0,h);
 if(n<0)return n;return ddPuddleAtlasPack(r,nt,pg);
}
int ddPuddleStreamFill(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,DDPuddleStream*stream,unsigned capacity){
 if(!stream||!stream->out||!stream->rect||!stream->base||!stream->warp||!stream->page||capacity<stream->page->bytes)return -1;
 memset(stream->out,0,stream->page->bytes);return walkPuddle(v,nv,ix,nt,srt,w,h,halo,0,0,stream,0,h);
}

/* Writes only packed face slots in [first,end); caller owns zeroing immutable-layout atlas
 * and joins both disjoint writers before submitting. No graphics operation on the worker. */
int ddPuddleStreamFillRange(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,DDPuddleStream*src,unsigned capacity,unsigned first,unsigned end){
 if(!src||!src->out||!src->rect||!src->base||!src->warp||!src->page||capacity<src->page->bytes||first>end||end>nt||nt>160)return -1;
 if(first==end)return 0;DDPuddleStream stream=*src;stream.rect=src->rect+first;return walkPuddle(v,nv,ix+3*first,end-first,srt,w,h,halo,0,0,&stream,0,h);
}

int ddPuddleStreamFillY(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,DDPuddleStream*src,unsigned cap,unsigned lo,unsigned hi){
 if(!src||!src->out||!src->rect||!src->base||!src->warp||!src->page||cap<src->page->bytes||lo>hi||hi>h||nt>160)return -1;
 if(lo==hi)return 0;return walkPuddle(v,nv,ix,nt,srt,w,h,halo,0,0,src,lo,hi);
}

int ddPuddleStreamRectPlan(const WV*v,unsigned nv,const uint16_t*ix,unsigned nt,const float*srt,unsigned w,unsigned h,unsigned halo,DDPuddleRect*r,DDPuddleAtlas*pg,DDPuddlePlan*plan){
 if(!plan||!plan->items||!plan->cap)return ddPuddleStreamRect(v,nv,ix,nt,srt,w,h,halo,r,pg);
 if(!r||!pg||nt>160||!halo)return -1;plan->n=plan->overflow=0;ddPuddleAtlasClear(r,nt);DDPuddleStream stream={.rect=r,.page=pg,.plan=plan};
 int n=walkPuddle(v,nv,ix,nt,srt,w,h,halo,0,0,&stream,0,h);if(n<0)return n;return ddPuddleAtlasPack(r,nt,pg);
}
