// B166. Short spans share the exact perspective divisions for both road maps.
static inline int rbFix166(double v){return fabs(v)<=2147483647.?(int)v:0;}
static __attribute__((noinline)) void rbExact166(RBDecoded*d,const RBE*e,const float m[3][3][4],int x,int y,int n,int mode,unsigned*out){
 const double Y=y+.5;
 for(int j=0;j<n;j++){
   double X=x+j+.5,w=rbAt(e->e[0],X,Y),q=rbAt(e->e[5],X,Y);
   if(q==0.)q=w;
   double u=rbAt(e->e[1],X,Y)/w,v=rbAt(e->e[2],X,Y)/w;
   int s=rbFix166(rbAt(e->e[3],X,Y)*65536./q),t=rbFix166(rbAt(e->e[4],X,Y)*32768./q);
   int c[4];
   #pragma GCC unroll 4
   for(int i=0;i<4;i++){const float *p=m[1+(i>>1)][i&1];c[i]=rbFix166(((p[0]*u+p[1]*v)+p[3])*16384.);}
   out[j]=rbSampleFast(d,s,t,c[0],c[1],c[2],c[3],mode);
 }
}
/* Screen-row rational evaluation with a 1/256-tick guard. Convert in signed
  9.7+8 precision, then validate every potentially ambiguous truncation on the
  literal GX path. Signed integer conversion truncates toward zero on both sides. */
static int rbSpanLinear149(RBDecoded*d,const RBT*t,const RBE*e,const RBPlane*pl,const float m[3][3][4],int x,int y,int n,unsigned*out){
 if(n<3)return 0;
 double L=x+.5,R=L+n-1,Y=y+.5;double w0=rbAt(e->e[0],L,Y),w1=rbAt(e->e[0],R,Y),q0=rbAt(e->e[5],L,Y),q1=rbAt(e->e[5],R,Y);
 if(!(w0*w1>0&&q0*q1>0))return 0;double wlo=fmin(fabs(w0),fabs(w1)),qlo=fmin(fabs(q0),fabs(q1));
 const double*W=e->e[0],*Q=e->e[5];double dw=(fabs(W[0])*R+fabs(W[1])*Y+fabs(W[2])+1.)*(0x1p-38/wlo),dq=(fabs(Q[0])*R+fabs(Q[1])*Y+fabs(Q[2])+1.)*(0x1p-38/qlo);
 /* n<=400. The gamma bound includes the row start + up to n additions.
  Using 2^-38 instead of ~400*2^-52 allows for both reorderings. */
 double z[6],step[6],qApprox=1./q0,qerr=fabs(q1-q0)/qlo+dq;int constQ=1;
 for(int k=0;k<6;k++){const double*p=k<4?pl->p[k]:e->e[k-1];double kk=k==4?65536.:k==5?32768.:1.,den=k<4?wlo:qlo;
 double lim=(k<4?pl->err[k][0]*R+pl->err[k][1]*Y+pl->err[k][2]+1.:(fabs(p[0])*R+fabs(p[1])*Y+fabs(p[2])+1.)*kk)/den;
 if(!isfinite(lim)||lim>8200000.||lim*(0x1p-38+(k<4?dw:dq))>1./512.)return 0;
 if(k>=4&&lim*qerr>1./1024.)constQ=0;z[k]=rbAt(p,L,Y)*kk*256.;step[k]=p[0]*kk*256.;}
 int mode=pl->stable;
 if(mode<0&&n>=5){RBPlane tmp;RBF box={.l=x,.r=x+n-1,.t=y,.b=y};rbPlanes(&tmp,e,&box,m,1);mode=tmp.stable;}
 int first=(x&~1)-2,save=0;for(int j=0;j<n;j++){double rw=1./w0,rq=constQ?qApprox:1./q0;int v[6],near=0;
#pragma GCC unroll 6
 for(int k=0;k<6;k++){int f=(int)(z[k]*(k<4?rw:rq));near|=(((unsigned)f+1)&255u)<=2u;v[k]=f/256;z[k]+=step[k];}
 w0+=W[0];q0+=Q[0];
 if(near){if(mode>=0){rbExact166(d,e,m,x+j,y,1,mode,out+j);continue;}out[j]=rbPixelFast(d,t,e,pl,m,x+j,y,mode,NULL);continue;}
 int lin=mode;if(lin<0){int px=(x+j)&~1,py=y&~1;if(px!=first){first=px;int base[2],right[2],down[2];rbST(e,m[1][0],px+.5,py+.5,base);rbST(e,m[1][0],px+1.5,py+.5,right);rbST(e,m[1][0],px+.5,py+1.5,down);save=0;for(int k=0;k<2;k++){long long dx=llabs((long long)base[k]-right[k]),dy=llabs((long long)base[k]-down[k]);if(dx+dy>=134)save=1;}}lin=save;}
 out[j]=rbSampleFast(d,v[4],v[5],v[0],v[1],v[2],v[3],lin);
 }return 1;
}
static inline void rbRow149(RBDecoded*d,const RBT*t,const RBE*e,const RBPlane*p,const float m[3][3][4],int x,int y,int n,unsigned*out){if(n<=5&&p->stable>=0)return rbExact166(d,e,m,x,y,n,p->stable,out);if(!rbSpanLinear149(d,t,e,p,m,x,y,n,out))for(int j=0;j<n;j++)out[j]=rbPixelFast(d,t,e,p,m,x+j,y,p->stable,NULL);}
