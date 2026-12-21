#pragma once
/* Synchronous, single producer. The consumer must copy before returning. */
typedef struct { float xyz[3]; unsigned char rgba[4]; float uv[2], normal[3]; } DDVertex;
typedef struct {
    float pos[3][4], projection[4][4], viewport[6];
    unsigned long scissor[4];
    unsigned char blend[4], depth[3], cull, projectionType, primitive;
    unsigned char colorWrite,alphaWrite,pixelFmt,clipped,viewportSet;
    unsigned short alphaTest;
    unsigned char dstEnabled,dstAlpha;
    unsigned char earlyZ,lineWidth,pointSize,lineOffset,pointOffset,lineTex,pointTex;
} DDState;
typedef void (*DDSink)(const DDState*,const DDVertex*,unsigned);
void ddBind(DDSink sink, DDVertex *buffer, unsigned capacity);
void ddPosition(float x,float y,float z);
void ddColor(unsigned long rgba);
void ddNormal(float x,float y,float z);
void ddTex(float s,float t);
void ddEnd(void);
typedef void (*DDPrimitiveWriter)(DDVertex *,unsigned count,int tex0,const void *context);
void ddPrimitive(unsigned primitive,unsigned count,DDPrimitiveWriter write,const void *context);
