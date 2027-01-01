// Fixed native PAL solo character entry, cursor, pairing, kart, roulette and race-data procedures.
// No game bytecode/state blobs and no removable-medium or online access here.
using int64_t=s64;using int8_t=s8;static inline double fma(double a,double b,double c){return a*b+c;}
static inline unsigned GCN_CLZ32(unsigned x){return x?__builtin_clz(x):32;}
static inline void psq_load(HCtx*c,uint32_t ea,int r,bool one,int){c->f[r].d=LDF32(ea);c->ps1[r]=one?1.f:LDF32(ea+4);}
static inline void psq_store(HCtx*c,uint32_t ea,int r,bool one,int){STF32(ea,c->f[r].d);if(!one)STF32(ea+4,c->ps1[r]);}
#define HR(x) c->r[x]
#define CRW(a,body) static inline void h##a(HCtx*c){body;}
using CV=JGeometry::TVec3f;
CRW(80029778,HR(3)=hp(((J2DPane*)HR(3))->getBounds()))
CRW(80106f4c,strncpy((char*)HR(3),(char*)HR(4),HR(5)))
CRW(80184234,HR(3)=KartInfo::getKartWeight(EKartID(HR(3))))
CRW(801842a0,HR(3)=KartInfo::getDriverWeight(ECharID(HR(3))))
CRW(801842c4,HR(3)=KartInfo::getDefaultKartID(ECharID(HR(3))))
CRW(801842e8,HR(3)=KartInfo::getPartnerKartID(ECharID(HR(3))))
CRW(801dbc74,HR(3)=SystemRecord::tstSecretKart(EKartID(HR(3)),HR(4)))
CRW(800ec36c,u64 t=OSGetTime();HR(3)=t>>32;HR(4)=t)
CRW(8013fca4,gSequenceInfo.setRandomSeed())
CRW(8013fcd4,HR(3)=gSequenceInfo.getRandom())
CRW(801401b0,HR(3)=gSequenceInfo.getPad2Player((KartGamePad*)HR(4)))
CRW(801676f0,((CharacterSelect3D*)HR(3))->setCharacter(HR(4),HR(5),ECharID(HR(6)),*(CV*)HR(7),*(CV*)HR(8),c->f[1].d))
CRW(80167768,((CharacterSelect3D*)HR(3))->setCharacterStatus(HR(4),HR(5),CharacterSelect3D::CHARACTER_STATUS(HR(6))))
CRW(80167820,((CharacterSelect3D*)HR(3))->setKart(HR(4),EKartID(HR(5)),*(CV*)HR(6),*(CV*)HR(7),c->f[1].d))
CRW(80167888,HR(3)=((CharacterSelect3D*)HR(3))->isCancel(HR(4)))
CRW(801678dc,HR(3)=((CharacterSelect3D*)HR(3))->isNext(HR(4)))
CRW(8018b3d8,gRaceInfo.setConsoleTarget(HR(4),HR(5),HR(6)))
CRW(8018b708,gRaceInfo.setRace(ERaceMode(HR(4)),HR(5),HR(6),HR(7),HR(8)))
CRW(8018b794,gRaceInfo.setKart(HR(4),EKartID(HR(5)),ECharID(HR(6)),(KartGamePad*)HR(7),ECharID(HR(8)),(KartGamePad*)HR(9)))
CRW(8018b824,gRaceInfo.setRaceLevel(ERaceLevel(HR(4))))
#undef CRW
#undef HR

static void h80160788(HCtx*c);
static void h801611b0(HCtx*c);
static void h80161628(HCtx*c);
static void h80161988(HCtx*c);
static void h80161b64(HCtx*c);
static void h80161d6c(HCtx*c);
static void h80161e38(HCtx*c);
static void h80161f04(HCtx*c);
static void h80161fc4(HCtx*c);
static void h80162084(HCtx*c);
static void h80162184(HCtx*c);
static void h801621e8(HCtx*c);
static void h801625d0(HCtx*c);
static void h801626a8(HCtx*c);
static void h80162738(HCtx*c);
static void h80162858(HCtx*c);
static void h8016295c(HCtx*c);
static void h801629d4(HCtx*c);
static void h80162afc(HCtx*c);
static void h801635c4(HCtx*c);
static void h801639bc(HCtx*c);
static void h80163cb0(HCtx*c);
static void h801645c8(HCtx*c);
static void h80164624(HCtx*c);
static void h8016463c(HCtx*c);
static void h80164928(HCtx*c);
static void h801573fc(HCtx*c);
static void h80157c08(HCtx*c);
static void h80160788(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 25);
 if ((!CRB(0))) { goto L_80160D98; }
 c->r[3]=hp(c->state->heading);
 c->r[4] = 0x1u;
 h801e73a0(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 19);
 if ((!CRB(0))) { goto L_80160824; }
 c->f[1].d=0x1.0000080000000p+52;
 c->r[10] = 0x0u;
 c->r[3] = 0x0u;
 c->r[7] = 0x1u;
 c->r[5] = 0x43300000u;
 c->r[0] = 0x2u;
L_801607D8:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[8] = r; }
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_801607E4:
 { uint32_t x = c->r[8], y = c->r[4], r = x + y; c->r[9] = r; }
 ST32((c->r[1] + (uint32_t)8), c->r[5]);
 c->r[6] = LD32((c->r[9] + (uint32_t)4976));
 c->r[4] = c->r[4] + (uint32_t)12;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[31] + (uint32_t)8428));
 c->r[6] = c->r[6] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[6]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[9] + (uint32_t)4980); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801607E4; }
 c->r[10] = c->r[10] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)24;
 c->cr[0] = CMPS((int32_t)c->r[10], 10);
 if ((CRB(0))) {  goto L_801607D8; }
L_80160824:
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_801609E8; }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80160924; }
 if ((!CRB(0))) { goto L_80160850; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8016085C; }
 if ((!CRB(0))) { goto L_801608C0; }
 goto L_801609E8;
L_80160850:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_801609E8; }
 goto L_80160988;
L_8016085C:
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[5] = 0x1u;
 c->ctr = c->r[0];
L_8016086C:
 c->r[0] = c->r[3] + (uint32_t)6536;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016086C; }
 c->r[0] = 0x4u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_80160894:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)6540;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160894; }
 goto L_801609E8;
L_801608C0:
 c->r[0] = 0x7u;
 c->r[3] = 0x0u;
 c->r[5] = 0x1u;
 c->ctr = c->r[0];
L_801608D0:
 c->r[0] = c->r[3] + (uint32_t)6932;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_801608D0; }
 c->r[0] = 0x7u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_801608F8:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)6936;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801608F8; }
 goto L_801609E8;
L_80160924:
 c->r[0] = 0x8u;
 c->r[3] = 0x0u;
 c->r[5] = 0x1u;
 c->ctr = c->r[0];
L_80160934:
 c->r[0] = c->r[3] + (uint32_t)7256;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160934; }
 c->r[0] = 0x8u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_8016095C:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)7260;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016095C; }
 goto L_801609E8;
L_80160988:
 c->r[0] = 0x9u;
 c->r[3] = 0x0u;
 c->r[5] = 0x1u;
 c->ctr = c->r[0];
L_80160998:
 c->r[0] = c->r[3] + (uint32_t)7700;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160998; }
 c->r[0] = 0x9u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_801609C0:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)7704;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801609C0; }
L_801609E8:
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80160ADC; }
 if ((!CRB(0))) { goto L_80160A08; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80160A14; }
 if ((!CRB(0))) { goto L_80160A30; }
 goto L_8016118C;
L_80160A08:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8016118C; }
 goto L_80160C14;
L_80160A14:
 c->r[3] = LD32((c->r[31] + (uint32_t)6560));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 ST32((c->r[31] + (uint32_t)8476), c->r[0]);
 ST32((c->r[31] + (uint32_t)8496), c->r[0]);
 ST32((c->r[31] + (uint32_t)8500), c->r[0]);
 goto L_8016118C;
L_80160A30:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80160AC0; }
 if ((!CRB(0))) { goto L_8016118C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80160A4C; }
 goto L_8016118C;
L_80160A4C:
 c->r[4] = LD32((c->r[31] + (uint32_t)6956));
 c->r[0] = 0x0u;
 
 c->r[5] = 0x0u;
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[3] = LD32((c->r[31] + (uint32_t)6968));
 c->r[4] = LD32((c->r[4] + (uint32_t)4));
 
 
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)6980));
 c->r[4] = 0x0u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x1u;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)7188); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7200); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7212); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7224); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7236); STF32(ea, c->f[0].d); }
 ST32((c->r[31] + (uint32_t)8476), c->r[4]);
 ST32((c->r[31] + (uint32_t)8480), c->r[0]);
 ST32((c->r[31] + (uint32_t)8496), c->r[4]);
 ST32((c->r[31] + (uint32_t)8500), c->r[4]);
 ST32((c->r[31] + (uint32_t)8524), c->r[0]);
 ST32((c->r[31] + (uint32_t)8528), c->r[0]);
 goto L_8016118C;
L_80160AC0:
 c->r[3] = 0x0u;
 c->r[0] = 0x1u;
 ST32((c->r[31] + (uint32_t)8476), c->r[3]);
 ST32((c->r[31] + (uint32_t)8480), c->r[3]);
 ST32((c->r[31] + (uint32_t)8496), c->r[3]);
 ST32((c->r[31] + (uint32_t)8500), c->r[0]);
 goto L_8016118C;
L_80160ADC:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80160BA4; }
 if ((!CRB(0))) { goto L_8016118C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80160AF8; }
 goto L_8016118C;
L_80160AF8:
 c->r[4] = LD32((c->r[31] + (uint32_t)7280));
 c->r[0] = 0x0u;
 
 c->r[5] = 0x0u;
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[3] = LD32((c->r[31] + (uint32_t)7292));
 c->r[4] = LD32((c->r[4] + (uint32_t)4));
 
 
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)7304));
 
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[5] = 0x0u;
 
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 
 c->ctr = c->r[12];
 change(c);
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[4] = 0x0u;
 c->r[3] = 0x1u;
 c->r[0] = 0x2u;
 { uint32_t ea = (c->r[31] + (uint32_t)7596); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7608); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7620); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7632); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7644); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7656); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7668); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7680); STF32(ea, c->f[0].d); }
 ST32((c->r[31] + (uint32_t)8476), c->r[4]);
 ST32((c->r[31] + (uint32_t)8480), c->r[3]);
 ST32((c->r[31] + (uint32_t)8484), c->r[0]);
 ST32((c->r[31] + (uint32_t)8496), c->r[4]);
 ST32((c->r[31] + (uint32_t)8500), c->r[4]);
 ST32((c->r[31] + (uint32_t)8524), c->r[3]);
 ST32((c->r[31] + (uint32_t)8528), c->r[3]);
 ST32((c->r[31] + (uint32_t)8552), c->r[0]);
 ST32((c->r[31] + (uint32_t)8556), c->r[0]);
 goto L_8016118C;
L_80160BA4:
 c->r[3] = LD32((c->r[31] + (uint32_t)6968));
 
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[5] = 0x0u;
 
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 
 c->ctr = c->r[12];
 change(c);
 c->r[4] = LD32((c->r[31] + (uint32_t)6980));
 c->r[5] = 0x0u;
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x1u;
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->r[0] = 0x2u;
 { uint32_t ea = (c->r[31] + (uint32_t)7188); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7200); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7212); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7224); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7236); STF32(ea, c->f[0].d); }
 ST32((c->r[31] + (uint32_t)8476), c->r[5]);
 ST32((c->r[31] + (uint32_t)8480), c->r[5]);
 ST32((c->r[31] + (uint32_t)8484), c->r[3]);
 ST32((c->r[31] + (uint32_t)8496), c->r[5]);
 ST32((c->r[31] + (uint32_t)8500), c->r[3]);
 ST32((c->r[31] + (uint32_t)8524), c->r[0]);
 ST32((c->r[31] + (uint32_t)8528), c->r[0]);
 goto L_8016118C;
L_80160C14:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80160C80; }
 if ((!CRB(0))) { goto L_80160C30; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80160C3C; }
 goto L_8016118C;
L_80160C30:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8016118C; }
 goto L_80160CF0;
L_80160C3C:
 c->r[5] = 0x0u;
 c->r[4] = 0x1u;
 ST32((c->r[31] + (uint32_t)8476), c->r[5]);
 c->r[3] = 0x2u;
 c->r[0] = 0x3u;
 ST32((c->r[31] + (uint32_t)8480), c->r[4]);
 ST32((c->r[31] + (uint32_t)8484), c->r[3]);
 ST32((c->r[31] + (uint32_t)8488), c->r[0]);
 ST32((c->r[31] + (uint32_t)8496), c->r[5]);
 ST32((c->r[31] + (uint32_t)8500), c->r[5]);
 ST32((c->r[31] + (uint32_t)8524), c->r[4]);
 ST32((c->r[31] + (uint32_t)8528), c->r[4]);
 ST32((c->r[31] + (uint32_t)8552), c->r[3]);
 ST32((c->r[31] + (uint32_t)8556), c->r[3]);
 ST32((c->r[31] + (uint32_t)8580), c->r[0]);
 ST32((c->r[31] + (uint32_t)8584), c->r[0]);
 goto L_8016118C;
L_80160C80:
 c->r[3] = LD32((c->r[31] + (uint32_t)6968));
 
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[5] = 0x0u;
 
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 
 c->ctr = c->r[12];
 change(c);
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x0u;
 c->r[4] = 0x1u;
 c->r[3] = 0x2u;
 { uint32_t ea = (c->r[31] + (uint32_t)7188); STF32(ea, c->f[0].d); }
 c->r[0] = 0x3u;
 { uint32_t ea = (c->r[31] + (uint32_t)7200); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7212); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7224); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7236); STF32(ea, c->f[0].d); }
 ST32((c->r[31] + (uint32_t)8476), c->r[5]);
 ST32((c->r[31] + (uint32_t)8480), c->r[5]);
 ST32((c->r[31] + (uint32_t)8484), c->r[4]);
 ST32((c->r[31] + (uint32_t)8488), c->r[4]);
 ST32((c->r[31] + (uint32_t)8496), c->r[5]);
 ST32((c->r[31] + (uint32_t)8500), c->r[4]);
 ST32((c->r[31] + (uint32_t)8524), c->r[3]);
 ST32((c->r[31] + (uint32_t)8528), c->r[0]);
 goto L_8016118C;
L_80160CF0:
 c->r[3] = LD32((c->r[31] + (uint32_t)7292));
 
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[5] = 0x0u;
 
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)7304));
 
 c->r[4]=hp(SceneMenu::mCharCCName);
 c->r[5] = 0x0u;
 
 c->r[4] = LD32((c->r[4] + (uint32_t)12));
 
 c->ctr = c->r[12];
 change(c);
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x0u;
 c->r[4] = 0x1u;
 c->r[3] = 0x2u;
 { uint32_t ea = (c->r[31] + (uint32_t)7596); STF32(ea, c->f[0].d); }
 c->r[0] = 0x3u;
 { uint32_t ea = (c->r[31] + (uint32_t)7608); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7620); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7632); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7644); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7656); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7668); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)7680); STF32(ea, c->f[0].d); }
 ST32((c->r[31] + (uint32_t)8476), c->r[5]);
 ST32((c->r[31] + (uint32_t)8480), c->r[5]);
 ST32((c->r[31] + (uint32_t)8484), c->r[4]);
 ST32((c->r[31] + (uint32_t)8488), c->r[3]);
 ST32((c->r[31] + (uint32_t)8496), c->r[5]);
 ST32((c->r[31] + (uint32_t)8500), c->r[4]);
 ST32((c->r[31] + (uint32_t)8524), c->r[3]);
 ST32((c->r[31] + (uint32_t)8528), c->r[3]);
 ST32((c->r[31] + (uint32_t)8552), c->r[0]);
 ST32((c->r[31] + (uint32_t)8556), c->r[0]);
 goto L_8016118C;
L_80160D98:
 c->f[0].d=0x1.b000000000000p+4;c->ps1[0]=c->f[0].d;
 c->r[12] = 0x0u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->r[8] = 0x0u;
 c->r[0] = 0x2u;
L_80160DB0:
 { uint32_t x = c->r[31], y = c->r[4], r = x + y; c->r[10] = r; }
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[11] = r; }
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 c->ctr = c->r[0];
L_80160DC4:
 c->r[9] = c->r[6] + (uint32_t)4980;
 c->r[7] = c->r[5] + (uint32_t)8684;
 { uint32_t ea = (c->r[10] + c->r[9]); STF32(ea, c->f[0].d); }
 c->r[5] = c->r[5] + (uint32_t)8;
 c->r[6] = c->r[6] + (uint32_t)12;
 ST8((c->r[11] + c->r[7]), c->r[8]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160DC4; }
 c->r[12] = c->r[12] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)24;
 c->cr[0] = CMPS((int32_t)c->r[12], 10);
 c->r[3] = c->r[3] + (uint32_t)16;
 if ((CRB(0))) {  goto L_80160DB0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80160F24; }
 if ((!CRB(0))) { goto L_80160E14; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80160E20; }
 if ((!CRB(0))) { goto L_80160E78; }
 goto L_80161174;
L_80160E14:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80161174; }
 goto L_80161024;
L_80160E20:
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80160E30:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160E50; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160E50; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160E50:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160E6C; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160E6C; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160E6C:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160E30; }
 goto L_80161174;
L_80160E78:
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80160E88:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160EA8; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160EA8; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160EA8:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160EC4; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160EC4; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160EC4:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160E88; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x10u;
 c->ctr = c->r[0];
L_80160EDC:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80160EFC; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160EFC; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_80160EFC:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80160F18; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160F18; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_80160F18:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160EDC; }
 goto L_80161174;
L_80160F24:
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80160F34:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160F54; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160F54; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160F54:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80160F70; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160F70; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80160F70:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160F34; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x2u;
 c->ctr = c->r[0];
L_80160F88:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80160FA8; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160FA8; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_80160FA8:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80160FC4; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160FC4; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_80160FC4:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160F88; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x10u;
 c->ctr = c->r[0];
L_80160FDC:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_80160FFC; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80160FFC; }
 ST32((c->r[31] + (uint32_t)8548), c->r[4]);
L_80160FFC:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_80161018; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161018; }
 ST32((c->r[31] + (uint32_t)8548), c->r[4]);
L_80161018:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80160FDC; }
 goto L_80161174;
L_80161024:
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80161034:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80161054; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161054; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80161054:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80161070; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161070; }
 ST32((c->r[31] + (uint32_t)8492), c->r[4]);
L_80161070:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161034; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x2u;
 c->ctr = c->r[0];
L_80161088:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_801610A8; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_801610A8; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_801610A8:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_801610C4; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_801610C4; }
 ST32((c->r[31] + (uint32_t)8520), c->r[4]);
L_801610C4:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161088; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0xEu;
 c->ctr = c->r[0];
L_801610DC:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_801610FC; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_801610FC; }
 ST32((c->r[31] + (uint32_t)8548), c->r[4]);
L_801610FC:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_80161118; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161118; }
 ST32((c->r[31] + (uint32_t)8548), c->r[4]);
L_80161118:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801610DC; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[4] = 0x10u;
 c->ctr = c->r[0];
L_80161130:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_80161150; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161150; }
 ST32((c->r[31] + (uint32_t)8576), c->r[4]);
L_80161150:
 c->r[0] = LD32((c->r[5] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_8016116C; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_8016116C; }
 ST32((c->r[31] + (uint32_t)8576), c->r[4]);
L_8016116C:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161130; }
L_80161174:
 c->r[4] = LD32((c->r[31] + (uint32_t)8416));
 c->r[3] = 0xDu;
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[4]);
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
L_8016118C:
 c->r[3] = c->r[31];
 h80162afc(c);
 c->r[3] = c->r[31];
 h801635c4(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h801611b0(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[20]); ST32(ea + 4, c->r[21]); ST32(ea + 8, c->r[22]); ST32(ea + 12, c->r[23]); ST32(ea + 16, c->r[24]); ST32(ea + 20, c->r[25]); ST32(ea + 24, c->r[26]); ST32(ea + 28, c->r[27]); ST32(ea + 32, c->r[28]); ST32(ea + 36, c->r[29]); ST32(ea + 40, c->r[30]); ST32(ea + 44, c->r[31]); }
 c->r[24] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)8892));
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(2))) { goto L_80161278; }
 c->r[0] = c->r[3] + (uint32_t)1;
 
 ST32((c->r[24] + (uint32_t)8892), c->r[0]);
 c->r[5]=hp(gpaGamePad);
 c->r[6] = 0x0u;
 c->r[3] = 0x0u;
 c->r[4] = LD32((c->r[24] + (uint32_t)8436));
 c->r[0] = c->r[4] + (uint32_t)1;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[4], 0);
 if ((CRB(0))) { goto L_80161234; }
L_8016120C:
 c->r[4] = LD32((c->r[5] + c->r[3]));
 c->r[4] = LD32((c->r[4] + (uint32_t)24));
 c->r[0] = c->r[4] & 0x20u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8016122C; }
 c->r[0] = c->r[4] & 0x40u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8016122C; }
 c->r[6] = 0x1u;
 goto L_80161234;
L_8016122C:
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016120C; }
L_80161234:
 c->r[0] = c->r[6] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161248; }
 c->r[0] = LD32((c->r[24] + (uint32_t)8892));
 c->cr[0] = CMPS((int32_t)c->r[0], 30);
 if ((!CRB(0))) { goto L_80161254; }
L_80161248:
 c->r[3] = c->r[24];
 h801626a8(c);
 goto L_801613D8;
L_80161254:
 c->r[3] = c->r[24];
 h80162738(c);
 c->r[0] = 0x0u;
 c->r[3] = 0x20000u;
 ST32((c->r[24] + (uint32_t)8892), c->r[0]);
 c->r[4] = c->r[3] + (uint32_t)40;
 c->r[3]=0;
 h80115ea4(c);
 goto L_801613D8;
L_80161278:
 
 c->r[28] = 0x0u;
 c->r[21]=hp(gpaGamePad);
 c->r[20] = 0x0u;
 goto L_801613CC;
L_8016128C:
 c->r[0] = LD32((c->r[24] + (uint32_t)8416));
 c->cr[0] = CMPS((int32_t)c->r[0], 14);
 if ((CRB(2))) { goto L_801613D8; }
 c->r[4] = LD32((c->r[24] + (uint32_t)8444));
 c->r[5] = 0x0u;
 c->r[3] = 0x0u;
 c->r[0] = c->r[4] + (uint32_t)1;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[4], 0);
 if ((CRB(0))) { goto L_801612D0; }
L_801612B4:
 c->r[0] = c->r[3] + (uint32_t)8516;
 c->r[0] = LD32((c->r[24] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_801612C8; }
 c->r[5] = c->r[5] + (uint32_t)1;
L_801612C8:
 c->r[3] = c->r[3] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801612B4; }
L_801612D0:
 c->r[0] = c->r[4] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[5]);
 if ((CRB(2))) { goto L_801613D8; }
 c->r[4] = LD32((c->r[21] + c->r[20]));
 c->r[3] = LD32((c->r[4] + (uint32_t)28));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801612FC; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161988(c);
 goto L_801613C4;
L_801612FC:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161314; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161b64(c);
 goto L_801613C4;
