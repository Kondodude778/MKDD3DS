// DD_J286
// This unit owns Dolphin VI state. The 3DS backend supplies VBlank events,
// kernel waits and the Citro3D queue. Callback code runs outside the wait lock.
struct _GXRenderModeObj;
#include <dolphin/os.h>
#include <dolphin/vi.h>
#include <dolphin/gx.h>

_Static_assert(__builtin_offsetof(GXRenderModeObj,fbWidth)==4,"VI mode enum ABI");
_Static_assert(__builtin_offsetof(GXRenderModeObj,xFBmode)==20,"XFB mode ABI");
_Static_assert(sizeof(GXRenderModeObj)==60,"GX render mode size");
extern int ddStartVI(void);
extern void ddSampleInput(void);
extern void ddWaitVI(u32);
extern int ddStartFrame(u32,u32,u32);
extern void ddFinishFrame(int);
extern void ddFence(void);
extern void ddSignalVI(void);

#define MODE480(FILTER) {VI_TVMODE_NTSC_INT,640,480,480,40,0,640,480,VI_XFBMODE_DF,0,0, \
    {{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6},{6,6}},FILTER}
#define FILTER_DF {8,8,10,12,10,8,8}
#define FILTER_RAW {0,0,21,22,21,0,0}
GXRenderModeObj GXNtsc480Int=MODE480(FILTER_RAW);
GXRenderModeObj GXNtsc480IntDf=MODE480(FILTER_DF);

static volatile u32 retraces;
static GXRenderModeObj mode=MODE480(FILTER_DF);
static VIRetraceCallback pre,post;
static void *pending,*latched,*displayed;
static int black=1,showBlack=1,started,phase;
static GXDrawDoneCallback completed;
static u32 clearColor=0xff,clearDepth=0xffffff;
static _Atomic int openFrame;
static volatile int abandon;
static _Atomic u32 submitted,finished;
static u16 copyHeight=480;
typedef struct {void *base,*read,*write;u32 size;} Fifo;
_Static_assert(sizeof(Fifo)<=sizeof(GXFifoObj),"FIFO object size");
static GXFifoObj primary __attribute__((aligned(32)));

void VIInit(void){
    if(!started){
        started=ddStartVI();
        if(!started)OSPanic(__FILE__,__LINE__,"Cannot start video clock");
    }
}
void VIConfigure(const GXRenderModeObj *rm){
    if(!rm||!rm->fbWidth||!rm->efbHeight)return;
    int enabled=OSDisableInterrupts();
    if(mode.viTVmode!=rm->viTVmode)phase=0;
    mode=*rm;
    copyHeight=mode.efbHeight;
    OSRestoreInterrupts(enabled);
}
u32 VIGetRetraceCount(void){return __atomic_load_n(&retraces,__ATOMIC_ACQUIRE);}
u32 VIGetTvFormat(void){
    int enabled=OSDisableInterrupts();
    u32 fmt=(u32)mode.viTVmode>>2;
    OSRestoreInterrupts(enabled);
    return fmt;
}
u32 VIGetNextField(void){return mode.field_rendering?((VIGetRetraceCount()+1)&1):0;}
void VIWaitForRetrace(void){ddWaitVI(VIGetRetraceCount());}
void VISetNextFrameBuffer(void *p){__atomic_store_n(&pending,p,__ATOMIC_RELEASE);}
void *VIGetNextFrameBuffer(void){return __atomic_load_n(&pending,__ATOMIC_ACQUIRE);}
void *VIGetCurrentFrameBuffer(void){return __atomic_load_n(&displayed,__ATOMIC_ACQUIRE);}
void VISetBlack(BOOL b){__atomic_store_n(&black,!!b,__ATOMIC_RELEASE);}
void VIFlush(void){
    int enabled=OSDisableInterrupts();
    latched=VIGetNextFrameBuffer();
    showBlack=__atomic_load_n(&black,__ATOMIC_ACQUIRE);
    OSRestoreInterrupts(enabled);
}
VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback cb){
    return __atomic_exchange_n(&pre,cb,__ATOMIC_ACQ_REL);
}
VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback cb){
    return __atomic_exchange_n(&post,cb,__ATOMIC_ACQ_REL);
}
void ddRetrace(void){
    extern unsigned vi286;
    __atomic_store_n(&vi286,3,__ATOMIC_RELAXED);
    extern int homeParked;extern void ddHomeWaitVI(void);
    int enabled=OSDisableInterrupts();
    if(__atomic_load_n(&homeParked,__ATOMIC_RELAXED)){
        OSRestoreInterrupts(enabled);ddHomeWaitVI();return;
    }
    // HID/shared-memory sampling now falls under the same existing IRQ
    // lease. No new foreground mutex, alarm, kernel wait or queue operation.
    __atomic_store_n(&vi286,4,__ATOMIC_RELAXED);ddSampleInput();
    // PAL50 consumes five of every six physical 60 Hz ticks. EURGB60
    // and NTSC receive one tick per display refresh.
    if(((u32)mode.viTVmode>>2)==VI_PAL&&++phase==6){
        phase=0;OSRestoreInterrupts(enabled);return;
    }
    u32 n=VIGetRetraceCount()+1;
    __atomic_store_n(&retraces,n,__ATOMIC_RELEASE);
    VIRetraceCallback cb=__atomic_load_n(&pre,__ATOMIC_ACQUIRE);
    __atomic_store_n(&vi286,5,__ATOMIC_RELAXED);if(cb)cb(n);
    __atomic_store_n(&displayed,latched,__ATOMIC_RELEASE);
    cb=__atomic_load_n(&post,__ATOMIC_ACQUIRE);
    __atomic_store_n(&vi286,6,__ATOMIC_RELAXED);if(cb)cb(n);
    OSRestoreInterrupts(enabled);
    __atomic_store_n(&vi286,7,__ATOMIC_RELAXED);ddSignalVI();
}

