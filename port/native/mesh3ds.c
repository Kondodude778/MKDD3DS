// DD_J308
#include <3ds.h>
#include "mesh.h"
#include "puddle_owner.h"
// The allocation prefix doubles as a retirement-list node. No heap calls
// during submission or release requests. Only the frame owner drains it.
typedef struct Allocation {
    struct Allocation *next;
    uint8_t pad[28];
    DDMesh mesh;
} Allocation;
static LightLock lock=1;
static Allocation *pending;
static void *allocateMesh(uint32_t bytes){
    Allocation *item=linearAlloc(bytes+offsetof(Allocation,mesh));
    return item?&item->mesh:NULL;
}
/* R&D: two identical semantic GPU streams for explicitly registered original racer BMD owners; memory budget, immutable pages, retirement separate from presentation. */
#include <citro3d.h>
#include <stdint.h>
#include <string.h>
#include "ice-cache159.inc"
enum{NP155=128,Cap155=1536*1024,Reserve155=8*1024*1024};
typedef struct { const DDMesh *live,*retiring;void *page;unsigned bytes;C3D_BufInfo info; } Slot155;static Slot155 pg155[NP155];static LightLock lg155=1;static unsigned charged155,peak155,retiring155,have155,interval155;
unsigned stat155[12];static unsigned slotBase155(const DDMesh*m){uintptr_t q=(uintptr_t)m>>5;q^=q>>9;q^=q>>18;return q&(NP155-1);}
static int signed156(float x,unsigned k,short *out){
 float scale=(float)(1u<<k),y=x*scale;if(!(y>=-32768.f&&y<=32767.f))return 0;
 short n=(short)y;float back=(float)n/scale;if(memcmp(&x,&back,4))return 0;*out=n;return 1;
}
static int fill156(const unsigned char*v,unsigned count,unsigned char*p){
 unsigned k=8;int ok=0;for(;k<=15;k++){ok=1;for(unsigned i=0;i<count;i++){const float*u=(const float*)(v+52*i+20);short a,b;if(!signed156(u[0],k,&a)||!signed156(u[1],k,&b)){ok=0;break;}}if(ok)break;}if(!ok)return 0;
 for(unsigned i=0;i<count;i++){const unsigned char*x=v+52*i;unsigned char*q=p+28*i;const float*f=(const float*)x;short pair[2],norm[3];unsigned int rgba,u0,u1;memcpy(&rgba,x+16,4);memcpy(&u0,x+40,4);memcpy(&u1,x+44,4);
 if(rgba!=0xffffffff||((u0||u1)&&x[51]!=0xb7)||!(f[3]>=0&&f[3]<=29))return 0;int m=(int)f[3];float restored=(float)m;if(memcmp(f+3,&restored,4))return 0;
 if(!signed156(f[5],k,pair)||!signed156(f[6],k,pair+1))return 0;for(unsigned j=0;j<3;j++)if(!signed156(f[7+j],14,norm+j))return 0;
 memcpy(q,x,12);memcpy(q+12,pair,4);memcpy(q+16,norm,6);q[22]=m;q[23]=1u<<(15-k);memcpy(q+24,x+48,4);
 }return 1;
}

void ddInputPrepare155(const DDMesh*m){
 if(!m||!m->vertexCount||m->vertexCount>2048||!m->indexCount||m->indexCount>131072||!m->groupCount||!m->shapeCount||m->groupCount>4096||m->shapeCount>128||m->shapes!=32||m->groups!=32+m->shapeCount*36||m->vertices!=m->groups+m->groupCount*32||m->indices!=m->vertices+52*m->vertexCount){++stat155[0];return;}
 LightLock_Lock(&lg155);unsigned h=slotBase155(m);Slot155 *w=0;for(unsigned k=0;k<8;k++){Slot155*q=pg155+((h+k)&127);if(q->live==m){++stat155[1];goto end;}if(!q->page&&!w)w=q;}
 unsigned n=m->vertexCount,aligned=(28*n+31)&~31u,bytes=aligned,freeNow=linearSpaceFree();if(!w||bytes>Cap155-charged155||freeNow<Reserve155+bytes){++stat155[2];goto end;}
 const unsigned char*v=(const unsigned char*)m+m->vertices;unsigned char*p=linearMemAlign(bytes,32);if(!p){++stat155[4];goto end;}
 if(!fill156(v,n,p)){linearFree(p);++stat155[3];goto end;}memset(p+28*n,0,bytes-28*n);
 C3D_BufInfo b;BufInfo_Init(&b);if(BufInfo_Add(&b,p,28,5,0x43210)!=0||R_FAILED(GSPGPU_FlushDataCache(p,bytes))){linearFree(p);++stat155[5];goto end;}
 const u32*ck=(const u32*)&b;u32 zeros=0;for(unsigned j=5;j<38;j++)zeros|=ck[j];if(zeros||b.bufCount!=1||b.base_paddr!=0x18000000u||ck[3]!=0x43210||ck[4]!=(5u<<28|28u<<16)){linearFree(p);++stat155[5];goto end;}
 if(!stat155[10]||freeNow-bytes<stat155[10])stat155[10]=freeNow-bytes;w->info=b;w->page=p;w->bytes=bytes;charged155+=bytes;if(charged155>peak155)peak155=charged155;__atomic_store_n(&w->live,m,__ATOMIC_RELEASE);__atomic_store_n(&have155,1,__ATOMIC_RELEASE);++stat155[6];stat155[7]=peak155;
end:LightLock_Unlock(&lg155);
}
const C3D_BufInfo *ddInputFind155(const DDMesh*m){
 if(!m)return NULL;
 unsigned h=slotBase155(m);
 Slot155*q=pg155+h;
 if(__atomic_load_n(&q->live,__ATOMIC_RELAXED)==m)goto hit163;
 if(h<=NP155-8){
  #pragma GCC unroll 7
  for(unsigned i=1;i<8;i++){
   ++q;
   if(__atomic_load_n(&q->live,__ATOMIC_RELAXED)==m)goto hit163;
  }
 }else{
  for(unsigned i=1;i<8;i++){
   if(++q==pg155+NP155)q=pg155;
   if(__atomic_load_n(&q->live,__ATOMIC_RELAXED)==m)goto hit163;
  }
 }
 return NULL;
hit163:
 __atomic_thread_fence(__ATOMIC_ACQUIRE);return &q->info;
}
static void ddInputRetire155(const DDMesh*m){LightLock_Lock(&lg155);unsigned h=slotBase155(m);for(unsigned k=0;k<8;k++){Slot155*q=pg155+((h+k)&127);if(q->live==m){q->retiring=m;__atomic_store_n(&q->live,NULL,__ATOMIC_RELEASE);__atomic_store_n(&retiring155,1,__ATOMIC_RELEASE);++stat155[8];break;}}LightLock_Unlock(&lg155);}
void ddInputReap155(int shutdown){
 // Called after a confirmed previous-frame fence. Sample the free-list at most once in 64 eligible frames and surrender *all* optional pages under pressure, leaving ordinary full sources intact.
 if(!__atomic_load_n(&have155,__ATOMIC_ACQUIRE))return;
 int pressure=!shutdown&&!(interval155++&63u)&&linearSpaceFree()<Reserve155;
 if(!shutdown&&!pressure&&!__atomic_load_n(&retiring155,__ATOMIC_ACQUIRE))return;
 if(shutdown){LightLock_Lock(&lg155);unsigned has=charged155;LightLock_Unlock(&lg155);if(!has)return;extern gxCmdQueue_s aq155 __asm__("__C3D_Context");if(!aq155.entries||!gxCmdQueueWait(&aq155,-1))return;}
 LightLock_Lock(&lg155);for(unsigned k=0;k<NP155;k++){Slot155*q=pg155+k;if(q->page&&(shutdown||pressure||q->retiring)){__atomic_store_n(&q->live,NULL,__ATOMIC_RELEASE);linearFree(q->page);charged155-=q->bytes;q->retiring=NULL;q->page=NULL;q->bytes=0;++stat155[9];}}
 if(pressure)++stat155[11];if(!charged155){__atomic_store_n(&have155,0,__ATOMIC_RELEASE);interval155=0;}__atomic_store_n(&retiring155,0,__ATOMIC_RELEASE);LightLock_Unlock(&lg155);
}

