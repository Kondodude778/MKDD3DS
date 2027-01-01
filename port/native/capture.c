// The top target is a rotated, tiled 240x400 RGBA8/D24S8 pair.
// Never retain a scene-owned destination pointer beyond a copy call.
#include <citro3d.h>
extern void ddForgetTev70(void);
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
extern unsigned ddPicaRejected;
static unsigned ddClearFault149;
const C3D_FrameBuf *ddCourseClean149(void){
 // The only mutable scene bit is replay bit0. All tracked engine clears carry the actual D24S8 word.
 // Replay writers consume bit0 with the same triangles before leaving that owner. Shimmer writes only bit1.
 return target&&hasClear&&!(lastDepth&0x01000000u)&&ddClearFault149==ddPicaRejected ? &target->frameBuf:NULL;
}
extern void ddAlphaInvalidate199(void);
const C3D_FrameBuf *ddCurrentAlphaTarget199(void){return target?&target->frameBuf:0;}
void ddRecordClear(unsigned color,unsigned z){ddAlphaInvalidate199();
    ddClearFault149=ddPicaRejected;
    clearSerial=ddPicaDrawSerial;
    lastColor=color;lastDepth=z;hasClear=1;maskValid=0;
}
// Only JFWDisplay's verified constant Z24X8 clear reaches here.
static void ddVisionPressure145(void);
int ddClearFull(unsigned color,unsigned dimensions){
    if(!target)return 1; // pre-frame exchange, before ddBeginDisplayColor
    if(width!=(dimensions>>16)||height!=(dimensions&65535))return 0;
    if(hasClear&&clearSerial==ddPicaDrawSerial&&lastColor==color&&lastDepth==0xffffff)return 1;
    if(__C3D_Context.entries&&__C3D_Context.numEntries+6>__C3D_Context.maxEntries)ddVisionPressure145();
    if(!__C3D_Context.entries||__C3D_Context.numEntries+6>__C3D_Context.maxEntries)return 0;
    C3D_FrameSplit(0);
    C3D_RenderTargetClear(target,C3D_CLEAR_ALL,color,0xffffff);
    ddRecordClear(color,0xffffff);
    return 1;
}
unsigned ddCopyFailures,ddDepthTransfers,ddImmediateCopies;
unsigned ddScreen130[4];
unsigned ddMonitorClass218,ddMonitorBound218;
static unsigned seen218,visible218;
void ddMonitorPlane218(unsigned visible){seen218=1;visible218|=visible;}

