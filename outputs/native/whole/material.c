#include "material.h"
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
        // One I8 indirect sample, bias STU, matrix 1 with exponent 4.
        a->wave=ind[0]==1&&ind[1]==1&&h(ind+4)==257&&!h(ind+104)&&
            w(ind+120)==0x00000701&&!w(ind+124)&&!ind[128]&&ind[44]==4&&
            scalar(ind+20)==.00625f&&scalar(ind+36)==.00625f&&
            !w(ind+24)&&!w(ind+28)&&!w(ind+32)&&!w(ind+40);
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
        if(!i&&a->gen[i][0]==1&&a->gen[i][1]==1&&q[1]==6&&!h(q+24)){
            a->environment=DD_ENV_VIEW_BASE;
            for(unsigned j=0;j<2;j++){
                a->envRows[j][j]=scalar(q+16+4*j)*(j?-.5f:.5f);
                a->envRows[j][3]=.5f+scalar(q+28+4*j);
            }
            continue;
        }
        if(q[1]||(h(q+24)&&h(q+24)!=32767))continue;
        for(unsigned j=0;j<2;j++){
            float scale=scalar(q+16+4*j),center=scalar(q+4+4*j);
            if(h(q+24))scale=-scale;
            a->uv[i][j]=scale;
            a->uv[i][j+2]=center*(1.f-scale)+scalar(q+28+4*j);
        }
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
    a->alpha[0]=a->alpha[3]=7;
    return copy(b,108,h(r+326),8,a->alpha)&&copy(b,112,h(r+328),4,a->blend);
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
    *pal=(DDPalette){0};
    if(f>=8&&f<=10){
        unsigned p=w(r+12),count=h(r+10);
        if(!p||p>t.n-off||!count||count>(t.n-off-p)/2||r[9]>2)return 0;
        *pal=(DDPalette){r+p,count,r[9]};
    }
    return 1;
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
    if(count)*count=n;
    if(!out)return bytes;
    if(available<bytes||(uintptr_t)out%_Alignof(DDMaterials))return 0;
    DDMaterial *a=(DDMaterial*)(out+1);
    DDImage *im=(DDImage*)(a+n);
    DDPalette *pal=(DDPalette*)(im+nt);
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
    unsigned joint=65535,mat=n,links=0,depth=0,stack[128];
    for(unsigned pos=w(inf.p+20);pos<=inf.n-4;pos+=4){
        unsigned kind=h(inf.p+pos),id=h(inf.p+pos+2);
        if(!kind){
            if(depth||links!=n)return 0;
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
