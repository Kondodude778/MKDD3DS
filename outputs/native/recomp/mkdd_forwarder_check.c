#include "mkdd_forwarder_check.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
extern FILE *mkdd_asset_open(const char *path);
static int fail(char *error,size_t n,const char *message) {
    if (error && n) snprintf(error,n,"%s",message);
    return 0;
}
static int safe_path(const char *p) {
    if (strncmp(p,"disc-original/",14)) return 0;
    const char *part=p;
    for (;;) {
        if (*p=='\\' || *p==':' || *p=='\r') return 0;
        if (*p=='/' || !*p) {
            size_t n=(size_t)(p-part);
            if (!n || (n==1 && part[0]=='.') || (n==2 && part[0]=='.' && part[1]=='.')) return 0;
            if (!*p) return 1;
            part=p+1;
        }
        ++p;
    }
}
int mkdd_forwarder_check(FILE *game,char *error,size_t error_size) {
    unsigned char h[32];
    if (!game || fseek(game,0,SEEK_SET) || fread(h,1,sizeof(h),game)!=sizeof(h) ||
        memcmp(h,"3DSX",4) || ((unsigned)h[4]|(unsigned)h[5]<<8)<32)
        return fail(error,error_size,"Missing or invalid game 3DSX");
    FILE *list=mkdd_asset_open("original-game-files.tsv");
    if (!list) return fail(error,error_size,"Missing original-game-files.tsv");
    char line[320],*end;unsigned long count;
    if (!fgets(line,sizeof(line),list) || strcmp(line,"MKDD-ORIGINAL-1\n") || !fgets(line,sizeof(line),list)) {
        fclose(list);return fail(error,error_size,"Invalid original-game-files.tsv");
    }
    errno=0;count=strtoul(line,&end,10);
    if (errno || end==line || strcmp(end,"\n") || count<324 || count>1025) {
        fclose(list);return fail(error,error_size,"Invalid original-game-files.tsv");
    }
    int have_dol=0,have_boot=0,have_layout=0;
    for (unsigned long i=0;i<count;i++) {
        if (!fgets(line,sizeof(line),list)) { fclose(list);return fail(error,error_size,"Invalid original-game-files.tsv"); }
        char *tab=strchr(line,'\t'),*nl=strchr(line,'\n');
        if (!tab || !nl || tab==line || tab>nl || nl[1]) { fclose(list);return fail(error,error_size,"Invalid original-game-files.tsv"); }
        *tab=0;*nl=0;errno=0;unsigned long expected=strtoul(line,&end,10);
        const char *path=tab+1;
        if (errno || end==line || *end || !expected || strlen(path)>240 || !safe_path(path)) {
            fclose(list);return fail(error,error_size,"Invalid original-game-files.tsv");
        }
        FILE *f=mkdd_asset_open(path);
        if (!f) { fclose(list);return fail(error,error_size,path); }
        int ok=fseek(f,0,SEEK_END)==0 && ftell(f)>=0 && (unsigned long)ftell(f)==expected;
        if (ok && !strcmp(path,"disc-original/sys/boot.bin")) {
            unsigned char id[6];ok=fseek(f,0,SEEK_SET)==0 && fread(id,1,6,f)==6 && !memcmp(id,"GM4P01",6);have_boot=1;
        }
        if (!strcmp(path,"disc-original/sys/main.dol")) have_dol=1;
        if (!strcmp(path,"disc-original/sys/disc-layout.mk3d")) have_layout=1;
        fclose(f);
        if (!ok) { fclose(list);return fail(error,error_size,path); }
    }
    int ok=have_dol && have_boot && have_layout && fgetc(list)==EOF && !ferror(list);
    fclose(list);
    if (!ok) return fail(error,error_size,"Invalid original-game-files.tsv");
    if (error && error_size) error[0]=0;
    return 1;
}