void ddCaptureBegin(C3D_RenderTarget *top,unsigned dimensions){ddAlphaInvalidate199();ddForgetTev70();
    seen218=visible218=ddMonitorClass218=ddMonitorBound218=0;hasClear=0;maskValid=0;target=top;width=dimensions>>16;height=dimensions&65535;
}
void ddCaptureEnd(void){ddAlphaInvalidate199();ddForgetTev70();target=NULL;}
static int invalidate(void *p,unsigned bytes){
    return R_SUCCEEDED(svcInvalidateProcessDataCache(CUR_PROCESS_HANDLE,(u32)p,bytes)) ||
           R_SUCCEEDED(GSPGPU_InvalidateDataCache(p,bytes));
}
// Private J144 candidate. Single render-thread producer/consumer. No retained writable JUT pointer.
// The single existing linear scratch lease remains busy until a confirmed GX queue retirement.
#include <stdint.h>
typedef struct {uintptr_t owner,texture,image,data;unsigned generation;} DdVisionKey145;
typedef struct {DdVisionKey145 key;unsigned width,height,x,y,first,bytes,busy,cancelled;} DdVisionJob145;
static DdVisionKey145 scope145,warm145;
static DdVisionJob145 job145;
static unsigned gen145=1,disabled145,depthDebt145,submitted145;
void ddVisionDidEndFrame145(void){if(job145.busy)submitted145=1;}
static void ddPublishOriginalDepth145(void);
const void *ddVisionPending145;
unsigned ddVisionStats145[12];
// Freshly re-fetch the current supervisor, JUTTexture, TIMG and actual pixel destination.
// Returns current live mTexData, NEVER the retained numeric key converted back to a writable pointer.
extern void *ddVisionLive145(uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern int ddFlarePending145(void);
static int ddEq145(DdVisionKey145 a,DdVisionKey145 b){
 return a.owner&&a.owner==b.owner&&a.texture==b.texture&&a.image==b.image&&a.data==b.data&&a.generation==b.generation;
}
// Monitor-private logical clock; no frame-count/renderer-rate proxy. At most the CURRENT rendered
// image is captured for the latest elapsed 20-Hz bucket, never an invented/catch-up frame.
typedef struct { DdVisionKey145 key; uintptr_t camera; unsigned rate,origin,seen,slot,taken,scene; } DdCad148;
static DdCad148 cad148;static uintptr_t cam148;static unsigned tick148,hz148,haveClock148,heldZ148,scene148,allowAsync148;
unsigned ddVisionClockActive148,ddRaceLogicTick148;
unsigned ddVisionCadence148[12];
static void reset218(void);
void ddVisionClock148(const void*camera,unsigned tick,unsigned hz,unsigned scene,unsigned async){
 if(!camera||(hz!=50&&hz!=60)){reset218();cam148=0;ddVisionClockActive148=haveClock148=cad148.taken=allowAsync148=0;return;}
 cam148=(uintptr_t)camera;tick148=tick;hz148=hz;scene148=scene;allowAsync148=async;ddVisionClockActive148=haveClock148=1;
}
static unsigned ddSlot148(unsigned delta,unsigned hz){
 return hz==60?delta/3u:(delta/5u)*2u+(delta%5u>=3u);
}
static int ddDue148(void){
 if(!haveClock148)return 1; // unknown clock always original cadence
 ++ddVisionCadence148[0];
 if(!cad148.taken||!ddEq145(scope145,cad148.key)||cad148.camera!=cam148||cad148.rate!=hz148||cad148.scene!=scene148||
    tick148<cad148.seen||!ddEq145(warm145,scope145)){
  cad148=(DdCad148){scope145,cam148,hz148,tick148,tick148,0,0,scene148};
  warm145=(DdVisionKey145){0};++ddVisionCadence148[3];return 1; // original sync on every true lifetime/rate discontinuity
 }
 cad148.seen=tick148;
 return ddSlot148(tick148-cad148.origin,hz148)!=cad148.slot;
}
static void ddCommit148(void){
 if(!haveClock148)return;
 unsigned slot=ddSlot148(tick148-cad148.origin,hz148);
 if(cad148.taken&&slot>cad148.slot+1u)ddVisionCadence148[8]+=slot-cad148.slot-1u;
 cad148.slot=slot;cad148.taken=1;++ddVisionCadence148[1];++ddVisionCadence148[hz148==50?9:10];
}

void ddVisionCancel145(void){
 reset218();
 ddVisionClockActive148=haveClock148=cad148.taken=allowAsync148=0;cam148=0;
 ++gen145;if(!gen145)gen145=1;
 scope145=(DdVisionKey145){0};warm145=(DdVisionKey145){0};ddVisionPending145=0;
 if(job145.busy)job145.cancelled=1; // no reuse/free of physical scratch before completion
}
unsigned ddMonOwnerTag194(const void*d){
 if(!d||(uintptr_t)d!=warm145.data||!warm145.owner||warm145.generation!=gen145)return 0;
 return ddVisionLive145(warm145.owner,warm145.texture,warm145.image,warm145.data)==d?gen145:0;
}
void ddVisionScope145(const void*owner,const void*tex,const void*im,const void*data){
 if(!owner)haveClock148=0;
 scope145=(DdVisionKey145){(uintptr_t)owner,(uintptr_t)tex,(uintptr_t)im,(uintptr_t)data,gen145};
}
static int ddVisionIs145(void*d,unsigned w,unsigned h,unsigned ow,unsigned oh,unsigned fmt,int clear){
 return scope145.owner&&scope145.texture&&scope145.image&&scope145.data==(uintptr_t)d&&scope145.generation==gen145&&
        fmt==4&&!clear&&w==200&&ow==200&&h==120&&oh==120;
}
static int ddVisionAdmit145(void){
 if(disabled145||job145.busy||!ddEq145(scope145,warm145))return 0;
 // Any queued flare would require its original alpha publication. Still refuse these.
 // Pending Z alone can be deferred only until FIRST observation/replacement of its exact prior-owner data.
 if(ddFlarePending145()){++ddVisionStats145[5];return 0;}
 // Guard the original post-scene tail. Any later capture that needs the scratch or an exhausted
 // queue causes a fail-closed explicit retire; ordinary presentation and depth work are untouched.
 const gxCmdQueue_s*q=&__C3D_Context;
 if(!q->entries||q->numEntries>q->maxEntries||q->maxEntries-q->numEntries<16){++ddVisionStats145[6];return 0;}
 return 1;
}
extern int ddMonPackRows194(unsigned char*,const unsigned char*,unsigned,unsigned,unsigned,unsigned);
// Each page is already in PICA tile order. No CPU alias of the pixels.
static C3D_Tex mon218[2];
static unsigned read218,ready218,pending218,rest218,known218,failed218;
static float uv218[2][4];
static void reset218(void){ready218=known218=rest218=failed218=0;}
static DdVisionKey145 owner218;
static int pages218(void){
 if(failed218)return 0;
 if(mon218[0].data)return 1;
 for(unsigned i=0;i<2;i++){
  if(!C3D_TexInitVRAM(&mon218[i],64,256,GPU_RGBA8)){
   if(i)C3D_TexDelete(mon218);
   memset(mon218,0,sizeof mon218);failed218=1;return 0;
  }
  C3D_TexSetFilter(&mon218[i],GPU_LINEAR,GPU_LINEAR);
  C3D_TexSetWrap(&mon218[i],GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
 }
 return 1;
}
extern void ddVisionRead145(const void*);
const C3D_Tex *ddMonitorPage218(const void *data,float *uv){
 if(!data||(uintptr_t)data!=warm145.data)return NULL;
 if(data==ddVisionPending145)ddVisionRead145(data);
 if(!ddMonOwnerTag194(data))return NULL;
 known218=seen218;
 if(!ready218||!ddEq145(owner218,warm145))return NULL;
 memcpy(uv,uv218[read218],4*sizeof(float));ddMonitorBound218=1;
 return mon218+read218;
}
static void ddVisionRetire145(void){
 // Only called after confirmed GSP retirement. If there was original depth work, there can be no newer
 // app mutations of depth[]: every observing or mutating entry point below would have forced a drain.
 if(depthDebt145){depthDebt145=0;ddPublishOriginalDepth145();}
 if(!job145.busy)return;
 if(heldZ148){heldZ148=0;job145=(DdVisionJob145){0};ddVisionPending145=0;++ddVisionCadence148[11];return;}
 unsigned page218=pending218;pending218=0;
 DdVisionJob145 j=job145;job145=(DdVisionJob145){0};ddVisionPending145=0;
 if(j.cancelled||j.key.generation!=gen145){++ddVisionStats145[4];return;}
 void*d=ddVisionLive145(j.key.owner,j.key.texture,j.key.image,j.key.data);
 if(!d){++ddVisionStats145[4];warm145=(DdVisionKey145){0};return;}
 unsigned t=(unsigned)svcGetSystemTick();
 if(page218){
  // Publication follows the same GSP retirement and live owner check as the old encoder.
  owner218=j.key;read218=page218-1;ready218=1;
  ++ddVisionStats145[1];++ddScreen130[0];return;
 }
 ready218=0;
 if(!invalidate(scratch+j.first,j.bytes)||(!ddMonPackRows194(d,(const unsigned char*)scratch,j.width,j.height,j.x,j.y) && !ddPackCopy(d,scratch,j.width,j.height,j.x,j.y,200,120,200,120,4))){
  ++ddVisionStats145[8];++ddCopyFailures;warm145=(DdVisionKey145){0};return;
 }
 ++ddVisionStats145[1];++ddScreen130[0];ddScreen130[3]+=(unsigned)svcGetSystemTick()-t;
}
static int ddVisionDrain145(unsigned reason){
 if(!job145.busy)return 1;
 gxCmdQueue_s*q=&__C3D_Context;
 if(!q->entries){++ddVisionStats145[8];return 0;}
 if(!target){
     // Real C3D_FrameEnd already kicked this exact queue (see required caller hook). Do NOT open a
     // new SDK frame, stop/restart the queue, or erase presentation records just to observe old Z.
     if(!submitted145){++ddVisionStats145[8];return 0;}
     unsigned now=(unsigned)svcGetSystemTick();
     if(!gxCmdQueueWait(q,-1)){++ddVisionStats145[8];return 0;}
     ddScreen130[2]+=(unsigned)svcGetSystemTick()-now;
     ++ddVisionStats145[reason];ddVisionRetire145();return 1;
 }
 if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))
  GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
 unsigned begin=(unsigned)svcGetSystemTick();
 gxCmdQueueRun(q);
 if(!gxCmdQueueWait(q,-1)){++ddVisionStats145[8];return 0;}
 gxCmdQueueStop(q);gxCmdQueueClear(q);ddScreen130[2]+=(unsigned)svcGetSystemTick()-begin;
 ++ddVisionStats145[reason];ddVisionRetire145(); // Don't publish unrelated depth/flare work earlier than the game.
 return 1;
}
static void ddVisionPressure145(void){if(job145.busy)(void)ddVisionDrain145(10);}
extern unsigned ddMonOwnerTag194(const void*);
int ddVisionScreenData194(const void*d){return ddMonOwnerTag194(d)!=0;}
// A held image must not capture or pack any colour, yet Z/flare barriers remain meaningful. The
// no-work path has no other observers; ordinary pending depth uses precisely the accepted C ownership
// and read barriers; if the old immediate barrier has unrelated flare/pressure work, execute it.
static int room(unsigned);
void ddCaptureComplete(void);
static int ddHold148(int canAsync){
 unsigned z=0;for(unsigned i=0;i<Views;++i)z|=!!(depth[i].words||depth[i].pending);
 int flare=ddFlarePending145();
 int deferZ=canAsync&&z&&!flare&&ddVisionAdmit145();
 // Keep precisely the stock GPU command-list split and backing-data visibility even when
 // this monitor is held. The only dropped GX command is this screen's colour texture DMA.
 C3D_FrameSplit(0);
 if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))
  GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
 if(deferZ){
  heldZ148=1;depthDebt145=1;submitted145=0;job145=(DdVisionJob145){scope145,width,height,0,0,0,0,1,0};
  ddVisionPending145=NULL;++ddVisionCadence148[5];
 }else if(z||flare){
  gxCmdQueue_s*q=&__C3D_Context;if(!q->entries){++ddVisionCadence148[7];return 0;}
  // Preserve the original split/flush+retire, but omit the expressly held screen's colour DMA.
  gxCmdQueueRun(q);
  if(!gxCmdQueueWait(q,-1)){++ddVisionCadence148[7];return 0;}
  gxCmdQueueStop(q);gxCmdQueueClear(q);ddCaptureComplete();++ddVisionCadence148[6];
 }else ++ddVisionCadence148[4];
 maskValid=0;++ddTextures.epoch;ddForgetTev70();++ddVisionCadence148[2];return 1;
}
void ddVisionRead145(const void*data){
 if(data&&data==ddVisionPending145)(void)ddVisionDrain145(2); // unexpected same-frame sampler: no stale publication
}
static void ddVisionQueued145(unsigned x,unsigned y,unsigned first,unsigned bytes,unsigned t0){
 submitted145=0;depthDebt145=0;for(unsigned i=0;i<Views;++i)depthDebt145|=!!(depth[i].words||depth[i].pending);
 job145=(DdVisionJob145){scope145,width,height,x,y,first,bytes,1,0};ddVisionPending145=(const void*)scope145.data;
 // Preserve the original epoch timing exactly once; every reference to these dynamic texture bytes checks the pending owner first.
 ++ddTextures.epoch;++ddImmediateCopies;++ddVisionStats145[0];ddScreen130[1]+=(unsigned)svcGetSystemTick()-t0;
 ddForgetTev70();
}

