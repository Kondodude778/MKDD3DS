#include "material.h"
#include "position_projection77.h"
#include "texture_srt.h"
extern double sin(double),cos(double);
typedef const uint8_t *Bytes;
typedef struct {Bytes p;unsigned n;} Block;
static unsigned h(Bytes p){return p[0]*256u+p[1];}
static unsigned w(Bytes p){return h(p)*65536u+h(p+2);}
static float scalar(Bytes p){unsigned bits=w(p);float x;__builtin_memcpy(&x,&bits,4);return x;}
static Bytes at(Block b,unsigned off,unsigned n){
    return off<=b.n&&n<=b.n-off?b.p+off:0;
}
static Bytes item(Block b,unsigned field,unsigned i,unsigned stride){
    unsigned off=w(b.p+field);
    if(off<132||off>b.n||i>=(b.n-off)/stride)return 0;
    return b.p+off+i*stride;
}
static int copy(Block b,unsigned field,unsigned i,unsigned stride,void *out){
    if(i==65535)return 1;
    Bytes p=item(b,field,i,stride);
    if(!p)return 0;
    __builtin_memcpy(out,p,stride);
    return 1;
}
static int decode(Block b,unsigned index,DDMaterial *a,unsigned textures){
    Bytes id=item(b,16,index,2);
    Bytes r=id?item(b,12,h(id),332):0;
    if(!r)return 0;
    __builtin_memset(a,0,sizeof *a);
    a->shape=a->joint=65535;
    a->mode=r[0];
    Bytes c=item(b,28,r[1],4);
    if(!c||w(c)>3)return 0;
    a->cull=w(c);
    if(!copy(b,36,r[2],1,&a->channels)||a->channels>2||
       !copy(b,52,r[3],1,&a->gens)||a->gens>8||
       !copy(b,88,r[4],1,&a->count)||!a->count||a->count>16||
       !copy(b,120,r[5],1,&a->earlyZ)||a->earlyZ>1||
       !copy(b,116,r[6],4,a->depth))return 0;
    if(w(b.p+24)&&w(b.p+24)!=w(b.p+20)){
        Bytes ind=item(b,24,index,312);
        if(!ind)return 0;
        if(ind[0])a->indirect=ind[1];
        a->padding[0]=ind[0]==1&&ind[1]==1&&h(ind+4)==2&&!h(ind+104)&&
          !w(ind+120)&&!w(ind+124)&&!ind[128]&&w(ind+132)==0x00000701&&!w(ind+136)&&!ind[140]&&ind[44]==255&&
          scalar(ind+20)==-1.f&&scalar(ind+24)==-1.f&&(int)(scalar(ind+28)*1024.f)==1013&&
          !w(ind+32)&&(int)(scalar(ind+36)*1024.f)==1013&&(int)(scalar(ind+40)*1024.f)==1013;
        // GX indirect 0, map/coord 1, 8-bit STU bias, matrix 1,
        // no wrap, previous offset, LOD override or indirect alpha.
        a->padding[1]=ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
            w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
            w(ind+20)==0x3be60000&&w(ind+36)==0x3be60000&&
            !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40);

        // Castle flame field: (A,I) biased by 128, GX_ITM_0, scale -3.
        a->padding[4]=ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
            w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==253&&
            w(ind+20)==0x3f000000&&w(ind+36)==0x3f333333&&
            !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40);
        // Beach and ceremony. Keep the distinct ST coefficients from MAT3.
        if(ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
           w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
           w(ind+20)==0x3ccccccd&&w(ind+36)==0x3c99999a&&
           !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40))a->wave=2;
        // One I8 indirect sample, bias STU, matrix 1 with exponent 4.
        if(a->wave!=2)a->wave=ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
            w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
            scalar(ind+20)==.00625f&&scalar(ind+36)==.00625f&&
            !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40);
        // Award water_c. The two axes are not interchangeable.
        if(ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
           w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
           w(ind+20)==0x3ba3d70a&&w(ind+36)==0x3b23d70a&&
           !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40))a->wave=7;
        // Shared I8 repeat lookup. STU bias, GX_ITM_0, exponent four.
        if(ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
           w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
           (w(ind+20)==0x3c8c0000||w(ind+20)==0x3ba3d70a||w(ind+20)==0x3c75c28f)&&w(ind+36)==w(ind+20)&&
           !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40))
            a->wave=w(ind+20)==0x3c8c0000?4:w(ind+20)==0x3ba3d70a?5:6;

    }
    __builtin_memset(a->color,255,sizeof a->color);
    for(unsigned i=0;i<2;i++)
        if(!copy(b,32,h(r+8+2*i),4,a->color[i])||
           !copy(b,44,h(r+20+2*i),4,a->ambient[i]))return 0;
    for(unsigned i=0;i<4;i++){
        if(!copy(b,40,h(r+12+2*i),8,a->control[i])||
           !copy(b,84,h(r+148+2*i),4,a->konst[i]))return 0;
        unsigned k=h(r+220+2*i);
        if(k==65535)continue;
        Bytes col=item(b,80,k,8);
        if(!col)return 0;
        for(unsigned j=0;j<4;j++)a->reg[i][j]=(int16_t)h(col+2*j);
    }
    for(unsigned i=0;i<8;i++){
        if(!copy(b,56,h(r+40+2*i),4,a->gen[i]))return 0;
        unsigned k=h(r+132+2*i);
        a->tex[i]=65535;
        if(k==65535)continue;
        Bytes tex=item(b,72,k,2);
        if(!tex||h(tex)>=textures)return 0;
        a->tex[i]=h(tex);
    }
    // Non-rotating SRT matrices fold into the existing texture-size
    // correction. Leave environment mapping and other projections explicit.
    for(unsigned i=0;i<2;i++){
        unsigned id=a->gen[i][2];
        if(id<30||id>=60||(id-30)%3)continue;
        unsigned k=h(r+72+2*((id-30)/3));
        if(k==65535)continue;
        Bytes q=item(b,64,k,100);
        if(!q)return 0;
        // Reflection layer: map the rotated normal into the BTI rectangle.
        // GX 2x4 (mode 10) and 3x4 (mode 11) normal generators
        // use the first two rows of the environment transform.
        int reflection=(a->gen[i][0]==0&&q[1]==11)||(a->gen[i][0]==1&&q[1]==10);
        if(!a->environment&&reflection&&a->gen[i][1]==1&&!h(q+24)){
            a->environment=i?DD_ENV_WORLD_SECOND:DD_ENV_WORLD_BASE;
            for(unsigned j=0;j<2;j++){
                float scale=scalar(q+16+4*j);
                for(unsigned k=0;k<3;k++)
                    a->envRows[j][k]=scalar(q+36+j*16+k*4)*scale*(j?-.5f:.5f);
                a->envRows[j][3]=.5f+scalar(q+28+4*j);
            }
            continue;
        }
        if(!i&&a->gen[i][0]==1&&a->gen[i][1]==1&&q[1]==6){
            a->environment=DD_ENV_VIEW_BASE;
            unsigned angle=h(q+24)>>5;double rad=((double)angle*6.2831855f)/2048.;
            ddType6Rows(scalar(q+16),scalar(q+20),(float)sin(rad),(float)cos(rad),scalar(q+4),scalar(q+8),scalar(q+28),scalar(q+32),a->envRows);
            continue;
        }
        Bytes cmd=(!i&&a->gens==1&&a->count==1)?item(b,92,h(r+228),20):0;
        int thunder=cmd&&a->gen[0][2]==30&&
          !__builtin_memcmp(cmd+1,(unsigned char[]){10,8,14,15,0,0,2,1,0},9)&&
          !__builtin_memcmp(cmd+10,(unsigned char[]){7,4,5,7,0,0,0,1,0},9);
        if((i==1||thunder)&&!a->environment&&a->gen[i][0]==0&&a->gen[i][1]==1&&q[1]==7){
            unsigned angle=h(q+24)>>5;double rad=((double)angle*6.2831855f)/2048.;
            a->environment=i?DD_ENV_VIEW_SECOND_PROJ:DD_ENV_THUNDER_BASE_PROJ;
            ddType7Rows(scalar(q+16),scalar(q+20),(float)sin(rad),(float)cos(rad),scalar(q+4),scalar(q+8),scalar(q+28),scalar(q+32),a->envRows);
            continue;
        }
        // Peach Beach rock: map1 originates from GX_TG_POS (not a normal).
        // The third row of the matrix lives in the otherwise unused uv[1]:
        // this mode is projective and never sets transformed[1]. ABI unchanged.
        if(i==1&&!a->environment&&a->gens==2&&a->count==2&&!a->indirect&&
           !__builtin_memcmp(a->gen[0],(unsigned char[]){1,4,60},3)&&
           !__builtin_memcmp(a->gen[1],(unsigned char[]){0,0,33},3)&&q[0]==0&&q[1]==8){
            Bytes v0=item(b,92,h(r+228),20),v1=item(b,92,h(r+230),20);
            if(v0&&v1&&!__builtin_memcmp(v0+1,(unsigned char[]){15,8,10,15,0,0,0,0,0,7,4,6,7,0,0,0,0,0},18)&&
                      !__builtin_memcmp(v1+1,(unsigned char[]){15,8,0,15,0,0,0,0,0,4,7,6,0,0,0,0,0,0},18)){
                unsigned angle=h(q+24)>>5;double rad=((double)angle*6.2831855f)/2048.;
                float e[4][4],mat[3][4];for(int n=0;n<16;n++)e[n/4][n%4]=scalar(q+36+4*n);
                ddPosProject77(scalar(q+16),scalar(q+20),(float)sin(rad),(float)cos(rad),scalar(q+4),scalar(q+8),
                               scalar(q+28),scalar(q+32),e,0,mat);
                __builtin_memcpy(a->envRows,mat,32);__builtin_memcpy(a->uv[1],mat[2],16);
                a->environment=DD_ENV_POS_SECOND_PROJ;continue;
            }
        }
        if(q[1])continue;
        // Authored angles are quantized by JMath's 2048-entry sin/cos
        // table, i.e. the unsigned 16-bit angle >> 5. Static MAT3
        // decoding does not depend on constructor order of the table.
        unsigned angle=h(q+24)>>5;
        double rad=((double)angle*6.2831855f)/2048.0;
        const float si=angle?(float)sin(rad):0.f,co=angle?(float)cos(rad):1.f;
        ddOldTextureSrt(scalar(q+16),scalar(q+20),si,co,
            scalar(q+4),scalar(q+8),scalar(q+28),scalar(q+32),
            a->uv[i],a->uvCross[i]);
        a->transformed[i]=1;
    }
    // MAT3 supplies four per-material swap tables. Zero represents RGBA
    // in the native state. Decode once so packets can bind by byte copy.
    for(unsigned i=0;i<4;i++){
        unsigned k=h(r+292+2*i);
        if(k==65535)continue;
        Bytes q=item(b,100,k,4);
        if(!q||(q[0]|q[1]|q[2]|q[3])>3)return 0;
        a->swapTable[i]=(q[0]|q[1]<<2|q[2]<<4|q[3]<<6)^0xe4;
    }
    for(unsigned i=0;i<a->count;i++){
        a->ksel[i]=r[156+i];a->asel[i]=r[172+i];
        if(h(r+228+2*i)==65535||h(r+188+2*i)==65535||
           !copy(b,76,h(r+188+2*i),4,a->order[i])||
           !copy(b,92,h(r+228+2*i),20,a->stage[i])||
           !copy(b,96,h(r+260+2*i),4,a->swap[i])||a->swap[i][0]>3||a->swap[i][1]>3)return 0;
    }
    unsigned fog=h(r+324);
    if(fog!=65535){
        Bytes f=item(b,104,fog,44);if(!f)return 0;
        a->fog=(DDFog){scalar(f+4),scalar(f+8),scalar(f+12),scalar(f+16),
            (uint32_t)f[20]|((uint32_t)f[21]<<8)|((uint32_t)f[22]<<16)|((uint32_t)f[23]<<24),f[0],f[1],h(f+2)};
    }
    a->alpha[0]=a->alpha[3]=7;
    if(!copy(b,108,h(r+326),8,a->alpha)||!copy(b,112,h(r+328),4,a->blend))return 0;
    // sea1_spc has a disjoint GX alpha test. Authenticate both operations
    // before selecting two passes. The generic unsupported tag loses scale.
    if(!a->indirect&&a->count==2&&a->gens==2&&a->depth[2]==0&&
       !__builtin_memcmp(a->alpha,(unsigned char[]){6,160,1,3,80},5)&&
       !__builtin_memcmp(a->blend,(unsigned char[]){1,4,1},3)&&
       !__builtin_memcmp(a->stage[0]+1,(unsigned char[]){15,15,15,8,0,0,0,1,0,7,7,7,4,0,0,0,1,0},18)&&
       !__builtin_memcmp(a->stage[1]+1,(unsigned char[]){15,8,0,15,0,0,2,0,0,7,4,0,7,0,0,1,0,0},18))a->wave=3;
    return 1;
}
static int image(Block t,unsigned off,DDImage *im,DDPalette *pal){
    Bytes r=at(t,off,32);
    if(!r)return 0;
    unsigned width=h(r+2),height=h(r+4),f=r[0],addr=w(r+28);
    if(!width||!height||width>1024||height>1024||!addr||addr>t.n-off)return 0;
    unsigned n=ddImageBytes(f,width,height);
    if(!n||n>t.n-off-addr)return 0;
    *im=(DDImage){r+addr,width,height,f,r[6],r[7],r[16],r[20],r[21],255,r[17],
                  (int8_t)r[22]/8.f,(int8_t)r[23]/8.f,(int16_t)h(r+26)/100.f,r[18],r[19],0};
    // Keep a validated number of levels in the spare high bits of mip.
    // A TEX1 block holds many assets: the end of the block alone is *not*
    // a valid bound for one image. Never consume the next BTI or its TLUT.
    unsigned images=r[24];
    if(r[16]&&r[20]>=2&&r[20]<=5&&images>1&&images<=11&&!(width&(width-1))&&!(height&(height-1))){
        unsigned stop=t.n,start=off+addr,nt=h(t.p+8),tbl=w(t.p+12),names=w(t.p+16);
        if(names>start&&names<stop)stop=names;
        for(unsigned j=0;j<nt;j++){
            unsigned p=tbl+32*j;Bytes q=at(t,p,32);if(!q)return 0;
            for(unsigned z=0;z<2;z++){unsigned rel=w(q+(z?12:28));
                if(!rel||rel>t.n-p)continue;unsigned abs=p+rel;if(abs>start&&abs<stop)stop=abs;}
        }
        unsigned pos=start,x=width,y=height,valid=1;
        for(unsigned l=0;l<images;l++){
            unsigned sz=ddImageBytes(f,x,y);
            if(!sz||pos>stop||sz>stop-pos||(l&&x==1&&y==1&&l+1<images)){valid=0;break;}
            pos+=sz;if(x>1)x>>=1;if(y>1)y>>=1;
        }
        if(valid)im->mip=(uint8_t)(1+2*(images-1));
    }
    *pal=(DDPalette){0};
    if(f>=8&&f<=10){
        unsigned p=w(r+12),count=h(r+10);
        if(!p||p>t.n-off||!count||count>(t.n-off-p)/2||r[9]>2)return 0;
        *pal=(DDPalette){r+p,count,r[9]};
    }
    return 1;
}
// DD_DESERT254: rebuild the second texture stream only on the PAL DesertL
// model in SIMPLE+. All texture, UV and MAT3 bytes come from the local disc.
#include "mesh.h"
extern void *malloc(__SIZE_TYPE__); extern void free(void *);