L_80161314:
 c->r[5] = LD32((c->r[4] + (uint32_t)48));
 c->r[0] = c->r[5] & 0x8000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161330; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161d6c(c);
 goto L_801613C4;
L_80161330:
 c->r[0] = c->r[5] & 0x4000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161348; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161e38(c);
 goto L_801613C4;
L_80161348:
 c->r[0] = c->r[5] & 0x1000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161360; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161f04(c);
 goto L_801613C4;
L_80161360:
 c->r[0] = c->r[5] & 0x2000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161378; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80161fc4(c);
 goto L_801613C4;
L_80161378:
 c->r[0] = c->r[3] & 0x10u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161390; }
 c->r[3] = c->r[24];
 c->r[4] = c->r[28];
 h80162084(c);
 goto L_801613C4;
L_80161390:
 c->r[3] = LD32((c->r[4] + (uint32_t)24));
 c->r[0] = c->r[3] & 0x20u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801613C4; }
 c->r[0] = c->r[3] & 0x40u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801613C4; }
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((!CRB(2))) { goto L_801613C4; }
 c->r[3] = c->r[24];
 h801625d0(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801613C4; }
 c->r[0] = 0x1u;
 ST32((c->r[24] + (uint32_t)8892), c->r[0]);
L_801613C4:
 c->r[28] = c->r[28] + (uint32_t)1;
 c->r[20] = c->r[20] + (uint32_t)4;
L_801613CC:
 c->r[0] = LD32((c->r[24] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[28], (int32_t)c->r[0]);
 if ((!CRB(1))) {  goto L_8016128C; }
L_801613D8:
 c->f[30].d=0x1.0000000000000p+0;c->ps1[30]=c->f[30].d;
 c->r[27] = 0x0u;
 c->f[31].d=0x1.a000000000000p+4;c->ps1[31]=c->f[31].d;
 c->r[23] = 0x0u;
 c->r[22] = 0x0u;
L_801613EC:
 { uint32_t x = c->r[24], y = c->r[22], r = x + y; c->r[31] = r; }
 { uint32_t x = c->r[24], y = c->r[23], r = x + y; c->r[30] = r; }
 c->r[26] = 0x0u;
 c->r[21] = 0x0u;
 c->r[20] = 0x0u;
L_80161400:
 c->r[0] = c->r[20] + (uint32_t)4980;
 { uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[31].d, c->f[1].d);
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[1].d); }
 if ((!CRB(2))) { goto L_801614F8; }
 { uint32_t x = c->r[30], y = c->r[21], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8684));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80161508; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8684), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)8688));
 c->r[3] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
 c->r[0] = c->r[3] + (uint32_t)8476;
 c->r[0] = LD32((c->r[24] + c->r[0]));
 c->r[3] = (uint32_t)((int32_t)c->r[4] * 28);
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 28);
 c->r[28] = c->r[3] + (uint32_t)8492;
 c->r[25] = LD32((c->r[24] + c->r[28]));
 { uint32_t x = c->r[24], y = c->r[0], r = x + y; c->r[29] = r; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[4]);
 if ((!CRB(2))) { goto L_8016146C; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_801614C0; }
L_8016146C:
 c->r[0] = LD32((c->r[29] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[4]);
 if ((!CRB(2))) { goto L_801614B8; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_801614B8; }
 c->r[3] = c->r[24];
 h80162858(c);
 c->r[3] = 0x14u;
L_80161490:
 c->r[4] = c->r[25] + (uint32_t)1;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[25] = r; }
 c->r[0] = c->r[25] + (uint32_t)8844;
 c->r[0] = LD8((c->r[24] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) {  goto L_80161490; }
 ST32((c->r[24] + c->r[28]), c->r[25]);
 goto L_801614C0;
L_801614B8:
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[24] + c->r[28]), c->r[0]);
L_801614C0:
 c->r[0] = LD32((c->r[29] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_80161508; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_80161508; }
 c->r[0] = 0x1u;
 c->r[3] = c->r[24];
 ST32((c->r[29] + (uint32_t)8516), c->r[0]);
 c->r[4] = LD32((c->r[29] + (uint32_t)8504));
 c->r[5] = LD32((c->r[29] + (uint32_t)8508));
 h8016295c(c);
 ST32((c->r[29] + (uint32_t)8512), c->r[3]);
 goto L_80161508;
L_801614F8:
 c->f[0].d=0x1.b000000000000p+4;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_80161508; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
L_80161508:
 c->r[26] = c->r[26] + (uint32_t)1;
 c->r[20] = c->r[20] + (uint32_t)12;
 c->cr[0] = CMPS((int32_t)c->r[26], 2);
 c->r[21] = c->r[21] + (uint32_t)8;
 if ((CRB(0))) {  goto L_80161400; }
 c->r[27] = c->r[27] + (uint32_t)1;
 c->r[22] = c->r[22] + (uint32_t)24;
 c->cr[0] = CMPS((int32_t)c->r[27], 10);
 c->r[23] = c->r[23] + (uint32_t)16;
 if ((CRB(0))) {  goto L_801613EC; }
 c->r[3] = c->r[24];
 h80162afc(c);
 c->r[21] = 0x0u;
 c->r[22] = 0x0u;
 c->r[25] = 0x0u;
 goto L_801615D8;
L_80161548:
 c->r[20] = c->r[25] + (uint32_t)8516;
 c->r[0] = LD32((c->r[24] + c->r[20]));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_80161584; }
 c->r[3] = LD32((c->r[24] + (uint32_t)8212));
 c->r[4] = c->r[22];
 c->r[5] = 0x0u;
 c->r[6] = 0x2u;
 h80167768(c);
 c->r[3] = LD32((c->r[24] + (uint32_t)8212));
 c->r[4] = c->r[22];
 c->r[5] = 0x1u;
 c->r[6] = 0x2u;
 h80167768(c);
 goto L_801615AC;
L_80161584:
 c->r[3] = LD32((c->r[24] + (uint32_t)8212));
 c->r[4] = c->r[22];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80167768(c);
 c->r[3] = LD32((c->r[24] + (uint32_t)8212));
 c->r[4] = c->r[22];
 c->r[5] = 0x1u;
 c->r[6] = 0x1u;
 h80167768(c);
L_801615AC:
 c->r[0] = LD32((c->r[24] + c->r[20]));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_801615D0; }
 c->r[3] = LD32((c->r[24] + (uint32_t)8212));
 c->r[4] = c->r[22];
 h801678dc(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801615D0; }
 c->r[21] = c->r[21] + (uint32_t)1;
L_801615D0:
 c->r[22] = c->r[22] + (uint32_t)1;
 c->r[25] = c->r[25] + (uint32_t)28;
L_801615D8:
 c->r[3] = LD32((c->r[24] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[22], (int32_t)c->r[3]);
 if ((!CRB(1))) {  goto L_80161548; }
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[21]);
 if ((!CRB(2))) { goto L_801615FC; }
 c->r[3] = c->r[24];
 h80163cb0(c);
 goto L_80161604;
L_801615FC:
 c->r[3] = c->r[24];
 h801635c4(c);
L_80161604:
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->r[20] = LD32(ea + 0); c->r[21] = LD32(ea + 4); c->r[22] = LD32(ea + 8); c->r[23] = LD32(ea + 12); c->r[24] = LD32(ea + 16); c->r[25] = LD32(ea + 20); c->r[26] = LD32(ea + 24); c->r[27] = LD32(ea + 28); c->r[28] = LD32(ea + 32); c->r[29] = LD32(ea + 36); c->r[30] = LD32(ea + 40); c->r[31] = LD32(ea + 44); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h80161628(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 25);
 if ((!CRB(0))) { goto L_801617F4; }
 c->r[3]=hp(c->state->heading);
 h801e7480(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 5);
 if ((CRB(0))) { goto L_80161914; }
 c->f[1].d=0x1.0000080000000p+52;
 c->r[9] = 0x0u;
 c->r[3] = 0x0u;
 c->r[6] = 0x43300000u;
 c->r[0] = 0x2u;
L_80161670:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[8] = r; }
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_8016167C:
 c->r[7] = LD32((c->r[31] + (uint32_t)8428));
 c->r[5] = c->r[4] + (uint32_t)4980;
 ST32((c->r[1] + (uint32_t)8), c->r[6]);
 c->r[4] = c->r[4] + (uint32_t)12;
 { uint64_t t = (uint64_t)(uint32_t)~c->r[7] + (uint32_t)24 + 1; c->r[7] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[7] = c->r[7] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[7]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[8] + c->r[5]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016167C; }
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)24;
 c->cr[0] = CMPS((int32_t)c->r[9], 10);
 if ((CRB(0))) {  goto L_80161670; }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8016176C; }
 if ((!CRB(0))) { goto L_801616D8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_801616E4; }
 if ((!CRB(0))) { goto L_80161728; }
 goto L_80161914;
L_801616D8:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80161914; }
 goto L_801617B0;
L_801616E4:
 c->r[0] = 0x4u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_801616F8:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)6540;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint64_t t = (uint64_t)(uint32_t)~c->r[5] + (uint32_t)24 + 1; c->r[5] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801616F8; }
 goto L_80161914;
L_80161728:
 c->r[0] = 0x7u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_8016173C:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)6936;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint64_t t = (uint64_t)(uint32_t)~c->r[5] + (uint32_t)24 + 1; c->r[5] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016173C; }
 goto L_80161914;
L_8016176C:
 c->r[0] = 0x8u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_80161780:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)7260;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint64_t t = (uint64_t)(uint32_t)~c->r[5] + (uint32_t)24 + 1; c->r[5] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161780; }
 goto L_80161914;
L_801617B0:
 c->r[0] = 0x9u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x0u;
 c->r[4] = 0x43300000u;
 c->ctr = c->r[0];
L_801617C4:
 c->r[5] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)7704;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint64_t t = (uint64_t)(uint32_t)~c->r[5] + (uint32_t)24 + 1; c->r[5] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801617C4; }
 goto L_80161914;
L_801617F4:
 c->r[8] = 0x0u;
 c->r[3] = 0x0u;
 c->r[6] = 0x0u;
 c->r[0] = 0x2u;
L_80161804:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[7] = r; }
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80161810:
 c->r[5] = c->r[4] + (uint32_t)4976;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = LD32((c->r[7] + c->r[5]));
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161810; }
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)24;
 c->cr[0] = CMPS((int32_t)c->r[8], 10);
 if ((CRB(0))) {  goto L_80161804; }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_801618B0; }
 if ((!CRB(0))) { goto L_80161854; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80161860; }
 if ((!CRB(0))) { goto L_80161888; }
 goto L_801618FC;
L_80161854:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_801618FC; }
 goto L_801618D8;
L_80161860:
 c->r[0] = 0x9u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80161870:
 c->r[0] = c->r[3] + (uint32_t)6536;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161870; }
 goto L_801618FC;
L_80161888:
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80161898:
 c->r[0] = c->r[3] + (uint32_t)6932;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161898; }
 goto L_801618FC;
L_801618B0:
 c->r[0] = 0x1Bu;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801618C0:
 c->r[0] = c->r[3] + (uint32_t)7256;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_801618C0; }
 goto L_801618FC;
L_801618D8:
 c->r[0] = 0x1Au;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801618E8:
 c->r[0] = c->r[3] + (uint32_t)7700;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_801618E8; }
L_801618FC:
 c->r[3] = LD32((c->r[31] + (uint32_t)8416));
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 c->r[3] = LD32((c->r[31] + (uint32_t)8424));
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
L_80161914:
 c->r[3] = c->r[31];
 h80162afc(c);
 c->r[3] = c->r[31];
 h801635c4(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80161988(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[28] = c->r[3];
 c->r[29] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161B50; }
 c->r[0] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8476));
 c->r[31] = (uint32_t)((int32_t)c->r[0] * 28);
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80161AEC; }
 if ((!CRB(0))) { goto L_80161B50; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_801619E0; }
 goto L_80161B50;
 goto L_80161B50;
L_801619E0:
 c->r[0] = (uint32_t)((int32_t)c->r[29] * 28);
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[30] = LD32((c->r[3] + (uint32_t)8492));
 c->cr[0] = CMPS((int32_t)c->r[30], -1);
 if ((CRB(2))) { goto L_80161B50; }
 
 c->r[0] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
 c->r[4]=hp(SceneMenu::mCharVoice);
 c->r[3]=0;
 c->r[4] = LD32((c->r[4] + c->r[0]));
 h80115ea4(c);
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[4] = r; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if ((!CRB(2))) { goto L_80161A7C; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161A7C; }
 { int32_t x = (int32_t)c->r[30]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[3] = ROTL(c->r[30], 1) & 0x1u;
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[0] = c->r[30] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 ST32((c->r[4] + (uint32_t)8504), c->r[30]);
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[4] = r; }
 c->r[0] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
 c->r[3] = (uint32_t)((int32_t)c->r[5] * 24);
 c->f[0].d=0x1.3000000000000p+4;c->ps1[0]=c->f[0].d;
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[0] = r; }
 c->r[7] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
 c->r[5] = (uint32_t)((int32_t)c->r[4] * 12);
 c->r[4] = 0x1u;
 { uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[6] = r; }
 { uint32_t x = c->r[0], y = c->r[7], r = x + y; c->r[3] = r; }
 { uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
 { uint32_t ea = (c->r[5] + (uint32_t)4980); STF32(ea, c->f[0].d); }
 ST8((c->r[3] + (uint32_t)8684), c->r[4]);
 ST32((c->r[3] + (uint32_t)8688), c->r[29]);
 goto L_80161B50;
L_80161A7C:
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[4] = r; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if ((!CRB(2))) { goto L_80161B50; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161B50; }
 { int32_t x = (int32_t)c->r[30]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[3] = ROTL(c->r[30], 1) & 0x1u;
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[0] = c->r[30] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 ST32((c->r[4] + (uint32_t)8508), c->r[30]);
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[4] = r; }
 c->r[0] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
 c->r[3] = (uint32_t)((int32_t)c->r[5] * 24);
 c->f[0].d=0x1.3000000000000p+4;c->ps1[0]=c->f[0].d;
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[0] = r; }
 c->r[7] = ROTL(c->r[4], 3) & 0xFFFFFFF8u;
 c->r[5] = (uint32_t)((int32_t)c->r[4] * 12);
 c->r[4] = 0x1u;
 { uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[6] = r; }
 { uint32_t x = c->r[0], y = c->r[7], r = x + y; c->r[3] = r; }
 { uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
 { uint32_t ea = (c->r[5] + (uint32_t)4980); STF32(ea, c->f[0].d); }
 ST8((c->r[3] + (uint32_t)8684), c->r[4]);
 ST32((c->r[3] + (uint32_t)8688), c->r[29]);
 goto L_80161B50;
L_80161AEC:
 c->r[0] = LD32((c->r[3] + (uint32_t)8504));
 c->r[29] = LD32((c->r[3] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(0))) { goto L_80161B1C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_80161B1C; }
 
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[4]=hp(SceneMenu::mCharGoVoice);
 c->r[3]=0;
 c->r[4] = LD32((c->r[4] + c->r[0]));
 h80115ea4(c);
L_80161B1C:
 c->cr[0] = CMPS((int32_t)c->r[29], 0);
 if ((CRB(0))) { goto L_80161B44; }
 c->cr[0] = CMPS((int32_t)c->r[29], 20);
 if ((!CRB(0))) { goto L_80161B44; }
 
 c->r[0] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
 c->r[4]=hp(SceneMenu::mCharGoVoice);
 c->r[3]=0;
 c->r[4] = LD32((c->r[4] + c->r[0]));
 h80115ea4(c);
L_80161B44:
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = 0x2u;
 ST32((c->r[3] + (uint32_t)8516), c->r[0]);
L_80161B50:
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80161b64(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)12); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); }
 c->r[28] = c->r[3];
 c->r[29] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161D58; }
 c->r[0] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[4] = LD32((c->r[3] + (uint32_t)8476));
 c->r[31] = (uint32_t)((int32_t)c->r[4] * 28);
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[30] = r; }
 c->r[0] = LD32((c->r[30] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80161C8C; }
 if ((!CRB(0))) { goto L_80161BB8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80161BC4; }
 goto L_80161D58;
L_80161BB8:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80161D58; }
 goto L_80161D30;
L_80161BC4:
 c->cr[0] = CMPS((int32_t)c->r[29], 0);
 if ((!CRB(2))) { goto L_80161C8C; }
 c->r[0] = LD32((c->r[28] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80161BE4; }
 c->r[0] = LD32((c->r[28] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161C8C; }
L_80161BE4:
 c->r[0] = LD32((c->r[28] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80161BFC; }
 c->r[0] = LD32((c->r[28] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80161C8C; }
L_80161BFC:
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)5;
 h80115ea4(c);
 c->r[0] = LD32((c->r[28] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_80161C34; }
 if ((!CRB(0))) { goto L_80161C3C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80161C28; }
 goto L_80161C3C;
L_80161C28:
 c->r[0] = 0x6u;
 ST32((c->r[28] + (uint32_t)8424), c->r[0]);
 goto L_80161C3C;
L_80161C34:
 c->r[0] = 0x9u;
 ST32((c->r[28] + (uint32_t)8424), c->r[0]);
L_80161C3C:
 c->r[0] = 0xEu;
 c->r[5] = 0x0u;
 ST32((c->r[28] + (uint32_t)8416), c->r[0]);
 c->r[4] = 0xDu;
 c->r[0] = 0x4u;
 c->r[3] = c->r[5];
 ST32((c->r[28] + (uint32_t)8420), c->r[4]);
 c->r[4] = 0xFFFFFFFFu;
 ST32((c->r[28] + (uint32_t)8428), c->r[5]);
 c->ctr = c->r[0];
L_80161C64:
 { uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[6] = r; }
 c->r[3] = c->r[3] + (uint32_t)28;
 ST32((c->r[6] + (uint32_t)8492), c->r[4]);
 ST32((c->r[6] + (uint32_t)8496), c->r[4]);
 ST32((c->r[6] + (uint32_t)8500), c->r[4]);
 ST32((c->r[6] + (uint32_t)8504), c->r[4]);
 ST32((c->r[6] + (uint32_t)8508), c->r[4]);
 ST32((c->r[6] + (uint32_t)8512), c->r[4]);
 ST32((c->r[6] + (uint32_t)8516), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80161C64; }
L_80161C8C:
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[27] = r; }
 c->r[6] = 0xFFFFFFFFu;
 c->r[0] = LD32((c->r[27] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if ((!CRB(2))) { goto L_80161CCC; }
 c->r[0] = LD32((c->r[27] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_80161CCC; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)13;
 h80115ea4(c);
 c->r[6] = LD32((c->r[27] + (uint32_t)8508));
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[27] + (uint32_t)8508), c->r[0]);
 goto L_80161D04;
L_80161CCC:
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[27] = r; }
 c->r[0] = LD32((c->r[27] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if ((!CRB(2))) { goto L_80161D04; }
 c->r[0] = LD32((c->r[27] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_80161D04; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)13;
 h80115ea4(c);
 c->r[6] = LD32((c->r[27] + (uint32_t)8504));
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[27] + (uint32_t)8504), c->r[0]);
L_80161D04:
 c->cr[0] = CMPS((int32_t)c->r[6], -1);
 if ((CRB(2))) { goto L_80161D58; }
 c->r[5] = (uint32_t)((int32_t)c->r[29] * 28);
 c->r[4] = 0x0u;
 { uint32_t x = c->r[28], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = 0xFFFFFFFFu;
 { uint32_t x = c->r[28], y = c->r[5], r = x + y; c->r[5] = r; }
 ST32((c->r[5] + (uint32_t)8492), c->r[6]);
 ST32((c->r[30] + (uint32_t)8516), c->r[4]);
 ST32((c->r[3] + (uint32_t)8512), c->r[0]);
 goto L_80161D58;
L_80161D30:
 c->r[3] = LD32((c->r[28] + (uint32_t)8212));
 h80167888(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161D58; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)5;
 h80115ea4(c);
 c->r[0] = 0x1u;
 ST32((c->r[30] + (uint32_t)8516), c->r[0]);
L_80161D58:
 { uint32_t ea = (c->r[1] + (uint32_t)12); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80161d6c(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161E24; }
 c->r[5] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[30], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8476));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 28);
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80161DB8; }
 if ((CRB(0))) { goto L_80161E24; }
 goto L_80161E24;
L_80161DB8:
 c->r[0] = (uint32_t)((int32_t)c->r[31] * 28);
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[31] = r; }
 c->r[4] = LD32((c->r[31] + (uint32_t)8492));
 c->cr[0] = CMPS((int32_t)c->r[4], -1);
 if ((CRB(2))) { goto L_80161E24; }
 
 c->r[3]=hp(gpaGamePad);
 c->r[3] = LD32((c->r[3] + c->r[5]));
 c->r[3] = LD32((c->r[3] + (uint32_t)48));
 c->r[0] = c->r[3] & 0x1000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161DF8; }
 c->r[3] = c->r[30];
 c->r[5] = 0x1u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80161E24;
L_80161DF8:
 c->r[0] = c->r[3] & 0x2000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161E14; }
 c->r[3] = c->r[30];
 c->r[5] = 0x2u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80161E24;
L_80161E14:
 c->r[3] = c->r[30];
 c->r[5] = 0x0u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
L_80161E24:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80161e38(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161EF0; }
 c->r[5] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[30], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8476));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 28);
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80161E84; }
 if ((CRB(0))) { goto L_80161EF0; }
 goto L_80161EF0;
L_80161E84:
 c->r[0] = (uint32_t)((int32_t)c->r[31] * 28);
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[31] = r; }
 c->r[4] = LD32((c->r[31] + (uint32_t)8492));
 c->cr[0] = CMPS((int32_t)c->r[4], -1);
 if ((CRB(2))) { goto L_80161EF0; }
 
 c->r[3]=hp(gpaGamePad);
 c->r[3] = LD32((c->r[3] + c->r[5]));
 c->r[3] = LD32((c->r[3] + (uint32_t)48));
 c->r[0] = c->r[3] & 0x1000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161EC4; }
 c->r[3] = c->r[30];
 c->r[5] = 0x4u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80161EF0;
L_80161EC4:
 c->r[0] = c->r[3] & 0x2000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80161EE0; }
 c->r[3] = c->r[30];
 c->r[5] = 0x5u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80161EF0;
L_80161EE0:
 c->r[3] = c->r[30];
 c->r[5] = 0x3u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
L_80161EF0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80161f04(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80161FB0; }
 c->r[0] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8476));
 c->r[31] = (uint32_t)((int32_t)c->r[0] * 28);
 { uint32_t x = c->r[29], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80161F84; }
 if ((!CRB(0))) { goto L_80161FB0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80161F5C; }
 goto L_80161FB0;
 goto L_80161FB0;
L_80161F5C:
 c->r[0] = (uint32_t)((int32_t)c->r[30] * 28);
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[31] = r; }
 c->r[4] = LD32((c->r[31] + (uint32_t)8492));
 c->cr[0] = CMPS((int32_t)c->r[4], -1);
 if ((CRB(2))) { goto L_80161FB0; }
 c->r[3] = c->r[29];
 c->r[5] = 0x6u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80161FB0;
