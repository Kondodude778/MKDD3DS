// PAL BSFT indices are sound IDs, not an enumeration of unique streams.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
enum { AST_FRAMES=5040 };
typedef struct {
    FILE *fp;
    unsigned position,frames,start,end,loop,rate,block;
    unsigned char raw[32+4*AST_FRAMES];
} PalAst;
static unsigned ast32(const unsigned char *p){
    return (unsigned)p[0]<<24|p[1]<<16|p[2]<<8|p[3];
}
static void astClose(PalAst *a){
    if(a->fp)fclose(a->fp);
    a->fp=NULL;
}
static int astOpen(PalAst *a,unsigned id){
    astClose(a);
    if((id>>16)!=0x200)return 0;
    FILE *f=fopen(MKDD_ASSET_ROOT "/disc-original/AudioRes/GCKartPAL.bsft","rb");
    if(!f)return 0;
    unsigned char *p=a->raw;
    size_t n=fread(p,1,sizeof(a->raw),f);
    fclose(f);
    unsigned index=id&65535;
    if(n<8||memcmp(p,"bsft",4)||index>=ast32(p+4)||ast32(p+4)>(n-8)/4)return 0;
    unsigned offset=ast32(p+8+4*index);
    if(offset>=n||!memchr(p+offset,0,n-offset))return 0;
    char path[256],*name=(char*)p+offset;
    if(strncmp(name,"AudioRes/Stream/",16)||strstr(name,"..")||strlen(name)>120)return 0;
    if(snprintf(path,sizeof path,"%s/disc-original/%s",MKDD_ASSET_ROOT,name)>=(int)sizeof path)return 0;
    f=fopen(path,"rb");
    if(!f)return 0;
    if(fread(p,1,64,f)!=64||memcmp(p,"STRM",4)||ast32(p+8)!=0x10010||ast32(p+12)>>16!=2)goto bad;
    a->rate=ast32(p+16);a->frames=ast32(p+20);a->start=ast32(p+24);
    a->loop=p[14]||p[15];a->end=a->loop?ast32(p+28):a->frames;
    a->block=ast32(p+32)/2;
    if(a->rate!=32000||a->block!=AST_FRAMES||!a->end||a->end>a->frames||
       a->frames>0x10000000||(a->loop&&a->start>=a->end))goto bad;
    a->position=0;a->fp=f;
    return 1;
bad:
    fclose(f);return 0;
}
static unsigned astRead(PalAst *a,int16_t *dst){
    if(!a->fp)return 0;
    if(a->position==a->end){
        if(!a->loop)return 0;
        a->position=a->start;
        if(fseek(a->fp,64+(a->position/a->block)*(32+4*a->block),SEEK_SET))return 0;
    }
    unsigned char *p=a->raw;
    if(fread(p,1,32,a->fp)!=32||memcmp(p,"BLCK",4))return 0;
    unsigned bytes=ast32(p+4),skip=a->position%a->block;
    if(bytes>2*a->block||bytes%2||bytes/2<=skip)return 0;
    size_t got=fread(p,1,bytes*2,a->fp);
    // Some PAL files end one alignment unit short of the last BLCK.
    // Preserve the sample clock and never reuse data from the previous block.
    if(got!=2*bytes){
        if(ferror(a->fp)||!feof(a->fp)||got+32!=2*bytes||
           a->position+bytes/2-skip<a->frames)return 0;
        memset(p+got,0,32);
    }
    unsigned count=bytes/2-skip;
    if(count>a->end-a->position)count=a->end-a->position;
    if(count+skip<a->block&&a->position+count<a->end)return 0;
    for(unsigned i=0;i<count;i++){
        unsigned k=2*(skip+i);
        dst[2*i]=(int16_t)(p[k]<<8|p[k+1]);
        dst[2*i+1]=(int16_t)(p[k+bytes]<<8|p[k+bytes+1]);
    }
    a->position+=count;
    return count;
}
