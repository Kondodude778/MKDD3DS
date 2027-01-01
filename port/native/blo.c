// Decode a private copy once, before the J2D stream reader runs. Keep the
// RARC payload immutable so repeated screen instances see the same bytes.
#include <stdint.h>
#include <string.h>
typedef unsigned char B;
typedef uint32_t U;
static U h(const B *p){return (p[0]<<8)|p[1];}
static U w(const B *p){return (h(p)<<16)|h(p+2);}
static void halves(B *p,U count){
    while(count--){B x=p[0];p[0]=p[1];p[1]=x;p+=2;}
}
static void words(B *p,U count){
    while(count--){U v=w(p);memcpy(p,&v,4);p+=4;}
}
static int refs(B *p,U size){
    if(size<16)return 0;
    U off=w(p+12);
    if(off<16||off>size||size-off<2)return 0;
    B *r=p+off;
    U count=h(r);
    if(count>(size-off-2)/2)return 0;
    for(U i=0;i<count;i++){
        U a=h(r+2+i*2);
        if(a>size-off-2||r[a+1]>size-off-a-2)return 0;
    }
    halves(p+8,1);words(p+12,1);halves(r,count+1);
    return 1;
}
static int mat(B *p,U size){
    if(size<104)return 0;
    U count=h(p+8),off[26],end[26],next=size;
    if(!count)return 0;
    for(int i=25;i>=3;i--){
        U a=off[i]=w(p+i*4);
        end[i]=next;
        if(!a)continue;
        if(a<104||a>next)return 0;
        next=a;
    }
    if(!off[3]||!off[4]||!off[5]||count>(end[4]-off[4])/2)return 0;
    U records=(end[3]-off[3])/232;
    for(U i=0;i<count;i++)if(h(p+off[4]+2*i)>=records)return 0;
    for(U i=0;i<records;i++){
        B *r=p+off[3]+i*232;
        halves(r+8,37);halves(r+114,58);
    }
    halves(p+off[4],count);
    U len=end[5]-off[5];
    B *tab=p+off[5];
    if(len<4||h(tab)!=count||count>(len-4)/4)return 0;
    for(U i=0;i<count;i++){
        U pos=h(tab+6+4*i);
        if(pos>=len||!memchr(tab+pos,0,len-pos))return 0;
    }
    halves(tab,2+2*count);
    // MAT1 J2DIndInitData: 0x128 per material; only the six floats
    // of each 0x1c-byte indirect matrix change endian. The scale exponent,
    // texture order, wrapping and format are bytes in both representations.
    if(off[6]&&off[6]-off[5]>4){
        if(count>(end[6]-off[6])/0x128u)return 0;
        for(U j=0;j<count;j++)for(U k=0;k<3;k++)
            words(p+off[6]+j*0x128+0xc+k*0x1c,6);
    }
    // Numeric cull enums, texture SRT, resource indices, signed TEV colors.
    // GXColor, byte selectors and stage orders are stored in component order.
    if(off[7])words(p+off[7],(end[7]-off[7])/4);
    if(off[13])for(U i=off[13];end[13]-i>=36;i+=36)words(p+i+4,8);
    for(int i=14;i<=17;i++)if(i!=16&&off[i])halves(p+off[i],(end[i]-off[i])/2);
    halves(p+8,1);words(p+12,23);
    return 1;
}
static void pane(B *p){
    halves(p+8,2);
    for(U i=16;i<32;i+=8){
        uint64_t v=((uint64_t)w(p+i)<<32)|w(p+i+4);
        memcpy(p+i,&v,8);
    }
    words(p+32,9);
}
static int valid(U id,U count){return id==65535||id<count;}
int ddDecodeBlo(void *data,U capacity){
    B *b=data;
    if(!b||capacity<32||memcmp(b,"SCRNblo2",8))return 0;
    U size=w(b+8),depth=0,materials=0;
    if(size>capacity||size<48)return 0;
    words(b,4);
    for(U pos=32;size-pos>=8;){
        B *p=b+pos;
        U tag=w(p),n=w(p+4);
        if(n<8||n>size-pos||(n&3))return 0;
        words(p,2);
        if(pos==32&&tag!=0x494e4631)return 0;
        switch(tag){
        case 0x494e4631: // INF1
            if(n<16||pos!=32)return 0;
            halves(p+8,2);words(p+12,1);break;
        case 0x54455831:case 0x464e5431: // TEX1 FNT1
            if(!refs(p,n))return 0;
            break;
        case 0x4d415431: // MAT1
            if(n<104||materials)return 0;
            materials=h(p+8);
            if(!mat(p,n))return 0;
            break;
        case 0x50414e32:
            if(n<72)return 0;
            pane(p);break;
        case 0x50494332:case 0x54425832:case 0x57494e32:{
            if(n<80||!materials||w(p+8)!=0x70616e32||w(p+12)!=72)return 0;
            words(p+8,2);pane(p+8);
            B *q=p+80;
            if(tag==0x50494332){ // PIC2
                if(n<128||!valid(h(q+4),materials))return 0;
                halves(q,3);halves(q+8,12);words(q+32,4);
            }else if(tag==0x54425832){ // TBX2
                if(n<112||!valid(h(q+4),materials)||h(q+30)>n-112)return 0;
                halves(q,7);words(q+16,2);halves(q+28,2);
            }else{ // WIN2
                if(n<144||!valid(h(q+36),materials))return 0;
                for(U i=16;i<24;i+=2)if(!valid(h(q+i),materials))return 0;
                halves(q+16,4);halves(q+26,11);words(q+48,4);
            }
            break;
        }
        case 0x42474e31:if(++depth>128)return 0;break;
        case 0x454e4431:if(!depth)return 0;depth--;break;
        case 0x45585431:return depth==0&&materials!=0;
        default:return 0;
        }
        pos+=n;
    }
    return 0;
}