void ddRetireCourse157(const DDMesh*),ddNoteWave157(const DDMesh*,const DDMesh*);
extern void ddRetireShadow137(const DDMesh *);
extern void ddPrepareShadow137(const DDMesh *,unsigned);
#include "material.h"
#include <math.h>
// The original mesh is still used for live player draws. UV1 is otherwise
// unused for a second normal texgen. A primary normal texgen replaces UV0;
// if the second unit used a copy of UV0, preserve it in UV1 first.
static __attribute__((noinline)) void bakeEnv183(DDMesh *mesh,const DDMaterials*tab){
    if(!mesh||!tab||tab->count!=mesh->shapeCount)return;
    uint8_t*base=(uint8_t*)mesh;
    DDMeshShape*shapes=(DDMeshShape*)(base+mesh->shapes);
    const DDMeshGroup*groups=(const DDMeshGroup*)(base+mesh->groups);
    DDMeshVertex*vertices=(DDMeshVertex*)(base+mesh->vertices);
    const uint16_t*indices=(const uint16_t*)(base+mesh->indices);
    for(unsigned j=0;j<tab->count;++j){
        const DDMaterial *m=tab->items+j;
        if(m->padding[3]&&j<2&&tab->textures==4&&(tab->count==3||tab->count==4))
            continue; // Leave original box normals and texture coordinates intact.
        unsigned e=m->environment;
        if(!e||e>DD_ENV_THUNDER_BASE_PROJ||m->shape>=mesh->shapeCount||
           (m->indirect&&!m->padding[0])||m->wave)continue;
        // Multiplayer box models have two normal generators on the same
        // shell, followed by a separate UV animation on the question mark.
        int double183=e==DD_ENV_VIEW_BASE && m->gens==3 && m->count==3 &&
            m->gen[0][1]==1 && m->gen[1][1]==1 && m->gen[2][1]==4;
        if(m->gens>2&&!double183)continue;
        unsigned unit=ddEnvUnit(e),dst=unit||e==DD_ENV_THUNDER_BASE_PROJ;
        if(unit>=m->gens||m->gen[unit][1]!=1)continue;
        DDMeshShape *s=shapes+m->shape;
        if(!(s->attributes&(1u<<10))||(s->attributes&0x8100u))continue;
        int copy=!dst&&m->gens==2&&m->gen[1][1]==4;
        if((dst||copy||double183)&&(s->attributes&(1u<<14)))continue;
        // Authored fixed pose, independent of camera and current race light.
        // Exported empty effect matrices use a standard sphere-map basis.
        float row[2][4];memcpy(row,m->envRows,sizeof row);
        // The two Rainbow reflectors use an STQ normal matrix. The baked
        // stream has Q=1, so center its unit disc with a constant term.
        if(mesh->vertexCount==14729 && mesh->indexCount==37014 &&
           mesh->shapeCount==18 && mesh->groupCount==18 &&
           (m->shape==9||m->shape==10) && s->count==1 &&
           groups[s->first].count==(m->shape==9?2304:1893) &&
           m->gens==2 && dst && e==DD_ENV_VIEW_SECOND_PROJ){
            const float projected186[2][4]={{.5f,0,.5f,0},{0,-.5f,.5f,0}};
            if(!memcmp(row,projected186,sizeof row)){
                row[0][2]=row[1][2]=0.f;
                row[0][3]=row[1][3]=.5f;
            }
        }
        float u=0,v=0;
        for(unsigned k=0;k<3;k++){u+=row[0][k]*row[0][k];v+=row[1][k]*row[1][k];}
        if(!(u>1.e-7f&&u<16.f&&v>1.e-7f&&v<16.f&&fabsf(row[0][3])<8.f&&fabsf(row[1][3])<8.f)){
            const float standard[2][4]={{.5f,0,0,.5f},{0,-.5f,0,.5f}};
            memcpy(row,standard,sizeof row);
        }
        for(unsigned g=0;g<s->count;++g){
            const DDMeshGroup *group=groups+s->first+g;
            for(unsigned ix=0;ix<group->count;++ix){
                DDMeshVertex *p=vertices+indices[group->first+ix];
                // reserved[0:1] hold the CLS1 source index. Byte 2 is zero
                // in the decoder and identifies repeated strip indices here.
                if(p->reserved[2]==0xb7)continue;
                p->reserved[2]=0xb7;
                if(copy)memcpy(p->uv1,p->uv,sizeof p->uv);
                float *out=dst?p->uv1:p->uv;
                const float *n=p->normal;
                float d=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
                float inv=(d>1.e-8f&&d<1.e8f)?1.f/sqrtf(d):0;
                for(unsigned r=0;r<2;r++){
                    const float *a=row[r];
                    out[r]=a[3]+(inv?(a[0]*n[0]+a[1]*n[1]+a[2]*n[2])*inv:0.f);
                    if(double183)p->uv1[r]=out[r];
                }
            }
        }
        s->attributes|=dst?0x8000u:0x0100u;
    }
}

// J189. On the regular shells and the flying shell the upper dome is a
// separate UV island. Use its authored mirrored IA8 offsets at texel
// resolution, not at just the 25 vertices. One immutable GX I4 page:
// x=0..63 dome, x=128..191 original shine, with clamped side gutters.
// UV1 for rim, underside and spikes can extend more than 0.5 past the
// original page. Keep its original scale and bilinear footprint intact.
static uint8_t shellPage189[8192] __attribute__((aligned(32)));
static unsigned pageReady189;
static LightLock pageLock189=1;
static uint32_t shellHash189(const uint8_t *p,unsigned n){
    uint32_t h=2166136261u;
    while(n--)h=(h^*p++)*16777619u;
    return h;
}
static unsigned shellI4189(const uint8_t *r,int x,int y){
    x=x<0?0:x>63?63:x;y=y<0?0:y>63?63:y;
    unsigned i=((y>>3)*8+(x>>3))*32+(y&7)*4+((x&7)>>1);
    return (r[i]>>((x&1)?0:4))&15;
}
static unsigned shine189(const uint8_t *r,int s,int t){
    s=s<64?0:s>8128?8064:s-64;t=t<64?0:t>8128?8064:t-64;
    int x=s>>7,y=t>>7,u=s&127,v=t&127;
    unsigned a=shellI4189(r,x,y)*(128-u)+shellI4189(r,x+1,y)*u;
    unsigned b=shellI4189(r,x,y+1)*(128-u)+shellI4189(r,x+1,y+1)*u;
    return (a*(128-v)+b*v+8192)>>14;
}
// The original mirrored IA8 field and the shell colour share UV0.
 // Keep some relief in the diffuse term when the fixed, low-resolution
 // reflection averages the two slopes of a panel boundary together.
