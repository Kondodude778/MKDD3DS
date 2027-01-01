// Opt-in SD trace. File existence is checked once per course load. No
// logging or memory scans per frame when disabled. Never retains a model.
#include <stdio.h>
#include <string.h>
#include "texture.h"
extern unsigned ddPicaDrawSerial,ddPicaRejected,ddShapeRejected,ddTexturePressure,ddTextureStarved;
#define FLAG "sdmc:/3ds/mkdd/course-render.flag"
#define LOG "sdmc:/3ds/mkdd/course-render.log"
int ddCourseTraceEnabled;
static unsigned course,mat,shape,part,active,seen[3][32],reported,peak,prevP,prevS,globalFail;
static unsigned positive[32],initialDraw;static const char *label;static const void *owner;
static struct {const void *owner;unsigned mat,shape;} objects[192];static unsigned objectCount;

static int stage;static int visMode[2],visWalk[2];
// One bounded numerical report per enabled course. System tick is the guest
// clock: no inference about physical hardware or the emulator's host FPS.
extern int ddWorkerRequestedCore(unsigned),ddWorkerReportedCore(unsigned),ddWorkerProofInfo(unsigned,unsigned),ddMeshSharesDSP(void);
extern unsigned ddMeshWorkScheduled,ddMeshWorkHits,ddMeshWorkLate,ddMeshWorkCancelled,ddMeshSharedBatches,ddMeshSharedBusy;
int ddWorkerTraceArmed;
unsigned ddTraceAudioJobs;
static unsigned wtFrame,wtMs,wtFirst,wtFirstMs,wtLast,wtLastMs,wtN,wtSkipped,wtMark;
static unsigned wtStart[7];static unsigned long long wtTick,wtTimes[64];
static void wtRead(unsigned a[7]){
 a[0]=ddTraceAudioJobs;a[1]=ddMeshWorkScheduled;a[2]=ddMeshWorkHits;a[3]=ddMeshWorkLate;a[4]=ddMeshWorkCancelled;a[5]=ddMeshSharedBatches;a[6]=ddMeshSharedBusy;
}
static void wtReset(int enabled){ddWorkerTraceArmed=enabled;wtMark=wtN=0;wtTick=0;}
void ddWorkerTraceRace(unsigned frame,unsigned ms){wtMark=1;wtFrame=frame;wtMs=ms;}
void ddWorkerTraceEnd(unsigned long long tick,int hidden,unsigned tickHz){
 if(!ddWorkerTraceArmed)return;
 if(hidden||!wtMark){wtN=wtMark=0;wtTick=0;return;}
 wtMark=0;
 if(wtTick&&wtFrame==wtLast&&wtMs==wtLastMs)return;
 if(!wtTick||tick<=wtTick||wtFrame<=wtLast||wtMs<=wtLastMs||wtFrame-wtLast>12||wtMs-wtLastMs>220){
   wtRead(wtStart);wtFirst=wtFrame;wtFirstMs=wtMs;wtSkipped=wtN=0;
 }else{wtTimes[wtN++]=tick-wtTick;wtSkipped+=wtFrame-wtLast-1;}
 wtLast=wtFrame;wtLastMs=wtMs;wtTick=tick;
 if(wtN!=64)return;
 ddWorkerTraceArmed=0;
 unsigned a[7];wtRead(a);for(unsigned i=0;i<7;i++)a[i]-=wtStart[i];
 unsigned long long sum=0;
 for(unsigned i=0;i<64;i++){unsigned long long v=wtTimes[i];sum+=v;unsigned j=i;while(j&&wtTimes[j-1]>v){wtTimes[j]=wtTimes[j-1];--j;}wtTimes[j]=v;}
 FILE *f=NULL;if(!f)return;
 fprintf(f,"course=%02x workerInterval=visibleGp8 guestTickHz=%u frames=65 intervals=64 firstFrame=%u lastFrame=%u firstRaceMs=%u lastRaceMs=%u unpresentedLogicSteps=%u submitTicksMin=%llu submitTicksMedianLo=%llu submitTicksMedianHi=%llu submitTicksP95=%llu submitTicksMax=%llu submitTicksSum=%llu dspVoiceJobs=%u meshRecordsScheduled=%u meshRecordsReady=%u meshDrawHits=%u meshDrawLate=%u meshCancelled=%u meshSharedBatches=%u meshSharedBusy=%u meshSharesDsp=%d",
  course,tickHz,wtFirst,wtLast,wtFirstMs,wtLastMs,wtSkipped,wtTimes[0],wtTimes[31],wtTimes[32],wtTimes[60],wtTimes[63],sum,a[0],a[1],a[1]-a[4],a[2],a[3],a[4],a[5],a[6],ddMeshSharesDSP());
 for(unsigned i=0;i<2;i++)fprintf(f," %sAccepted=%d %sTid=%d %sRequestCore=%d %sObservedCore=%d",i?"mesh":"dsp",ddWorkerProofInfo(i,2),i?"mesh":"dsp",ddWorkerProofInfo(i,3),i?"mesh":"dsp",ddWorkerRequestedCore(i),i?"mesh":"dsp",ddWorkerReportedCore(i));
 fputc('\n',f);fclose(f);
}

