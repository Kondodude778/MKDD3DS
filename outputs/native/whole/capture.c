// The top target is a rotated, tiled 240x400 RGBA8/D24S8 pair.
// Never retain a scene-owned destination pointer beyond a copy call.
#include <citro3d.h>
#include <string.h>
#include "copy_format.h"
#include "texture.h"

// Citro3D 1.7.1 keeps its bound gxCmdQueue_s first in the context.
// Only the rendering thread submits work. A same-frame JUTTexture read
// needs a partial kick without presenting or clearing the top screen.
extern gxCmdQueue_s __C3D_Context;
extern u32 __ctru_linear_heap, __ctru_linear_heap_size;
extern void ddFence(void);
enum { Views=4, Nodes=11, Tile=64, Row=30*Tile, Words=50*Row };
typedef struct {
    u32 *data;
    unsigned capacity,words,offset[Nodes],values[Nodes];
    unsigned pending,ready;
} Depth;
static Depth depth[Views];
static C3D_RenderTarget *target;
static unsigned width,height;
static u32 *scratch;
extern unsigned ddPicaDrawSerial;
static unsigned maskSerial;
static int maskValid;
static unsigned clearSerial,lastColor,lastDepth;
static int hasClear;
void ddRecordClear(unsigned color,unsigned z){
    clearSerial=ddPicaDrawSerial;
    lastColor=color;lastDepth=z;hasClear=1;maskValid=0;
}
// Only JFWDisplay's verified constant Z24X8 clear reaches here.
int ddClearFull(unsigned color,unsigned dimensions){
    if(!target)return 1; // pre-frame exchange, before ddBeginDisplayColor
    if(width!=(dimensions>>16)||height!=(dimensions&65535))return 0;
    if(hasClear&&clearSerial==ddPicaDrawSerial&&lastColor==color&&lastDepth==0xffffff)return 1;
    if(!__C3D_Context.entries||__C3D_Context.numEntries+6>__C3D_Context.maxEntries)return 0;
    C3D_FrameSplit(0);
    C3D_RenderTargetClear(target,C3D_CLEAR_ALL,color,0xffffff);
    ddRecordClear(color,0xffffff);
    return 1;
}
unsigned ddCopyFailures,ddDepthTransfers,ddImmediateCopies;

void ddCaptureBegin(C3D_RenderTarget *top,unsigned dimensions){
    hasClear=0;maskValid=0;target=top;width=dimensions>>16;height=dimensions&65535;
}
void ddCaptureEnd(void){target=NULL;}
static int invalidate(void *p,unsigned bytes){
    return R_SUCCEEDED(svcInvalidateProcessDataCache(CUR_PROCESS_HANDLE,(u32)p,bytes)) ||
           R_SUCCEEDED(GSPGPU_InvalidateDataCache(p,bytes));
}
void ddCaptureComplete(void){
    for(unsigned i=0;i<Views;i++){
        Depth *d=&depth[i];
        if(!d->words)continue;
        if(d->pending && invalidate(d->data,d->words*4)){
            for(unsigned j=0;j<Nodes;j++)if(d->pending&(1u<<j))
                d->values[j]=d->data[d->offset[j]]&0xffffff;
            d->ready=d->pending;
        }else if(d->pending){d->ready=0;++ddCopyFailures;}
        d->words=d->pending=0;
    }
}
void ddCaptureExit(void){
    // StopGraphics may end an active frame directly. A submitted copy
    // still owns its linear destination until the queue drains.
    if(__C3D_Context.entries)gxCmdQueueWait(&__C3D_Context,-1);
    for(unsigned i=0;i<Views;i++)if(depth[i].data)linearFree(depth[i].data);
    memset(depth,0,sizeof depth);
    if(scratch)linearFree(scratch);
    scratch=NULL;target=NULL;
}
void ddDepthReset(void){
    // Keep in-flight storage alive even when a course is released.
    for(unsigned i=0;i<Views;i++)depth[i].ready=depth[i].pending=0;
}
unsigned ddDepthRead(unsigned view,unsigned id){
    if(view>=Views||id>=Nodes)return 0xffffff;
    Depth *d=&depth[view];
    if(d->words&&!target)ddFence();
    return d->ready&(1u<<id)?d->values[id]:0xffffff;
}
static int room(unsigned needed){
    const gxCmdQueue_s *q=&__C3D_Context;
    return q->entries&&q->numEntries+needed+4<=q->maxEntries;
}
// The PAL manager asks only for the first depth word of each 2x2 grab.
// Deduplicate its eleven 8x8 tiles. For scattered samples coalesce to a
// single span rather than spending one GSP queue entry per node.
int ddDepthQueue(unsigned view,const short *xy,unsigned active){
    if(view>=Views||!xy||!target||!target->frameBuf.depthBuf)return 0;
    Depth *d=&depth[view];
    if(d->words)return 0;
    unsigned tile[Nodes],count=0,first=Words,last=0;
    active&=(1u<<Nodes)-1;
    for(unsigned i=0;i<Nodes;i++)if(active&(1u<<i)){
        unsigned pos=ddCopyOffset(xy[2*i],xy[2*i+1],width,height);
        if(pos>=Words){active&=~(1u<<i);continue;}
        unsigned base=pos&~(Tile-1u),k=0;
        while(k<count&&tile[k]!=base)++k;
        if(k==count)tile[count++]=base;
        if(first>base)first=base;
        if(last<base)last=base;
        d->offset[i]=pos;
    }
    if(!count){d->ready=0;return 1;}
    int compact=count<=2&&room(2*count);
    if(!compact&&!room(2)){++ddCopyFailures;return 0;}
    unsigned words=compact?count*Tile:last-first+Tile;
    if(words>d->capacity){
        unsigned size=compact?2*Tile:Words;
        u32 *buf=linearMemAlign(size*4,128);
        if(!buf){++ddCopyFailures;return 0;}
        if(d->data)linearFree(d->data);
        d->data=buf;d->capacity=size;
    }
    for(unsigned i=0;i<Nodes;i++)if(active&(1u<<i)){
        unsigned pos=d->offset[i];
        d->offset[i]=compact?(pos%Tile+(pos/Tile==tile[0]/Tile?0:Tile)):pos-first;
    }
    d->pending=active;d->words=words;
    u32 *src=target->frameBuf.depthBuf;
    for(unsigned k=0;k<(compact?count:1);k++){
        unsigned n=compact?Tile:words;
        unsigned dim=GX_BUFFER_DIM(n/4,0);
        C3D_SyncTextureCopy(src+(compact?tile[k]:first),dim,d->data+k*Tile,dim,n*4,GX_TRANSFER_RAW_COPY(1));
        ++ddDepthTransfers;
    }
    return 1;
}

