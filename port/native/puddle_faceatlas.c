/* Private original-order per-triangle atlas core. The rectangle packing order affects
 * only memory addresses; caller draws source primitive order without modification. */
#include <stdint.h>
#include <string.h>
#include "puddle_api.h"
typedef DDPuddleST ST;typedef DDPuddleSite Site;
static unsigned dim(unsigned n){unsigned z=8;while(z<n)z*=2;return z;}
static unsigned addr(unsigned x,unsigned y,unsigned W){return (((y>>2)*(W>>3)+(x>>3))*32)+(y&3)*8+(x&7);}
void ddPuddleAtlasClear(DDPuddleRect *r,unsigned n){memset(r,0,n*sizeof(*r));}
void ddPuddleAtlasExpand(DDPuddleRect*r,unsigned x,unsigned y){
 if(!r->used){r->x0=r->x1=x;r->y0=r->y1=y;r->used=1;return;}if(x<r->x0)r->x0=x;if(x>r->x1)r->x1=x;if(y<r->y0)r->y0=y;if(y>r->y1)r->y1=y;
}
static int before(const DDPuddleRect*r,unsigned a,unsigned b){
 unsigned ha=r[a].y1-r[a].y0,hb=r[b].y1-r[b].y0,wa=r[a].x1-r[a].x0,wb=r[b].x1-r[b].x0;return ha>hb||(ha==hb&&(wa>wb||(wa==wb&&a<b)));
}
int ddPuddleAtlasPack(DDPuddleRect*r,unsigned nf,DDPuddleAtlas*pg){
 if(!r||!pg||nf>160)return -1;uint16_t order[160],p[160][2];unsigned n=0;*pg=(DDPuddleAtlas){0};
 for(unsigned face=0;face<nf;face++)if(r[face].used){
  if(r[face].x1<r[face].x0||r[face].y1<r[face].y0||r[face].x1>=400||r[face].y1>=240)return -1;
  unsigned i=n++;while(i&&before(r,face,order[i-1])){order[i]=order[i-1];i--;}order[i]=face;
 }
 if(!n)return 0;
 for(unsigned W=8;W<=1024;W*=2){
  unsigned x=1,y=1,row=0;int ok=1;for(unsigned j=0;j<n;j++){
   unsigned f=order[j];DDPuddleRect*q=r+f;unsigned w=q->x1-q->x0+3,h=q->y1-q->y0+3;if(w+2>W){ok=0;break;}
   if(x+w+1>W){x=1;y+=row;row=0;}p[j][0]=x+1;p[j][1]=y+1;x+=w;if(h>row)row=h;
  }
  if(!ok)continue;unsigned H=dim(y+row+1);if(H>1024)continue;
  unsigned sz=W*H,peak=W>H?W:H,oldpeak=pg->W>pg->H?pg->W:pg->H;
  if(pg->W&&(sz>pg->bytes||(sz==pg->bytes&&(peak>oldpeak||(peak==oldpeak&&W>=pg->W)))))continue;
  *pg=(DDPuddleAtlas){W,H,n,sz};for(unsigned j=0;j<n;j++){r[order[j]].ax=p[j][0];r[order[j]].ay=p[j][1];}
 }
 return pg->W?1:-2;
}
int ddPuddleAtlasFill(const uint32_t*base,const uint32_t*warp,const Site *sites,unsigned n,unsigned coeff,
 const DDPuddleRect*r,unsigned nf,const DDPuddleAtlas *pg,uint8_t*out,unsigned outcap){
 if(!out||!pg||outcap<pg->bytes||pg->bytes!=pg->W*pg->H||!(coeff==3||coeff==4))return -1;memset(out,0,pg->bytes);
 for(unsigned i=0;i<n;i++){const Site*p=sites+i;if(p->face>=nf)return -1;const DDPuddleRect*v=r+p->face;if(!v->used||p->x<v->x0||p->y<v->y0||p->x>v->x1||p->y>v->y1)return -1;
  unsigned xx=v->ax+p->x-v->x0,yy=v->ay+p->y-v->y0;if(xx>=pg->W||yy>=pg->H)return -1;
  out[addr(xx,yy,pg->W)]=(uint8_t)ddPuddleOriginalLuma(base,warp,&p->st,coeff);
 }return 1;
}
int ddPuddleAtlasSurvey(DDPuddleRect*r,unsigned nf,const Site*s,unsigned n,DDPuddleAtlas*pg){
 if(nf>160)return -1;ddPuddleAtlasClear(r,nf);for(unsigned j=0;j<n;j++){if(s[j].face>=nf||s[j].x>=400||s[j].y>=240)return -1;ddPuddleAtlasExpand(r+s[j].face,s[j].x,s[j].y);}return ddPuddleAtlasPack(r,nf,pg);
}
