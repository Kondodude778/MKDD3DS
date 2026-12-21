#include <stdio.h>
#include "config.h"

// Each concurrent transfer owns its file position. Only FST-resolved names
// reach here. Use the same SD layout as the installed full game.
long ddReadAsset(const char *name,void *dst,unsigned long off,unsigned long len){
    char path[512];
    int n=snprintf(path,sizeof(path),"%s/disc-original/%s",MKDD_ASSET_ROOT,name);
    if(n<0||(unsigned)n>=sizeof(path))return -1;
    FILE *f=fopen(path,"rb");
    if(!f)return -1;
    long result=-1;
    if(!off||!fseek(f,(long)off,SEEK_SET)){
        size_t got=fread(dst,1,len,f);
        if(!ferror(f))result=(long)got;
    }
    fclose(f);
    return result;
}