// Keep the scratch copy out of the small GameCube application heaps.
#include <stdlib.h>
void *ddBloAlloc(unsigned size){return malloc(size);}
void ddBloFree(void *ptr){free(ptr);}

// Menu animation blocks use archive-relative big-endian key arrays. Copy and
// fix them once per object. In particular mUpdateMaterialID is *writable*.
typedef struct {B *b; U size,head;} Clip;
static B *array(Clip c,U field,U len){
    U off=w(c.b+field);
    if(off<c.head||off>c.size||len>c.size-off)return NULL;
    return c.b+off;
}
static int samples(Clip c,U at,U count,U width){
    if(!count)return 1;
    B *p=array(c,at,count*width);
    if(!p)return 0;
    if(width==2)halves(p,count);
    if(width==4)words(p,count);
    return 1;
}
static int targets(Clip c,U count,U ids,U names){
    if(!count)return 1;
    if(!samples(c,ids,count,2))return 0;
    B *p=array(c,names,count*4+4);
    if(!p||h(p)!=count)return 0;
    U cap=c.size-(U)(p-c.b);
    for(U i=0;i<count;i++){
        U off=h(p+6+4*i);
        if(off>=cap||!memchr(p+off,0,cap-off))return 0;
    }
    halves(p,2+count*2);
    return 1;
}
int ddDecodeMenuClip(void *dest,const void *src,U size){
    if(!src||!dest||size<64||memcmp(src,"J3D1",4))return 0;
    B *b=memcpy(dest,src,size),*p=b+32;
    if(w(b+8)!=size||w(b+12)!=1)return 0;
    // PAL LANPlay, courseselect and menu BTK declare four trailing
    // bytes past EOF. The translation samples end exactly at EOF.
    if(w(p+4)>size-32){
        if(size<128||w(p)!=0x54544b31||w(p+4)!=size-28||
           w(p+48)!=size-32-4*h(p+18))return 0;
        U limit=__builtin_bswap32(size-32);
        memcpy(p+4,&limit,4);
    }
    Clip c={p,w(p+4),0};
    U type=w(b+4),tag=w(p),n=h(p+12);
    if(type==0x62636b31&&tag==0x414e4b31)c.head=36; // BCK
    if(type==0x62746b31&&tag==0x54544b31)c.head=96; // BTK
    if(type==0x62706b31&&tag==0x50414b31)c.head=52; // BPK
    if(type==0x62726b31&&tag==0x54524b31)c.head=88; // BRK
    if(type==0x62747031&&tag==0x54505431)c.head=32; // BTP
    if(!c.head||c.size<c.head)return 0;
    switch(c.head){
    case 36:case 96:{
        U tex=c.head==96;
        if(tex&&(n%3||h(p+52)))return 0;
        U rows=tex?n/3:n;
        if(!rows||!samples(c,20,rows*27,2))return 0;
        if(tex&&(!targets(c,rows,24,28)||!samples(c,32,rows,1)||
                  !samples(c,36,rows*3,4)))return 0;
        for(U j=0;j<3;j++)
            if(!samples(c,(tex?40:24)+4*j,h(p+14+2*j),j==1?2:4))return 0;
        halves(p+10,5);words(p+20,tex?8:4);
        if(tex){halves(p+52,4);words(p+60,9);}
        break;
    }
    case 52:
        n=h(p+14);
        if(!n||!samples(c,24,n*12,2)||!targets(c,n,28,32))return 0;
        for(U j=0;j<4;j++)if(!samples(c,36+j*4,h(p+16+j*2),2))return 0;
        halves(p+12,6);words(p+24,7);
        break;
    case 88:
        for(U j=0;j<2;j++){
            U rows=h(p+12+j*2);
            if(!rows)continue;
            B *t=array(c,32+j*4,28*rows);
            if(!t||!targets(c,rows,40+j*4,48+j*4))return 0;
            for(U i=0;i<rows;i++)halves(t+28*i,12);
        }
        for(U j=0;j<8;j++)if(!samples(c,56+j*4,h(p+16+j*2),2))return 0;
        halves(p+10,11);words(p+32,14);
        break;
    case 32:{
        B *t=array(c,16,n*8);
        if(!t||!targets(c,n,24,28)||!samples(c,20,h(p+14),2))return 0;
        for(U i=0;i<n;i++)halves(t+i*8,2);
        halves(p+10,3);words(p+16,4);
        break;
    }
    }
    words(b,4);words(p,2);
    return 1;
}
