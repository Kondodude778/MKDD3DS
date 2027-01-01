/* Candidate cropped reflection plane: only winning shell fragments are
 * sampled. Input projected vertices have four 12.4 XY bits and preweighted
 * STQ. Keeps the two independent perspective divisors. No original assets.
 * This stage alone never authorizes substitute geometry or raster output. */
#include <stdint.h>
#include <math.h>
#include "dd_shell_sampler.inc"
typedef struct{int16_t x,y;float z;} FieldPos;
typedef struct{float iw,u,v,s,t,q;} FieldAttr;
static int se(FieldPos a,FieldPos b,int x,int y){return(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
static int converted(float x,int32_t*out){
 if(!(x>=-1073741824.0f&&x<=1073741824.0f))return 0;
 *out=(int32_t)x;return 1;
}
/* Reflection is an indirect coordinate, so reduction is before bounded
 * offset then again at the TEV register. Do not reject all geometry for a
 * finite projective coordinate near a pole. Keep normal mesh UV guard. */
static int convertedReflect(float x,int32_t*out){
 if(x>=-2147483648.0f&&x<2147483648.0f){*out=shellS24((int32_t)x);return 1;}
 if(!isfinite(x))return 0;
 /* Match the measured Dolphin OGL reference's saturating float-to-int
  * projection at finite out-of-int32 inputs. Actual Flipper behavior in
  * this exceptional domain remains unmeasured. Do not use float modulo. */
 *out=x>0.f?-1:0;return 1;
}
/* Crop pos is local to the top-left display corner. PICA's texture
 * allocation/layout is a separate operation, not baked into this test. */
int ddShellField(const FieldPos*pos,const FieldAttr*a,const uint16_t*idx,unsigned tris,
 const uint32_t*win,unsigned W,unsigned H,const uint16_t*pair,const uint8_t*ref,const uint8_t*flat,
 unsigned map_h,uint8_t*image,unsigned*zero_q){
 if(!pos||!a||!idx||!win||!image||!pair||!ref||!flat||!zero_q||W>400||H>240||
    !W||!H||(map_h!=64&&map_h!=128))return -1;
 unsigned done=0;*zero_q=0;
 for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
  unsigned p=y*W+x,n=win[p];if(!n){image[p]=0;continue;}if(n>tris)return -1;
  const uint16_t*is=idx+3*(n-1);int X=x*16+8,Y=y*16+8;
  float b0=(float)se(pos[is[1]],pos[is[2]],X,Y), b1=(float)se(pos[is[2]],pos[is[0]],X,Y), b2=(float)se(pos[is[0]],pos[is[1]],X,Y);
  const FieldAttr*a0=a+is[0],*a1=a+is[1],*a2=a+is[2];
#define SUM(k) ((b0*a0->k+b1*a1->k)+b2*a2->k)
  float den=SUM(iw);if(den==0)return -1;
  const float recip=1.f/den;
  // Fixed point numerator includes actual texel width/height and 128.
  float q=SUM(q)*recip;float project=recip;
  if(q!=0.f)project=recip/q;else ++*zero_q;
  ShellCoord z;if(!converted(SUM(u)*recip,&z.u)||!converted(SUM(v)*recip,&z.v)||
     !convertedReflect(SUM(s)*project,&z.s)||!convertedReflect(SUM(t)*project,&z.t))return -1;
#undef SUM
  image[p]=(uint8_t)sample(pair,ref,flat,map_h,z);++done;
 }
 return (int)done;
}
