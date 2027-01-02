#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

static unsigned long rgb60=1;
unsigned long OSGetEuRgb60Mode(void){return rgb60;}
void OSSetEuRgb60Mode(unsigned long value){rgb60=!!value;}
static unsigned long ddMode=1; unsigned long OSGetSoundMode(void){return ddMode;} void OSSetSoundMode(unsigned long m){ddMode=m?1:0;}
unsigned char OSGetLanguage(void){
    // Match the PAL English assets used by the port, regardless of system language.
    return 0; // OS_LANG_ENGLISH
}
void OSReport(const char *fmt,...){
    va_list args;
    va_start(args,fmt);
    vfprintf(stderr,fmt,args);
    va_end(args);
}
_Noreturn void OSPanic(const char *file,int line,const char *fmt,...){
    fprintf(stderr,"%s:%d ",file,line);
    va_list args;
    va_start(args,fmt);
    vfprintf(stderr,fmt,args);
    va_end(args);
    fflush(stderr);
    abort();
}

// DSP and DVD producers in this target use ARM copies. Their writes must
// remain in the CPU cache. Submit only linear buffers to the GSP cache API.
static void publish(void *addr,unsigned long size){
    __atomic_thread_fence(__ATOMIC_RELEASE);
    uintptr_t p=(uintptr_t)addr;
    if(size && ((p-OS_FCRAM_VADDR<OS_FCRAM_SIZE && size<=OS_FCRAM_VADDR+OS_FCRAM_SIZE-p)||
       (p-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE && size<=OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE-p)))
        GSPGPU_FlushDataCache(addr,size);
}
void DCStoreRange(void *p,unsigned long n){publish(p,n);}
void DCStoreRangeNoSync(void *p,unsigned long n){publish(p,n);}
void DCFlushRange(void *p,unsigned long n){publish(p,n);__atomic_thread_fence(__ATOMIC_SEQ_CST);}
void DCInvalidateRange(void *p,unsigned long n){
    (void)p;(void)n;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
}
