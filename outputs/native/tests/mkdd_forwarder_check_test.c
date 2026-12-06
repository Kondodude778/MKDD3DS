#include "mkdd_forwarder_check.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *blocked;
FILE *mkdd_asset_open(const char *path) {
    char full[512];
    if (blocked && !strcmp(path,blocked)) return NULL;
    if (snprintf(full,sizeof(full),"outputs/sd-card/3ds/mkdd/assets/%s",path)>=(int)sizeof(full)) return NULL;
    return fopen(full,"rb");
}
int main(void) {
    FILE *game=tmpfile();assert(game);
    unsigned char header[32]={ '3','D','S','X',0x20,0 };
    assert(fwrite(header,1,sizeof(header),game)==sizeof(header));fflush(game);
    char error[256];assert(mkdd_forwarder_check(game,error,sizeof(error)) && !error[0]);
    blocked="disc-original/sys/main.dol";
    assert(!mkdd_forwarder_check(game,error,sizeof(error)) && !strcmp(error,blocked));blocked=NULL;
    rewind(game);header[0]=0;assert(fwrite(header,1,sizeof(header),game)==sizeof(header));fflush(game);
    assert(!mkdd_forwarder_check(game,error,sizeof(error)) && strstr(error,"invalid game"));
    fclose(game);puts("Forwarder preflight checks external executable and disc inventory");return 0;
}
