#include <dolphin/os.h>

u8 *ddHWMain;
#define arena ddHWMain
#define DD_ARENA_BYTES (24u*1024*1024)
static u8 *lo,*hi;
void OSInit(void){
    if(lo)return;
    lo=arena;
    hi=arena+DD_ARENA_BYTES;
    OSGetCurrentThread();
    OSGetTime();
}
void *OSGetArenaLo(void){return lo;}
void *OSGetArenaHi(void){return hi;}
void OSSetArenaLo(void *p){if((u32)p>=(u32)arena&&(u32)p<=(u32)hi)lo=p;}
void OSSetArenaHi(void *p){if((u32)p>=(u32)lo&&(u32)p<=(u32)(arena+DD_ARENA_BYTES))hi=p;}
u32 OSGetConsoleSimulatedMemSize(void){return DD_ARENA_BYTES;}
void *OSInitAlloc(void *start,void *end,int count){
    // Reserve the SDK heap descriptor area before handing ownership to JKR.
    u32 base=(u32)start,limit=(u32)end;
    if(count<0||base<(u32)lo||limit>(u32)hi||base>=limit||
       (u32)count>(limit-base)/12)return 0;
    base=(base+12*count+31)&~31UL;
    return base<limit?(void *)base:0;
}
void DCZeroRange(void *p,u32 length){__builtin_memset(p,0,length);}