static uint8_t groove237[32*32];
void ddGrooves237(uint8_t *dst,const DDImage *im,unsigned bytes){
    if(!pageReady189||!dst||!im->data||im->s!=2||im->t!=2)return;
    uint32_t id=shellHash189(im->data,2048);
    if(id!=0x72e66d2fu&&id!=0x347cc7acu&&id!=0xf595b22du)return;
    for(unsigned y=0;y<32;y++)for(unsigned x=32;x<64;x++){
        unsigned a=groove237[32*y+x-32];
        if(!a)continue;
        unsigned v=63-y;
        unsigned i=((v/8)*8+x/8)*64+(x&1)+2*(v&1)+2*(x&2)+4*(v&2)+4*(x&4)+8*(v&4);
        uint8_t *rgb=dst+i*bytes+bytes-3; // BGR or ABGR
        for(unsigned c=0;c<3;c++)rgb[c]=(rgb[c]*(256-a)+128)>>8;
    }
}
static void buildShell189(const uint8_t*r,const uint8_t*b){
    for(int y=0;y<64;y++)for(int x=0;x<256;x++){
        unsigned l;
        if(x<64){
            // Unwrapped dome spans u=.5..1.5, v=-.5..+.5.
            unsigned i=x<32?32+x:95-x,j=y<32?31-y:y-32;
            unsigned addr=((j>>2)*16+(i>>2))*32+(j&3)*8+(i&3)*2;
            int A=b[addr]-128,I=b[addr+1]-128;
            // Same signed GX STU displacement as dd_shell_sampler.inc.
            int ds=(-1024*A-11*I)>>4,dt=(2026*I)>>4;
            // Broad fixed light on the dome, stable in item space.
            int s=4096+(2*x-63)*32,t=4096+(2*y-63)*32;
            l=shine189(r,s+ds,t+dt);
            if(x<32&&y<32){
                unsigned da=__builtin_abs(A+1),di=__builtin_abs(I+1);
                unsigned slope=da>di?da:di;
                // Neutral pixels (127/127) and mild curvature stay intact.
                // At steep slopes retain at least 68.75% of diffuse light.
                groove237[j*32+i-32]=slope<10?0:slope>49?80:2*(slope-9);
            }
        }else l=shellI4189(r,x-128,y);
        unsigned k=((y>>3)*32+(x>>3))*32+(y&7)*4+((x&7)>>1);
        if(x&1)shellPage189[k]|=l;else shellPage189[k]=l<<4;
    }
}
static int dome189(const DDMeshVertex *p){
    return p->uv[0]>.5f&&p->uv[0]<1.5f&&p->uv[1]>-.5f&&p->uv[1]<.5f;
}
static __attribute__((noinline)) DDImage *bakeShell189(DDMesh *mesh,const DDMaterials *tab,DDImage *old){
    const DDMaterial *m=tab->items;
    unsigned fly=mesh->shapeCount==2;
    if(!m||!tab->images||tab->count!=1+fly||mesh->shapeCount!=tab->count||
        mesh->vertexCount!=(fly?258:105)||mesh->groupCount!=tab->count||
        mesh->indexCount!=(fly?730:364)||tab->textures!=3+fly||
        !m->padding[0]||m->indirect!=1||m->environment!=DD_ENV_WORLD_SECOND||
        m->count!=2||m->gens!=2||m->shape||m->tex[0]!=fly||m->tex[1]!=1+fly||
        m->tex[2]!=2+fly||(fly&&(m[1].tex[0]||m[1].gens!=1)))return NULL;
    DDImage *d=tab->images+fly,*r=d+1,*b=r+1;
    int reused=r->data==shellPage189;
    if(!d->data||!r->data||!b->data||d->fmt!=14||d->w!=64||d->h!=64||
       r->fmt||r->w!=(reused?256:64)||r->h!=64||r->s||r->t||r->min!=1||r->mag!=1||
       b->w!=64||b->h!=64||b->fmt!=3||b->s!=2||b->t!=2||
       (!reused&&shellHash189(r->data,2048)!=0x8ddff09bu)||
       shellHash189(b->data,8192)!=0x040205feu)return NULL;
    uint8_t *base=(uint8_t*)mesh;
    const DDMeshShape *shape=(const void*)(base+mesh->shapes);
    const DDMeshGroup *g=(const void*)(base+mesh->groups);
    const uint16_t *idx=(const void*)(base+mesh->indices);
    DDMeshVertex *v=(void*)(base+mesh->vertices);
    if(!(shape->attributes&0x8000)||shape->first||shape->count!=1||
        g->first||g->kind||g->count!=(fly?489:363))return NULL;
    uint8_t seen[258]={0};
    unsigned n=0;
    for(unsigned i=0;i<g->count;i++){
        unsigned k=idx[i];if(k>=mesh->vertexCount)return NULL;
        if(!seen[k]){
            if(v[k].reserved[2]!=0xb7||!(v[k].uv1[0]>-.99f&&v[k].uv1[0]<1.99f))return NULL;
            seen[k]=1;n+=dome189(v+k);
        }
        if(i%3&&dome189(v+k)!=dome189(v+idx[i-1]))return NULL;
    }
    if(n!=25)return NULL;
    LightLock_Lock(&pageLock189);
    if(!pageReady189){buildShell189(r->data,b->data);pageReady189=1;}
    LightLock_Unlock(&pageLock189);
    for(unsigned k=0;k<mesh->vertexCount;k++)if(seen[k]){
        DDMeshVertex *p=v+k;
        if(dome189(p)){
            p->uv1[0]=(p->uv[0]-.5f)*.25f;p->uv1[1]=p->uv[1]+.5f;
        }else p->uv1[0]=.5f+p->uv1[0]*.25f;
    }
    *old=*r;r->data=shellPage189;r->w=256;r->mip=0;
    return r;
}