L_80161F84:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 { uint32_t x = c->r[29], y = c->r[31], r = x + y; c->r[31] = r; }
 c->r[3] = c->r[29];
 c->r[4] = LD32((c->r[31] + (uint32_t)8504));
 c->r[7] = 0xFFFFFFFFu;
 c->r[5] = LD32((c->r[31] + (uint32_t)8508));
 c->r[6] = LD32((c->r[31] + (uint32_t)8512));
 h801629d4(c);
 ST32((c->r[31] + (uint32_t)8512), c->r[3]);
L_80161FB0:
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80161fc4(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162070; }
 c->r[0] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8476));
 c->r[31] = (uint32_t)((int32_t)c->r[0] * 28);
 { uint32_t x = c->r[29], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80162044; }
 if ((!CRB(0))) { goto L_80162070; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8016201C; }
 goto L_80162070;
 goto L_80162070;
L_8016201C:
 c->r[0] = (uint32_t)((int32_t)c->r[30] * 28);
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[31] = r; }
 c->r[4] = LD32((c->r[31] + (uint32_t)8492));
 c->cr[0] = CMPS((int32_t)c->r[4], -1);
 if ((CRB(2))) { goto L_80162070; }
 c->r[3] = c->r[29];
 c->r[5] = 0x7u;
 h801621e8(c);
 ST32((c->r[31] + (uint32_t)8492), c->r[3]);
 goto L_80162070;
L_80162044:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 { uint32_t x = c->r[29], y = c->r[31], r = x + y; c->r[31] = r; }
 c->r[3] = c->r[29];
 c->r[4] = LD32((c->r[31] + (uint32_t)8504));
 c->r[7] = 0x1u;
 c->r[5] = LD32((c->r[31] + (uint32_t)8508));
 c->r[6] = LD32((c->r[31] + (uint32_t)8512));
 h801629d4(c);
 ST32((c->r[31] + (uint32_t)8512), c->r[3]);
L_80162070:
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80162084(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = c->r[4];
 h80162184(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162170; }
 c->r[4] = LD32((c->r[29] + (uint32_t)8436));
 c->r[0] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[31] = 0x0u;
 c->r[0] = c->r[4] + (uint32_t)1;
 c->r[5] = LD32((c->r[3] + (uint32_t)8476));
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[4], 0);
 if ((CRB(0))) { goto L_801620F4; }
L_801620D0:
 c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[31]);
 if ((CRB(2))) { goto L_801620E8; }
 c->r[0] = c->r[3] + (uint32_t)8476;
 c->r[0] = LD32((c->r[29] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_801620F4; }
L_801620E8:
 c->r[31] = c->r[31] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801620D0; }
L_801620F4:
 c->r[28] = (uint32_t)((int32_t)c->r[5] * 28);
 { uint32_t x = c->r[29], y = c->r[28], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80162114; }
 if ((!CRB(0))) { goto L_80162170; }
 goto L_80162170;
 goto L_80162170;
L_80162114:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 { uint32_t x = c->r[29], y = c->r[28], r = x + y; c->r[3] = r; }
 c->r[4] = LD32((c->r[3] + (uint32_t)8504));
 c->r[0] = LD32((c->r[3] + (uint32_t)8508));
 ST32((c->r[3] + (uint32_t)8504), c->r[0]);
 ST32((c->r[3] + (uint32_t)8508), c->r[4]);
 c->r[4] = LD32((c->r[3] + (uint32_t)8496));
 c->r[0] = LD32((c->r[3] + (uint32_t)8500));
 ST32((c->r[3] + (uint32_t)8496), c->r[0]);
 ST32((c->r[3] + (uint32_t)8500), c->r[4]);
 c->r[0] = LD32((c->r[29] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[31], (int32_t)c->r[0]);
 if ((CRB(1))) { goto L_80162170; }
 c->r[3] = (uint32_t)((int32_t)c->r[30] * 28);
 c->r[0] = (uint32_t)((int32_t)c->r[31] * 28);
 { uint32_t x = c->r[29], y = c->r[3], r = x + y; c->r[3] = r; }
 c->r[5] = LD32((c->r[3] + (uint32_t)8492));
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8492));
 ST32((c->r[3] + (uint32_t)8492), c->r[0]);
 ST32((c->r[4] + (uint32_t)8492), c->r[5]);
L_80162170:
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80162184(HCtx*c) {
 c->r[0] = 0x14u;
 c->r[7] = 0x0u;
 c->ctr = c->r[0];
L_80162190:
 c->r[5] = ROTL(c->r[7], 1) & 0x1u;
 c->r[0] = c->r[7] & 0x1u;
 { int32_t x = (int32_t)c->r[7]; c->r[6] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[0] = c->r[0] ^ c->r[5];
 { uint32_t x = c->r[6], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 { uint32_t x = ~c->r[5], y = c->r[0], r = y - c->r[5]; c->r[0] = r; }
 c->r[5] = ROTL(c->r[6], 4) & 0xFFFFFFF0u;
 c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
 { uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[5] = r; }
 { uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8688));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_801621D8; }
 c->r[0] = LD8((c->r[5] + (uint32_t)8684));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801621D8; }
 c->r[3] = 0x1u;
 return;
L_801621D8:
 c->r[7] = c->r[7] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162190; }
 c->r[3] = 0x0u;
 return;
}
static void h801621e8(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)12); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); }
 c->r[29] = c->r[4];
 c->r[28] = c->r[3];
 c->r[27] = c->r[5];
 c->r[31] = c->r[29];
 c->r[30] = c->r[29];
 h80162858(c);
 c->cr[0] = CMPU(c->r[27], 0x7u);
 { uint32_t x = c->r[28], y = c->r[29], r = x + y; c->r[3] = r; }
 c->r[0] = 0x1u;
 ST8((c->r[3] + (uint32_t)8844), c->r[0]);
 if ((CRB(1))) { goto L_801625A4; }
 
 c->r[0] = ROTL(c->r[27], 2) & 0xFFFFFFFCu;
 
 
 
 if(c->r[29]<20&&c->r[27]<=7){
    int id=c->r[29],dir=c->r[27],x=(id/2)%5,y=2*(id/10)+(id&1);
    int dx=(dir==1||dir==4||dir==6)?-1:(dir==2||dir==5||dir==7)?1:0;
    int dy=dir<3?-1:dir<6?1:0;
    for(int step=1;step<=20;++step){
        x=(x+dx+5)%5;y=(y+dy+4)%4;
        int to=(y/2)*10+x*2+(y&1);
        if(LD8(c->r[28]+8844+to)){c->r[30]=to;break;}
    }
    goto L_801625A4;
 }
 switch(c->r[27]){case 0:goto L_8016223C;case 1:goto L_80162280;case 2:goto L_80162334;case 3:goto L_8016223C;case 4:goto L_801623E8;case 5:goto L_8016249C;case 6:goto L_80162550;case 7:goto L_8016257C;default:goto L_801625A4;}
L_8016223C:
 c->r[3] = ROTL(c->r[29], 1) & 0x1u;
 c->r[0] = c->r[29] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80162268; }
 { uint32_t x = c->r[28], y = c->r[29], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8843));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[29] + (uint32_t)-1;
 goto L_801625A4;
L_80162268:
 { uint32_t x = c->r[28], y = c->r[29], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8845));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[29] + (uint32_t)1;
 goto L_801625A4;
L_80162280:
 c->r[4] = c->r[29] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[29] = r; }
 c->cr[0] = CMPS((int32_t)c->r[29], 8);
 if ((CRB(2))) { goto L_801622A4; }
 c->cr[0] = CMPS((int32_t)c->r[29], 9);
 if ((!CRB(2))) { goto L_801622D0; }
L_801622A4:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162308; }
 c->r[4] = c->r[29] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[29] = r; }
 goto L_80162308;
L_801622D0:
 c->cr[0] = CMPS((int32_t)c->r[29], 18);
 if ((CRB(2))) { goto L_801622E0; }
 c->cr[0] = CMPS((int32_t)c->r[29], 19);
 if ((!CRB(2))) { goto L_80162308; }
L_801622E0:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162308; }
 c->r[4] = c->r[29] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[29] = r; }
L_80162308:
 c->r[3] = ROTL(c->r[29], 1) & 0x1u;
 c->r[0] = c->r[29] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801625A4; }
 { uint32_t x = c->r[28], y = c->r[29], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8843));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[29] + (uint32_t)-1;
 goto L_801625A4;
L_80162334:
 c->r[4] = c->r[29] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 c->cr[0] = CMPS((int32_t)c->r[4], 8);
 if ((CRB(2))) { goto L_80162358; }
 c->cr[0] = CMPS((int32_t)c->r[4], 9);
 if ((!CRB(2))) { goto L_80162384; }
L_80162358:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801623BC; }
 c->r[4] = c->r[4] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 goto L_801623BC;
L_80162384:
 c->cr[0] = CMPS((int32_t)c->r[4], 18);
 if ((CRB(2))) { goto L_80162394; }
 c->cr[0] = CMPS((int32_t)c->r[4], 19);
 if ((!CRB(2))) { goto L_801623BC; }
L_80162394:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801623BC; }
 c->r[4] = c->r[4] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
L_801623BC:
 c->r[3] = ROTL(c->r[4], 1) & 0x1u;
 c->r[0] = c->r[4] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801625A4; }
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8843));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[4] + (uint32_t)-1;
 goto L_801625A4;
L_801623E8:
 c->r[4] = c->r[29] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 c->cr[0] = CMPS((int32_t)c->r[4], 8);
 if ((CRB(2))) { goto L_8016240C; }
 c->cr[0] = CMPS((int32_t)c->r[4], 9);
 if ((!CRB(2))) { goto L_80162438; }
L_8016240C:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162470; }
 c->r[4] = c->r[4] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 goto L_80162470;
L_80162438:
 c->cr[0] = CMPS((int32_t)c->r[4], 18);
 if ((CRB(2))) { goto L_80162448; }
 c->cr[0] = CMPS((int32_t)c->r[4], 19);
 if ((!CRB(2))) { goto L_80162470; }
L_80162448:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162470; }
 c->r[4] = c->r[4] + (uint32_t)18;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
L_80162470:
 c->r[3] = ROTL(c->r[4], 1) & 0x1u;
 c->r[0] = c->r[4] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801625A4; }
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8845));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[4] + (uint32_t)1;
 goto L_801625A4;
L_8016249C:
 c->r[4] = c->r[29] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 c->cr[0] = CMPS((int32_t)c->r[4], 8);
 if ((CRB(2))) { goto L_801624C0; }
 c->cr[0] = CMPS((int32_t)c->r[4], 9);
 if ((!CRB(2))) { goto L_801624EC; }
L_801624C0:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162524; }
 c->r[4] = c->r[4] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
 goto L_80162524;
L_801624EC:
 c->cr[0] = CMPS((int32_t)c->r[4], 18);
 if ((CRB(2))) { goto L_801624FC; }
 c->cr[0] = CMPS((int32_t)c->r[4], 19);
 if ((!CRB(2))) { goto L_80162524; }
L_801624FC:
 
 c->r[3]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162524; }
 c->r[4] = c->r[4] + (uint32_t)22;
 c->r[3] = 0x14u;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[4] = r; }
L_80162524:
 c->r[3] = ROTL(c->r[4], 1) & 0x1u;
 c->r[0] = c->r[4] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801625A4; }
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8845));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801625A4; }
 c->r[30] = c->r[4] + (uint32_t)1;
 goto L_801625A4;
L_80162550:
 c->r[3] = 0x14u;
L_80162554:
 c->r[4] = c->r[29] + (uint32_t)18;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[29] = r; }
 c->r[0] = c->r[29] + (uint32_t)8844;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) {  goto L_80162554; }
 c->r[30] = c->r[29];
 goto L_801625A4;
L_8016257C:
 c->r[3] = 0x14u;
L_80162580:
 c->r[4] = c->r[29] + (uint32_t)22;
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[29] = r; }
 c->r[0] = c->r[29] + (uint32_t)8844;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) {  goto L_80162580; }
 c->r[30] = c->r[29];
L_801625A4:
 c->cr[0] = CMPS((int32_t)c->r[31], (int32_t)c->r[30]);
 if ((CRB(2))) { goto L_801625B8; }
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
L_801625B8:
 c->r[3] = c->r[30];
 { uint32_t ea = (c->r[1] + (uint32_t)12); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h801625d0(HCtx*c) {
 c->r[7] = LD32((c->r[3] + (uint32_t)8436));
 c->r[8] = 0x1u;
 c->r[9] = 0x0u;
 goto L_80162654;
L_801625E0:
 c->r[0] = 0x14u;
 c->r[6] = 0x0u;
 c->ctr = c->r[0];
L_801625EC:
 c->r[4] = ROTL(c->r[6], 1) & 0x1u;
 c->r[0] = c->r[6] & 0x1u;
 { int32_t x = (int32_t)c->r[6]; c->r[5] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[0] = c->r[0] ^ c->r[4];
 { uint32_t x = c->r[5], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
 { uint32_t x = ~c->r[4], y = c->r[0], r = y - c->r[4]; c->r[0] = r; }
 c->r[4] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
 c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
 { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[4] = r; }
 c->r[0] = LD32((c->r[4] + (uint32_t)8688));
 c->cr[0] = CMPS((int32_t)c->r[9], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_80162634; }
 c->r[0] = LD8((c->r[4] + (uint32_t)8684));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80162634; }
 c->r[0] = 0x1u;
 goto L_80162640;
L_80162634:
 c->r[6] = c->r[6] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801625EC; }
 c->r[0] = 0x0u;
L_80162640:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80162650; }
 c->r[8] = 0x0u;
 goto L_8016265C;
L_80162650:
 c->r[9] = c->r[9] + (uint32_t)1;
L_80162654:
 c->cr[0] = CMPS((int32_t)c->r[9], (int32_t)c->r[7]);
 if ((!CRB(1))) {  goto L_801625E0; }
L_8016265C:
 c->r[5] = LD32((c->r[3] + (uint32_t)8444));
 c->r[4] = 0x0u;
 c->r[0] = c->r[5] + (uint32_t)1;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[5], 0);
 if ((CRB(0))) { goto L_801626A0; }
L_80162674:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_80162690; }
 c->r[0] = LD32((c->r[5] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_80162698; }
L_80162690:
 c->r[8] = 0x0u;
 goto L_801626A0;
L_80162698:
 c->r[4] = c->r[4] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162674; }
L_801626A0:
 c->r[3] = c->r[8];
 return;
}
static void h801626a8(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[3] = 0x5u;
 c->r[4] = LD32((c->r[29] + (uint32_t)8428));
 { int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162724; }
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[3] = c->r[29];
 h801645c8(c);
 c->r[30] = 0x0u;
 c->r[31] = 0x0u;
 goto L_80162718;
L_801626F4:
 c->r[3] = c->r[29];
 c->r[4] = c->r[1] + (uint32_t)12;
 c->r[5] = c->r[1] + (uint32_t)8;
 h80164928(c);
 c->r[3] = LD32((c->r[1] + (uint32_t)8));
 c->r[0] = c->r[31] + (uint32_t)8492;
 c->r[30] = c->r[30] + (uint32_t)1;
 c->r[31] = c->r[31] + (uint32_t)28;
 ST32((c->r[29] + c->r[0]), c->r[3]);
L_80162718:
 c->r[0] = LD32((c->r[29] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[0]);
 if ((!CRB(1))) {  goto L_801626F4; }
L_80162724:
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80162738(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[30] = c->r[3];
 h801645c8(c);
 c->f[31].d=0x1.3000000000000p+4;c->ps1[31]=c->f[31].d;
 c->r[31] = 0x0u;
 c->r[29] = 0x0u;
 goto L_80162830;
L_80162768:
 c->r[3] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)12;
 c->r[5] = c->r[1] + (uint32_t)8;
 h80164928(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)12));
 { uint32_t x = c->r[30], y = c->r[29], r = x + y; c->r[3] = r; }
 c->r[5] = 0x1u;
 c->r[31] = c->r[31] + (uint32_t)1;
 ST32((c->r[3] + (uint32_t)8504), c->r[0]);
 c->r[29] = c->r[29] + (uint32_t)28;
 c->r[6] = LD32((c->r[1] + (uint32_t)12));
 c->r[4] = ROTL(c->r[6], 1) & 0x1u;
 c->r[0] = c->r[6] & 0x1u;
 { int32_t x = (int32_t)c->r[6]; c->r[6] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[0] = c->r[0] ^ c->r[4];
 { uint32_t x = c->r[6], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 { uint32_t x = ~c->r[4], y = c->r[0], r = y - c->r[4]; c->r[8] = r; }
 c->r[7] = (uint32_t)((int32_t)c->r[6] * 24);
 c->r[4] = ROTL(c->r[6], 4) & 0xFFFFFFF0u;
 c->r[0] = ROTL(c->r[8], 3) & 0xFFFFFFF8u;
 c->r[6] = (uint32_t)((int32_t)c->r[8] * 12);
 { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[8] = r; }
 { uint32_t x = c->r[30], y = c->r[8], r = x + y; c->r[8] = r; }
 { uint32_t x = c->r[7], y = c->r[6], r = x + y; c->r[4] = r; }
 c->r[0] = c->r[4] + (uint32_t)4980;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[31].d); }
 ST8((c->r[8] + (uint32_t)8684), c->r[5]);
 c->r[0] = LD32((c->r[3] + (uint32_t)8496));
 ST32((c->r[8] + (uint32_t)8688), c->r[0]);
 c->r[0] = LD32((c->r[1] + (uint32_t)8));
 ST32((c->r[3] + (uint32_t)8508), c->r[0]);
 c->r[6] = LD32((c->r[1] + (uint32_t)8));
 { int32_t x = (int32_t)c->r[6]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[4] = ROTL(c->r[6], 1) & 0x1u;
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[7] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[0] = c->r[6] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[4];
 { uint32_t x = ~c->r[4], y = c->r[0], r = y - c->r[4]; c->r[8] = r; }
 c->r[4] = ROTL(c->r[7], 4) & 0xFFFFFFF0u;
 c->r[0] = ROTL(c->r[8], 3) & 0xFFFFFFF8u;
 { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[6] = r; }
 c->r[4] = (uint32_t)((int32_t)c->r[7] * 24);
 { uint32_t x = c->r[30], y = c->r[6], r = x + y; c->r[6] = r; }
 c->r[0] = (uint32_t)((int32_t)c->r[8] * 12);
 { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[0] = c->r[4] + (uint32_t)4980;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[31].d); }
 ST8((c->r[6] + (uint32_t)8684), c->r[5]);
 c->r[0] = LD32((c->r[3] + (uint32_t)8500));
 ST32((c->r[6] + (uint32_t)8688), c->r[0]);
L_80162830:
 c->r[0] = LD32((c->r[30] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[31], (int32_t)c->r[0]);
 if ((!CRB(1))) {  goto L_80162768; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80162858(HCtx*c) {
 c->r[0] = 0x14u;
 c->r[5] = 0x0u;
 c->r[4] = 0x1u;
 c->ctr = c->r[0];
L_80162868:
 c->r[0] = c->r[5] + (uint32_t)8844;
 c->r[5] = c->r[5] + (uint32_t)1;
 ST8((c->r[3] + c->r[0]), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162868; }
 c->r[4] = 0x0u;
 c->r[0] = 0x4u;
 c->r[5] = c->r[4];
 c->ctr = c->r[0];
L_80162888:
 c->r[0] = c->r[4] + (uint32_t)8492;
 c->r[6] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[6], 0);
 if ((CRB(0))) { goto L_801628A8; }
 c->cr[0] = CMPS((int32_t)c->r[6], 20);
 if ((!CRB(0))) { goto L_801628A8; }
 c->r[0] = c->r[6] + (uint32_t)8844;
 ST8((c->r[3] + c->r[0]), c->r[5]);
L_801628A8:
 c->r[4] = c->r[4] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162888; }
 c->r[0] = 0x4u;
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801628C0:
 c->r[0] = c->r[4] + (uint32_t)8504;
 c->r[6] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[6], 0);
 if ((CRB(0))) { goto L_801628E0; }
 c->cr[0] = CMPS((int32_t)c->r[6], 20);
 if ((!CRB(0))) { goto L_801628E0; }
 c->r[0] = c->r[6] + (uint32_t)8844;
 ST8((c->r[3] + c->r[0]), c->r[5]);
L_801628E0:
 c->r[4] = c->r[4] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801628C0; }
 c->r[0] = 0x4u;
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801628F8:
 c->r[0] = c->r[4] + (uint32_t)8508;
 c->r[6] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[6], 0);
 if ((CRB(0))) { goto L_80162918; }
 c->cr[0] = CMPS((int32_t)c->r[6], 20);
 if ((!CRB(0))) { goto L_80162918; }
 c->r[0] = c->r[6] + (uint32_t)8844;
 ST8((c->r[3] + c->r[0]), c->r[5]);
L_80162918:
 c->r[4] = c->r[4] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801628F8; }
 
 c->r[4]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80162940; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8852), c->r[0]);
 ST8((c->r[3] + (uint32_t)8853), c->r[0]);
L_80162940:
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) return;
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8862), c->r[0]);
 ST8((c->r[3] + (uint32_t)8863), c->r[0]);
 return;
}
static void h8016295c(HCtx*c) {
 c->r[6] = (uint32_t)((int32_t)c->r[4] * 12);
 { uint32_t x = c->r[3], y = c->r[6], r = x + y; c->r[6] = r; }
 c->r[0] = (uint32_t)((int32_t)c->r[5] * 12);
 c->r[7] = LD32((c->r[6] + (uint32_t)16));
 { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[6] = r; }
 c->r[0] = LD32((c->r[6] + (uint32_t)16));
 c->cr[0] = CMPS((int32_t)c->r[7], (int32_t)c->r[0]);
 if ((!CRB(1))) { goto L_80162980; }
 goto L_80162988;
L_80162980:
 if ((!CRB(0))) { goto L_80162988; }
 c->r[4] = c->r[5];
L_80162988:
 c->r[6] = (uint32_t)((int32_t)c->r[4] * 12);
 
 c->r[0] = 0x15u;
 c->r[5]=hp(SceneMenu::mKartIndex);
 c->r[7] = c->r[6] + (uint32_t)20;
 c->r[8] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_801629A8:
 c->r[6] = LD32((c->r[3] + c->r[7]));
 c->r[0] = LD32((c->r[5] + c->r[4]));
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_801629C0; }
 c->r[3] = c->r[8];
 return;
L_801629C0:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801629A8; }
 c->r[3] = 0x0u;
 return;
}
static void h801629d4(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[8] = (uint32_t)((int32_t)c->r[4] * 12);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[24]); ST32(ea + 4, c->r[25]); ST32(ea + 8, c->r[26]); ST32(ea + 12, c->r[27]); ST32(ea + 16, c->r[28]); ST32(ea + 20, c->r[29]); ST32(ea + 24, c->r[30]); ST32(ea + 28, c->r[31]); }
 c->r[25] = c->r[3];
 c->r[0] = (uint32_t)((int32_t)c->r[5] * 12);
 c->r[26] = c->r[6];
 { uint32_t x = c->r[25], y = c->r[8], r = x + y; c->r[3] = r; }
 c->r[27] = c->r[7];
 c->r[6] = LD32((c->r[3] + (uint32_t)16));
 { uint32_t x = c->r[25], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)16));
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[0]);
 if ((!CRB(1))) { goto L_80162A14; }
 c->r[5] = c->r[4];
