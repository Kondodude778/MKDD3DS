#include "JSystem/J3D/J3DDrawBuffer.h"
#include "JSystem/J3D/J3DPacket.h"
#include "JSystem/JKernel/JKRHeap.h"

// Native pointers throughout. Keep PAL order and follow the next link
// after drawing, since a virtual draw can update the chain.
static_assert(__builtin_offsetof(J3DDrawBuffer,generation)==0x24);
void J3DDrawBuffer::initialize(){
    generation=0;
    mBuffer=nullptr;
    mBufferSize=32;
    mDrawMode=J3DDRAW_Head;
    mSortType=J3DSORT_Mat;
    mZNear=1.f;
    mZFar=10000.f;
    mZMtx=nullptr;
    mCallBackPacket=nullptr;
    calcZRatio();
}
inline void J3DDrawBuffer::calcZRatio(){
    mZRatio=mBufferSize?(mZFar-mZNear)/mBufferSize:0.f;
}
J3DErrType J3DDrawBuffer::allocBuffer(u32 n){
    if(!n || n>0xffffffffu/sizeof(*mBuffer))return JET_InvalidArg;
    J3DMatPacket **next=new(32) J3DMatPacket*[n];
    if(!next)return JET_OutOfMemory;
    delete[] mBuffer;
    mBuffer=next;
    mBufferSize=n;
    frameInit();
    calcZRatio();
    return JET_Success;
}
J3DDrawBuffer::~J3DDrawBuffer(){delete[] mBuffer;}
void J3DDrawBuffer::frameInit(){
    if(!++generation)++generation;
    if(mBuffer)__builtin_memset(mBuffer,0,mBufferSize*sizeof(*mBuffer));
    mCallBackPacket=nullptr;
}
static inline void drawChain(J3DPacket *p){
    while(p){p->draw();p=p->getNextPacket();}
}
void J3DDrawBuffer::drawHead() const{
    if(mBuffer)for(u32 i=0;i<mBufferSize;i++)drawChain(mBuffer[i]);
}
void J3DDrawBuffer::drawTail() const{
    if(mBuffer)for(u32 i=mBufferSize;i>0;i--)drawChain(mBuffer[i-1]);
}
extern "C" void ddScope120(bool);
void J3DDrawBuffer::draw() const{
    ddScope120(true);
    if(mDrawMode==J3DDRAW_Tail)drawTail();
    else drawHead();
    ddScope120(false);
}
