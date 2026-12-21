// Optional SD trace for normal game startup. Only the main thread writes.
// State changes and sparse heartbeats survive a hang without per-frame I/O.
static FILE *ddTraceFile;
#include <string.h>
// One-shot script. Use scene ticks, independent of host time and HID sampling rate.
#define DD_SD "sdmc:/3ds/mkdd/"
static struct {char scene[16];int state;unsigned first,end,keys;int x,shot;} steps[96];
static unsigned stepCount,fullGP;
static unsigned replayInput;
unsigned ddReplay(short *axes){
    unsigned v=__atomic_load_n(&replayInput,__ATOMIC_ACQUIRE);
    if(v>>16)axes[0]=(short)(v>>16);
    return v&65535;
}
int ddNoHeat=1;
static u64 stamp[24],total[24];
void ddMark(int tag){
    unsigned i=tag/2;
    u64 now=svcGetSystemTick();
    if(tag&1)total[i]+=now-stamp[i];else stamp[i]=now;
}
static void ddLoadReplay(void){
    FILE *f=fopen(DD_SD "dd-run.txt","r");
    if(!f)return;
    while(stepCount<96){
        __typeof__(steps[0]) *p=&steps[stepCount];
        if(fscanf(f,"%15s%d%u%u%u%d%d",p->scene,&p->state,&p->first,&p->end,&p->keys,&p->x,&p->shot)!=7)break;
        if(!strcmp(p->scene,"fullgp"))fullGP=1;
        if(!strcmp(p->scene,"heat"))ddNoHeat=0;
        ++stepCount;
    }
    fclose(f);
    remove(DD_SD "dd-run.txt");
    if(ddTraceFile)fprintf(ddTraceFile,"replay steps=%u\n",stepCount);
}
static void ddStep(const char *scene,int state,unsigned tick){
    if(!stepCount)return;
    unsigned v=0;
    for(unsigned i=0;i<stepCount;i++){
        __typeof__(steps[0]) *p=&steps[i];
        if(tick<p->first||tick>=p->end||state!=p->state||strcmp(scene,p->scene))continue;
        v|=(p->keys&65535)|((unsigned)p->x<<16);
        if(tick==p->first&&p->shot>0){
            char path[96];
            snprintf(path,sizeof path,DD_SD "dd-shot-%d.bgr",p->shot);
            u16 w,h;
            u8 *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
            if(fb&&w*h==400*240){
                FILE *f=fopen(path,"wb");
                if(f){
                    // Read GPU-backed pages through the guest CPU before SD DMA.
                    u8 buf[2048];
                    for(unsigned off=0;off<3*w*h;){
                        unsigned n=3*w*h-off;
                        if(n>sizeof buf)n=sizeof buf;
                        memcpy(buf,fb+off,n);
                        if(fwrite(buf,1,n,f)!=n)break;
                        off+=n;
                    }
                    fclose(f);
                }
            }
        }
    }
    __atomic_store_n(&replayInput,v,__ATOMIC_RELEASE);
}
void ddRaceTrace(const char *where,int state,int detail){
    static const char *last;
    static int previous;
    static unsigned count;

    if(!last){ddTraceFile=fopen(DD_SD "native-progress.log","w");ddLoadReplay();}
    if(where!=last||state!=previous)count=0;
    last=where;previous=state;
    if(ddTraceFile && count%300==0){
        fprintf(ddTraceFile,"%llu %s state=%d ticks=%u detail=%d\n",
                (unsigned long long)osGetTime(),where,state,count,detail);
        fflush(ddTraceFile);
    }
    ddStep(where,state,count);
    ++count;
}