L_80162A14:
 c->r[0] = (uint32_t)((int32_t)c->r[5] * 12);
 
 
 c->r[28] = c->r[26];
 { uint32_t x = c->r[25], y = c->r[0], r = x + y; c->r[5] = r; }
 { uint32_t x = c->r[27]; c->r[30] = (uint32_t)(-(int64_t)(int32_t)x); }
 c->r[29] = LD32((c->r[5] + (uint32_t)16));
 c->r[31]=hp(&gSystemRecord);
 c->r[24]=hp(SceneMenu::mKartIndex);
L_80162A38:
 c->cr[0] = CMPS((int32_t)c->r[27], 0);
 if ((!CRB(1))) { goto L_80162A80; }
 c->r[4] = 0x15u;
 c->ctr = c->r[27];
 if ((!CRB(1))) { goto L_80162ACC; }
L_80162A4C:
 c->r[3] = c->r[28] + (uint32_t)1;
 { int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[4]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[28] = r; }
 c->r[3] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->r[0] = c->r[3] + (uint32_t)256;
 c->r[0] = LD32((c->r[25] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if (::ddKarts163 || CRB(2)) { goto L_80162A78; }
 c->cr[0] = CMPS((int32_t)c->r[28], 20);
 if ((!CRB(2))) {  goto L_80162A4C; }
L_80162A78:
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162A4C; }
 goto L_80162ACC;
L_80162A80:
 if ((!CRB(0))) { goto L_80162AC8; }
 c->r[4] = 0x15u;
 c->ctr = c->r[30];
 c->cr[0] = CMPS((int32_t)c->r[30], 0);
 if ((!CRB(1))) { goto L_80162ACC; }
L_80162A94:
 c->r[3] = c->r[28] + (uint32_t)20;
 { int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[4]; int bad = (y == 0) || (x == (-2147483647-1) && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[28] = r; }
 c->r[3] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->r[0] = c->r[3] + (uint32_t)256;
 c->r[0] = LD32((c->r[25] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
 if (::ddKarts163 || CRB(2)) { goto L_80162AC0; }
 c->cr[0] = CMPS((int32_t)c->r[28], 20);
 if ((!CRB(2))) {  goto L_80162A94; }
L_80162AC0:
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162A94; }
 goto L_80162ACC;
L_80162AC8:
 c->r[28] = c->r[26];
L_80162ACC:
 c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
 c->r[4] = LD16((c->r[31] + (uint32_t)4));
 c->r[3] = LD32((c->r[24] + c->r[0]));
 h801dbc74(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if (!::ddKarts163 && CRB(2)) {  goto L_80162A38; }
 c->r[3] = c->r[28];
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->r[24] = LD32(ea + 0); c->r[25] = LD32(ea + 4); c->r[26] = LD32(ea + 8); c->r[27] = LD32(ea + 12); c->r[28] = LD32(ea + 16); c->r[29] = LD32(ea + 20); c->r[30] = LD32(ea + 24); c->r[31] = LD32(ea + 28); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80162afc(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-432); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[4] = 0x0u;
 c->r[11] = 0x0u;
 ST32((c->r[1] + (uint32_t)436), c->r[0]);
 c->r[0] = 0x14u;
 c->r[9] = c->r[1] + (uint32_t)296;
 c->r[8] = c->r[4];
 { uint32_t ea = (c->r[1] + (uint32_t)412); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[3] = c->r[4];
 c->r[10] = 0xFFFFFFFFu;
 c->ctr = c->r[0];
L_80162B30:
 c->r[6] = ROTL(c->r[11], 1) & 0x1u;
 c->r[5] = c->r[11] & 0x1u;
 { int32_t x = (int32_t)c->r[11]; c->r[7] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[0] = c->r[4] + (uint32_t)8604;
 c->r[5] = c->r[5] ^ c->r[6];
 ST32((c->r[9] + c->r[4]), c->r[10]);
 { uint32_t x = ~c->r[6], y = c->r[5], r = y - c->r[6]; c->r[5] = r; }
 { uint32_t x = c->r[7], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[7] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[6] = (uint32_t)((int32_t)c->r[7] * 72);
 c->r[11] = c->r[11] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)4;
 c->r[5] = (uint32_t)((int32_t)c->r[5] * 12);
 { uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
 c->r[5] = c->r[5] + (uint32_t)5864;
 c->r[5] = LD32((c->r[30] + c->r[5]));
 ST8((c->r[5] + (uint32_t)176), c->r[8]);
 ST32((c->r[30] + c->r[0]), c->r[3]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162B30; }
 c->r[31] = 0x0u;
 c->r[28] = 0x0u;
L_80162B80:
 { uint32_t x = c->r[30], y = c->r[28], r = x + y; c->r[3] = r; }
 c->r[9] = LD32((c->r[3] + (uint32_t)8504));
 c->r[8] = LD32((c->r[3] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[9], 0);
 if ((CRB(0))) { goto L_80162C28; }
 c->cr[0] = CMPS((int32_t)c->r[9], 20);
 if ((!CRB(0))) { goto L_80162C28; }
 c->cr[0] = CMPS((int32_t)c->r[8], 0);
 if ((CRB(0))) { goto L_80162C28; }
 c->cr[0] = CMPS((int32_t)c->r[8], 4);
 if ((!CRB(0))) { goto L_80162C28; }
 c->r[4] = ROTL(c->r[9], 1) & 0x1u;
 c->r[0] = c->r[9] & 0x1u;
 c->r[3] = c->r[0] ^ c->r[4];
 { int32_t x = (int32_t)c->r[9]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[7] = r; }
 
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[0] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[6] = 0x1u;
 c->r[5] = (uint32_t)((int32_t)c->r[0] * 72);
 c->r[4] = ROTL(c->r[7], 4) & 0xFFFFFFF0u;
 c->r[0]=hp(SceneMenu::mCharCCName);
 c->r[29] = ROTL(c->r[9], 2) & 0xFFFFFFFCu;
 c->r[3] = (uint32_t)((int32_t)c->r[7] * 12);
 c->r[7] = c->r[1] + (uint32_t)296;
 { uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[4] = r; }
 ST32((c->r[7] + c->r[29]), c->r[8]);
 c->r[0] = ROTL(c->r[8], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[3] = r; }
 c->r[7] = c->r[3] + (uint32_t)5864;
 c->r[5] = 0x0u;
 c->r[3] = LD32((c->r[30] + c->r[7]));
 ST8((c->r[3] + (uint32_t)176), c->r[6]);
 c->r[3] = LD32((c->r[30] + c->r[7]));
 c->r[4] = LD32((c->r[4] + c->r[0]));
 
 
 c->ctr = c->r[12];
 change(c);
 c->r[0] = c->r[29] + (uint32_t)8604;
 c->r[3] = 0x1u;
 ST32((c->r[30] + c->r[0]), c->r[3]);
L_80162C28:
 c->r[31] = c->r[31] + (uint32_t)1;
 c->r[28] = c->r[28] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[31], 4);
 if ((CRB(0))) {  goto L_80162B80; }
 c->r[31] = 0x0u;
 c->r[28] = 0x0u;
L_80162C40:
 { uint32_t x = c->r[30], y = c->r[28], r = x + y; c->r[3] = r; }
 c->r[9] = LD32((c->r[3] + (uint32_t)8508));
 c->r[8] = LD32((c->r[3] + (uint32_t)8500));
 c->cr[0] = CMPS((int32_t)c->r[9], 0);
 if ((CRB(0))) { goto L_80162CE8; }
 c->cr[0] = CMPS((int32_t)c->r[9], 20);
 if ((!CRB(0))) { goto L_80162CE8; }
 c->cr[0] = CMPS((int32_t)c->r[8], 0);
 if ((CRB(0))) { goto L_80162CE8; }
 c->cr[0] = CMPS((int32_t)c->r[8], 4);
 if ((!CRB(0))) { goto L_80162CE8; }
 c->r[4] = ROTL(c->r[9], 1) & 0x1u;
 c->r[0] = c->r[9] & 0x1u;
 c->r[3] = c->r[0] ^ c->r[4];
 { int32_t x = (int32_t)c->r[9]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[7] = r; }
 
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[0] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[6] = 0x1u;
 c->r[5] = (uint32_t)((int32_t)c->r[0] * 72);
 c->r[4] = ROTL(c->r[7], 4) & 0xFFFFFFF0u;
 c->r[0]=hp(SceneMenu::mCharCCName);
 c->r[29] = ROTL(c->r[9], 2) & 0xFFFFFFFCu;
 c->r[3] = (uint32_t)((int32_t)c->r[7] * 12);
 c->r[7] = c->r[1] + (uint32_t)296;
 { uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[4] = r; }
 ST32((c->r[7] + c->r[29]), c->r[8]);
 c->r[0] = ROTL(c->r[8], 2) & 0xFFFFFFFCu;
 { uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[3] = r; }
 c->r[7] = c->r[3] + (uint32_t)5864;
 c->r[5] = 0x0u;
 c->r[3] = LD32((c->r[30] + c->r[7]));
 ST8((c->r[3] + (uint32_t)176), c->r[6]);
 c->r[3] = LD32((c->r[30] + c->r[7]));
 c->r[4] = LD32((c->r[4] + c->r[0]));
 
 
 c->ctr = c->r[12];
 change(c);
 c->r[0] = c->r[29] + (uint32_t)8604;
 c->r[3] = 0x1u;
 ST32((c->r[30] + c->r[0]), c->r[3]);
L_80162CE8:
 c->r[31] = c->r[31] + (uint32_t)1;
 c->r[28] = c->r[28] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[31], 4);
 if ((CRB(0))) {  goto L_80162C40; }
 c->r[31] = 0x0u;
 c->r[29] = 0x0u;
 c->r[28] = 0x0u;
L_80162D04:
 c->r[0] = c->r[28] + (uint32_t)8492;
 c->r[8] = LD32((c->r[30] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[8], 0);
 if ((CRB(0))) { goto L_80162D94; }
 c->cr[0] = CMPS((int32_t)c->r[8], 20);
 if ((!CRB(0))) { goto L_80162D94; }
 c->r[4] = ROTL(c->r[8], 1) & 0x1u;
 c->r[0] = c->r[8] & 0x1u;
 c->r[3] = c->r[0] ^ c->r[4];
 { int32_t x = (int32_t)c->r[8]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[5] = r; }
 
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[0] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[7] = 0x1u;
 c->r[6] = (uint32_t)((int32_t)c->r[0] * 72);
 c->r[4] = ROTL(c->r[5], 4) & 0xFFFFFFF0u;
 c->r[0]=hp(SceneMenu::mCharCCName);
 c->r[27] = ROTL(c->r[8], 2) & 0xFFFFFFFCu;
 c->r[3] = (uint32_t)((int32_t)c->r[5] * 12);
 c->r[5] = c->r[1] + (uint32_t)296;
 { uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[4] = r; }
 ST32((c->r[5] + c->r[27]), c->r[31]);
 c->r[5] = 0x0u;
 { uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[3] = r; }
 c->r[0] = c->r[3] + (uint32_t)5864;
 c->r[3] = LD32((c->r[30] + c->r[0]));
 ST8((c->r[3] + (uint32_t)176), c->r[7]);
 c->r[3] = LD32((c->r[30] + c->r[0]));
 c->r[4] = LD32((c->r[4] + c->r[29]));
 
 
 c->ctr = c->r[12];
 change(c);
 c->r[0] = c->r[27] + (uint32_t)8604;
 c->r[3] = 0x2u;
 ST32((c->r[30] + c->r[0]), c->r[3]);
L_80162D94:
 c->r[31] = c->r[31] + (uint32_t)1;
 c->r[28] = c->r[28] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[31], 4);
 c->r[29] = c->r[29] + (uint32_t)4;
 if ((CRB(0))) {  goto L_80162D04; }
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80162DB8:
 c->r[0] = c->r[4] + (uint32_t)8604;
 { int32_t x = (int32_t)c->r[3]; c->r[8] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[5] = LD32((c->r[30] + c->r[0]));
 c->r[7] = ROTL(c->r[3], 1) & 0x1u;
 c->r[6] = c->r[3] & 0x1u;
 { uint32_t x = c->r[8], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[0] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->cr[0] = CMPS((int32_t)c->r[5], 1);
 c->r[6] = c->r[6] ^ c->r[7];
 { uint32_t x = ~c->r[7], y = c->r[6], r = y - c->r[7]; c->r[11] = r; }
 if ((CRB(2))) { goto L_80162E4C; }
 if ((!CRB(0))) { goto L_80162DF0; }
 c->cr[0] = CMPS((int32_t)c->r[5], 0);
 if ((!CRB(0))) { goto L_80162DFC; }
 goto L_80162F88;
L_80162DF0:
 c->cr[0] = CMPS((int32_t)c->r[5], 3);
 if ((!CRB(0))) { goto L_80162F88; }
 goto L_80162EE4;
L_80162DFC:
 c->r[5] = (uint32_t)((int32_t)c->r[0] * 48);
 c->r[6] = 0x1u;
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[8] = (uint32_t)((int32_t)c->r[11] * 12);
 { uint32_t x = c->r[5], y = c->r[8], r = x + y; c->r[7] = r; }
 { uint32_t x = c->r[30], y = c->r[7], r = x + y; c->r[7] = r; }
 c->r[5] = LD32((c->r[7] + (uint32_t)5336));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 72);
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 { uint32_t x = c->r[0], y = c->r[8], r = x + y; c->r[8] = r; }
 { uint32_t ea = (c->r[7] + (uint32_t)5340); STF32(ea, c->f[1].d); }
 { uint32_t x = c->r[30], y = c->r[8], r = x + y; c->r[8] = r; }
 c->r[5] = LD32((c->r[7] + (uint32_t)5360));
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 { uint32_t ea = (c->r[7] + (uint32_t)5364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[8] + (uint32_t)5820); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[8] + (uint32_t)5844); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[8] + (uint32_t)5868); STF32(ea, c->f[1].d); }
 goto L_80162F88;
L_80162E4C:
 c->r[5] = c->r[1] + (uint32_t)296;
 c->r[7] = 0x43300000u;
 c->r[5] = LD32((c->r[5] + c->r[4]));
 c->r[9] = (uint32_t)((int32_t)c->r[0] * 48);
 ST32((c->r[1] + (uint32_t)376), c->r[7]);
 c->r[10] = 0x1u;
 c->r[5] = c->r[5] + (uint32_t)1;
 c->f[3].d=0x1.0000080000000p+52;
 c->r[8] = c->r[5] ^ 0x80000000u;
 c->r[11] = (uint32_t)((int32_t)c->r[11] * 12);
 ST32((c->r[1] + (uint32_t)380), c->r[8]);
 c->r[6] = 0x0u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)376); c->f[1].u = LD64(ea); }
 { uint32_t x = c->r[9], y = c->r[11], r = x + y; c->r[9] = r; }
 { uint32_t x = c->r[30], y = c->r[9], r = x + y; c->r[9] = r; }
 { double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = LD32((c->r[9] + (uint32_t)5336));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 72);
 ST32((c->r[1] + (uint32_t)388), c->r[8]);
 ST8((c->r[5] + (uint32_t)176), c->r[10]);
 { uint32_t x = c->r[0], y = c->r[11], r = x + y; c->r[10] = r; }
 { uint32_t x = c->r[30], y = c->r[10], r = x + y; c->r[10] = r; }
 ST32((c->r[1] + (uint32_t)384), c->r[7]);
 { uint32_t ea = (c->r[9] + (uint32_t)5340); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)384); c->f[1].u = LD64(ea); }
 c->r[5] = LD32((c->r[9] + (uint32_t)5360));
 ST32((c->r[1] + (uint32_t)396), c->r[8]);
 { double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 ST32((c->r[1] + (uint32_t)392), c->r[7]);
 { uint32_t ea = (c->r[1] + (uint32_t)392); c->f[1].u = LD64(ea); }
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 { double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[9] + (uint32_t)5364); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[10] + (uint32_t)5820); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[10] + (uint32_t)5844); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[10] + (uint32_t)5868); STF32(ea, c->f[0].d); }
 goto L_80162F88;
L_80162EE4:
 c->r[5] = c->r[1] + (uint32_t)296;
 c->r[7] = 0x43300000u;
 c->r[5] = LD32((c->r[5] + c->r[4]));
 c->r[9] = (uint32_t)((int32_t)c->r[0] * 48);
 ST32((c->r[1] + (uint32_t)392), c->r[7]);
 c->r[10] = 0x0u;
 c->r[5] = c->r[5] + (uint32_t)1;
 c->f[3].d=0x1.0000080000000p+52;
 c->r[8] = c->r[5] ^ 0x80000000u;
 c->r[11] = (uint32_t)((int32_t)c->r[11] * 12);
 ST32((c->r[1] + (uint32_t)396), c->r[8]);
 c->r[6] = 0x1u;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)392); c->f[0].u = LD64(ea); }
 { uint32_t x = c->r[9], y = c->r[11], r = x + y; c->r[9] = r; }
 { uint32_t x = c->r[30], y = c->r[9], r = x + y; c->r[9] = r; }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = LD32((c->r[9] + (uint32_t)5336));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 72);
 ST32((c->r[1] + (uint32_t)388), c->r[8]);
 ST8((c->r[5] + (uint32_t)176), c->r[10]);
 { uint32_t x = c->r[0], y = c->r[11], r = x + y; c->r[10] = r; }
 { uint32_t x = c->r[30], y = c->r[10], r = x + y; c->r[10] = r; }
 ST32((c->r[1] + (uint32_t)384), c->r[7]);
 { uint32_t ea = (c->r[9] + (uint32_t)5340); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)384); c->f[0].u = LD64(ea); }
 c->r[5] = LD32((c->r[9] + (uint32_t)5360));
 ST32((c->r[1] + (uint32_t)380), c->r[8]);
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 ST32((c->r[1] + (uint32_t)376), c->r[7]);
 { uint32_t ea = (c->r[1] + (uint32_t)376); c->f[0].u = LD64(ea); }
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[9] + (uint32_t)5364); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[10] + (uint32_t)5820); STF32(ea, c->f[0].d); }
 ST32((c->r[1] + (uint32_t)404), c->r[8]);
 ST32((c->r[1] + (uint32_t)400), c->r[7]);
 { uint32_t ea = (c->r[1] + (uint32_t)400); c->f[0].u = LD64(ea); }
 { uint32_t ea = (c->r[10] + (uint32_t)5844); STF32(ea, c->f[1].d); }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[10] + (uint32_t)5868); STF32(ea, c->f[0].d); }
L_80162F88:
 c->r[3] = c->r[3] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80162DB8; }
 c->r[0] = LD32((c->r[30] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_801632A8; }
 if ((!CRB(0))) { goto L_80162FB4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80162FC0; }
 if ((!CRB(0))) { goto L_80163128; }
 goto L_801635B0;
L_80162FB4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_801635B0; }
 goto L_8016342C;
L_80162FC0:
 c->r[0] = LD32((c->r[30] + (uint32_t)8504));
 c->r[27] = LD32((c->r[30] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 c->r[28] = LD32((c->r[30] + (uint32_t)8512));
 if ((CRB(0))) { goto L_80163038; }
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_80163038; }
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
 c->f[1].d=0x1.6000000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.5a00000000000p+8;c->ps1[5]=c->f[5].d;
 c->r[7] = c->r[1] + (uint32_t)284;
 c->f[4].d=0x1.0000000000000p+2;c->ps1[4]=c->f[4].d;
 c->r[8] = c->r[1] + (uint32_t)272;
 c->f[3].d=0x1.5400000000000p+7;c->ps1[3]=c->f[3].d;
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[6] = r; }
 c->f[2].d=0x1.b800000000000p+6;c->ps1[2]=c->f[2].d;
 c->r[4] = 0x0u;
 c->f[0].d=0x1.7c00000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)272); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.e666660000000p-1;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)276); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)280); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)284); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)288); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)292); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[6] + (uint32_t)12));
 h801676f0(c);
 goto L_8016304C;
L_80163038:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 h80167768(c);
L_8016304C:
 c->cr[0] = CMPS((int32_t)c->r[27], 0);
 if ((CRB(0))) { goto L_801630B8; }
 c->cr[0] = CMPS((int32_t)c->r[27], 20);
 if ((!CRB(0))) { goto L_801630B8; }
 c->r[0] = (uint32_t)((int32_t)c->r[27] * 12);
 c->f[1].d=0x1.6100000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.b333340000000p+3;c->ps1[5]=c->f[5].d;
 c->r[7] = c->r[1] + (uint32_t)260;
 c->f[4].d=0x1.6400000000000p+8;c->ps1[4]=c->f[4].d;
 c->r[8] = c->r[1] + (uint32_t)248;
 c->f[3].d=-0x1.8100000000000p+8;c->ps1[3]=c->f[3].d;
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[6] = r; }
 c->f[2].d=-0x1.2c00000000000p+7;c->ps1[2]=c->f[2].d;
 c->r[4] = 0x0u;
 c->f[0].d=-0x1.7c00000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x1u;
 { uint32_t ea = (c->r[1] + (uint32_t)248); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.d9999a0000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)252); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)256); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)260); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)264); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)268); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[6] + (uint32_t)12));
 h801676f0(c);
 goto L_801630CC;
L_801630B8:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = 0x0u;
 c->r[5] = 0x1u;
 c->r[6] = 0x0u;
 h80167768(c);
L_801630CC:
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((CRB(0))) { goto L_801635B0; }
 c->cr[0] = CMPS((int32_t)c->r[28], 21);
 if ((!CRB(0))) { goto L_801635B0; }
 c->f[3].d=0x0.0p+0;c->ps1[3]=c->f[3].d;
 c->r[0] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->f[2].d=0x1.4000000000000p+8;c->ps1[2]=c->f[2].d;
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[5] = r; }
 c->f[0].d=0x1.4000000000000p+2;c->ps1[0]=c->f[0].d;
 c->r[6] = c->r[1] + (uint32_t)236;
 { uint32_t ea = (c->r[1] + (uint32_t)224); STF32(ea, c->f[3].d); }
 c->r[7] = c->r[1] + (uint32_t)224;
 c->f[1].d=0x1.3333340000000p+0;c->ps1[1]=c->f[1].d;
 c->r[4] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)228); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)232); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)236); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)240); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)244); STF32(ea, c->f[3].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[5] = LD32((c->r[5] + (uint32_t)252));
 h80167820(c);
 goto L_801635B0;
L_80163128:
 c->r[29] = 0x0u;
 c->r[31] = 0x0u;
L_80163130:
 { uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8504));
 c->r[27] = LD32((c->r[3] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 c->r[28] = LD32((c->r[3] + (uint32_t)8512));
 if ((CRB(0))) { goto L_801631A8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_801631A8; }
 c->f[5].d=0x1.6100000000000p+8;c->ps1[5]=c->f[5].d;
 c->r[3] = (uint32_t)((int32_t)c->r[0] * 12);
 c->f[4].d=0x1.0000000000000p+1;c->ps1[4]=c->f[4].d;
 c->r[4] = c->r[29];
 c->f[3].d=0x1.b800000000000p+6;c->ps1[3]=c->f[3].d;
 c->r[7] = c->r[1] + (uint32_t)212;
 c->f[2].d=0x1.d000000000000p+5;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0900000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[1] + (uint32_t)200); STF32(ea, c->f[5].d); }
 c->r[8] = c->r[1] + (uint32_t)200;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 c->r[5] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)204); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)208); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)212); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)216); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)220); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_801631BC;
