// PAL BSFT indices are sound IDs, not an enumeration of unique streams.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
enum { AST_FRAMES=5040 };
typedef struct {
    FILE *fp;
    struct DDStreamImage *image;
    unsigned cursor;
    unsigned position,frames,start,end,loop,rate,block;
    unsigned char raw[32+4*AST_FRAMES];
} PalAst;
static unsigned ast32(const unsigned char *p){
    return (unsigned)p[0]<<24|p[1]<<16|p[2]<<8|p[3];
}
#include <stdlib.h>
#include <malloc.h>
enum { DD_PAGE=64u<<10, DD_LIMIT=18u<<20 };
typedef struct DDStreamImage {
    unsigned id,length,users;
    unsigned char *chunks[DD_LIMIT/DD_PAGE];
} DDStreamImage;
// Only the main stream producer touches these. NDSP owns separate PCM slots.
static DDStreamImage ddRaceFiles[2];
static void ddDropFile(DDStreamImage *p){
    p->id=0;
    if(p->users)return;
    for(unsigned j=0;j<(p->length+DD_PAGE-1)/DD_PAGE;j++){
        free(p->chunks[j]);p->chunks[j]=NULL;
    }
    p->length=0;
}
void ddReleaseRaceFiles(void){
    for(unsigned i=0;i<2;i++)ddDropFile(&ddRaceFiles[i]);
}
static size_t ddFileRead(PalAst *a,unsigned char *out,unsigned length){
    if(!a->image)return fread(out,1,length,a->fp);
    unsigned avail=a->image->length-a->cursor;
    if(length>avail)length=avail;
    for(unsigned left=length;left;){
        unsigned off=a->cursor%DD_PAGE,n=DD_PAGE-off;
        if(n>left)n=left;
        memcpy(out,a->image->chunks[a->cursor/DD_PAGE]+off,n);
        a->cursor+=n;out+=n;left-=n;
    }
    return length;
}
static void astClose(PalAst *a){
    if(a->image){
        DDStreamImage *p=a->image;
        a->image=NULL;
        if(!--p->users&&!p->id)ddDropFile(p);
    }
    if(a->fp)fclose(a->fp);
    a->fp=NULL;
}
static int astOpen(PalAst *a,unsigned id){
    astClose(a);
    if((id>>16)!=0x200)return 0;
    unsigned index=id&65535;unsigned char *p=a->raw;
    for(unsigned i=0;i<2;i++)if(ddRaceFiles[i].id==id){
        a->image=&ddRaceFiles[i];a->image->users++;
        a->cursor=64;
        memcpy(p,a->image->chunks[0],64);
        goto parse_header;
    }
    extern const char *ddOriginalStreamName(unsigned) __attribute__((weak));
    extern FILE *ddOpenUserAudio(const char*) __attribute__((weak));
    const char *name=ddOriginalStreamName?ddOriginalStreamName(index):NULL;
    FILE *f;
    if(!name){
        f=ddOpenUserAudio?ddOpenUserAudio("AudioRes/GCKartPAL.bsft"):fopen(MKDD_ASSET_ROOT "/disc-original/AudioRes/GCKartPAL.bsft","rb");
        if(!f)return 0;
        size_t n=fread(p,1,sizeof(a->raw),f);fclose(f);
        if(n<8||memcmp(p,"bsft",4)||index>=ast32(p+4)||ast32(p+4)>(n-8)/4)return 0;
        unsigned offset=ast32(p+8+4*index);
        if(offset>=n||!memchr(p+offset,0,n-offset))return 0;
        name=(const char*)p+offset;
    }
    char path[256];
    if(strncmp(name,"AudioRes/Stream/",16)||strstr(name,"..")||strlen(name)>120)return 0;
    if(snprintf(path,sizeof path,"%s/disc-original/%s",MKDD_ASSET_ROOT,name)>=(int)sizeof path)return 0;
    f=ddOpenUserAudio?ddOpenUserAudio(name):fopen(path,"rb");
    if(!f)return 0;
    a->fp=f;
    if(fread(p,1,64,f)!=64)goto bad;
parse_header:
    if(memcmp(p,"STRM",4)||ast32(p+8)!=0x10010||ast32(p+12)>>16!=2)goto bad;
    a->rate=ast32(p+16);a->frames=ast32(p+20);a->start=ast32(p+24);
    a->loop=p[14]||p[15];a->end=a->loop?ast32(p+28):a->frames;
    a->block=ast32(p+32)/2;
    if(a->rate<8000||a->rate>48000||!a->block||a->block>AST_FRAMES||!a->end||a->end>a->frames||
       a->frames>0x10000000||(a->loop&&a->start>=a->end))goto bad;
    a->position=0;
    return 1;
bad:
    astClose(a);return 0;
}
static unsigned astRead(PalAst *a,int16_t *dst){
    if(!a->fp&&!a->image)return 0;
    if(a->position==a->end){
        if(!a->loop)return 0;
        a->position=a->start;
        size_t offset=64+(a->position/a->block)*(32+4*a->block);
        if(a->image){
            if(offset>a->image->length)return 0;
            a->cursor=offset;
        }else if(fseek(a->fp,offset,SEEK_SET))return 0;
    }
    unsigned char *p=a->raw;
    if(ddFileRead(a,p,32)!=32||memcmp(p,"BLCK",4))return 0;
    unsigned bytes=ast32(p+4),skip=a->position%a->block;
    if(bytes>2*a->block||bytes%2||bytes/2<=skip)return 0;
    size_t got=ddFileRead(a,p,bytes*2);
    // Some PAL files end one alignment unit short of the last BLCK.
    // Preserve the sample clock and never reuse data from the previous block.
    if(got!=2*bytes){
        if((!a->image&&(ferror(a->fp)||!feof(a->fp)))||got+32!=2*bytes||
           a->position+bytes/2-skip<a->frames)return 0;
        memset(p+got,0,32);
    }
    unsigned count=bytes/2-skip;
    if(count>a->end-a->position)count=a->end-a->position;
    if(count+skip<a->block&&a->position+count<a->end)return 0;
    unsigned i=0;
#if defined(__arm__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__ARM_FEATURE_SIMD32)
    // ddPackedStereo146: planar signed BE16 -> interleaved LE16, four pairs
    // with no PCM arithmetic. Preserve the original source/destination bounds.
    const unsigned char *l146=p+skip*2, *r146=l146+bytes;
    unsigned long align146=(unsigned long)l146|(unsigned long)r146|(unsigned long)dst;
    asm("" : "+r"(align146)); // do not allow IPA to discard the real alignment check
    unsigned groups=count/4;
    if(!(align146&3u)&&groups){
        int16_t *d146=dst;
        i=groups*4;
        asm volatile(
            "1: ldmia %[l]!,{r4,r5}\n"
            "ldmia %[r]!,{r6,r7}\n"
            "rev16 r4,r4\n" "rev16 r5,r5\n"
            "rev16 r6,r6\n" "rev16 r7,r7\n"
            "pkhbt r8,r4,r6,lsl #16\n" "pkhtb r9,r6,r4,asr #16\n"
            "pkhbt r10,r5,r7,lsl #16\n" "pkhtb r11,r7,r5,asr #16\n"
            "stmia %[d]!,{r8,r9,r10,r11}\n"
            "subs %[groups],%[groups],#1\n" "bne 1b"
            :[l] "+&r"(l146),[r] "+&r"(r146),[d] "+&r"(d146),[groups] "+&r"(groups)
            :: "r4","r5","r6","r7","r8","r9","r10","r11","cc","memory");
    }
#endif
    for(;i<count;i++){
        unsigned k=2*(skip+i);
        dst[2*i]=(int16_t)(p[k]<<8|p[k+1]);
        dst[2*i+1]=(int16_t)(p[k+bytes]<<8|p[k+bytes+1]);
    }
    a->position+=count;
    return count;
}

