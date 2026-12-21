// Synchronous CARD calls run on CardMgr's task queue. Probe runs on the
// foreground thread and never touches the worker's mounted directory.
#include <dolphin/card.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>

#ifndef DD_CARD_ROOT
#define DD_CARD_ROOT "sdmc:/3ds/mkdd/whole-card-v1"
#endif
enum { BLOCK=8192, CAPACITY=251*BLOCK, MAGIC=0x31434444 };
typedef struct { CARDStat stat; uint32_t sum, bank; } Entry;
typedef struct {
    uint32_t magic, generation;
    Entry files[CARD_MAX_FILE];
    uint32_t sum;
} Directory;
static Directory cards[CARD_NUM_CHANS];
enum { ABSENT, READY, DAMAGED };
static unsigned char mounted[CARD_NUM_CHANS];
static u16 handles[CARD_NUM_CHANS][CARD_MAX_FILE];
static u16 serial;
_Static_assert(sizeof(CARDStat)==108,"CARD ABI");

static uint32_t checksum(const void *data,size_t len){
    const unsigned char *p=data;
    uint32_t h=2166136261u;
    while(len--)h=(h^*p++)*16777619u;
    return h;
}
static int channel(s32 c){return (unsigned long)c<CARD_NUM_CHANS;}
static int valid(s32 c){return channel(c)&&mounted[c]==READY;}
static int slot(s32 n){return (unsigned long)n<CARD_MAX_FILE;}
static int exists(s32 c,s32 n){return valid(c)&&slot(n)&&cards[c].files[n].stat.length;}
static void path(char *buf,int c,int n,unsigned bank){
    // Game filenames are opaque directory metadata, never SD paths.
    snprintf(buf,sizeof(DD_CARD_ROOT)+40,DD_CARD_ROOT "/%d-%03d-%u.bin",c,n,bank);
}
static int transfer(int c,int n,unsigned bank,void *p,size_t size,int writing){
    char buf[sizeof(DD_CARD_ROOT)+40];
    path(buf,c,n,bank);
    FILE *f=fopen(buf,writing?"wb":"rb");
    if(!f)return !writing&&errno==ENOENT?CARD_RESULT_NOFILE:CARD_RESULT_IOERROR;
    int result=0;
    if(writing){
        if(fwrite(p,1,size,f)!=size)result=CARD_RESULT_IOERROR;
    }else{
        if(fread(p,1,size,f)!=size||fgetc(f)!=EOF)result=CARD_RESULT_BROKEN;
        if(ferror(f))result=CARD_RESULT_IOERROR;
    }
    if(fclose(f))result=CARD_RESULT_IOERROR;
    return result;
}
static int sane(Directory *d,unsigned bank){
    if(d->magic!=MAGIC||(d->generation&1)!=bank||
       d->sum!=checksum(d,offsetof(Directory,sum)))return 0;
    unsigned left=CAPACITY;
    for(int i=0;i<CARD_MAX_FILE;i++){
        Entry *e=&d->files[i];
        if(e->bank>1||e->stat.length%BLOCK||e->stat.length>left)return 0;
        left-=e->stat.length;
    }
    return 1;
}
// Commit the inactive directory last. Even a failed close leaves the
// previous generation and its payloads untouched.
static int commit(int c){
    Directory *d=&cards[c];
    d->generation++;
    d->sum=checksum(d,offsetof(Directory,sum));
    int r=transfer(c,CARD_MAX_FILE,d->generation&1,d,sizeof(*d),1);
    if(r){d->generation--; mounted[c]=ABSENT;}
    return r;
}
void CARDInit(void){}
s32 CARDProbeEx(s32 c,s32 *mem,s32 *sector){
    if(!channel(c))return CARD_RESULT_NOCARD;
    if(mem)*mem=16;
    if(sector)*sector=BLOCK;
    return 0;
}
s32 CARDMount(s32 c,void *work,CARDCallback detach){
    (void)work;(void)detach;
    if(!channel(c))return CARD_RESULT_NOCARD;
    if(valid(c))return 0;
    if(mkdir(DD_CARD_ROOT,0777)&&errno!=EEXIST)return CARD_RESULT_NOCARD;
    Directory *tmp=malloc(sizeof(*tmp)),*d=&cards[c];
    if(!tmp)return CARD_RESULT_IOERROR;
    int found=0,missing=0;
    for(unsigned b=0;b<2;b++){
        int r=transfer(c,CARD_MAX_FILE,b,tmp,sizeof(*tmp),0);
        if(r==CARD_RESULT_IOERROR){free(tmp);return r;}
        if(r==CARD_RESULT_NOFILE)missing++;
        if(!r&&sane(tmp,b)&&(!found||(int32_t)(tmp->generation-d->generation)>0)){
            *d=*tmp;
            found=1;
        }
    }
    free(tmp);
    if(!found){
        if(missing!=2){mounted[c]=DAMAGED;return CARD_RESULT_BROKEN;}
        memset(d,0,sizeof(*d));
        d->magic=MAGIC;
        if(commit(c))return CARD_RESULT_IOERROR;
    }
    memset(handles[c],0,sizeof(handles[c]));
    mounted[c]=READY;
    return 0;
}
s32 CARDUnmount(s32 c){
    if(!channel(c))return CARD_RESULT_NOCARD;
    mounted[c]=ABSENT;
    return 0;
}
s32 CARDCheck(s32 c){
    if(channel(c)&&mounted[c]==DAMAGED)return CARD_RESULT_BROKEN;
    if(!valid(c))return CARD_RESULT_NOCARD;
    return sane(&cards[c],cards[c].generation&1)?0:CARD_RESULT_BROKEN;
}
s32 CARDFormat(s32 c){
    if(!channel(c)||mounted[c]==ABSENT)return CARD_RESULT_NOCARD;
    if(mounted[c]==DAMAGED){
        memset(&cards[c],0,sizeof(cards[c]));
        cards[c].magic=MAGIC;
    }
    memset(cards[c].files,0,sizeof(cards[c].files));
    memset(handles[c],0,sizeof(handles[c]));
    int r=commit(c);
    if(!r)mounted[c]=READY;
    return r;
}
s32 CARDFreeBlocks(s32 c,s32 *bytes,s32 *files){
    if(!valid(c))return CARD_RESULT_NOCARD;
    s32 left=CAPACITY,count=CARD_MAX_FILE;
    for(int i=0;i<CARD_MAX_FILE;i++){
        unsigned size=cards[c].files[i].stat.length;
        if(size){left-=size;count--;}
    }
    if(bytes)*bytes=left;
    if(files)*files=count;
    return 0;
}
static int lookup(s32 c,const char *name){
    if(!valid(c))return CARD_RESULT_NOCARD;
    if(!name||!*name)return CARD_RESULT_FATAL_ERROR;
    if(strnlen(name,32)==32)return CARD_RESULT_NAMETOOLONG;
    for(int i=0;i<CARD_MAX_FILE;i++){
        CARDStat *s=&cards[c].files[i].stat;
        if(s->length&&!strncmp(name,s->fileName,32))return i;
    }
    return CARD_RESULT_NOFILE;
}
s32 CARDFastOpen(s32 c,s32 n,CARDFileInfo *f){
    if(!valid(c))return CARD_RESULT_NOCARD;
    if(!exists(c,n))return CARD_RESULT_NOFILE;
    if(!f)return CARD_RESULT_FATAL_ERROR;
    if(handles[c][n])return CARD_RESULT_BUSY;
    if(!++serial)++serial;
    handles[c][n]=serial;
    *f=(CARDFileInfo){.chan=c,.fileNo=n,.iBlock=serial};
    return 0;
}
s32 CARDOpen(s32 c,const char *name,CARDFileInfo *f){
    int n=lookup(c,name);
    return n<0?n:CARDFastOpen(c,n,f);
}
static int opened(CARDFileInfo *f){
    return f&&exists(f->chan,f->fileNo)&&f->iBlock&&handles[f->chan][f->fileNo]==f->iBlock;
}
s32 CARDClose(CARDFileInfo *f){
    if(!opened(f))return CARD_RESULT_NOFILE;
    handles[f->chan][f->fileNo]=0;
    f->chan=-1;
    return 0;
}
static u32 timestamp(void){
    time_t now=time(NULL);
    return now>946684800?(u32)(now-946684800):0;
}
static int publish(int c,int n,void *data){
    Entry *e=&cards[c].files[n];
    if(transfer(c,n,e->bank^1,data,e->stat.length,1))return CARD_RESULT_IOERROR;
    e->bank^=1;
    e->sum=checksum(data,e->stat.length);
    e->stat.time=timestamp();
    return commit(c);
}
s32 CARDCreate(s32 c,const char *name,u32 size,CARDFileInfo *f){
    int i=lookup(c,name);
    if(i>=0)return CARD_RESULT_EXIST;
    if(i!=CARD_RESULT_NOFILE)return i;
    if(!f||!size||size%BLOCK)return CARD_RESULT_FATAL_ERROR;
    s32 left,count;
    CARDFreeBlocks(c,&left,&count);
    if(!count)return CARD_RESULT_NOENT;
    if(size>(u32)left)return CARD_RESULT_INSSPACE;
    for(i=0;cards[c].files[i].stat.length;i++){}
    void *data=calloc(1,size);
    if(!data)return CARD_RESULT_IOERROR;
    Entry *e=&cards[c].files[i];
    e->stat=(CARDStat){.length=size,.gameName={'G','M','4','P'},.company={'0','1'},
                        .iconAddr=UINT32_MAX,.commentAddr=UINT32_MAX};
    memcpy(e->stat.fileName,name,strnlen(name,32));
    int r=publish(c,i,data);
    free(data);
    if(r){if(valid(c))memset(e,0,sizeof(*e));return r;}
    return CARDFastOpen(c,i,f);
}
s32 CARDGetStatus(s32 c,s32 n,CARDStat *s){
    if(!valid(c))return CARD_RESULT_NOCARD;
    if(!exists(c,n))return CARD_RESULT_NOFILE;
    if(!s)return CARD_RESULT_FATAL_ERROR;
    *s=cards[c].files[n].stat;
    return 0;
}
s32 CARDSetStatus(s32 c,s32 n,CARDStat *s){
    if(!valid(c))return CARD_RESULT_NOCARD;
    if(!exists(c,n))return CARD_RESULT_NOFILE;
    if(!s)return CARD_RESULT_FATAL_ERROR;
    CARDStat *d=&cards[c].files[n].stat;
    d->iconFormat=s->iconFormat;d->iconSpeed=s->iconSpeed;
    d->bannerFormat=s->bannerFormat;d->iconAddr=s->iconAddr;
    d->commentAddr=s->commentAddr;d->time=timestamp();
    return commit(c);
}
s32 CARDRename(s32 c,const char *old,const char *name){
    int i=lookup(c,old);
    if(i<0)return i;
    int j=lookup(c,name);
    if(j>=0)return j==i?0:CARD_RESULT_EXIST;
    if(j!=CARD_RESULT_NOFILE)return j;
    char *dest=cards[c].files[i].stat.fileName;
    memset(dest,0,32);
    memcpy(dest,name,strnlen(name,32));
    return commit(c);
}
s32 CARDFastDelete(s32 c,s32 n){
    if(!valid(c))return CARD_RESULT_NOCARD;
    if(!exists(c,n))return CARD_RESULT_NOFILE;
    memset(&cards[c].files[n],0,sizeof(Entry));
    handles[c][n]=0;
    return commit(c);
}
s32 CARDDelete(s32 c,const char *name){
    int n=lookup(c,name);
    return n<0?n:CARDFastDelete(c,n);
}
static s32 accessFile(CARDFileInfo *f,void *dst,const void *src,s32 len,s32 off){
    if(!opened(f))return CARD_RESULT_NOFILE;
    Entry *e=&cards[f->chan].files[f->fileNo];
    u32 size=e->stat.length,align=src?BLOCK:CARD_READ_SIZE;
    if((!src&&!dst)||len<=0||off<0||len%align||off%align)return CARD_RESULT_FATAL_ERROR;
    if((u32)off>size||(u32)len>size-off)return CARD_RESULT_LIMIT;
    unsigned char *data=malloc(size);
    if(!data)return CARD_RESULT_IOERROR;
    int r=transfer(f->chan,f->fileNo,e->bank,data,size,0);
    if(r||checksum(data,size)!=e->sum)r=CARD_RESULT_IOERROR;
    else if(src){
        memcpy(data+off,src,len);
        r=publish(f->chan,f->fileNo,data);
    }else memcpy(dst,data+off,len);
    free(data);
    return r;
}
s32 CARDRead(CARDFileInfo *f,void *dst,s32 len,s32 off){return accessFile(f,dst,NULL,len,off);}
s32 CARDWrite(CARDFileInfo *f,const void *src,s32 len,s32 off){return accessFile(f,NULL,src,len,off);}
