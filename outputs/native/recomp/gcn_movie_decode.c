/* MKDD PAL THP. Accept only the exact 608x448 baseline 4:2:0 layout.
 * Entropy is raw MSB-first. Write GX I8 tiles directly into the movie buffers.
 * Return zero for any unsupported input so the caller can use the SDK path. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "mkdd_movie.h"
typedef struct {
    uint16_t fast[256];
    int start[17],end[17],bias[17];
    const uint8_t *values;
} Codes;
typedef struct {
    const uint8_t *ptr,*end;
    uint32_t bits;
    int count;
} BitReader;
typedef struct { Codes code[4]; uint8_t q[2][64]; } Tables;
static unsigned be16(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static int table(Codes *c,const uint8_t *p,int length){
    if(length<16)return 0;
    c->values=p+16;
    int code=0,n=0;
    for(int i=1;i<=16;i++){
        code*=2;
        c->start[i]=code;
        c->bias[i]=n-code;
        int count=p[i-1];
        if(n+count>256 || n+count>length-16 || code+count>(1<<i))return 0;
        for(int j=0;j<count;j++,code++,n++){
            if(i<=8){
                int from=code<<(8-i),to=(code+1)<<(8-i);
                for(int k=from;k<to;k++)c->fast[k]=(i<<8)|c->values[n];
            }
        }
        c->end[i]=code;
    }
    return n?16+n:0;
}
static inline int fill(BitReader *b,int n){
    while(b->count<n){
        if(b->ptr==b->end)return 0;
        b->bits=b->bits<<8|*b->ptr++;
        b->count+=8;
    }
    return 1;
}
static inline int symbol(BitReader *b,const Codes *c){
    if(!fill(b,8))return -1;
    unsigned x=c->fast[(b->bits>>(b->count-8))&255];
    if(x){b->count-=x>>8;return x&255;}
    for(int i=9;i<=16;i++){
        if(!fill(b,i))return -1;
        int v=(b->bits>>(b->count-i))&((1<<i)-1);
        if(v>=c->start[i] && v<c->end[i]){
            b->count-=i;return c->values[v+c->bias[i]];
        }
    }
    return -1;
}
static inline int amplitude(BitReader *b,int n){
    if(!n)return 0;
    b->count-=n;
    int x=(b->bits>>b->count)&((1<<n)-1);
    return x<(1<<(n-1))?x+1-(1<<n):x;
}
/* 1024 * sqrt(2) * cos((2x+1)k*pi/16), symmetric butterfly pairs. */
static inline void idct(const int *v,int *out,int step,int shift){
    int a=v[0],b=v[step],c=v[2*step],d=v[3*step];
    int e=v[4*step],f=v[5*step],g=v[6*step],h=v[7*step];
    int round=1<<(shift-1);
    int t=(a+e)*1024+round,u=(a-e)*1024+round;
    if(!(b|c|d|e|f|g|h)){
        for(int i=0;i<8;i++)out[i*step]=t>>shift;
        return;
    }
    int j=1338*c+554*g,k=554*c-1338*g;
    int r=1420*b+1204*d+805*f+283*h;
    int s=1204*b-283*d-1420*f-805*h;
    int w=805*b-1420*d+283*f+1204*h;
    int z=283*b-805*d+1204*f-1420*h;
    out[0]=(t+j+r)>>shift;out[7*step]=(t+j-r)>>shift;
    out[step]=(u+k+s)>>shift;out[6*step]=(u+k-s)>>shift;
    out[2*step]=(u-k+w)>>shift;out[5*step]=(u-k-w)>>shift;
    out[3*step]=(t-j+z)>>shift;out[4*step]=(t-j-z)>>shift;
}
static int block(BitReader *bits,const Tables *t,int chroma,int *pred,uint8_t *dst,int width){
    static const uint8_t zz[64]={
        0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,
        12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,
        35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,
        58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63};
    const uint8_t *q=t->q[chroma];
    int n=symbol(bits,&t->code[chroma]);
    if((unsigned)n>11 || !fill(bits,n))return 0;
    *pred+=amplitude(bits,n);
    if(*pred>4095 || *pred< -4095)return 0;
    int dc=*pred*q[0],pos=1;
    if(dc>8192 || dc< -8192)return 0;
    int v[64]={0},tmp[64];
    v[0]=dc;
    while(pos<64){
        int r=symbol(bits,&t->code[chroma+2]);
        if(!r)break;
        if(r<0)return 0;
        if(r==240){pos+=16;if(pos>64)return 0;continue;}
        pos+=r>>4;n=r&15;
        if(pos>=64 || !n || n>10 || !fill(bits,n))return 0;
        int ac=amplitude(bits,n)*q[pos];
        if(ac>8192 || ac< -8192)return 0;
        v[zz[pos]]=ac;pos++;
    }
    if(pos==1){
        int color=mkdd_clip_component(128+((dc+4)>>3));
        memset(dst,color,32);memset(dst+4*width,color,32);return 1;
    }
    for(int i=0;i<8;i++)idct(v+i*8,tmp+i*8,1,8);
    for(int i=0;i<8;i++)idct(tmp+i,v+i,8,15);
    for(int y=0;y<8;y++)for(int x=0;x<8;x++)
        dst[(y>>2)*4*width+(y&3)*8+x]=mkdd_clip_component(128+v[8*y+x]);
    return 1;
}
static int decode(Tables *t,const uint8_t *src,unsigned size,uint8_t *y,uint8_t *u,uint8_t *v){
    static const uint8_t sof[]={8,1,192,2,96,3,1,34,0,2,17,1,3,17,1};
    static const uint8_t sos[]={3,1,0,2,17,3,17,0,63,0};
    if(size<600 || size>1024*1024 || be16(src)!=0xffd8)return 0;
    const uint8_t *p=src+2,*end=src+size;
    memset(t,0,sizeof *t);
    unsigned flags=0;
    for(;;){
        if(end-p<4 || *p!=255)return 0;
        unsigned tag=p[1],len=be16(p+2);
        if(len<2 || len>(unsigned)(end-p-2))return 0;
        p+=4;
        const uint8_t *next=p+(len-2);
        if(tag==0xc0 && len==17 && !memcmp(p,sof,15))flags|=1;
        else if(tag==0xdb){
            while(p<next){
                if(next-p<65 || *p>1)return 0;
                unsigned id=*p++;flags|=2<<id;
                memcpy(t->q[id],p,64);p+=64;
            }
        }else if(tag==0xc4){
            while(p<next){
                unsigned code=*p++;
                if(code&~17u)return 0;
                unsigned id=(code&1)+((code>>4)*2);
                if(flags&(8<<id))return 0;
                int n=table(&t->code[id],p,next-p);
                if(!n)return 0;
                p+=n;flags|=8<<id;
            }
        }else if(tag==0xda && len==12 && flags==127 && !memcmp(p,sos,10)){
            p=next;break;
        }else return 0;
        p=next;
    }
    BitReader b={p,end,0,0};
    int pred[3]={0};
    for(unsigned j=0;j<448;j+=16)for(unsigned i=0;i<608;i+=16){
        for(unsigned k=0;k<4;k++){
            unsigned offset=mkdd_i8_offset(i+8*(k&1),j+4*(k&2),608);
            if(!block(&b,t,0,pred,y+offset,608))return 0;
        }
        unsigned offset=mkdd_i8_offset(i/2,j/2,304);
        if(!block(&b,t,1,pred+1,u+offset,304) || !block(&b,t,1,pred+2,v+offset,304))return 0;
    }
    return 1;
}