// A140 Z. No pointer into the in-flight data is exported or cached.
extern void ddFlareResolve140(void),ddFlareBarrier140(void);
// The exact stock getters/targets see their original published contents, never stale data.
static int ddDebtObserve145(void){return !depthDebt145 || ddVisionDrain145(11);}
// For this published-frame monitor job ONLY, the legacy A140 consumer can enqueue
// its original numerical threshold and factor without demanding the depth value now.
unsigned ddVisionBool147;
int ddDepthPending140(unsigned view){
    if(view<Views && depthDebt145 && job145.busy && !job145.cancelled &&
       job145.key.generation==gen145 && submitted145 && !target &&
       depth[view].words && depth[view].pending){
        ++ddVisionBool147;return 1;
    }
    if(view<Views&&!ddDebtObserve145())return 0;
    return view<Views && depth[view].words && !target;
}
unsigned ddDepthReady140(unsigned view){
    if(view<Views&&!ddDebtObserve145())return 0xffffff;
    return view<Views && (depth[view].ready&(1u<<8))?depth[view].values[8]:0xffffff;
}
static void ddPublishOriginalDepth145(void){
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
void ddCaptureComplete(void){ddForgetTev70();
    int paid=depthDebt145!=0;ddVisionRetire145();
    if(!paid)ddPublishOriginalDepth145();
    ddFlareResolve140();
}
void ddCaptureExit(void){
    // StopGraphics may end an active frame directly. A submitted copy
    // still owns its linear destination until the queue drains.
    ddVisionCancel145();
    if(__C3D_Context.entries){int done=gxCmdQueueWait(&__C3D_Context,-1);
        if(job145.busy&&!done){for(unsigned i=0;i<Views;++i)if(depth[i].words)depth[i].data=NULL;if(!heldZ148)scratch=NULL;disabled145=1;++ddVisionStats145[9];}
    }else if(job145.busy){for(unsigned i=0;i<Views;++i)if(depth[i].words)depth[i].data=NULL;if(!heldZ148)scratch=NULL;disabled145=1;++ddVisionStats145[9];}
    // A failed shutdown drain can never make a live GPU destination CPU-freeable.
    // On that exceptional path at most this single existing 384000-byte arena is kept until process exit.
    job145=(DdVisionJob145){0};depthDebt145=0;heldZ148=0;

    for(unsigned i=0;i<Views;i++)if(depth[i].data)linearFree(depth[i].data);
    memset(depth,0,sizeof depth);
    if(!disabled145&&mon218[0].data){
        C3D_TexDelete(mon218);C3D_TexDelete(mon218+1);memset(mon218,0,sizeof mon218);
    }
    if(scratch)linearFree(scratch);
    scratch=NULL;target=NULL;
}
void ddDepthReset(void){
    if(depthDebt145&&!ddDebtObserve145())return;
    ddFlareBarrier140();
    // Keep in-flight storage alive even when a course is released.
    for(unsigned i=0;i<Views;i++)depth[i].ready=depth[i].pending=0;
}
unsigned ddDepthRead(unsigned view,unsigned id){
    if(view>=Views||id>=Nodes)return 0xffffff;
    if(!ddDebtObserve145())return 0xffffff;
    Depth *d=&depth[view];
    if(d->words&&!target)ddFence();
    return d->ready&(1u<<id)?d->values[id]:0xffffff;
}
extern unsigned drW238,drH238;
static int room(unsigned needed){
    if(drW238)needed+=2; // reserve one command split and the upscale copy
    const gxCmdQueue_s *q=&__C3D_Context;
    if(job145.busy&&q->entries&&q->numEntries+needed+4>q->maxEntries)(void)ddVisionDrain145(10);
    return q->entries&&q->numEntries+needed+4<=q->maxEntries;
}
// The PAL manager asks only for the first depth word of each 2x2 grab.
// Deduplicate its eleven 8x8 tiles. For scattered samples coalesce to a
// single span rather than spending one GSP queue entry per node.
int ddCanScale238(void){
 return target&&target->frameBuf.colorBuf&&target->frameBuf.depthBuf&&
        target->frameBuf.width==240&&target->frameBuf.height==400&&room(8);
}
static unsigned depthOffset238(unsigned x,unsigned y){
 if(!drW238||x>=width||y>=height)return ddCopyOffset(x,y,width,height);
 // Convert the physical centres back through the original 240-wide tile pitch.
 unsigned px=(2*x+1)*drW238/(2*width),py=(2*y+1)*drH238/(2*height);
 return ddCopyOffset(px,240-drH238+py,400,240);
}
int ddDepthQueue(unsigned view,const short *xy,unsigned active){
    if(view>=Views||!xy||!target||!target->frameBuf.depthBuf)return 0;
    if(!ddDebtObserve145())return 0;
    Depth *d=&depth[view];
    if(d->words)return 0;
    unsigned tile[Nodes],count=0,first=Words,last=0;
    active&=(1u<<Nodes)-1;
    for(unsigned i=0;i<Nodes;i++)if(active&(1u<<i)){
        unsigned pos=depthOffset238(xy[2*i],xy[2*i+1]);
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
                 unsigned ow,unsigned oh,unsigned fmt,int clear,unsigned color,unsigned z){ddAlphaInvalidate199();
    if(!target||!dst||x>=width||y>=height||!w||!h)return 0;
    if(job145.busy&&!ddVisionDrain145(3))return 0;
    if(!room(2))return 0;
    if(clear&&(x||y||w!=width||h!=height))return 0;
    u32 *source=(fmt&16)?target->frameBuf.depthBuf:target->frameBuf.colorBuf;
    if(!source)return 0;
    int approved145=ddVisionIs145(dst,w,h,ow,oh,fmt,clear)&&w<=width-x&&h<=height-y;
    if(approved145&&haveClock148){
        const int due=ddDue148();
        const int grid=(width==608&&height==448&&x==204&&y==164)||
                       (width==640&&height==480&&x==220&&y==180);
        ddMonitorClass218=4;
        // Only after a confirmed sample from this texture owner. Captured
        // after the scene, before HUD. Offscreen work preserves depth publication.
        if(allowAsync148&&grid&&known218&&ddEq145(scope145,warm145)){
            if(!seen218||!visible218||rest218||!due){
                ddMonitorClass218=(!seen218||!visible218)?1:2;
                rest218=0;return ddHold148(1);
            }
            if(ddVisionAdmit145()&&pages218()){
                unsigned t0=(unsigned)svcGetSystemTick();
                unsigned next=read218^1u;
                unsigned row=width==608?16:17,rows=width==608?18:16;
                // Source tiles [11,19), pitch 30. Destination pitch 8.
                // PICA samples row 0 at high V. The top target is rotated.
                float *uv=uv218[next];
                uv[0]=-(120.f*240.f/height)/64.f;
                uv[1]=-(200.f*400.f/width)/256.f;
                uv[2]=(152.f-y*240.f/height)/64.f;
                uv[3]=1.f-(x*400.f/width-row*8.f)/256.f;
                C3D_SyncTextureCopy(source+row*Row+11*Tile,GX_BUFFER_DIM(8*Tile/4,22*Tile/4),
                    mon218[next].data,GX_BUFFER_DIM(8*Tile/4,0),rows*8*Tile*4,GX_TRANSFER_RAW_COPY(1));
                if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))
                    GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
                pending218=next+1;rest218=1;maskValid=0;ddMonitorClass218=3;
                ddVisionQueued145(x,y,0,0,t0);ddCommit148();return 1;
            }
        }
        if(!due)return ddHold148(allowAsync148);
        rest218=0;
        if(!ddEq145(scope145,warm145))reset218();
    }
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
    const int monitor130=w==200&&h==120&&ow==200&&oh==120;
    unsigned start130=monitor130?(unsigned)svcGetSystemTick():0;
    int canAsync148=approved145&&(!haveClock148||allowAsync148);
    int defer145=canAsync148&&ddVisionAdmit145();
    // J194 strict center-only fast path: KEEP original physical stride in the same source
    // and original scratch, retain the full old first/bytes invalidate and job tuple below.
    // The two admitted grids are proven to touch only physical tile columns 11..18.
    // Assumptions cannot escape this live dedicated monitor, exact extent, nonclear color copy.
    if(approved145 && ((width==608 && height==448 && x==204 && y==164 && first==16u*Row && bytes==18u*Row*4u) ||
                        (width==640 && height==480 && x==220 && y==180 && first==17u*Row && bytes==16u*Row*4u))){
        unsigned slot=first+11u*Tile;
        unsigned subdim=GX_BUFFER_DIM((8u*Tile)/4u,((30u-8u)*Tile)/4u);
        unsigned reduced=(bytes/(Row*4u))*(8u*Tile)*4u;
        C3D_SyncTextureCopy(source+slot,subdim,scratch+slot,subdim,reduced,GX_TRANSFER_RAW_COPY(1));
    }else C3D_SyncTextureCopy(source+first,dim,scratch+first,dim,bytes,GX_TRANSFER_RAW_COPY(1));
    if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))
        GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
    if(defer145){ddVisionQueued145(x,y,first,bytes,start130);ddCommit148();return 1;}
    gxCmdQueue_s *q=&__C3D_Context;
    unsigned queue130=monitor130?(unsigned)svcGetSystemTick():0;
    gxCmdQueueRun(q);
    if(!gxCmdQueueWait(q,-1))return 0;
    unsigned done130=monitor130?(unsigned)svcGetSystemTick():0;
    gxCmdQueueStop(q);
    gxCmdQueueClear(q);
    ddCaptureComplete();
    if(!invalidate(scratch+first,bytes))return 0;
    if(!(approved145&&ddMonPackRows194(dst,(const unsigned char*)scratch,width,height,x,y))&&!ddPackCopy(dst,scratch,width,height,x,y,w,h,ow,oh,fmt))return 0;
    if(approved145){ready218=0;warm145=scope145;if(canAsync148)++ddVisionStats145[7];ddCommit148();}
    if(monitor130){++ddScreen130[0];ddScreen130[1]+=queue130-start130;
      ddScreen130[2]+=done130-queue130;ddScreen130[3]+=(unsigned)svcGetSystemTick()-done130;}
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
// Crop 12x19 RGBA8 tiles into the 16-tile pitch of a 128x256 texture.
int ddRearCopy(void *dest,unsigned x,unsigned y){
    ddAlphaInvalidate199();
    if(!target||!dest||!target->frameBuf.colorBuf||target->frameBuf.width!=240||
       target->frameBuf.height!=400||target->frameBuf.colorFmt!=GPU_RB_RGBA8||
       x>144||y>248||((x|y)&7)||!room(2))return 0;
    u32 *src=(u32*)target->frameBuf.colorBuf+(y/8)*Row+(x/8)*Tile;
    C3D_SyncTextureCopy(src,GX_BUFFER_DIM(12*Tile/4,18*Tile/4),
        dest,GX_BUFFER_DIM(12*Tile/4,4*Tile/4),12*19*Tile*4,GX_TRANSFER_RAW_COPY(1));
    return 1;
}
int ddSnapshot(void *dest){ddAlphaInvalidate199();
    extern int ddLowerUI,ddM1Pass;
    extern C3D_RenderTarget *ddLowerTarget224(void);
    const int useLower=ddLowerUI&&ddM1Pass;
    C3D_RenderTarget *src224=useLower?ddLowerTarget224():target;
    if(drW238&&!useLower){
        if(!src224||!dest||!src224->frameBuf.colorBuf||!src224->frameBuf.depthBuf||!room(0))return 0;
        unsigned across=(drH238+7)/8,rows=(drW238+7)/8;
        // GX raw copy walks rows of complete 8x8 RGBA8 tiles. Pitches
        // remain 30 tiles in the framebuffer and 32 in the snapshot.
        C3D_SyncTextureCopy(src224->frameBuf.colorBuf,GX_BUFFER_DIM(across*16,(30-across)*16),
          dest,GX_BUFFER_DIM(across*16,(32-across)*16),across*rows*256,GX_TRANSFER_RAW_COPY(1));
        return 1;
    }
    if(!src224||!dest||!src224->frameBuf.colorBuf||!src224->frameBuf.depthBuf||!room(2))return 0;
    C3D_SyncTextureCopy(src224->frameBuf.colorBuf,GX_BUFFER_DIM(Row/4,0),
        dest,GX_BUFFER_DIM(Row/4,32),(useLower?40*Row:Words)*4,GX_TRANSFER_RAW_COPY(1));
    return 1;
}

