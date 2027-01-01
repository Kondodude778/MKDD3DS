// DD_J309
// DD_J308
// DD_J286
// DD_J284
// DD_J278
// DD_J277
// DD_J276
// DD_J275
// J212 instrumentation
// ABlog184
extern int ddWorkerTraceArmed;extern void ddWorkerTraceEnd(unsigned long long,int,unsigned);
#include <citro3d.h>
#include "direct.h"
#include "texture.h"
#include "direct_shader.h"
// J66 only. Keep early diagnostics independent of game/DVD and save services.
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <stdlib.h>
#define HWLOG "sdmc:/3ds/mkdd-j66/joint66.log"
#define HWROOT "sdmc:/3ds/mkdd/assets/disc-original/"
extern u32 __ctru_heap_size,__ctru_linear_heap_size;
extern unsigned char *ddHWMain,*ddHWAux;
static int hwScreen,hwLogReady;
static unsigned hwFrame,hwVisible;
static PrintConsole hwConsole;
__attribute__((noinline)) void ddHWMark(const char *stage){
    if(hwScreen){
        printf("%s\n",stage);
        fflush(stdout);
        GSPGPU_FlushDataCache(hwConsole.frameBuffer,320*240*2);
    }
}
static void hwClear(void){
    consoleClear();
    GSPGPU_FlushDataCache(hwConsole.frameBuffer,320*240*2);
}
static int hwRead(const char *path,long bytes,const char *magic,size_t n){
    unsigned char h[16];
    FILE *f=fopen(path,"rb");
    if(!f)return 0;
    int ok=fread(h,1,n,f)==n && !memcmp(h,magic,n) && !fseek(f,0,SEEK_END) && ftell(f)==bytes;
    fclose(f);
    return ok;
}
static int hwStop(const char *what){
    // Only a fatal preflight or graphics failure needs a text console.
    if(!hwScreen)hwScreen=consoleInit(GFX_BOTTOM,&hwConsole)!=NULL;
    ddHWMark(what);
    if(!hwScreen)return 0;
    if(!hwLogReady)printf("SD log unavailable\n");
    printf("B to exit (auto in 8s)\n");
    fflush(stdout);
    GSPGPU_FlushDataCache(hwConsole.frameBuffer,320*240*2);
    for(int i=0;i<480&&aptMainLoop();++i){
        hidScanInput();if(hidKeysHeld()&KEY_B)break;
        gspWaitForVBlank();
    }
    return 0;
}
// DD_PAK307. Never retain pointers into the DVD or menu heaps.
// Only uninitialized storage remains in the executable. Publish atomically
// at boot, before any of the texture consumers or worker threads start.
const unsigned char *ddAssets307[61];
const unsigned char *ddCityPage308;
unsigned ddRound309;
static unsigned char storage307[4726368] __attribute__((aligned(32)));
static __attribute__((noinline)) int ddLoad307(void){
    if(ddAssets307[0])return 1;
    FILE *file=fopen("sdmc:/3ds/mkdd/assets/textures.pak","rb");
    if(!file)return 0;
    const unsigned offsets[61]={0,131072,196608,262144,327680,393216,458752,524288,589824,655360,720896,851968,983040,1114112,1179648,1245184,1310720,1441792,1572864,1703936,1835008,1837760,1870560,1903360,1936160,1968960,2001760,2034560,2067360,2100160,2132960,2165760,2198560,2231360,2264160,2296960,2329760,2362560,2395360,2428160,2460960,2493760,2526560,2542976,2624928,2667200,2709472,2714912,2715232,2716576,2738336,2738656,2740000,2740256,2741536,2746912,2768672,2855968,2861344,2863392,4027328};
    unsigned header[8];
    int ok=fread(header,1,32,file)==32 && !memcmp(header,"MKDDTEX1",8)
        && ((header[2]==61 && header[3]==4027344 && header[4]==0x66ed59cau) ||
            (header[2]==62 && header[3]==sizeof storage307 && (header[4]==0xc0a78d13u || header[4]==0x139ab938u)))
        && !(header[5]|header[6]|header[7])
        && fread(storage307,1,header[3],file)==header[3]
        && fgetc(file)==EOF && !ferror(file);
    fclose(file);
    if(!ok)return 0;
    unsigned check=2166136261u;
    for(unsigned i=0;i<header[3];i++)check=(check^storage307[i])*16777619u;
    if(check!=header[4])return 0;
    if(header[2]==62){
        ddCityPage308=storage307+4027360;
        ddRound309=check==0x139ab938u;
    }
    for(unsigned i=0;i<61;i++)ddAssets307[i]=storage307+offsets[i];
    return 1;
}

static int hwPreflight(void){
    // Normal startup keeps the lower LCD in graphics mode.
    hwScreen=0;
    ddHWMark("J66 02 display");
    char line[48];
    snprintf(line,sizeof line,"Heap %lu / linear %lu KiB",(unsigned long)(__ctru_heap_size>>10),(unsigned long)(__ctru_linear_heap_size>>10));
    ddHWMark(line);
    ddHWMark("03 /3ds/mkdd/assets");
    if(!hwRead(HWROOT "sys/boot.bin",1088,"GM4P01",6))return hwStop("Check sys/boot.bin (PAL)");
    if(!hwRead(HWROOT "sys/fst.bin",9347,"\1\0\0\0",4))return hwStop("Check sys/fst.bin");
    if(!hwRead(HWROOT "MRAM.arc",6966784,"RARC",4))return hwStop("Check MRAM.arc");
    if(!hwRead(HWROOT "ARAM.arc",5624928,"RARC",4))return hwStop("Check ARAM.arc");
    ddHWMark("04 reserve 24 + 16 MiB");
    if(__ctru_heap_size<44u*1024*1024)return hwStop("Insufficient application heap");
    ddHWMain=memalign(32,24u<<20);
    ddHWAux=memalign(32,16u<<20);
    if(!ddHWMain||!ddHWAux)return hwStop("Out of memory");
    memset(ddHWMain,0,24u<<20);
    memset(ddHWAux,0,16u<<20);
    ddLoad307();
    ddHWMark("05 buffers ready. B exits for 2s");
    for(int i=0;i<120;i++){
        if(!aptMainLoop())return 0;
        hidScanInput();
        if(hidKeysHeld()&KEY_B){ddHWMark("Cancelled");return 0;}
        gspWaitForVBlank();
    }
    return 1;
}
static void hwProgress(int hide){
    if(hwFrame>=360)return;
    ++hwFrame;
    if(hwFrame==1)ddHWMark("20 first frame submitted");
    if(!hide&&!hwVisible){hwVisible=hwFrame;ddHWMark("21 first VI unblank submitted");}
    if(hwFrame==60)ddHWMark("22 submitted 60");
    if(hwFrame==360){ddHWMark(hwVisible?"23 submitted 360":"23 submitted 360 still hidden");if(hwVisible&&hwScreen)hwClear();}
}


#define OUTPUT_FLAGS (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
enum { VERTICES=32768 };
extern void ddShimmerExit(void),ddFogExit(void),ddShadowOverlayExit(void);
extern void ddFenceCourse157(int);extern void ddEyeNew159(void),ddEyeAll159(void);extern void ddReleaseMeshes(void);extern void ddInputReap155(int);
extern void ddPicaSize(unsigned long);
extern void ddPicaResident(shaderProgram_s *);
extern void ddPair8Page(int);
extern bool ddPicaBegin(shaderProgram_s *,DDVertex *,unsigned);
extern unsigned long VIGetRetraceCount(void);
extern void ddRetrace(void);
extern void ddStopInput(void);
extern void ddRecordClear(unsigned,unsigned);
extern void ddCaptureBegin(C3D_RenderTarget *,unsigned);
extern void ddCaptureEnd(void),ddCaptureComplete(void),ddCaptureExit(void);
// Same linked libctru/Citro3D queue view already used by native/capture.c.
// Read counters only. Never edit a live queue, free a live target, or signal success on timeout.
extern gxCmdQueue_s __C3D_Context;
static unsigned hwKick,hwRetired,hwSlow;
static void hwQueueStatus(void){
    volatile gxCmdQueue_s *q=&__C3D_Context;
    const unsigned total=q->numEntries,cur=q->curEntry,last=q->lastEntry;
    char line[39],ops[13];
    unsigned n=0;
    if(q->entries&&total<=q->maxEntries) {
        for(;n<total&&n<12;n++){
            unsigned id=q->entries[n].type;
            ops[n]=id<6?"DCFTXR"[id]:'?';
        }
    }
    ops[n]=0;
    snprintf(line,sizeof line,"Q %u done %u sent %u/%u",hwKick,last,cur,total);
    ddHWMark(line);
    snprintf(line,sizeof line,"ops %s F=fill C=cmd T=copy",ops);
    ddHWMark(line);
}
static unsigned sleeps140;
static void hwWaitQueue(void){
    sleeps140=0;
    // The libctru wait with zero timeout only tests completion. Yield when
    // pending, without competing with the VI worker for a GSP notification.
    if(gxCmdQueueWait(&__C3D_Context,0))return;
    const u64 start=svcGetSystemTick();
    int reported=0;
    while(!gxCmdQueueWait(&__C3D_Context,0)){
        if(!reported&&svcGetSystemTick()-start>=SYSCLOCK_ARM11/2){
            reported=1;
            if(hwSlow++<3)hwQueueStatus();
        }
        ++sleeps140;
        svcSleepThread(100000);
    }
    if(reported&&hwSlow<=3)ddHWMark("Q recovered");
}
static void hwPostKick(void){
    ++hwKick;
    if(hwKick<=5){
        char line[32];
        snprintf(line,sizeof line,"Q %u submitted",hwKick);
        ddHWMark(line);
    }
}
static void hwPostWait(void){
    if(hwKick&&hwRetired!=hwKick){
        hwRetired=hwKick;
        if(hwKick<=5){
            char line[32];
            snprintf(line,sizeof line,"Q %u complete",hwKick);
            ddHWMark(line);
        }
    }
}

static Thread clockThread;
static LightLock tickLock=1;
static CondVar tickReady;
static int stopping;
static C3D_RenderTarget *top,*lower;
C3D_RenderTarget *ddLowerTarget224(void){return lower;}
static DVLB_s *shader;
static shaderProgram_s program;
static DDVertex *vertices;
static int active,graphics,installed;
int ddLowerUI;
extern unsigned ddGPU186[2][11], ddPicaDrawSerial;
static unsigned lowerBase186;
extern void ddLCDFlush(void);
extern void ddLCDProjection(int);
// A full-size target persists across FrameBegin. Keep transferring it on
// every display frame, just like J210 mode 1. A second user (pause, wipe,
// result) makes the composited image ineligible for the following frame.
static struct {
 unsigned valid,pending,z,used,kind,permit,tick,signature,age,inside;
} lcd211;
static void clear211(void){
 if(lcd211.pending){
  C3D_RenderTargetClear(lower,C3D_CLEAR_ALL,0xff,lcd211.z);
  lcd211.pending=0;
 }
}
void ddInvalidate211(void){lcd211.valid=0;lcd211.permit=0;}
int ddSetLCD(int mode){
    if(!active||!lower)return 0;
    if(mode==ddLowerUI)return 1;
    ddLCDFlush();
    if(mode){
        if(!lcd211.inside)ddInvalidate211();
        clear211();
        lcd211.used=1;
    }
    if(!C3D_FrameDrawOn(mode?lower:top))return 0;
    if(ddLowerUI)ddGPU186[1][0]+=ddPicaDrawSerial-lowerBase186;
    if(mode)lowerBase186=ddPicaDrawSerial;
    ddLowerUI=mode;
    ddLCDProjection(mode);
    return 1;
}
// Refresh on every new simulation tick. Only exact duplicate ticks may be reused.
int ddBeginHud211(unsigned tick,unsigned signature,int stable){
 if(!active||!lower||ddLowerUI)return 0;
 if(stable && lcd211.pending && !lcd211.used && lcd211.age<3 &&
    tick==lcd211.tick && signature==lcd211.signature){
    lcd211.pending=0;lcd211.used=1;lcd211.kind=2;lcd211.age++;
    lcd211.valid=1;
    return 0;
 }
 lcd211.permit=stable&&!lcd211.used;
 lcd211.inside=1;
 int ok=ddSetLCD(1);
 lcd211.inside=0;
 if(!ok){ddInvalidate211();return 0;}
 lcd211.kind=1;lcd211.tick=tick;lcd211.signature=signature;lcd211.age=0;
 return 1;
}
void ddEndHud211(void){
 if(ddLowerUI&&ddSetLCD(0)&&lcd211.permit)lcd211.valid=1;
 else ddInvalidate211();
 lcd211.permit=0;
}
// SELECT MODE M4bar: GX IA4 silhouette, I4 light, two BRK endpoints.
// DD_ROUND249. Screen-space round joins fitted to the original IA4 stroke.
// The top edge meets x + .52*y = 74.5. Use an ellipse to account for scaling.
static inline float inset249(float y,float ry,float rx){
    float t=y/ry, f=1.f-t*t;
    return rx*(1.f-__builtin_sqrtf(f>0.f?f:0.f));
}
static inline unsigned char soften249(unsigned char q,float edge){
    if(edge>=.5f)return q;
    if(edge<=-.5f)return q&15;
    return (unsigned char)(((int)((q>>4)*(edge+.5f)+.5f)<<4)|(q&15));
}
static inline unsigned char bend249(unsigned char q,float x,float y){
    if(y<26.f&&x>54.f){
        // Tangent to the flat top at y=6 and the sloped outer edge at y=26.
        q=soften249(q,62.7f-inset249(y-19.f,13.f,9.f)-x);
    }
    return q;
}
// Generated from preview261/render.py. 1/7 VBlank timeline, 16 coverage samples.
// Each row references shared reveal, erase and single-crest schedules.
struct Step261 {unsigned short xy,open,close,light;};
struct Light261 {unsigned short i,f;};
#include "tables/loading_sweep.inc"
#line 7583
// DD_SWEEP261. 420 Hz phase grid. Only elapsed time advances the sweep.
// On a 60Hz display seven loops span exactly 442 refreshes.
enum { BW190=448, BH190=36, ZDraw261=220, ZHold261=42, ZErase261=180,
       ZLoop261=ZDraw261+ZHold261+ZErase261 };
