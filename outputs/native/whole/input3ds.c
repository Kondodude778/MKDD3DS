#include <3ds.h>
static int ir;
static LightLock inputLock=1;
static u32 pending,held;
static circlePosition left,right;
static int enabled;

int ddStartInput(void){
    LightLock_Lock(&inputLock);
    if(!enabled){ir=R_SUCCEEDED(irrstInit());enabled=1;}
    LightLock_Unlock(&inputLock);
    return 1;
}
void ddStopInput(void){
    LightLock_Lock(&inputLock);
    if(ir)irrstExit();
    enabled=ir=0;
    LightLock_Unlock(&inputLock);
}
void ddSampleInput(void){
    LightLock_Lock(&inputLock);
    if(enabled){
        hidScanInput();
        hidCircleRead(&left);
        if(ir){irrstScanInput();irrstCstickRead(&right);}
        held=hidKeysHeld();
        pending|=hidKeysDown();
    }
    LightLock_Unlock(&inputLock);
}
unsigned long ddPollInput(short axes[4]){
    LightLock_Lock(&inputLock);
    axes[0]=left.dx;axes[1]=left.dy;axes[2]=right.dx;axes[3]=right.dy;
    u32 keys=held|pending;
    pending=0;
    LightLock_Unlock(&inputLock);
    return keys;
}
