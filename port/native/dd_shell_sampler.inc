/* Scope: normal 1P shells' original fixed two-dimensional field. Not a
 * substitute texture for the silver highlight; depends on BOTH mesh UV
 * and the live independently generated reflection coordinates per fragment. */
#include <stdint.h>
typedef struct{int32_t u,v,s,t;} ShellCoord;
static unsigned imirror(int q,unsigned size){
 unsigned x=(unsigned)q&((size<<1)-1);return x<size?x:2*size-1-x;
}
/* GX indirect TEV coordinate register is signed 24-bit. */
static int shellS24(int q){
 unsigned u=(unsigned)q&0xffffffu;
 return (int)(u^0x800000u)-0x800000;
}
static unsigned fixed_clamp(int q,unsigned size){
 q-=64;return q<=0?0:(unsigned)q>=((size-1)<<7)?(size-1)<<7:(unsigned)q;
}
static unsigned lerp2(unsigned a,unsigned b,unsigned c,unsigned d,unsigned x,unsigned y){
 unsigned u=a*(128-x)+b*x,v=c*(128-x)+d*x;return(u*(128-y)+v*y)>>14;
}
static unsigned i4(const uint8_t*raw,unsigned w,unsigned x,unsigned y){
 unsigned i=((y>>3)*(w>>3)+(x>>3))*32+(y&7)*4+((x&7)>>1);
 return ((raw[i]>>((x&1)?0:4))&15)*17;
}
int ddShellPrepare(const uint8_t *bump,int fmt,unsigned w,unsigned h,
                   const uint8_t *reflect,uint16_t *pair,uint8_t *ref,uint8_t *flat){
 if(!bump||!reflect||!pair||!ref||!flat||w!=64||(h!=64&&h!=128)||(fmt!=0&&fmt!=3))return 0;
 // Walk native GX blocks directly. Expand both nibbles of each I4 byte together.
 if(fmt==0){
  for(unsigned y=0;y<h;y+=8)for(unsigned x=0;x<64;x+=8)
   for(unsigned j=0;j<8;j++)for(unsigned k=0;k<8;k+=2){
    unsigned q=*bump++,p=(y+j)*64+x+k;pair[p]=(q>>4)*4369u;pair[p+1]=(q&15)*4369u;
   }
 }else{
  for(unsigned y=0;y<h;y+=4)for(unsigned x=0;x<64;x+=4)
   for(unsigned j=0;j<4;j++)for(unsigned k=0;k<4;k++){
    pair[(y+j)*64+x+k]=(bump[0]<<8)|bump[1];bump+=2;
   }
 }
 for(unsigned y=0;y<h;y++){
  const uint16_t *a=pair+y*64,*b=y+1<h?a+64:a;unsigned p=y*64;
  for(unsigned x=0;x<63;x++)
   flat[p+x]=!((a[x]^a[x+1])|(b[x]^b[x+1])|(a[x]^b[x]));
  flat[p+63]=a[63]==b[63];
 }
 for(unsigned y=0;y<64;y+=8)for(unsigned x=0;x<64;x+=8)
  for(unsigned j=0;j<8;j++)for(unsigned k=0;k<8;k+=2){
   unsigned q=*reflect++,p=(y+j)*64+x+k;ref[p]=(q>>4)*17u;ref[p+1]=(q&15)*17u;
  }
 return 1;
}
static unsigned sample(const uint16_t*pair,const uint8_t*ref,const uint8_t*flat,unsigned h,ShellCoord z){
 int u=z.u-64,v=z.v-64;unsigned x=imirror(u>>7,64),y=imirror(v>>7,h),p=y*64+x;int A,I;
 unsigned ul=(unsigned)u&127,vl=(unsigned)v&127,x1=imirror((u>>7)+1,64),y1=imirror((v>>7)+1,h);
 // Flat footprint is for increasing axes; mirrored footprints reverse the
 // pair ordering. Only use this cache when its four corners actually match.
 if(x1>=x&&y1>=y&&flat[p]){A=pair[p]>>8;I=pair[p]&255;}
 else{unsigned a=pair[p],b=pair[y*64+x1],c=pair[y1*64+x],d=pair[y1*64+x1];
      A=lerp2(a>>8,b>>8,c>>8,d>>8,ul,vl);I=lerp2(a&255,b&255,c&255,d&255,ul,vl);}
 // Actual S0.10 authored matrix [-1024,-1024,1013;0,1013,1013],
 // scale -1, .ABG=(A,I,I), original STU bias is -128 in every channel.
 // Arithmetic >>3 then >>1 == >>4 even for negative signed offsets.
 int ds=(-1024*(A-128)-11*(I-128))>>4,dt=(2026*(I-128))>>4;
 unsigned s=fixed_clamp(shellS24(shellS24(z.s)+ds),64),t=fixed_clamp(shellS24(shellS24(z.t)+dt),64);
 unsigned xl=s>>7,yl=t>>7,xr=xl<63?xl+1:xl,yr=yl<63?yl+1:yl;
 return lerp2(ref[yl*64+xl],ref[yl*64+xr],ref[yr*64+xl],ref[yr*64+xr],s&127,t&127);
}
void ddShellBatch(const uint16_t*b,const uint8_t*r,const uint8_t*f,unsigned h,const ShellCoord*q,uint8_t*o,unsigned n){for(unsigned i=0;i<n;i++)o[i]=sample(b,r,f,h,q[i]);}
