/* Source-matched tiled-eye geometry has already been clipped and quantized
 * here. One scanline of exact Z, owner and barycentrics avoids a full-frame
 * depth/ID scratch and a second edge evaluation per winning pixel. Original
 * triangle order is retained, including the last winner on equal-depth ties. */
typedef struct{
 int lo,hi,area,e0,e1,dx0,dx1,dy0,dy1,th0,th1,th2,lnext,dnext;
 uint16_t id[3],reverse;
 float z0,z1,z2,inv;
} SRTri;
typedef struct{
 float z[400];int weight0[400],weight1[400],owner[400];
 uint32_t active[(maxIx/3+31)/32];int enter[241],leave[241];
} SRRow;
static int shellRows(const P*pos,const FieldAttr*att,const uint16_t*ix,unsigned n,unsigned w,unsigned h,
 unsigned wp,unsigned hp,const uint16_t*pairs,const uint8_t*flat,unsigned bh,const ShellSparse*sc,
 uint8_t*target,unsigned*stats,SRTri*ts,SRRow*row){
 if(w>400||h>240||n%3||!row||!target||!ts)return 0;
 const unsigned nt=n/3,nwords=(nt+31)/32;int *start=row->enter,*end=row->leave;
 for(unsigned y=0;y<=h;y++)start[y]=end[y]=-1;memset(row->active,0,4*nwords);memset(target,0,(size_t)wp*hp);
 for(unsigned k=0;k<nt;k++){
  SRTri*t=ts+k;const uint16_t*is=ix+3*k;unsigned a=is[0],b=is[1],c=is[2];P p0=pos[a],p1=pos[b],p2=pos[c];int ar=edge(p0,p1,p2.x,p2.y);if(!ar)continue;
  t->reverse=(ar<0);t->id[0]=a;t->id[1]=b;t->id[2]=c;
  if(ar<0){P v=p1;p1=p2;p2=v;unsigned m=b;b=c;c=m;ar=-ar;}
  t->area=ar;t->inv=1.f/ar;t->z0=p0.z;t->z1=p1.z;t->z2=p2.z;
  int l=mx(0,(mn(p0.x,mn(p1.x,p2.x))+7)>>4),r=mn(w-1,(mx(p0.x,mx(p1.x,p2.x))-8)>>4),
  up=mx(0,(mn(p0.y,mn(p1.y,p2.y))+7)>>4),bot=mn(h-1,(mx(p0.y,mx(p1.y,p2.y))-8)>>4);if(l>r||up>bot)continue;
  t->lo=l;t->hi=r;t->e0=edge(p1,p2,16*l+8,16*up+8);t->e1=edge(p2,p0,16*l+8,16*up+8);
  t->th0=top(p1,p2)?0:1;t->th1=top(p2,p0)?0:1;t->th2=top(p0,p1)?0:1;
  t->dx0=(p1.y-p2.y)*16;t->dx1=(p2.y-p0.y)*16;t->dy0=(p2.x-p1.x)*16;t->dy1=(p0.x-p2.x)*16;
  t->lnext=start[up];start[up]=k;t->dnext=end[bot+1];end[bot+1]=k;
 }
 unsigned covered=0,drawn=0,probes=0;static const uint8_t spread[8]={0,1,4,5,16,17,20,21};
 for(unsigned y=0;y<h;y++){
  memset(row->owner,0,w*sizeof(int));for(unsigned x=0;x<w;x++)row->z[x]=1.f;
  for(int j=end[y];j>=0;j=ts[j].dnext)row->active[j>>5]&=~(1u<<(j&31));
  for(int j=start[y];j>=0;j=ts[j].lnext)row->active[j>>5]|=1u<<(j&31);
  for(unsigned j=0;j<nwords;j++){uint32_t live=row->active[j];while(live){
    unsigned id=(j<<5)+__builtin_ctz(live);live&=live-1;SRTri*t=ts+id;int a=t->e0,b=t->e1;t->e0+=t->dy0;t->e1+=t->dy1;probes+=t->hi-t->lo+1;
    for(int x=t->lo;x<=t->hi;x++,a+=t->dx0,b+=t->dx1){int c=t->area-a-b;if(a<t->th0||b<t->th1||c<t->th2)continue;
     drawn++;float z=(a*t->z0+b*t->z1+c*t->z2)*t->inv;if(z<=row->z[x]){covered+=!row->owner[x];row->owner[x]=id+1;row->weight0[x]=a;row->weight1[x]=b;row->z[x]=z;}
    }
  }}
  unsigned py=hp-1-y,rowoff=(py>>3)*(wp<<3)+2*spread[py&7];
  for(unsigned x=0;x<w;x++){
   unsigned value=(unsigned)row->owner[x];if(!value)continue;const SRTri*t=ts+value-1;
   int e0=row->weight0[x],e1=row->weight1[x];float b0=(float)e0,b1=(float)e1,b2=(float)(t->area-e0-e1);if(t->reverse){float tmp=b1;b0=-b0;b1=-b2;b2=-tmp;} // preserve original unreordered FP summation for either winding
   const FieldAttr*a0=att+t->id[0],*a1=att+t->id[1],*a2=att+t->id[2];
#define SRS(k) ((b0*a0->k+b1*a1->k)+b2*a2->k)
   float den=SRS(iw);if(den==0.f)return 0;float inv=1.f/den;float q=SRS(q)*inv;float pr=q!=0.f?inv/q:inv;
   // First test the projected lookup with conservative all-offset bounds.
   // This avoids computing the secondary UV or texture filter for guaranteed
   // zero light; untouched packed output is already exactly zero.
   ShellCoord s;if(!convertedReflect(SRS(s)*pr,&s.s)||!convertedReflect(SRS(t)*pr,&s.t))return 0;
   if(shellSparseOutside(sc,s.s,s.t))continue;
   if(!converted(SRS(u)*inv,&s.u)||!converted(SRS(v)*inv,&s.v))return 0;
   target[rowoff+(x>>3)*64+spread[x&7]]=(uint8_t)ddShellSparseSample(pairs,flat,bh,sc,s);
#undef SRS
  }
 }
 stats[0]=covered;stats[1]=drawn;stats[2]=probes;return 1;
}
