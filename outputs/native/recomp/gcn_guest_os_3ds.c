#include "recomp.h"
#include "gcn_recomp_memory.h"
#include "gcn_boot_log.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Debug output only: formats are emitted as text without expanding guest
   arguments. Panic and actual traps terminate instead of hanging hardware. */
static void guest_text(uint32_t address) {
    if (!address) { fputs("(null)",stderr);return; }
    for (unsigned i=0;i<1024;i++) {
        if (address>UINT32_MAX-i) break;
        unsigned char ch=*mkdd_recomp_host(address+i,1,0);
        if (!ch) return;
        fputc(ch,stderr);
    }
}
static void guest_copy_text(uint32_t address,char *out,size_t capacity) {
    if (!capacity) return;
    size_t i=0;
    if (!address) { snprintf(out,capacity,"(null)");return; }
    for (;i+1<capacity && address<=UINT32_MAX-i;i++) {
        unsigned char ch=*mkdd_recomp_host(address+(uint32_t)i,1,0);
        if (!ch) break;
        out[i]=(char)ch;
    }
    out[i]='\0';
}
static uint32_t guest_variadic_word(const CPU *cpu,unsigned first_register,unsigned index) {
    unsigned reg=first_register+index;
    if (reg<=10) return cpu->r[reg];
    uint32_t address=cpu->r[1]+40u+4u*(reg-11u);
    const uint8_t *p=mkdd_recomp_host(address,4,0);
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static void append_text(char *out,size_t capacity,size_t *used,const char *text) {
    if (!capacity || *used>=capacity-1) return;
    while (*text && *used<capacity-1) out[(*used)++]=*text++;
    out[*used]='\0';
}
/* OSPanic is variadic PowerPC code, so the host's va_list cannot read it.
   Decode the common printf forms from guest GPR/stack argument slots instead. */
static void format_guest_message(const CPU *cpu,uint32_t format_address,unsigned first_register,char *out,size_t capacity) {
    char format[160],value[192];size_t used=0;unsigned arg=0;
    if (!capacity) return;
    out[0]='\0';guest_copy_text(format_address,format,sizeof format);
    for (const char *p=format;*p && used<capacity-1;) {
        if (*p!='%') { value[0]=*p++;value[1]='\0';append_text(out,capacity,&used,value);continue; }
        p++;
        if (*p=='%') { append_text(out,capacity,&used,"%");p++;continue; }
        while (*p=='-' || *p=='+' || *p==' ' || *p=='#' || *p=='0' || *p=='\'') p++;
        if (*p=='*') { (void)guest_variadic_word(cpu,first_register,arg++);p++; }
        else while (*p>='0' && *p<='9') p++;
        if (*p=='.') { p++;if (*p=='*') { (void)guest_variadic_word(cpu,first_register,arg++);p++; }
            else while (*p>='0' && *p<='9') p++; }
        int wide=0,long_double=0;
        if (*p=='h') { p++;if (*p=='h') p++; }
        else if (*p=='l') { p++;if (*p=='l') { p++;wide=1; } }
        else if (*p=='j') { p++;wide=1; }
        else if (*p=='z' || *p=='t') p++;
        else if (*p=='L') { p++;long_double=1; }
        char spec=*p?*p++:'\0';
        if (!spec) { append_text(out,capacity,&used,"%<end>");return; }
        int floating=spec=='f'||spec=='F'||spec=='e'||spec=='E'||spec=='g'||spec=='G'||spec=='a'||spec=='A';
        int integer=spec=='d'||spec=='i'||spec=='u'||spec=='o'||spec=='x'||spec=='X';
        if (!floating && !integer && spec!='s' && spec!='c' && spec!='p' && spec!='n') {
            value[0]='%';value[1]=spec;value[2]='\0';append_text(out,capacity,&used,value);continue;
        }
        if ((floating || (wide && integer)) && ((6u+arg)&1u)) arg++;
        uint32_t first=guest_variadic_word(cpu,first_register,arg++);
        value[0]='\0';
        switch (spec) {
        case 's': {
            char string[160];guest_copy_text(first,string,sizeof string);append_text(out,capacity,&used,string);break;
        }
        case 'c': value[0]=(char)first;value[1]='\0';append_text(out,capacity,&used,value);break;
        case 'd': case 'i':
            if (wide) {
                uint64_t bits=(uint64_t)first<<32|guest_variadic_word(cpu,first_register,arg++);
                snprintf(value,sizeof value,"%lld",(long long)(int64_t)bits);
            } else snprintf(value,sizeof value,"%ld",(long)(int32_t)first);
            append_text(out,capacity,&used,value);break;
        case 'u': case 'o': case 'x': case 'X': {
            if (wide) {
                uint64_t bits=(uint64_t)first<<32|guest_variadic_word(cpu,first_register,arg++);
                if (spec=='o') snprintf(value,sizeof value,"%llo",(unsigned long long)bits);
                else if (spec=='X') snprintf(value,sizeof value,"%llX",(unsigned long long)bits);
                else if (spec=='x') snprintf(value,sizeof value,"%llx",(unsigned long long)bits);
                else snprintf(value,sizeof value,"%llu",(unsigned long long)bits);
            } else if (spec=='o') snprintf(value,sizeof value,"%lo",(unsigned long)first);
            else if (spec=='X') snprintf(value,sizeof value,"%lX",(unsigned long)first);
            else if (spec=='x') snprintf(value,sizeof value,"%lx",(unsigned long)first);
            else snprintf(value,sizeof value,"%lu",(unsigned long)first);
            append_text(out,capacity,&used,value);break;
        }
        case 'p': snprintf(value,sizeof value,"0x%08lX",(unsigned long)first);append_text(out,capacity,&used,value);break;
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
            (void)guest_variadic_word(cpu,first_register,arg++);
            if (long_double) { (void)guest_variadic_word(cpu,first_register,arg++);(void)guest_variadic_word(cpu,first_register,arg++); }
            else (void)guest_variadic_word(cpu,first_register,arg++);
            append_text(out,capacity,&used,"<float>");break;
        case 'n': append_text(out,capacity,&used,"<%n omitted>");break;
        default: break;
        }
    }
}
void hle_OSReport(CPU *cpu) {
    if (!cpu) abort();
    static volatile unsigned reports;
    unsigned n=__atomic_add_fetch(&reports,1,__ATOMIC_RELAXED);
    if (n<=32) {
        char rendered[320],line[512];
        snprintf(line,sizeof line,
            "Guest OSReport raw[%u]: fmt=%08lX args=%08lX,%08lX,%08lX,%08lX,%08lX,%08lX,%08lX lr=%08lX",
            n,(unsigned long)cpu->r[3],(unsigned long)cpu->r[4],(unsigned long)cpu->r[5],
            (unsigned long)cpu->r[6],(unsigned long)cpu->r[7],(unsigned long)cpu->r[8],
            (unsigned long)cpu->r[9],(unsigned long)cpu->r[10],(unsigned long)cpu->lr);
        mkdd_boot_log(line);
        format_guest_message(cpu,cpu->r[3],4,rendered,sizeof rendered);
        snprintf(line,sizeof line,"Guest OSReport[%u]: %s | fmt=%08lX args=%08lX,%08lX,%08lX,%08lX lr=%08lX",
            n,rendered,(unsigned long)cpu->r[3],(unsigned long)cpu->r[4],(unsigned long)cpu->r[5],
            (unsigned long)cpu->r[6],(unsigned long)cpu->r[7],(unsigned long)cpu->lr);
        mkdd_boot_log(line);
    } else if (n==33) mkdd_boot_log("Further guest OSReport messages suppressed");
}
void hle_OSPanic(CPU *cpu) {
    if (!cpu) { mkdd_boot_log("Guest panic hook received a null CPU pointer");abort(); }
    char msg[420], file[80], format[320];
    char raw[256];
    extern uint32_t g_mkdd_last_guest_pc;
    /* Persist machine state before dereferencing any guest string pointers.
       A corrupt file/format pointer must not erase the only useful evidence. */
    snprintf(raw,sizeof raw,
        "Guest panic raw: cpu=%08lX file=%08lX line=%lu fmt=%08lX args=%08lX,%08lX,%08lX,%08lX,%08lX r1=%08lX lr=%08lX pc=%08lX",
        (unsigned long)(uintptr_t)cpu,(unsigned long)cpu->r[3],(unsigned long)cpu->r[4],
        (unsigned long)cpu->r[5],(unsigned long)cpu->r[6],(unsigned long)cpu->r[7],
        (unsigned long)cpu->r[8],(unsigned long)cpu->r[9],(unsigned long)cpu->r[10],
        (unsigned long)cpu->r[1],(unsigned long)cpu->lr,
        (unsigned long)__atomic_load_n(&g_mkdd_last_guest_pc,__ATOMIC_RELAXED));
    mkdd_boot_log(raw);
    unsigned i;
    for (i=0;i<sizeof(file)-1 && cpu->r[3] && cpu->r[3]<=UINT32_MAX-i;i++) {
        file[i]=(char)*mkdd_recomp_host(cpu->r[3]+i,1,0);if (!file[i]) break;
    }
    file[i]=0;
    format_guest_message(cpu,cpu->r[5],6,format,sizeof format);
    snprintf(msg,sizeof msg,"Guest panic: %s:%lu: %s [guest_pc=%08lX lr=%08lX]",file,(unsigned long)cpu->r[4],format,
        (unsigned long)__atomic_load_n(&g_mkdd_last_guest_pc,__ATOMIC_RELAXED),(unsigned long)cpu->lr);
    mkdd_boot_log(msg);
    fputs("Guest panic at ",stderr);guest_text(cpu->r[3]);
    fprintf(stderr,":%lu: ",(unsigned long)cpu->r[4]);guest_text(cpu->r[5]);fputc('\n',stderr);
    abort();
}
/* The reference recompiler treats this SDK system-call hook as a no-op.
   General PowerPC system-call exception handling is not implemented. */
void hle_sc(CPU *cpu,uint32_t pc) { (void)cpu;(void)pc; }
void hle_trap(CPU *cpu,uint32_t pc,uint32_t instruction) {
    (void)pc;if (!cpu) abort();
    uint32_t to=(instruction>>21)&31,a=cpu->r[(instruction>>16)&31];
    uint32_t b=(instruction>>26)==3 ? (uint32_t)(int32_t)(int16_t)instruction : cpu->r[(instruction>>11)&31];
    if (((to&16) && (int32_t)a<(int32_t)b) || ((to&8) && (int32_t)a>(int32_t)b) ||
        ((to&4) && a==b) || ((to&2) && a<b) || ((to&1) && a>b)) abort();
}
