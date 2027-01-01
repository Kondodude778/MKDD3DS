#pragma once
enum { DD_ENV_NONE, DD_ENV_WORLD_SECOND, DD_ENV_VIEW_BASE, DD_ENV_WORLD_BASE, DD_ENV_VIEW_SECOND_PROJ, DD_ENV_THUNDER_BASE_PROJ, DD_ENV_POS_SECOND_PROJ };
static inline int ddWorldEnv(unsigned env){
    return env==DD_ENV_WORLD_SECOND||env==DD_ENV_WORLD_BASE;
}
static inline unsigned ddEnvUnit(unsigned env){return env==DD_ENV_WORLD_SECOND||env==DD_ENV_VIEW_SECOND_PROJ||env==DD_ENV_POS_SECOND_PROJ;}
typedef struct {
    const unsigned char *data;
    unsigned short w,h;
    unsigned char fmt,s,t,mip,min,mag,slot,edge;
    float low,high,bias;
    unsigned char clamp,aniso;
    unsigned short assetId; // TEX1 owner generation, zero for mutable images
} DDImage;
typedef struct {
    const unsigned char *data;
    unsigned short count;
    unsigned char fmt;
} DDPalette;
enum { DD_RGB_INDIRECT_K0_C0=81, DD_RGB_C0_K0=82 };
enum { DD_RGB_SIGN_WRAP81=92 };
enum { DD_ALPHA_KOOPA_GLOW79=91 };
enum { DD_PLUME_FOAM=83, DD_PLUME_MUD=84, DD_PLUME_WHITE=85, DD_PLUME_TINT=86, DD_PLUME_HALF=87, DD_PLUME_EDGE=88, DD_PLUME_RING=89, DD_PLUME_DARK=90 };
// DDStage.badRGB also encodes supported non-default color operations.
enum { DD_RGB_DEFAULT, DD_RGB_UNSUPPORTED, DD_RGB_SIGNED_ADD,
       DD_RGB_RAMP_X2, DD_RGB_RAMP_X4, DD_RGB_HALF_LIT, DD_RGB_SCALE_X2=8, DD_RGB_SCALE_X4=9, DD_RGB_PREV_RAMP=10 };
typedef struct {
    unsigned char rgb[4],alpha[4],badRGB,badAlpha,coord,map;
} DDStage;
typedef struct {
    DDImage image[8];
    DDPalette lut[20];
    DDStage tev[16];
    unsigned reg[4];
    unsigned count,epoch;
    unsigned konst[4];
    unsigned char kColor[16],kAlpha[16],indirect[16],indCount;
    unsigned char gens,badGen[8],channels,lit[4],materialReg[4];
    unsigned material[2],ambient[2];
    // Packed as ras | tex<<2. Table bytes XOR identity so cleared state is RGBA.
    unsigned char swapMode[16],swapTable[4];
    float uv[2][4];
    unsigned char transformed[2];
    unsigned char lightMask[4],diffuse[4],ambientVertex[4],attenuation[4];
    unsigned char envEnabled,copyUV;
    const struct DDMesh *waveMesh,*sourceMesh;
    unsigned waveShape;
    float envRows[2][4];
    int negative[4][3];
    unsigned char texMatrix[2];
    float uvCross[2][2];
    unsigned char uiValid3,uiMatrix3;float uiRows3[2][4];
} DDTextures;
typedef struct {
    float pos[3],a[3],k[3];
    unsigned rgba;
} DDLight;
extern DDLight ddLights[8];
extern float ddSimpleNormal[3][3];
extern const float (*ddNormals)[3][3];
extern DDTextures ddTextures;
unsigned ddImageBytes(unsigned fmt,unsigned w,unsigned h);
int ddTextureApply(int);
void ddTextureBegin(void);
void ddTextureExit(void);

// GX indirect registers are independent of the material cache.
typedef struct {
    unsigned char source,format,bias,matrix,wrapS,wrapT,add,lod,alpha;
} DDIndirectOp;
typedef struct {
    unsigned char coord[4],map[4],scaleS[4],scaleT[4];
    float matrix[3][2][3];
    signed char exponent[3];
    DDIndirectOp op[16];
} DDIndirect;
extern DDIndirect ddIndirect;