static int ready190;
struct Color261 {unsigned char b,g,r,a;};
static struct Color261 ink261[sizeof steps261/sizeof steps261[0]];
static unsigned char crest261[2][193];
static void load190(const unsigned char*b,const unsigned char*l){
 unsigned ramp[32];
 for(int i=0;i<32;i++)ramp[i]=17*(l[(i>>3)*128+(i&7)*4]>>4);
 for(unsigned j=0;j<2;++j){
    const struct Light261 *lut=j?LUT1261:LUT0261;
    unsigned gain=j?192:100;
    for(unsigned n=1;n<=gain;n++){
        unsigned i=lut[n].i,f=lut[n].f;
        unsigned value=ramp[i]*(65535u-f)+ramp[i+1]*f;
        crest261[j][n]=(value*gain+8355712u)/(255u*65535u);
    }
 }
 for(unsigned n=0;n<sizeof steps261/sizeof steps261[0];++n){
    unsigned p=steps261[n].xy,j=p>>14,x=(p&16383)/36,y=(p&16383)%36;
    unsigned u=(2*(x+j*18)+1)*256/BW190,v=(2*y+1)*32/BH190;
    unsigned q=bend249(b[((v>>2)*64+(u>>3))*32+(v&3)*8+(u&7)],u+.5f,v+.5f);
    unsigned a=q>>4,i=q&15;
    if(y>=30 && x>=316){
        float tip=319.5f-x-inset249(y+.5f-33.05f,2.95f,2.95f);
        if(tip<.5f)a=tip<=-.5f?0:(unsigned)(a*(tip+.5f)+.5f);
    }
    ink261[n]=(struct Color261){(j?3825-95*i:2850-126*i)/15,
         (j?3825-175*i:1800-72*i)/15,(j?220*(15-i):0)/15,a};
 }
 ready190=1;
}
static inline unsigned at261(const unsigned char *p,unsigned t,unsigned end){
    return t<p[0]?0:t>=p[1]?end:p[2+t-p[0]];
}
static __attribute__((noinline)) void paint190(unsigned char *fb,unsigned frame){
 const unsigned tick=frame%ZLoop261;
 const unsigned opening=tick<ZDraw261,closing=tick>=ZDraw261+ZHold261;
 for(unsigned n=0;n<sizeof steps261/sizeof steps261[0];++n){
    const struct Step261 *s=steps261+n;
    const struct Color261 *c=ink261+n;
    unsigned cov=opening?at261(open261+s->open,tick,16):
      closing?16-at261(close261+s->close,tick-ZDraw261-ZHold261,16):16;
    unsigned a=(c->a*cov+8)>>4;
    if(!a)continue;
    unsigned xy=s->xy,j=xy>>14,x=(xy&16383)/36,y=(xy&16383)%36;
    unsigned char *p=fb+3*(240*x+239-(158+22*j+y));
    unsigned spec=opening?crest261[j][at261(light261+s->light,tick,0)]:0;
    unsigned r=c->r+spec,g=c->g+spec,b=c->b+spec;
    p[0]=((b>255?255:b)*a+p[0]*(15-a)+7)/15;
    p[1]=((g>255?255:g)*a+p[1]*(15-a)+7)/15;
    p[2]=((r>255?255:r)*a+p[2]*(15-a)+7)/15;
 }
}

// During synchronous RaceApp construction, the display list has ended.
// Only the VI worker owns the lower back buffer in this interval.
static LightLock loadLock190=1;
int homeParked; // same interrupt gate as both original producers
static LightLock homeWaitLock=1;static CondVar homeReady;
static unsigned homeReasons,homeReturn;
static unsigned refresh284;
extern void ddClockPark286(int);
// Record a single diagnostic only on a stalled return. No file on a normal
// return. Never acquire a game lock or wait on the GPU in this observer.
static Thread watch286;
static LightEvent arm286;
static unsigned generation286,loop286;
static int watching286;
static unsigned main286;
unsigned vi286,ai286,beat286;
#define READ286(x) __atomic_load_n(&(x),__ATOMIC_ACQUIRE)
#define SET286(x,v) __atomic_store_n(&(x),(v),__ATOMIC_RELEASE)
void ddPhase286(unsigned p){SET286(main286,p);}
static unsigned missed286;
static unsigned pending287,stage287,primeWords287,frameWords287;
static void report286(unsigned gen,unsigned step,unsigned fromVI,unsigned fromAI){
    volatile gxCmdQueue_s *q=&__C3D_Context;
    char ops[13];
    unsigned n=0,total=q->numEntries;
    if(q->entries && total<=q->maxEntries)
        for(;n<total && n<12;n++){
            unsigned id=q->entries[n].type;
            ops[n]=id<6?"DCFTXR"[id]:'?';
        }
    ops[n]=0;
    char out[384];
    int len=snprintf(out,sizeof out,
       "J287 HOME gen=%u frame=%u phase=%u parked=%u viPhase=%u audioPhase=%u vi=%lu->%lu audio=%u->%u viWaitTimeout=%u queue=%u/%u/%u kicks=%u/%u ops=%s prime=%u words=%u/%u\n",
       gen,step,READ286(main286),(unsigned)READ286(homeParked),READ286(vi286),READ286(ai286),
       (unsigned long)fromVI,VIGetRetraceCount(),fromAI,READ286(beat286),READ286(missed286),
       (unsigned)q->lastEntry,(unsigned)q->curEntry,(unsigned)q->numEntries,READ286(hwKick),READ286(hwRetired),ops,READ286(stage287),READ286(primeWords287),READ286(frameWords287));
    if(len<=0||(unsigned)len>=sizeof out)return;
    if(!READ286(watching286)||READ286(generation286)!=gen||READ286(loop286)!=step)return;
    Handle f;
    if(R_SUCCEEDED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,""),
        fsMakePath(PATH_ASCII,"/3ds/mkdd/home287.txt"),FS_OPEN_WRITE|FS_OPEN_CREATE,0))){
        u32 written=0;
        if(R_SUCCEEDED(FSFILE_SetSize(f,len)))FSFILE_Write(f,&written,0,out,len,FS_WRITE_FLUSH);
        FSFILE_Close(f);
    }
}
static void monitor286(void *unused){
    (void)unused;
    for(;;){
        LightEvent_Wait(&arm286);
        if(READ286(stopping))return;
        unsigned gen=READ286(generation286),last=READ286(loop286),vi=VIGetRetraceCount(),ai=READ286(beat286);
        unsigned stalls=0;
        while(READ286(watching286)&&READ286(generation286)==gen&&!READ286(stopping)){
            svcSleepThread(250000000LL);
            unsigned now=READ286(loop286);
            if(now!=last){last=now;vi=VIGetRetraceCount();ai=READ286(beat286);stalls=0;continue;}
            if(++stalls==8){report286(gen,now,vi,ai);break;}
        }
    }
}
static void armWatch286(void){
    if(!clockThread)return;
    if(!watch286){
        LightEvent_Init(&arm286,RESET_ONESHOT);
        watch286=threadCreate(monitor286,NULL,0x4000,0x29,0,false);
    }
    SET286(loop286,0);SET286(missed286,0);
    __atomic_add_fetch(&generation286,1,__ATOMIC_RELEASE);
    SET286(watching286,1);
    if(watch286)LightEvent_Signal(&arm286);
}
static unsigned viDone286;
static void resumeVI286(void){
    unsigned base=READ286(viDone286);
    LightLock_Lock(&homeWaitLock);
    __atomic_store_n(&homeParked,0,__ATOMIC_RELEASE);
    CondVar_Broadcast(&homeReady);
    LightLock_Unlock(&homeWaitLock);
    // Do not take an IRQ lock while waiting for the callback to leave it.
    // A mere VBlank edge or a stale message from before HOME is insufficient.
    if(clockThread){
        u64 start=svcGetSystemTick();
        while(READ286(viDone286)==base){
            if(svcGetSystemTick()-start>=SYSCLOCK_ARM11/15){SET286(missed286,1);break;}
            svcSleepThread(250000LL);
        }
    }
}
// The GSP event for an in-progress wait may be consumed by an applet.
// Reacquire pacing from the physical top LCD counter before waiting on the
// ordinary event again. This is the only VI producer, including on timeout.
static unsigned reacquire286;
static __attribute__((noinline)) int videoEdge286(void){
    unsigned left=READ286(reacquire286);
    if(!left){gspWaitForVBlank();return 1;}
    unsigned before=C3D_FrameCounter(0);
    u64 start=svcGetSystemTick();
    for(;;){
        if(READ286(homeParked)||READ286(stopping))return 0;
        if(C3D_FrameCounter(0)!=before){
            SET286(reacquire286,left-1);
            return 1;
        }
        if(svcGetSystemTick()-start>=SYSCLOCK_ARM11/40){
            SET286(reacquire286,8);
            return 1;
        }
        svcSleepThread(500000LL);
    }
}

void ddMissedVI284(void){
    __atomic_store_n(&refresh284,1,__ATOMIC_RELEASE);
}
extern void ddRefreshUI284(void);
extern int OSDisableInterrupts(void),OSRestoreInterrupts(int);
extern void ddAiHomeGate(int),GXGetGPStatus(u8*,u8*,u8*,u8*,u8*);
// This slow path is reached only when a physical event arrived during suspend.
// Do not hold the emulated IRQ gate or await another VBlank in the APT hook.
void ddHomeWaitVI(void){
    SET286(vi286,1);
    LightLock_Lock(&homeWaitLock);
    while(__atomic_load_n(&homeParked,__ATOMIC_RELAXED) && !__atomic_load_n(&stopping,__ATOMIC_ACQUIRE))
        CondVar_WaitTimeout(&homeReady,&homeWaitLock,50000000LL);
    LightLock_Unlock(&homeWaitLock);
}
static unsigned loadBusy190,loadFrames190;
// During IO a pending flip can cost several VBlanks. Follow elapsed
// time from the first accepted flip, independently of the fade envelope.
static u64 loadOrigin253b;
static unsigned loadPhase253b(u64 elapsed){
    return (unsigned)((elapsed*420u+SYSCLOCK_ARM11/2u)/SYSCLOCK_ARM11)%ZLoop261;
}
static unsigned level191,leaving191;
enum { FadeOut272=1, FinishLoop272=2 };
// Same half-tick rounding as loadPhase253b, without wrapping at the end.
static int firstDone272(u64 now){
    return loadFrames190 && (now-loadOrigin253b)*420u+SYSCLOCK_ARM11/2u >= (u64)ZLoop261*SYSCLOCK_ARM11;
}
void ddLoadArt190(const void*bar,const void*shine){
    if(ready190||!bar||!shine)return;
    const u8 *b=bar,*l=shine;
    static const u8 bh[]={2,2,2,0,0,64},lh[]={0,2,0,32,0,32};
    if(memcmp(b,bh,6)||memcmp(l,lh,6)||memcmp(b+28,"\0\0\0 ",4)||memcmp(l+28,"\0\0\0 ",4))return;
    load190(b+32,l+32);
}
int ddLoadBegin190(void){
    if(!graphics||!clockThread||hwScreen||active||!ready190||
       gfxGetScreenFormat(GFX_BOTTOM)!=GSP_BGR8_OES)return 0;
    hwWaitQueue();
    loadFrames190=0;loadOrigin253b=0;
    level191=leaving191=0;
    __atomic_store_n(&loadBusy190,1,__ATOMIC_RELEASE);
    return 1;
}
static void loadPresent190(void){
    LightLock_Lock(&loadLock190);
    if(__atomic_load_n(&loadBusy190,__ATOMIC_ACQUIRE)&&!__atomic_load_n(&homeParked,__ATOMIC_RELAXED)&&!gspIsPresentPending(GSP_SCREEN_BOTTOM)){
        u16 w=0,h=0;
        u8 *p=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&w,&h);
        if(p&&w==240&&h==320){
            memset(p,0,320*240*3);
            unsigned next=level191;
            u64 now=svcGetSystemTick();
            // Submit a completely black frame at the cut. No second draw tip.
            if(leaving191==FinishLoop272 && firstDone272(now))next=0;
            else if(leaving191==FadeOut272){if(next)--next;}
            else if(next<6)++next;
            if(next){
                if(!loadFrames190)loadOrigin253b=now;
                paint190(p,loadPhase253b(now-loadOrigin253b));
            }
            if(next&&next<6){
                // Both bars have already been composited. Fade their union
                // once, so overlapping pixels never become a bright seam.
                unsigned mul=(next*256+3)/6;
                for(unsigned x=0;x<320;x++){
                    u8 *s=p+3*(240*x+240-216);
                    for(unsigned j=0;j<3*(216-158);j++)s[j]=(s[j]*mul+128)>>8;
                }
            }
            if(R_SUCCEEDED(GSPGPU_FlushDataCache(p,320*240*3))){
                gfxScreenSwapBuffers(GFX_BOTTOM,false);
                level191=next;++loadFrames190;
                if(leaving191&&!next)__atomic_store_n(&loadBusy190,0,__ATOMIC_RELEASE);
            }
        }
    }
    LightLock_Unlock(&loadLock190);
}
void ddLoadEnd190(void){
    LightLock_Lock(&loadLock190);
    u64 deadline=svcGetSystemTick();
    leaving191=firstDone272(deadline)?FadeOut272:FinishLoop272;
    u64 budget=SYSCLOCK_ARM11/2u;
    if(leaving191==FinishLoop272)budget+=(u64)ZLoop261*SYSCLOCK_ARM11/420u;
    LightLock_Unlock(&loadLock190);
    // Never block videoClock or wait indefinitely for a lost VBlank.
    while(__atomic_load_n(&loadBusy190,__ATOMIC_ACQUIRE) &&
          !__atomic_load_n(&stopping,__ATOMIC_ACQUIRE) &&
          !__atomic_load_n(&homeParked,__ATOMIC_RELAXED) &&
          svcGetSystemTick()-deadline<budget)
        svcSleepThread(500000);
    __atomic_store_n(&loadBusy190,0,__ATOMIC_RELEASE);
    LightLock_Lock(&loadLock190);
    LightLock_Unlock(&loadLock190);
    u64 start=svcGetSystemTick();
    while(gspIsPresentPending(GSP_SCREEN_BOTTOM)&&svcGetSystemTick()-start<SYSCLOCK_ARM11/8u)
        svcSleepThread(100000);
    // ddBlackHold193: measure from the final swap, independent of frame rate.
    // The VI worker keeps running. Do not hold the frame buffer lock here.
    if(loadFrames190 && !level191 && !gspIsPresentPending(GSP_SCREEN_BOTTOM))
        svcSleepThread(200000000LL);
}

