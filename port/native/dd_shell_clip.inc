/* Clip shell geometry in homogeneous camera space, preserving independent
 * un-divided UV and secondary STQ; perspective interpolation occurs only
 * after clipping. Unclipped triangles can be emitted with shared indices by
 * callers. Return 0 for fully clipped geometry, -1 on invalid bounds. */
#include <math.h>
typedef struct{float pos[4],v[5];} ShellClipV;
static float dist(const ShellClipV*a,int n){switch(n){
 case 0:return a->pos[3]+a->pos[0];case 1:return a->pos[3]-a->pos[0];
 case 2:return a->pos[3]+a->pos[1];case 3:return a->pos[3]-a->pos[1];
 case 4:return -a->pos[2];default:return a->pos[2]+a->pos[3];}}
int ddShellClip(const ShellClipV*tri,ShellClipV*out){
 if(!tri||!out)return -1;
 ShellClipV p[10],q[10];int n=3;
 for(int i=0;i<3;i++){p[i]=tri[i];for(int k=0;k<4;k++)if(!isfinite(p[i].pos[k]))return -1;
  for(int k=0;k<5;k++)if(!isfinite(p[i].v[k]))return -1;}
 for(int plane=0;plane<6;plane++){
  int wn=0;for(int i=0;i<n;i++){const ShellClipV*a=p+(i+n-1)%n,*b=p+i;float d0=dist(a,plane),d1=dist(b,plane);
   if((d0<0)!=(d1<0)&&d0!=0.f&&d1!=0.f){if(wn>=9)return -1;float t=d0/(d0-d1);
    for(int j=0;j<4;j++)q[wn].pos[j]=a->pos[j]+(b->pos[j]-a->pos[j])*t;
    for(int j=0;j<5;j++)q[wn].v[j]=a->v[j]+(b->v[j]-a->v[j])*t;wn++;}
   if(d1>=0){if(wn>=9)return -1;q[wn++]=*b;}
  }
  if(wn<3)return 0;n=wn;for(int i=0;i<n;i++)p[i]=q[i];
 }
 for(int i=0;i<n;i++){if(!(p[i].pos[3]>0))return -1;out[i]=p[i];}return n;
}
