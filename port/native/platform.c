#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

static unsigned long rgb60=1;
unsigned long OSGetEuRgb60Mode(void){return rgb60;}
void OSSetEuRgb60Mode(unsigned long value){rgb60=!!value;}
static unsigned long ddMode=1; unsigned long OSGetSoundMode(void){return ddMode;} void OSSetSoundMode(unsigned long m){ddMode=m?1:0;}
unsigned char OSGetLanguage(void){
    u8 lang=CFG_LANGUAGE_EN;
    if(R_SUCCEEDED(cfguInit())){
        if(R_FAILED(CFGU_GetSystemLanguage(&lang)))lang=CFG_LANGUAGE_EN;
        cfguExit();
    }
    switch(lang){
        case CFG_LANGUAGE_DE:return 1;
        case CFG_LANGUAGE_FR:return 2;
        case CFG_LANGUAGE_ES:return 3;
        case CFG_LANGUAGE_IT:return 4;
        case CFG_LANGUAGE_NL:return 5;
        default:return 0;
    }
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
