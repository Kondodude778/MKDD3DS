/* Exact source texels decoded once; lookup input is original GX signed 17.7. */
typedef struct RBDecoded {uint32_t sky[256*512],warp[128*128],rgb[128*128];uint8_t lerp[256][2],gain[256];int16_t offset164[256][2];uint16_t wrap164[256];} RBDecoded;
static void rbDecode(RBDecoded*d,const RBT*t){
 for(int y=0;y<256;y++)for(int x=0;x<512;x++)d->sky[y*512+x]=rbTex(t,0,x,y,0)|(rbTex(t,0,x+1,y,0)<<16);
 for(int y=0;y<128;y++)for(int x=0;x<128;x++){
 d->warp[y*128+x]=rbTex(t,1,x,y,0)|(rbTex(t,1,x+1,y,0)<<16);
 d->rgb[y*128+x]=rbTex(t,2,x,y,0)<<16|rbTex(t,2,x,y,1)<<8|rbTex(t,2,x,y,2);}
 for(int j=0;j<256;j++){d->lerp[j][0]=rbTev(25,200,j,0);d->lerp[j][1]=rbTev(0,200,j,0);d->gain[j]=rbTev(0,j,150,0);
 d->offset164[j][0]=(j-128)*439>>4;d->offset164[j][1]=(j-128)*341>>4;
 d->wrap164[j]=rbWrap(j,128,1)|(rbWrap(j+1,128,1)<<8);}
}
static inline unsigned rbDot(int a,int b){
#if defined(__arm__) && !defined(__thumb__)
 unsigned q;__asm__("smuad %0,%1,%2":"=r"(q):"r"(a),"r"(b));return q;
#else
 return (a&65535)*(b&65535)+(unsigned)(a>>16)*(unsigned)(b>>16);
#endif
}
static inline unsigned rbLin(const uint32_t*p,int s,int t,int lg,int hm){
 s-=64;t-=64;unsigned x=(s>>7)&((1u<<lg)-1),y=(t>>7)&hm,fx=s&127,fy=t&127,wx=(fx<<16)|(128-fx);unsigned a=rbDot(p[(y<<lg)+x],wx),b=rbDot(p[(((y+1)&hm)<<lg)+x],wx);
 return rbDot(a|(b<<16),(128-fy)|(fy<<16))>>14;
}
static inline unsigned rbClrLerp(uint32_t p0,uint32_t p1,uint32_t p2,uint32_t p3,int sh,unsigned a,unsigned b,unsigned c,unsigned d){
 return (((p0>>sh)&255)*a+((p1>>sh)&255)*b+((p2>>sh)&255)*c+((p3>>sh)&255)*d)>>14;
}
static inline unsigned rbFBlend(unsigned base,unsigned c){unsigned n=base+c;return n>255?255:n;}
static inline unsigned rbSampleFast(RBDecoded*d,int s,int t,int ws,int wt,int cs,int ct,int linear){
 int a=linear?rbLin(d->warp,ws,wt,7,127):d->warp[((wt>>7)&127)*128+((ws>>7)&127)]&255;
 // B166. Keep frequently reused table bases local.
 const int16_t (*offs)[2]=d->offset164;const uint16_t *wrap=d->wrap164;const uint32_t *rgb=d->rgb;
 __asm__("" : "+r"(offs),"+r"(wrap),"+r"(rgb));
 uint32_t delta;__builtin_memcpy(&delta,offs+a,4);
 int ds=(int16_t)delta,dt=(int32_t)delta>>16;
 unsigned base=d->gain[rbLin(d->sky,s+ds,t+dt,9,255)];
 cs+=ds-64;ct+=dt-64;unsigned fx=cs&127,fy=ct&127;int x=cs>>7,y=ct>>7;
 unsigned xx=wrap[x&255],yy=wrap[y&255];
 unsigned xa=xx&255,xb=xx>>8,ya=(yy&255)<<7,yb=(yy>>8)<<7;
 const uint32_t*top=rgb+ya,*bottom=rgb+yb;
 uint32_t p0=top[xa],p1=top[xb],p2=bottom[xa],p3=bottom[xb];
 // Red and blue fit independent 16-bit lanes: 255*128=32640.
 // Preserve all seven fractional bits until the final vertical dot.
 unsigned ix=128-fx,wy=(128-fy)|(fy<<16);
 unsigned a0=(p0&0xff00ff)*ix+(p1&0xff00ff)*fx;
 unsigned a1=(p2&0xff00ff)*ix+(p3&0xff00ff)*fx;
 unsigned g0=((p0>>8)&255)*ix+((p1>>8)&255)*fx;
 unsigned g1=((p2>>8)&255)*ix+((p3>>8)&255)*fx;
 unsigned r=rbDot((a0>>16)|(a1&0xffff0000u),wy)>>14;
 unsigned g=rbDot(g0|(g1<<16),wy)>>14;
 unsigned b=rbDot((a0&65535)|(a1<<16),wy)>>14;
#if defined(__arm__) && !defined(__thumb__)
 const uint8_t (*l)[2]=d->lerp; __asm__("" : "+r"(l));
 unsigned color=(unsigned)l[r][0]<<24|(unsigned)l[g][0]<<16|(unsigned)l[b][1]<<8|255;
 unsigned v;__asm__("uqadd8 %0,%1,%2":"=r"(v):"r"(color),"r"(base*0x01010101u));return v;
#else
 return rbFBlend(base,d->lerp[r][0])<<24|rbFBlend(base,d->lerp[g][0])<<16|rbFBlend(base,d->lerp[b][1])<<8|255;
#endif
}
typedef struct{double p[4][3],err[4][3];int stable;} RBPlane;
static inline void rbLoHi(double a,double b,double c,int l,int t,int r,int bt,double*lo,double*hi){double u=(a*(a<0?r:l)+b*(b<0?bt:t))+c,v=(a*(a<0?l:r)+b*(b<0?t:bt))+c;*lo=u;*hi=v;}
static inline double rbMinAbs(double a,double b){return a*b<=0.?0.:fmin(fabs(a),fabs(b));}
static void rbPlanes(RBPlane*mix,const RBE*e,const RBF*f,const float m[3][3][4],int diag){
 for(int k=0;k<4;k++){const float*row=m[1+k/2][k&1];for(int j=0;j<3;j++){double a=e->e[1][j]*row[0],b=e->e[2][j]*row[1],c=e->e[0][j]*row[3];mix->p[k][j]=16384.*((a+b)+c);mix->err[k][j]=16384.*(fabs(a)+fabs(b)+fabs(c));}}
 /* Certify one choice over whole original triangle's complete quad+halo box. Numerator
 of d(S/W)/dx is affine in y only; denominator W(x)*W(x+1). Increasing the
 error by four fixed ticks covers truncations on both axes, including signed zero crossings. */
 const double *w=e->e[0];double wl,wh;int l=f->l-2,t=f->t-2,r=f->r+3,b=f->b+3;rbLoHi(w[0],w[1],w[2],l,t,r,b,&wl,&wh);
 double dxMin=0,dxMax=0;mix->stable=-1;if(wl*wh<=0)return;
 double s0=fmin(fabs(wl),fabs(wh)),s1=fmax(fabs(wl),fabs(wh));double es=0x1p-45*(fabs(w[0])*(fabs((double)r)+2)+fabs(w[1])*(fabs((double)b)+2)+fabs(w[2])+1);s0-=es;s1+=es;if(s0<=0)return;
 for(int k=0;k<2;k++){double mi[2],ma[2];const double*p=mix->p[k];for(int j=0;j<2;j++){int h=1-j;double slope=p[j]*w[h]-w[j]*p[h],off=p[j]*w[2]-w[j]*p[2],lo=(j?t:l),hi=(j?b:r);lo=j?l:t;hi=j?r:b;
 double a=slope*lo+off,z=slope*hi+off;double err=0x1p-40*((fabs(p[j]*w[h])+fabs(w[j]*p[h]))*(fmax(fabs(lo),fabs(hi))+1)+fabs(p[j]*w[2])+fabs(w[j]*p[2])+1);
 mi[j]=fmax(0.,rbMinAbs(a,z)-err)/(s1*s1);ma[j]=(fmax(fabs(a),fabs(z))+err)/(s0*s0);}
 dxMin=fmax(dxMin,diag?mi[0]+mi[1]:fmax(mi[0],mi[1]));dxMax=fmax(dxMax,diag?ma[0]+ma[1]:fmax(ma[0],ma[1]));}
 if(dxMin>139.)mix->stable=1;else if(dxMax<129.)mix->stable=0;
}
static inline unsigned rbPixelFast(RBDecoded*d,const RBT*t,const RBE*e,const RBPlane*p,const float m[3][3][4],int x,int y,int forced,int*recalc){
 double X=x+.5,Y=y+.5,w=rbAt(e->e[0],X,Y),q=rbAt(e->e[5],X,Y),wI=1./w,qI=1./q;
 int st[4],sk[2];int fallback=!isfinite(wI)||!isfinite(qI);double eW=0x1p-42*(fabs(e->e[0][0])*X+fabs(e->e[0][1])*Y+fabs(e->e[0][2])+1.)*fabs(wI);
 for(int k=0;k<4&&!fallback;k++){double v=rbAt(p->p[k],X,Y)*wI;st[k]=rbFix(v);double eps=0x1p-40*((p->err[k][0]*X+p->err[k][1]*Y+p->err[k][2]+1.)*fabs(wI)+fabs(v)+1.)+fabs(v)*eW;
 double frac=fabs(v-(double)st[k]);if(!isfinite(v)||v>2147483000||v< -2147483000||frac<eps||1.-frac<eps)fallback=1;}
 for(int k=0;k<2&&!fallback;k++){double v=rbAt(e->e[3+k],X,Y)*(k?32768.:65536.)*qI;sk[k]=rbFix(v);double frac=fabs(v-(double)sk[k]);if(!isfinite(v)||v>2147483000||v< -2147483000||frac<0x1p-40*(fabs(v)+1.)||1.-frac<0x1p-40*(fabs(v)+1.))fallback=1;}
 if(fallback){if(recalc)(*recalc)++;return rbPixel(d,t,e,m,x,y,NULL);}
 int lin=forced;if(lin<0){int l=x&~1,j=y&~1,base[2],right[2],down[2];rbST(e,m[1][0],l+.5,j+.5,base);rbST(e,m[1][0],l+1.5,j+.5,right);rbST(e,m[1][0],l+.5,j+1.5,down);lin=0;for(int k=0;k<2;k++){long long dx=llabs((long long)base[k]-right[k]),dy=llabs((long long)base[k]-down[k]);if((t->diag?dx+dy:dx>dy?dx:dy)>=134)lin=1;}}
 return rbSampleFast(d,sk[0],sk[1],st[0],st[1],st[2],st[3],lin);
}
