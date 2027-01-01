// PAL retail layout. Keep these resident outside the original 0x780000
// keep heap, which has room for MRAM but not a second copy of ARAM.
#include <dolphin/dvd.h>
extern long ddReadAsset(const char *,void *,u32,u32);
extern int ddMountArchive(void *,u32);
static u8 systemData[0x54120] __attribute__((aligned(32)));
enum { ARAM_LENGTH=0x55d460 };
extern void *ddReserveArchive(u32);
static u8 *aramData;
static int systemReady,aramReady;

void *ddSystemArchive(void){
    if(!systemReady){
        if(ddReadAsset("sys/main.dol",systemData,0x2d5aa0,sizeof systemData)!=sizeof systemData||
           !ddMountArchive(systemData,sizeof systemData))return 0;
        systemReady=1;
    }
    return systemData;
}
void *ddAramArchive(void){
    if(!aramReady){
        if(!aramData)aramData=ddReserveArchive(ARAM_LENGTH);
        if(!aramData)return 0;
        DVDFileInfo f;
        if(!DVDOpen("/ARAM.arc",&f))return 0;
        int ok=f.length==ARAM_LENGTH &&
            DVDReadPrio(&f,aramData,ARAM_LENGTH,0,2)==ARAM_LENGTH;
        DVDClose(&f);
        if(!ok||!ddMountArchive(aramData,ARAM_LENGTH))return 0;
        aramReady=1;
    }
    return aramData;
}
u32 ddResidentBytes(const void *p){
    u32 off=(u32)p-(u32)systemData;
    if(off<sizeof systemData)return sizeof systemData-off;
    off=(u32)p-(u32)aramData;
    if(aramData&&off<ARAM_LENGTH)return ARAM_LENGTH-off;
    return 0;
}
