#include <dolphin/gx.h>

extern int ddCopyTarget(void *,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,int,unsigned,unsigned);
extern unsigned ddCopyFailures;
extern void ddCopyClearValues(unsigned *,unsigned *);
static struct {u16 x,y,w,h,ow,oh;unsigned fmt;GXBool half;} capture;

void GXSetTexCopySrc(u16 x,u16 y,u16 width,u16 height){
    capture.x=x;capture.y=y;capture.w=width;capture.h=height;
}
void GXSetTexCopyDst(u16 width,u16 height,GXTexFmt format,GXBool mipmap){
    capture.ow=width;capture.oh=height;capture.fmt=format;capture.half=mipmap;
}
void GXCopyTex(void *dst,GXBool clear){
    unsigned color,z,scale=capture.half?2:1;
    ddCopyClearValues(&color,&z);
    if(capture.w!=scale*capture.ow||capture.h!=scale*capture.oh||
       !ddCopyTarget(dst,capture.x,capture.y,capture.w,capture.h,capture.ow,capture.oh,
                     capture.fmt,clear,color,z))++ddCopyFailures;
}
