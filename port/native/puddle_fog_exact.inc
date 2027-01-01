/* The only accepted nonzero header is the witnessed original PAL Waluigi fog mode. */
#include "puddle_fog_bp.inc"
typedef struct{uint32_t *rows[2][257];} DDPuddleFogMap;
DDPuddleFogMap*ddPuddleFogMap;unsigned ddPuddleFogRowBytes;
static void ddPuddleReleaseFogMap(void){if(!ddPuddleFogMap)return;for(unsigned b=0;b<2;b++)for(unsigned f=0;f<=256;f++)free(ddPuddleFogMap->rows[b][f]);free(ddPuddleFogMap);ddPuddleFogMap=NULL;ddPuddleFogRowBytes=0;}
unsigned ddPuddleFogInExact,ddPuddleFogBefore,ddPuddleFogSamples;
typedef struct{double x,y,c;} PdZ;
static int ddPuddleFogRow(unsigned b,unsigned f){
 if(!ddPuddleFogMap){ddPuddleFogMap=calloc(1,sizeof(*ddPuddleFogMap));if(!ddPuddleFogMap)return 0;ddPuddleFogRowBytes=sizeof(*ddPuddleFogMap);}
 if(ddPuddleFogMap->rows[b][f])return 1;uint32_t*row=calloc(64,sizeof(uint32_t));if(!row)return 0;static const unsigned char ras[2][4]={{140,84,46,255},{90,116,108,153}},fog[3]={225,130,0};
 for(unsigned i=136;i<=187;i++){uint32_t rgba=0;for(unsigned k=0;k<4;k++){unsigned c=ras[b][k],v=(i*(c+(c>>7))+128)>>8;
   if(k<3)v=(v*(256-f)+fog[k]*f)>>8;rgba=(rgba<<8)|v;}row[i-135]=rgba;}
 ddPuddleFogMap->rows[b][f]=row;ddPuddleFogRowBytes+=256;return 1;
}
static inline unsigned ddPuddleF(double z){
 if(!(z>=ddPuddleFirstZ[1]))return 0;if(z>=ddPuddleFirstZ[256])return 256;unsigned l=1,h=256;
 while(h-l>1){unsigned m=(l+h)/2;if(z>=ddPuddleFirstZ[m])l=m;else h=m;}return l;
}
static inline unsigned ddPuddleMorton(unsigned W,unsigned H,unsigned x,unsigned y){unsigned v=H-1-y;return ((v>>3)*W+(x&~7u))*8+(x&1)+2*(v&1)+2*(x&2)+4*(v&2)+4*(x&4)+8*(v&4);}
static int ddPuddleFogCodes(DDPuddleFrame*f,const DDPuddleOrigShape*g,const DDPuddleAtlas*pg,unsigned shape){
 const DDFog*fg=&ddFogCurrent;if(!fg->type)return 1;
 if(fg->type!=2||fg->range||fg->start!=5000.f||fg->end!=180000.f||fg->nearZ!=10.f||fg->farZ!=200000.f||fg->rgba!=33505u)return 0; /* Untested inputs keep native fog (not credited exact). */
 PdZ grad[157];unsigned need=0,b=shape==19;
 for(unsigned j=0;j<g->triangles;j++){DDPuddleRect*r=f->rectangles+j;if(!r->used)continue;double a[3][3],z[3],adj[3][3];
  for(unsigned k=0;k<3;k++){const double*p=f->vertices[g->indices[3*j+k]].c;z[k]=p[2];a[k][0]=200.*(p[3]+p[0]);a[k][1]=120.*(p[3]-p[1]);a[k][2]=p[3];}
  for(unsigned k=0;k<3;k++){const double*x=a[(k+1)%3],*y=a[(k+2)%3];adj[k][0]=x[1]*y[2]-x[2]*y[1];adj[k][1]=x[2]*y[0]-x[0]*y[2];adj[k][2]=x[0]*y[1]-x[1]*y[0];}
  double det=(a[0][0]*adj[0][0]+a[0][1]*adj[0][1])+a[0][2]*adj[0][2];if(!isfinite(det)||fabs(det)<1e-12)return -1;
  double factor=16777215./det;PdZ slope={factor*((adj[0][0]*z[0]+adj[1][0]*z[1])+adj[2][0]*z[2]),factor*((adj[0][1]*z[0]+adj[1][1]*z[1])+adj[2][1]*z[2]),16777215.+factor*((adj[0][2]*z[0]+adj[1][2]*z[1])+adj[2][2]*z[2])};grad[j]=slope;
  /* z24 is affine in screen xy. All expanded slots are within this rectangle. */
  double maxz=slope.x*(.5+(slope.x>=0?r->x1:r->x0))+slope.y*(.5+(slope.y>=0?r->y1:r->y0))+slope.c;
  need|=!(maxz+1. <(double)ddPuddleFirstZ[1]);
 }
 int have=f->plan.items&&!f->plan.overflow&&f->plan.n>0;
 if(need&&have){
  need=0;for(unsigned j=0;j<f->plan.n;j++){const DDPuddleSpan span=f->plan.items[j];PdZ z=grad[span.face];double eye=z.x*(.5+(z.x>=0?span.r:span.l))+(z.y*(span.y+.5)+z.c);if(eye+1. >= (double)ddPuddleFirstZ[1]){need=1;break;}}
 }
 if(!need){ddPuddleFogBefore++;return 1;}
 if(pg->bytes>f->codeCap){void*p=realloc(f->codes,2u*pg->bytes);if(!p)return -1;f->codes=p;f->codeCap=pg->bytes;}
 memset(f->codes,0,2u*pg->bytes);unsigned total=0;
 if(have){
  static const uint8_t X[8]={0,1,4,5,16,17,20,21};
  for(unsigned j=0;j<f->plan.n;j++){
   DDPuddleSpan sp=f->plan.items[j];DDPuddleRect*r=f->rectangles+sp.face;PdZ s=grad[sp.face];unsigned y=sp.y,x=sp.l,lastX=sp.r;
   if(!r->used||x>lastX||x<r->x0||lastX>r->x1||y<r->y0||y>r->y1)return -1;
   double yc=s.y*(y+.5)+s.c;unsigned first=ddPuddleF(s.x*(x+.5)+yc),last=ddPuddleF(s.x*(lastX+.5)+yc),F=first;if(!ddPuddleFogRow(b,F))return -1;
   unsigned ty=r->ay+y-r->y0,tx=r->ax+x-r->x0,v=pg->H-1-ty;
   unsigned a0=(ty>>2)*(pg->W>>3)*32+(ty&3)*8,d0=(v>>3)*pg->W*8+2*(v&1)+4*(v&2)+8*(v&4);
   unsigned n=lastX-x+1;total+=n;
   while(n){unsigned sub=tx&7,pad=8-sub,len=n<pad?n:pad;const uint8_t*a=f->atlas+a0+(tx>>3)*32+sub;uint16_t*d=f->codes+d0+(tx>>3)*64;const uint8_t*dst=X+sub;
    if(first==last){unsigned v=64*F-135u;for(unsigned k=0;k<len;k++){unsigned c=a[k];if(c<136||c>187)return -1;d[dst[k]]=(uint16_t)(v+c);}}
    else for(unsigned k=0;k<len;k++){if(a[k]<136||a[k]>187)return -1;double z=s.x*(x+k+.5)+yc;if((F&&z<ddPuddleFirstZ[F])||(F<256&&z>=ddPuddleFirstZ[F+1])){F=ddPuddleF(z);if(!ddPuddleFogRow(b,F))return -1;}d[dst[k]]=(uint16_t)(64*F+a[k]-135);}
    x+=len;tx+=len;n-=len;
   }
  }
 }else
 for(unsigned j=0;j<g->triangles;j++){DDPuddleRect*r=f->rectangles+j;if(!r->used)continue;PdZ s=grad[j];
  for(unsigned y=r->y0;y<=r->y1;y++){double yc=s.y*(y+.5)+s.c;unsigned first=ddPuddleF(s.x*(r->x0+.5)+yc),last=ddPuddleF(s.x*(r->x1+.5)+yc),F=first;if(!ddPuddleFogRow(b,F))return -1;
   unsigned ty=r->ay+y-r->y0;
   for(unsigned x=r->x0;x<=r->x1;x++){unsigned tx=r->ax+x-r->x0;unsigned aa=(((ty>>2)*(pg->W>>3)+(tx>>3))*32)+(ty&3)*8+(tx&7);unsigned i=f->atlas[aa];if(!i)continue;
    if(i<136||i>187)return -1;if(first!=last){double z=s.x*(x+.5)+yc;if((F&&z<ddPuddleFirstZ[F])||(F<256&&z>=ddPuddleFirstZ[F+1])){F=ddPuddleF(z);if(!ddPuddleFogRow(b,F))return -1;}}
    f->codes[ddPuddleMorton(pg->W,pg->H,tx,ty)]=(uint16_t)(64*F+i-135);total++;
   }
  }
 }
 ddPuddleFogSamples=total;ddPuddleFogInExact++;return 2;
}
