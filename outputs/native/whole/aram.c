#include <dolphin/os.h>
#include <dolphin/ar/arq.h>

// Game-facing ARAM addresses are offsets, never ARM pointers. Only the
// transfer service and the permanent archive mount map them to CPU memory.
enum { FIRST=0x4000, CAPACITY=16*1024*1024 };
static u8 memory[CAPACITY] __attribute__((aligned(32)));
static u32 *sizes,top,count,limit;
static OSMutex transfers;
static int ready;
u32 ARInit(u32 *index,u32 entries){
    if(!index||!entries)return 0;
    sizes=index;limit=entries;top=FIRST;count=0;
    return FIRST;
}
u32 ARGetSize(void){return CAPACITY;}
u32 ARGetBaseAddress(void){return FIRST;}
u32 ARAlloc(u32 length){
    int old=OSDisableInterrupts();
    u32 pos=0;
    if(count<limit&&length&&!(length&31)&&length<=CAPACITY-top){
        pos=top;top+=length;sizes[count++]=length;
    }
    OSRestoreInterrupts(old);
    return pos;
}
u32 ARFree(u32 *length){
    int old=OSDisableInterrupts();
    u32 pos=0;
    if(count){
        u32 n=sizes[--count];
        if(length)*length=n;
        top-=n;pos=top;
    }
    OSRestoreInterrupts(old);
    return pos;
}
void ARQInit(void){
    if(!ready){OSInitMutex(&transfers);ready=1;}
}
void *ddAramMap(u32 pos,u32 len){
    if(pos<FIRST||pos>top||len>top-pos)return NULL;
    return memory+pos;
}
void ARQPostRequest(ARQRequest *req,u32 owner,u32 type,u32 priority,u32 source,
                    u32 dest,u32 length,ARQCallback done){
    u32 off=type==ARQ_TYPE_MRAM_TO_ARAM?dest:source;
    void *mapped=ddAramMap(off,length);
    void *main=(void *)(type==ARQ_TYPE_MRAM_TO_ARAM?source:dest);
    if(!ready||!req||!mapped||!main||type>1){
        OSPanic(__FILE__,__LINE__,"Invalid ARAM transfer %lx %lx %lx",source,dest,length);
        return;
    }
    *req=(ARQRequest){NULL,owner,type,priority,source,dest,length,done};
    // JKRAram::run owns the asynchronous request queue. Completion may
    // immediately enqueue another command or free this one.
    OSLockMutex(&transfers);
    if(type==ARQ_TYPE_MRAM_TO_ARAM)__builtin_memmove(mapped,main,length);
    else __builtin_memmove(main,mapped,length);
    OSUnlockMutex(&transfers);
    if(done)done((u32)req);
}
