// Explicit local text diagnostic only: read the small flag once at startup.
// No microphone, audio capture or PCM export. Never stall the NDSP callback;
// event and block notices are emitted only by the main/audio logic producer.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
volatile int ddAudioTraceEnabled;
static FILE *ddDiag;static unsigned ddEvents,ddSeenSys,ddQCount[24],ddLabel[24],ddReadMiss,ddDiscHits;
static void ddProbeAudioState(void){}
void ddStateEvent(const char*event,unsigned id,unsigned value,unsigned extra){
    if(!ddAudioTraceEnabled||ddEvents>=240)return;
    if(!strcmp(event,"system-request")&&id!=0x30334&&ddSeenSys++>24)return;
    if(!strcmp(event,"sequence-request")||(!strcmp(event,"system-request")&&id==0x30334)){ddLabel[1]=id;ddQCount[1]=0;}
    if(!strcmp(event,"stream-request")){ddLabel[2]=id;ddQCount[2]=0;}
    fprintf(ddDiag,"%u %s id=%08lx value=%08lx extra=%08lx\n",++ddEvents,event,(unsigned long)id,(unsigned long)value,(unsigned long)extra);fflush(ddDiag);
}
static void ddStateFile(const char *name,int ok){
    if(!ddAudioTraceEnabled||ddEvents>=240)return;
    if(ok){if(ddDiscHits++>=14)return;}else if(ddReadMiss++>=8)return;
    fprintf(ddDiag,"%u %s %s\n",++ddEvents,ok?"file-open":"file-missing",name);fflush(ddDiag);
}
void ddStateQueue(unsigned ch,const short *p,unsigned frames,unsigned status){
    if(!ddAudioTraceEnabled||!p||!frames||ch>=24||ddEvents>=240)return;
    unsigned n=++ddQCount[ch];if(n!=1&&n!=8&&n!=32&&n!=160)return;
    unsigned pk[2]={};unsigned long long energy[2]={};
    for(unsigned j=0;j<frames;j++)for(unsigned ear=0;ear<2;ear++){
        int sample=p[2*j+ear];unsigned v=(unsigned)(sample<0?-sample:sample);
        if(pk[ear]<v)pk[ear]=v;energy[ear]+=(unsigned long)v*v;
    }
    fprintf(ddDiag,"%u ndsp-queued ch=%u id=%08lx block=%u frames=%u status=%u peakLR=%u,%u meanSquareLR=%lu,%lu\n",++ddEvents,ch,(unsigned long)ddLabel[ch],n,frames,status,pk[0],pk[1],(unsigned long)(energy[0]/frames),(unsigned long)(energy[1]/frames));fflush(ddDiag);
}

// .3dsx installs differ on whether the already-extracted AudioRes folder is
// under disc-original or adjacent to it. Pin all assets to the same release
// root whose actual BAA was opened. Do not search elsewhere or mix regions.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
static int ddSelectedAudioRoot=-1;
static const char *const ddAudioRoots[]={MKDD_ASSET_ROOT "/disc-original",MKDD_ASSET_ROOT,"sdmc:/3ds/mkdd"};
static int ddAudioPathOK(const char *p){return p&&!strncmp(p,"AudioRes/",9)&&strlen(p)<156&&!strstr(p,"..")&&!strchr(p,'\\')&&!strchr(p,':');}
FILE *ddOpenUserAudio(const char *name){
    if(!ddAudioPathOK(name))return 0;int k=ddSelectedAudioRoot;if(k<0)return 0;
    char path[300];if(snprintf(path,sizeof(path),"%s/%s",ddAudioRoots[k],name)>=(int)sizeof(path))return 0;
    FILE *f=fopen(path,"rb");if(ddAudioTraceEnabled)ddStateFile(name,f!=NULL);return f;
}
void *ddReadUserBAA(unsigned *n){
    ddProbeAudioState();if(!n)return 0;*n=0;const char *name="AudioRes/GCKart.baa";
    for(unsigned i=0;i<sizeof ddAudioRoots/sizeof *ddAudioRoots;i++){
        char path[300];if(snprintf(path,sizeof(path),"%s/%s",ddAudioRoots[i],name)>=(int)sizeof(path))continue;
        FILE *f=fopen(path,"rb");if(ddAudioTraceEnabled)ddStateFile(path,f!=NULL);if(!f)continue;long bytes=-1;if(fseek(f,0,SEEK_END)==0)bytes=ftell(f);
        if(bytes<32||bytes>2*1024*1024||fseek(f,0,SEEK_SET)!=0){fclose(f);continue;}
        unsigned char *p=malloc(bytes);if(!p){fclose(f);return 0;}
        int ok=fread(p,1,bytes,f)==(size_t)bytes&&!memcmp(p,"AA_<",4);fclose(f);
        if(!ok){free(p);continue;}ddSelectedAudioRoot=i;*n=(unsigned)bytes;if(ddAudioTraceEnabled)ddStateEvent("selected-root",i,*n,0);return p;
    }return 0;
}
void ddReleaseUserBAA(void *p){free(p);}

#include <stdio.h>
#include "config.h"

