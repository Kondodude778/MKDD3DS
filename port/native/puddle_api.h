#ifndef MKDD_PRIVATE_PUDDLE_API
#define MKDD_PRIVATE_PUDDLE_API
#include <stdint.h>
typedef struct {double c[4],u,v;} DDPuddleV;
typedef struct {int32_t s,t,warpS,warpT;} DDPuddleST;
typedef struct {DDPuddleST st;uint16_t face,x,y,reserved;} DDPuddleSite;
typedef struct {uint16_t x0,y0,x1,y1,ax,ay;uint8_t used,pad[3];} DDPuddleRect;
typedef struct {uint32_t W,H,usedFaces,bytes;} DDPuddleAtlas;
typedef struct{uint16_t face,y,l,r;} DDPuddleSpan;
typedef struct{DDPuddleSpan*items;unsigned cap,n,overflow;} DDPuddlePlan;
typedef struct {DDPuddleRect *rect;const DDPuddleAtlas *page;uint8_t *out;const uint32_t *base,*warp;unsigned coeff;DDPuddlePlan *plan;} DDPuddleStream;
void ddPuddlePrepare(uint32_t*,const uint8_t*,unsigned,int);
unsigned ddPuddleOriginalLuma(const uint32_t*,const uint32_t*,const DDPuddleST*,unsigned);
void ddPuddleAtlasExpand(DDPuddleRect*,unsigned,unsigned);
void ddPuddleAtlasClear(DDPuddleRect*,unsigned);
int ddPuddleAtlasPack(DDPuddleRect*,unsigned,DDPuddleAtlas*);
int ddPuddleStreamRectPlan(const DDPuddleV*,unsigned,const uint16_t*,unsigned,const float*,unsigned,unsigned,unsigned,DDPuddleRect*,DDPuddleAtlas*,DDPuddlePlan*);
int ddPuddleStreamRect(const DDPuddleV*,unsigned,const uint16_t*,unsigned,const float*,unsigned,unsigned,unsigned,DDPuddleRect*,DDPuddleAtlas*);
int ddPuddleStreamFillY(const DDPuddleV*,unsigned,const uint16_t*,unsigned,const float*,unsigned,unsigned,unsigned,DDPuddleStream*,unsigned,unsigned,unsigned);
int ddPuddleStreamFillRange(const DDPuddleV*,unsigned,const uint16_t*,unsigned,const float*,unsigned,unsigned,unsigned,DDPuddleStream*,unsigned,unsigned,unsigned);
int ddPuddleStreamFill(const DDPuddleV*,unsigned,const uint16_t*,unsigned,const float*,unsigned,unsigned,unsigned,DDPuddleStream*,unsigned);
int ddPuddleCertify(const uint32_t*,const uint32_t*,unsigned,const DDPuddleST*,const DDPuddleST*);
#endif
