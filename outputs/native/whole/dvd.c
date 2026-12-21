#include <dolphin/dvd.h>
extern long ddReadAsset(const char *,void *,u32,u32);
enum { MAX_ENTRIES=1024, MAX_PATH=256 };
static u8 fst[32768];
static u16 parent[MAX_ENTRIES];
static u32 entries;
static DVDDiskID disk;
static u32 be(const u8 *p){
    return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];
}
static int dir(u32 i){return fst[i*12]!=0;}
static u32 offset(u32 i){return be(fst+i*12+4);}
static u32 size(u32 i){return be(fst+i*12+8);}
static const char *name(u32 i){
    return (const char *)fst+12*entries+(be(fst+i*12)&0xffffff);
}
static char lower(char c){return c>='A'&&c<='Z'?c+32:c;}
static int match(const char *p,const char *end,const char *q){
    while(p<end&&*q&&lower(*p)==lower(*q)){p++;q++;}
    return p==end&&!*q;
}
static int indexDisc(s32 bytes){
    if(bytes<12||!dir(0)||size(0)>MAX_ENTRIES||!size(0)||size(0)*12>(u32)bytes)return 0;
    u32 n=size(0),d=0;
    for(u32 i=1;i<n;i++){
        while(i>=size(d))d=parent[d];
        parent[i]=d;
        if(dir(i)&&(offset(i)!=d||size(i)<=i||size(i)>size(d)))return 0;
        u32 start=n*12+(be(fst+i*12)&0xffffff);
        if(start>=(u32)bytes)return 0;
        u32 j=start;
        for(;j<(u32)bytes&&fst[j];j++)
            if(fst[j]=='/'||fst[j]=='\\'||fst[j]==':')return 0;
        if(j==(u32)bytes||j==start||j-start>=MAX_PATH)return 0;
        if(fst[start]=='.'&&(j-start==1||(j-start==2&&fst[start+1]=='.')))return 0;
        if(dir(i))d=i;
    }
    entries=n;
    return 1;
}
void DVDInit(void){
    if(entries)return;
    if(ddReadAsset("sys/boot.bin",&disk,0,sizeof disk)!=sizeof disk||
       __builtin_memcmp(&disk,"GM4P01",6))return;
    indexDisc(ddReadAsset("sys/fst.bin",fst,0,sizeof fst));
}
s32 DVDConvertPathToEntrynum(const char *path){
    if(!path||!entries)return -1;
    u32 d=0;
    while(*path){
        if(!dir(d))return -1;
        if(*path=='/'){path++;continue;}
        const char *p=path;
        while(*path&&*path!='/')path++;
        if(match(p,path,"."))continue;
        if(match(p,path,"..")){d=parent[d];continue;}
        u32 i=d+1;
        while(i<size(d)&&!match(p,path,name(i)))i=dir(i)?size(i):i+1;
        if(i>=size(d))return -1;
        d=i;
    }
    return d;
}
BOOL DVDFastOpen(s32 id,DVDFileInfo *f){
    if(!f||(u32)id>=entries||dir(id))return FALSE;
    *f=(DVDFileInfo){.startAddr=offset(id),.length=size(id)};
    f->cb.id=&disk;
    return TRUE;
}
BOOL DVDOpen(const char *path,DVDFileInfo *f){return DVDFastOpen(DVDConvertPathToEntrynum(path),f);}
static s32 transfer(DVDFileInfo *f,void *dst,s32 len,s32 off){
    if(!f||f->cb.id!=&disk||off<0||len<0||(!dst&&len)||(u32)off>f->length)return -1;
    u32 left=f->length-off;
    if((u32)len>left&&(u32)len-left>31)return -1;
    u32 i=1;
    while(i<entries&&(dir(i)||offset(i)!=f->startAddr||size(i)!=f->length))i++;
    if(i==entries)return -1;
    char path[MAX_PATH],*s=path+MAX_PATH-1;
    *s=0;
    while(i){
        const char *p=name(i);
        u32 n=__builtin_strlen(p);
        if((u32)(s-path)<n+1)return -1;
        s-=n;__builtin_memcpy(s,p,n);
        i=parent[i];
        if(i)*--s='/';
    }
    u32 amount=left<(u32)len?left:(u32)len;
    DVDCommandBlock *b=&f->cb;
    b->offset=f->startAddr+off;b->length=len;b->addr=dst;
    b->command=1;b->currTransferSize=len;b->transferredSize=0;
    b->state=DVD_STATE_BUSY;
    if(amount&&ddReadAsset(s,dst,off,amount)!=(s32)amount){
        b->state=DVD_STATE_FATAL_ERROR;return -1;
    }
    if(amount<(u32)len)__builtin_memset((u8*)dst+amount,0,len-amount);
    b->transferredSize=len;b->currTransferSize=0;b->state=DVD_STATE_END;
    return len;
}
s32 DVDReadPrio(DVDFileInfo *f,void *dst,s32 len,s32 off,s32 priority){
    return transfer(f,dst,len,off);
}
// JKRDvdFile waits immediately in sync(). Complete inline on the caller's
// DVD thread and enqueue exactly one result before that wait.
BOOL DVDReadAsyncPrio(DVDFileInfo *f,void *dst,s32 len,s32 off,DVDCallback cb,s32 priority){
    if(!f||f->cb.id!=&disk)return FALSE;
    f->callback=cb;
    s32 result=transfer(f,dst,len,off);
    if(cb)cb(result,f);
    return TRUE;
}
s32 DVDGetCommandBlockStatus(const DVDCommandBlock *b){return b?b->state:DVD_STATE_FATAL_ERROR;}
s32 DVDCancel(DVDCommandBlock *b){
    if(!b||b->state==DVD_STATE_BUSY)return DVD_RESULT_FATAL_ERROR;
    return DVD_RESULT_GOOD;
}
BOOL DVDClose(DVDFileInfo *f){
    if(!f||DVDCancel(&f->cb)<0)return FALSE;
    f->cb.id=0;return TRUE;
}
int DVDCheckDisk(void){return entries!=0;}
s32 DVDGetDriveStatus(void){return entries?DVD_STATE_END:DVD_STATE_NO_DISK;}
DVDDiskID *DVDGetCurrentDiskID(void){return entries?&disk:0;}