// DD_CITY251. Compact only the supplementary Rainbow Road SIMPLE+ city.
// Keep the distant street texture and all 48 block sections at half height. Four
// octagonal towers share the facade sampler with their new low-poly roofs.
// No full-screen black sheet. No dynamic allocations or per-frame rebuild.
static void city251(DDMesh *m){
    uint8_t *b=(uint8_t *)m;
    const DDMeshShape *s=(const DDMeshShape *)(b+m->shapes);
    DDMeshGroup *groups=(DDMeshGroup *)(b+m->groups);
    if(s[16].first!=16||s[17].first!=17||s[8].first!=8||
       s[16].count!=1||s[17].count!=1||s[8].count!=1||
       groups[16].first!=34152||groups[16].count!=2682||
       groups[17].first!=36834||groups[17].count!=180||
       groups[8].first!=20108||groups[8].count!=864)return;
    uint16_t *out=(uint16_t *)(b+m->indices)+34152;
    DDMeshVertex *v=(DDMeshVertex *)(b+m->vertices);
    const unsigned signature251=858961413u;
    static const uint16_t blocks251[48*30]={
        14589,14590,14591,14591,14590,14592,13140,13141,13142,13142,13141,13143,13136,13137,13138,13138,13137,13139,13144,13145,13146,13146,13145,13147,13180,13181,13182,13182,13181,13183,
        14585,14586,14587,14587,14586,14588,13156,13157,13158,13158,13157,13159,13152,13153,13154,13154,13153,13155,13160,13161,13162,13162,13161,13163,13148,13149,13150,13150,13149,13151,
        14581,14582,14583,14583,14582,14584,13172,13173,13174,13174,13173,13175,13168,13169,13170,13170,13169,13171,13176,13177,13178,13178,13177,13179,13164,13165,13166,13166,13165,13167,
        14593,14594,14595,14595,14594,14596,13188,13189,13190,13190,13189,13191,13192,13193,13194,13194,13193,13195,13184,13185,13186,13186,13185,13187,13196,13197,13198,13198,13197,13199,
        14597,14598,14599,14599,14598,14600,13204,13205,13206,13206,13205,13207,13208,13209,13210,13210,13209,13211,13200,13201,13202,13202,13201,13203,13212,13213,13214,13214,13213,13215,
        14601,14602,14603,14603,14602,14604,13220,13221,13222,13222,13221,13223,13224,13225,13226,13226,13225,13227,13216,13217,13218,13218,13217,13219,13420,13421,13422,13422,13421,13423,
        14557,14558,14559,14559,14558,14560,13228,13229,13230,13230,13229,13231,13232,13233,13234,13234,13233,13235,13745,13746,13747,13747,13746,13748,13236,13237,13238,13238,13237,13239,
        14561,14562,14563,14563,14562,14564,13244,13245,13246,13246,13245,13247,13248,13249,13250,13250,13249,13251,13240,13241,13242,13242,13241,13243,13252,13253,13254,13254,13253,13255,
        14565,14566,14567,14567,14566,14568,13260,13261,13262,13262,13261,13263,13264,13265,13266,13266,13265,13267,13256,13257,13258,13258,13257,13259,13268,13269,13270,13270,13269,13271,
        14569,14570,14571,14571,14570,14572,13276,13277,13278,13278,13277,13279,13280,13281,13282,13282,13281,13283,13272,13273,13274,13274,13273,13275,13288,13289,13290,13290,13289,13291,
        14537,14538,14539,14539,14538,14540,13685,13686,13687,13687,13686,13688,13689,13690,13691,13691,13690,13692,13681,13682,13683,13683,13682,13684,13284,13285,13286,13286,13285,13287,
        14577,14578,14579,14579,14578,14580,13312,13313,13314,13314,13313,13315,13316,13317,13318,13318,13317,13319,13308,13309,13310,13310,13309,13311,13320,13321,13322,13322,13321,13323,
        14433,14434,14435,14435,14434,14436,13508,13509,13510,13510,13509,13511,13512,13513,13514,13514,13513,13515,13504,13505,13506,13506,13505,13507,13324,13325,13326,13326,13325,13327,
        14437,14438,14439,14439,14438,14440,13332,13333,13334,13334,13333,13335,13336,13337,13338,13338,13337,13339,13328,13329,13330,13330,13329,13331,13340,13341,13342,13342,13341,13343,
        14441,14442,14443,14443,14442,14444,13348,13349,13350,13350,13349,13351,13352,13353,13354,13354,13353,13355,13344,13345,13346,13346,13345,13347,13356,13357,13358,13358,13357,13359,
        14445,14446,14447,14447,14446,14448,13364,13365,13366,13366,13365,13367,13368,13369,13370,13370,13369,13371,13360,13361,13362,13362,13361,13363,13372,13373,13374,13374,13373,13375,
        14449,14450,14451,14451,14450,14452,13380,13381,13382,13382,13381,13383,13384,13385,13386,13386,13385,13387,13376,13377,13378,13378,13377,13379,13388,13389,13390,13390,13389,13391,
        14453,14454,14455,14455,14454,14456,13396,13397,13398,13398,13397,13399,13400,13401,13402,13402,13401,13403,13392,13393,13394,13394,13393,13395,13404,13405,13406,13406,13405,13407,
        14457,14458,14459,14459,14458,14460,13412,13413,13414,13414,13413,13415,13416,13417,13418,13418,13417,13419,13408,13409,13410,13410,13409,13411,14321,14322,14323,14323,14322,14324,
        14605,14606,14607,14607,14606,14608,13428,13429,13430,13430,13429,13431,13432,13433,13434,13434,13433,13435,13424,13425,13426,13426,13425,13427,13436,13437,13438,13438,13437,13439,
        14417,14418,14419,14419,14418,14420,13444,13445,13446,13446,13445,13447,13448,13449,13450,13450,13449,13451,13440,13441,13442,13442,13441,13443,13452,13453,13454,13454,13453,13455,
        14421,14422,14423,14423,14422,14424,13460,13461,13462,13462,13461,13463,13464,13465,13466,13466,13465,13467,13456,13457,13458,13458,13457,13459,13468,13469,13470,13470,13469,13471,
        14425,14426,14427,14427,14426,14428,13476,13477,13478,13478,13477,13479,13480,13481,13482,13482,13481,13483,13472,13473,13474,13474,13473,13475,13484,13485,13486,13486,13485,13487,
        14429,14430,14431,14431,14430,14432,13492,13493,13494,13494,13493,13495,13496,13497,13498,13498,13497,13499,13488,13489,13490,13490,13489,13491,13500,13501,13502,13502,13501,13503,
        14305,14306,14307,14307,14306,14308,13558,13559,13560,13560,13559,13561,13562,13563,13564,13564,13563,13565,13554,13555,13556,13556,13555,13557,13566,13567,13568,13568,13567,13569,
        13877,13878,13879,13879,13878,13880,14304,14303,14301,14301,14303,14302,13570,13571,13572,13572,13571,13573,14298,14297,14295,14295,14297,14296,13574,13575,13576,13576,13575,13577,
        14309,14310,14311,14311,14310,14312,13582,13583,13584,13584,13583,13585,13586,13587,13588,13588,13587,13589,13578,13579,13580,13580,13579,13581,13590,13591,13592,13592,13591,13593,
        14529,14530,14531,14531,14530,14532,13653,13654,13655,13655,13654,13656,13657,13658,13659,13659,13658,13660,13841,13842,13843,13843,13842,13844,13661,13662,13663,13663,13662,13664,
        14533,14534,14535,14535,14534,14536,13669,13670,13671,13671,13670,13672,13673,13674,13675,13675,13674,13676,13665,13666,13667,13667,13666,13668,13677,13678,13679,13679,13678,13680,
        14513,14514,14515,14515,14514,14516,13781,13782,13783,13783,13782,13784,13785,13786,13787,13787,13786,13788,13693,13694,13695,13695,13694,13696,13789,13790,13791,13791,13790,13792,
        14541,14542,14543,14543,14542,14544,13701,13702,13703,13703,13702,13704,13705,13706,13707,13707,13706,13708,13697,13698,13699,13699,13698,13700,13709,13710,13711,13711,13710,13712,
        14545,14546,14547,14547,14546,14548,13717,13718,13719,13719,13718,13720,13721,13722,13723,13723,13722,13724,13713,13714,13715,13715,13714,13716,13725,13726,13727,13727,13726,13728,
        14549,14550,14551,14551,14550,14552,13733,13734,13735,13735,13734,13736,13737,13738,13739,13739,13738,13740,13729,13730,13731,13731,13730,13732,13741,13742,13743,13743,13742,13744,
        14313,14314,14315,14315,14314,14316,13753,13754,13755,13755,13754,13756,13757,13758,13759,13759,13758,13760,13749,13750,13751,13751,13750,13752,13761,13762,13763,13763,13762,13764,
        14317,14318,14319,14319,14318,14320,13769,13770,13771,13771,13770,13772,13773,13774,13775,13775,13774,13776,13765,13766,13767,13767,13766,13768,13777,13778,13779,13779,13778,13780,
        14517,14518,14519,14519,14518,14520,13797,13798,13799,13799,13798,13800,13801,13802,13803,13803,13802,13804,13793,13794,13795,13795,13794,13796,13805,13806,13807,13807,13806,13808,
        14521,14522,14523,14523,14522,14524,13813,13814,13815,13815,13814,13816,13817,13818,13819,13819,13818,13820,13809,13810,13811,13811,13810,13812,13821,13822,13823,13823,13822,13824,
        14525,14526,14527,14527,14526,14528,13829,13830,13831,13831,13830,13832,13833,13834,13835,13835,13834,13836,13825,13826,13827,13827,13826,13828,13837,13838,13839,13839,13838,13840,
        14013,14014,14015,14015,14014,14016,14393,14394,14395,14395,14394,14396,14397,14398,14399,14399,14398,14400,14389,14390,14391,14391,14390,14392,14401,14402,14403,14403,14402,14404,
        14477,14478,14479,14479,14478,14480,14409,14410,14411,14411,14410,14412,14413,14414,14415,14415,14414,14416,14405,14406,14407,14407,14406,14408,14229,14230,14231,14231,14230,14232,
        14481,14482,14483,14483,14482,14484,14237,14238,14239,14239,14238,14240,14241,14242,14243,14243,14242,14244,14233,14234,14235,14235,14234,14236,14245,14246,14247,14247,14246,14248,
        14485,14486,14487,14487,14486,14488,14253,14254,14255,14255,14254,14256,14257,14258,14259,14259,14258,14260,14249,14250,14251,14251,14250,14252,14553,14554,14555,14555,14554,14556,
        14489,14490,14491,14491,14490,14492,14265,14266,14267,14267,14266,14268,14269,14270,14271,14271,14270,14272,14261,14262,14263,14263,14262,14264,14273,14274,14275,14275,14274,14276,
        14493,14494,14495,14495,14494,14496,14281,14282,14283,14283,14282,14284,14285,14286,14287,14287,14286,14288,14277,14278,14279,14279,14278,14280,14289,14290,14291,14291,14290,14292,
        14461,14462,14463,14463,14462,14464,14329,14330,14331,14331,14330,14332,14333,14334,14335,14335,14334,14336,14325,14326,14327,14327,14326,14328,14337,14338,14339,14339,14338,14340,
        14465,14466,14467,14467,14466,14468,14345,14346,14347,14347,14346,14348,14349,14350,14351,14351,14350,14352,14341,14342,14343,14343,14342,14344,14353,14354,14355,14355,14354,14356,
        14469,14470,14471,14471,14470,14472,14361,14362,14363,14363,14362,14364,14365,14366,14367,14367,14366,14368,14357,14358,14359,14359,14358,14360,14369,14370,14371,14371,14370,14372,
        14473,14474,14475,14475,14474,14476,14377,14378,14379,14379,14378,14380,14381,14382,14383,14383,14382,14384,14373,14374,14375,14375,14374,14376,14385,14386,14387,14387,14386,14388,
    };

    unsigned h=2166136261u;
    for(unsigned n=0;n<2682;++n)h=(h^out[n])*16777619u;
    if(h!=signature251)return;
    static const uint16_t peak[4]={8424,8414,8405,8376};
    for(unsigned k=0;k<4;++k){
        const DDMeshVertex *p=v+peak[k],*foot=v+13027+27*k;
        float dx=p->pos[0]-foot->pos[0],dz=p->pos[2]-foot->pos[2];
        if(!(p->pos[1]>-3000.f && p->pos[1]<-2900.f &&
             dx*dx<4.f && dz>4850.f && dz<4870.f))return;
    }
    // The street is the anchor, not the individual mesh minimum. Foundations
    // penetrate the road and two penthouses sit above their parent roof.
    if(v[14609].pos[1]!=-32985.f)return;
    for(unsigned i=13027;i<13136;++i){
        v[i].pos[1]=(v[i].pos[1]-32985.f)*.5f;
        v[i].uv[1]=(v[i].uv[1]-3.057645f)*.5f;
    }
    unsigned n=0;
    for(unsigned k=0;k<4;++k){
        unsigned first=13027+27*k;
        for(unsigned a=0;a<8;++a){
            unsigned lo=first+2*a,c=lo+1;
            unsigned hi=first+18+a+(k==3&&a>=2),next=hi+1+(k==3&&a==1);
            v[c]=v[hi];
            memcpy(v[c].pos,v[peak[k]].pos,3*sizeof(float));
            v[c].pos[1]=(v[c].pos[1]-32985.f)*.5f;
            memcpy(v[c].rgba,v[peak[k]].rgba,sizeof(v[c].rgba));
            v[c].uv[0]=(v[hi].uv[0]+v[next].uv[0])*.5f;
            v[c].uv[1]-=.375f;
            out[n+3*a]=c;out[n+3*a+1]=next;out[n+3*a+2]=hi;
            unsigned q=n+24+6*a;
            out[q]=lo;out[q+1]=hi;out[q+2]=lo+2;
            out[q+3]=lo+2;out[q+4]=hi;out[q+5]=next;
        }
        n+=72;
    }
    // Four live towers plus a single baked atlas on the unchanged street islands.
    // Legacy assets take the original 48-building compact geometry below.
    extern const unsigned char *ddCityPage308;
    if(ddCityPage308 && groups[17].first==36834 && groups[17].count==180){
        for(unsigned j=14609;j<14729;++j){
            v[j].uv[0]=(v[j].pos[0]+134000.f)*(1.f/244000.f);
            v[j].uv[1]=(v[j].pos[2]+125000.f)*(1.f/244000.f);
        }
        groups[16].count=n;
        groups[8].count=0;
        return;
    }
    // The source UV seams split roof and wall vertices. Scale each once.
    uint8_t seen[192]={0};
    for(unsigned i=0;i<48*30;++i){
        unsigned j=blocks251[i],bit=j-13136;
        if(!(seen[bit>>3]&(1u<<(bit&7)))){
            seen[bit>>3]|=1u<<(bit&7);
            v[j].pos[1]=(v[j].pos[1]-32985.f)*.5f;
            if(i%30>=6)v[j].uv[1]=(v[j].uv[1]-4.497114f)*.5f;
        }
        out[n++]=j;
    }
    groups[16].count=n;
    groups[8].count=0;
}