void GXInitFifoBase(GXFifoObj *f,void *base,u32 size){
    if(!f)return;
    Fifo value={base,base,base,size};
    __builtin_memset(f,0,sizeof *f);
    __builtin_memcpy(f,&value,sizeof value);
}
void GXInitFifoPtrs(GXFifoObj *f,void *rd,void *wr){
    Fifo value;
    __builtin_memcpy(&value,f,sizeof value);
    value.read=rd;value.write=wr;
    __builtin_memcpy(f,&value,sizeof value);
}
void GXGetFifoPtrs(GXFifoObj *f,void **rd,void **wr){
    Fifo value;
    __builtin_memcpy(&value,f,sizeof value);
    if(rd)*rd=value.read;
    if(wr)*wr=value.write;
}
GXFifoObj *GXInit(void *base,u32 size){
    if(!base||!size)return NULL;
    GXInitFifoBase(&primary,base,size);
    return &primary;
}
void GXSaveCPUFifo(GXFifoObj *fifo){if(fifo)*fifo=primary;}
void GXGetGPStatus(GXBool *hi,GXBool *lo,GXBool *readIdle,GXBool *cmdIdle,GXBool *brk){
    if(hi)*hi=0;
    if(lo)*lo=1;
    if(readIdle)*readIdle=submitted==finished;
    if(cmdIdle)*cmdIdle=!openFrame&&submitted==finished;
    if(brk)*brk=__atomic_load_n(&abandon,__ATOMIC_RELAXED)!=0;
}
GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback cb){
    return __atomic_exchange_n(&completed,cb,__ATOMIC_ACQ_REL);
}
void GXFlush(void){__atomic_thread_fence(__ATOMIC_RELEASE);}
void GXPixModeSync(void){__atomic_thread_fence(__ATOMIC_SEQ_CST);}
void GXDrawDone(void){
    if(submitted!=finished){
        ddFence();
        finished=submitted;
    }
}
void GXSetDrawDone(void){
    GXDrawDone();
    GXDrawDoneCallback cb=__atomic_load_n(&completed,__ATOMIC_ACQUIRE);
    if(cb)cb();
}
void GXAbortFrame(void){__atomic_store_n(&abandon,1,__ATOMIC_RELEASE);}
void GXSetCopyClear(GXColor c,u32 z){
    clearColor=((u32)c.r<<24)|((u32)c.g<<16)|((u32)c.b<<8)|c.a;
    clearDepth=z&0xffffff;
}
void GXSetDispCopySrc(u16 x,u16 y,u16 w,u16 h){copyHeight=h;}
f32 GXGetYScaleFactor(u16 h,u16 out){return h?(float)out/h:1.f;}
u16 GXGetNumXfbLines(u16 h,f32 scale){
    float lines=h*scale;
    return lines<=0?0:lines>=65535?65535:(u16)(lines+.5f);
}
u32 GXSetDispCopyYScale(f32 scale){return GXGetNumXfbLines(copyHeight,scale);}
static void beginDisplay(u32 color,u32 z){
    if(openFrame)OSPanic(__FILE__,__LINE__,"Nested display frame");
    __atomic_store_n(&abandon,0,__ATOMIC_RELEASE);
    openFrame=ddStartFrame(color,z,((u32)mode.fbWidth<<16)|mode.efbHeight);
    if(!openFrame)OSPanic(__FILE__,__LINE__,"Citro3D frame begin failed");
    finished=submitted;
}
void ddBeginDisplay(void){beginDisplay(clearColor,clearDepth);}
void ddBeginDisplayColor(GXColor c){
    beginDisplay(((u32)c.r<<24)|((u32)c.g<<16)|((u32)c.b<<8)|c.a,0xffffff);
}
void ddEndDisplay(void){
    if(!openFrame)return;
    int enabled=OSDisableInterrupts();
    int hide=showBlack||__atomic_load_n(&abandon,__ATOMIC_ACQUIRE);
    OSRestoreInterrupts(enabled);
    ddFinishFrame(hide);
    openFrame=0;
    submitted++;
}