void ddCourseTraceInit(unsigned c) {ddCourseTraceEnabled=0;wtReset(0);}
void ddCourseTraceAsset(unsigned sky,unsigned raw,unsigned num){
    if(!ddCourseTraceEnabled)return;FILE*f=NULL;if(!f)return;
    fprintf(f,"course=%02x asset=%s found=%d materials=%u\n",course,sky?"sky":"course",!!raw,num);fclose(f);
}
void ddCourseTraceVisibility(unsigned cam,unsigned pass,unsigned entries,unsigned considered,unsigned hidden,unsigned emitted){
    if(!ddCourseTraceEnabled||cam||pass>1||!entries)return;
    int state=emitted==0?0:hidden?1:2;
    if(visMode[pass]==state||visWalk[pass]>=10)return;
    visMode[pass]=state;++visWalk[pass];FILE*f=NULL;if(!f)return;
    fprintf(f,"course=%02x list=%s materialIds=%u considered=%u hiddenByClip=%u enteredSimpleDraw=%u\n",course,pass?"high":"normal",entries,considered,hidden,emitted);fclose(f);
}
void ddCourseTraceMat(unsigned m,unsigned s,const char*n){mat=m;shape=s;label=n;initialDraw=ddPicaDrawSerial;part=0;active=1;owner=NULL;stage=-1;}
// Once per *successful* main-course material: an absent bind failure is
// not proof that a blue polygon selected the intended image. Compare the
// real J3D animation-selected TEX1 address to the GX binding, without
// dereferencing or exporting users' original pixel data.
void ddCourseTracePass(const char*n0,const void*p0,const char*n1,const void*p1){
    if(!ddCourseTraceEnabled||!active||owner||mat>=1024||ddPicaDrawSerial==initialDraw)return;
    unsigned mask=1u<<(mat%32);if(positive[mat/32]&mask)return;positive[mat/32]|=mask;
    FILE*f=NULL;if(!f)return;
    const char*names[]={n0,n1};const void*desired[]={p0,p1};
    fprintf(f,"course=%02x submitted material=%u name=%.80s shape=%u",course,mat,label?label:"-",shape);
    for(unsigned j=0;j<2;j++)if(names[j]){DDImage const*b=&ddTextures.image[j];fprintf(f," tex%u=%.80s:%ux%u:f%u matched=%d",j,names[j],b->w,b->h,b->fmt,b->data==desired[j]);}
    fputc('\n',f);fclose(f);
}
void ddCourseTraceOwner(const void *model,unsigned m,unsigned s,const char*n){
    ddCourseTraceMat(m,s,n);owner=model;part=1;
}
void ddCourseTraceEnd(void){active=0;owner=NULL;label=NULL;}
void ddCourseTraceStage(int i){stage=i;}
void ddCourseTraceFail(const char*reason,int line){
    if(!ddCourseTraceEnabled)return;
    if(active&&owner){
        for(unsigned j=0;j<objectCount;j++)if(objects[j].owner==owner&&objects[j].mat==mat&&objects[j].shape==shape)return;
        if(objectCount>=192)return;
        objects[objectCount].owner=owner;objects[objectCount].mat=mat;objects[objectCount++].shape=shape;
    }else if(active&&mat<1024){unsigned mask=1u<<(mat%32);if(seen[part][mat/32]&mask)return;seen[part][mat/32]|=mask;}
    else if(globalFail++>=4)return;
    FILE*f=NULL;if(!f)return;
    fprintf(f,"course=%02x material=%d name=%.80s shape=%d pass=%s reason=%s:%d stage=%d ntev=%u indirect=%u pica=%u shapeErrors=%u texturePressure=%u textureStarved=%u",course,active?(int)mat:-1,active&&label?label:"-",active?(int)shape:-1,active?(owner?"model":"course"):"unattributed",reason,line,stage,ddTextures.count,ddTextures.indCount,ddPicaRejected,ddShapeRejected,ddTexturePressure,ddTextureStarved);
    for(unsigned i=0;i<2;i++){const DDImage *t=&ddTextures.image[i];fprintf(f," tex%u=%ux%u:f%u",i,t->w,t->h,t->fmt);}
    if(stage>=0&&stage<16){DDStage const*t=&ddTextures.tev[stage];fprintf(f," map=%u coord=%u bad=%u,%u rgb=%u,%u,%u,%u alpha=%u,%u,%u,%u",t->map,t->coord,t->badRGB,t->badAlpha,t->rgb[0],t->rgb[1],t->rgb[2],t->rgb[3],t->alpha[0],t->alpha[1],t->alpha[2],t->alpha[3]);}
    fputc('\n',f);fclose(f);
}
void ddCourseTraceBudget(unsigned frame,unsigned pinned,unsigned slots,unsigned used){
    if(!ddCourseTraceEnabled||!frame)return;
    unsigned band=(pinned+0xffff)/0x10000; // One line per peak 64KiB band.
    int newFailure=ddTexturePressure!=prevP||ddTextureStarved!=prevS;
    if(reported&&band<=peak&&!newFailure)return;
    // Bound logged pressure transitions even on an unrecoverable scene.
    if(reported>=48)return;
    ++reported;if(band>peak)peak=band;prevP=ddTexturePressure;prevS=ddTextureStarved;
    FILE*f=NULL;if(!f)return;
    fprintf(f,"course=%02x frame=%u pinnedBytes=%u pinnedSlots=%u cacheBytes=%u texturePressure=%u textureStarved=%u pica=%u shapeErrors=%u\n",course,frame,pinned,slots,used,prevP,prevS,ddPicaRejected,ddShapeRejected);fclose(f);
}