// The unused heart shares shape 9 with visible decorations. Filter its
// isolated component after UV baking and before any visibility bins exist.
static __attribute__((noinline,noclone)) void sky190(DDMesh*m){
    if(m->shapeCount!=18||m->groupCount!=18||m->vertexCount!=14729||m->indexCount!=37014)return;
    u8 *b=(u8*)m;
    const DDMeshShape*s=(const DDMeshShape*)(b+m->shapes)+9;
    if(s->count!=1||s->first>=18)return;
    DDMeshGroup*g=(DDMeshGroup*)(b+m->groups)+s->first;
    if(g->first!=22142||g->count!=2304)return;
    const DDMeshVertex*v=(const DDMeshVertex*)(b+m->vertices);
    uint16_t*i=(uint16_t*)(b+m->indices)+g->first;
    unsigned hidden=0;
    for(unsigned t=0;t<2304;t+=3){
        unsigned n=0;
        for(unsigned j=0;j<3;j++){
            unsigned k=i[t+j];if(k>=m->vertexCount)return;
            const float*p=v[k].pos;
            if(p[2]<30000.f)continue;
            if(!(p[2]>126000.f&&p[2]<130000.f&&p[0]>-17700.f&&p[0]<-6600.f&&p[1]>40900.f&&p[1]<49800.f))return;
            n++;
        }
        if(n&&n!=3)return;
        hidden+=n;
    }
    if(hidden!=408)return;
    unsigned w=0;
    for(unsigned t=0;t<2304;t+=3)
        if(v[i[t]].pos[2]<30000.f){i[w++]=i[t];i[w++]=i[t+1];i[w++]=i[t+2];}
    extern unsigned ddCourseStyle245;
    if(ddCourseStyle245==2){
        // Both reduced courses keep the two complete visible statue groups.
        unsigned out;
        const DDMeshShape*roof=(const DDMeshShape*)(b+m->shapes)+8;
        if(roof->count==1&&roof->first<18){
            DDMeshGroup*rg=(DDMeshGroup*)(b+m->groups)+roof->first;
            if(rg->first==20108&&rg->count==2034){
                uint16_t *q=(uint16_t*)(b+m->indices)+rg->first;
                out=0;
                for(unsigned t=0;t<rg->count;t+=3)if(v[q[t]].pos[1]<0){
                    q[out++]=q[t];q[out++]=q[t+1];q[out++]=q[t+2];
                }
                rg->count=out;
            }
        }
        if(w==1896)city251(m);
    }
    g->count=w;
}
extern void ddM1Admit232(const DDMesh*),ddM1Freed232(const DDMesh*);
static DDMesh *create183(const void *src,unsigned capacity,DDMaterials *table){
    DDMesh *mesh;
    unsigned bytes=ddPackMesh(src,capacity,allocateMesh,&mesh);
    if(!mesh)return NULL;
    DDImage old189,*slot189=NULL;
    if(bytes&&table){
        if(mesh->vertexCount==15123 && mesh->indexCount==33492){
            extern int ddRestore254(const void*,unsigned,DDMesh*,DDMaterials*);
            ddRestore254(src,capacity,mesh,table);
        }
        bakeEnv183(mesh,table);
        sky190(mesh);
        if((mesh->vertexCount==105||mesh->vertexCount==258)&&table->count)
            slot189=bakeShell189(mesh,table,&old189);
    }
    if(!bytes||R_FAILED(GSPGPU_FlushDataCache(mesh,bytes))){
        if(slot189)*slot189=old189;
        linearFree((uint8_t*)mesh-offsetof(Allocation,mesh));return NULL;
    }
    if(mesh->vertexCount==568)ddPrepareShadow137(mesh,bytes);
    if(table)ddM1Admit232(mesh);
    return mesh;
}
DDMesh *ddCreateMesh(const void *src,unsigned capacity){return create183(src,capacity,NULL);}
void ddRetireMesh(DDMesh *mesh){
    if(!mesh)return;
    ddRetireCourse157(mesh);ddEyeDrop159(mesh);ddInputRetire155(mesh);ddRetireShadow137(mesh);
    Allocation *item=(Allocation*)((uint8_t*)mesh-offsetof(Allocation,mesh));
    LightLock_Lock(&lock);
    item->next=pending;pending=item;
    LightLock_Unlock(&lock);
}
void ddReleaseMeshes(void){
    LightLock_Lock(&lock);
    Allocation *list=pending;pending=NULL;
    LightLock_Unlock(&lock);
    while(list){Allocation *next=list->next;ddPuddleReleaseSource(&list->mesh);ddEyeFreed159(&list->mesh);ddM1Freed232(&list->mesh);linearFree(list);list=next;}
}

