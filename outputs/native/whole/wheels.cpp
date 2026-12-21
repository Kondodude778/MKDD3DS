#include "JSystem/Logitech/Wheels.h"
#include <dolphin/os/OSSerial.h>
// Handheld input is a standard pad. Keep the separate wheel channels
// disconnected and never send force feedback to an absent device.
LGWheels::LGWheels():mPosition{},_28{}{ReadAll();}
void LGWheels::ReadAll(){
    for(int i=0;i<4;i++)mPosition[i].err=SIProbe(i)==SI_GC_STEERING?0:-1;
}
bool LGWheels::IsConnected(s32 i){return (u32)i<4&&mPosition[i].err==0;}

// Only the handheld gamepad is exposed by SIProbe. Keep requested wheel
// state separate from the pad so it cannot affect circle-pad centering.
namespace {
struct Spring {s8 center;u8 gain;s16 range;bool bumpy;};
Spring requested[4];
}
void LGWheels::PlaySpringForce(s32 port,s8 center,u8 gain,s16 range){
    if(IsConnected(port))requested[port]={center,gain,range,requested[port].bumpy};
}
void LGWheels::PlayAutoCalibAndSpringForce(s32 port){
    if((u32)port<4)requested[port]={};
    PlaySpringForce(port,0,40,120);
}
void LGWheels::StopBumpyRoadEffect(s32 port){
    if((u32)port<4)requested[port].bumpy=false;
}