/* Only immutable source-owned Rainbow opaque road. Dedicated offscreen ID target.
   No access to main target RGB/Z. Any failed begin/copy is restored before fallback. */
static C3D_RenderTarget*rbIdTarget149;static u32*rbIdRead149;static int rbIdLive149,rbIdUnsafe149;
int ddRBIdBegin149(void){ddAlphaInvalidate199();
 if(!target||rbIdLive149||rbIdUnsafe149||job145.busy||depthDebt145||ddFlarePending145()||target->frameBuf.width!=240||target->frameBuf.height!=400||!room(5))return 0;
 for(unsigned i=0;i<Views;i++)if(depth[i].words||depth[i].pending)return 0;
 const C3D_FrameBuf*fb=&target->frameBuf;if(!fb->colorBuf||!fb->depthBuf||fb->colorMask!=15||fb->depthMask!=3||fb->colorFmt!=GPU_RB_RGBA8||fb->depthFmt!=GPU_RB_DEPTH24_STENCIL8)return 0;
 /* Same certificate/ABI as coverage149: only replace the known live main framebuffer. */
 if(memcmp((const u8*)(const void*)&__C3D_Context+472,fb,sizeof(*fb)))return 0;
 if(!rbIdRead149)rbIdRead149=linearAlloc(240*400*4);if(!rbIdRead149)return 0;
 if(!rbIdTarget149)rbIdTarget149=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);if(!rbIdTarget149)return 0;
 if(!C3D_FrameDrawOn(rbIdTarget149))return 0;
 C3D_FrameSplit(0);C3D_RenderTargetClear(rbIdTarget149,C3D_CLEAR_ALL,0,0xffffff);rbIdLive149=1;return 1;
}
u32*ddRBIdEnd149(void (*prepare166)(void)){
 if(!rbIdLive149)return NULL;rbIdLive149=0;rbIdUnsafe149=1;u32*ret=NULL;
 if(room(3)){C3D_FrameSplit(0);u32 dim=GX_BUFFER_DIM(Row/4,0);
 C3D_SyncTextureCopy(rbIdTarget149->frameBuf.colorBuf,dim,rbIdRead149,dim,240*400*4,GX_TRANSFER_RAW_COPY(1));
 if(R_FAILED(svcStoreProcessDataCache(CUR_PROCESS_HANDLE,__ctru_linear_heap,__ctru_linear_heap_size)))GSPGPU_FlushDataCache((void*)__ctru_linear_heap,__ctru_linear_heap_size);
 gxCmdQueue_s*q=&__C3D_Context;gxCmdQueueRun(q);if(prepare166)prepare166();if(gxCmdQueueWait(q,-1)){gxCmdQueueStop(q);gxCmdQueueClear(q);rbIdUnsafe149=0;if(invalidate(rbIdRead149,240*400*4))ret=rbIdRead149;}}
 if(!C3D_FrameDrawOn(target))return NULL;return ret;
}
int ddRBIdFree149(void){if(rbIdLive149||rbIdUnsafe149)return 0;if(rbIdTarget149){C3D_RenderTargetDelete(rbIdTarget149);rbIdTarget149=NULL;}if(rbIdRead149){linearFree(rbIdRead149);rbIdRead149=NULL;}return 1;}