#ifdef __3DS__
#include <3ds.h>
#include "gcn_recomp_memory.h"
uint32_t mkdd_movie_stats[3];
static Tables workspace;
static unsigned busy;
static int valid_region(uint32_t addr,unsigned size){
    return addr && (addr>>30)!=1 && (addr&0x3fffffff)<=MKDD_GCN_RAM_BYTES-size;
}
int mkdd_decode_video(uint32_t image,uint32_t y,uint32_t u,uint32_t v){
    const unsigned plane=608*448;
    int ok=0;
    if(!mkdd_recomp_mem1 || (image&0x3fffffff)<16 || !valid_region(image,2) ||
       !valid_region(y,plane) || !valid_region(u,plane/4) || !valid_region(v,plane/4))goto done;
    const uint8_t *src=mkdd_recomp_mem1+(image&0x3fffffff);
    unsigned size=(be16(src-8)<<16)|be16(src-6);
    if(size<600 || size>1048576 || !valid_region(image,size))goto done;
    unsigned start[]={image&0x3fffffff,y&0x3fffffff,u&0x3fffffff,v&0x3fffffff};
    unsigned lengths[]={size,plane,plane/4,plane/4};
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<i;j++)
        if(start[i]<start[j]+lengths[j] && start[j]<start[i]+lengths[i])goto done;
    if(__atomic_exchange_n(&busy,1,__ATOMIC_ACQUIRE))goto done;
    u64 tick=svcGetSystemTick();
    ok=decode(&workspace,src,size,mkdd_recomp_mem1+start[1],mkdd_recomp_mem1+start[2],mkdd_recomp_mem1+start[3]);
    __atomic_fetch_add(&mkdd_movie_stats[2],(uint32_t)((svcGetSystemTick()-tick)/268),__ATOMIC_RELAXED);
    __atomic_store_n(&busy,0,__ATOMIC_RELEASE);
done:
    __atomic_fetch_add(&mkdd_movie_stats[ok?0:1],1,__ATOMIC_RELAXED);
    return ok;
}
#endif