// Each concurrent transfer owns its file position. Only FST-resolved names
// reach here. Use the same SD layout as the installed full game.
long ddReadAsset(const char *name,void *dst,unsigned long off,unsigned long len){
    char path[512];
    int n=snprintf(path,sizeof(path),"%s/disc-original/%s",MKDD_ASSET_ROOT,name);
    if(n<0||(unsigned)n>=sizeof(path))return -1;
    FILE *f=ddAudioPathOK(name)&&ddSelectedAudioRoot>=0?ddOpenUserAudio(name):fopen(path,"rb");
    if(!f)return -1;
    long result=-1;
    if(!off||!fseek(f,(long)off,SEEK_SET)){
        size_t got=fread(dst,1,len,f);
        if(!ferror(f))result=(long)got;
    }
    fclose(f);
    return result;
}

// Presence check at an actual transition, never a per-frame probe. Do not
// fade the current title/score for a name that exists only in the disc FST.
// No replacement video/audio; no decoding or large allocation here.
extern long ddReadAsset(const char*,void*,unsigned long,unsigned long);
static unsigned ddMovieBE(const unsigned char *p){return (unsigned)p[0]<<24|(unsigned)p[1]<<16|(unsigned)p[2]<<8|p[3];}
static int ddPhysicalMovieReady(const char*file,unsigned movieSize,unsigned openingSize){
    unsigned char h[64],q[48],endByte;
    if((strcmp(file,"Movie/play1.thp")&&strcmp(file,"Movie/play1_50.thp"))||movieSize<80||openingSize<16)return 0;
    if(ddReadAsset(file,h,0,sizeof h)!=(long)sizeof h||memcmp(h,"THP\0",4)||ddMovieBE(h+4)!=0x11000)return 0;
    unsigned chunk=ddMovieBE(h+8),lim=ddMovieBE(h+12),frames=ddMovieBE(h+20),first=ddMovieBE(h+24),data=ddMovieBE(h+28),comp=ddMovieBE(h+32),start=ddMovieBE(h+40),last=ddMovieBE(h+44);
    if(!frames||!chunk||chunk>65536||!lim||lim>644||!first||first>chunk||first>data||start>movieSize||data>movieSize-start||last<start||last>=start+data||comp<48||comp>movieSize-sizeof q)return 0;
    if(ddReadAsset(file,q,comp,sizeof q)!=(long)sizeof q||ddMovieBE(q)!=2)return 0;
    unsigned vi=20,au=32;if(q[4]==1&&q[5]==0){au=20;vi=36;}else if(q[4]!=0||q[5]!=1)return 0;
    if(ddMovieBE(q+vi)!=608||ddMovieBE(q+vi+4)!=448||ddMovieBE(q+au)!=2||ddMovieBE(q+au+4)!=32000||ddMovieBE(q+au+12)!=1)return 0;
    if(ddReadAsset(file,&endByte,movieSize-1,1)!=1)return 0;
    const char*arc="Movie/Opening.arc";if(ddReadAsset(arc,h,0,16)!=16||ddReadAsset(arc,&endByte,openingSize-1,1)!=1)return 0;
    if(!memcmp(h,"RARC",4))return ddMovieBE(h+4)>=32&&ddMovieBE(h+4)<=openingSize;
    return (!memcmp(h,"Yaz0",4)||!memcmp(h,"Yay0",4))&&ddMovieBE(h+4)>=32;
}
int ddMovieFilesComplete(const char*file,unsigned movieSize,unsigned openingSize){return file&&ddPhysicalMovieReady(file,movieSize,openingSize);}

// One file handle per active THP reader. No filename or seek taken from the
// cache. A short stream falls back to the source THP at the same frame.
static FILE *movie170;
void ddMovie170Close(void){
    if(movie170){fclose(movie170);movie170=NULL;}
}
int ddMovie170Read(unsigned char *buf,unsigned frame,unsigned count,unsigned off,
                   unsigned length,unsigned lim,unsigned cap){
    enum { stride=35328 };
    if(frame==0){
        ddMovie170Close();
        const char *file=count==2760?MKDD_ASSET_ROOT "/disc-original/Movie/play1.op170":
                         count==2303?MKDD_ASSET_ROOT "/disc-original/Movie/play1_50.op170":NULL;
        if(file&&off==96){
            movie170=fopen(file,"rb");
            if(movie170&&(fseek(movie170,0,SEEK_END)||ftell(movie170)!=(long)(stride*count)||
                fseek(movie170,0,SEEK_SET)))ddMovie170Close();
        }
    }
    if(!movie170)return 0;
    if(fread(buf,1,stride,movie170)!=stride||memcmp(buf+16,"GX170OP",8)||
       ddMovieBE(buf+4)!=length||ddMovieBE(buf+8)!=34072||ddMovieBE(buf+24)!=frame||
       ddMovieBE(buf+28)!=off||ddMovieBE(buf+32)!=count||ddMovieBE(buf+36)!=lim||
       ddMovieBE(buf)<16||ddMovieBE(buf)>cap){
        ddMovie170Close();
        return 0;
    }
    return 1;
}