extern unsigned ddPicaDrawSerial,ddPicaRejected;
extern float C3D_GetCmdBufUsage(void);
static unsigned lastDraw,lastReject,presentations;
static int lastHide;
static float lastUsage;
void ddTracePresent(int hide){
    ++presentations;
    lastHide=hide;
    lastUsage=C3D_GetCmdBufUsage();
}
void ddTraceRace(int phase,int frame,int fade,int chapter,const float *pos,const float *drive,const int *grid){
    static int lastPhase=-1,lastChapter=-1;
    static unsigned ticks;
    static u64 start;
    u64 now=svcGetSystemTick();
    if(!(ticks%30)){
        if(ticks&&ddTraceFile){
            double us=1000000.0/(30.0*SYSCLOCK_ARM11);
            fprintf(ddTraceFile,"perf tick=%u heat=%d frame_us=%u draw=%u calc=%u begin=%u end=%u frames=%u\n",
                ticks,!ddNoHeat,(unsigned)((now-start)*us),(unsigned)(total[0]*us),
                (unsigned)(total[1]*us),(unsigned)(total[2]*us),(unsigned)(total[3]*us),presentations);
        }
        if(ticks&&ddTraceFile){
            extern unsigned ddTextureUploads,ddTextureHits,ddTexturePressure,ddTextureStarved;
            static unsigned hits,uploads;
            fprintf(ddTraceFile,"textures_us=%u hits=%u uploads=%u pressure_total=%u starved_total=%u\n",(unsigned)(total[23]*(1000000.0/(30.0*SYSCLOCK_ARM11))),ddTextureHits-hits,ddTextureUploads-uploads,ddTexturePressure,ddTextureStarved);
            extern unsigned ddCacheFull,ddNoCopy,ddPageFail,ddLookupFail;
            fprintf(ddTraceFile,"cache full=%u copy=%u upload=%u lookup=%u\n",ddCacheFull,ddNoCopy,ddPageFail,ddLookupFail);
            hits=ddTextureHits;uploads=ddTextureUploads;
            static const int ids[]={18,21,19,22,20,4,5,6,7,9,11,12,14,17};
            fprintf(ddTraceFile,"stages_us tick=%u",ticks);
            for(int j=0;j<14;j++)fprintf(ddTraceFile," %u",(unsigned)(total[ids[j]]*(1000000.0/(30.0*SYSCLOCK_ARM11))));
            fputc('\n',ddTraceFile);
        }
        presentations=0;
        memset(total,0,sizeof total);
        start=now;
    }
    unsigned draws=ddPicaDrawSerial-lastDraw,rejects=ddPicaRejected-lastReject;
    lastDraw=ddPicaDrawSerial;lastReject=ddPicaRejected;
    if(ddTraceFile&&(ticks%30==0||phase!=lastPhase||chapter!=lastChapter)){
        if(ticks==990||ticks==1110||ticks==1200){
            fprintf(ddTraceFile,"grid tick=%u count=%d",ticks,grid[0]);
            for(int i=0;i<grid[0]&&i<8;i++){
                const int *k=grid+1+i*5;
                fprintf(ddTraceFile," %d,%d:%d,%d,%d",k[0],k[1],k[2],k[3],k[4]);
            }
            fputc('\n',ddTraceFile);
        }
        if(ticks>=990&&ticks%30==0){
            fprintf(ddTraceFile,"inputs tick=%u",ticks);
            for(int i=0;i<grid[0]&&i<8;i++){
                const int *k=grid+41+i*7;
                fprintf(ddTraceFile," %x/%d/%d/%d/%d/%d/%d",k[0],k[1],k[2],k[3],k[4],k[5],k[6]);
            }
            fputc('\n',ddTraceFile);
        }
        if(ticks>=990||!ticks){
            fprintf(ddTraceFile,"drive tick=%u",ticks);
            for(int i=0;i<20;i++)fprintf(ddTraceFile," %d",(int)(drive[i]*1000.f));
            fputc('\n',ddTraceFile);
        }
        fprintf(ddTraceFile,"race tick=%u phase=%d frame=%d fade=%d chapter=%d pos=%d/%d/%d hide=%d draws=%u reject=%u cmd=%d%%\n",
                ticks,phase,frame,fade,chapter,(int)pos[0],(int)pos[1],(int)pos[2],lastHide,
                draws,rejects,(int)(lastUsage*100));
        fflush(ddTraceFile);
    }
    ddStep("race",0,ticks);
    if(fullGP){
        static unsigned resultAge,finishAge;
        // The sample precedes calcRace. Capture the first real event only,
        // then restore normal pad replay below before the next logic tick.
        extern int ddReadDriverPose(int *);
        static int prevClip=-1;
        static unsigned exchangeStart,throwStart,slotStart,panelStart;
        if(chapter==5){
            if(!slotStart&&(grid[130]==-2||grid[131]==-2))slotStart=ticks;
            if(slotStart&&ticks-slotStart<=151)ddStep("roulette",0,ticks-slotStart);
            if(grid[132]==7||grid[132]==8){
                if(!panelStart)panelStart=ticks;
                if(ddTraceFile)fprintf(ddTraceFile,"panel tick=%u attr=%d boost=%d\n",ticks,grid[132],grid[133]);
            }
            if(panelStart&&ticks-panelStart<=3)ddStep("panel",0,ticks-panelStart);
        }
        int pose[8];
        if(chapter==5&&ddReadDriverPose(pose)){
            if(ddTraceFile&&(pose[2]!=prevClip||pose[2]==5||(pose[2]>=23&&pose[2]<=26))){
                fprintf(ddTraceFile,"pose tick=%u rear=%d/%d/%d/%d front=%d/%d/%d/%d\n",
                    ticks,pose[0],pose[1],pose[2],pose[3],pose[4],pose[5],pose[6],pose[7]);
            }
            prevClip=pose[2];
            if(!exchangeStart&&pose[2]==5)exchangeStart=ticks;
            if(!throwStart&&pose[2]>=23&&pose[2]<=26)throwStart=ticks;
            if(exchangeStart&&ticks-exchangeStart<=42)ddStep("exchange",0,ticks-exchangeStart);
            if(throwStart&&ticks-throwStart<=24)ddStep("throw",0,ticks-throwStart);
        }
        if(ticks>=1040){
            unsigned keys=(unsigned)grid[106];
            if(chapter==5&&ticks%45==0)keys|=1u<<10; // 3DS X
            __atomic_store_n(&replayInput,keys,__ATOMIC_RELEASE);
        }
        static int prev[3]={-3,-3,-3};
        if(ddTraceFile&&memcmp(prev,grid+129,sizeof prev)){
            memcpy(prev,grid+129,sizeof prev);
            fprintf(ddTraceFile,"hands tick=%u rear=%d seat0=%d seat1=%d\n",ticks,prev[0],prev[1],prev[2]);
        }
        if(grid[101])ddStep("finish",0,finishAge++);
        if(grid[102])ddStep("result",0,resultAge++);
        if(ddTraceFile&&(!(ticks%60)||resultAge==32||finishAge==1)){
            fprintf(ddTraceFile,"progress tick=%u",ticks);
            for(int j=121;j<129;j++)fprintf(ddTraceFile," %d",grid[j]);
            fputc('\n',ddTraceFile);
            fprintf(ddTraceFile,"sus tick=%u",ticks);
            for(int j=110;j<121;j++)fprintf(ddTraceFile," %d",grid[j]);
            fputc('\n',ddTraceFile);
            fprintf(ddTraceFile,"gp tick=%u lap=%d/%d dist=%d rank=%d goal=%d result=%u ms=%d points=%d cars=%d pad=%d times=%d,%d,%d\n",
                ticks,grid[97],grid[98],grid[99],grid[100],grid[101],resultAge,grid[103],grid[104],grid[105],grid[106]>>16,grid[107],grid[108],grid[109]);
            fflush(ddTraceFile);
        }
    }
    ++ticks;lastPhase=phase;lastChapter=chapter;
}
// Avoid stdio and allocation while handling a platform panic.
void __real_svcBreak(UserBreakType reason);
void __wrap_svcBreak(UserBreakType reason){
    char msg[]="DD native svcBreak LR=00000000\n";
    unsigned lr=(unsigned)__builtin_return_address(0);
    for(int i=0;i<8;i++)msg[sizeof(msg)-3-i]="0123456789abcdef"[(lr>>(i*4))&15];
    svcOutputDebugString(msg,sizeof(msg)-1);
    static int recorded;
    if(!__atomic_exchange_n(&recorded,1,__ATOMIC_RELAXED)&&ddTraceFile){
        fwrite(msg,1,sizeof(msg)-1,ddTraceFile);
        fflush(ddTraceFile);
    }
    __real_svcBreak(reason);
}