static void videoClock(void *arg){
    (void)arg;
    while(!__atomic_load_n(&stopping,__ATOMIC_ACQUIRE)){
        static u64 lastVI284;
        if(READ286(homeParked)){SET286(vi286,1);ddHomeWaitVI();lastVI284=0;continue;}
        SET286(vi286,2);
        if(!videoEdge286())continue;
        // A system overlay can stop the whole process without an APT event.
        // Don't confuse it with a long load that still receives retraces.
        u64 now=svcGetSystemTick();
        if(lastVI284 && now-lastVI284>SYSCLOCK_ARM11/2)
            __atomic_store_n(&refresh284,1,__ATOMIC_RELEASE);
        lastVI284=now;
        if(!READ286(stopping)){
            unsigned before=VIGetRetraceCount();
            ddRetrace();
            if(before!=VIGetRetraceCount())__atomic_add_fetch(&viDone286,1,__ATOMIC_RELEASE);
        }
        if(__atomic_load_n(&loadBusy190,__ATOMIC_ACQUIRE))loadPresent190();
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
    if(type==APTHOOK_ONSUSPEND||type==APTHOOK_ONSLEEP||type==APTHOOK_ONEXIT){
        unsigned bit=(type==APTHOOK_ONSUSPEND)?1u:(type==APTHOOK_ONSLEEP)?2u:4u;
        unsigned first=!__atomic_load_n(&homeParked,__ATOMIC_ACQUIRE);homeReasons|=bit;
        if(first){
            SET286(watching286,0);
            // Drain the already-executing VI/audio callbacks via their original
            // shared IRQ gate, set exclusion, and cancel only the AI producer.
            int enabled=OSDisableInterrupts();
            __atomic_store_n(&homeParked,1,__ATOMIC_RELAXED);ddAiHomeGate(1);
            OSRestoreInterrupts(enabled);
            // Original painter checks the flag after acquiring this same lock.
            LightLock_Lock(&loadLock190);LightLock_Unlock(&loadLock190);
            // Finish previous transfers on the thread that owns graphics,
            // before citro3d disables its queue and VBlank callbacks.
            if(graphics)hwWaitQueue();
            u8 idle=0;GXGetGPStatus(NULL,NULL,NULL,&idle,NULL);
            // No current GX display, all Dolphin submissions finished, no PICA
            // words/queue entries/dirty outputs: this is only ddFence's reservation.
            if(idle && active && top && lower && !top->used && !lower->used &&
               !gpuCmdBufOffset && !__C3D_Context.numEntries){
                C3D_FrameEnd(0);active=0;
            }
            if(type!=APTHOOK_ONEXIT){
                // Give VI a bounded chance to leave its old wait before GSP handoff.
                if(clockThread){
                    u64 start=svcGetSystemTick();
                    while(READ286(vi286)!=1 && svcGetSystemTick()-start<SYSCLOCK_ARM11/40)
                        svcSleepThread(500000LL);
                }
                ddClockPark286(1);
            }
        }
    }else if(type==APTHOOK_ONRESTORE||type==APTHOOK_ONWAKEUP){
        if(!homeReturn){ddPhase286(1);armWatch286();}
        homeReasons&=~(type==APTHOOK_ONRESTORE?1u:2u);homeReturn=1;
    }
}
void OSResetSystem(int reset,unsigned long code,int forceMenu){
    (void)reset;(void)code;(void)forceMenu;
    __atomic_store_n(&exitRequested,1,__ATOMIC_RELEASE);
}
int ddAppLoop(void){
    if(READ286(watching286)){
        if(__atomic_add_fetch(&loop286,1,__ATOMIC_RELEASE)>=120)SET286(watching286,0);
        ddPhase286(2);
    }
    if(__atomic_load_n(&exitRequested,__ATOMIC_ACQUIRE)||!aptMainLoop()){
        SET286(watching286,0);ddClockPark286(0);return 0;
    }
    // The foreground boundary is a successful aptMainLoop, after both
    // the GPU and DSP hooks. HOME and lid events can nest. A leftover
    // suspend bit must never leave JFWDisplay waiting for a parked VI.
    if(homeReturn || __atomic_load_n(&homeParked,__ATOMIC_ACQUIRE)){
        ddClockPark286(0);
        if(homeReasons&4u)return 0;
        if(!homeReturn)armWatch286();
        homeReasons=homeReturn=0;
        ddPhase286(3);
        __atomic_store_n(&refresh284,1,__ATOMIC_RELEASE);
        ddInvalidate211();
        if(graphics){
            ddPicaResident(&program);
            pending287=1;
            SET286(stage287,0);SET286(primeWords287,0);SET286(frameWords287,0);
        }
        ddPhase286(4);
        SET286(reacquire286,8);
        resumeVI286();
        ddPhase286(5);
        ddAiHomeGate(0);
        ddResetClock();
        ddPhase286(6);
    }
    return 1;
}
// libctru retains the preference for HOME sleep/resume. Query the model
// before requesting its official high-performance mode; old hardware and
// service failures keep the original timing and graphics paths.
static bool ddNewCpuRequested;
__attribute__((noinline)) static void ddMkddCpuMode(int entering){
    if(entering){
        if(ddNewCpuRequested)return;
        bool newer=false;
        if(R_SUCCEEDED(APT_CheckNew3DS(&newer))&&newer){
            osSetSpeedupEnable(true);ddNewCpuRequested=true;
        }
    }else if(ddNewCpuRequested){
        osSetSpeedupEnable(false);ddNewCpuRequested=false;
    }
}

extern unsigned ddPicaDrawSerial,ddTextureUploads,ddTexturePressure,ddMeshWorkLate;
typedef struct {
 unsigned frame,ms,lap,phase,steps,ticks,wait,calc,draw,drivers,fx,draws,uploads,pressure,late;
} DDStartRow61;
static struct {
 unsigned enabled,live,marked,cursor,length,post,last,old[4];
 DDStartRow61 row,history[512];
} s61;
static void ddEnable61(void){}
static inline unsigned ddNow61(void){return (unsigned)svcGetSystemTick();}
extern unsigned ddShellDraws,ddShellEmpty,ddShellFailures,ddShellPixels,ddShellPageClass161[3];
static unsigned baseShell161[7],worstShell161[16][7];
static inline void snapshotShell161(unsigned *v){
 v[0]=ddShellDraws;v[1]=ddShellEmpty;v[2]=ddShellFailures;v[3]=ddShellPixels;
 v[4]=ddShellPageClass161[0];v[5]=ddShellPageClass161[1];v[6]=ddShellPageClass161[2];
}
static void ddDiff61(unsigned *p){
 const unsigned src[]={ddPicaDrawSerial,ddTextureUploads,ddTexturePressure,ddMeshWorkLate};
 for(unsigned i=0;i<4;++i){p[i]=src[i]-s61.old[i];s61.old[i]=src[i];}
}

// Hardware shell audit. Counters only. No stream data or per-frame logging.
static unsigned shellGP122, shellRows122[3][21];
extern void ddResetShellBuf132(void);
void ddShellCount122(unsigned id,unsigned key,unsigned value){
    if(!shellGP122 || (id-0x40001u)>=3 || key>=21)return;
    unsigned *cell=&shellRows122[id-0x40001u][key];
    if((key>=9&&key<=11)||key==18){if(*cell<value)*cell=value;}
    else *cell+=value;
}
static void resetShell122(void){
    memset(shellRows122,0,sizeof shellRows122);
    ddResetShellBuf132();shellGP122=1;
}
// J184: one directory per completed race, with original telemetry formats.
#include <sys/stat.h>
#include <errno.h>
static struct {
 unsigned opts, kind, cc, mirror, kart, a, b, n, optimized;
 char archive[64],dir[96];
} log184;
extern unsigned ddOptimized268;
static const char *distance272(void){return log184.optimized?"optimized":"full";}
static const char *mode184(void){
    static const char*const names[3][3]={{"normal","simple","plus"},{"dynamic","simple-dr","plus-dr"},{"lite","simple-lite","plus-lite"}};
    unsigned r=(log184.opts>>8)&3,t=(log184.opts>>10)&3;
    return r<3&&t<3?names[r][t]:"unknown";
}
static const char *kind184(void){return log184.kind==2?"vs":log184.kind?"tt":"gp";}
void ddTag184(unsigned opts,unsigned kind,unsigned cc,unsigned mirror,unsigned kart,unsigned a,unsigned b,unsigned n,const char *archive){
 log184.optimized=ddOptimized268;log184.opts=opts;log184.kind=kind;log184.cc=cc;log184.mirror=mirror;
 log184.kart=kart;log184.a=a;log184.b=b;log184.n=n;
 snprintf(log184.archive,sizeof log184.archive,"%s",archive);
 log184.dir[0]=0;
}
// DD_QUIET277: no session directory or file writes. Keep the live
// race clock, adaptive scheduling, save and option paths intact.
FILE *ddRaceOpen184(const char *path,const char *mode){(void)path;(void)mode;return NULL;}
static void info184(unsigned course){
 FILE *f=ddRaceOpen184("info.tsv","w");if(!f)return;
 fputs("build\tmode\trace\tcourse\tarchive\tcc\tmirror\tkart\tfront\trear\tcount\toptions\tdraw_distance\n",f);
 /* DD_POLISH241 */ fprintf(f,"J277\t%s\t%s\t%u\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\n",mode184(),kind184(),course,
    log184.archive,log184.cc,log184.mirror,log184.kart,log184.a,log184.b,log184.n,log184.opts,distance272());
 fclose(f);
}
static void saveShell122(void){
    if(!shellGP122)return;
    shellGP122=0;
    FILE *log=ddRaceOpen184("sdmc:/3ds/mkdd/shell122.tsv","w");
    if(!log)return;
    fputs("sound\tsetSe\tmuted\tJAIroute\tobjectCue\tqueued\tpcmStart\tpcmRefresh\tplaying\tadvanced\tmaxGain4096\tmaxMix4096\tmaxPosition\tattached\tnoHandle\taudibleObj\tchildNote\twave80\tdry80\tdryTapPeak\tqueuedBlocks\tdoneBlocks\n",log);
    for(unsigned j=0;j<3;++j){
        fprintf(log,"%05x",0x40001+j);
        for(unsigned k=0;k<21;++k)fprintf(log,"\t%u",shellRows122[j][k]);
        fputc('\n',log);
    }
    fclose(log);
}


// All times except gpu_us are ARM ticks. GPU clock is asynchronous and is
// attributed to the last presented frame when the queue has completed.
typedef struct {
 unsigned frames, gpu_n;
 unsigned long long ticks, steps, wait, calc, draw, drivers, fx, gpu_us, draws, uploads, late;
 unsigned long long dynamics, targets, second, map, objects, karts, items, groundWait;
} DDRun123;
static DDRun123 run123[3];
static unsigned extra123[8],course123,gpuWindow123;
extern unsigned ddJob130(unsigned),ddScreen130[4];
extern int ddWorkerRequestedCore(unsigned),ddWorkerReportedCore(unsigned),ddMeshSharesDSP(void);
extern unsigned ddGScheduled,ddGReady,ddGLate,ddGUsed,ddGUnequal,ddGFpMismatch;
extern unsigned ddMeshWorkScheduled,ddMeshWorkHits,ddMeshWorkLate,ddMeshWorkCancelled,ddMeshSharedBatches,ddMeshSharedBusy;
extern unsigned ddAssistBatches131,ddAssistJobs131;
static unsigned prev130[27];
static unsigned long long cores130[3][27];
// Hardware A/B counts only existing captures. No reads, writes, allocation or stopwatch calls in the race log path.
extern unsigned ddVisionStats145[12];
extern void ddVisionDidEndFrame145(void);
extern void ddVisionCancel145(void);
static unsigned visionPrev145[12],visionWatching145;
extern unsigned ddMonitorClass218,ddMonitorBound218;
static unsigned pending218;
unsigned ddTrack220,ddParts220[6];
typedef struct{unsigned long long frames,used,ticks,draw,wait,gpuN,gpuUS,slow,parts[6];} MonRow218;
static MonRow218 monWin218[3][5];
extern unsigned ddVisionCadence148[12];static unsigned capPrev148[12];static unsigned long long capWin148[3][12];
static unsigned long long visionWin145[3][12];
static void ddVisionRecord145(unsigned w){
 if(!visionWatching145)return;
 for(unsigned j=0;j<12;++j){unsigned n=ddVisionCadence148[j];if(w<3)capWin148[w][j]+=n-capPrev148[j];capPrev148[j]=n;}
 for(unsigned j=0;j<12;++j){unsigned n=ddVisionStats145[j];if(w<3)visionWin145[w][j]+=n-visionPrev145[j];visionPrev145[j]=n;}
}
static void ddVisionTrack145(unsigned raw){
 ddTrack220=visionWatching145=raw==0x2a;
 memset(ddParts220,0,sizeof ddParts220);pending218=0;memset(monWin218,0,sizeof monWin218);
 if(visionWatching145){memset(visionWin145,0,sizeof visionWin145);memset(capWin148,0,sizeof capWin148);ddVisionRecord145(3);}
}
static void ddVisionWrite145(unsigned course,int tt){
 if(!visionWatching145||course!=42||tt)return;
 FILE *m=ddRaceOpen184("sdmc:/3ds/mkdd/vision218-gp-2a.tsv","w");
 if(m){
  fputs("window\tpath\tframes\tbound\tticks\tdraw\twait\tgpu_n\tgpu_us\tover50ms\ttv_ticks\tcase_ticks\twet_ticks\ttv_calls\tcase_calls\twet_calls\n",m);
  for(unsigned j=0;j<3;j++)for(unsigned k=0;k<5;k++){
   MonRow218 *a=&monWin218[j][k];
   fprintf(m,"%u\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",j,
    ((const char*[]){"other","outside","reuse","copy","stock"})[k],
    a->frames,a->used,a->ticks,a->draw,a->wait,a->gpuN,a->gpuUS,a->slow,
    a->parts[0],a->parts[1],a->parts[2],a->parts[3],a->parts[4],a->parts[5]);
  }
  fclose(m);
 }
 FILE *f=ddRaceOpen184("sdmc:/3ds/mkdd/vision145-gp-2a.tsv","w");
 if(!f)return;
 fputs("window\tqueued\tpublished\tearly_tex\tscratch\tstale\tflare_veto\tcapacity_veto\tstock\terror\tquarantine\tpressure\tearly_depth\n",f);
 for(unsigned w=0;w<3;w++){fprintf(f,"%u",w);for(unsigned i=0;i<12;i++)fprintf(f,"\t%llu",visionWin145[w][i]);fputc('\n',f);}
 fclose(f);
 f=ddRaceOpen184("sdmc:/3ds/mkdd/vision20-gp-2a.tsv","w");if(!f)return;
 fputs("window\tclocked_presentations\tcolour_submitted\tmonitor_held\timmediate_rearm\theld_no_depth\theld_deferred_z\theld_sync_z_flare\theld_failure\tmissed_unpresented_slots\tcolour_PAL50\tcolour_60\theld_z_retired\n",f);
 for(unsigned w=0;w<3;++w){fprintf(f,"%u",w);for(unsigned i=0;i<12;i++)fprintf(f,"\t%llu",capWin148[w][i]);fputc('\n',f);}fclose(f);
}

static void ddRead130(unsigned win){
 ddVisionRecord145(win);
 unsigned a[27]={0};
 for(unsigned i=0;i<9;i++)a[i]=ddJob130(i);
 for(unsigned i=0;i<4;i++)a[9+i]=ddScreen130[i];
 a[13]=ddGScheduled;a[14]=ddGReady;a[15]=ddGLate;a[16]=ddGUsed;a[17]=ddGUnequal;a[18]=ddGFpMismatch;
 a[19]=ddMeshWorkScheduled;a[20]=ddMeshWorkHits;a[21]=ddMeshWorkLate;a[22]=ddMeshWorkCancelled;
 a[23]=ddMeshSharedBatches;a[24]=ddMeshSharedBusy;
 a[25]=ddAssistBatches131;a[26]=ddAssistJobs131;
 for(unsigned i=0;i<27;i++){
  if(win<3)cores130[win][i]+=(unsigned)(a[i]-prev130[i]);
  prev130[i]=a[i];
 }
}
// Centers from the connected DASHB collision components of Luigi and Luigi2.
// Track the displayed player position in world XZ, independent of lap number.
typedef struct {unsigned frames,peak,slow; unsigned long long ticks,steps,calc,draw,wait;} Zone131;
static Zone131 zones131[5];static unsigned zone131;
static float ddWorstX149,ddWorstZ149;static unsigned ddWorstPosition149;
static int ddZoneIndex131(float x,float z){
    float u=x-8000.f,v=z-11305.f,d=u*u+v*v;
    if(d<9000000.f)return d<2560000.f?1:2;
    u=x+11233.f;v=z+19731.f;d=u*u+v*v;
    if(d<9000000.f)return d<2560000.f?3:4;
    return 0;
}
void ddZone131(float x,float z){
    if(course123==36)zone131=ddZoneIndex131(x,z);
    ddWorstX149=x;ddWorstZ149=z;ddWorstPosition149=1;
}
static void addZone131(const DDStartRow61*r){
    Zone131 *b=zones131+zone131;
    ++b->frames;b->ticks+=r->ticks;b->steps+=r->steps;b->calc+=r->calc;b->draw+=r->draw;b->wait+=r->wait;
    if(b->peak<r->ticks)b->peak=r->ticks;
    b->slow+=r->ticks>SYSCLOCK_ARM11/30;
}
static void saveZones131(int tt){
    if(course123!=36)return;
    FILE*f=ddRaceOpen184(tt?"sdmc:/3ds/mkdd/zones131-tt-24.tsv":"sdmc:/3ds/mkdd/zones131-gp-24.tsv","w");
    if(!f)return;
    fputs("zone\thz\tframes\tticks\tsteps\tcalc\tdraw\twait\tpeak\tover33ms\n",f);
    for(unsigned j=0;j<5;j++){
        const Zone131*b=zones131+j;
        fprintf(f,"%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%u\n",j,(unsigned)SYSCLOCK_ARM11,b->frames,b->ticks,b->steps,b->calc,b->draw,b->wait,b->peak,b->slow);
    }
    fclose(f);
}
extern unsigned ddHighlight135[12];
static void saveHighlight135(unsigned course,int tt){
    if(!ddHighlight135[0])return;
    char path[96];
    snprintf(path,sizeof(path),"sdmc:/3ds/mkdd/light135-%s-%02x.tsv",tt?"tt":"gp",course);
    FILE *f=ddRaceOpen184(path,"w");
    if(!f)return;
    fputs("playerI8\tworldSecond\treflection\tneedNormal\tpositionProjection\tprojectSecond\tshade\tnormalView\tlinear\tclamp\ttransformed\tbaseReflection\n",f);
    for(unsigned i=0;i<12;++i)fprintf(f,"%u%c",ddHighlight135[i],i==11?'\n':'\t');
    fclose(f);
}
// Fixed-size aggregates, no stopwatch calls or storage access in the loop.
extern _Bool ddIntermediateStep;
typedef struct {
 unsigned frames,over35,over50ms,peak;
 unsigned long long ticks,steps,calc,draw,wait,hidden[9];
 unsigned long long draws,uploads,late,queue_us;
 unsigned samples,slowgpu;
} DDPace136;
static unsigned ddCatch136[9],ddGpuZone137;
static DDPace136 ddPace136[8];
extern unsigned ddBlend233[2][5];
static unsigned long long sums233[8][2][5];
static unsigned long long sums186[8][2][11];

extern void ddAudioStats190(unsigned*);
extern void ddAudioReset190(void);
static void saveAudio190(void){
    unsigned a[11];ddAudioStats190(a);
    FILE*f=ddRaceOpen184("audio190.tsv","w");if(!f)return;
    fputs("polls\tempty\toneLeft\tfull\tgap5msMax\ttargetMax\tusedMax\tbusy\tnoPCM\tstreamDry\tdacBusy\tloadFrames\n",f);
    for(int j=0;j<11;j++)fprintf(f,"%u\t",a[j]);
    fprintf(f,"%u\n",loadFrames190);fclose(f);
}
static void saveGPU186(void){
 saveAudio190();
 FILE*f=ddRaceOpen184("gpu186.tsv","w");if(!f)return;
 fputs("key\tscreen\tframes\tserial\tcmd120\tindexRefs\tmesh\troadDirect\talphaSetups\tdepthSetups\tshadowDraws\tshadowVertices\tshadowIndices\tarrayDraws\tjpaQuads\tjpaBatches\tjpaReplayDraws\tjpaCulledPackets\tdirectCulledPackets\n",f);
 for(unsigned k=0;k<8;k++)if(ddPace136[k].frames)for(unsigned lcd=0;lcd<2;lcd++){
  fprintf(f,"%u\t%s\t%u",k,lcd?"lower":"upper",ddPace136[k].frames);
  for(unsigned j=0;j<11;j++)fprintf(f,"\t%llu",sums186[k][lcd][j]);
  for(unsigned j=0;j<5;j++)fprintf(f,"\t%llu",sums233[k][lcd][j]);
  fputc('\n',f);
 }
 fclose(f);
}
// A140 Z. Match the previous queue to this frame's fence. No I/O during play.
// The original wait includes any in-calc fence and must not be added twice.
extern unsigned ddFlareStats140[4];
struct DDFlareView;
extern void ddFlareDrop140(struct DDFlareView *);
typedef struct {
 unsigned prevZone,gpuUS,polls,lead,polled,insideCalc,insideObj,before,fences;
} DDWait140;
static DDWait140 part140;
static unsigned mask140,seen140;
enum { Max140=192 };
typedef struct {
 unsigned key,frame,ms,ticks,calc,draw,wait,steps,hidden;
 DDWait140 part;
 unsigned flare[4];
} DDTrace140;
static DDTrace140 trace140[Max140];
// Retain only the worst sixteen *running* display intervals of each
// course, independent of position. No clock reads, heap alloc or file I/O
// while racing; original profiler timestamps and fields are untouched.
enum { DDWorstCount149=16 };
typedef struct {
 DDStartRow61 r;DDWait140 waitPart;unsigned hidden[9],extra[8];
 float x,z;unsigned posValid;
} DDWorst149;
static DDWorst149 ddWorst149[DDWorstCount149];
static unsigned ddWorstN149,ddWorstMin149;
static void ddWorstRecord149(const DDStartRow61*r){
 if(!r->ms)return;
 unsigned n=ddWorstN149,slot=n;
 if(n==DDWorstCount149){slot=ddWorstMin149;if(r->ticks<=ddWorst149[slot].r.ticks)return;}
 else ddWorstN149=n+1;
 DDWorst149*w=ddWorst149+slot;
 // Only materialise deltas for an ACTUAL selected whole display interval.
 // The original top-16 selection, tie handling, ordering and struct layout stay intact.
 unsigned *sc=worstShell161[slot];snapshotShell161(sc);for(unsigned j=0;j<7;j++)sc[j]-=baseShell161[j];
 w->r=*r;w->waitPart=part140;memcpy(w->hidden,ddCatch136,sizeof w->hidden);
 memcpy(w->extra,extra123,sizeof w->extra);w->x=ddWorstX149;w->z=ddWorstZ149;w->posValid=ddWorstPosition149;
 ddWorstMin149=0;
 for(unsigned i=1;i<ddWorstN149;i++)
  if(ddWorst149[i].r.ticks<ddWorst149[ddWorstMin149].r.ticks)ddWorstMin149=i;
}
static void ddSaveShellRows161(unsigned course,int tt){
 char name[96];snprintf(name,sizeof name,"sdmc:/3ds/mkdd/shell-detail161-%s-%02x.tsv",tt?"tt":"gp",course);
 FILE*f=ddRaceOpen184(name,"w");if(!f)return;
 fputs("course\tframe\tms\tticks\tsteps\tshellDraws\tshellEmpty\tshellFail\tshellCoveredPixels\tuploadsAll\tshellPageAtMost64Pixels\tshellPage65To2047Pixels\tshellPageAtLeast2048Pixels\totherUploads\tpartitionValid\n",f);
 for(unsigned i=0;i<ddWorstN149;i++){
    const DDStartRow61*r=&ddWorst149[i].r;const unsigned*p=worstShell161[i];unsigned tot=p[4]+p[5]+p[6],ok=tot<=r->uploads;
    fprintf(f,"%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",course,r->frame,r->ms,r->ticks,r->steps,p[0],p[1],p[2],p[3],r->uploads,p[4],p[5],p[6],ok?r->uploads-tot:0u,ok);
 }
 fclose(f);
}

static void ddWorstSave149(unsigned course,int tt){
 if(!ddWorstN149)return;
 char name[96];snprintf(name,sizeof name,"sdmc:/3ds/mkdd/worst149-%s-%02x.tsv",tt?"tt":"gp",course);
 FILE*f=ddRaceOpen184(name,"w");if(!f)return;
 fputs("course\thz\tframe\tms\tlap\tphase\tticks\tsteps\tcalc\tdraw\twait\tdrivers\tfx\tdraws\tuploads\tpressure\tlate\tpreviousGPUus\tqueuePolls\tqueuePolled\tinCalc\tinObj\tfences\thiddenSteps\thiddenCalc\thiddenDynamics\thiddenSecond\thiddenMap\thiddenObjects\thiddenKarts\thiddenItems\thiddenFx\tdynamics\ttargets\tsecond\tmap\tobjects\tkarts\titems\tgroundWait\tpositionValid\tx\tz\n",f);
 for(unsigned i=0;i<ddWorstN149;i++){
  const DDWorst149*w=ddWorst149+i;const DDStartRow61*r=&w->r;
  unsigned a[]={course,(unsigned)SYSCLOCK_ARM11,r->frame,r->ms,r->lap,r->phase,r->ticks,r->steps,r->calc,r->draw,r->wait,r->drivers,r->fx,r->draws,r->uploads,r->pressure,r->late,w->waitPart.gpuUS,w->waitPart.polls,w->waitPart.polled,w->waitPart.insideCalc,w->waitPart.insideObj,w->waitPart.fences};
  for(unsigned j=0;j<sizeof a/sizeof*a;j++)fprintf(f,"%u\t",a[j]);
  for(unsigned j=0;j<9;j++)fprintf(f,"%u\t",w->hidden[j]);
  for(unsigned j=0;j<8;j++)fprintf(f,"%u\t",w->extra[j]);
  fprintf(f,"%u\t%.9g\t%.9g\n",w->posValid,(double)w->x,(double)w->z);
 }
 fclose(f);ddSaveShellRows161(course,tt);
}
static unsigned insideDraw242;
static void clear140(void){
 insideDraw242=0;
 part140=(DDWait140){0};
 memset(ddFlareStats140,0,4*sizeof(unsigned));
}
static void record140(const DDStartRow61 *r){
 unsigned key=3+zone131;
 if(course123!=36||!r->ms||zone131>=5||(key<6&&part140.prevZone<6))return;
 unsigned i=seen140++;
 if(i>=Max140)return;
 DDTrace140 *t=trace140+i;
 *t=(DDTrace140){key,r->frame,r->ms,r->ticks,r->calc,r->draw,r->wait,r->steps,ddCatch136[0],part140,{0}};
 memcpy(t->flare,ddFlareStats140,sizeof t->flare);
}
static void save140(unsigned course,int tt){
 if(course!=36)return;
 FILE *f=ddRaceOpen184(tt?"sdmc:/3ds/mkdd/wait140-tt-24.tsv":"sdmc:/3ds/mkdd/wait140-gp-24.tsv","w");
 if(!f)return;
 fputs("key\thz\tseen\tframe\tms\tticks\tcalc\tdraw\twait\tsteps\thidden\tprevZone\tprevGpuUS\tsleeps\tlead\tqueuePoll\tframeBegin\tinCalc\tinObj\tstepsBefore\tfences\tqueued\tresolved\toverflow\tdrop\n",f);
 for(unsigned i=0;i<seen140 && i<Max140;i++){
  const DDTrace140 *t=trace140+i;
  const DDWait140 *p=&t->part;
  fprintf(f,"%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u",t->key,(unsigned)SYSCLOCK_ARM11,seen140,t->frame,t->ms,t->ticks,t->calc,t->draw,t->wait,t->steps,t->hidden);
  fprintf(f,"\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u",p->prevZone,p->gpuUS,p->polls,p->lead,p->polled,t->wait-p->polled,p->insideCalc,p->insideObj,p->before,p->fences);
  fprintf(f,"\t%u\t%u\t%u\t%u\n",t->flare[0],t->flare[1],t->flare[2],t->flare[3]);
 }
 fclose(f);
}

// gpuWindow123 identifies the pending category. Zero zone means no zone.
static __attribute__((noinline,noclone)) void ddQueueSample137(unsigned key,unsigned zone,unsigned us){
 if(key>=3)return;
 DDPace136 *b=ddPace136+key;
 b->queue_us+=us;++b->samples;b->slowgpu+=us>1000000u/35;
 if(zone>=3 && zone<8){
   b=ddPace136+zone;
   b->queue_us+=us;++b->samples;b->slowgpu+=us>1000000u/35;
 }
}
static void countPace136(unsigned key,const DDStartRow61 *r){
 for(unsigned i=0;i<2;i++)for(unsigned j=0;j<11;j++)sums186[key][i][j]+=ddGPU186[i][j];
 for(unsigned i=0;i<2;i++)for(unsigned j=0;j<5;j++)sums233[key][i][j]+=ddBlend233[i][j];
 DDPace136 *b=ddPace136+key;
 ++b->frames;
 b->over35+=r->ticks>SYSCLOCK_ARM11/35;
 b->over50ms+=r->ticks>SYSCLOCK_ARM11/20;
 if(b->peak<r->ticks)b->peak=r->ticks;
 b->ticks+=r->ticks;b->steps+=r->steps;b->calc+=r->calc;b->draw+=r->draw;b->wait+=r->wait;
 for(unsigned i=0;i<9;++i)b->hidden[i]+=ddCatch136[i];
 b->draws+=r->draws;b->uploads+=r->uploads;b->late+=r->late;
}
static void savePace136(unsigned course,int tt){
 char path[80];snprintf(path,sizeof path,"sdmc:/3ds/mkdd/pace137-%s-%02x.tsv",tt?"tt":"gp",course);
 FILE *f=ddRaceOpen184(path,"w");if(!f)return;
 fputs("key\thz\tframes\tslower35\tover50ms\tpeak\tticks\tsteps\tcalc\tdraw\twait\thiddenSteps\thiddenCalc\tdynamics\tsecond\tmap\tobjects\tkarts\titems\tfx\tdraws\tuploads\tlate\tgpuSamples\tgpuUS\tgpuSlow35\n",f);
 for(unsigned i=0;i<8;++i){
  DDPace136 *b=ddPace136+i;
  if(!b->frames)continue;
  fprintf(f,"%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu",i,(unsigned)SYSCLOCK_ARM11,b->frames,b->over35,b->over50ms,b->peak,b->ticks,b->steps,b->calc,b->draw,b->wait);
  for(unsigned j=0;j<9;++j)fprintf(f,"\t%llu",b->hidden[j]);
  fprintf(f,"\t%llu\t%llu\t%llu\t%u\t%llu\t%u",b->draws,b->uploads,b->late,b->samples,b->queue_us,b->slowgpu);
  fputc('\n',f);
 }
 fclose(f);
}
extern unsigned long long ddRoad165[8];
static void saveRoad165(int tt){
 FILE *fp=ddRaceOpen184(tt?"sdmc:/3ds/mkdd/road165-tt-31.tsv":"sdmc:/3ds/mkdd/road165-gp-31.tsv","w");
 if(!fp)return;
 fputs("path\thz\tcalls\tticks\n",fp);
 for(int i=0;i<8;i+=2)
  fprintf(fp,"%s\t%u\t%llu\t%llu\n",i==6?"gpu175":i==0?"id":(i==2?"rect":"other"),(unsigned)SYSCLOCK_ARM11,ddRoad165[i],ddRoad165[i+1]);
 fclose(fp);
}
static struct {unsigned frames,samples;unsigned long long ticks,gpu;} lcdStats211[3][3];
static unsigned pendingKick211,pendingKind211;
extern unsigned ddWholeNearSeen155,ddWholeNearUnsafe155,ddWholeNearBusy155,ddWholeGuard157,ddWholeSpectator157,ddOnlyTires156,ddWholeNearLaunched155;
unsigned ddWheel212[4];
static unsigned cast212[5],prev212[11];
static unsigned long long sums212[3][17];
// All producers are on the main thread. Never log to SD in the frame loop.
unsigned ddCastStart212(void){return ddNow61();}
unsigned ddCastStep212(unsigned i,unsigned start){
 unsigned t=ddNow61();cast212[i]+=t-start;
 if(i==3)++cast212[4];
 return t;
}
extern unsigned ddFleetStats213[9],ddNoFleet213;
static unsigned prev213[9];
static unsigned long long counts213[3][9];
extern unsigned ddSetup214[8],ddNoSetup214;
static unsigned prev214[8];
static unsigned long long counts214[3][8];
unsigned ddDraw215[10],ddSerialDraw215;
static unsigned prev215[10];
static unsigned long long counts215[3][10];
// One producer, the main thread. FPSCR snapshots are last observed per window.
unsigned ddFP216[21];
static unsigned counts216[3][21];
static void save216(void){
 FILE*f=ddRaceOpen184("fp216.tsv","w");if(!f)return;
 fputs("window\tplan_fp\tpose_fp\tnear_fp\tplan_core\tplan_last\tplan_world\tplan_mode\tno_near\tstart_mode\talias\ttoo_few\tpose_core\tpose_mode\tpose_kart\tpose_wheel\tpose_late\tnear_mode\tnear_pending\tnear_alias\tplan_no_ix\tpose_outer\n",f);
 for(unsigned w=0;w<3;w++){
  fprintf(f,"%u",w);
  for(unsigned i=0;i<21;i++)fprintf(f,"\t%u",counts216[w][i]);
  fputc('\n',f);
 }
 fclose(f);
}
static void step212(unsigned w){
 if(w>=3){memset(counts216,0,sizeof counts216);memset(ddFP216,0,sizeof ddFP216);}
 else{
  for(unsigned i=0;i<3;i++)if(ddFP216[i]!=0xffffffffu)counts216[w][i]=ddFP216[i];
  for(unsigned i=3;i<21;i++){counts216[w][i]+=ddFP216[i];ddFP216[i]=0;}
 }
 ddFP216[0]=ddFP216[1]=ddFP216[2]=0xffffffffu;
 if(w>=3)memset(counts215,0,sizeof counts215);
 for(unsigned i=0;i<10;i++){
  unsigned n=ddDraw215[i];
  if(w<3)counts215[w][i]+=(unsigned)(n-prev215[i]);
  prev215[i]=n;
 }
 if(w>=3)memset(counts214,0,sizeof counts214);
 for(unsigned i=0;i<8;i++){
  unsigned n=ddSetup214[i];
  if(w<3)counts214[w][i]+=(unsigned)(n-prev214[i]);
  prev214[i]=n;
 }
 if(w>=3)memset(counts213,0,sizeof counts213);
 for(unsigned i=0;i<9;i++){
  const unsigned n=ddFleetStats213[i];
  if(w<3)counts213[w][i]+=(unsigned)(n-prev213[i]);
  prev213[i]=n;
 }
 unsigned a[11]={ddWholeNearSeen155,ddWholeNearUnsafe155,ddWholeNearBusy155,ddWholeGuard157,ddWholeSpectator157,ddOnlyTires156,ddWholeNearLaunched155,
    ddWheel212[0],ddWheel212[1],ddWheel212[2],ddWheel212[3]};
 if(w>=3)memset(sums212,0,sizeof sums212);
 else{
  ++sums212[w][0];
  for(unsigned i=0;i<5;i++)sums212[w][1+i]+=cast212[i];
  for(unsigned i=0;i<11;i++)sums212[w][6+i]+=(unsigned)(a[i]-prev212[i]);
 }
 memcpy(prev212,a,sizeof a);memset(cast212,0,sizeof cast212);
}
static void save215(void){
 FILE*f=ddRaceOpen184("draw215.tsv","w");if(!f)return;
 fputs("window\thz\tdisabled\tbuilds\tseat2\tseat3\tlayers\tseat_ticks\tlayer_ticks\tseat_wait\tlayer_wait\tlayer2\tlayer3\n",f);
 for(unsigned w=0;w<3;w++){
  fprintf(f,"%u\t%u\t%u",w,(unsigned)SYSCLOCK_ARM11,ddSerialDraw215);
  for(unsigned i=0;i<10;i++)fprintf(f,"\t%llu",counts215[w][i]);
  fputc('\n',f);
 }
 fclose(f);
}
static void save214(void){
 FILE*f=ddRaceOpen184("setup214.tsv","w");if(!f)return;
 fputs("window\thz\tdisabled\tattempts\tbatches\tchecks\trolls\taxes\tredos\tworker_ticks\tjoin_ticks\n",f);
 for(unsigned w=0;w<3;w++){
  fprintf(f,"%u\t%u\t%u",w,(unsigned)SYSCLOCK_ARM11,ddNoSetup214);
  for(unsigned i=0;i<8;i++)fprintf(f,"\t%llu",counts214[w][i]);
  fputc('\n',f);
 }
 fclose(f);
}
static void save213(void){
 FILE*f=ddRaceOpen184("fleet213.tsv","w");if(!f)return;
 fputs("window\thz\tdisabled\tground\teligible\tattempts\tbusy\tbatches\tkarts\tworker_ticks\tjoin_ticks\tlongjoins\n",f);
 for(unsigned w=0;w<3;w++){
  fprintf(f,"%u\t%u\t%u",w,(unsigned)SYSCLOCK_ARM11,ddNoFleet213);
  for(unsigned i=0;i<9;i++)fprintf(f,"\t%llu",counts213[w][i]);
  fputc('\n',f);
 }
 fclose(f);
}
static void save212(void){
 FILE*f=ddRaceOpen184("cores212.tsv","w");if(!f)return;
 fputs("window\thz\tframes\tkart_ticks\tdrivers_items_ticks\tground_fuse_ticks\treceiver_ticks\tbuilds\tseen\tunsafe\tbusy\tguard\tspectator\ttires_only\tlaunched\tfp_reject\tground_poll_fail\tground_poll_ok\tslot_busy\n",f);
 for(unsigned w=0;w<3;w++){
   fprintf(f,"%u\t%u",w,(unsigned)SYSCLOCK_ARM11);
   for(unsigned i=0;i<17;i++)fprintf(f,"\t%llu",sums212[w][i]);
   fputc('\n',f);
 }
 fclose(f);
}
// Separate open/closed frame samples, matched to the previous GSP
// submission using the same kick guard as lcd211. No new GPU waits.
extern unsigned outline235[2];
typedef struct {
    unsigned frames,samples;
    unsigned long long ticks,calc,draw,wait,gpu,draws,mirrorDraws,parts[5],area[2];
} MirrorRow235;
static MirrorRow235 mirrorStats235[3][4];
static unsigned kind235,pending235,last235,mark235[5],serial235,mirDraws235;
void ddMirrorMark235(unsigned k){
    if(k==7){kind235=3;return;} // Classic uses only the main pass.
    unsigned now=ddNow61();
    if(k==0||k==6){
        kind235=k==6?2:1;serial235=ddPicaDrawSerial;
    }else if(k<=5){
        mark235[k-1]+=now-last235;
        if(k==5)mirDraws235+=ddPicaDrawSerial-serial235;
    }
    last235=now;
}
static void save235(void){
    FILE*f=ddRaceOpen184("mirror235.tsv","w");if(!f)return;
    fputs("window\tkind\thz\tframes\tticks\tcalc\tdraw\twait\tgpuN\tgpuUS\tdraws\tmirrorDraws\ttrackShadow\tkarts\titems\toutline\treturn\tareaBefore\tareaAfter\n",f);
    for(unsigned w=0;w<3;w++)for(unsigned k=0;k<4;k++){
        MirrorRow235*b=&mirrorStats235[w][k];
        fprintf(f,"%u\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu",w,k,(unsigned)SYSCLOCK_ARM11,b->frames,b->ticks,b->calc,b->draw,b->wait,b->samples,b->gpu,b->draws,b->mirrorDraws);
        for(unsigned j=0;j<5;j++)fprintf(f,"\t%llu",b->parts[j]);
        fprintf(f,"\t%llu\t%llu\n",b->area[0],b->area[1]);
    }
    fclose(f);
}
// J238. Samples arrive after a successful fence, tagged with the previous
// frame's actual viewport. Ticks, in contrast, belong to the submitted frame.
extern int ddMode238;
// DD_CPU253. One decision per completed display frame. No GPU waits in cpuUs.
unsigned ddBudget253,ddHits253[4];
static struct { unsigned avg,hot,cool,hold,ignored;
  struct {unsigned frames,up,down;unsigned long long cpu,ticks,steps,hidden;} tier[4];
} cpu253;
static void cpuReset253(void){
    memset(&cpu253,0,sizeof cpu253);
    memset(ddHits253,0,sizeof ddHits253);
    ddBudget253=0;
}
static __attribute__((noinline)) void cpuFrame253(unsigned live,unsigned cpuUs,unsigned elapsed,unsigned steps,unsigned hidden){
    unsigned level=ddBudget253;
    if(!live){
        ddBudget253=cpu253.hot=cpu253.cool=cpu253.avg=cpu253.hold=0;
        return;
    }
    if(!steps||!cpuUs||cpuUs>=100000||elapsed>=SYSCLOCK_ARM11/10){
        cpu253.avg=cpu253.hot=cpu253.cool=0;
        ++cpu253.ignored;return;
    }
    ++cpu253.tier[level].frames;
    cpu253.tier[level].cpu+=cpuUs;cpu253.tier[level].ticks+=elapsed;
    cpu253.tier[level].steps+=steps;cpu253.tier[level].hidden+=hidden;
    cpu253.avg=cpu253.avg?(cpu253.avg*3+cpuUs+2)/4:cpuUs;
    if(cpu253.hold){--cpu253.hold;return;}
    cpu253.hot=(level<3&&cpu253.avg>28571&&cpuUs>28571)?cpu253.hot+1:0;
    cpu253.cool=(level&&cpu253.avg<24000&&cpuUs<24000)?cpu253.cool+1:0;
    if(cpu253.hot<3&&cpu253.cool<12)return;
    if(cpu253.hot){++cpu253.tier[level].up;++ddBudget253;cpu253.hold=3;}
    else{++cpu253.tier[level].down;--ddBudget253;cpu253.hold=6;}
    cpu253.hot=cpu253.cool=0;
}
static void cpuSave253(void){
    FILE *f=ddRaceOpen184("cpu253.tsv","w");if(!f)return;
    fputs("level\tframes\tcpuUs\tticks\thz\tsteps\thiddenTicks\tup\tdown\tignoredTotal\tplantTotal\tposeTotal\tfxTotal\troadTotal\n",f);
    for(unsigned i=0;i<4;i++){
        const __typeof__(cpu253.tier[0])*p=&cpu253.tier[i];
        fprintf(f,"%u\t%u\t%llu\t%llu\t%u\t%llu\t%llu\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
            i,p->frames,p->cpu,p->ticks,(unsigned)SYSCLOCK_ARM11,p->steps,p->hidden,
            p->up,p->down,cpu253.ignored,ddHits253[0],ddHits253[1],ddHits253[2],ddHits253[3]);
    }
    fclose(f);
}

// Battle has no race stopwatch or race log. Time only the live simulation
// and submission intervals, without starting the racing logger or DRS.
static struct {unsigned on,last,start,waitStart,busy,wait,steps,inside;} arena253;
void ddArena253(int running){
    if(!!running==arena253.on)return;
    cpuReset253();memset(&arena253,0,sizeof arena253);
    if(running){arena253.on=1;arena253.last=ddNow61();}
}
static inline void arenaPart253(unsigned i,int begin){
    if(i==1||i==2){
        if(begin){arena253.inside=1;arena253.start=ddNow61();}
        else if(arena253.inside){
            arena253.busy+=ddNow61()-arena253.start;
            arena253.steps+=(i==1);arena253.inside=0;
        }
    }else if(!i&&arena253.inside){
        if(begin)arena253.waitStart=ddNow61();
        else arena253.wait+=ddNow61()-arena253.waitStart;
    }
}
static void arenaPresent253(int hide){
    unsigned now=ddNow61();
    unsigned busy=arena253.busy>arena253.wait?arena253.busy-arena253.wait:0;
    cpuFrame253(!hide,(unsigned)((unsigned long long)busy*1000000u/SYSCLOCK_ARM11),
                now-arena253.last,arena253.steps,0);
    arena253.last=now;arena253.busy=arena253.wait=arena253.steps=arena253.inside=0;
}

static unsigned drCpu242;
unsigned drLevel238,drUsed238,drFail238;
static unsigned drHot238,drCool238,drAvg238,drHold238,drPending238,drPrev238;
typedef struct {
 unsigned frames,samples,slow,lower,raise,fail;
 unsigned long long ticks,gpu,wait,draw,calc,busy;
} DrRow238;
static DrRow238 drRows238[3][4][21];
static void drReset238(void){
 drCpu242=0;memset(drRows238,0,sizeof drRows238);
 drHot238=drCool238=drAvg238=drHold238=drLevel238=drPrev238=drPending238=drUsed238=drFail238=0;
}
static __attribute__((noinline,noclone)) void drGpu238(unsigned window,unsigned kind,unsigned level,unsigned us){
 if(window>=3||kind>=4||level>=21||!us)return;
 DrRow238 *r=&drRows238[window][kind][level];
 r->gpu+=us;++r->samples;r->slow+=us>28571;
 // Treat a missing or stalled frame as a break in the streak. Only the
 // previous submitted viewport can supply a sample for this decision.
 if(!ddMode238||level!=drLevel238||us>=100000){
  drHot238=drCool238=0;return;
 }
 drAvg238=drAvg238?(drAvg238*3+us+2)/4:us;
 if(drHold238){--drHold238;return;}
 // 35 Hz budget with headroom. Ease off when simulation and submission
 // alone consistently exceed budget. Never add GPU time to CPU time.
 unsigned target=drCpu242*9/10;
 if(target<27000)target=27000;
 if(target>30500)target=30500;
 const unsigned limit=ddMode238==3?10:20;
 drHot238=(level<limit&&drAvg238>target+1500&&us>target)?drHot238+1:0;
 drCool238=(level&&drAvg238<target-2200&&us<target-1000)?drCool238+1:0;
 if(drHot238<3&&drCool238<10)return;
 // Fit scale * sqrt(target / measured) to 5:3 pixel pairs. Compare
 // squared midpoints in integers, bounded to 3 steps down or 1 up.
 unsigned unit=80-level,goal=4*unit*unit*target;
 if(drHot238){
  unsigned floor=unit-3;
  if(floor<80-limit)floor=80-limit;
  while(unit>floor&&drAvg238*(2*unit-1)*(2*unit-1)>goal)--unit;
  drHold238=2;
 }else{
  ++unit;
  drHold238=4;
 }
 drLevel238=80-unit;
 drAvg238=drHot238=drCool238=0;
}
static void drFrame238(unsigned window,unsigned kind,const DDStartRow61*r){
 if(kind>=4||window>=3||drUsed238>=21)return;
 // A fence inside calc/draw is already in their elapsed time. Exclude it
 // from the CPU guard without changing existing raw timing columns.
 unsigned busy=(r->calc>part140.insideCalc?r->calc-part140.insideCalc:0)
              +(r->draw>insideDraw242?r->draw-insideDraw242:0);
 unsigned cpu=(unsigned)((unsigned long long)busy*1000000u/SYSCLOCK_ARM11);
 cpuFrame253(r->ms,cpu,r->ticks,r->steps,ddCatch136[1]);
 if(cpu&&cpu<100000)drCpu242=(drCpu242*7+cpu+4)/8;
 drPending238=drUsed238;
 DrRow238 *b=&drRows238[window][kind][drPending238];
 b->lower+=drUsed238>drPrev238;b->raise+=drUsed238<drPrev238;drPrev238=drUsed238;
 b->fail+=!!drFail238;
 b->busy+=busy;++b->frames;b->ticks+=r->ticks;b->calc+=r->calc;b->draw+=r->draw;b->wait+=r->wait;
}
static void drSave238(void){
 FILE*f=ddRaceOpen184("resolution238.tsv","w");if(!f)return;
 fputs("window\tkind\twidth\theight\thz\tframes\tticks\tgpuN\tgpuUS\tgpuSlow35\tcalc\tdraw\twait\tdown\tup\tfallback\tcalcDrawExFence\n",f);
 for(unsigned w=0;w<3;w++)for(unsigned k=0;k<4;k++)for(unsigned l=0;l<21;l++){
  const DrRow238*b=&drRows238[w][k][l];unsigned x=400-5*l;
  fprintf(f,"%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%u\t%llu\t%u\t%llu\t%llu\t%llu\t%u\t%u\t%u\t%llu\n",
   w,k,x,x*3/5,(unsigned)SYSCLOCK_ARM11,b->frames,b->ticks,b->samples,b->gpu,b->slow,
   b->calc,b->draw,b->wait,b->lower,b->raise,b->fail,b->busy);
 }
 fclose(f);
}

static void save211(void){
 drSave238();
 save235();
 FILE *f=ddRaceOpen184("lcd211.tsv","w");if(!f)return;
 fputs("window\tkind\thz\tframes\tticks\tgpu_n\tgpu_us\n",f);
 for(unsigned w=0;w<3;w++)for(unsigned k=0;k<3;k++){
  const __typeof__(lcdStats211[0][0])*r=&lcdStats211[w][k];
  fprintf(f,"%u\t%u\t%u\t%u\t%llu\t%u\t%llu\n",w,k,(unsigned)SYSCLOCK_ARM11,r->frames,r->ticks,r->samples,r->gpu);
 }
 fclose(f);
}
static void ddTrack123(unsigned id){
 drReset238();
 extern unsigned ddProps243[8];extern int ddView243(unsigned,const float (*)[4],const float (*)[4]);
 extern void ddResetDistance264(void);ddResetDistance264();
 ddView243(0,NULL,NULL);memset(ddProps243,0,8*sizeof(unsigned));
 ddInvalidate211();pendingKick211=0;memset(lcdStats211,0,sizeof lcdStats211);
 memset(ddRoad165,0,sizeof ddRoad165);
 memset(mirrorStats235,0,sizeof mirrorStats235);pending235=0;
 ddVisionTrack145(id);
 seen140=mask140=0;ddWorstN149=ddWorstMin149=ddWorstPosition149=0;clear140();
 memset(ddCatch136,0,sizeof ddCatch136);memset(ddPace136,0,sizeof ddPace136);memset(sums186,0,sizeof sums186);memset(sums233,0,sizeof sums233);ddAudioReset190();
 memset(ddHighlight135,0,sizeof ddHighlight135);
 memset(zones131,0,sizeof zones131);zone131=0;
 memset(cores130,0,sizeof cores130);ddRead130(3);step212(3);
 course123=id;
 memset(run123,0,sizeof(run123));
 memset(extra123,0,sizeof(extra123));
 gpuWindow123=0;
}
static void ddGpu123(void){
 if(!gpuWindow123)return;
 unsigned key=gpuWindow123-1;
 DDRun123 *s=run123+key;
 gpuWindow123=0;
 float ms=C3D_GetDrawingTime();
 if(ms>0 && ms<10000){unsigned us=(unsigned)(ms*1000.f+0.5f);
  if(pendingKick211 && pendingKick211==hwKick && key<3){
    drGpu238(key,pending235,drPending238,us);
    if(visionWatching145){MonRow218 *a=&monWin218[key][pending218];a->gpuN++;a->gpuUS+=us;}
    lcdStats211[key][pendingKind211].samples++;
    lcdStats211[key][pendingKind211].gpu+=us;
    mirrorStats235[key][pending235].samples++;mirrorStats235[key][pending235].gpu+=us;
  }
  part140.prevZone=ddGpuZone137;part140.gpuUS=us;
  ++s->gpu_n;s->gpu_us+=us;ddQueueSample137(key,ddGpuZone137,us);}
}
static void ddAdd123(const DDStartRow61 *r){
 unsigned w=r->ms?(r->ms<5000?1:2):0;
 DDRun123 *s=run123+w;
 ddRead130(w);step212(w);
 if(visionWatching145){
  pending218=ddMonitorClass218<5?ddMonitorClass218:0;
  MonRow218 *a=&monWin218[w][pending218];a->frames++;a->used+=!!ddMonitorBound218;
  for(unsigned i=0;i<6;i++){a->parts[i]+=ddParts220[i];ddParts220[i]=0;}
  a->ticks+=r->ticks;a->draw+=r->draw;a->wait+=r->wait;a->slow+=r->ticks>13405592u;
 }
 pendingKick211=hwKick;pendingKind211=lcd211.kind;
 pending235=kind235;
 drFrame238(w,pending235,r);
 MirrorRow235*mr235=&mirrorStats235[w][kind235];
 ++mr235->frames;mr235->ticks+=r->ticks;mr235->calc+=r->calc;mr235->draw+=r->draw;
 mr235->wait+=r->wait;mr235->draws+=r->draws;mr235->mirrorDraws+=mirDraws235;
 for(unsigned k=0;k<5;k++)mr235->parts[k]+=mark235[k];
 mr235->area[0]+=outline235[0];mr235->area[1]+=outline235[1];
 ++lcdStats211[w][pendingKind211].frames;lcdStats211[w][pendingKind211].ticks+=r->ticks;
 gpuWindow123=w+1;
 ddGpuZone137=(course123==36 && r->ms && zone131<5)?3+zone131:0;
 ++s->frames;
 s->ticks+=r->ticks;s->steps+=r->steps;s->wait+=r->wait;s->calc+=r->calc;s->draw+=r->draw;
 s->drivers+=r->drivers;s->fx+=r->fx;s->draws+=r->draws;s->uploads+=r->uploads;s->late+=r->late;
 s->dynamics+=extra123[0];s->targets+=extra123[1];s->second+=extra123[2];
 s->map+=extra123[3];s->objects+=extra123[4];s->karts+=extra123[5];
 s->items+=extra123[6];s->groundWait+=extra123[7];
}
extern void ddStart125(int);
extern void ddEnd125(unsigned,int);
void ddWrite125(const unsigned *hdr,const void *p,unsigned n,const void *q,unsigned m,int ta){
    char path[76];snprintf(path,sizeof path,"sdmc:/3ds/mkdd/actions125-%s-%02x.bin",ta?"tt":"gp",hdr[1]);
    FILE *file=ddRaceOpen184(path,"wb");if(!file)return;
    if(fwrite(hdr,sizeof(unsigned),4,file)==4&&fwrite(p,40,n,file)==n&&m)fwrite(q,40,m,file);
    fclose(file);
}
static unsigned tt125;
static void ddSave123(void){
 gpuWindow123=0;
 if(!course123 || !(run123[1].frames||run123[2].frames))return;
 char path[72];
 snprintf(path,sizeof path,tt125?"sdmc:/3ds/mkdd/perf125-tt-%02x.tsv":"sdmc:/3ds/mkdd/perf125-gp-%02x.tsv",course123);
 FILE *f=ddRaceOpen184(path,"w");
 if(!f)return;
 fputs("course\twindow\thz\tframes\tgpu_n\tticks\tsteps\twait\tcalc\tdraw\tdrivers\tfx\tgpu_us\tdraws\tuploads\tlate\tdynamics\ttargets\tsecond\tmap\tobjects\tkarts\titems\tgroundWait\tdspJobs\tdspTicks\tdspWait\tshadowJobs\tshadowTicks\tshadowWait\tbandJobs\tbandTicks\tbandWait\tscreenCopies\tscreenPrep\tscreenQueue\tscreenPack\tgroundJobs\tgroundReady\tgroundLate\tgroundUsed\tgroundUnequal\tgroundFP\tshadowRecords\tshadowHits\tshadowLate\tshadowCancelled\tsharedJobs\tsharedBusy\tassistBatches\tassistJobs\tdspReq\tdspCore\tmeshReq\tmeshCore\tsharesDSP\n",f);
 for(unsigned i=0;i<3;++i){
  DDRun123 *s=run123+i;
  fprintf(f,"%u\t%u\t%u\t%u\t%u",course123,i,(unsigned)SYSCLOCK_ARM11,s->frames,s->gpu_n);
  const unsigned long long v[]={s->ticks,s->steps,s->wait,s->calc,s->draw,s->drivers,s->fx,s->gpu_us,s->draws,s->uploads,s->late,s->dynamics,s->targets,s->second,s->map,s->objects,s->karts,s->items,s->groundWait};
  for(unsigned j=0;j<sizeof(v)/sizeof(*v);++j)fprintf(f,"\t%llu",v[j]);
  for(unsigned j=0;j<27;j++)fprintf(f,"\t%llu",cores130[i][j]);
  fprintf(f,"\t%d\t%d\t%d\t%d\t%d",ddWorkerRequestedCore(0),ddWorkerReportedCore(0),ddWorkerRequestedCore(1),ddWorkerReportedCore(1),ddMeshSharesDSP());
  fputc('\n',f);
 }
 fclose(f);
}

extern void ddTrial124(int);
extern unsigned ddSampleCount30,ddReuseCount30;
static int experiment124;
void ddBootRace61(unsigned id){
 ddArena253(0);cpuReset253();
 FILE *flag=fopen("sdmc:/3ds/mkdd/fullphysics.flag","rb");
 experiment124=!flag && !(id&0x10000u);
 if(flag)fclose(flag);
 ddTrial124(experiment124);
 FILE*serial213=fopen("sdmc:/3ds/mkdd/nowheel213.flag","rb");
 ddNoFleet213=serial213!=NULL;
 if(serial213)fclose(serial213);
 FILE*serial214=fopen("sdmc:/3ds/mkdd/nosetup214.flag","rb");
 ddNoSetup214=serial214!=NULL;
 if(serial214)fclose(serial214);
 FILE*serial215=fopen("sdmc:/3ds/mkdd/nodraw215.flag","rb");
 ddSerialDraw215=serial215!=NULL;
 if(serial215)fclose(serial215);
 if(!(id&0x10000u))resetShell122();
 if(!graphics&&!s61.enabled)return;
 tt125=(id>>16)&1u;ddStart125(0);ddTrack123(id&0xffffu);
 unsigned tmp[4];ddDiff61(tmp);snapshotShell161(baseShell161);s61.live=1;s61.last=ddNow61();
}
int ddLive61(void){return s61.live;}
void ddSpot61(unsigned frame,unsigned phase,int lap,unsigned ms){
 if(!s61.live)return;
 s61.marked=1;s61.row.frame=frame;s61.row.phase=phase;s61.row.lap=(unsigned)lap;s61.row.ms=ms;
}
static unsigned since61[13];
extern unsigned ddVisionClockActive148,ddRaceLogicTick148;
void ddSection61(unsigned i,int begin){
 if(i==1&&begin&&ddVisionClockActive148)++ddRaceLogicTick148;
 if(!s61.live){if(arena253.on)arenaPart253(i,begin);return;}
 unsigned now=ddNow61();
 if(begin){since61[i]=now;mask140|=1u<<i;return;}
 mask140&=~(1u<<i);
 unsigned dt=now-since61[i];
 if(ddIntermediateStep){
  if(i==1){++ddCatch136[0];ddCatch136[1]+=dt;}
  else if(i==5)ddCatch136[2]+=dt;
  else if(i>=7 && i<=11)ddCatch136[i-4]+=dt;
  else if(i==4)ddCatch136[8]+=dt;
 }
 switch(i){
 case 0:
  if(mask140&(1u<<1))part140.insideCalc+=dt;
  if(mask140&(1u<<2))insideDraw242+=dt;
  if(mask140&(1u<<9))part140.insideObj+=dt;
  s61.row.wait+=dt;break;
 case 1:s61.row.calc+=dt;++s61.row.steps;break;
 case 2:s61.row.draw+=dt;break;
 case 3:s61.row.drivers+=dt;break;
 case 4:s61.row.fx+=dt;break;
 default:extra123[i-5]+=dt;break;
 }
}
static void ddPresent61(int hide){
 if(!s61.live){if(arena253.on)arenaPresent253(hide);return;}
 unsigned now=ddNow61(),delta[4];ddDiff61(delta);
 if(!hide&&s61.marked){
  DDStartRow61 *r=&s61.row;
  r->ticks=now-s61.last;r->draws=delta[0];r->uploads=delta[1];r->pressure=delta[2];r->late=delta[3];
  if(ddLowerUI)ddGPU186[1][0]+=ddPicaDrawSerial-lowerBase186;
  ddGPU186[0][0]=delta[0]-ddGPU186[1][0];
  countPace136(r->ms?(r->ms<5000?1:2):0,r);
  if(course123==36 && r->ms && zone131<5)countPace136(3+zone131,r);
  record140(r);ddWorstRecord149(r);ddAdd123(r);if(course123==36&&r->ms)addZone131(r);zone131=0;
  if(s61.enabled&&s61.post<384){
  s61.history[s61.cursor]=*r;s61.cursor=(s61.cursor+1)&511u;
  if(s61.length<512)++s61.length;
  if(r->ms)++s61.post;
  }
 }
 memset(ddCatch136,0,sizeof ddCatch136);
 memset(extra123,0,sizeof(extra123));
 snapshotShell161(baseShell161);clear140();ddWorstPosition149=0;s61.last=now;s61.marked=0;s61.row=(DDStartRow61){0};
}
// DD_STUDIO300. Schedule at RaceApp destruction, including battle and
// demos with no s61 session. GPU memory is owned by the render thread.
static unsigned retire300;
extern int ddMenuPages300(void);
extern void ddResetMenuGX300(void),ddResetRank187(void);
__attribute__((noinline)) void ddMenuFence300(void){
    if(!__atomic_exchange_n(&retire300,0,__ATOMIC_ACQ_REL))return;
    ddInvalidate211();
    ddResetRank187();
    ddResetMenuGX300();
    if(!ddMenuPages300())__atomic_store_n(&retire300,1,__ATOMIC_RELEASE);
}
void ddFlushRace61(void){
 __atomic_store_n(&retire300,1,__ATOMIC_RELEASE);
 ddArena253(0);ddBudget253=0;
 ddVisionCancel145();
 ddFlareDrop140(NULL);
 if(s61.live){
  ddInvalidate211();ddEnd125(course123,tt125);
  ddTrial124(0);
 }
 if(!s61.live&&!s61.enabled)return;
 s61.live=0;
 s61.enabled=0;
 s61.marked=s61.length=s61.cursor=s61.post=0;s61.row=(DDStartRow61){0};
}

void ddStopGraphics(void){
    ddFlushRace61();
    ddPicaResident(NULL);
    if(hookInstalled){aptUnhook(&timingHook);hookInstalled=0;}
    __atomic_store_n(&stopping,1,__ATOMIC_RELEASE);
    LightLock_Lock(&homeWaitLock);CondVar_Broadcast(&homeReady);LightLock_Unlock(&homeWaitLock);
    ddSignalVI();
    if(watch286){
        SET286(watching286,0);LightEvent_Signal(&arm286);
        threadJoin(watch286,U64_MAX);threadFree(watch286);watch286=NULL;
    }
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
        ddShimmerExit();ddFogExit();ddShadowOverlayExit();ddInputReap155(1);ddFenceCourse157(1);ddEyeAll159();
        ddReleaseMeshes();
        ddTextureExit();
        if(lower)C3D_RenderTargetDelete(lower);lower=NULL;if(top)C3D_RenderTargetDelete(top);
        if(installed)shaderProgramFree(&program);
        if(shader)DVLB_Free(shader);
        C3D_Fini();
    }
    ddPair8Page(0);
    if(vertices)linearFree(vertices);
    top=NULL;shader=NULL;vertices=NULL;installed=graphics=0;
    ddMkddCpuMode(0);gfxExit();
}
int ddStartGraphics(void){
    ddHWMark("J66 01 main / gfxInit");
    gfxInitDefault();
    if(!hwPreflight()){gfxExit();return 0;}
    if(hwLogReady)ddEnable61();ddHWMark("06 CPU / C3D");ddMkddCpuMode(1);
    gfxSet3D(false);
    stopping=0;
    // Luigi Circuit intro exceeds 90% of 512 KiB before the grid shot.
    graphics=C3D_Init(0x180000);
    if(!graphics)goto fail;
    ddHWMark("07 shader / targets");
    shader=DVLB_ParseFile((u32 *)directShader,sizeof directShader);
    if(!shader||!shader->numDVLE)goto fail;
    if(R_FAILED(shaderProgramInit(&program)))goto fail;
    installed=1;
    if(R_FAILED(shaderProgramSetVsh(&program,&shader->DVLE[0])))goto fail;
    top=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    vertices=linearAlloc(VERTICES*sizeof *vertices);
    lower=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    if(!lower||!top||!vertices)goto fail;
    C3D_RenderTargetSetOutput(lower,GFX_BOTTOM,GFX_LEFT,OUTPUT_FLAGS);
    C3D_RenderTargetSetOutput(top,GFX_TOP,GFX_LEFT,OUTPUT_FLAGS);
    ddPicaResident(&program);
    // Submit a clear and transfer without shader or game geometry. Verify
    // GPU queue retirement before initializing the asynchronous VI worker.
    ddHWMark("07a clear and transfer");
    if(!C3D_FrameBegin(0))goto fail;
    C3D_RenderTargetClear(top,C3D_CLEAR_ALL,0xff,0);
    C3D_FrameDrawOn(top);
    C3D_FrameEnd(0);hwPostKick();hwWaitQueue();hwPostWait();
    hwScreen=0;
    gfxSetScreenFormat(GFX_BOTTOM,GSP_BGR8_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM,true);
    ddPair8Page(1);
    aptHook(&timingHook,resetOnWake,NULL);hookInstalled=1;
    return 1;
fail:
    hwStop("Graphics setup failed");
    ddStopGraphics();
    return 0;
}
// FrameBegin(0) waits for the previous GPU queue, without a second VI wait.
// Reserve this begin for the next frame if GXDrawDone asks for the fence first.
void ddFence(void){
    if(!active&&graphics){
        ddPhase286(31);ddSection61(0,1);hwWaitQueue();ddPhase286(32);
        if(s61.live&&course123==36){
            unsigned mid=ddNow61();
            if(!part140.fences){
                part140.lead=since61[0]-s61.last;
                part140.before=s61.row.steps;
            }
            part140.fences++;
            part140.polls+=sleeps140;
            part140.polled+=mid-since61[0];
        }
        active=C3D_FrameBegin(0);ddPhase286(33);ddSection61(0,0);
        if(active){ddEyeNew159();ddGpu123();hwPostWait();ddCaptureComplete();ddFenceCourse157(0);}
    }
}
unsigned ddMonUseSerial194(unsigned*completed){
 // The existing successful post-wait is the only completion signal. No new wait or clock.
 if(!graphics||!active||!completed||!hwKick||hwKick!=hwRetired||hwKick==~0u)return 0;
 *completed=hwRetired;return hwKick+1u;
}
// DD_J287. Consume the first post-APT state replay by itself. No draw,
// fill, transfer, presentation, game frame serial or simulated completion.
extern void C3Di_UpdateContext(void);
static __attribute__((noinline,noclone)) void prime287(void){
    if(!pending287)return;
    if(!graphics || !active || !top || !lower || !vertices ||
       !program.vertexShader || program.geometryShader || top->used || lower->used ||
       gpuCmdBufOffset || __C3D_Context.numEntries){
        SET286(stage287,9);
        return;
    }
    // Match pica.c's direct four-input format. Never replay a buffer
    // descriptor from the previous frame (the resource may be retired).
    C3D_BufInfo buf;
    BufInfo_Init(&buf);
    if(BufInfo_Add(&buf,vertices,sizeof *vertices,4,0x3210)<0){
        SET286(stage287,10);
        return;
    }
    ddPhase286(40);
    C3D_SetFrameBuf(&top->frameBuf);
    C3D_SetViewport(0,0,240,400);
    C3D_BindProgram(&program);
    const C3D_AttrInfo direct={{0x0000b7db,0x3ff00000},0x3210,4};
    C3D_SetAttrInfo((C3D_AttrInfo *)&direct);
    C3D_SetBufInfo(&buf);
    // The direct program has no geometry stage. Do not submit the GSH
    // bool write added by APT while restoring a vertex-only program.
    C3D_BoolUnifsDirty[GPU_GEOMETRY_SHADER]=false;
    C3D_BoolUnifs[GPU_VERTEX_SHADER]=0;
    C3D_BoolUnifsDirty[GPU_VERTEX_SHADER]=true;
    for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
    C3D_TexEnvSrc(C3D_GetTexEnv(0),C3D_Both,GPU_PRIMARY_COLOR,0,0);
    C3Di_UpdateContext();
    SET286(primeWords287,gpuCmdBufOffset);
    SET286(stage287,1);
    ddPhase286(41);
    C3D_FrameEnd(0);
    active=0;
    ddPhase286(42);
    hwWaitQueue();
    SET286(stage287,2);
    ddPhase286(43);
    active=C3D_FrameBegin(0);
    if(active){
        pending287=0;
        SET286(stage287,3);
    }
}
int ddStartFrame(unsigned long color,unsigned long z,unsigned long dimensions){
    ddFence();
    if(!active||!dimensions)return 0;
    if(__atomic_load_n(&retire300,__ATOMIC_ACQUIRE))ddMenuFence300();
    if(__atomic_exchange_n(&refresh284,0,__ATOMIC_ACQ_REL)){
        ddInvalidate211();
        ddPhase286(34);ddRefreshUI284();
        prime287();
        if(!active){SET286(refresh284,1);return 0;}
        ddPhase286(35);
    }
    C3D_RenderTargetClear(top,C3D_CLEAR_ALL,color,z);ddInputReap155(0);
    ddReleaseMeshes();
    ddPicaSize(dimensions);
    drUsed238=drFail238=0;
    kind235=mirDraws235=outline235[0]=outline235[1]=0;memset(mark235,0,sizeof mark235);
    ddLowerUI=0;memset(ddGPU186,0,sizeof ddGPU186);memset(ddBlend233,0,sizeof ddBlend233);
    lcd211.pending=lcd211.valid&&s61.live;
    lcd211.z=z;lcd211.valid=lcd211.used=lcd211.kind=lcd211.permit=0;
    if(!lcd211.pending)C3D_RenderTargetClear(lower,C3D_CLEAR_ALL,0xff,z);
    if(!C3D_FrameDrawOn(lower))return 0;
    if(!C3D_FrameDrawOn(top)||!ddPicaBegin(&program,vertices,VERTICES))return 0;
    ddCaptureBegin(top,dimensions);
    ddRecordClear(color,z);
    return 1;
}
// FrameBegin fences drawing, but the display controller can still have a
// pending swap. Protect the movie-to-title white transition only. Do not
// consume a VBlank event owned by videoClock or advance the emulated VI.
static unsigned white179;
void ddMovieWhite179(void){white179=2;}
void ddWhiteDraw179(void){if(white179)white179=2;}
static __attribute__((noinline)) void waitWhite179(void){
    --white179;
    const u64 start=svcGetSystemTick();
    while(gspIsPresentPending(GSP_SCREEN_TOP)||gspIsPresentPending(GSP_SCREEN_BOTTOM)){
        if(svcGetSystemTick()-start>=SYSCLOCK_ARM11/30u)break;
        svcSleepThread(100000);
    }
}
void ddFinishFrame(int hide){
    ddCaptureEnd();
    ddBind(NULL,NULL,0);
    if(!active){if(ddWorkerTraceArmed)ddWorkerTraceEnd(0,1,SYSCLOCK_ARM11);return;}
    // If no HUD ran (e.g. replay), never present the old standings.
    clear211();
    if(hide){
        ddInvalidate211();
        C3D_FrameSplit(0);
        C3D_RenderTargetClear(lower,C3D_CLEAR_COLOR,0xff,0);C3D_RenderTargetClear(top,C3D_CLEAR_COLOR,0xff,0);
    }
    if(white179)waitWhite179();
    if(READ286(watching286))SET286(frameWords287,gpuCmdBufOffset);
    ddPhase286(36);C3D_FrameEnd(0);ddPhase286(37);ddVisionDidEndFrame145();
    hwPostKick();hwProgress(hide);ddPresent61(hide);
    if(ddWorkerTraceArmed)ddWorkerTraceEnd(svcGetSystemTick(),hide,SYSCLOCK_ARM11);
    active=0;
}

