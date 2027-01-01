/* Exact acceleration only. The entire original dependent texel program still
 * executes anywhere it can affect the result. Prove zero outside the
 * nonzero support expanded by the widest legal bilinear indirect displacement.
 * No positions, thresholds, world/camera state or image samples hard-coded. */
typedef struct{
 int preS0,preS1,preT0,preT1,s0,s1,t0,t1;const uint8_t*raw;unsigned prepared;
} ShellSparse;
static void ddShellSparseBegin(ShellSparse*c,const uint8_t*ref){
 c->raw=ref;c->prepared=64;unsigned l=0,r=0,u=0,d=0;
 for(unsigned i=0;i<64;i++){l|=ref[64*i];r|=ref[64*i+63];u|=ref[i];d|=ref[63*64+i];}
 c->s0=l?-1500000000:64;c->s1=r?1500000000:(63*128+64);
 c->t0=u?-1500000000:64;c->t1=d?1500000000:(63*128+64);
 int ds0=(-1024*127-11*127)>>4,ds1=(1024*128+11*128)>>4,dt0=(-2026*128)>>4,dt1=(2026*127)>>4;
 c->preS0=c->s0-ds1;c->preS1=c->s1-ds0;c->preT0=c->t0-dt1;c->preT1=c->t1-dt0;
}
static void ddShellSparseAdvance(ShellSparse*c,unsigned rows){(void)c;(void)rows;}
static void ddShellSparsePrepare(const uint16_t*pair,unsigned h,const uint8_t*ref,ShellSparse*c){
 (void)pair;(void)h;ddShellSparseBegin(c,ref);
}
static int shellSparseOutside(const ShellSparse*c,int s,int t){
 /* At signed-register boundaries a bounded offset may wrap to the other
  * edge. Only apply the zero-support shortcut away from a wrap. */
 if(s > -8370000 && s < 8370000 && (s<=c->preS0||s>=c->preS1))return 1;
 if(t > -8370000 && t < 8370000 && (t<=c->preT0||t>=c->preT1))return 1;
 return 0;
}
static unsigned ddShellSparseSample(const uint16_t*pair,const uint8_t*flat,unsigned h,const ShellSparse*c,ShellCoord z){
 z.s=shellS24(z.s);z.t=shellS24(z.t);if(shellSparseOutside(c,z.s,z.t))return 0;
 int u=z.u-64,v=z.v-64;
 unsigned ua=u>>7,va=v>>7,x=imirror((int)ua,64),y=imirror((int)va,h),x1=imirror((int)ua+1,64),y1=imirror((int)va+1,h),p=y*64+x,low=(y<y1?y:y1)*64+(x<x1?x:x1);
 int A,I;
 if(flat[low]){A=pair[p]>>8;I=pair[p]&255;}else{
  unsigned a=pair[p],b=pair[y*64+x1],c0=pair[y1*64+x],d=pair[y1*64+x1];u&=127;v&=127;
  A=lerp2(a>>8,b>>8,c0>>8,d>>8,u,v);I=lerp2(a&255,b&255,c0&255,d&255,u,v);
 }
 int s=shellS24(z.s+((-1024*(A-128)-11*(I-128))>>4)),t=shellS24(z.t+((2026*(I-128))>>4));
 if(s<=c->s0||s>=c->s1||t<=c->t0||t>=c->t1)return 0;
 unsigned sx=fixed_clamp(s,64),ty=fixed_clamp(t,64),xl=sx>>7,yl=ty>>7,xr=xl<63?xl+1:63,yr=yl<63?yl+1:63;
 const uint8_t*r0=c->raw+yl*64,*r1=c->raw+yr*64;unsigned p0=r0[xl],p1=r0[xr],p2=r1[xl],p3=r1[xr];
 if(p0==p1&&p0==p2&&p0==p3)return p0;return lerp2(p0,p1,p2,p3,sx&127,ty&127);
}
