/* Private software GX sample evaluator; original vertices/data, never baked substitute art.
   No target writes outside a given original triangle's own atlas tile. */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
typedef struct {double c[4],uv[2],sky[3];} RBV;
typedef struct {int l,t,r,b,ax,ay,used;double eq[3][3];} RBF;
typedef struct {int diag; const uint8_t *sky,*warp,*shade;} RBT;
static inline int rbWrap(int x,int lim,int mir){return mir?(x&lim?(lim-1)-(x&(lim-1)):x&(lim-1)):x&(lim-1);}
static int rbTex(const RBT*t,int map,int x,int y,int channel){
 int w=map?128:512,h=map?128:256;x=rbWrap(x,w,map==2);y=rbWrap(y,h,map==2);
 if(!map){int b=t->sky[((y>>3)*64+(x>>3))*32+(y&7)*4+((x&7)>>1)];return 17*((b>>((~x&1)*4))&15);}
 if(map==1)return t->warp[((y>>2)*16+(x>>3))*32+(y&3)*8+(x&7)];
 const uint8_t*p=t->shade+(((y>>2)*32+(x>>2))*32+(y&3)*8+(x&3)*2);unsigned v=(p[0]<<8)|p[1];int n=channel==1?6:5;v=(v>>(channel==0?11:channel==1?5:0))&((1u<<n)-1);return (v<<(8-n))|(v>>(2*n-8));
}
static int rbFilter(const RBT*t,int map,int x,int y,int c,int lin){
 if(!lin)return rbTex(t,map,x>>7,y>>7,c);
 x-=64;y-=64;int fx=x&127,fy=y&127,s=x>>7,z=y>>7;
 return ((rbTex(t,map,s,z,c)*(128-fx)+rbTex(t,map,s+1,z,c)*fx)*(128-fy)+(rbTex(t,map,s,z+1,c)*(128-fx)+rbTex(t,map,s+1,z+1,c)*fx)*fy)>>14;
}
static inline int rbTev(int a,int b,int c,int d){int k=c+(c>>7);int v=d+((a*(256-k)+b*k+128)>>8);return v<0?0:v>255?255:v;}
static inline unsigned rbSample(const RBT*t,int skyS,int skyT,int indS,int indT,int roadS,int roadT,int linear){
 int warp=rbFilter(t,1,indS,indT,0,linear)-128;int ds=warp*439>>4,dt=warp*341>>4;int sky=rbFilter(t,0,skyS+ds,skyT+dt,0,1);
 int base=rbTev(0,sky,150,0);unsigned q=255;
 for(int c=0;c<3;c++)q|=(unsigned)rbTev(c==2?0:25,200,rbFilter(t,2,roadS+ds,roadT+dt,c,1),base)<<(24-c*8);
 return q;
}
static void rbVertex(RBV*r,const float *p,const float*uv,const float v[3][4],const float pr[4][4],const float m[3][4]){
 double eye[4]={0,0,0,1};for(int i=0;i<3;i++){eye[i]=((v[i][0]*(double)p[0]+v[i][1]*(double)p[1])+v[i][2]*(double)p[2])+v[i][3];r->sky[i]=((m[i][0]*(double)p[0]+m[i][1]*(double)p[1])+m[i][2]*(double)p[2])+m[i][3];}
 for(int i=0;i<4;i++)r->c[i]=((pr[i][0]*eye[0]+pr[i][1]*eye[1])+pr[i][2]*eye[2])+pr[i][3];
 r->uv[0]=uv[0];r->uv[1]=uv[1];
}
static inline double rbD(const double*q,int p){return p<4?q[3]+q[p/2]*(p%2?-1:1):p==4?q[3]+q[2]:-q[2];}
/* Bound only. Final coverage/clip/cull/depth still occurs in PICA on the source triangle. */
static int rbFace(RBF*f,const RBV*a,const RBV*b,const RBV*c){
 const RBV *v[3]={a,b,c};double p[12][4],tmp[12][4],sc[3][3];f->used=0;int n=3;
 for(int j=0;j<3;j++){memcpy(p[j],v[j]->c,32);double w=p[j][3];sc[j][0]=200*(w+p[j][0]);sc[j][1]=120*(w-p[j][1]);sc[j][2]=w;}
 for(int k=0;k<6;k++){
  // On an unclipped triangle the all-in stage just copies the same three vertices.
  if(n==3){
   double x=rbD(p[0],k),y=rbD(p[1],k),z=rbD(p[2],k);
   if(x>=0&&y>=0&&z>=0)continue;
   if(x<0&&y<0&&z<0)return 0;
  }
  int num=0;for(int j=0;j<n;j++){double*u=p[j],*z=p[(j+1)%n],x=rbD(u,k),y=rbD(z,k);if(x>=0)memcpy(tmp[num++],u,32);if((x<0)!=(y<0)){double t=x/(x-y);for(int i=0;i<4;i++)tmp[num][i]=u[i]+(z[i]-u[i])*t;num++;}}if(num<3)return 0;n=num;memcpy(p,tmp,32*n);}
 double l=400,r=0,t=240,bt=0;for(int i=0;i<n;i++){if(!(p[i][3]>0))return 0;double x=200*(1+p[i][0]/p[i][3]),y=120*(1-p[i][1]/p[i][3]);if(x<l)l=x;if(x>r)r=x;if(y<t)t=y;if(y>bt)bt=y;}
 f->l=fmax(0,floor(l)-1);f->r=fmin(399,ceil(r)+1);f->t=fmax(0,floor(t)-1);f->b=fmin(239,ceil(bt)+1);
 for(int j=0;j<3;j++)for(int k=0;k<3;k++){int a=(j+1)%3,b=(j+2)%3,i=(k+1)%3,h=(k+2)%3;f->eq[j][k]=sc[a][i]*sc[b][h]-sc[a][h]*sc[b][i];}
 return f->used=f->r>=f->l&&f->b>=f->t;
}
typedef struct {double e[6][3];} RBE;
static void rbEquations(RBE*e,const RBF*f,const RBV*a,const RBV*b,const RBV*c){
 const RBV*v[3]={a,b,c};memset(e,0,sizeof(*e));for(int k=0;k<3;k++)for(int j=0;j<3;j++){
   e->e[0][k]+=f->eq[j][k];for(int z=0;z<2;z++)e->e[z+1][k]+=f->eq[j][k]*v[j]->uv[z];for(int z=0;z<3;z++)e->e[z+3][k]+=f->eq[j][k]*v[j]->sky[z];}
}
static double rbAt(const double*q,double x,double y){return (q[0]*x+q[1]*y)+q[2];}
static int rbFix(double x){if(!isfinite(x)||x < -2147483647. || x>2147483647.)return 0;return (int)x;}
static void rbST(const RBE*e,const float*m,double x,double y,int*dst){double w=rbAt(e->e[0],x,y);double u=rbAt(e->e[1],x,y)/w,v=rbAt(e->e[2],x,y)/w;
 for(int i=0;i<2;i++)dst[i]=rbFix(((m[4*i]*u+m[4*i+1]*v)+m[4*i+3])*16384.);
}
struct RBDecoded;
static inline unsigned rbSampleFast(struct RBDecoded*,int,int,int,int,int,int,int);
static unsigned rbPixel(struct RBDecoded*d,const RBT*tex,const RBE*e,const float m[3][3][4],int x,int y,int*minf){
 int st[2],base[2],right[2],down[2],rgb[2];rbST(e,m[1][0],x+.5,y+.5,st);int i=x&~1,j=y&~1;rbST(e,m[1][0],i+.5,j+.5,base);rbST(e,m[1][0],i+1.5,j+.5,right);rbST(e,m[1][0],i+.5,j+1.5,down);
 int linear=0;for(int k=0;k<2;k++){long long dx=llabs((long long)base[k]-right[k]),dy=llabs((long long)base[k]-down[k]);if((tex->diag?dx+dy:dx>dy?dx:dy)>=134)linear=1;}
 rbST(e,m[2][0],x+.5,y+.5,rgb);double den=rbAt(e->e[5],x+.5,y+.5);if(den==0)den=rbAt(e->e[0],x+.5,y+.5);
 int sk0=rbFix(65536.*rbAt(e->e[3],x+.5,y+.5)/den),sk1=rbFix(32768.*rbAt(e->e[4],x+.5,y+.5)/den);if(minf)*minf=linear;
 return rbSampleFast(d,sk0,sk1,st[0],st[1],rgb[0],rgb[1],linear);
}