// The top target is already transferred by Citro3D. JUT's XFB pointers
// identify the buffers in its swap chain. Track presentation serials here;
// CPU access to the original YUV buffers requires a separate readback path.
typedef struct {void *xfb;u32 serial;u16 width,height;int clear;} Copy;
static Copy copies[3];
static unsigned nextCopy;
static u16 copyWidth=640,rows=480;
void GXSetDispCopyDst(u16 width,u16 height){copyWidth=width;rows=height;}
void GXCopyDisp(void *dest,GXBool clear){
    if(!dest)return;
    int enabled=OSDisableInterrupts();
    unsigned i=0;
    while(i<3&&copies[i].xfb!=dest)i++;
    if(i==3)i=nextCopy++%3;
    copies[i]=(Copy){dest,submitted,copyWidth,rows,!!clear};
    OSRestoreInterrupts(enabled);
}
u32 ddDisplaySerial(void *dest){
    int enabled=OSDisableInterrupts();
    u32 serial=0;
    for(unsigned i=0;i<3;i++)if(copies[i].xfb==dest)serial=copies[i].serial;
    OSRestoreInterrupts(enabled);
    return serial;
}

void ddCopyClearValues(unsigned *color,unsigned *z){
    *color=clearColor;*z=clearDepth;
}

// The backend writes RGBA8 and transfers RGB8 directly to the LCD. Keep
// the GX copy settings for diagnostics. There is no interlaced XFB filter,
// reduced-color dither or display gamma LUT in this transfer path.
typedef struct {
    GXGamma gamma;
    GXFBClamp clamp;
    GXBool dither,aa,vertical;
    u8 samples[12][2],filter[7];
} DisplayConfig;
static volatile DisplayConfig displayConfig;
void GXSetCopyFilter(GXBool aa,u8 samples[12][2],GXBool vertical,u8 filter[7]){
    displayConfig.aa=aa;
    displayConfig.vertical=vertical;
    if(aa&&samples)for(int i=0;i<12;i++)for(int j=0;j<2;j++)displayConfig.samples[i][j]=samples[i][j];
    if(vertical&&filter)for(int i=0;i<7;i++)displayConfig.filter[i]=filter[i];
}
void GXSetDither(GXBool on){displayConfig.dither=on;}
void GXSetCopyClamp(GXFBClamp clamp){displayConfig.clamp=clamp;}
void GXSetDispCopyGamma(GXGamma value){displayConfig.gamma=value;}
// Vertex streams are immutable until the C3D frame fence.
void GXInvalidateVtxCache(void){__atomic_thread_fence(__ATOMIC_ACQ_REL);}
void GXReadXfRasMetric(u32 *in,u32 *out,u32 *busy,u32 *clock){
    // Queue progress for JFWDisplay's hang diagnostic, not hardware XF ticks.
    if(in)*in=submitted;
    if(out)*out=finished;
    if(busy)*busy=submitted-finished;
    if(clock)*clock=OSGetTick();
}