extern unsigned ddCourseStyle245;
extern long ddReadAsset(const char*,void*,unsigned long,unsigned long);
static int reserve254(unsigned len,unsigned n,unsigned nt){
    return len==974240 && n==16 && nt==13 && ddCourseStyle245==2;
}
static unsigned sum254(Bytes b,unsigned n){
    unsigned v=2166136261u;
    for(unsigned i=0;i<n;i++)v=(v^b[i])*16777619u;
    return v;
}
static int read254(void*dst,unsigned off,unsigned n,unsigned check){
    return ddReadAsset("Course/Desert.arc",dst,594528u+off,n)==(long)n &&
           sum254(dst,n)==check;
}
#include "tables/material_lookup.inc"
#line 1023

// One extra native sampler lives alongside the parsed table. The original
// J3D texture list still owns the 13 base slots, including animated overrides.
// ddBindState supplies slot 13 directly; J3DTexture::loadGX skips unlisted slots.
int ddRestore254(const void *src,unsigned cap,DDMesh*m,DDMaterials*t){
    if(!m||!t||!src||cap<974240||!reserve254(w((Bytes)src+8),t->count,t->textures)||
       m->vertexCount!=15123||m->indexCount!=33492||m->shapeCount!=16||m->groupCount!=16||
       t->palettes!=(DDPalette*)(t->images+14)||sum254(src,974240)!=0x1d4c84a1u)return 0;
    static const uint8_t ids[][4]={
        // L material, original material, L shape, original shadow sampler
        {2,12,0,1},{5,5,5,0},{6,6,6,0},{8,8,3,0},
        {9,9,4,0},{10,10,10,0},{12,14,11,0}
    };
    uint8_t *pixels=(uint8_t*)(t->palettes+14);
    DDMeshShape*sh=(DDMeshShape*)((uint8_t*)m+m->shapes);
    DDMeshVertex*v=(DDMeshVertex*)((uint8_t*)m+m->vertices);
    uint16_t*ix=(uint16_t*)((uint8_t*)m+m->indices);
    // Stage all seven materials before committing any change. Reuse the
    // future 256x256 I8 allocation as scratch for the MAT3 chunk.
    DDMaterial*replacement=malloc(sizeof(DDMaterial)*7+262144);
    if(!replacement)return 0;
    unsigned char*coords=(unsigned char*)(replacement+7);
    int ok=0;
    if(!read254(pixels,458112,12288,0x2a6f8483u))goto done;
    for(unsigned i=0;i<7;i++){
        const uint8_t *row=ids[i]; DDMaterial*old=t->items+row[0],*q=replacement+i;
        if(old->shape!=row[2]||old->tex[0]>=13||old->tex[1]!=65535||
           !decode((Block){pixels,12288},row[1],q,15)||q->tex[row[3]]!=2||
           q->gens!=2||q->gen[0][1]!=4||q->gen[1][1]!=5)goto done;
        q->shape=old->shape;q->joint=old->joint;
        q->tex[row[3]]=13;q->tex[1-row[3]]=old->tex[0];
    }
    if(!read254(coords,555520,262144,0xd81f8274u))goto done;
    // Mirror normal track filtering once on load. The external light map
    // is outside the registered course BMD and will not be resized again.
    // GX I8 tiles are 8x4 texels. An aligned 2x2 footprint never crosses a tile.
    for(unsigned y=0;y<256;y++)for(unsigned x=0;x<256;x++){
        const unsigned char*p=coords+((y/2)*64+x/4)*32+(y%2)*16+(x%4)*2;
        pixels[((y/4)*32+x/8)*32+(y%4)*8+x%8]=(p[0]+p[1]+p[8]+p[9]+2)>>2;
    }
    if(!read254(coords,112928,152464,0x2e722800u))goto done;
    // Split UV seams by reusing duplicate records, leaving all LOD vertex
    // references, group ranges and projected triangle positions intact.
    for(unsigned i=0;i<sizeof copy254/sizeof *copy254;i++)v[copy254[i][0]]=v[copy254[i][1]];
    for(unsigned i=0;i<sizeof patch254/sizeof *patch254;i++)ix[patch254[i][0]]=patch254[i][1];
    for(unsigned i=0;i<sizeof lookup254/sizeof *lookup254;i++){
        unsigned id=lookup254[i];if(id==65535)continue;
        const unsigned char*uv=coords+8*(id&32767);
        // The prop group uses base first. The sand groups use shadow first.
        int prop=id&32768;
        if(!prop)__builtin_memcpy(v[i].uv1,v[i].uv,8);
        float*out=prop?v[i].uv1:v[i].uv;
        out[0]=scalar(uv);out[1]=scalar(uv+4);
    }
    for(unsigned i=0;i<7;i++){
        t->items[ids[i][0]]=replacement[i];
        sh[ids[i][2]].attributes|=1u<<14;
    }
    t->images[13]=(DDImage){.data=pixels,.w=256,.h=256,.fmt=1,.s=1,.t=1,
        .min=1,.mag=1,.slot=255,.assetId=t->images[0].assetId};
    t->palettes[13]=(DDPalette){0};t->textures=14;ok=1;
 done:
    free(replacement);return ok;
}