L_801631A8:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 h80167768(c);
L_801631BC:
 c->cr[0] = CMPS((int32_t)c->r[27], 0);
 if ((CRB(0))) { goto L_80163228; }
 c->cr[0] = CMPS((int32_t)c->r[27], 20);
 if ((!CRB(0))) { goto L_80163228; }
 c->r[3] = (uint32_t)((int32_t)c->r[27] * 12);
 c->f[1].d=0x1.6300000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.e000000000000p+2;c->ps1[5]=c->f[5].d;
 c->r[4] = c->r[29];
 c->f[4].d=0x0.0p+0;c->ps1[4]=c->f[4].d;
 c->r[7] = c->r[1] + (uint32_t)188;
 c->f[3].d=-0x1.7c00000000000p+7;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 c->f[2].d=-0x1.9000000000000p+4;c->ps1[2]=c->f[2].d;
 c->r[8] = c->r[1] + (uint32_t)176;
 c->f[0].d=-0x1.7c00000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x1u;
 { uint32_t ea = (c->r[1] + (uint32_t)176); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.6666660000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)180); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)184); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)188); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)192); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)196); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_8016323C;
L_80163228:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x1u;
 c->r[6] = 0x0u;
 h80167768(c);
L_8016323C:
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((CRB(0))) { goto L_80163294; }
 c->cr[0] = CMPS((int32_t)c->r[28], 21);
 if ((!CRB(0))) { goto L_80163294; }
 c->f[3].d=0x0.0p+0;c->ps1[3]=c->f[3].d;
 c->r[3] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->f[2].d=0x1.4000000000000p+8;c->ps1[2]=c->f[2].d;
 c->r[0] = c->r[3] + (uint32_t)252;
 c->f[0].d=-0x1.4000000000000p+3;c->ps1[0]=c->f[0].d;
 c->r[4] = c->r[29];
 { uint32_t ea = (c->r[1] + (uint32_t)152); STF32(ea, c->f[3].d); }
 c->r[6] = c->r[1] + (uint32_t)164;
 c->f[1].d=0x1.2147ae0000000p+0;c->ps1[1]=c->f[1].d;
 c->r[7] = c->r[1] + (uint32_t)152;
 { uint32_t ea = (c->r[1] + (uint32_t)156); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)160); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)164); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)168); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)172); STF32(ea, c->f[3].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[5] = LD32((c->r[30] + c->r[0]));
 h80167820(c);
L_80163294:
 c->r[29] = c->r[29] + (uint32_t)1;
 c->r[31] = c->r[31] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[29], 2);
 if ((CRB(0))) {  goto L_80163130; }
 goto L_801635B0;
L_801632A8:
 c->r[29] = 0x0u;
 c->r[31] = 0x0u;
L_801632B0:
 { uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8504));
 c->r[27] = LD32((c->r[3] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 c->r[28] = LD32((c->r[3] + (uint32_t)8512));
 if ((CRB(0))) { goto L_80163328; }
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_80163328; }
 c->f[5].d=0x1.6200000000000p+8;c->ps1[5]=c->f[5].d;
 c->r[3] = (uint32_t)((int32_t)c->r[0] * 12);
 c->f[4].d=0x1.0000000000000p-1;c->ps1[4]=c->f[4].d;
 c->r[4] = c->r[29];
 c->f[3].d=0x1.0000000000000p+6;c->ps1[3]=c->f[3].d;
 c->r[7] = c->r[1] + (uint32_t)140;
 c->f[2].d=0x1.f000000000000p+5;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0900000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[5].d); }
 c->r[8] = c->r[1] + (uint32_t)128;
 c->f[1].d=0x1.b333340000000p-1;c->ps1[1]=c->f[1].d;
 c->r[5] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)140); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)148); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_8016333C;
L_80163328:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 h80167768(c);
L_8016333C:
 c->cr[0] = CMPS((int32_t)c->r[27], 0);
 if ((CRB(0))) { goto L_801633A8; }
 c->cr[0] = CMPS((int32_t)c->r[27], 20);
 if ((!CRB(0))) { goto L_801633A8; }
 c->r[3] = (uint32_t)((int32_t)c->r[27] * 12);
 c->f[1].d=0x1.6500000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.4000000000000p+1;c->ps1[5]=c->f[5].d;
 c->r[4] = c->r[29];
 c->f[4].d=0x0.0p+0;c->ps1[4]=c->f[4].d;
 c->r[7] = c->r[1] + (uint32_t)116;
 c->f[3].d=-0x1.6800000000000p+6;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 c->f[2].d=-0x1.e000000000000p+3;c->ps1[2]=c->f[2].d;
 c->r[8] = c->r[1] + (uint32_t)104;
 c->f[0].d=-0x1.7c00000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x1u;
 { uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.4ccccc0000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_801633BC;
L_801633A8:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x1u;
 c->r[6] = 0x0u;
 h80167768(c);
L_801633BC:
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((CRB(0))) { goto L_80163418; }
 c->cr[0] = CMPS((int32_t)c->r[28], 21);
 if ((!CRB(0))) { goto L_80163418; }
 c->f[4].d=0x0.0p+0;c->ps1[4]=c->f[4].d;
 c->r[3] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->f[3].d=0x1.4000000000000p+8;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)252;
 c->f[2].d=-0x1.4000000000000p+3;c->ps1[2]=c->f[2].d;
 c->r[4] = c->r[29];
 c->f[0].d=0x1.4000000000000p+3;c->ps1[0]=c->f[0].d;
 c->r[6] = c->r[1] + (uint32_t)92;
 { uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[4].d); }
 c->r[7] = c->r[1] + (uint32_t)80;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[4].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[5] = LD32((c->r[30] + c->r[0]));
 h80167820(c);
L_80163418:
 c->r[29] = c->r[29] + (uint32_t)1;
 c->r[31] = c->r[31] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[29], 3);
 if ((CRB(0))) {  goto L_801632B0; }
 goto L_801635B0;
L_8016342C:
 c->r[29] = 0x0u;
 c->r[31] = 0x0u;
L_80163434:
 { uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[3] = r; }
 c->r[0] = LD32((c->r[3] + (uint32_t)8504));
 c->r[27] = LD32((c->r[3] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 c->r[28] = LD32((c->r[3] + (uint32_t)8512));
 if ((CRB(0))) { goto L_801634B0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 20);
 if ((!CRB(0))) { goto L_801634B0; }
 c->r[3] = (uint32_t)((int32_t)c->r[0] * 12);
 c->f[1].d=0x1.5f00000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.6180000000000p+8;c->ps1[5]=c->f[5].d;
 c->r[4] = c->r[29];
 c->f[4].d=0x1.0000000000000p+0;c->ps1[4]=c->f[4].d;
 c->r[7] = c->r[1] + (uint32_t)68;
 c->f[3].d=0x1.6800000000000p+5;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 c->f[2].d=0x1.e000000000000p+5;c->ps1[2]=c->f[2].d;
 c->r[8] = c->r[1] + (uint32_t)56;
 c->f[0].d=0x1.0900000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.8000000000000p-1;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_801634C4;
L_801634B0:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 h80167768(c);
L_801634C4:
 c->cr[0] = CMPS((int32_t)c->r[27], 0);
 if ((CRB(0))) { goto L_80163530; }
 c->cr[0] = CMPS((int32_t)c->r[27], 20);
 if ((!CRB(0))) { goto L_80163530; }
 c->r[3] = (uint32_t)((int32_t)c->r[27] * 12);
 c->f[1].d=0x1.6400000000000p+8;c->ps1[1]=c->f[1].d;
 c->f[5].d=0x1.3333340000000p+1;c->ps1[5]=c->f[5].d;
 c->r[4] = c->r[29];
 c->f[4].d=0x0.0p+0;c->ps1[4]=c->f[4].d;
 c->r[7] = c->r[1] + (uint32_t)44;
 c->f[3].d=-0x1.0400000000000p+6;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)12;
 c->f[2].d=0x1.4000000000000p+2;c->ps1[2]=c->f[2].d;
 c->r[8] = c->r[1] + (uint32_t)32;
 c->f[0].d=-0x1.7c00000000000p+8;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x1u;
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.2666660000000p+0;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[6] = LD32((c->r[30] + c->r[0]));
 h801676f0(c);
 goto L_80163544;
L_80163530:
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[4] = c->r[29];
 c->r[5] = 0x1u;
 c->r[6] = 0x0u;
 h80167768(c);
L_80163544:
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((CRB(0))) { goto L_801635A0; }
 c->cr[0] = CMPS((int32_t)c->r[28], 21);
 if ((!CRB(0))) { goto L_801635A0; }
 c->f[4].d=0x0.0p+0;c->ps1[4]=c->f[4].d;
 c->r[3] = ROTL(c->r[28], 3) & 0xFFFFFFF8u;
 c->f[3].d=0x1.4000000000000p+8;c->ps1[3]=c->f[3].d;
 c->r[0] = c->r[3] + (uint32_t)252;
 c->f[2].d=-0x1.4000000000000p+3;c->ps1[2]=c->f[2].d;
 c->r[4] = c->r[29];
 c->f[0].d=0x1.e000000000000p+3;c->ps1[0]=c->f[0].d;
 c->r[6] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[4].d); }
 c->r[7] = c->r[1] + (uint32_t)8;
 c->f[1].d=0x1.b333340000000p-1;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[4].d); }
 c->r[3] = LD32((c->r[30] + (uint32_t)8212));
 c->r[5] = LD32((c->r[30] + c->r[0]));
 h80167820(c);
L_801635A0:
 c->r[29] = c->r[29] + (uint32_t)1;
 c->r[31] = c->r[31] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[29], 4);
 if ((CRB(0))) {  goto L_80163434; }
L_801635B0:
 { uint32_t ea = (c->r[1] + (uint32_t)412); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)436));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)432;
 return;
}
static void h801635c4(HCtx*c) {
 c->r[0] = LD32((c->r[3] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8016376C; }
 if ((!CRB(0))) { goto L_801635E4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_801635F0; }
 if ((!CRB(0))) { goto L_80163668; }
 goto L_80163940;
L_801635E4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80163940; }
 goto L_80163870;
L_801635F0:
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8016363C; }
 if ((!CRB(0))) { goto L_8016360C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80163614; }
 goto L_80163940;
L_8016360C:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80163940; }
L_80163614:
 c->r[4] = LD32((c->r[3] + (uint32_t)6584));
 c->r[0] = 0x0u;
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6596));
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6608));
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6620));
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 goto L_80163940;
L_8016363C:
 c->r[4] = LD32((c->r[3] + (uint32_t)6584));
 c->r[5] = 0x1u;
 c->r[0] = 0x0u;
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6596));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6608));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->r[4] = LD32((c->r[3] + (uint32_t)6620));
 ST8((c->r[4] + (uint32_t)176), c->r[0]);
 goto L_80163940;
L_80163668:
 c->r[0] = 0x2u;
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80163678:
 c->r[0] = c->r[5] + (uint32_t)8516;
 c->r[0] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_801636E0; }
 if ((!CRB(0))) { goto L_80163698; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_801636A4; }
 goto L_8016375C;
L_80163698:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8016375C; }
 goto L_80163720;
L_801636A4:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[7] = r; }
 c->r[0] = 0x0u;
 c->r[6] = LD32((c->r[7] + (uint32_t)7016));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7040));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7064));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7088));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7112));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7136));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_8016375C;
L_801636E0:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x1u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7016));
 c->r[0] = 0x0u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7040));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7064));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7088));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7112));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7136));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_8016375C;
L_80163720:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7016));
 c->r[0] = 0x1u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7040));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7064));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7088));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7112));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7136));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
L_8016375C:
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = c->r[5] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80163678; }
 goto L_80163940;
L_8016376C:
 c->r[0] = 0x3u;
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_8016377C:
 c->r[0] = c->r[5] + (uint32_t)8516;
 c->r[0] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_801637E4; }
 if ((!CRB(0))) { goto L_8016379C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_801637A8; }
 goto L_80163860;
L_8016379C:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80163860; }
 goto L_80163824;
L_801637A8:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[7] = r; }
 c->r[0] = 0x0u;
 c->r[6] = LD32((c->r[7] + (uint32_t)7352));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7388));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7424));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7460));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7496));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7532));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_80163860;
L_801637E4:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x1u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7352));
 c->r[0] = 0x0u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7388));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7424));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7460));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7496));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7532));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_80163860;
L_80163824:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7352));
 c->r[0] = 0x1u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7388));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7424));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7460));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7496));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7532));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
L_80163860:
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = c->r[5] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016377C; }
 goto L_80163940;
L_80163870:
 c->r[0] = 0x4u;
 c->r[4] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80163880:
 c->r[0] = c->r[5] + (uint32_t)8516;
 c->r[0] = LD32((c->r[3] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_801638D8; }
 if ((!CRB(0))) { goto L_801638A0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_801638AC; }
 goto L_80163934;
L_801638A0:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80163934; }
 goto L_80163908;
L_801638AC:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[7] = r; }
 c->r[0] = 0x0u;
 c->r[6] = LD32((c->r[7] + (uint32_t)7808));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7856));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7904));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[7] + (uint32_t)7952));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_80163934;
L_801638D8:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x1u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7808));
 c->r[0] = 0x0u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7856));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7904));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7952));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 goto L_80163934;
L_80163908:
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->r[6] = LD32((c->r[8] + (uint32_t)7808));
 c->r[0] = 0x1u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7856));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7904));
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[6] = LD32((c->r[8] + (uint32_t)7952));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
L_80163934:
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = c->r[5] + (uint32_t)28;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80163880; }
L_80163940:
 c->r[0] = LD32((c->r[3] + (uint32_t)8416));
 c->cr[0] = CMPS((int32_t)c->r[0], 14);
 if ((!CRB(2))) return;
 return; // solo: remaining routine only clears 2P/3P/4P wait panes
 c->r[4] = 0x0u;
 c->r[6] = 0x0u;
 c->ctr = c->r[0];
L_8016395C:
 c->r[0] = c->r[4] + (uint32_t)7136;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = LD32((c->r[3] + c->r[0]));
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016395C; }
 c->r[0] = 0x3u;
 c->r[4] = 0x0u;
 c->r[6] = 0x0u;
 c->ctr = c->r[0];
L_80163980:
 c->r[0] = c->r[4] + (uint32_t)7532;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = LD32((c->r[3] + c->r[0]));
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80163980; }
 c->r[0] = 0x4u;
 c->r[4] = 0x0u;
 c->r[6] = 0x0u;
 c->ctr = c->r[0];
L_801639A4:
 c->r[0] = c->r[4] + (uint32_t)7952;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[5] = LD32((c->r[3] + c->r[0]));
 ST8((c->r[5] + (uint32_t)176), c->r[6]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_801639A4; }
 return;
}
static void h801639bc(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[28] = c->r[3];
 c->r[5] = LD32((c->r[3] + (uint32_t)8504));
 c->r[0] = LD32((c->r[3] + (uint32_t)8516));
 c->cr[0] = CMPS((int32_t)c->r[5], 0);
 c->r[31] = LD32((c->r[3] + (uint32_t)8508));
 { uint64_t t = (uint64_t)(uint32_t)~c->r[0] + (uint32_t)2 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[30] = LD32((c->r[3] + (uint32_t)8512));
 c->r[0] = c->r[0] ? (uint32_t)GCN_CLZ32(c->r[0]) : 32;
 c->r[29] = ROTL(c->r[0], 27) & 0x7FFFFFFu;
 if ((CRB(0))) { goto L_80163AC8; }
 c->cr[0] = CMPS((int32_t)c->r[5], 20);
 if ((!CRB(0))) { goto L_80163AC8; }
 c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80163AC8; }
 c->r[3] = LD32((c->r[28] + (uint32_t)6668));
 c->r[0] = 0x1u;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[28] + (uint32_t)6672); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6672); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163A30; }
 { uint32_t ea = (c->r[28] + (uint32_t)6672); STF32(ea, c->f[0].d); }
L_80163A30:
 { uint32_t ea = (c->r[28] + (uint32_t)6900); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6900); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163A50; }
 { uint32_t ea = (c->r[28] + (uint32_t)6900); STF32(ea, c->f[0].d); }
L_80163A50:
 c->r[3] = LD32((c->r[28] + (uint32_t)6668));
 
 c->r[0] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
 c->r[5] = 0x0u;
 
 c->r[4]=hp(SceneMenu::mCharName);
 c->r[4] = LD32((c->r[4] + c->r[0]));
 
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[28] + (uint32_t)6680));
 c->r[0] = 0x1u;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[28] + (uint32_t)6684); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6684); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163AA4; }
 { uint32_t ea = (c->r[28] + (uint32_t)6684); STF32(ea, c->f[0].d); }
L_80163AA4:
 { uint32_t ea = (c->r[28] + (uint32_t)6924); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6924); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163AF0; }
 { uint32_t ea = (c->r[28] + (uint32_t)6924); STF32(ea, c->f[0].d); }
 goto L_80163AF0;
L_80163AC8:
 c->r[3] = LD32((c->r[28] + (uint32_t)6668));
 c->r[0] = 0x0u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 { uint32_t ea = (c->r[28] + (uint32_t)6672); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[28] + (uint32_t)6900); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[28] + (uint32_t)6680));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 { uint32_t ea = (c->r[28] + (uint32_t)6684); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[28] + (uint32_t)6924); STF32(ea, c->f[0].d); }
L_80163AF0:
 c->cr[0] = CMPS((int32_t)c->r[31], 0);
 if ((CRB(0))) { goto L_80163B80; }
 c->cr[0] = CMPS((int32_t)c->r[31], 20);
 if ((!CRB(0))) { goto L_80163B80; }
 c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80163B80; }
 c->r[3] = LD32((c->r[28] + (uint32_t)6692));
 c->r[0] = 0x1u;
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[28] + (uint32_t)6696); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6696); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163B34; }
 { uint32_t ea = (c->r[28] + (uint32_t)6696); STF32(ea, c->f[0].d); }
L_80163B34:
 { uint32_t ea = (c->r[28] + (uint32_t)6912); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.2000000000000p+3;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[28] + (uint32_t)6912); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_80163B54; }
 { uint32_t ea = (c->r[28] + (uint32_t)6912); STF32(ea, c->f[0].d); }
L_80163B54:
 c->r[3] = LD32((c->r[28] + (uint32_t)6692));
 
 c->r[0] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
 c->r[5] = 0x0u;
 
 c->r[4]=hp(SceneMenu::mCharName);
 c->r[4] = LD32((c->r[4] + c->r[0]));
 
 c->ctr = c->r[12];
 change(c);
 goto L_80163B98;
L_80163B80:
 c->r[3] = LD32((c->r[28] + (uint32_t)6692));
 c->r[0] = 0x0u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 { uint32_t ea = (c->r[28] + (uint32_t)6696); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[28] + (uint32_t)6912); STF32(ea, c->f[0].d); }
L_80163B98:
 c->cr[0] = CMPS((int32_t)c->r[30], 0);
 if ((CRB(0))) { goto L_80163C90; }
 c->cr[0] = CMPS((int32_t)c->r[30], 21);
 if ((!CRB(0))) { goto L_80163C90; }
 c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80163C90; }
 c->r[4] = (uint32_t)((int32_t)c->r[30] * 3);
 
 c->r[6] = LD32((c->r[28] + (uint32_t)6704));
 c->r[7] = 0x1u;
 c->r[0]=hp(SceneMenu::mKartPerf);
 { uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[0] = 0x5u;
 ST8((c->r[6] + (uint32_t)176), c->r[7]);
 c->r[3] = c->r[5] + (uint32_t)1;
 c->r[4] = c->r[5] + (uint32_t)2;
 c->r[6] = 0x0u;
 c->r[7] = 0x0u;
 c->ctr = c->r[0];
L_80163BE4:
 c->r[0] = LD8(c->r[5]);
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[0]);
 if ((!CRB(0))) { goto L_80163C08; }
 c->r[0] = c->r[7] + (uint32_t)6716;
 c->r[9] = 0x1u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
 goto L_80163C18;
L_80163C08:
 c->r[0] = c->r[7] + (uint32_t)6716;
 c->r[9] = 0x0u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
L_80163C18:
 c->r[0] = LD8(c->r[3]);
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[0]);
 if ((!CRB(0))) { goto L_80163C3C; }
 c->r[0] = c->r[7] + (uint32_t)6776;
 c->r[9] = 0x1u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
 goto L_80163C4C;
L_80163C3C:
 c->r[0] = c->r[7] + (uint32_t)6776;
 c->r[9] = 0x0u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
L_80163C4C:
 c->r[0] = LD8(c->r[4]);
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[0]);
 if ((!CRB(0))) { goto L_80163C70; }
 c->r[0] = c->r[7] + (uint32_t)6836;
 c->r[9] = 0x1u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
 goto L_80163C80;
L_80163C70:
 c->r[0] = c->r[7] + (uint32_t)6836;
 c->r[9] = 0x0u;
 c->r[8] = LD32((c->r[28] + c->r[0]));
 ST8((c->r[8] + (uint32_t)176), c->r[9]);
L_80163C80:
 c->r[6] = c->r[6] + (uint32_t)1;
 c->r[7] = c->r[7] + (uint32_t)12;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80163BE4; }
 goto L_80163C9C;
L_80163C90:
 c->r[3] = LD32((c->r[28] + (uint32_t)6704));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
L_80163C9C:
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80163cb0(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-240); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)244), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)192); ST32(ea + 0, c->r[20]); ST32(ea + 4, c->r[21]); ST32(ea + 8, c->r[22]); ST32(ea + 12, c->r[23]); ST32(ea + 16, c->r[24]); ST32(ea + 20, c->r[25]); ST32(ea + 24, c->r[26]); ST32(ea + 28, c->r[27]); ST32(ea + 32, c->r[28]); ST32(ea + 36, c->r[29]); ST32(ea + 40, c->r[30]); ST32(ea + 44, c->r[31]); }
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80163E28; }
 if ((!CRB(0))) { goto L_80163CE4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80163CF0; }
 if ((!CRB(0))) { goto L_80163D74; }
 goto L_80163F5C;
L_80163CE4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80163F5C; }
 goto L_80163E5C;
L_80163CF0:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80163D30; }
 if ((!CRB(0))) { goto L_80163D50; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80163D0C; }
 goto L_80163D50;
L_80163D0C:
 
 c->r[4] = 0x2u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x8u;
 c->r[6] = 0x1u;
 c->r[7] = 0x1u;
 c->r[8] = 0x1u;
 h8018b708(c);
 goto L_80163D50;
L_80163D30:
 
 c->r[4] = 0x2u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x8u;
 c->r[6] = 0x2u;
 c->r[7] = 0x2u;
 c->r[8] = 0x2u;
 h8018b708(c);
L_80163D50:
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 
 c->r[4]=hp(SceneMenu::mLevelID);
 
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->r[3]=hp(&gRaceInfo);
 h8018b824(c);
 goto L_80163F5C;
L_80163D74:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80163DC0; }
 if ((!CRB(0))) { goto L_80163D90; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_80163D9C; }
 goto L_80163E04;
L_80163D90:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80163E04; }
 goto L_80163DE4;
