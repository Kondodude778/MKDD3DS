#include <JSystem/JKernel/JKRAram.h>
extern "C" void *ddAramMap(u32,u32);
extern "C" void *ddReserveArchive(u32 length){
    if(!JKRAram::sAramObject)return nullptr;
    JKRAramBlock *block=JKRAllocFromAram(length,JKRAramHeap::AM_Head);
    if(!block)return nullptr;
    void *p=ddAramMap(block->getAddress(),length);
    if(!p)JKRFreeToAram(block);
    return p;
}