// DDO5 appends seven 3-bit choices before the checksum. Zero delegates to PAL.
unsigned ddCPU246;
// Stable 1-based API for Battle. No sorting or GP promotions in this view.
// 1 Ultra, 2 Pro, 3 Hard, 4 Mid, 5 Easy. Invalid slot returns zero.
unsigned ddCPUDefault246(unsigned slot){
    if(!slot||slot>7)return 0;
    unsigned bits=(2u|(2u<<3)|(3u<<6)|(4u<<9)|(4u<<12)|(4u<<15)|(5u<<18));
    return (bits>>(3*(slot-1)))&7u;
}
unsigned ddCPUSlot246(unsigned slot){
    if(!slot||slot>7)return 0;
    return ddCPU246?((ddCPU246>>(3*(slot-1)))&7u):ddCPUDefault246(slot);
}
static int validCPU246(unsigned bits){
    if(!bits)return 1;
    for(int i=0;i<7;i++,bits>>=3)if(!(bits&7)||(bits&7)>5)return 0;
    return !bits;
}
extern int ddEnsure245(void);
#define OPTIONS163 "sdmc:/3ds/mkdd/saves/options163."
static unsigned sum245(const unsigned char*d){
 unsigned x=2166136261u;for(int i=0;i<(d[3]=='5'?16:12);i++)x=(x^d[i])*16777619u;return x;
}
static int valid245(unsigned v,unsigned tracks){
 return v<768&&(v&255)<192&&!(v&32)&&!(tracks&(tracks>>1)&0x55555555u);
}
static int slot163(const char *path,unsigned *tracks,unsigned *colors){
    *colors=0;
    FILE*f=fopen(path,"rb");if(!f)return -1;
    unsigned char d[20]={0};unsigned n=fread(d,1,sizeof d,f);
    int ok=fgetc(f)==EOF&&!ferror(f);fclose(f);
    if(!ok||memcmp(d,"DDO",3))return -1;
    if((n==16&&d[3]=='4')||(n==20&&d[3]=='5')){
        unsigned value=d[5]|(d[6]<<8),hash;
        if(d[3]=='5'){
            memcpy(colors,d+12,4);
            if(!validCPU246(*colors))return -1;
        }
        memcpy(tracks,d+8,4);memcpy(&hash,d+n-4,4);
        if(hash!=sum245(d)||!valid245(value,*tracks))return -1;
        // DD_SHADOW271: old ON already included local light sources.
        unsigned flags=d[3]=='5'?d[7]:0;
        if(flags>3||((flags&2)&&!(value&8)))return -1;
        return ((int)d[4]<<13)|value|((flags&1)?32:0)|((value&8)&&!(flags&2)?4096:0);
    }
    if(n!=8||d[3]<'1'||d[3]>'3'||d[5]>=192||
       (d[3]!='1'&&(d[5]&32))||d[6]+d[4]!=255||
       (unsigned char)(d[7]+d[5])!=(d[3]=='3'?63:d[3]=='2'?127:255))return -1;
    *tracks=(d[5]&32)?0x55555555u:0;
    return ((int)d[4]<<13)|((d[5]&32)?256:(d[3]-'1')<<8)|(d[5]&~32u)|((d[5]&8)?4096:0);
}
static int latest163(int a,int b){
    return b>=0&&(a<0||(((b>>13)-(a>>13))&255)==1);
}
unsigned ddTracks245;
int ddOptions163Read(void){
    if(!ddEnsure245())return -1;
    unsigned x=0,y=0,c=0,d=0;
    int a=slot163(OPTIONS163 "a",&x,&c),b=slot163(OPTIONS163 "b",&y,&d),last=latest163(a,b);
    int v=last?b:a;
    if(v>=0){ddTracks245=last?y:x;ddCPU246=last?d:c;}
    return v<0?-1:v&5119;
}
int ddWrite246(unsigned value,unsigned tracks,unsigned colors){
    if(!validCPU246(colors))return 0;
    if(((value&4096)&&!(value&8))||!valid245(value&~4128u,tracks)||!ddEnsure245())return 0;
    unsigned x,c;
    int a=slot163(OPTIONS163 "a",&x,&c),b=slot163(OPTIONS163 "b",&x,&c),last=latest163(a,b);
    int v=last?b:a;unsigned char seq=v<0?0:(v>>13)+1;
    unsigned char d[20]={'D','D','O','5',seq,value&223,(value>>8)&3,((value>>5)&1)|((value&4104)==8?2:0)};
    memcpy(d+8,&tracks,4);memcpy(d+12,&colors,4);unsigned hash=sum245(d);memcpy(d+16,&hash,4);
    const char*path=last||a<0?OPTIONS163 "a":OPTIONS163 "b";
    FILE*f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(d,1,sizeof d,f)==sizeof d;
    return fclose(f)==0&&ok&&slot163(path,&x,&c)==((int)seq<<13|value)&&x==tracks&&c==colors;
}