L_80163D9C:
 
 c->r[4] = 0x3u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x2u;
 c->r[6] = 0x2u;
 c->r[7] = 0x2u;
 c->r[8] = 0x2u;
 h8018b708(c);
 goto L_80163E04;
L_80163DC0:
 
 c->r[4] = 0x3u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x3u;
 c->r[6] = 0x3u;
 c->r[7] = 0x4u;
 c->r[8] = 0x3u;
 h8018b708(c);
 goto L_80163E04;
L_80163DE4:
 
 c->r[4] = 0x3u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x4u;
 c->r[6] = 0x4u;
 c->r[7] = 0x4u;
 c->r[8] = 0x4u;
 h8018b708(c);
L_80163E04:
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 
 c->r[4]=hp(SceneMenu::mLevelID);
 
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->r[3]=hp(&gRaceInfo);
 h8018b824(c);
 goto L_80163F5C;
L_80163E28:
 
 c->r[4] = 0x1u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x4u;
 c->r[6] = 0x4u;
 c->r[7] = 0x1u;
 c->r[8] = 0x1u;
 h8018b708(c);
 
 c->r[4] = 0x2u;
 c->r[3]=hp(&gRaceInfo);
 h8018b824(c);
 goto L_80163F5C;
L_80163E5C:
 c->r[0] = LD32((c->r[31] + (uint32_t)8472));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80163E9C; }
 if ((!CRB(0))) { goto L_80163E78; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80163E84; }
 goto L_80163EC8;
L_80163E78:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80163EC8; }
 goto L_80163EB4;
L_80163E84:
 
 c->r[0] = 0x0u;
 c->r[3]=hp(&gSequenceInfo);
 c->r[4] = 0x4u;
 ST32((c->r[3] + (uint32_t)56), c->r[0]);
 goto L_80163EC8;
L_80163E9C:
 
 c->r[0] = 0x1u;
 c->r[3]=hp(&gSequenceInfo);
 c->r[4] = 0x7u;
 ST32((c->r[3] + (uint32_t)56), c->r[0]);
 goto L_80163EC8;
L_80163EB4:
 
 c->r[0] = 0x2u;
 c->r[3]=hp(&gSequenceInfo);
 c->r[4] = 0x6u;
 ST32((c->r[3] + (uint32_t)56), c->r[0]);
L_80163EC8:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80163F10; }
 if ((!CRB(0))) { goto L_80163EE4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_80163EF0; }
 goto L_80163F4C;
L_80163EE4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80163F4C; }
 goto L_80163F30;
L_80163EF0:
 
 c->r[5] = 0x2u;
 c->r[3]=hp(&gRaceInfo);
 c->r[6] = 0x2u;
 c->r[7] = 0x2u;
 c->r[8] = 0x2u;
 h8018b708(c);
 goto L_80163F4C;
L_80163F10:
 
 c->r[5] = 0x3u;
 c->r[3]=hp(&gRaceInfo);
 c->r[6] = 0x3u;
 c->r[7] = 0x4u;
 c->r[8] = 0x3u;
 h8018b708(c);
 goto L_80163F4C;
L_80163F30:
 
 c->r[5] = 0x4u;
 c->r[3]=hp(&gRaceInfo);
 c->r[6] = 0x4u;
 c->r[7] = 0x4u;
 c->r[8] = 0x4u;
 h8018b708(c);
L_80163F4C:
 
 c->r[4] = 0x0u;
 c->r[3]=hp(&gRaceInfo);
 h8018b824(c);
L_80163F5C:
 c->r[3] = c->r[31];
 h801645c8(c);
 c->r[23] = 0x0u;
 c->r[20] = 0x0u;
 c->r[24] = 0x0u;
 c->r[21] = 0x0u;
L_80163F74:
 { uint32_t x = c->r[31], y = c->r[21], r = x + y; c->r[5] = r; }
 c->r[4] = LD32((c->r[5] + (uint32_t)8496));
 c->cr[0] = CMPS((int32_t)c->r[4], -1);
 if ((CRB(2))) { goto L_8016400C; }
 c->r[6] = LD32((c->r[5] + (uint32_t)8500));
 
 c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
 c->r[3]=hp(gpaKartPad);
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[6]);
 c->r[9] = LD32((c->r[3] + c->r[0]));
 if ((!CRB(2))) { goto L_80163FA8; }
 c->r[10] = 0x0u;
 goto L_80163FB0;
L_80163FA8:
 c->r[0] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
 c->r[10] = LD32((c->r[3] + c->r[0]));
L_80163FB0:
 c->r[4] = LD32((c->r[5] + (uint32_t)8504));
 c->r[8] = c->r[1] + (uint32_t)100;
 c->r[0] = LD32((c->r[5] + (uint32_t)8512));
 { uint32_t x = c->r[8], y = c->r[20], r = x + y; c->r[8] = r; }
 c->r[6] = (uint32_t)((int32_t)c->r[4] * 12);
 c->r[5] = LD32((c->r[5] + (uint32_t)8508));
 c->r[7] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
 c->r[3] = c->r[31];
 c->r[0] = c->r[7] + (uint32_t)252;
 c->r[7] = LD32((c->r[31] + c->r[0]));
 c->r[0] = c->r[6] + (uint32_t)12;
 c->r[6] = (uint32_t)((int32_t)c->r[5] * 12);
 c->r[0] = LD32((c->r[31] + c->r[0]));
 ST32(c->r[8], c->r[7]);
 ST32((c->r[8] + (uint32_t)4), c->r[0]);
 c->r[0] = c->r[6] + (uint32_t)12;
 c->r[0] = LD32((c->r[31] + c->r[0]));
 ST32((c->r[8] + (uint32_t)8), c->r[9]);
 ST32((c->r[8] + (uint32_t)12), c->r[0]);
 ST32((c->r[8] + (uint32_t)16), c->r[10]);
 h80164624(c);
 c->r[23] = c->r[23] + (uint32_t)1;
 c->r[20] = c->r[20] + (uint32_t)20;
L_8016400C:
 c->r[24] = c->r[24] + (uint32_t)1;
 c->r[21] = c->r[21] + (uint32_t)28;
 c->cr[0] = CMPS((int32_t)c->r[24], 4);
 if ((CRB(0))) {  goto L_80163F74; }
 
 c->r[29] = c->r[1] + (uint32_t)24;
 c->r[27]=hp(&gSequenceInfo);
 c->r[26] = c->r[23] + (uint32_t)-1;
 c->r[22] = 0x0u;
 c->r[28] = c->r[27];
 c->r[30] = c->r[27];
 goto L_80164170;
L_8016403C:
 { uint32_t x = ~c->r[22], y = c->r[26], r = y - c->r[22]; c->r[25] = r; }
 c->r[21] = 0x0u;
 c->r[20] = 0x0u;
 goto L_80164164;
L_8016404C:
 c->r[24] = c->r[1] + (uint32_t)100;
 c->r[3] = c->r[27];
 { uint32_t x = c->r[24], y = c->r[20], r = x + y; c->r[24] = r; }
 c->r[4] = LD32((c->r[24] + (uint32_t)8));
 h801401b0(c);
 ST32((c->r[1] + (uint32_t)32), c->r[3]);
 c->r[3] = c->r[27];
 c->r[4] = LD32((c->r[24] + (uint32_t)16));
 h801401b0(c);
 ST32((c->r[1] + (uint32_t)36), c->r[3]);
 c->r[3] = c->r[28];
 c->r[4] = LD32((c->r[24] + (uint32_t)28));
 h801401b0(c);
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 c->r[3] = c->r[30];
 c->r[4] = LD32((c->r[24] + (uint32_t)36));
 h801401b0(c);
 c->r[0] = 0x2u;
 ST32((c->r[1] + (uint32_t)44), c->r[3]);
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_801640A4:
 c->r[5] = c->r[1] + (uint32_t)32;
 { uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)4));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((!CRB(2))) { goto L_801640C4; }
 c->r[0] = LD32(c->r[5]);
 ST32((c->r[29] + c->r[3]), c->r[0]);
 goto L_801640DC;
L_801640C4:
 c->r[5] = LD32(c->r[5]);
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
 if ((!CRB(0))) { goto L_801640D8; }
 ST32((c->r[29] + c->r[3]), c->r[5]);
 goto L_801640DC;
L_801640D8:
 ST32((c->r[29] + c->r[3]), c->r[0]);
L_801640DC:
 c->r[3] = c->r[3] + (uint32_t)4;
 c->r[4] = c->r[4] + (uint32_t)8;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801640A4; }
 c->r[3] = LD32((c->r[1] + (uint32_t)24));
 c->r[0] = LD32((c->r[1] + (uint32_t)28));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((!CRB(1))) { goto L_8016415C; }
 c->r[7] = LD32(c->r[24]);
 c->r[6] = LD32((c->r[24] + (uint32_t)4));
 c->r[5] = LD32((c->r[24] + (uint32_t)8));
 c->r[4] = LD32((c->r[24] + (uint32_t)12));
 c->r[3] = LD32((c->r[24] + (uint32_t)16));
 c->r[0] = LD32((c->r[24] + (uint32_t)20));
 ST32((c->r[1] + (uint32_t)80), c->r[7]);
 ST32(c->r[24], c->r[0]);
 c->r[0] = LD32((c->r[24] + (uint32_t)24));
 ST32((c->r[1] + (uint32_t)84), c->r[6]);
 ST32((c->r[24] + (uint32_t)4), c->r[0]);
 c->r[0] = LD32((c->r[24] + (uint32_t)28));
 ST32((c->r[1] + (uint32_t)88), c->r[5]);
 ST32((c->r[24] + (uint32_t)8), c->r[0]);
 c->r[0] = LD32((c->r[24] + (uint32_t)32));
 ST32((c->r[1] + (uint32_t)92), c->r[4]);
 ST32((c->r[24] + (uint32_t)12), c->r[0]);
 c->r[0] = LD32((c->r[24] + (uint32_t)36));
 ST32((c->r[1] + (uint32_t)96), c->r[3]);
 ST32((c->r[24] + (uint32_t)16), c->r[0]);
 ST32((c->r[24] + (uint32_t)20), c->r[7]);
 ST32((c->r[24] + (uint32_t)24), c->r[6]);
 ST32((c->r[24] + (uint32_t)28), c->r[5]);
 ST32((c->r[24] + (uint32_t)32), c->r[4]);
 ST32((c->r[24] + (uint32_t)36), c->r[3]);
L_8016415C:
 c->r[21] = c->r[21] + (uint32_t)1;
 c->r[20] = c->r[20] + (uint32_t)20;
L_80164164:
 c->cr[0] = CMPS((int32_t)c->r[21], (int32_t)c->r[25]);
 if ((CRB(0))) {  goto L_8016404C; }
 c->r[22] = c->r[22] + (uint32_t)1;
L_80164170:
 c->cr[0] = CMPS((int32_t)c->r[22], (int32_t)c->r[26]);
 if ((CRB(0))) {  goto L_8016403C; }
 
 c->r[22] = 0x0u;
 c->r[20]=hp(&gRaceInfo);
 c->r[21] = 0x0u;
 goto L_801641BC;
L_8016418C:
 c->r[9] = c->r[1] + (uint32_t)100;
 c->r[3] = c->r[20];
 { uint32_t x = c->r[9], y = c->r[21], r = x + y; c->r[9] = r; }
 c->r[4] = c->r[22];
 c->r[5] = LD32(c->r[9]);
 c->r[6] = LD32((c->r[9] + (uint32_t)4));
 c->r[7] = LD32((c->r[9] + (uint32_t)8));
 c->r[8] = LD32((c->r[9] + (uint32_t)12));
 c->r[9] = LD32((c->r[9] + (uint32_t)16));
 h8018b794(c);
 c->r[22] = c->r[22] + (uint32_t)1;
 c->r[21] = c->r[21] + (uint32_t)20;
L_801641BC:
 c->cr[0] = CMPS((int32_t)c->r[22], (int32_t)c->r[23]);
 if ((CRB(0))) {  goto L_8016418C; }
 
 c->r[29]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[29] + (uint32_t)8));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_80164280; }
 
 c->r[4] = 0x0u;
 c->r[9]=hp(&gSequenceInfo);
 c->r[3] = 0x0u;
 c->ctr = c->r[23];
 c->cr[0] = CMPS((int32_t)c->r[23], 0);
 if ((!CRB(1))) { goto L_80164250; }
 c->r[5] = 0x0u;
 ST32((c->r[1] + (uint32_t)8), c->r[5]);
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
L_80164200:
 c->r[10] = c->r[1] + (uint32_t)100;
 { uint32_t x = c->r[9], y = c->r[3], r = x + y; c->r[11] = r; }
 { uint32_t x = c->r[10], y = c->r[4], r = x + y; c->r[10] = r; }
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[0] = LD32((c->r[10] + (uint32_t)4));
 c->r[4] = c->r[4] + (uint32_t)20;
 c->r[8] = LD32((c->r[10] + (uint32_t)12));
 ST32((c->r[11] + (uint32_t)792), c->r[0]);
 c->r[6] = LD32((c->r[10] + (uint32_t)16));
 c->r[7] = LD32(c->r[10]);
 ST32((c->r[11] + (uint32_t)796), c->r[8]);
 { uint64_t t = (uint64_t)c->r[6] + (uint32_t)-1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 { uint32_t x = (uint32_t)~c->r[0], y = c->r[6]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[0] = LD32((c->r[10] + (uint32_t)8));
 ST32((c->r[11] + (uint32_t)800), c->r[7]);
 ST8((c->r[11] + (uint32_t)804), c->r[6]);
 ST32((c->r[11] + (uint32_t)808), c->r[5]);
 ST32((c->r[11] + (uint32_t)812), c->r[5]);
 ST32((c->r[11] + (uint32_t)816), c->r[0]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164200; }
L_80164250:
 c->r[5] = LD32((c->r[31] + (uint32_t)8436));
 
 c->r[4]=hp(&gSequenceInfo);
 
 c->r[0] = c->r[5] + (uint32_t)1;
 ST32((c->r[4] + (uint32_t)852), c->r[23]);
 c->r[3]=hp(SceneMenu::mLevelID);
 ST32((c->r[4] + (uint32_t)848), c->r[0]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[0] = LD32((c->r[3] + c->r[0]));
 ST32((c->r[4] + (uint32_t)856), c->r[0]);
L_80164280:
 c->r[4] = LD32((c->r[31] + (uint32_t)8444));
 
 c->r[30]=hp(&gRaceInfo);
 
 c->r[21] = c->r[4] + (uint32_t)1;
 c->r[20]=hp(SceneMenu::mKartIndex);
 goto L_80164348;
L_8016429C:
 c->r[3] = c->r[31];
 c->r[4] = c->r[1] + (uint32_t)20;
 c->r[5] = c->r[1] + (uint32_t)16;
 h8016463c(c);
 c->r[5] = LD32((c->r[1] + (uint32_t)16));
 c->r[4] = LD32((c->r[1] + (uint32_t)20));
 c->r[0] = (uint32_t)((int32_t)c->r[5] * 12);
 c->r[3] = (uint32_t)((int32_t)c->r[4] * 12);
 { uint32_t x = c->r[31], y = c->r[0], r = x + y; c->r[7] = r; }
 c->r[0] = LD32((c->r[7] + (uint32_t)16));
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[8] = r; }
 c->r[3] = LD32((c->r[8] + (uint32_t)16));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((!CRB(1))) { goto L_801642D8; }
 goto L_801642E0;
L_801642D8:
 if ((!CRB(0))) { goto L_801642E0; }
 c->r[4] = c->r[5];
L_801642E0:
 c->r[4] = (uint32_t)((int32_t)c->r[4] * 12);
 c->r[0] = 0x15u;
 c->r[5] = 0x0u;
 c->r[3] = 0x0u;
 c->r[6] = c->r[4] + (uint32_t)20;
 c->ctr = c->r[0];
L_801642F8:
 c->r[4] = LD32((c->r[31] + c->r[6]));
 c->r[0] = LD32((c->r[20] + c->r[3]));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_8016430C; }
 goto L_8016431C;
L_8016430C:
 c->r[5] = c->r[5] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801642F8; }
 c->r[5] = 0x0u;
L_8016431C:
 c->r[3] = ROTL(c->r[5], 3) & 0xFFFFFFF8u;
 c->r[6] = LD32((c->r[8] + (uint32_t)12));
 c->r[0] = c->r[3] + (uint32_t)252;
 c->r[8] = LD32((c->r[7] + (uint32_t)12));
 c->r[5] = LD32((c->r[31] + c->r[0]));
 c->r[3] = c->r[30];
 c->r[4] = c->r[21];
 c->r[7] = 0x0u;
 c->r[9] = 0x0u;
 h8018b794(c);
 c->r[21] = c->r[21] + (uint32_t)1;
L_80164348:
 c->r[0] = LDS16((c->r[30] + (uint32_t)28));
 c->cr[0] = CMPS((int32_t)c->r[21], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_8016429C; }
 c->r[4] = c->r[1] + (uint32_t)48;
 c->r[5] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(1))) { goto L_8016437C; }
L_8016436C:
 ST32((c->r[4] + c->r[3]), c->r[5]);
 c->r[5] = c->r[5] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016436C; }
L_8016437C:
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fca4(c);
 
 c->r[22] = c->r[1] + (uint32_t)48;
 c->r[20]=hp(&gSequenceInfo);
 c->r[23] = 0x0u;
 c->r[21] = 0x0u;
 goto L_801643D8;
L_801643A0:
 c->r[3] = c->r[20];
 h8013fcd4(c);
 { uint32_t x = ~c->r[23], y = c->r[24], r = y - c->r[23]; c->r[4] = r; }
 c->r[5] = LD32((c->r[22] + c->r[21]));
 { uint32_t x = c->r[3], y = c->r[4]; c->r[0] = y ? x / y : 0; }
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[0] = r; }
 { uint32_t x = c->r[23], y = c->r[0], r = x + y; c->r[0] = r; }
 c->r[23] = c->r[23] + (uint32_t)1;
 c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[0] = LD32((c->r[22] + c->r[3]));
 ST32((c->r[22] + c->r[21]), c->r[0]);
 c->r[21] = c->r[21] + (uint32_t)4;
 ST32((c->r[22] + c->r[3]), c->r[5]);
L_801643D8:
 c->r[24] = LDS16((c->r[30] + (uint32_t)28));
 c->cr[0] = CMPS((int32_t)c->r[23], (int32_t)c->r[24]);
 if ((CRB(0))) {  goto L_801643A0; }
 
 c->r[6] = c->r[1] + (uint32_t)48;
 c->r[0]=hp(&gSequenceInfo);
 c->r[3] = 0x0u;
 c->ctr = c->r[24];
 c->cr[0] = CMPS((int32_t)c->r[24], 0);
 if ((!CRB(1))) { goto L_80164414; }
L_80164400:
 c->r[5] = LD32((c->r[6] + c->r[3]));
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[4] = r; }
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[4] + (uint32_t)4), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164400; }
L_80164414:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_80164478; }
 
 c->r[6] = c->r[24] + (uint32_t)-1;
 c->r[0]=hp(&gSequenceInfo);
 c->r[7] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[24];
 c->cr[0] = CMPS((int32_t)c->r[24], 0);
 if ((!CRB(1))) { goto L_80164458; }
L_80164440:
 { uint32_t x = ~c->r[7], y = c->r[6], r = y - c->r[7]; c->r[5] = r; }
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[4] = r; }
 ST32((c->r[4] + (uint32_t)4), c->r[5]);
 c->r[7] = c->r[7] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164440; }
L_80164458:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80164478; }
 
 c->r[0] = c->r[24] + (uint32_t)-2;
 c->r[3]=hp(&gSequenceInfo);
 ST32((c->r[3] + (uint32_t)4), c->r[0]);
 ST32((c->r[3] + (uint32_t)8), c->r[6]);
L_80164478:
 h800ec36c(c);
 
 c->r[21] = 0x0u;
 c->r[20]=hp(&gRaceInfo);
 ST32((c->r[20] + (uint32_t)4), c->r[4]);
 goto L_801644A8;
L_80164490:
 c->r[3] = c->r[20];
 c->r[4] = c->r[21];
 c->r[5] = c->r[21];
 c->r[6] = 0x0u;
 h8018b3d8(c);
 c->r[21] = c->r[21] + (uint32_t)1;
L_801644A8:
 c->r[3] = LD32((c->r[31] + (uint32_t)8444));
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[21], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80164490; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_801644E4; }
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((!CRB(2))) { goto L_801644E4; }
 
 c->r[4] = 0x1u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 h8018b3d8(c);
L_801644E4:
 c->r[0] = LD32((c->r[29] + (uint32_t)8));
 c->cr[0] = CMPS((int32_t)c->r[0], 5);
 if ((CRB(2))) { goto L_80164530; }
 if ((!CRB(0))) { goto L_80164500; }
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80164508; }
 goto L_80164530;
L_80164500:
 c->cr[0] = CMPS((int32_t)c->r[0], 8);
 if ((!CRB(0))) { goto L_80164530; }
L_80164508:
 c->r[3] = LD32((c->r[31] + (uint32_t)8444));
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_80164530; }
 
 c->r[4] = 0x3u;
 c->r[3]=hp(&gRaceInfo);
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h8018b3d8(c);
L_80164530:
 
 
 c->r[0]=hp(gpaGamePad[0]);
 c->r[3]=hp(&gSequenceInfo);
 c->r[5] = 0x0u;
 ST32((c->r[3] + (uint32_t)36), c->r[0]);
 ST32((c->r[31] + (uint32_t)8428), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_80164590; }
 if ((!CRB(0))) { goto L_801645B4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80164568; }
 goto L_801645B4;
L_80164568:
 c->r[0] = 0xFu;
 c->r[4] = 0xEu;
 ST32((c->r[31] + (uint32_t)8424), c->r[0]);
 c->r[3] = 0xDu;
 c->r[0] = 0x3u;
 ST32((c->r[31] + (uint32_t)8416), c->r[4]);
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[5]);
 ST32((c->r[31] + (uint32_t)8432), c->r[0]);
 goto L_801645B4;
L_80164590:
 c->r[0] = 0xFu;
 c->r[4] = 0xEu;
 ST32((c->r[31] + (uint32_t)8424), c->r[0]);
 c->r[3] = 0xDu;
 c->r[0] = 0x4u;
 ST32((c->r[31] + (uint32_t)8416), c->r[4]);
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[5]);
 ST32((c->r[31] + (uint32_t)8432), c->r[0]);
L_801645B4:
 { uint32_t ea = (c->r[1] + (uint32_t)192); c->r[20] = LD32(ea + 0); c->r[21] = LD32(ea + 4); c->r[22] = LD32(ea + 8); c->r[23] = LD32(ea + 12); c->r[24] = LD32(ea + 16); c->r[25] = LD32(ea + 20); c->r[26] = LD32(ea + 24); c->r[27] = LD32(ea + 28); c->r[28] = LD32(ea + 32); c->r[29] = LD32(ea + 36); c->r[30] = LD32(ea + 40); c->r[31] = LD32(ea + 44); }
 c->r[0] = LD32((c->r[1] + (uint32_t)244));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)240;
 return;
}
static void h801645c8(HCtx*c) {
 c->r[0] = 0x14u;
 c->r[5] = 0x0u;
 c->r[4] = 0x1u;
 c->ctr = c->r[0];
L_801645D8:
 c->r[0] = c->r[5] + (uint32_t)8864;
 c->r[5] = c->r[5] + (uint32_t)1;
 ST8((c->r[3] + c->r[0]), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_801645D8; }
 
 c->r[4]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80164608; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8872), c->r[0]);
 ST8((c->r[3] + (uint32_t)8873), c->r[0]);
