/* Restricted exact GX two-read sampler for the two original 128x128 I4
 * puddles + shared 64x64 I8 indirect texture. Inputs are signed GX 17.7
 * texel coordinates AFTER game BTK/projective evaluation. Original BP
 * controls verified separately; no bypass or vertex approximation. */
#include "puddle_api.h"
typedef DDPuddleST DDPuddleInput;
typedef struct {uint8_t warp,base,straight,pad;} DDPuddleOutput;
static inline uint32_t pair(uint32_t a,uint32_t b){return a | (b<<16);}
static inline unsigned madd2(unsigned a,unsigned b){
#if defined(__arm__) && !defined(__thumb__)
 unsigned q;__asm__("smlad %0,%1,%2,%3":"=r"(q):"r"(a),"r"(b),"r"(0));return q;
#else
 return (a&65535)*(b&65535)+(a>>16)*(b>>16);
#endif
}
static inline unsigned bilinear(const uint32_t *rows,int s,int t,unsigned wlog){
 unsigned sz=1u<<wlog,mask=sz-1;s-=64;t-=64;unsigned x=((unsigned)s>>7)&mask,y=((unsigned)t>>7)&mask;
 unsigned fx=s&127,fy=t&127,wx=pair(128-fx,fx),wy=pair(128-fy,fy);
 unsigned top=madd2(rows[(y<<wlog)+x],wx),bot=madd2(rows[(((y+1)&mask)<<wlog)+x],wx);return madd2(pair(top,bot),wy)>>14;
}
void ddPuddlePrepare(uint32_t *pairs,const uint8_t *image,unsigned wlog,int nibble){
 unsigned w=1u<<wlog;for(unsigned y=0;y<w;y++)for(unsigned x=0;x<w;x++){
  unsigned pix[2];for(unsigned j=0;j<2;j++){unsigned xx=(x+j)&(w-1),tile=(y>>(nibble?3:2))*(w>>3)+(xx>>3);
   if(nibble){unsigned k=tile*32+(y&7)*4+((xx&7)>>1);pix[j]=17u*((image[k]>>((~xx&1)*4))&15u);}
   else pix[j]=image[tile*32+(y&3)*8+(xx&7)];
  }
  pairs[y*w+x]=pair(pix[0],pix[1]);
 }
}
void ddPuddleSample(const uint32_t *base,const uint32_t *warp,const DDPuddleInput *v,DDPuddleOutput *out,unsigned n,unsigned coeff){
 /* In these two actual MAT3 programs exponent is 4; GX first truncates
  * the signed matrix dot >>3, THEN applies BP scale, adding to S/T 17.7. */
 for(unsigned i=0;i<n;i++){
  int src=(int)bilinear(warp,v[i].warpS,v[i].warpT,6);
  int delta=((((src-128)*(int)coeff)>>3)*16);
  unsigned sampled=bilinear(base,v[i].s+delta,v[i].t+delta,7),straight=bilinear(base,v[i].s,v[i].t,7);
  out[i]=(DDPuddleOutput){(uint8_t)src,(uint8_t)sampled,(uint8_t)straight,0};
 }
}
unsigned ddPuddleOriginalLuma(const uint32_t *base,const uint32_t *warp,const DDPuddleInput*v,unsigned coeff){
 int sample=(int)bilinear(warp,v->warpS,v->warpT,6),ds=(((sample-128)*(int)coeff)>>3)*16;
 return bilinear(base,v->s+ds,v->t+ds,7);
}

static unsigned ddPuddleGrid(const uint32_t*bank,int x,int y,unsigned log){unsigned mask=(1u<<log)-1;return bank[(((unsigned)y&mask)<<log)+((unsigned)x&mask)]&255;}
static int ddPuddleValueBox(const uint32_t*bank,unsigned lg,int sl,int sh,int tl,int th,int exact,unsigned *minimum,unsigned*maximum){
 int l=(sl-64)>>7,r=(sh-64)>>7,u=(tl-64)>>7,b=(th-64)>>7;unsigned lo=255,hi=0;
 if(r-l>7||b-u>7)return 0;
 if(l==r&&b==u){unsigned a=bilinear(bank,sl,tl,lg),v=bilinear(bank,sl,th,lg),w=bilinear(bank,sh,tl,lg),z=bilinear(bank,sh,th,lg);
  lo=a;hi=a;if(v<lo)lo=v;if(v>hi)hi=v;if(w<lo)lo=w;if(w>hi)hi=w;if(z<lo)lo=z;if(z>hi)hi=z;
 }else{
  /* Every bilinearly filtered value is a convex combination of these four-cell neighborhoods.
     Raw min/max need not be tight, but never accept a bad output. */
  for(int y=u;y<=b+1;y++)for(int x=l;x<=r+1;x++){unsigned z=ddPuddleGrid(bank,x,y,lg);if(z<lo)lo=z;if(z>hi)hi=z;if(exact&&hi!=lo)return 0;}
 }
 *minimum=lo;*maximum=hi;return 1;
}
int ddPuddleCertify(const uint32_t*base,const uint32_t*warp,unsigned coeff,const DDPuddleST*a,const DDPuddleST*b){
 const int p[4]={a->s,a->t,a->warpS,a->warpT},q[4]={b->s,b->t,b->warpS,b->warpT};int low[4],hi[4];for(unsigned i=0;i<4;i++){low[i]=(p[i]<q[i]?p[i]:q[i])-2;hi[i]=(p[i]>q[i]?p[i]:q[i])+2;}
 if(hi[0]-low[0]>1024||hi[1]-low[1]>1024)return -1;
 unsigned wlo=0,whi=255;ddPuddleValueBox(warp,6,low[2],hi[2],low[3],hi[3],0,&wlo,&whi);int mn=((((int)wlo-128)*(int)coeff)>>3)*16,mx=((((int)whi-128)*(int)coeff)>>3)*16;
 unsigned a0,a1;if(!ddPuddleValueBox(base,7,low[0]+mn,hi[0]+mx,low[1]+mn,hi[1]+mx,1,&a0,&a1)||a0!=a1)return -1;return (int)a0;
}
