#include <citro3d.h>
#include "direct.h"
#include "texture.h"
#include "direct_shader.h"

#define OUTPUT_FLAGS (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
enum { VERTICES=32768 };
extern void ddShimmerExit(void);
extern void ddReleaseMeshes(void);
extern void ddPicaSize(unsigned long);
extern bool ddPicaBegin(shaderProgram_s *,DDVertex *,unsigned);
extern unsigned long VIGetRetraceCount(void);
extern void ddRetrace(void);
extern void ddStopInput(void);
extern void ddRecordClear(unsigned,unsigned);
extern void ddCaptureBegin(C3D_RenderTarget *,unsigned);
extern void ddCaptureEnd(void),ddCaptureComplete(void),ddCaptureExit(void);
static Thread clockThread;
static LightLock tickLock=1;
static CondVar tickReady;
static int stopping;
static C3D_RenderTarget *top;
static DVLB_s *shader;
static shaderProgram_s program;
static DDVertex *vertices;
static int active,graphics,installed;
static void videoClock(void *arg){
    (void)arg;
    while(!__atomic_load_n(&stopping,__ATOMIC_ACQUIRE)){
        gspWaitForVBlank();
        if(!__atomic_load_n(&stopping,__ATOMIC_ACQUIRE))ddRetrace();
    }
}
int ddStartVI(void){
    if(!graphics)return 0;
    if(!clockThread)clockThread=threadCreate(videoClock,NULL,0x10000,0x28,-2,false);
    return clockThread!=NULL;
}
void ddSignalVI(void){
    LightLock_Lock(&tickLock);
    CondVar_Broadcast(&tickReady);
    LightLock_Unlock(&tickLock);
}
void ddWaitVI(unsigned long old){
    LightLock_Lock(&tickLock);
    while(VIGetRetraceCount()==old&&!__atomic_load_n(&stopping,__ATOMIC_ACQUIRE))
        CondVar_Wait(&tickReady,&tickLock);
    LightLock_Unlock(&tickLock);
}
// ResetAgent calls this after blacking the screen and fencing the GPU.
// A 3DSX cannot reset the console. Return through the normal app teardown.
static int exitRequested;
static aptHookCookie timingHook;
static int hookInstalled;
extern void ddResetClock(void);
static void resetOnWake(APT_HookType type,void *unused){
    (void)unused;
    if(type==APTHOOK_ONRESTORE||type==APTHOOK_ONWAKEUP)ddResetClock();
}
void OSResetSystem(int reset,unsigned long code,int forceMenu){
    (void)reset;(void)code;(void)forceMenu;
    __atomic_store_n(&exitRequested,1,__ATOMIC_RELEASE);
}
int ddAppLoop(void){return !__atomic_load_n(&exitRequested,__ATOMIC_ACQUIRE)&&aptMainLoop();}
void ddStopGraphics(void){
    if(hookInstalled){aptUnhook(&timingHook);hookInstalled=0;}
    __atomic_store_n(&stopping,1,__ATOMIC_RELEASE);
    ddSignalVI();
    if(clockThread){
        threadJoin(clockThread,U64_MAX);
        threadFree(clockThread);clockThread=NULL;
    }
    ddStopInput();
    ddBind(NULL,NULL,0);
    if(graphics&&!active&&top)active=C3D_FrameBegin(0);
    if(active){C3D_FrameEnd(0);active=0;}
    if(graphics){
        ddCaptureExit();
        ddShimmerExit();
        ddReleaseMeshes();
        ddTextureExit();
        if(top)C3D_RenderTargetDelete(top);
        if(installed)shaderProgramFree(&program);
        if(shader)DVLB_Free(shader);
        C3D_Fini();
    }
    if(vertices)linearFree(vertices);
    top=NULL;shader=NULL;vertices=NULL;installed=graphics=0;
    gfxExit();
}
int ddStartGraphics(void){
    gfxInitDefault();
    gfxSet3D(false);
    stopping=0;
    // Luigi Circuit intro exceeds 90% of 512 KiB before the grid shot.
    graphics=C3D_Init(0x180000);
    if(!graphics)goto fail;
    shader=DVLB_ParseFile((u32 *)directShader,sizeof directShader);
    if(!shader||!shader->numDVLE)goto fail;
    if(R_FAILED(shaderProgramInit(&program)))goto fail;
    installed=1;
    if(R_FAILED(shaderProgramSetVsh(&program,&shader->DVLE[0])))goto fail;
    top=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    vertices=linearAlloc(VERTICES*sizeof *vertices);
    if(!top||!vertices)goto fail;
    C3D_RenderTargetSetOutput(top,GFX_TOP,GFX_LEFT,OUTPUT_FLAGS);
    aptHook(&timingHook,resetOnWake,NULL);hookInstalled=1;
    return 1;
fail:
    ddStopGraphics();
    return 0;
}
// FrameBegin(0) waits for the previous GPU queue, without a second VI wait.
// Reserve this begin for the next frame if GXDrawDone asks for the fence first.
void ddFence(void){
    if(!active&&graphics){active=C3D_FrameBegin(0);if(active)ddCaptureComplete();}
}
int ddStartFrame(unsigned long color,unsigned long z,unsigned long dimensions){
    ddFence();
    if(!active||!dimensions)return 0;
    C3D_RenderTargetClear(top,C3D_CLEAR_ALL,color,z);
    ddReleaseMeshes();
    ddPicaSize(dimensions);
    if(!C3D_FrameDrawOn(top)||!ddPicaBegin(&program,vertices,VERTICES))return 0;
    ddCaptureBegin(top,dimensions);
    ddRecordClear(color,z);
    return 1;
}
void ddFinishFrame(int hide){
    ddCaptureEnd();
    ddBind(NULL,NULL,0);
    if(!active)return;
    if(hide){
        C3D_FrameSplit(0);
        C3D_RenderTargetClear(top,C3D_CLEAR_COLOR,0xff,0);
    }
    C3D_FrameEnd(0);
    active=0;
}