int ddOptions163Write(unsigned value,unsigned tracks){
    return ddWrite246(value,tracks,ddCPU246);
}

// DD_MENU291: a cursor hint only. Keep it independent of options and card data.
#define MENU291 "sdmc:/3ds/mkdd/saves/menu291."
static int readMenu291(const char *path){
    unsigned char b[8];
    FILE *f=fopen(path,"rb");if(!f)return -1;
    int ok=fread(b,1,8,f)==8&&fgetc(f)==EOF&&!ferror(f);fclose(f);
    if(!ok||memcmp(b,"DDM1",4)||b[4]+b[6]!=255||b[5]+b[7]!=255||b[5]>=48)return -1;
    return (b[4]<<8)|b[5];
}
static int lastMenu291(int *which){
    int a=readMenu291(MENU291 "a"),b=readMenu291(MENU291 "b");
    *which=b>=0&&(a<0||(((b>>8)-(a>>8))&255)==1);
    return *which?b:a;
}
int ddMenuRead291(void){
    int which;
    if(!ddEnsure245())return -1;
    int v=lastMenu291(&which);
    return v<0?-1:v&255;
}
int ddMenuWrite291(unsigned value){
    if(value>=48||!ddEnsure245())return 0;
    int which,prev=lastMenu291(&which);
    if(prev>=0&&(prev&255)==value)return 1;
    unsigned char seq=prev<0?0:((prev>>8)+1)&255;
    unsigned char b[8]={'D','D','M','1',seq,value,255-seq,255-value};
    const char *path=which||prev<0?MENU291 "a":MENU291 "b";
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(b,1,8,f)==8;
    return fclose(f)==0&&ok&&readMenu291(path)==((seq<<8)|value);
}