#include "material.h"
// PICA has no dependent texture fetch. Approximate this one static indirect
// transform by sampling its I8 offsets on a subdivided surface at load time.
enum { steps=16, triangles=18, waveV=triangles*(steps+1)*(steps+2)/2,
       waveI=3*triangles*steps*steps };
typedef struct {
    DDMesh header;
    DDMeshShape shape;
    DDMeshGroup group;
    DDMeshVertex vertices[waveV];
    uint16_t indices[waveI];
    DDWaveBounds80 bounds80[triangles];
    unsigned boundsMagic80;
} Wave;
const DDWaveBounds80 *ddStaticWaveBounds80(const DDMesh *wave,const DDMesh *owner){
    if(!wave||!owner||wave==owner||wave->shapeCount!=1||wave->groupCount!=1||
       wave->vertexCount!=waveV||wave->indexCount!=waveI||
       wave->shapes!=offsetof(Wave,shape)||wave->groups!=offsetof(Wave,group)||
       wave->vertices!=offsetof(Wave,vertices)||wave->indices!=offsetof(Wave,indices))return NULL;
    if(owner->indexCount>0x100000||owner->indices>0x400000)return NULL;
    unsigned end=(owner->indices+2*owner->indexCount+31)&~31u;
    if((const uint8_t*)wave!=(const uint8_t*)owner+end)return NULL;
    const Wave *w=(const Wave*)wave;
    return w->boundsMagic80==0x57415645u?w->bounds80:NULL;
}
static float intensity(const uint8_t *map,unsigned x,unsigned y){
    x&=63;y&=63;
    return map[((y/4)*8+x/8)*32+(y%4)*8+x%8];
}
static int bake(Wave *out,const DDMesh *src,const DDMaterial *m,const DDImage *warp){
    const uint8_t *base=(const uint8_t*)src;
    if(m->shape>=src->shapeCount)return 0;
    out->shape=((const DDMeshShape*)(base+src->shapes))[m->shape];
    if(out->shape.count!=1)return 0;
    out->group=((const DDMeshGroup*)(base+src->groups))[out->shape.first];
    if(out->group.count!=3*triangles||out->group.used!=1)return 0;
    const uint16_t *idx=(const uint16_t*)(base+src->indices)+out->group.first;
    const DDMeshVertex *v=(const DDMeshVertex*)(base+src->vertices);
    out->shape.first=out->group.first=0;
    out->group.count=waveI;
    out->header=(DDMesh){1,1,waveV,waveI,offsetof(Wave,shape),offsetof(Wave,group),
        offsetof(Wave,vertices),offsetof(Wave,indices)};
    uint16_t *dst=out->indices;
    unsigned n=0;
    for(unsigned t=0;t<triangles;t++,idx+=3){
        const DDMeshVertex *a=v+idx[0],*b=v+idx[1],*c=v+idx[2];
        for(unsigned i=0;i<=steps;i++){
            unsigned row=n,next=row+steps+1-i;
            for(unsigned j=0;j<=steps-i;j++){
                DDMeshVertex *p=out->vertices+n++;
                *p=*a;
                float u=(float)i/steps,w=(float)j/steps,r=1-u-w;
#define MIX(f) (a->f*r+b->f*u+c->f*w)
                for(unsigned k=0;k<3;k++){
                    p->pos[k]=MIX(pos[k]);p->normal[k]=MIX(normal[k]);
                }
                for(unsigned k=0;k<4;k++)p->rgba[k]=(uint8_t)(MIX(rgba[k])+.5f);
                float s=MIX(uv[0]),h=MIX(uv[1]);
#undef MIX
                float x=(s+m->uv[1][2])*64-.5f,y=(h+m->uv[1][3])*64-.5f;
                if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))return 0;
                int l=(int)x,d=(int)y;
                l-=l>x;d-=d>y;x-=l;y-=d;
                float top=intensity(warp->data,l,d)*(1-x)+intensity(warp->data,l+1,d)*x;
                float bot=intensity(warp->data,l,d+1)*(1-x)+intensity(warp->data,l+1,d+1)*x;
                float offset=(top*(1-y)+bot*y-128)*(.1f/(256*8));
                p->uv[0]=s+offset;p->uv[1]=h+offset;
                if(j+i<steps){
                    *dst++=row+j;*dst++=next+j;*dst++=row+j+1;
                    if(j+i+1<steps){*dst++=row+j+1;*dst++=next+j;*dst++=next+j+1;}
                }
            }
        }
    }
    if(n!=waveV||dst!=out->indices+waveI)return 0;
    // Exact positions written by bake, not bounds of a different mesh or
    // approximated uv. Allocation and bounds share the same owner lifetime.
    out->boundsMagic80=0;
    for(unsigned t=0;t<triangles;t++){
        DDWaveBounds80 *b=out->bounds80+t;
        for(unsigned k=0;k<3;k++){b->lo[k]=131073.f;b->hi[k]=-131073.f;}
        for(unsigned i=t*steps*steps*3;i<(t+1)*steps*steps*3;i++){
            unsigned idx=out->indices[i];
            if(idx>=waveV||out->vertices[idx].pos[3]!=0)return 1;
            for(unsigned k=0;k<3;k++){
                float x=out->vertices[idx].pos[k];
                if(!__builtin_isfinite(x)||x < -131072.f||x > 131072.f)return 1;
                if(x<b->lo[k])b->lo[k]=x;if(x>b->hi[k])b->hi[k]=x;
            }
        }
    }
    out->boundsMagic80=0x57415645u;return 1;
}

/* Only the one shipped PAL Dry Dry Desert main BMD uses a single direct sampler
 * from TEX1 in this layout. The original 640-triangle shape has indexed UV0 and
 * UV1 for all its vertices. Re-encode only its own vertex records once BEFORE
 * the ordinary one-time flush; all UV1 floats are copied bitwise. No texture,
 * alpha test, draw timing, visibility rule or other shape is substituted. */
