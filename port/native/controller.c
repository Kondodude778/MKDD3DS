unsigned ddEdges;
#include <dolphin/pad.h>
#include <dolphin/os/OSSerial.h>
extern int ddStartInput(void);
extern void ddSampleInput(void);
extern unsigned long ddPollInput(short *);
static int connected;
// Retain the unmapped sample for the game pad compressor. X and ZL
// otherwise become indistinguishable before entering the kart input path.
u32 ddRawKeys163;
s16 ddThrowY237;
static u32 spec=5,mode=3;
static int motor;
static s8 axis(int n){return n>=156?80:n<=-156?-80:n*80/156;}
BOOL PADInit(void){
    connected=ddStartInput();
    if(connected)ddSampleInput();
    return connected;
}
void PADSetSpec(u32 s){spec=s;}
void PADSetAnalogMode(u32 m){mode=m;}
BOOL PADReset(u32 mask){
    if(mask&0x80000000){motor=0;return PADInit();}
    return connected;
}
BOOL PADRecalibrate(u32 mask){return PADReset(mask);}
void PADControlMotor(s32 chan,u32 value){if(chan==0)motor=value==PAD_MOTOR_RUMBLE;}
u32 SIProbe(s32 channel){return channel==0&&connected?SI_GC_CONTROLLER:SI_ERROR_NO_RESPONSE;}
u32 PADRead(PADStatus *p){
    if(!p)return 0;
    for(int i=0;i<4;i++)p[i]=(PADStatus){.err=PAD_ERR_NO_CONTROLLER};
    if(!connected){ddThrowY237=0;return 0;}
    s16 axes[4];
    u32 keys=ddPollInput(axes);
    ddEdges=keys&~ddRawKeys163;ddRawKeys163=keys;
    // Preserve the same Circle Pad sample before PADClamp and KartPadData
    // quantize Y to seven values. Never rewrite the driving input.
    ddThrowY237=axes[1];
    // libctru HID order, including the existing DD17 ZL/X and ZR/Z mapping.
    static const u16 map[16]={PAD_BUTTON_A,PAD_BUTTON_B,PAD_BUTTON_START,PAD_BUTTON_START,
        PAD_BUTTON_RIGHT,PAD_BUTTON_LEFT,PAD_BUTTON_UP,PAD_BUTTON_DOWN,
        PAD_TRIGGER_R,PAD_TRIGGER_L,PAD_BUTTON_X,PAD_BUTTON_Y,0,0,PAD_BUTTON_X,PAD_TRIGGER_Z};
    u16 buttons=0;
    for(int i=0;i<16;i++)if(keys&(1u<<i))buttons|=map[i];
    *p=(PADStatus){.button=buttons,.stickX=axis(axes[0]),.stickY=axis(axes[1]),
        .substickX=axis(axes[2]),.substickY=axis(axes[3]),
        .triggerLeft=buttons&PAD_TRIGGER_L?255:0,.triggerRight=buttons&PAD_TRIGGER_R?255:0,
        .analogA=buttons&PAD_BUTTON_A?255:0,.analogB=buttons&PAD_BUTTON_B?255:0};
    if(spec<3||mode==3)p->analogA=p->analogB=0;
    return 0; // No physical rumble motor on the handheld.
}

// 3DS has no separate console reset switch. JUTGamePad still handles
// the game's three-button reset combination through the normal PAD state.
BOOL OSGetResetSwitchState(void){return FALSE;}