// DD_CUSTOM260: snapshots are independent of options163, including B/Start.
// One packed 2-bit value per course. The all-ones sentinel is never valid.
unsigned ddCustom260=~0u;
#define CUSTOM260 "sdmc:/3ds/mkdd/saves/custom260."
static unsigned checksum260(const unsigned char *p){
    unsigned h=2166136261u;
    for(int i=0;i<12;i++)h=(h^p[i])*16777619u;
    return h;
}
static int read260(const char *path,unsigned *tracks){
    unsigned char d[16];
    FILE *f=fopen(path,"rb");if(!f)return -1;
    int ok=fread(d,1,sizeof d,f)==sizeof d&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);
    if(!ok||memcmp(d,"DDC1",4))return -1;
    unsigned v,h;
    memcpy(&v,d+8,4);memcpy(&h,d+12,4);
    if(h!=checksum260(d)||!valid245(0,v))return -1;
    *tracks=v;
    return d[4];
}
static int current260(unsigned *tracks,int *last){
    unsigned x=0,y=0;
    int a=read260(CUSTOM260 "a",&x),b=read260(CUSTOM260 "b",&y);
    *last=b>=0&&(a<0||((b-a)&255)==1);
    int seq=*last?b:a;
    *tracks=seq<0?~0u:(*last?y:x);
    return seq;
}
void ddReadCustom260(void){
    int last;
    current260(&ddCustom260,&last);
}
int ddSaveCustom260(unsigned tracks){
    if(!valid245(0,tracks)||!ddEnsure245())return 0;
    int last;unsigned check;
    unsigned char seq=(unsigned char)(current260(&check,&last)+1);
    const char *path=(last||check==~0u)?CUSTOM260 "a":CUSTOM260 "b";
    unsigned char d[16]={'D','D','C','1',seq,0,0,0};
    memcpy(d+8,&tracks,4);unsigned sum=checksum260(d);memcpy(d+12,&sum,4);
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(d,1,sizeof d,f)==sizeof d;
    if(fclose(f)!=0||!ok||read260(path,&check)!=seq||check!=tracks)return 0;
    ddCustom260=tracks;
    return 1;
}
