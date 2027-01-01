/* Original simple-model shell draw. Generate a cropped reflective-luma
 * texture only, never replace actual PICA lighting, diffuse/fog or model.
 * Persistent scratch bounded; no grow on per-pixel basis. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "mesh.h"
#include "dd_shell_field.inc"
#include "dd_shell_clip.inc"
#include "dd_shell_sparse.inc"
#include "dd_shell_cover.inc"
typedef struct{
 unsigned W,H,left,top,viewL,viewT,viewW,viewH,cropW,cropH,fragments,candidates,edgeProbes;
 const uint8_t* bytes; /* GX I8 including cleared padding, CPU cache key supplied by renderer */
} ShellPage;
enum {skTri=640,skV=768,maxClips=9*skTri,maxIx=21*skTri};
typedef struct {ShellClipV clip;} ShellVertex;
#include "dd_shell_rows.inc"
static struct{
 ShellVertex *input;P*pos;FieldAttr*attr;uint16_t*ix;
 unsigned nInput,nPos,nAttr,nIx;
 unsigned triCapacity;SRTri*tri;SRRow*row;
 unsigned long pgcap;uint8_t*page;
} scratch;
static void*shGrow(void*p,unsigned*cap,unsigned n,unsigned bytes,unsigned maximum){
 if(n<=*cap)return p;if(n>maximum)return NULL;
 unsigned want=*cap?*cap:32;while(want<n&&want<maximum)want=want>maximum/2?maximum:2*want;
 void*x=realloc(p,(size_t)bytes*want);if(x)*cap=want;return x;
}
#define ENSURE(member,capacity,n,top) do{void *p=shGrow(scratch.member,&scratch.capacity,n,sizeof(*scratch.member),top);if(!p)return 0;scratch.member=p;}while(0)
static int texPow2(unsigned n){int k=8;while(k<(int)n)k*=2;return k;}
static float sdot4(const float a[4],const float b[4]){return ((a[0]*b[0]+a[1]*b[1])+a[2]*b[2])+a[3]*b[3];}
static int toScreen(const ShellClipV*v,P*pos,FieldAttr*a,unsigned L,unsigned T,unsigned W,unsigned H){
 const float *c=v->pos;if(!(c[3]>0))return 0;float iw=1.f/c[3];
 float x=L+(1.f+c[0]*iw)*(.5f*W),y=T+(1.f-c[1]*iw)*(.5f*H);
 if(!(x>=-1&&x<=401&&y>=-1&&y<=241))return 0;
 pos->x=(int16_t)lrintf(x*16);pos->y=(int16_t)lrintf(y*16);float dz=c[2]*iw+1.f;pos->z=fmaxf(0.f,fminf(1.f,dz));
 a->iw=iw;a->u=v->v[0]*iw;a->v=v->v[1]*iw;a->s=v->v[2]*iw;a->t=v->v[3]*iw;a->q=v->v[4]*iw;return 1;
}
static unsigned maskClip(const float c[4]){unsigned mask=0;
 mask|=c[0]<-c[3];mask|=(c[0]>c[3])<<1;mask|=(c[1]<-c[3])<<2;mask|=(c[1]>c[3])<<3;
 mask|=(c[2]>0)<<4;mask|=(c[2]<-c[3])<<5;return mask;
}
static int buildShellField(const DDMesh*m,unsigned shape,const float (*M)[4],const float (*Pr)[4],const float (*S)[4],
 unsigned L,unsigned T,unsigned W,unsigned H,unsigned h,const uint16_t*bump,const ShellSparse*sc,const uint8_t*flat,ShellPage*out){
 if(!m||!M||!Pr||!S||!out||shape>=m->shapeCount||!W||!H||L+W>400||T+H>240||m->vertexCount>skV||!(h==64||h==128))return 0;
 const uint8_t*base=(const uint8_t*)m;const DDMeshVertex*v=(const DDMeshVertex*)(base+m->vertices);const DDMeshShape*sp=((const DDMeshShape*)(base+m->shapes))+shape;
 const DDMeshGroup*gp=(const DDMeshGroup*)(base+m->groups)+sp->first;const uint16_t*indices=(const uint16_t*)(base+m->indices);
 unsigned ns=m->vertexCount,ni=0,triCount=0;uint8_t mask[skV],did[skV]={0};memset(out,0,sizeof(*out));
 ENSURE(input,nInput,ns,skV);ENSURE(pos,nPos,ns,skV+maxClips);ENSURE(attr,nAttr,ns,skV+maxClips);
 for(unsigned g=0;g<sp->count;g++){
  if(gp[g].used!=1||gp[g].matrices[0]!=0||gp[g].count%3||gp[g].first+gp[g].count>m->indexCount)return 0;
  triCount+=gp[g].count/3;if(triCount>skTri)return 0;
  for(unsigned j=0;j<gp[g].count;j+=3){unsigned ids[3];unsigned c0=63,c1=0;
   for(int k=0;k<3;k++){unsigned id=indices[gp[g].first+j+k];if(id>=m->vertexCount)return 0;ids[k]=id;
    if(!did[id]){did[id]=1;ShellClipV*a=&scratch.input[id].clip;float w[4]={v[id].pos[0],v[id].pos[1],v[id].pos[2],1.f},eye[4],n[4]={v[id].normal[0],v[id].normal[1],v[id].normal[2],1.f};
     for(int l=0;l<3;l++)eye[l]=sdot4(M[l],w);eye[3]=1.f;for(int l=0;l<4;l++)a->pos[l]=sdot4(Pr[l],eye);
     a->v[0]=v[id].uv[0]*8192.f;a->v[1]=v[id].uv[1]*(h*128.f);
     float s=sdot4(S[0],n),t=sdot4(S[1],n),q=sdot4(S[2],n);if(q==0){s=fmaxf(-1.f,fminf(1.f,.5f*s));t=fmaxf(-1.f,fminf(1.f,.5f*t));}
     a->v[2]=s*8192.f;a->v[3]=t*8192.f;a->v[4]=q;mask[id]=(uint8_t)maskClip(a->pos);
     if(!mask[id]&&!toScreen(a,scratch.pos+id,scratch.attr+id,L,T,W,H))return 0;
    }c0&=mask[id];c1|=mask[id];
   }
   if(c0)continue;
   const ShellClipV *aa=&scratch.input[ids[0]].clip,*bb=&scratch.input[ids[1]].clip,*cc=&scratch.input[ids[2]].clip;
   const float *a=aa->pos,*b=bb->pos,*c=cc->pos;float area=((a[0]*c[3]-c[0]*a[3])*b[1]+(c[0]*a[1]-a[0]*c[1])*b[3])+(c[1]*a[3]-a[1]*c[3])*b[0];
   if(area>0)continue; // original SDK cull 2 -> back-cull BP mode 1
   if(!c1){ENSURE(ix,nIx,ni+3,maxIx);for(int k=0;k<3;k++)scratch.ix[ni++]=(uint16_t)ids[k];continue;}
   ShellClipV in[3]={*aa,*bb,*cc},poly[9];int sz=ddShellClip(in,poly);if(sz<0)return 0;if(!sz)continue;
   ENSURE(pos,nPos,ns+sz,skV+maxClips);ENSURE(attr,nAttr,ns+sz,skV+maxClips);ENSURE(ix,nIx,ni+3*(sz-2),maxIx);
   for(int k=0;k<sz;k++)if(!toScreen(poly+k,scratch.pos+ns+k,scratch.attr+ns+k,L,T,W,H))return 0;
   for(int k=1;k<sz-1;k++){scratch.ix[ni++]=ns;scratch.ix[ni++]=ns+k;scratch.ix[ni++]=ns+k+1;}ns+=sz;
  }
 }
 if(!ni)return 2;
 int minX=6400,maxX=0,minY=3840,maxY=0;
 for(unsigned i=0;i<ni;i++){P v=scratch.pos[scratch.ix[i]];if(v.x<minX)minX=v.x;if(v.x>maxX)maxX=v.x;if(v.y<minY)minY=v.y;if(v.y>maxY)maxY=v.y;}
 minX/=16;minY/=16;maxX=(maxX+15)/16;maxY=(maxY+15)/16;unsigned cw=maxX-minX,ch=maxY-minY;
 if(!cw||!ch)return 2;unsigned pixels=cw*ch,pW=texPow2(cw),pH=texPow2(ch);
 if(!scratch.row){scratch.row=malloc(sizeof(SRRow));if(!scratch.row)return 0;}
 ENSURE(tri,triCapacity,ni/3,maxIx/3);
 if(pW*pH>scratch.pgcap){void*p=realloc(scratch.page,pW*pH);if(!p)return 0;scratch.page=p;scratch.pgcap=pW*pH;}
 // Some unused vertices were never transformed; zero them instead of
 // presenting them to the bounded validator or including them in the crop.
 for(unsigned i=0;i<ns;i++){if(i<m->vertexCount&&(!did[i]||mask[i])){scratch.pos[i]=(P){0,0,1};continue;}
  P *p=scratch.pos+i;p->x-=16*minX;p->y-=16*minY;
  if(p->x<0||p->y<0||p->x>(int)(16*cw)||p->y>(int)(16*ch))*p=(P){0,0,1};
 }
 unsigned stats[3];
 if(!shellRows(scratch.pos,scratch.attr,scratch.ix,ni,cw,ch,pW,pH,bump,flat,h,sc,scratch.page,stats,scratch.tri,scratch.row))return 0;
 if(!stats[0])return 2;
 *out=(ShellPage){pW,pH,minX,minY,L,T,W,H,cw,ch,stats[0],stats[1],stats[2],scratch.page};return 1;
}
