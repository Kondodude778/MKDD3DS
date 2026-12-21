// PAL player adapter. The build prepends the shared integer IDCT and I8
// decoder from gcn_movie_decode.c without any guest memory or CPU state.
_Static_assert(sizeof(Tables)<=4096,"THPPlayer allocates one 4 KiB scratch area");
static unsigned wordBE(const uint8_t *s){return be16(s)*65536u+be16(s+2);}
static int signedBE(const uint8_t *s){return (int16_t)be16(s);}

int THPInit(void){
    // No locked-cache DMA is required. Tables live in each player's scratch.
    return sizeof(Tables)<=4096;
}

int THPVideoDecode(void *image,void *y,void *u,void *v,void *work){
    if(!image||!y||!u||!v||!work)return 1;
    // Both PAL files have two components, video first. The player checks
    // each complete frame before either decoder gets a component pointer.
    const uint8_t *src=image;
    return !decode(work,src,wordBE(src-8),y,u,v);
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
