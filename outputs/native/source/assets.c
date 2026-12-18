#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FILE *mkdd_asset_open(const char *relative_path) {
    if (!relative_path || !relative_path[0] || relative_path[0] == '/' || relative_path[0] == '\\')
        return NULL;
    size_t n = strlen(relative_path);
    if (n > 240 || strchr(relative_path, ':') || strchr(relative_path, '\\')) return NULL;
    const char *part = relative_path;
    for (const char *p = relative_path;; ++p) {
        if (*p == '/' || *p == '\0') {
            size_t part_length = (size_t)(p - part);
            if (part_length == 0 || (part_length == 1 && part[0] == '.') ||
                (part_length == 2 && part[0] == '.' && part[1] == '.'))
                return NULL;
            if (*p == '\0') break;
            part = p + 1;
        }
    }
    char path[512];
    int written = snprintf(path, sizeof(path), "%s/%s", MKDD_ASSET_ROOT, relative_path);
    if (written < 0 || (size_t)written >= sizeof(path)) return NULL;
    return fopen(path, "rb");
}

const char *mkdd_missing_game_asset(void) {
    static char failure[256];char line[300];unsigned count=0;
    FILE *list=mkdd_asset_open("game-files.tsv");
    if (!list) return "game-files.tsv";
    if (!fgets(line,sizeof(line),list) || strcmp(line,"MKDD-REQUIRED-1\n")) {
        fclose(list);return "Invalid game-files.tsv";
    }
    while (fgets(line,sizeof(line),list)) {
        char *tab=strchr(line,'\t'),*end=NULL,*nl=strchr(line,'\n');
        if (!tab || !nl || tab==line || tab+1==nl) { fclose(list);return "Invalid game-files.tsv"; }
        *tab='\0';*nl='\0';
        unsigned long expected=strtoul(line,&end,10);
        if (!end || *end || strlen(tab+1)>=sizeof(failure)) { fclose(list);return "Invalid game-files.tsv"; }
        snprintf(failure,sizeof(failure),"%s",tab+1);
        FILE *f=mkdd_asset_open(failure);
        if (!f) { fclose(list);return failure; }
        bool ok=fseek(f,0,SEEK_END)==0 && ftell(f)>=0 && (unsigned long)ftell(f)==expected;
        fclose(f);
        if (!ok) { fclose(list);return failure; }
        count++;
    }
    bool ok=!ferror(list) && count>=323;fclose(list);
    return ok ? NULL : "Invalid game-files.tsv";
}