// JUT captures are read by subsequent passes in this very frame. Copy
// only the touched 8-pixel rows, then encode the requested GX level.
int ddCopyTarget(void *dst,unsigned x,unsigned y,unsigned w,unsigned h,
                 unsigned ow,unsigned oh,unsigned fmt,int clear,unsigned color,unsigned z){
    if(!target||!dst||x>=width||y>=height||!w||!h||!room(2))return 0;
    if(clear&&(x||y||w!=width||h!=height))return 0;
    u32 *source=(fmt&16)?target->frameBuf.depthBuf:target->frameBuf.colorBuf;
    if(!source)return 0;
    // MaskScreen requests up to twenty disjoint 30x32 regions, with
    // no intervening draws. A single color snapshot serves that batch.
    int mask=fmt==4&&w==30&&h==32&&!clear;
    if(mask&&maskValid&&maskSerial==ddPicaDrawSerial){
        if(!ddPackCopy(dst,scratch,width,height,x,y,w,h,ow,oh,fmt))return 0;
        ++ddTextures.epoch;
        return 1;
    }
    maskValid=0;
    if(!scratch)scratch=linearMemAlign(Words*4,128);
    if(!scratch)return 0;
    unsigned end=w>=width-x?width-1:x+w-1;
    unsigned first=ddCopyOffset(x,0,width,height)/Row*Row;
    unsigned last=ddCopyOffset(end,0,width,height)/Row*Row+Row;
    if(mask){first=0;last=Words;}
    unsigned bytes=(last-first)*4,dim=GX_BUFFER_DIM(Row/4,0);
    C3D_SyncTextureCopy(source+first,dim,scratch+first,dim,bytes,GX_TRANSFER_RAW_COPY(1));
    if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))
        GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
    gxCmdQueue_s *q=&__C3D_Context;
    gxCmdQueueRun(q);
    if(!gxCmdQueueWait(q,-1))return 0;
    gxCmdQueueStop(q);
    gxCmdQueueClear(q);
    ddCaptureComplete();
    if(!invalidate(scratch+first,bytes))return 0;
    if(!ddPackCopy(dst,scratch,width,height,x,y,w,h,ow,oh,fmt))return 0;
    maskValid=mask;maskSerial=ddPicaDrawSerial;
    ++ddImmediateCopies;
    ++ddTextures.epoch;
    if(clear){
        C3D_RenderTargetClear(target,C3D_CLEAR_ALL,color,z&0xffffff);
        ddRecordClear(color,z&0xffffff);
    }
    return 1;
}

// One row of 30 RGBA8 tiles, followed by two padding tiles in VRAM.
// TextureCopy dimensions are in units of 16 bytes, not screen pixels.
int ddSnapshot(void *dest){
    if(!target||!dest||!target->frameBuf.colorBuf||!target->frameBuf.depthBuf||!room(2))return 0;
    C3D_SyncTextureCopy(target->frameBuf.colorBuf,GX_BUFFER_DIM(Row/4,0),
        dest,GX_BUFFER_DIM(Row/4,32),Words*4,GX_TRANSFER_RAW_COPY(1));
    return 1;
}
