#define MKDD_ASSET_ROOT "work/startup-test"
#include "../source/assets.c"
#include <assert.h>

int main(void) {
    const char *asset="work/startup-test/data.bin",*inventory="work/startup-test/game-files.tsv";
    FILE *f=fopen(asset,"wb");assert(f);fputc('x',f);fclose(f);
    f=fopen(inventory,"wb");assert(f);fputs("MKDD-REQUIRED-1\n",f);
    for (unsigned i=0;i<323;i++) fputs("1\tdata.bin\n",f);
    fclose(f);
    assert(mkdd_missing_game_asset()==NULL);
    f=fopen(asset,"wb");assert(f);fputs("xx",f);fclose(f);
    assert(strcmp(mkdd_missing_game_asset(),"data.bin")==0);
    remove(asset);assert(strcmp(mkdd_missing_game_asset(),"data.bin")==0);
    remove(inventory);assert(strcmp(mkdd_missing_game_asset(),"game-files.tsv")==0);
    puts("game data: valid, wrong size, missing asset and missing inventory passed");return 0;
}