static unsigned ddDesertFingerprint(const unsigned char *b,unsigned n){
 unsigned h=2166136261u;while(n--)h=(h^*b++)*16777619u;return h;
}
static int ddDesertUVAsset(const void*src,unsigned capacity,const DDMaterials*tab){
 if(!src||capacity<1436288||!tab||tab->count!=17||tab->textures!=15)return 0;
 const unsigned char*b=src;const DDMaterial *mat=tab->items+3;
 /* RARC capacity can include padding; classify the original BMD's declared size instead. */
 if(b[8]!=0x00||b[9]!=0x15||b[10]!=0xea||b[11]!=0x80||mat->shape!=16||mat->gens!=1||mat->count!=1||
    mat->indirect||mat->gen[0][0]!=1||mat->gen[0][1]!=5||mat->gen[0][2]!=60||mat->gen[0][3]!=255)return 0;
 return ddDesertFingerprint(b,1436288)==0x511bdc3fu;
}
static int ddDesertRemapMesh(DDMesh*m,unsigned bytes){
 int ok=bytes&&m->shapeCount==17&&m->vertexCount==21226;
 if(ok){
  const uint8_t*b=(const uint8_t*)m;const DDMeshShape*s=(const DDMeshShape*)(b+m->shapes);
  const DDMeshGroup*g=(const DDMeshGroup*)(b+m->groups);const uint16_t*ix=(const uint16_t*)(b+m->indices);
  DDMeshVertex*v=(DDMeshVertex*)((uint8_t*)m+m->vertices);enum {FIRST=20422,LAST=21226};
  if(s[16].count!=1||s[16].first>=m->groupCount||g[s[16].first].count!=1920||!(s[16].attributes&(1u<<14)))ok=0;
  /* Refuse unexpected sharing rather than edit another packet. */
  for(unsigned j=0;ok&&j<m->groupCount;j++){
   const DDMeshGroup*t=g+j;
   if(t->first>m->indexCount||t->count>m->indexCount-t->first){ok=0;break;}
   int target=j==s[16].first;
   for(unsigned k=0;k<t->count;k++)if(((ix[t->first+k]>=FIRST)&&(ix[t->first+k]<LAST))!=target){ok=0;break;}
  }
  if(ok)for(unsigned i=FIRST;i<LAST;i++)__builtin_memcpy(v[i].uv,v[i].uv1,sizeof v[i].uv);
 }
 return ok;
}

static DDMesh *ddCreateDesertUV1(const void *src,unsigned capacity,DDMaterials *tab){
    DDMesh *mesh;
    unsigned bytes=ddPackMesh(src,capacity,allocateMesh,&mesh);
    if(!mesh)return NULL;
    const int remapped=ddDesertRemapMesh(mesh,bytes);
    if(bytes)bakeEnv183(mesh,tab);
    if(!bytes||R_FAILED(GSPGPU_FlushDataCache(mesh,bytes))){
        linearFree((uint8_t*)mesh-offsetof(Allocation,mesh));return NULL;
    }
    if(remapped)tab->items[3].gen[0][1]=4; // desert UV remap precedes baking
    return mesh;
}

DDMesh *ddCreateModelMesh(const void *src,unsigned capacity,DDMaterials *table){
    for(unsigned i=0;i<table->count;i++){
        const DDMaterial *m=table->items+i;
        if(m->wave!=1||m->count!=1||m->gens!=2||m->tex[0]>=table->textures||
           m->tex[1]>=table->textures||m->order[0][0]||m->order[0][1]||
           m->gen[0][1]!=4||m->gen[1][1]!=4||!m->transformed[0]||!m->transformed[1]||
           m->uv[0][0]!=8||m->uv[0][1]!=8||m->uv[1][0]!=1||m->uv[1][1]!=1)continue;
        const DDImage *im=table->images+m->tex[0],*warp=table->images+m->tex[1];
        if(im->w!=256||im->h!=256||im->fmt!=14||warp->w!=64||warp->h!=64||
           warp->fmt!=1||warp->s!=1||warp->t!=1)continue;
        unsigned bytes=ddReadMesh(src,capacity,NULL,0);
        if(!bytes||bytes>UINT32_MAX-sizeof(Wave)-64)return NULL;
        unsigned off=(bytes+31)&~31u,total=off+sizeof(Wave);
        DDMesh *mesh=allocateMesh(total);
        if(!mesh)return NULL;
        Wave *wave=(Wave*)((uint8_t*)mesh+off);
        if(ddReadMesh(src,capacity,mesh,bytes)!=bytes||
           !bake(wave,mesh,m,warp)||(bakeEnv183(mesh,table),R_FAILED(GSPGPU_FlushDataCache(mesh,total)))){
            linearFree((uint8_t*)mesh-offsetof(Allocation,mesh));return NULL;
        }
        table->waveMaterial=i;table->sourceMesh=mesh;table->waveMesh=&wave->header;ddNoteWave157(mesh,&wave->header);
        return mesh;
    }
    DDMesh*base=ddDesertUVAsset(src,capacity,table)?ddCreateDesertUV1(src,capacity,table):create183(src,capacity,table);

    // Award fountain water is shape zero only, never the stone rim.
    if(base&&table->count==3&&base->shapeCount==3&&base->groupCount==3&&
       base->vertexCount==306&&base->indexCount==1296){
        const DDMaterial *a=table->items+2;
        if(a->wave==7&&!a->shape&&!a->tex[0]&&a->tex[1]==1&&a->count==1&&a->gens==2&&
           a->indirect==1&&a->transformed[0]&&a->transformed[1]&&!a->environment&&
           !__builtin_memcmp(a->stage[0]+1,(unsigned char[]){
              14,2,8,8,0,0,0,1,0,7,7,7,6,0,0,0,1,0},18)){
            table->waveMaterial=2;table->sourceMesh=table->waveMesh=base;
        }
    }
    // Diddy atari2_v is in the main mesh, with no extra specular packet.
    // Recognize the original repeat map and warp sampler without changing
    // the binding of other materials in this course.
    if(base&&table->count==17&&table->textures==18&&base->shapeCount==17&&
       base->groupCount==17&&base->vertexCount==19937&&base->indexCount==39580){
        const DDMaterial *m=table->items;
        if(m->wave==4&&m->shape==2&&m->tex[0]==16&&m->tex[1]==17&&
           m->count==1&&!m->environment&&m->gens==2&&m->indirect==1&&
           m->transformed[0]&&m->transformed[1]&&!__builtin_memcmp(m->stage[0]+1,
           (unsigned char[]){15,10,8,15,0,0,0,1,0,7,7,7,6,0,0,0,1,0},18)){
            table->sourceMesh=table->waveMesh=base;
            table->waveMaterial=0;
        }
    }
    // The specular layer and water plane share a BMD with other materials.
    // Preserve the owner mesh for both, leaving unrelated packets untouched.
    if(base&&base->shapeCount==table->count&&base->groupCount==table->count){
        const DDMaterial *m=table->items;
        unsigned n=base->vertexCount,ix=base->indexCount;
        if((table->count==4&&n==316&&ix==1074&&m[3].shape==1&&m[3].wave==4&&m[2].shape==2&&m[2].wave==3)||
           (table->count==2&&n==50&&ix==144&&m[1].shape==0&&m[1].wave==4&&m[0].shape==1&&m[0].wave==3)||
           (table->count==22&&n==17014&&ix==39074&&m[21].shape==20&&m[21].wave==4&&m[0].shape==21&&m[0].wave==3)||
           (table->count==19&&n==18791&&ix==45962&&m[5].shape==15&&m[5].wave==5&&m[6].shape==14&&m[6].wave==3)){
            table->sourceMesh=table->waveMesh=base;
            table->waveMaterial=~0u;
        }
    }
    // B111. Only the moat uses an indirect sampler. Other shapes keep
    // their ordinary binding, including the separate molten layer.
    if(base&&table->count==18&&table->textures==16&&base->shapeCount==18&&
       base->groupCount==18&&base->vertexCount==15323&&base->indexCount==28114){
        const DDMaterial *m=table->items+6;
        if(m->wave==6&&m->shape==11&&m->tex[0]==8&&m->tex[1]==9&&m->count==1&&
           !m->environment&&m->gens==2&&m->indirect==1&&m->gen[0][2]==60&&
           m->gen[1][2]==33&&!__builtin_memcmp(m->stage[0]+1,
           (unsigned char[]){15,8,10,15,0,0,0,1,0,7,4,5,7,0,0,0,1,0},18)){
            table->sourceMesh=table->waveMesh=base;
            table->waveMaterial=6;
        }
    }
    // Unlike the static baked wave, this mesh has two moving SRT tracks.
    if(base&&table->count==1&&base->shapeCount==1&&
        base->groupCount==1&&((table->items[0].wave==2&&base->vertexCount==97&&base->indexCount==384)||
        (table->items[0].wave==3&&base->vertexCount==114&&base->indexCount==444))){
        table->sourceMesh=table->waveMesh=base;
        table->waveMaterial=0;
    }

    for(unsigned i=0;i<table->count;i++)if(table->items[i].padding[0]){table->sourceMesh=base;break;}
    if(base&&capacity>=768288&&table->count==21&&table->textures==42)ddPuddleRegister(src,capacity,base,table);
    if(base&&capacity>=27232u&&table->count==1&&table->textures==1&&table->images[0].fmt==14&&table->images[0].w==256&&table->images[0].h==128&&base->shapeCount==1&&base->groupCount==1&&base->vertexCount==233&&base->indexCount==292){
        const unsigned char*b=src;if(b[8]==0&&b[9]==0&&b[10]==0x6a&&b[11]==0x60&&ddDesertFingerprint(b,27232)==0xeb347cf2u)icePrepare159(base,table->images[0].data);}
    return base;
}