L_80164608:
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) return;
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8882), c->r[0]);
 ST8((c->r[3] + (uint32_t)8883), c->r[0]);
 return;
}
static void h80164624(HCtx*c) {
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[4] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[4] + (uint32_t)8864), c->r[0]);
 { uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 return;
}
static void h8016463c(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[0] = 0x14u;
 { uint32_t ea = (c->r[1] + (uint32_t)12); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); }
 c->r[28] = c->r[3];
 c->r[29] = c->r[4];
 c->r[30] = c->r[5];
 c->r[31] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80164668:
 c->r[0] = c->r[3] + (uint32_t)8864;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8016467C; }
 c->r[31] = c->r[31] + (uint32_t)1;
L_8016467C:
 c->r[3] = c->r[3] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164668; }
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fca4(c);
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fcd4(c);
 { uint32_t x = c->r[3], y = c->r[31]; c->r[5] = y ? x / y : 0; }
 
 c->r[0]=hp(&gSequenceInfo);
 { int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[31]; c->r[4] = (uint32_t)p; }
 c->r[31] = c->r[31] + (uint32_t)-1;
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[4] = r; }
 c->r[3] = c->r[0];
 c->r[27] = c->r[4] + (uint32_t)1;
 h8013fcd4(c);
 { uint32_t x = c->r[3], y = c->r[31]; c->r[5] = y ? x / y : 0; }
 
 c->r[4]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[4] + (uint32_t)16));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 { int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[31]; c->r[4] = (uint32_t)p; }
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[3] = r; }
 c->r[4] = c->r[3] + (uint32_t)1;
 if ((!CRB(0))) { goto L_801646F0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_801646FC; }
 goto L_80164914;
L_801646F0:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80164914; }
 goto L_80164884;
L_801646FC:
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_8016470C:
 c->r[0] = c->r[4] + (uint32_t)8864;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8016473C; }
 c->r[3] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[27]);
 if ((!CRB(2))) { goto L_8016473C; }
 ST32(c->r[29], c->r[4]);
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164744;
L_8016473C:
 c->r[4] = c->r[4] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_8016470C; }
L_80164744:
 c->r[5] = LD32(c->r[29]);
 c->r[3] = ROTL(c->r[5], 1) & 0x1u;
 c->r[0] = c->r[5] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[3];
 c->r[4] = c->r[5] + (uint32_t)1;
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80164764; }
 c->r[4] = c->r[5] + (uint32_t)-1;
L_80164764:
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8864));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80164784; }
 ST32(c->r[30], c->r[4]);
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164914;
L_80164784:
 c->r[0] = 0xAu;
 c->r[27] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80164794:
 { uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[4] = r; }
 c->r[5] = LD8((c->r[4] + (uint32_t)8864));
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((CRB(2))) { goto L_801647B0; }
 c->r[0] = LD8((c->r[4] + (uint32_t)8865));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801647C4; }
L_801647B0:
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((!CRB(2))) { goto L_801647C8; }
 c->r[0] = LD8((c->r[4] + (uint32_t)8865));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801647C8; }
L_801647C4:
 c->r[27] = c->r[27] + (uint32_t)1;
L_801647C8:
 c->r[3] = c->r[3] + (uint32_t)2;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164794; }
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fcd4(c);
 { uint32_t x = c->r[3], y = c->r[27]; c->r[5] = y ? x / y : 0; }
 c->r[0] = 0xAu;
 c->r[6] = 0x0u;
 c->r[4] = 0x0u;
 { int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[27]; c->r[5] = (uint32_t)p; }
 { uint32_t x = ~c->r[5], y = c->r[3], r = y - c->r[5]; c->r[3] = r; }
 c->r[7] = c->r[3] + (uint32_t)1;
 c->ctr = c->r[0];
L_801647FC:
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[5] = LD8((c->r[3] + (uint32_t)8864));
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((CRB(2))) { goto L_80164818; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8865));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8016482C; }
L_80164818:
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((!CRB(2))) { goto L_80164878; }
 c->r[0] = LD8((c->r[3] + (uint32_t)8865));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80164878; }
L_8016482C:
 c->r[6] = c->r[6] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[6], (int32_t)c->r[7]);
 if ((!CRB(2))) { goto L_80164878; }
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((CRB(2))) { goto L_80164854; }
 ST32(c->r[30], c->r[4]);
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164914;
L_80164854:
 c->r[0] = LD8((c->r[3] + (uint32_t)8865));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80164878; }
 c->r[0] = c->r[4] + (uint32_t)1;
 { uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[3] = r; }
 ST32(c->r[30], c->r[0]);
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8865), c->r[0]);
 goto L_80164914;
L_80164878:
 c->r[4] = c->r[4] + (uint32_t)2;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801647FC; }
 goto L_80164914;
L_80164884:
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80164894:
 c->r[0] = c->r[5] + (uint32_t)8864;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801648C4; }
 c->r[3] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[27]);
 if ((!CRB(2))) { goto L_801648C4; }
 ST32(c->r[29], c->r[5]);
 { uint32_t x = c->r[28], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_801648CC;
L_801648C4:
 c->r[5] = c->r[5] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164894; }
L_801648CC:
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801648DC:
 c->r[0] = c->r[5] + (uint32_t)8864;
 c->r[0] = LD8((c->r[28] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8016490C; }
 c->r[3] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[4]);
 if ((!CRB(2))) { goto L_8016490C; }
 ST32(c->r[30], c->r[5]);
 { uint32_t x = c->r[28], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164914;
L_8016490C:
 c->r[5] = c->r[5] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801648DC; }
L_80164914:
 { uint32_t ea = (c->r[1] + (uint32_t)12); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80164928(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[0] = 0x14u;
 { uint32_t ea = (c->r[1] + (uint32_t)12); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = c->r[4];
 c->r[31] = c->r[5];
 c->r[28] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80164954:
 c->r[0] = c->r[3] + (uint32_t)8864;
 c->r[0] = LD8((c->r[29] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80164968; }
 c->r[28] = c->r[28] + (uint32_t)1;
L_80164968:
 c->r[3] = c->r[3] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164954; }
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fca4(c);
 
 c->r[3]=hp(&gSequenceInfo);
 h8013fcd4(c);
 { uint32_t x = c->r[3], y = c->r[28]; c->r[5] = y ? x / y : 0; }
 
 c->r[0]=hp(&gSequenceInfo);
 { int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[28]; c->r[4] = (uint32_t)p; }
 c->r[28] = c->r[28] + (uint32_t)-1;
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[4] = r; }
 c->r[3] = c->r[0];
 c->r[27] = c->r[4] + (uint32_t)1;
 h8013fcd4(c);
 { uint32_t x = c->r[3], y = c->r[28]; c->r[4] = y ? x / y : 0; }
 c->r[0] = 0x14u;
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
 { int64_t p = (int64_t)(int32_t)c->r[4] * (int32_t)c->r[28]; c->r[4] = (uint32_t)p; }
 { uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[3] = r; }
 c->r[4] = c->r[3] + (uint32_t)1;
 c->ctr = c->r[0];
L_801649CC:
 c->r[0] = c->r[6] + (uint32_t)8864;
 c->r[0] = LD8((c->r[29] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801649FC; }
 c->r[5] = c->r[5] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[27]);
 if ((!CRB(2))) { goto L_801649FC; }
 ST32(c->r[30], c->r[6]);
 { uint32_t x = c->r[29], y = c->r[6], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164A04;
L_801649FC:
 c->r[6] = c->r[6] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801649CC; }
L_80164A04:
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80164A14:
 c->r[0] = c->r[5] + (uint32_t)8864;
 c->r[0] = LD8((c->r[29] + c->r[0]));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80164A44; }
 c->r[3] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[4]);
 if ((!CRB(2))) { goto L_80164A44; }
 ST32(c->r[31], c->r[5]);
 { uint32_t x = c->r[29], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)8864), c->r[0]);
 goto L_80164A4C;
L_80164A44:
 c->r[5] = c->r[5] + (uint32_t)1;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80164A14; }
L_80164A4C:
 { uint32_t ea = (c->r[1] + (uint32_t)12); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h801573fc(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[5] = 0x43680000u;
 c->r[4] = 0x530000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[25]); ST32(ea + 4, c->r[26]); ST32(ea + 8, c->r[27]); ST32(ea + 12, c->r[28]); ST32(ea + 16, c->r[29]); ST32(ea + 20, c->r[30]); ST32(ea + 24, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[26] = 0x0u;
 c->r[28] = c->r[5] + (uint32_t)24881;
 c->r[27] = c->r[4] + (uint32_t)25972;
 c->r[29] = 0x0u;
L_80157428:
 c->r[3] = LD32((c->r[30] + (uint32_t)8052));
 { int32_t x = (int32_t)c->r[26]; c->r[0] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
 { uint32_t x = c->r[26], y = c->r[28]; uint64_t t = (uint64_t)x + y + 0; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 
 { uint32_t x = c->r[0], y = c->r[27]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
 
 c->ctr = c->r[12];
 c->r[3]=hp(((J2DScreen*)c->r[3])->search(uint64_t(c->r[5])<<32|c->r[6]));
 h80029778(c);
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t x = c->r[30], y = c->r[29], r = x + y; c->r[4] = r; }
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[26] = c->r[26] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[26], 2);
 c->r[29] = c->r[29] + (uint32_t)8;
 { uint32_t ea = (c->r[4] + (uint32_t)8056); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8060); STF32(ea, c->f[1].d); }
 if ((CRB(0))) {  goto L_80157428; }
 
 c->r[4] = 0xAu;
 c->r[6]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[6] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8015749C; }
 c->r[3] = LD32((c->r[30] + (uint32_t)8088));
 c->r[0] = 0x0u;
 c->r[4] = 0x9u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_801574A8;
L_8015749C:
 c->r[3] = LD32((c->r[30] + (uint32_t)8088));
 c->r[0] = 0x1u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
L_801574A8:
 c->r[0] = LD16((c->r[6] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801574C8; }
 c->r[3] = LD32((c->r[30] + (uint32_t)8108));
 c->r[0] = 0x0u;
 c->r[4] = c->r[4] + (uint32_t)-1;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_801574D4;
L_801574C8:
 c->r[3] = LD32((c->r[30] + (uint32_t)8108));
 c->r[0] = 0x1u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
L_801574D4:
 c->r[0] = c->r[4] ^ 0x80000000u;
 c->r[5] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 c->r[0] = 0xAu;
 c->f[5].d=0x1.0000080000000p+52;
 c->r[3] = 0xFFFFFFFEu;
 ST32((c->r[1] + (uint32_t)8), c->r[5]);
 c->r[8] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)8064); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 c->r[4] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { uint32_t ea = (c->r[30] + (uint32_t)8056); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[1].d=0x1.0000000000000p+1;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[30] + (uint32_t)8068); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[4].d - c->f[2].d); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)8060); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[4].d / c->f[0].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v; }
 c->ctr = c->r[0];
L_8015752C:
 c->cr[0] = CMPS((int32_t)c->r[8], 4);
 if ((!CRB(2))) { goto L_80157540; }
 c->r[0] = LD16((c->r[6] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80157544; }
L_80157540:
 c->r[3] = c->r[3] + (uint32_t)2;
L_80157544:
 c->r[0] = c->r[3] + (uint32_t)1;
 { uint32_t x = c->r[30], y = c->r[4], r = x + y; c->r[7] = r; }
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[5]);
 { uint32_t ea = (c->r[30] + (uint32_t)8056); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[8] = c->r[8] + (uint32_t)1;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 c->r[4] = c->r[4] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { double v = (double)(float)(c->f[1].d - c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 ST32((c->r[1] + (uint32_t)16), c->r[5]);
 { double v = (double)(float)(fma(c->f[4].d, c->f[1].d, c->f[0].d)); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[7] + (uint32_t)8112); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)8060); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[7] + (uint32_t)8116); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8015752C; }
 
 c->r[31] = 0x0u;
 c->r[27]=hp(SceneMenu::mCharIndex);
 c->r[29] = 0x0u;
L_801575A4:
 c->r[5] = ROTL(c->r[31], 1) & 0x1u;
 c->r[0] = c->r[31] & 0x1u;
 { int32_t x = (int32_t)c->r[31]; c->r[3] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[6] = LD32((c->r[27] + c->r[29]));
 c->r[0] = c->r[0] ^ c->r[5];
 c->r[4]=hp(Kart2DCommon::ptr());
 { uint32_t x = c->r[3], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[7] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[3] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
 { uint32_t x = ~c->r[5], y = c->r[0], r = y - c->r[5]; c->r[6] = r; }
 c->r[5] = 0x0u;
 c->r[7] = (uint32_t)((int32_t)c->r[7] * 72);
 c->r[0] = c->r[3] + (uint32_t)148;
 c->r[4]=hp(Kart2DCommon::ptr()->mCharIconTex[(c->r[3]>>2)-1]);
 c->r[0] = (uint32_t)((int32_t)c->r[6] * 12);
 { uint32_t x = c->r[7], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[0] = c->r[3] + (uint32_t)5840;
 c->r[3] = LD32((c->r[30] + c->r[0]));
 
 
 c->ctr = c->r[12];
 ((J2DPicture*)c->r[3])->changeTexture((const ResTIMG*)c->r[4],0);
 c->r[31] = c->r[31] + (uint32_t)1;
 c->r[29] = c->r[29] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[31], 20);
 if ((CRB(0))) {  goto L_801575A4; }
 
 
 c->r[27]=hp(&gSystemRecord);
 c->r[25] = 0x0u;
 c->r[28]=hp(SceneMenu::mCharIndex);
 c->r[29] = 0x0u;
 c->r[31] = 0x0u;
L_80157624:
 c->r[0] = LD32((c->r[28] + c->r[31]));
 { uint32_t x = c->r[30], y = c->r[29], r = x + y; c->r[26] = r; }
 ST32((c->r[26] + (uint32_t)12), c->r[0]);
 c->r[3] = LD32((c->r[26] + (uint32_t)12));
 h801842a0(c);
 ST32((c->r[26] + (uint32_t)16), c->r[3]);
 c->r[3] = LD32((c->r[26] + (uint32_t)12));
 h801842c4(c);
 ST32((c->r[26] + (uint32_t)20), c->r[3]);
 c->r[3] = LD32((c->r[26] + (uint32_t)20));
 c->r[4] = LD16((c->r[27] + (uint32_t)4));
 h801dbc74(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_801576B4; }
 c->r[0] = LD32((c->r[26] + (uint32_t)12));
 c->cr[0] = CMPS((int32_t)c->r[0], 14);
 if ((CRB(2))) { goto L_80157684; }
 if ((!CRB(0))) { goto L_80157678; }
 c->cr[0] = CMPS((int32_t)c->r[0], 10);
 if ((CRB(2))) { goto L_8015769C; }
 goto L_801576A8;
L_80157678:
 c->cr[0] = CMPS((int32_t)c->r[0], 16);
 if ((CRB(2))) { goto L_80157690; }
 goto L_801576A8;
L_80157684:
 c->r[0] = 0x5u;
 ST32((c->r[26] + (uint32_t)20), c->r[0]);
 goto L_801576B4;
L_80157690:
 c->r[0] = 0x3u;
 ST32((c->r[26] + (uint32_t)20), c->r[0]);
 goto L_801576B4;
L_8015769C:
 c->r[0] = 0x0u;
 ST32((c->r[26] + (uint32_t)20), c->r[0]);
 goto L_801576B4;
L_801576A8:
 c->r[3] = LD32((c->r[26] + (uint32_t)12));
 h801842e8(c);
 ST32((c->r[26] + (uint32_t)20), c->r[3]);
L_801576B4:
 c->r[25] = c->r[25] + (uint32_t)1;
 c->r[31] = c->r[31] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[25], 20);
 c->r[29] = c->r[29] + (uint32_t)12;
 if ((CRB(0))) {  goto L_80157624; }
 
 c->r[25] = 0x0u;
 c->r[28]=hp(SceneMenu::mKartIndex);
 c->r[31] = 0x0u;
 c->r[29] = 0x0u;
L_801576DC:
 c->r[0] = LD32((c->r[28] + c->r[29]));
 { uint32_t x = c->r[30], y = c->r[31], r = x + y; c->r[26] = r; }
 ST32((c->r[26] + (uint32_t)252), c->r[0]);
 c->r[3] = LD32((c->r[26] + (uint32_t)252));
 h80184234(c);
 c->r[25] = c->r[25] + (uint32_t)1;
 ST32((c->r[26] + (uint32_t)256), c->r[3]);
 c->cr[0] = CMPS((int32_t)c->r[25], 21);
 c->r[31] = c->r[31] + (uint32_t)8;
 c->r[29] = c->r[29] + (uint32_t)4;
 if ((CRB(0))) {  goto L_801576DC; }
 c->r[0] = 0x21u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157718:
 c->r[0] = c->r[3] + (uint32_t)428;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157718; }
 c->r[0] = 0xDu;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157738:
 c->r[0] = c->r[3] + (uint32_t)824;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157738; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x16u;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)980); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_8015775C:
 c->r[0] = c->r[3] + (uint32_t)992;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8015775C; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x2Bu;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)1256); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_80157780:
 c->r[0] = c->r[3] + (uint32_t)1268;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157780; }
 c->r[0] = 0x18u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_801577A0:
 c->r[0] = c->r[3] + (uint32_t)1784;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801577A0; }
 c->r[0] = 0x4Eu;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_801577C0:
 c->r[0] = c->r[3] + (uint32_t)2072;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801577C0; }
 c->r[0] = 0x7u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_801577E0:
 c->r[0] = c->r[3] + (uint32_t)3008;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801577E0; }
 c->r[0] = 0x4Bu;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157800:
 c->r[0] = c->r[3] + (uint32_t)3092;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157800; }
 c->r[0] = 0x1Au;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157820:
 c->r[0] = c->r[3] + (uint32_t)3992;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157820; }
 c->r[0] = 0x1Eu;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157840:
 c->r[0] = c->r[3] + (uint32_t)4304;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157840; }
 c->r[0] = 0x6u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157860:
 c->r[0] = c->r[3] + (uint32_t)4664;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157860; }
 c->r[0] = 0xFu;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157880:
 c->r[0] = c->r[3] + (uint32_t)4736;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157880; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[9] = 0x0u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)4916); STF32(ea, c->f[0].d); }
 c->r[5] = 0x0u;
 c->r[6] = 0x0u;
L_801578AC:
 c->r[0] = 0x2u;
 { uint32_t x = c->r[30], y = c->r[6], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->ctr = c->r[0];
L_801578BC:
 c->r[0] = c->r[7] + (uint32_t)4980;
 c->r[7] = c->r[7] + (uint32_t)12;
 { uint32_t ea = (c->r[8] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801578BC; }
 c->r[7] = c->r[5] + (uint32_t)5220;
 c->r[0] = 0x4u;
 { uint32_t ea = (c->r[30] + c->r[7]); STF32(ea, c->f[0].d); }
 { uint32_t x = c->r[30], y = c->r[4], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->ctr = c->r[0];
L_801578E4:
 c->r[0] = c->r[7] + (uint32_t)5340;
 c->r[7] = c->r[7] + (uint32_t)12;
 { uint32_t ea = (c->r[8] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801578E4; }
 c->r[0] = 0x6u;
 { uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[8] = r; }
 c->r[7] = 0x0u;
 c->ctr = c->r[0];
L_80157904:
 c->r[0] = c->r[7] + (uint32_t)5820;
 c->r[7] = c->r[7] + (uint32_t)12;
 { uint32_t ea = (c->r[8] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157904; }
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)48;
 c->cr[0] = CMPS((int32_t)c->r[9], 10);
 c->r[5] = c->r[5] + (uint32_t)12;
 c->r[6] = c->r[6] + (uint32_t)24;
 c->r[3] = c->r[3] + (uint32_t)72;
 if ((CRB(0))) {  goto L_801578AC; }
 c->r[0] = 0x9u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157940:
 c->r[0] = c->r[3] + (uint32_t)6540;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157940; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x13u;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)6648); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)6660); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_80157968:
 c->r[0] = c->r[3] + (uint32_t)6672;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157968; }
 c->r[0] = 0x2u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80157988:
 c->r[0] = c->r[3] + (uint32_t)6900;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157988; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)6924); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_801579AC:
 c->r[0] = c->r[3] + (uint32_t)6936;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801579AC; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x5u;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)7176); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_801579D0:
 c->r[0] = c->r[3] + (uint32_t)7188;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801579D0; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x1Bu;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)7248); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_801579F4:
 c->r[0] = c->r[3] + (uint32_t)7260;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_801579F4; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x8u;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)7584); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_80157A18:
 c->r[0] = c->r[3] + (uint32_t)7596;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157A18; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x1Au;
 c->r[3] = 0x0u;
 { uint32_t ea = (c->r[30] + (uint32_t)7692); STF32(ea, c->f[0].d); }
 c->ctr = c->r[0];
L_80157A3C:
 c->r[0] = c->r[3] + (uint32_t)7704;
 c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); }
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157A3C; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[6] = 0x0u;
 c->r[5] = 0xAu;
 c->r[0] = 0x4u;
 { uint32_t ea = (c->r[30] + (uint32_t)8016); STF32(ea, c->f[0].d); }
 c->r[3] = 0x0u;
 c->r[4] = 0xFFFFFFFFu;
 { uint32_t ea = (c->r[30] + (uint32_t)8028); STF32(ea, c->f[0].d); }
 ST32((c->r[30] + (uint32_t)8416), c->r[6]);
 ST32((c->r[30] + (uint32_t)8420), c->r[6]);
 ST32((c->r[30] + (uint32_t)8424), c->r[6]);
 ST32((c->r[30] + (uint32_t)8428), c->r[6]);
 ST32((c->r[30] + (uint32_t)8432), c->r[5]);
 ST32((c->r[30] + (uint32_t)8436), c->r[6]);
 ST32((c->r[30] + (uint32_t)8440), c->r[6]);
 ST32((c->r[30] + (uint32_t)8444), c->r[6]);
 ST32((c->r[30] + (uint32_t)8448), c->r[6]);
 ST32((c->r[30] + (uint32_t)8452), c->r[6]);
 ST8((c->r[30] + (uint32_t)8456), c->r[6]);
 ST8((c->r[30] + (uint32_t)8457), c->r[6]);
 ST8((c->r[30] + (uint32_t)8458), c->r[6]);
 ST32((c->r[30] + (uint32_t)8460), c->r[6]);
 ST32((c->r[30] + (uint32_t)8464), c->r[6]);
 ST32((c->r[30] + (uint32_t)8468), c->r[6]);
 ST32((c->r[30] + (uint32_t)8472), c->r[6]);
 c->ctr = c->r[0];