static unsigned readTable(const void *src,unsigned size,DDMaterials *out,unsigned available,unsigned *count){
    Bytes p=src;
    if(!p||size<32||__builtin_memcmp(p,"J3D2bmd3",8)||w(p+8)>size)return 0;
    Block file={p,w(p+8)},m={0},t={0},inf={0};
    unsigned off=32;
    for(unsigned i=0;i<w(p+12);i++){
        Bytes r=at(file,off,8);
        if(!r||w(r+4)<8||w(r+4)>file.n-off)return 0;
        Block part={r,w(r+4)};
        if(w(r)==0x4d415433)m=part;
        if(w(r)==0x54455831)t=part;
        if(w(r)==0x494e4631)inf=part;
        off+=part.n;
    }
    if(m.n<132||t.n<20||inf.n<24)return 0;
    unsigned n=h(m.p+8),nt=h(t.p+8),base=w(t.p+12);
    if(!n||base>t.n||nt>(t.n-base)/32)return 0;
    unsigned bytes=sizeof(*out)+n*sizeof(DDMaterial)+nt*(sizeof(DDImage)+sizeof(DDPalette));
    unsigned extra=reserve254(file.n,n,nt);
    if(extra)bytes+=sizeof(DDImage)+sizeof(DDPalette)+65536;
    if(count)*count=n;
    if(!out)return bytes;
    if(available<bytes||(uintptr_t)out%_Alignof(DDMaterials))return 0;
    DDMaterial *a=(DDMaterial*)(out+1);
    DDImage *im=(DDImage*)(a+n);
    DDPalette *pal=(DDPalette*)(im+nt+extra);
    // Immutable TEX1 payloads can share an address across scene reloads.
    // Give each decoded table a unique token. Fall back to byte checks on exhaustion.
    static unsigned nextId;
    unsigned id=__atomic_load_n(&nextId,__ATOMIC_RELAXED);
    while(id<65535&&!__atomic_compare_exchange_n(&nextId,&id,id+1,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){}
    for(unsigned i=0;i<nt;i++){
        if(!image(t,base+i*32,im+i,pal+i))return 0;
        if(id<65535)im[i].assetId=id+1;
    }
    for(unsigned i=0;i<n;i++)if(!decode(m,i,a+i,nt))return 0;
    // Record source identity once, BEFORE BTK changes the question UV. Mobile
    // car boxes and battle bomb boxes use similar wall programs but different
    // original question SRT/BMD geometry; those remain out of scope.
    if(nt==4&&((n==3&&file.n==24352u)||(n==4&&file.n==26752u))){
      Bytes remap=item(m,16,2,2);Bytes q=remap?item(m,12,h(remap),332):0;
      Bytes tx=q?item(m,64,h(q+72),100):0;
      if(tx&&tx[0]==1&&tx[1]==0&&w(tx+16)==0x3f8ccccdu&&w(tx+20)==0x3f8ccccdu&&
         !h(tx+24)&&w(tx+28)==0x80000000u&&w(tx+32)==(n==3?0x3db8e57fu:0x3d944e38u)){
        a[0].padding[3]=a[1].padding[3]=1;
      }
    }
    unsigned joint=65535,mat=n,links=0,depth=0,stack[128];
    for(unsigned pos=w(inf.p+20);pos<=inf.n-4;pos+=4){
        unsigned kind=h(inf.p+pos),id=h(inf.p+pos+2);
        if(!kind){
            if(depth||links!=n)return 0;
            /* DD_GX_EYE_LOD150: stock EU Donkey original BMD, its MAT/TEX names,
               binding 17 -> image 0, rigid shape 8, original IA4 header. All
               identity checks run once after the complete INF tree is validated.
               Original J3D loadTexNo -> GDSetTexLookupMode fctiwz(32 * -1.56),
               BP value -49. PICA represents -49/32 exactly; this is not polygon offset. */
            if(file.n==1264896u&&n==18&&nt==18&&m.n==13344u&&t.n==1027968u&&
               im[0].assetId&&a[17].shape==8&&a[17].joint==0&&a[17].mode==4&&a[17].tex[0]==0&&
               a[17].tex[1]==65535&&a[17].earlyZ==1&&a[17].depth[0]==1&&a[17].depth[1]==3&&
               !a[17].depth[2]&&w(m.p+20)==6144u&&w(t.p+16)==1027712u&&
               h(m.p+6144+6+4*17)==254u&&h(t.p+1027712+6)==76u&&
               !__builtin_memcmp(m.p+6398,"transpearent1_v_x",sizeof("transpearent1_v_x"))&&
               !__builtin_memcmp(t.p+1027788,"dk_tanspearent1",sizeof("dk_tanspearent1"))&&
               im[0].fmt==2&&im[0].w==256&&im[0].h==1024&&im[0].mip==11&&
               im[0].s==1&&im[0].t==1&&im[0].min==5&&im[0].mag==1&&
               (int16_t)h(t.p+base+26)==-156)
                im[0].bias=-49.f/32.f;
            *out=(DDMaterials){n,nt,a,im,pal,0,0,0};
            return bytes;
        }
        if(kind==1){
            if(depth==128)return 0;
            stack[depth++]=joint<<16|mat;
        }else if(kind==2){
            if(!depth)return 0;
            joint=stack[--depth]>>16;mat=stack[depth]&65535;
        }else if(kind==16)joint=id;
        else if(kind==17)mat=id;
        else if(kind==18){
            if(mat>=n||joint==65535||a[mat].shape!=65535||id>=n)return 0;
            a[mat].joint=joint;a[mat].shape=id;links++;
        }else return 0;
    }
    return 0;
}

unsigned ddMaterialCount(const void *src,unsigned size){
    unsigned count=0;
    readTable(src,size,0,0,&count);
    return count;
}
unsigned ddReadMaterials(const void *src,unsigned size,DDMaterials *out,unsigned available){
    return readTable(src,size,out,available,0);
}