#include <stdlib.h>
#include "core157.h"
enum{MaxMem157=1024*1024,MaxLin157=256*1024,Reserve157=8*1024*1024,BuildBudget157=16};
typedef struct CDoc157 {struct CDoc157*next;const DDMesh*owner,*wave; Bin157 *bins[2][64];unsigned mem,linear;} CDoc157;
static LightLock cLock157=1;static CDoc157 *current157,*retired157;static const DDMesh*wm157[4],*wp157[4];static unsigned total157,lin157;
unsigned cSerial157,budget157,cutStats157[16];
void ddNoteWave157(const DDMesh*o,const DDMesh*w){LightLock_Lock(&cLock157);for(int i=0;i<4;i++)if(!wm157[i]||wm157[i]==o){wm157[i]=o;wp157[i]=w;break;}LightLock_Unlock(&cLock157);}
static void dcStop157(void){CDoc157*d=__atomic_load_n(&current157,__ATOMIC_RELAXED);if(d){__atomic_store_n(&current157,NULL,__ATOMIC_RELEASE);d->next=retired157;retired157=d;}}
void ddCloseCourse157(void){LightLock_Lock(&cLock157);dcStop157();LightLock_Unlock(&cLock157);}
void ddRetireCourse157(const DDMesh*m){LightLock_Lock(&cLock157);if(current157&&current157->owner==m)dcStop157();for(int i=0;i<4;i++)if(wm157[i]==m)wm157[i]=wp157[i]=NULL;LightLock_Unlock(&cLock157);}
static void dcDrop157(CDoc157*d){for(int r=0;r<2;r++)for(int i=0;i<64;i++){Bin157*b=d->bins[r][i];if(b){linearFree(b->page);free(b);}}total157-=d->mem;lin157-=d->linear;free(d);++cutStats157[12];}
void ddFenceCourse157(int quit){
 if(quit){LightLock_Lock(&cLock157);unsigned l=lin157;LightLock_Unlock(&cLock157);if(l){extern gxCmdQueue_s cq157 __asm__("__C3D_Context");if(!cq157.entries||!gxCmdQueueWait(&cq157,-1))return;}}
 LightLock_Lock(&cLock157);if(!++cSerial157)++cSerial157;budget157=BuildBudget157;
 if(quit||(!(cSerial157&63u)&&lin157&&linearSpaceFree()<Reserve157))dcStop157();
 CDoc157*l=retired157;retired157=NULL;while(l){CDoc157*n=l->next;dcDrop157(l);l=n;}LightLock_Unlock(&cLock157);
}
static void prepBins157(CDoc157*d,const DDMesh*m,unsigned role){
 if(!m||!m->vertexCount||m->vertexCount>65535||!m->shapeCount||m->shapeCount>64||!m->groupCount||m->groupCount>4096||!m->indexCount||m->indexCount>1048576u||m->shapes!=32||m->groups!=32+36*m->shapeCount||m->vertices!=m->groups+32*m->groupCount||m->indices!=m->vertices+52*m->vertexCount)return;
 const uint8_t*p=(const uint8_t*)m;const DDMeshShape*s=(const void*)(p+m->shapes);const DDMeshGroup*g=(const void*)(p+m->groups);const uint16_t*idx=(const void*)(p+m->indices);const DDMeshVertex*v=(const void*)(p+m->vertices);
 for(unsigned i=0;i<m->shapeCount;i++){
  if(s[i].count!=1||s[i].first>=m->groupCount)continue;const DDMeshGroup*a=g+s[i].first;unsigned n=a->count,base=a->first;if(a->used!=1||n<768||n>65535||n%3||base>m->indexCount||n>m->indexCount-base)continue;
  unsigned nt=n/3,pitch=(nt+31)&~31u,rankSz=pitch*D157,pfSz=2*((nt+63)/64+1),side=(2*n+31)&~31u,mem=sizeof(Bin157)+rankSz+pfSz;
  if(total157+d->mem+mem>MaxMem157||lin157+d->linear+side>MaxLin157||linearSpaceFree()<Reserve157+side)continue;
  Bin157*b=calloc(1,mem);int32_t*t=malloc(4*nt);if(!b||!t){free(b);free(t);continue;}
  b->rank=(uint8_t*)(b+1);b->prefix=(uint16_t*)(b->rank+rankSz);
  int ok=rPrep157(b,v,m->vertexCount,idx+base,nt,t);free(t);if(!ok||(b->page=linearMemAlign(side,32))==NULL){free(b);continue;}
  b->first=base;d->bins[role][i]=b;d->mem+=mem;d->linear+=side;++cutStats157[9];
 }
}
void ddOpenCourse157(const DDMesh*m){
 if(!m||linearSpaceFree()<Reserve157+32768)return;unsigned fp;__asm__ volatile("vmrs %0,fpscr":"=r"(fp));if(fp&0x9f00u)return;
 LightLock_Lock(&cLock157);dcStop157();CDoc157*d=calloc(1,sizeof *d);
 if(d){d->mem=sizeof*d;d->owner=m;for(int i=0;i<4;i++)if(wm157[i]==m&&wp157[i]&&ddStaticWaveBounds80(wp157[i],m))d->wave=wp157[i];
 prepBins157(d,m,0);if(d->wave)prepBins157(d,d->wave,1);if(d->linear){total157+=d->mem;lin157+=d->linear;cutStats157[10]=total157;cutStats157[11]=lin157;__atomic_store_n(&current157,d,__ATOMIC_RELEASE);}else free(d);}
 LightLock_Unlock(&cLock157);__asm__ volatile("vmsr fpscr,%0"::"r"(fp):"memory");
}
Bin157*ddCourseBin157(const DDMesh*m,const DDMesh*source,unsigned shape){CDoc157*d=__atomic_load_n(&current157,__ATOMIC_ACQUIRE);if(!d||shape>=64)return NULL;
 if(m==d->owner)return d->bins[0][shape];if(m==d->wave&&source==d->owner)return d->bins[1][shape];return NULL;}
