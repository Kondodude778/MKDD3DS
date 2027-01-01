/* Private projection-domain proof, conservative, no fixed global LOD. Each xyz field already expressed as display pixels or positive reciprocal clip W, u/v are original GX texel units. For each actual eye triangle reject near singularity, clipping or mixed derivative dominance. Return 1 solely for screen-Y dominant at both native and original sample pitch, 0 otherwise. This isn't a release installer. */
#include <math.h>
typedef struct { float x,y,q,u,v; } DPoint;
typedef struct { float g[2][3],w[3],n[2][3]; } DPlane;
static float iceMin159(float a,float b){return a<b?a:b;} static float iceMax159(float a,float b){return a>b?a:b;}
static int snowYTri(const DPoint a[3]){
 float dx1=a[1].x-a[0].x,dx2=a[2].x-a[0].x,dy1=a[1].y-a[0].y,dy2=a[2].y-a[0].y,d=dx1*dy2-dx2*dy1;
 if(!(fabsf(d)>1.f&&fabsf(d)<1e7f))return 0;
 float inv=1.f/d;DPlane p;float c[3][3];for(int i=0;i<3;i++){
   if(!(a[i].q>1e-5f&&a[i].q<0.1f&&fabsf(a[i].x)<2000.f&&fabsf(a[i].y)<2000.f&&fabsf(a[i].u)<8192.f&&fabsf(a[i].v)<8192.f))return 0;
   c[0][i]=a[i].q;c[1][i]=a[i].q*(a[i].u-a[0].u);c[2][i]=a[i].q*(a[i].v-a[0].v);
 }
 for(int k=0;k<3;k++){float z1=c[k][1]-c[k][0],z2=c[k][2]-c[k][0];p.g[0][k]=(z1*dy2-z2*dy1)*inv;p.g[1][k]=(dx1*z2-dx2*z1)*inv;}
 float qext=3.f*(fabsf(p.g[0][0])+fabsf(p.g[1][0]));float qlo=iceMin159(c[0][0],iceMin159(c[0][1],c[0][2]))-qext,qhi=iceMax159(c[0][0],iceMax159(c[0][1],c[0][2]))+qext;
 if(!(qlo>1.e-5f&&qhi<.2f))return 0;
 float bound[2][2];
 for(int ax=0;ax<2;ax++)for(int k=1;k<3;k++){
  float b=p.g[ax][k],h=p.g[ax][0],lo=1e30f,hi=-1e30f;for(int i=0;i<3;i++){const float z=b*c[0][i]-h*c[k][i];lo=iceMin159(lo,z);hi=iceMax159(hi,z);}
  int other=1-ax;float nsl=b*p.g[other][0]-h*p.g[other][k];
  float ext=3.f*fabsf(nsl);lo-=ext;hi+=ext;
  bound[ax][k-1]=ax==0?iceMax159(fabsf(lo),fabsf(hi)) : iceMax159(0.f,iceMax159(lo,-hi));
 }
 /* Correct both endpoints used by all forward and backward quad finite differences, with large safety margin for binary32 roundoff. Sx/Sy=(400/608)/(240/448)=70/57. */
 float factor=(70.f/57.f)*1.025f*qhi*qhi/(qlo*qlo);
 float a0=bound[0][0]*factor,a1=bound[0][1]*factor,b0=bound[1][0],b1=bound[1][1];
 return iceMax159(a0,a1)<iceMax159(b0,b1) && a0*a0+a1*a1<b0*b0+b1*b1;
}

static int ddIceSolve159(const EP157 *base,const EV157 *view,EyeValues157*out,int sign,int cheap){
 /* Finite single matrix owner; camera projection independently constrained to usual GX perspective. */
 for(int j=0;j<5;j++){
  DPoint bound[3];double x[3],y[3],q[3],w[3],c[3][3],grad[3];
  for(int i=0;i<3;i++){const EP157*p=base+3*j+i;double xyz[3];
   for(int a=0;a<3;a++){const float*m=view->m+4*a;xyz[a]=(double)m[0]*p->p[0]+(double)m[1]*p->p[1]+(double)m[2]*p->p[2]+m[3];}
   w[i]=-xyz[2];if(!(w[i]>10.&&w[i]<100000.))return 0;q[i]=1./w[i];
   x[i]=(1.+(xyz[0]*view->px)*q[i])*304.;y[i]=(1.-(xyz[1]*view->py)*q[i])*224.;
   c[i][0]=q[i]*p->u;c[i][1]=q[i]*p->v;c[i][2]=q[i];
   bound[i]=(DPoint){x[i]*(400.f/608.f),y[i]*(240.f/448.f),q[i],p->u*256.,p->v*128.};
  }
  if(!snowYTri(bound))return 0;
  double x1=x[1]-x[0],x2=x[2]-x[0],y1=y[1]-y[0],y2=y[2]-y[0],det=x1*y2-x2*y1;
  if(!(fabs(det)>.0001))return 0;
  if(cheap){double g1=(y2-x2)*(sign/(12.*det)),g2=(x1-y1)*(sign/(12.*det));for(int a=0;a<3;a++)grad[a]=(c[1][a]-c[0][a])*g1+(c[2][a]-c[0][a])*g2;}
  else for(int a=0;a<3;a++){double f1=c[1][a]-c[0][a],f2=c[2][a]-c[0][a];grad[a]=((f1*y2-f2*y1)/det+(x1*f2-x2*f1)/det)*(sign/12.);}
  for(int i=0;i<3;i++){double den=1.+w[i]*grad[2],rw=1./den;if(!(rw>.75&&rw<1.25))return 0;const EP157*p=base+3*j+i;EyeValues157*o=out+3*j+i;
   if(cheap){o->u=(p->u+w[i]*grad[0])*rw;o->v=(p->v+w[i]*grad[1])*rw;}
   else{o->u=(p->u+w[i]*grad[0])/den;o->v=(p->v+w[i]*grad[1])/den;}o->relativeW=rw-1.;}
 }return 1;
}
