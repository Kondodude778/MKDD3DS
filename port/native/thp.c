/* MKDD PAL THP. Accept only the exact 608x448 baseline 4:2:0 layout.
 * Entropy is raw MSB-first. Compose RGB565 blocks per MCU in the existing Y buffer.
 * Return zero for any unsupported input so the caller can use the SDK path. */
#include <stdint.h>

#include <string.h>

#include <stdint.h>
static inline unsigned mkdd_clip_component(int n){
#if defined(__arm__)
    unsigned x;
    __asm__("usat %0, #8, %1":"=r"(x):"r"(n));
    return x;
#else
    return n<0?0:n>255?255:(unsigned)n;
#endif
}
// Saturate following the same signed shifts as the original IDCT and
// color conversion. Shifted USAT fuses both operations on the ARM11.
static inline unsigned clip8_169(int n){
#if defined(__arm__)
    unsigned x;
    __asm__("usat %0, #8, %1, asr #8":"=r"(x):"r"(n));
    return x;
#else
    return mkdd_clip_component(n>>8);
#endif
}
static inline unsigned clip15_169(int n){
#if defined(__arm__)
    unsigned x;
    __asm__("usat %0, #8, %1, asr #15":"=r"(x):"r"(n));
    return x;
#else
    return mkdd_clip_component(n>>15);
#endif
}
static inline uint16_t mkdd_yuv565(unsigned y,int u,int v){
    int c=298*((int)y-16)+128;
    u-=128; v-=128;
    unsigned red=clip8_169(c+409*v);
    unsigned green=clip8_169(c-100*u-208*v);
    unsigned blue=clip8_169(c+516*u);
    return (uint16_t)(((red&248)<<8)|((green&252)<<3)|(blue>>3));
}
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
    if(b->count<n){
        // At most fifteen buffered bits on entry to the refill.
        if(b->end-b->ptr>=2){
            b->bits=b->bits<<16|be16(b->ptr);
            b->count+=16;b->ptr+=2;
        }else{
            if(b->ptr==b->end)return 0;
            b->bits=b->bits<<8|*b->ptr++;
            b->count+=8;
            if(b->count<n)return 0;
        }
    }
    return 1;
}
static inline __attribute__((always_inline)) int symbol(BitReader *b,const Codes *c){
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
static inline void vert169(const int *v,uint8_t *out){
    const int step=8,shift=15;
    int a=v[0],b=v[step],c=v[2*step],d=v[3*step];
    int e=v[4*step],f=v[5*step],g=v[6*step],h=v[7*step];
    int round=(1<<(shift-1))+(128<<shift);
    int t=(a+e)*1024+round,u=(a-e)*1024+round;
    int j=1338*c+554*g,k=554*c-1338*g;
    int r=1420*b+1204*d+805*f+283*h;
    int s=1204*b-283*d-1420*f-805*h;
    int w=805*b-1420*d+283*f+1204*h;
    int z=283*b-805*d+1204*f-1420*h;
    out[0]=clip15_169(t+j+r);out[7*step]=clip15_169(t+j-r);
    out[step]=clip15_169(u+k+s);out[6*step]=clip15_169(u+k-s);
    out[2*step]=clip15_169(u-k+w);out[5*step]=clip15_169(u-k-w);
    out[3*step]=clip15_169(t-j+z);out[4*step]=clip15_169(t-j-z);
}
static int block(BitReader *bits,const Tables *t,int chroma,int *pred,uint8_t *dst){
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
    int v[64],tmp[64];
    unsigned rows=0;
    // Only rows populated by the entropy stream require a horizontal IDCT.
    while(pos<64){
        int r=symbol(bits,&t->code[chroma+2]);
        if(!r)break;
        if(r<0)return 0;
        if(r==240){pos+=16;if(pos>64)return 0;continue;}
        pos+=r>>4;n=r&15;
        if(pos>=64 || !n || n>10 || !fill(bits,n))return 0;
        int ac=amplitude(bits,n)*q[pos];
        if(ac>8192 || ac< -8192)return 0;
        unsigned z=zz[pos++];
        if(!rows)__builtin_memset(v,0,sizeof(v));
        rows|=1u<<(z>>3);
        v[z]=ac;
    }
    if(!rows){
        // Return a constant tile by value. Never read the unfilled bytes.
        dst[0]=mkdd_clip_component(128+((dc+4)>>3));
        return 1;
    }

    __builtin_memset(tmp,0,sizeof(tmp));
    v[0]=dc;rows|=1;
    idct(v,tmp,1,8);
    if(rows==1){
        for(int x=0;x<8;x++)dst[x]=mkdd_clip_component(128+((tmp[x]+16)>>5));
        for(int y=1;y<8;y++)__builtin_memcpy(dst+y*8,dst,8);
        return 2;
    }
    for(int i=1;i<8;i++){
        if(rows&(1u<<i))idct(v+i*8,tmp+i*8,1,8);
    }
    for(int i=0;i<8;i++)vert169(tmp+i,dst+i);
    return 2;
}
// Output four GX tiles immediately per MCU. Eliminate full-frame luma and
// chroma surfaces and the second tiled address pass. Preserve 2x2 rounding.
static __attribute__((noinline)) void compose169(uint8_t *out,uint8_t *l,const uint8_t *u,const uint8_t *v,
                              unsigned mask,unsigned q){
    if(mask==7){
        uint16_t color=__builtin_bswap16(mkdd_yuv565(l[0],u[0],v[0]));
        uint32_t pair=color|(uint32_t)color<<16;
        for(unsigned k=0;k<8;k++)__builtin_memcpy(out+4*k,&pair,4);
        return;
    }
    if(mask&1)__builtin_memset(l,l[0],64);
    for(unsigned j=0;j<4;j++){
        unsigned uv=(q&1)*4+(q&2)*16+j*8;
        #pragma GCC unroll 4
        for(unsigned i=0;i<4;i++){
            const uint8_t *p=l+j*16+i*2;
            unsigned Y=(p[0]+p[1]+p[8]+p[9]+2)>>2;
            unsigned U=u[uv+i],V=v[uv+i];
            uint16_t c=__builtin_bswap16(mkdd_yuv565(Y,U,V));
            __builtin_memcpy(out+8*j+2*i,&c,2);
        }
    }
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
    uint8_t tiles[6][64] __attribute__((aligned(4)));
    for(unsigned j=0;j<28;j++)for(unsigned i=0;i<38;i++){
        unsigned constant[6];
        for(unsigned k=0;k<6;k++){
            int ok=block(&b,t,k>=4,pred+(k<4?0:k-3),tiles[k]);
            if(!ok)return 0;
            constant[k]=ok==1;
        }
        if(constant[4])__builtin_memset(tiles[4],tiles[4][0],64);
        if(constant[5])__builtin_memset(tiles[5],tiles[5][0],64);
        for(unsigned k=0;k<4;k++){
            unsigned tile=(2*j+(k>>1))*76+2*i+(k&1);
            compose169(y+tile*32,tiles[k],tiles[4],tiles[5],
                       constant[k]|(constant[4]<<1)|(constant[5]<<2),k);
        }
    }
    return 1;
}

// PAL player adapter. The build prepends the shared integer IDCT and I8
// decoder from gcn_movie_decode.c without any guest memory or CPU state.
_Static_assert(sizeof(Tables)<=4096,"THPPlayer allocates one 4 KiB scratch area");
static unsigned wordBE(const uint8_t *s){return be16(s)*65536u+be16(s+2);}
static int signedBE(const uint8_t *s){return (int16_t)be16(s);}

int THPInit(void){
    // No locked-cache DMA is required. Tables live in each player's scratch.
    return sizeof(Tables)<=4096;
}


// GX RGB565 tile order. Each 8-byte cache record is two big-endian
// endpoints and 16 two-bit selectors, most significant pixel first.
static inline unsigned ddMix170(unsigned a,unsigned b){
    return (((((a&0xf81f)*5+(b&0xf81f)*3)>>3)&0xf81f)|
            ((((a&0x07e0)*5+(b&0x07e0)*3)>>3)&0x07e0));
}
static void ddUnpack170(const uint8_t *src,uint8_t *out){
    for(unsigned tile=0;tile<4256;++tile,src+=8,out+=32){
        unsigned a=be16(src),b=be16(src+2);
        uint16_t p[4]={__builtin_bswap16(a),__builtin_bswap16(b),
                       __builtin_bswap16(ddMix170(a,b)),__builtin_bswap16(ddMix170(b,a))};
        #pragma GCC unroll 4
        for(unsigned j=0;j<4;j++){
            unsigned m=src[4+j];
            uint32_t lo=p[m>>6]|(uint32_t)p[m>>4&3]<<16;
            uint32_t hi=p[m>>2&3]|(uint32_t)p[m&3]<<16;
            __builtin_memcpy(out+j*8,&lo,4);
            __builtin_memcpy(out+j*8+4,&hi,4);
        }
    }
}

int THPVideoDecode(void *image,void *y,void *u,void *v,void *work){
    if(!image||!y||!u||!v||!work)return 1;
    // Both PAL files have two components, video first. The player checks
    // each complete frame before either decoder gets a component pointer.
    const uint8_t *src=image;
    if(wordBE(src-8)==34072&&!memcmp(src,"GX170OP",8)){
        ddUnpack170(src+24,y);
        return 0;
    }
    if(!decode(work,src,wordBE(src-8),y,u,v))return 1;
    return 0;
}

static int audioShape(const uint8_t *audio,unsigned bytes,unsigned capacity){
    if(bytes<80)return 0;
    unsigned samples=wordBE(audio+4),span=wordBE(audio);
    return samples&&samples<=capacity&&samples<=644&&span==8*((samples+13)/14)&&bytes==80+2*span;
}

int ddTHPFrame(const uint8_t *src,unsigned size,unsigned maxSamples){
    if(size<16)return 0;
    unsigned video=wordBE(src+8),audio=wordBE(src+12);
    if(video<600||video>size-16||audio>size-16-video)return 0;
    return audioShape(src+16+video,audio,maxSamples);
}

int ddTHPStream(const uint8_t *src,unsigned bytes,unsigned first,unsigned count,unsigned maxSamples){
    unsigned n=first;
    while(count--){
        if(n>bytes||!ddTHPFrame(src,n,maxSamples))return 0;
        unsigned next=wordBE(src);
        bytes-=n;src+=n;n=next;
    }
    return bytes==0&&n==first;
}

unsigned THPAudioDecode(int16_t *output,uint8_t *audio,int flag){
    if(!audio||!output)return 0;
    unsigned n=wordBE(audio+4),span=wordBE(audio);
    if(!audioShape(audio,80+2*span,644))return 0;
    for(unsigned ch=0;ch<2;ch++){
        const uint8_t *coeff=audio+8+32*ch,*src=audio+80+span*ch;
        int prev=signedBE(audio+72+4*ch),older=signedBE(audio+74+4*ch);
        // PAL SDK writes the first coded channel to the second slot.
        int16_t *dst=output+(flag==1?(1-ch)*n:1-ch);
        unsigned i=0;
        while(i<n){
            unsigned header=*src++;
            if(header&128)return 0;
            const uint8_t *pair=coeff+4*(header>>4);
            int c1=signedBE(pair),c2=signedBE(pair+2),step=1<<(header&15);
            for(unsigned j=0;j<14&&i<n;j++,i++){
                int sample=(src[j/2]>>((j&1)?0:4))&15;
                if(sample>=8)sample-=16;
                // Round to nearest even before saturating, including negative ties.
                int64_t sum=(int64_t)c1*prev+(int64_t)c2*older+(int64_t)sample*step*2048;
                int value=(int)((sum+1023+((sum>>11)&1))>>11);
                older=prev;
                prev=value>32767?32767:value< -32768?-32768:value;
                dst[i*(flag==1?1:2)]=(int16_t)prev;
            }
            src+=7;
        }
    }
    return n;
}