L_80157AB4:
 c->r[0] = c->r[3] + (uint32_t)8476;
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[30] + c->r[0]), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157AB4; }
 c->r[0] = 0x4u;
 c->r[3] = 0x0u;
 c->r[5] = 0xFFFFFFFFu;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80157AD8:
 { uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[6] = r; }
 c->r[3] = c->r[3] + (uint32_t)28;
 ST32((c->r[6] + (uint32_t)8492), c->r[5]);
 ST32((c->r[6] + (uint32_t)8496), c->r[5]);
 ST32((c->r[6] + (uint32_t)8500), c->r[5]);
 ST32((c->r[6] + (uint32_t)8504), c->r[5]);
 ST32((c->r[6] + (uint32_t)8508), c->r[5]);
 ST32((c->r[6] + (uint32_t)8512), c->r[5]);
 ST32((c->r[6] + (uint32_t)8516), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157AD8; }
 c->r[0] = 0x14u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80157B10:
 c->r[0] = c->r[3] + (uint32_t)8604;
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[30] + c->r[0]), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157B10; }
 c->r[0] = 0x21u;
 c->r[3] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80157B30:
 c->r[0] = c->r[3] + (uint32_t)424;
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[4] = LD32((c->r[30] + c->r[0]));
 ST8((c->r[4] + (uint32_t)176), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157B30; }
 c->r[5] = LD32((c->r[30] + (uint32_t)1264));
 c->r[0] = 0x0u;
 
 c->r[3] = c->r[30] + (uint32_t)8888;
 ST8((c->r[5] + (uint32_t)176), c->r[0]);
 c->r[4]=hp(&gSystemRecord);
 c->r[4] = c->r[4] + (uint32_t)11;
 c->r[5] = 0x4u;
 c->r[6] = LD32((c->r[30] + (uint32_t)1276));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)1408));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)1552));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3484));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3820));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3520));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3664));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3496));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3508));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3088));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3316));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3400));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3100));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3112));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 c->r[6] = LD32((c->r[30] + (uint32_t)3124));
 ST8((c->r[6] + (uint32_t)176), c->r[0]);
 h80106f4c(c);
 c->r[3] = LD32((c->r[30] + (uint32_t)8884));
 c->r[4] = c->r[30] + (uint32_t)8888;
 h801e0198(c);
 c->r[0] = 0x0u;
 ST32((c->r[30] + (uint32_t)8892), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)36); c->r[25] = LD32(ea + 0); c->r[26] = LD32(ea + 4); c->r[27] = LD32(ea + 8); c->r[28] = LD32(ea + 12); c->r[29] = LD32(ea + 16); c->r[30] = LD32(ea + 20); c->r[31] = LD32(ea + 24); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h80157c08(HCtx*c) {
 c->r[28]=c->r[3];c->r[30]=c->r[4];
 c->r[3] = c->r[28];
 c->state->crewReset();
 c->r[3] = 0xDu;
 c->r[0] = 0xCu;
 ST32((c->r[28] + (uint32_t)8424), c->r[3]);
 c->cr[0] = CMPS((int32_t)c->r[30], 12);
 c->r[4] = 0xAu;
 ST32((c->r[28] + (uint32_t)8416), c->r[0]);
 ST32((c->r[28] + (uint32_t)8420), c->r[0]);
 ST32((c->r[28] + (uint32_t)8432), c->r[4]);
 if ((!CRB(2))) { goto L_80157DB4; }
 
 c->r[3]=hp(&gSequenceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)44));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_80157DB4; }
 ST32((c->r[28] + (uint32_t)8424), c->r[4]);
 c->r[0] = 0x9u;
 ST32((c->r[28] + (uint32_t)8416), c->r[0]);
 ST32((c->r[28] + (uint32_t)8420), c->r[0]);
L_80157DB4:
 
 c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
 c->cr[0] = CMPU(c->r[0], 0x7u);
 if ((CRB(1))) { goto L_80157E3C; }
 
 
 
 
 
 switch(c->r[0]){case 0:goto L_80157E3C;case 1:goto L_80157DEC;case 2:goto L_80157DE0;case 3:goto L_80157DF8;case 4:goto L_80157E04;case 5:goto L_80157E3C;case 6:goto L_80157E18;case 7:goto L_80157E2C;default:goto L_80157E3C;}
L_80157DE0:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8448), c->r[0]);
 goto L_80157E3C;
L_80157DEC:
 c->r[0] = 0x2u;
 ST32((c->r[28] + (uint32_t)8448), c->r[0]);
 goto L_80157E3C;
L_80157DF8:
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8448), c->r[0]);
 goto L_80157E3C;
L_80157E04:
 c->r[3] = 0x3u;
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8448), c->r[3]);
 ST32((c->r[28] + (uint32_t)8472), c->r[0]);
 goto L_80157E3C;
L_80157E18:
 c->r[3] = 0x3u;
 c->r[0] = 0x2u;
 ST32((c->r[28] + (uint32_t)8448), c->r[3]);
 ST32((c->r[28] + (uint32_t)8472), c->r[0]);
 goto L_80157E3C;
L_80157E2C:
 c->r[3] = 0x3u;
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8448), c->r[3]);
 ST32((c->r[28] + (uint32_t)8472), c->r[0]);
L_80157E3C:
 
 c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)16));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80157E88; }
 if ((!CRB(0))) { goto L_80157E64; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80157E70; }
 if ((!CRB(0))) { goto L_80157E7C; }
 goto L_80157E9C;
L_80157E64:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80157E9C; }
 goto L_80157E94;
L_80157E70:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8452), c->r[0]);
 goto L_80157E9C;
L_80157E7C:
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8452), c->r[0]);
 goto L_80157E9C;
L_80157E88:
 c->r[0] = 0x2u;
 ST32((c->r[28] + (uint32_t)8452), c->r[0]);
 goto L_80157E9C;
L_80157E94:
 c->r[0] = 0x3u;
 ST32((c->r[28] + (uint32_t)8452), c->r[0]);
L_80157E9C:
 
 c->r[9] = 0x0u;
 c->r[31]=hp(&gRaceInfo);
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 goto L_80157F10;
L_80157EB4:
 { uint32_t x = c->r[31], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[7] = LD32((c->r[5] + (uint32_t)52));
 c->cr[0] = CMPU(c->r[7], 0x0u);
 if ((CRB(2))) { goto L_80157F04; }
 
 c->r[0] = 0x4u;
 c->r[8] = c->r[3] + (uint32_t)8496;
 c->r[10] = 0x0u;
 c->r[6]=hp(gpaKartPad);
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80157EE0:
 c->r[0] = LD32((c->r[6] + c->r[5]));
 c->cr[0] = CMPU(c->r[7], c->r[0]);
 if ((!CRB(2))) { goto L_80157EF8; }
 ST32((c->r[28] + c->r[8]), c->r[10]);
 c->r[0] = c->r[5] + (uint32_t)8476;
 ST32((c->r[28] + c->r[0]), c->r[9]);
L_80157EF8:
 c->r[10] = c->r[10] + (uint32_t)1;
 c->r[5] = c->r[5] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157EE0; }
L_80157F04:
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[4] = c->r[4] + (uint32_t)24;
L_80157F10:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[9], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80157EB4; }
 
 c->r[10] = 0x0u;
 c->r[7]=hp(&gRaceInfo);
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 goto L_80157F90;
L_80157F34:
 { uint32_t x = c->r[7], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[8] = LD32((c->r[5] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[8], 0x0u);
 if ((CRB(2))) { goto L_80157F84; }
 
 c->r[0] = 0x4u;
 c->r[9] = c->r[3] + (uint32_t)8500;
 c->r[11] = 0x0u;
 c->r[6]=hp(gpaKartPad);
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80157F60:
 c->r[0] = LD32((c->r[6] + c->r[5]));
 c->cr[0] = CMPU(c->r[8], c->r[0]);
 if ((!CRB(2))) { goto L_80157F78; }
 ST32((c->r[28] + c->r[9]), c->r[11]);
 c->r[0] = c->r[5] + (uint32_t)8476;
 ST32((c->r[28] + c->r[0]), c->r[10]);
L_80157F78:
 c->r[11] = c->r[11] + (uint32_t)1;
 c->r[5] = c->r[5] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80157F60; }
L_80157F84:
 c->r[10] = c->r[10] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[4] = c->r[4] + (uint32_t)24;
L_80157F90:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[10], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80157F34; }
 c->r[0] = 0x0u;
 
 ST32((c->r[28] + (uint32_t)8436), c->r[0]);
 c->r[6]=hp(&gRaceInfo);
 c->r[8] = 0x0u;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 goto L_80158000;
L_80157FBC:
 { uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[0] = LD32((c->r[5] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80157FDC; }
 c->r[5] = LD32((c->r[28] + (uint32_t)8436));
 c->r[0] = c->r[5] + (uint32_t)2;
 ST32((c->r[28] + (uint32_t)8436), c->r[0]);
 goto L_80157FF4;
L_80157FDC:
 c->r[5] = LD32((c->r[28] + (uint32_t)8436));
 { uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[7] = r; }
 c->r[0] = c->r[5] + (uint32_t)1;
 ST32((c->r[28] + (uint32_t)8436), c->r[0]);
 c->r[0] = LD32((c->r[7] + (uint32_t)8496));
 ST32((c->r[7] + (uint32_t)8500), c->r[0]);
L_80157FF4:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[4] = c->r[4] + (uint32_t)24;
L_80158000:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[8], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80157FBC; }
 c->r[3] = LD32((c->r[28] + (uint32_t)8436));
 c->r[0] = c->r[3] + (uint32_t)-1;
 ST32((c->r[28] + (uint32_t)8436), c->r[0]);
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 ST32((c->r[28] + (uint32_t)8444), c->r[0]);
 c->r[3] = LD32((c->r[28] + (uint32_t)8444));
 c->r[0] = c->r[3] + (uint32_t)-1;
 ST32((c->r[28] + (uint32_t)8444), c->r[0]);
 c->r[0] = LD32((c->r[28] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_801580D8; }
 if ((!CRB(0))) { goto L_8015804C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80158058; }
 if ((!CRB(0))) { goto L_8015808C; }
 goto L_80158124;
L_8015804C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80158124; }
 goto L_8015810C;
L_80158058:
 c->r[0] = LD32((c->r[28] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_80158080; }
 if ((!CRB(0))) { goto L_80158124; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_80158074; }
 goto L_80158124;
L_80158074:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_80158080:
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_8015808C:
 c->r[0] = LD32((c->r[28] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_801580C0; }
 if ((!CRB(0))) { goto L_801580A8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_801580B4; }
 goto L_80158124;
L_801580A8:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80158124; }
 goto L_801580CC;
L_801580B4:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_801580C0:
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_801580CC:
 c->r[0] = 0x1u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_801580D8:
 c->r[0] = LD32((c->r[28] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_80158100; }
 if ((!CRB(0))) { goto L_80158124; }
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(0))) { goto L_801580F4; }
 goto L_80158124;
L_801580F4:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_80158100:
 c->r[0] = 0x2u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
 goto L_80158124;
L_8015810C:
 c->r[0] = LD32((c->r[28] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_8015811C; }
 goto L_80158124;
L_8015811C:
 c->r[0] = 0x0u;
 ST32((c->r[28] + (uint32_t)8440), c->r[0]);
L_80158124:
 c->cr[0] = CMPS((int32_t)c->r[30], 3);
 if ((CRB(2))) { goto L_80158134; }
 c->cr[0] = CMPS((int32_t)c->r[30], 4);
 if ((!CRB(2))) { goto L_80158310; }
L_80158134:
 
 c->r[8] = 0x0u;
 c->r[6]=hp(&gRaceInfo);
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 goto L_801581AC;
L_8015814C:
 { uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[5] = LD32((c->r[5] + (uint32_t)56));
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((CRB(2))) { goto L_80158164; }
 c->r[7] = LD16(c->r[5]);
 goto L_80158168;
L_80158164:
 c->r[7] = 0x0u;
L_80158168:
 c->r[0] = 0x14u;
 c->r[9] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_80158178:
 c->r[0] = c->r[5] + (uint32_t)12;
 c->r[0] = LD32((c->r[28] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[7], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_80158194; }
 c->r[0] = c->r[3] + (uint32_t)8504;
 ST32((c->r[28] + c->r[0]), c->r[9]);
 goto L_801581A0;
L_80158194:
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[5] = c->r[5] + (uint32_t)12;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80158178; }
L_801581A0:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[4] = c->r[4] + (uint32_t)24;
L_801581AC:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[8], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_8015814C; }
 
 c->r[8] = 0x0u;
 c->r[6]=hp(&gRaceInfo);
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 goto L_80158230;
L_801581D0:
 { uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[5] = r; }
 c->r[5] = LD32((c->r[5] + (uint32_t)64));
 c->cr[0] = CMPU(c->r[5], 0x0u);
 if ((CRB(2))) { goto L_801581E8; }
 c->r[7] = LD16(c->r[5]);
 goto L_801581EC;
L_801581E8:
 c->r[7] = 0x0u;
L_801581EC:
 c->r[0] = 0x14u;
 c->r[9] = 0x0u;
 c->r[5] = 0x0u;
 c->ctr = c->r[0];
L_801581FC:
 c->r[0] = c->r[5] + (uint32_t)12;
 c->r[0] = LD32((c->r[28] + c->r[0]));
 c->cr[0] = CMPS((int32_t)c->r[7], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_80158218; }
 c->r[0] = c->r[3] + (uint32_t)8508;
 ST32((c->r[28] + c->r[0]), c->r[9]);
 goto L_80158224;
L_80158218:
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[5] = c->r[5] + (uint32_t)12;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801581FC; }
L_80158224:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)28;
 c->r[4] = c->r[4] + (uint32_t)24;
L_80158230:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[8], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_801581D0; }
 c->r[29] = 0x0u;
 c->r[27] = 0x0u;
 c->r[26] = 0x0u;
 goto L_80158304;
L_8015824C:
 { uint32_t x = c->r[28], y = c->r[26], r = x + y; c->r[30] = r; }
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[30] + (uint32_t)8492), c->r[0]);
 c->r[0] = LD32((c->r[30] + (uint32_t)8504));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_801582F0; }
 c->r[0] = LD32((c->r[30] + (uint32_t)8508));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_801582F0; }
 c->r[4] = 0x1u;
 
 c->r[0]=hp(&gRaceInfo);
 ST32((c->r[30] + (uint32_t)8516), c->r[4]);
 { uint32_t x = c->r[0], y = c->r[27], r = x + y; c->r[3] = r; }
 c->r[3] = LD32((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80158298; }
 c->r[5] = LD32(c->r[3]);
 goto L_8015829C;
L_80158298:
 c->r[5] = 0xFFu;
L_8015829C:
 
 c->r[0] = 0x15u;
 c->r[4]=hp(SceneMenu::mKartIndex);
 c->r[6] = 0x0u;
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_801582B4:
 c->r[0] = LD32((c->r[4] + c->r[3]));
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_801582CC; }
 c->r[6] = c->r[6] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_801582B4; }
L_801582CC:
 c->cr[0] = CMPS((int32_t)c->r[6], 21);
 if ((!CRB(0))) { goto L_801582DC; }
 ST32((c->r[30] + (uint32_t)8512), c->r[6]);
 goto L_801582F0;
L_801582DC:
 c->r[4] = LD32((c->r[30] + (uint32_t)8504));
 c->r[3] = c->r[28];
 c->r[5] = LD32((c->r[30] + (uint32_t)8508));
 h8016295c(c);
 ST32((c->r[30] + (uint32_t)8512), c->r[3]);
L_801582F0:
 c->r[0] = 0x1u;
 c->r[27] = c->r[27] + (uint32_t)24;
 ST32((c->r[30] + (uint32_t)8516), c->r[0]);
 c->r[26] = c->r[26] + (uint32_t)28;
 c->r[29] = c->r[29] + (uint32_t)1;
L_80158304:
 c->r[0] = LDS16((c->r[31] + (uint32_t)34));
 c->cr[0] = CMPS((int32_t)c->r[29], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_8015824C; }
L_80158310:
	
return;
}
__attribute__((noinline)) void State::crewBind(JKRArchive*a,JKRHeap*h,Panel*pairs,Panel&characters,Panel&plus,Panel&anchors,CharacterSelect3D*preview){
 if(!valid||!preview||!Kart2DCommon::ptr())return;
 struct Set{unsigned start,count;const u64*tags;const char *path;};
 const Set cc[]={{0x136c,2,SceneMenu::mCharCCBckTag,"select_character_cc.bck"},{0x145c,1,nullptr,"select_character_cc.btk"},{0x14d4,4,SceneMenu::mCharCCBrkTag,"select_character_cc.brk"},{0x16b4,6,SceneMenu::mCharCCBpkTag,"select_character_cc.bpk"}};
 const Set solo[]={{0x1984,9,SceneMenu::mChar1BckTag,"select_character1.bck"},{0x19f0,1,nullptr,"select_character1.btk"},{0x19fc,1,nullptr,"select_character1.bpk"},{0x1a08,19,SceneMenu::mChar1PlusBckTag,"select_character_plus1.bck"},{0x1aec,2,SceneMenu::mChar1PlusBrkTag,"select_character_plus1.brk"},{0x1b04,1,nullptr,"select_character_plus1.bpk"}};
 void* clipCC[4],*clip1[6];int k=0;
 for(auto&g:cc){clipCC[k]=clip(a,h,g.path);if(!clipCC[k++])return;
  for(int j=0;j<10;j++)for(unsigned i=0;i<g.count;i++){auto&sc=pairs[j].screen;auto pane=g.tags?sc.search(g.tags[i]):&sc;if(!pane)return;at<J2DPane*>(g.start+(g.count*j+i)*12+4)=pane;}}
 k=0;for(auto&g:solo){clip1[k]=clip(a,h,g.path);auto&sc=k<3?characters.screen:plus.screen;if(!clip1[k++])return;
  for(unsigned i=0;i<g.count;i++){auto pane=g.tags?sc.search(g.tags[i]):&sc;if(!pane)return;at<J2DPane*>(g.start+12*i+4)=pane;}}
 if(!anchors.screen.search(paneTag("SetCha1"))||!anchors.screen.search(paneTag("SetCha2")))return;
 for(unsigned k=0;k<4;k++){auto&g=cc[k];for(unsigned i=0;i<g.count*10;i++){
    auto o=g.start+12*i;at<J2DAnmBase*>(o)=J2DAnmLoaderDataBase::load(clipCC[k]);if(!at<J2DAnmBase*>(o))return;}}
 for(unsigned k=0;k<6;k++){auto&g=solo[k];for(unsigned i=0;i<g.count;i++){
    auto o=g.start+12*i;at<J2DAnmBase*>(o)=J2DAnmLoaderDataBase::load(clip1[k]);if(!at<J2DAnmBase*>(o))return;}}
 // Commit only after all 163 independent controllers exist; a damaged optional
 // archive or allocator refusal must not partially replace a usable fallback.
 for(unsigned j=0;j<10;j++){auto&sc=pairs[j].screen;
    for(auto&g:cc)for(unsigned i=0;i<g.count;i++){auto o=g.start+12*(j*g.count+i);auto an=at<J2DAnmBase*>(o);an->searchUpdateMaterialID(&sc);at<J2DPane*>(o+4)->setAnimation(an);}
    // PAL 80156048..68 hides both transform roots after binding.
    // 801607E4 shows them again when the entrance actually advances.
    for(unsigned i=0;i<2;i++)at<J2DPane*>(0x1370+12*(2*j+i))->hide();
    at<J2DScreen*>(0x1f88+4*j)=&sc;}
 for(unsigned k=0;k<6;k++){auto&g=solo[k];auto&sc=k<3?characters.screen:plus.screen;
   for(unsigned i=0;i<g.count;i++){auto o=g.start+12*i;auto an=at<J2DAnmBase*>(o);an->searchUpdateMaterialID(&sc);at<J2DPane*>(o+4)->setAnimation(an);}}
 // PAL 80156290..B0 hides all nine solo transform panes after binding.
 for(unsigned i=0;i<solo[0].count;i++)at<J2DPane*>(solo[0].start+12*i+4)->hide();
 at<J2DScreen*>(0x1f74)=&anchors.screen;at<J2DScreen*>(0x2000)=&characters.screen;at<J2DScreen*>(0x2004)=&plus.screen;at<CharacterSelect3D*>(0x2014)=preview;
}
bool State::crewReady(){return at<CharacterSelect3D*>(0x2014)!=nullptr;}
void State::crewReset(){
 // Retail reset also hides four 2P co-op layout panes; those resources are not
 // loaded for solo. Point those four unobserved writes at a safe private byte.
 unsigned char scratch[0x100]={};const u16 discard[]={0x4f0,0x4fc,0x580,0x610};for(unsigned o:discard)at<void*>(o)=scratch;
 run(h801573fc);for(unsigned o:discard)at<void*>(o)=nullptr;
}
void State::crewAnimate(){
 // PAL 80159184 tests the resulting state. The random selector below
 // still has to update visibility outside of character selection.
 int phase=at<int>(0x20e0);
 if(phase>=12&&phase<=14){
 auto loop=[&](unsigned o,float max){auto&f=at<float>(o);if(++f>=max)f=0;};
 auto submit=[&](unsigned o,int n){for(int j=0;j<n;j++,o+=12)at<J2DAnmBase*>(o)->setFrame(at<float>(o+8));};
 for(unsigned j=0;j<10;j++){loop(0x1464+j*12,120);submit(0x136c+j*24,2);submit(0x145c+j*12,1);submit(0x14d4+j*48,4);submit(0x16b4+j*72,6);at<J2DScreen*>(0x1f88+j*4)->animation();}
 loop(0x19c8,30);loop(0x19d4,30);loop(0x19f8,120);loop(0x1a04,120);
 submit(0x1984,9);submit(0x19f0,1);submit(0x19fc,1);at<J2DScreen*>(0x2000)->animation();
 submit(0x1a08,19);submit(0x1aec,2);submit(0x1b04,1);at<J2DScreen*>(0x2004)->animation();
 }
 HCtx c{};alignas(8) char stack[512];c.state=this;c.r[3]=hp(fields);c.r[1]=hp(stack+480);h801625d0(&c);auto random=at<J2DPane*>(0x19e8);
 if(c.r[3]&255)random->show();else random->hide();
}
__attribute__((noinline)) int State::crewTick(){
 auto phase=at<int>(0x20e0);
 switch(phase){case 12:
  run(h80160788);
  // Headline/name overlay is refreshed even on the final entrance tick before drawing.
  for(unsigned i=0;i<19;i++)at<float>(0x1a10+12*i)=0;
  for(unsigned i=0;i<2;i++)at<float>(0x1af4+12*i)=0;
  at<float>(0x1b0c)=0;for(unsigned i=0;i<4;i++)at<J2DPane*>(0x1a0c+i*12)->hide();break;
 case 13:run(h801611b0);run(h801639bc);break;case 14:run(h80161628);break;
 default:return phase;}
 return at<int>(0x20e0);
}

void State::crewReturn(int prior){
 if(!crewReady())return;
 if(prior==3&&at<int>(0x20e4)==14){
   for(unsigned i=0;i<4;i++){auto&x=at<int>(0x2144+28*i);if(x==2)x=1;}
   at<int>(0x20e0)=12;at<int>(0x20ec)=0;return;
 }
 HCtx c{};alignas(8) char stk[512];c.state=this;c.r[1]=hp(stk+480);c.r[3]=hp(fields);c.r[4]=prior;h80157c08(&c);
}