// Reading is optional. Use the ordinary heap only. An unavailable slot,
// an undersized heap or a short transfer keeps the original file reader.
void ddCacheRaceFiles(unsigned normal,unsigned last){
    static PalAst load;
    const unsigned ids[2]={normal,last};
    // Scene construction still owns temporary menu buffers at this point.
    // Leave 2 MiB free. Check a contiguous 1 MiB allocation too:
    // mallinfo.arena includes free chunks retained after a course switch.
    const unsigned reserve=2u<<20,cap=DD_LIMIT;
    ddReleaseRaceFiles();
    if(envGetHeapSize()<=reserve)return;
    unsigned total=ddRaceFiles[0].length+ddRaceFiles[1].length;
    for(unsigned i=0;i<2;i++){
        DDStreamImage *p=&ddRaceFiles[i];
        if(p->users||!ids[i]||(i&&ids[1]==ids[0]))continue;
        if(!astOpen(&load,ids[i]))continue;
        FILE *f=load.fp;
        long bytes=(f&&!fseek(f,0,SEEK_END))?ftell(f):-1;
        unsigned heap=envGetHeapSize(),used=mallinfo().uordblks;
        if(bytes>64&&(unsigned)bytes<=cap-total&&heap>reserve&&used<=heap-reserve&&
           (unsigned)bytes<=heap-reserve-used&&!fseek(f,0,SEEK_SET)){
            // Keep the contiguous headroom while acquiring stream pages.
            // Newlib can otherwise split the last large span across small pages.
            void *guard=malloc(1u<<20);
            while(guard && p->length<(unsigned)bytes){
                unsigned n=(unsigned)bytes-p->length;
                if(n>DD_PAGE)n=DD_PAGE;
                unsigned char *chunk=malloc(n);
                if(!chunk)break;
                p->chunks[p->length/DD_PAGE]=chunk;
                p->length+=n;
            }
            int ok=guard!=NULL && p->length==(unsigned)bytes;
            free(guard);
            ok=ok && mallinfo().uordblks<=heap-reserve;
            for(unsigned off=0;ok&&off<p->length;off+=DD_PAGE){
                unsigned n=p->length-off;
                if(n>DD_PAGE)n=DD_PAGE;
                ok=fread(p->chunks[off/DD_PAGE],1,n,f)==n&&!ferror(f);
            }
            if(ok&&!memcmp(p->chunks[0],load.raw,64)){
                p->id=ids[i];total+=p->length;
            }else ddDropFile(p);
        }
        astClose(&load);
    }
}
