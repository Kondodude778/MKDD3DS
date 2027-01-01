namespace ddselect { using uint32_t=u32;using uint64_t=u64;using uint8_t=u8;using uint16_t=u16;using int32_t=s32;using int16_t=s16;using uintptr_t=u32;
struct State;struct HCtx { State *state; uint32_t r[32],lr,ctr,xer_ca;unsigned char cr[8];union {double d;uint64_t u;} f[32];double ps1[32];};
template<class T> static inline uint32_t hp(const T*p){return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));}
template<class T> static inline T hld(uint32_t p){T v;__builtin_memcpy(&v,(const void*)p,sizeof(T));return v;}
template<class T> static inline void hst(uint32_t p,T v){__builtin_memcpy((void*)p,&v,sizeof(T));}
#define LD8(x) hld<uint8_t>(x)
#define LD16(x) hld<uint16_t>(x)
#define LDS16(x) hld<int16_t>(x)
#define LD32(x) hld<uint32_t>(x)
#define LD64(x) (uint64_t(LD32(x))<<32|LD32((x)+4))
#define LDF32(x) hld<float>(x)
#define ST8(x,v) hst<uint8_t>(x,v)
#define ST16(x,v) hst<uint16_t>(x,v)
#define ST32(x,v) hst<uint32_t>(x,v)
#define ST64(x,v) do{uint64_t q=(v);ST32(x,q>>32);ST32((x)+4,q);}while(0)
#define STF32(x,v) hst<float>(x,v)
#define SET_CR0(x) (c->cr[0]=CMPS(x,0))
#define ROTL(x,n) (uint32_t((x)<<((n)&31))|uint32_t((x)>>((32-(n))&31)))
#define CMPU(a,b) (uint32_t(a)<uint32_t(b)?8:(uint32_t(a)>uint32_t(b)?4:2))
#define CMPS(a,b) (int32_t(a)<int32_t(b)?8:(int32_t(a)>int32_t(b)?4:2))
#define FCMP(a,b) ((a)<(b)?8:((a)>(b)?4:((a)==(b)?2:1)))
#define CRB(n) ((c->cr[(n)/4]>>(3-((n)&3)))&1)
#define SET_CRB(n,b) do{unsigned char mask=1u<<(3-((n)&3)); c->cr[(n)/4]=(c->cr[(n)/4]&~mask)|((b)?mask:0);}while(0)
static inline uint32_t hcr(HCtx*c){uint32_t x=0;for(auto i:c->cr)x=(x<<4)|i;return x;}
#define GET_CR() hcr(c)

// Layout shared by the twelve fixed retail frontend procedures. Layout references are
// confined to this heap object; resource, card, audio and draw calls use native interfaces.
struct State{
 alignas(8) unsigned char fields[0x22c0]{};
 MenuTitleLine *heading=nullptr; NameEntryHelper *edit=nullptr;
 Panel *mode=nullptr,*count=nullptr; J2DScreen stock; bool valid=false;alignas(8) unsigned char noEdit[0x1c]{};
 template<typename T> T& at(unsigned o){return *reinterpret_cast<T*>(fields+o);}
 using Fn=void(*)(HCtx*); void run(Fn f){HCtx c{};alignas(8) char stk[1536];c.state=this;c.r[1]=hp(stk+sizeof(stk)-32);c.r[3]=hp(fields);f(&c);}
 void init(JKRArchive*,JKRHeap*,Panel&,Panel&,MenuTitleLine*);
 void crewBind(JKRArchive*,JKRHeap*,Panel*,Panel&,Panel&,Panel&,CharacterSelect3D*);bool crewReady();void crewReset();void crewAnimate();int crewTick();void crewReturn(int);
 int tick();void animate();void reset(int,int,int);void setResourceState();
 // Presentation only. The two-entry single-player code still selects the GP
 // engine picker for Solo VS. Never advance the GP and VS bars together.
 struct Solo167 {
   int battleBar=9,battleWord=14,battleStar=10,balloons=10;
   void joinBattle270(State &s) const {
     if(!arenaSelected || balloons>=20 || s.at<int>(0x20f4)!=0)return;
     const int phase=s.at<int>(0x20e0);
     if(phase<6 || phase>8)return;
     // Blend the original overlapping local transforms before depth sorting.
     // Both ends have zero blend velocity. Do not blend the parent slide.
     const float t=balloons/19.f;
     const float weight=(1.f-t)*(1.f-t)*(1.f+2.f*t);
     for(int i=54;i<=56;++i){
       const unsigned slot=0xc0c+12*i;
       auto pane=s.at<J2DPane*>(slot+4);
       auto track=static_cast<J2DAnmTransform*>(s.at<J2DAnmBase*>(slot));
       if(!pane || !track || pane->mAnimPaneIndex==0xffff)continue;
       J3DTransformInfo tail;
       track->setFrame(float(240+balloons));
       track->getTransform(pane->mAnimPaneIndex,&tail);
       track->setFrame(float(balloons));
       auto mix=[weight](float a,float b){return a+(b-a)*weight;};
       pane->setOffset(mix(pane->getTranslateX(),tail.mTranslation.x),
                       mix(pane->getTranslateY(),tail.mTranslation.z));
       pane->updateScale(mix(pane->getScaleX(),tail.mScale.x),
                         mix(pane->getScaleY(),tail.mScale.z));
     }
   }
   int gpBar,vsBar,gpWord,vsWord,gpStar,vsStar,vsBall,vsTex;
   void sample(State &s){
     const int phase=s.at<int>(0x20e0);
     if(phase<6||phase>8||s.at<int>(0x20f4)!=0)return;
     const bool vs=ddSoloVS163,gp=!vs&&!arenaSelected&&s.at<int>(0x2100)==0;
     if(phase==6){
       battleBar=arenaSelected?17:9;battleWord=arenaSelected?19:14;battleStar=balloons=10;gpBar=gp?17:9;vsBar=vs?17:9;gpWord=gp?19:14;vsWord=vs?19:14;
       gpStar=vsStar=vsBall=10;vsTex=0;
     }else if(phase==7){
       auto move=[](int &n,bool on,int lo,int hi){if(on){if(n<hi)++n;}else if(n>lo)--n;};
       auto loop=[](int &n,bool on,int end){if(!on||++n>=end)n=10;};
       // PAL 8015EE30..8015F25C. The cursor, word and star have
       // independent authored clocks. The four panes scroll on a BTK.
       move(battleBar,arenaSelected,9,17);move(battleWord,arenaSelected,14,19);
       loop(battleStar,arenaSelected,70);
       // One revolution is 240 ticks. The remaining 20 frames overlap
       // its beginning and must not run as an extra arc.
       if(!arenaSelected||++balloons>=240)balloons=0;
       move(gpBar,gp,9,17);move(vsBar,vs,9,17);
       move(gpWord,gp,14,19);move(vsWord,vs,14,19);
       loop(gpStar,gp,70);loop(vsStar,vs,70);loop(vsBall,vs,60);
       if(!vs||++vsTex>=180)vsTex=0;
     }
     auto frame=[&](int base,int index,int f){s.at<J2DAnmBase*>(base+12*index)->setFrame(f);};
     auto bck=[&](int i,int f){frame(0xc0c,i,f);};
     auto brk=[&](int i,int f){frame(0x10c8,i,f);};
     bck(2,battleBar);bck(59,battleWord);bck(60,battleStar);
     for(int i=53;i<=56;i++)bck(i,balloons);
     brk(1,arenaSelected);brk(22,arenaSelected);brk(25,arenaSelected);brk(26,arenaSelected);
     bck(34,gpBar);bck(3,vsBar);
     bck(44,gpWord);bck(57,vsWord);bck(45,gpStar);bck(58,vsStar);
     bck(50,vsBall);bck(51,vsBall);
     for(int i=19;i<=22;++i)frame(0xf90,i,vsTex);
     brk(16,gp);brk(17,gp);brk(20,gp);
     brk(23,vs);brk(24,vs);brk(2,vs);
   }
 } solo167{9,14,10,10,9,9,14,14,10,10,10,0};
};
static inline void change(HCtx*c){auto p=(J2DPicture*)c->r[3];p->changeTexture((const char*)c->r[4],u8(c->r[5]));}
static inline void h80028d84(HCtx*c){c->r[3]=((J2DPane*)c->r[3])->appendChild((J2DPane*)c->r[4]);}
static inline void h801e0198(HCtx*c){if(c->state->edit)((NameEntryHelper*)c->r[3])->init((char*)c->r[4]);}
static inline void h801e01f4(HCtx*c){if(c->state->edit)((NameEntryHelper*)c->r[3])->startEdit();}
static inline void h801e73a0(HCtx*c){if(c->state->heading)c->state->heading->drop(MenuTitleLine::Title(c->r[4]));}
static inline void h801e7480(HCtx*c){if(c->state->heading)c->state->heading->lift();}
static inline void h80115ea4(HCtx*c){menuCue(c->r[4]);}
static inline void h80106d58(HCtx*c){c->r[3]=strncmp((char*)c->r[3],(char*)c->r[4],c->r[5]);}
static inline void h801dbd2c(HCtx*c){gSystemRecord.setDefaultName((char*)c->r[4]);}
static inline void h801d3704(HCtx*c){if(CardAgent::getPrintMemoryCard())CardAgent::ask(CardAgent::Command(c->r[3]),c->r[4]);}

static void h8015c678(HCtx*c);
static void h8015d644(HCtx*c);
static void h8015f330(HCtx*c);
static void h80159998(HCtx*c);
static void h80159a94(HCtx*c);
static void h80159ad4(HCtx*c);
static void h80159b78(HCtx*c);
static void h80159c1c(HCtx*c);
static void h80159c5c(HCtx*c);
static void h80159ddc(HCtx*c);
static void h8015a15c(HCtx*c);
static void h8015a9dc(HCtx*c);
static void h8015c678(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 15);
 if ((!CRB(0))) { goto L_8015D4EC; }
 c->r[3]=hp(c->state->heading);
 c->r[4] = 0x2u;
 h801e73a0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)424));
 c->r[5] = 0x1u;
 c->r[4] = 0x43300000u;
 c->f[3].d=0x1.0000080000000p+52;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015C818; }
 if ((!CRB(0))) { goto L_8015C6F0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015C6F8; }
 goto L_8015C880;
L_8015C6F0:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015C880; }
L_8015C6F8:
 c->r[3] = LD32((c->r[31] + (uint32_t)3484));
 c->r[5] = 0x1u;
 c->r[4] = 0x43300000u;
 c->f[4].d=0x1.0000080000000p+52;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[3].d=0x1.0000000000000p+2;
 c->r[3] = LD32((c->r[31] + (uint32_t)3820));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->f[0].d=0x0.0p+0;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3496));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3508));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3488); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3824); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4544); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015C880; }
 if ((!CRB(0))) { goto L_8015C770; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015C77C; }
 goto L_8015C880;
L_8015C770:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015C880; }
 goto L_8015C7D4;
L_8015C77C:
 c->r[3] = LD32((c->r[31] + (uint32_t)3520));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->f[1].d=0x1.f400000000000p+7;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[0].d=0x1.4000000000000p+4;
 c->r[3] = LD32((c->r[31] + (uint32_t)3532));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3544));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3928));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[2].u = LD64(ea); }
 { double v = (double)(float)(c->f[2].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3524); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3536); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3548); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3932); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3980); STF32(ea, c->f[0].d); }
 goto L_8015C880;
L_8015C7D4:
 c->r[3] = LD32((c->r[31] + (uint32_t)3664));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->f[0].d=0x1.f400000000000p+7;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3676));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3712));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3668); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3680); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3716); STF32(ea, c->f[0].d); }
 goto L_8015C880;
L_8015C818:
 c->r[3] = LD32((c->r[31] + (uint32_t)3088));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->f[1].d=0x1.f400000000000p+7;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[0].d=0x1.0000000000000p+2;
 c->r[3] = LD32((c->r[31] + (uint32_t)3316));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3400));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3100));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3112));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3124));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[2].u = LD64(ea); }
 { double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3092); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3140); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3152); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3188); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3320); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3404); STF32(ea, c->f[0].d); }
L_8015C880:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015C998; }
 if ((!CRB(0))) { goto L_8015C89C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015C8A8; }
 goto L_8015CC3C;
L_8015C89C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015CC3C; }
 goto L_8015CB44;
L_8015C8A8:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015C918; }
 if ((!CRB(0))) { goto L_8015C8C4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015C8CC; }
 goto L_8015C960;
L_8015C8C4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015C960; }
L_8015C8CC:
 c->r[0] = 0x0u;
 c->f[1].d=0x1.1000000000000p+4;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3512); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3620); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3644); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4496); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4508); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4520); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4532); STF32(ea, c->f[0].d); }
 goto L_8015C960;
L_8015C918:
 c->r[0] = 0x2u;
 c->f[1].d=0x1.2000000000000p+3;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.1000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3512); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3620); STF32(ea, c->f[1].d); }
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3644); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4496); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4508); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4520); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4532); STF32(ea, c->f[0].d); }
L_8015C960:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3632); STF32(ea, c->f[2].d); }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3656); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3560); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3572); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3584); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3596); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3608); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4160); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4172); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4724); STF32(ea, c->f[2].d); }
 goto L_8015CC3C;
L_8015C998:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015C9C4; }
 if ((!CRB(0))) { goto L_8015C9B8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015C9C4; }
 if ((!CRB(0))) { goto L_8015CA28; }
 goto L_8015CAEC;
L_8015C9B8:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015CAEC; }
 goto L_8015CA8C;
L_8015C9C4:
 c->r[0] = 0x0u;
 c->f[0].d=0x1.1000000000000p+4;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[1].d=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3104); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3116); STF32(ea, c->f[1].d); }
 c->f[2].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3128); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3248); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3272); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3296); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4304); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4316); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4328); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4376); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4388); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4400); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4412); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4340); STF32(ea, c->f[0].d); }
 goto L_8015CAEC;
L_8015CA28:
 c->r[0] = 0x1u;
 c->f[1].d=0x1.2000000000000p+3;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.1000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3104); STF32(ea, c->f[1].d); }
 c->f[3].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3116); STF32(ea, c->f[0].d); }
 c->f[2].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3128); STF32(ea, c->f[1].d); }
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3248); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3272); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3296); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4304); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4316); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4328); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4376); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4388); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4400); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4412); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4340); STF32(ea, c->f[1].d); }
 goto L_8015CAEC;
L_8015CA8C:
 c->r[0] = 0x3u;
 c->f[1].d=0x1.2000000000000p+3;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.1000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3104); STF32(ea, c->f[1].d); }
 c->f[3].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3116); STF32(ea, c->f[1].d); }
 c->f[2].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3128); STF32(ea, c->f[0].d); }
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3248); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3272); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3296); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4304); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4316); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4328); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4376); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4388); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4400); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4412); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4340); STF32(ea, c->f[0].d); }
L_8015CAEC:
 c->f[1].d=0x1.4000000000000p+3;
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3164); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3176); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3212); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3224); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3236); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3260); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3284); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3308); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4028); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4040); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4052); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4064); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4076); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4088); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4100); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4112); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4124); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4136); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4148); STF32(ea, c->f[0].d); }
 goto L_8015CC3C;
L_8015CB44:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_8015CBB0; }
 if ((!CRB(0))) { goto L_8015CBFC; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015CB60; }
 goto L_8015CBFC;
L_8015CB60:
 c->r[0] = 0x1u;
 c->f[1].d=0x1.1000000000000p+4;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3512); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3776); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3800); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4580); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4592); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4604); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4616); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4568); STF32(ea, c->f[0].d); }
 goto L_8015CBFC;
L_8015CBB0:
 c->r[0] = 0x3u;
 c->f[1].d=0x1.2000000000000p+3;
 ST32((c->r[31] + (uint32_t)8448), c->r[0]);
 c->f[0].d=0x1.1000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)3512); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)3776); STF32(ea, c->f[1].d); }
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3800); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4580); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4592); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4604); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4616); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4568); STF32(ea, c->f[0].d); }
L_8015CBFC:
 c->f[1].d=0x1.4000000000000p+3;
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)3788); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3692); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3704); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3812); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3740); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3752); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)3764); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4220); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4232); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4244); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4256); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4268); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4280); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4208); STF32(ea, c->f[0].d); }
L_8015CC3C:
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015CECC; }
 if ((!CRB(0))) { goto L_8015CC5C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015CC68; }
 if ((!CRB(0))) { goto L_8015CD14; }
 goto L_8015D484;
L_8015CC5C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015D484; }
 goto L_8015D0F4;
L_8015CC68:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x43300000u;
 c->r[5] = 0x1u;
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015CD14:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015CE14; }
 if ((!CRB(0))) { goto L_8015D484; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015CD30; }
 goto L_8015D484;
L_8015CD30:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x43300000u;
 c->r[5] = 0x1u;
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015CE14:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x43300000u;
 c->r[5] = 0x1u;
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015CECC:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015D004; }
 if ((!CRB(0))) { goto L_8015D484; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015CEE8; }
 goto L_8015D484;
L_8015CEE8:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x43300000u;
 c->r[5] = 0x1u;
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015D004:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x43300000u;
 c->r[5] = 0x1u;
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[5]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)788); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015D0F4:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015D26C; }
 if ((!CRB(0))) { goto L_8015D110; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015D11C; }
 goto L_8015D484;
L_8015D110:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8015D484; }
 goto L_8015D364;
L_8015D11C:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x43300000u;
 c->r[4] = 0x1u;
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 c->f[1].d=0x1.0000080000000p+52;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST32((c->r[1] + (uint32_t)56), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST32((c->r[1] + (uint32_t)64), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015D26C:
 c->r[3] = LD32((c->r[31] + (uint32_t)484));
 c->r[0] = 0x43300000u;
 c->r[4] = 0x1u;
 ST32((c->r[1] + (uint32_t)64), c->r[0]);
 c->f[1].d=0x1.0000080000000p+52;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)580));
 ST32((c->r[1] + (uint32_t)56), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)592));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)700));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)712));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)736));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)808));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)704); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)728); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)812); STF32(ea, c->f[0].d); }
 goto L_8015D484;
L_8015D364:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x43300000u;
 c->r[4] = 0x1u;
 ST32((c->r[1] + (uint32_t)64), c->r[0]);
 c->f[1].d=0x1.0000080000000p+52;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST32((c->r[1] + (uint32_t)56), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)788); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)800); STF32(ea, c->f[0].d); }
L_8015D484:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015D4C4; }
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_8015D4C4; }
 c->r[3] = LD32((c->r[31] + (uint32_t)3544));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)4552));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_8015D630;
L_8015D4C4:
 c->r[3] = LD32((c->r[31] + (uint32_t)3544));
 c->r[0] = 0x1u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)4552));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_8015D630;
L_8015D4EC:
 c->r[5] = LD32((c->r[31] + (uint32_t)8416));
 c->r[3] = 0x7u;
 c->r[0] = 0x0u;
 c->r[4] = c->r[31] + (uint32_t)8888;
 ST32((c->r[31] + (uint32_t)8420), c->r[5]);
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
 ST8((c->r[31] + (uint32_t)8456), c->r[0]);
 ST8((c->r[31] + (uint32_t)8457), c->r[0]);
 ST8((c->r[31] + (uint32_t)8458), c->r[0]);
 ST32((c->r[31] + (uint32_t)8460), c->r[0]);
 ST32((c->r[31] + (uint32_t)8464), c->r[0]);
 ST32((c->r[31] + (uint32_t)8468), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)8884));
 h801e0198(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3328));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerPicName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3412));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerPicName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3904));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerPicName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3388));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerMojiName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3424));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerMojiName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)3916));
 
 c->r[0] = LD32((c->r[31] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerMojiName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
L_8015D630:
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h8015d644(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 
 c->r[30]=hp(&gSystemRecord);
 
 c->r[4] = c->r[30] + (uint32_t)11;
 c->r[0] = LD8((c->r[29] + (uint32_t)8458));
 c->r[31]=hp(&gSequenceInfo);
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D6FC; }
 c->r[0]=CardAgent::getState();
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[3]=hp(CardAgent::getPrintMemoryCard());
 c->r[0] = LD8((c->r[3] + (uint32_t)13));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015D6A4; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
L_8015D6A4:
 c->r[7]=hp(CardAgent::getPrintMemoryCard());
 c->r[6] = 0x0u;
 c->r[5] = 0xCu;
 c->r[0] = 0x8u;
 ST8((c->r[7] + (uint32_t)12), c->r[6]);
 c->r[4] = 0x7u;
 
 ST8((c->r[7] + (uint32_t)13), c->r[6]);
 ST8((c->r[7] + (uint32_t)14), c->r[6]);
 ST32((c->r[29] + (uint32_t)8424), c->r[5]);
 ST32((c->r[29] + (uint32_t)8416), c->r[0]);
 ST32((c->r[29] + (uint32_t)8420), c->r[4]);
 ST32((c->r[29] + (uint32_t)8428), c->r[6]);
 c->r[0]=gSystemRecord.mOptions;
 c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[3] = 0xFu;
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8424), c->r[3]);
 ST32((c->r[29] + (uint32_t)8432), c->r[4]);
 ST8((c->r[31] + (uint32_t)52), c->r[0]);
 goto L_8015DE0C;
L_8015D6FC:
 c->r[0] = LD32((c->r[29] + (uint32_t)8460));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8464));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8468));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[5] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[5], 3);
 if ((!CRB(2))) { goto L_8015D778; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D778; }
 c->r[0] = 0x9u;
 c->r[5] = 0x0u;
 ST32((c->r[29] + (uint32_t)8424), c->r[0]);
 c->r[3] = 0x8u;
 c->r[4] = 0x7u;
 c->r[0] = 0x4u;
 ST32((c->r[29] + (uint32_t)8416), c->r[3]);
 c->r[3] = c->r[5];
 ST32((c->r[29] + (uint32_t)8420), c->r[4]);
 ST32((c->r[29] + (uint32_t)8428), c->r[5]);
 c->ctr = c->r[0];
L_8015D764:
 { uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[4] = r; }
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[4] + (uint32_t)128), c->r[5]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_8015D764; }
 goto L_8015DE0C;
L_8015D778:
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[0] = LD32((c->r[3] + (uint32_t)20));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 
 c->r[6]=hp(&gGamePad1P);
 c->r[3] = LD32((c->r[6] + (uint32_t)28));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015D964; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D944; }
 c->cr[0] = CMPS((int32_t)c->r[5], 2);
 if ((!CRB(2))) { goto L_8015D878; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D858; }
 c->r[3] = c->r[29] + (uint32_t)8888;
 c->r[5] = 0x4u;
 h80106d58(c);
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(2))) { goto L_8015D800; }
 if(!CardAgent::getPrintMemoryCard())goto L_8015DE0C;
 
 c->r[4] = c->r[29] + (uint32_t)8888;
 c->r[3]=hp(&gSystemRecord);
 h801dbd2c(c);
 c->r[3] = 0x3u;
 c->r[4] = 0x0u;
 h801d3704(c);
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8458), c->r[0]);
 goto L_8015DE0C;
L_8015D800:
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
 c->r[0] = 0xCu;
 c->r[5] = 0x8u;
 ST32((c->r[29] + (uint32_t)8424), c->r[0]);
 c->r[4] = 0x7u;
 c->r[0] = 0x0u;
 
 ST32((c->r[29] + (uint32_t)8416), c->r[5]);
 ST32((c->r[29] + (uint32_t)8420), c->r[4]);
 ST32((c->r[29] + (uint32_t)8428), c->r[0]);
 c->r[0]=gSystemRecord.mOptions;
 c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[3] = 0xFu;
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8424), c->r[3]);
 ST32((c->r[29] + (uint32_t)8432), c->r[4]);
 ST8((c->r[31] + (uint32_t)52), c->r[0]);
 goto L_8015DE0C;
L_8015D858:
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8457), c->r[0]);
 ST32((c->r[29] + (uint32_t)8464), c->r[0]);
 goto L_8015DE0C;
L_8015D878:
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
 c->r[0] = 0xCu;
 c->r[3] = 0x8u;
 ST32((c->r[29] + (uint32_t)8424), c->r[0]);
 c->r[0] = 0x7u;
 c->r[7] = 0x0u;
 ST32((c->r[29] + (uint32_t)8416), c->r[3]);
 ST32((c->r[29] + (uint32_t)8420), c->r[0]);
 ST32((c->r[29] + (uint32_t)8428), c->r[7]);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015D8C4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_8015D8D0; }
 goto L_8015DE0C;
L_8015D8C4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015D914;
L_8015D8D0:
 
 c->r[8] = c->r[7];
 c->r[6]=hp(&gSequenceInfo);
 c->r[3] = 0x0u;
 c->r[0] = 0x4u;
L_8015D8E4:
 { uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[9] = r; }
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_8015D8F0:
 c->r[5] = c->r[4] + (uint32_t)64;
 c->r[4] = c->r[4] + (uint32_t)4;
 ST32((c->r[9] + c->r[5]), c->r[7]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_8015D8F0; }
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)16;
 c->cr[0] = CMPS((int32_t)c->r[8], 4);
 if ((CRB(0))) {  goto L_8015D8E4; }
 goto L_8015DE0C;
L_8015D914:
 c->r[4] = 0x9u;
 
 c->r[0] = 0x4u;
 ST32((c->r[29] + (uint32_t)8424), c->r[4]);
 c->r[5]=hp(&gSequenceInfo);
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_8015D930:
 { uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[4] = r; }
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[4] + (uint32_t)128), c->r[7]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_8015D930; }
 goto L_8015DE0C;
L_8015D944:
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8456), c->r[0]);
 ST32((c->r[29] + (uint32_t)8460), c->r[0]);
 goto L_8015DE0C;
L_8015D964:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015DA14; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)5;
 h80115ea4(c);
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D9C4; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015D9B0; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 h801e01f4(c);
 c->r[3] = 0x0u;
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8457), c->r[3]);
 ST32((c->r[29] + (uint32_t)8464), c->r[0]);
 goto L_8015DE0C;
L_8015D9B0:
 c->r[3] = 0x0u;
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8456), c->r[3]);
 ST32((c->r[29] + (uint32_t)8460), c->r[0]);
 goto L_8015DE0C;
L_8015D9C4:
 c->r[0] = LD32((c->r[29] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_8015D9F0; }
 c->r[4] = 0x0u;
 c->r[3] = 0x8u;
 ST32((c->r[29] + (uint32_t)8424), c->r[4]);
 c->r[0] = 0x7u;
 ST32((c->r[29] + (uint32_t)8416), c->r[3]);
 ST32((c->r[29] + (uint32_t)8420), c->r[0]);
 ST32((c->r[29] + (uint32_t)8428), c->r[4]);
 goto L_8015DE0C;
L_8015D9F0:
 c->r[0] = 0x3u;
 c->r[4] = 0x8u;
 ST32((c->r[29] + (uint32_t)8424), c->r[0]);
 c->r[3] = 0x7u;
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8416), c->r[4]);
 ST32((c->r[29] + (uint32_t)8420), c->r[3]);
 ST32((c->r[29] + (uint32_t)8428), c->r[0]);
 goto L_8015DE0C;
L_8015DA14:
 c->r[3] = LD32((c->r[6] + (uint32_t)48));
 c->r[0] = c->r[3] & 0x8000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015DB60; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DB60; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015DAB8; }
 if ((!CRB(0))) { goto L_8015DA48; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015DA54; }
 goto L_8015DE0C;
L_8015DA48:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DB14;
L_8015DA54:
 c->r[0] = LD32((c->r[29] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_8015DA6C; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DA6C:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 if(!LD32(c->r[29]+8436)){
    int sel=arenaSelected?3:ddSoloVS163?2:(LD32(c->r[29]+8448)==2);
    sel=(sel+3)%4;
    arenaSelected=sel==3;ddSoloVS163=sel==2;
    ST32(c->r[29]+8448,sel==1?2:0);
    goto L_8015DE0C;
 }
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DA94; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015DAA0; }
 goto L_8015DE0C;
L_8015DA94:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DAAC;
L_8015DAA0:
 c->r[0] = 0x2u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DAAC:
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DAB8:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DAE4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015DAF0; }
 if ((!CRB(0))) { goto L_8015DAFC; }
 goto L_8015DE0C;
L_8015DAE4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DB08;
L_8015DAF0:
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DAFC:
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DB08:
 c->r[0] = 0x1u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DB14:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DB3C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_8015DB48; }
 goto L_8015DE0C;
L_8015DB3C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DB54;
L_8015DB48:
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DB54:
 c->r[0] = 0x1u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DB60:
 c->r[0] = c->r[3] & 0x4000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015DCA8; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DCA8; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015DC00; }
 if ((!CRB(0))) { goto L_8015DB90; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015DB9C; }
 goto L_8015DE0C;
L_8015DB90:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DC5C;
L_8015DB9C:
 c->r[0] = LD32((c->r[29] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_8015DBB4; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DBB4:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 if(!LD32(c->r[29]+8436)){
    int sel=arenaSelected?3:ddSoloVS163?2:(LD32(c->r[29]+8448)==2);
    sel=(sel+1)%4;
    arenaSelected=sel==3;ddSoloVS163=sel==2;
    ST32(c->r[29]+8448,sel==1?2:0);
    goto L_8015DE0C;
 }
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DBDC; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015DBE8; }
 goto L_8015DE0C;
L_8015DBDC:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DBF4;
L_8015DBE8:
 c->r[0] = 0x2u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DBF4:
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DC00:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DC2C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015DC38; }
 if ((!CRB(0))) { goto L_8015DC44; }
 goto L_8015DE0C;
L_8015DC2C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DC50;
L_8015DC38:
 c->r[0] = 0x1u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DC44:
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DC50:
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DC5C:
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 if ((!CRB(0))) { goto L_8015DC84; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_8015DC90; }
 goto L_8015DE0C;
L_8015DC84:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015DE0C; }
 goto L_8015DC9C;
L_8015DC90:
 c->r[0] = 0x3u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DC9C:
 c->r[0] = 0x1u;
 ST32((c->r[29] + (uint32_t)8448), c->r[0]);
 goto L_8015DE0C;
L_8015DCA8:
 c->r[0] = c->r[3] & 0x1000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015DD5C; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DD5C; }
 c->f[1].d=0x1.5000000000000p+4;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3332); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3416); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3908); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3392); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3428); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3920); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3368); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4424); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3440); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4448); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3860); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4628); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)12;
 h80115ea4(c);
 c->r[3] = LD32((c->r[29] + (uint32_t)8452));
 c->r[3] = c->r[3] + (uint32_t)3;
 c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
 c->r[3] = ROTL(c->r[3], 1) & 0x1u;
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
 ST32((c->r[29] + (uint32_t)8452), c->r[0]);
 c->r[0] = LD16((c->r[30] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8452));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = 0x2u;
 ST32((c->r[29] + (uint32_t)8452), c->r[0]);
 goto L_8015DE0C;
L_8015DD5C:
 c->r[0] = c->r[3] & 0x2000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->f[1].d=0x1.5000000000000p+4;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3332); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3416); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3908); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3392); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3428); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3920); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3380); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4436); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3452); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4460); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3872); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4640); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_8015DE0C; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)12;
 h80115ea4(c);
 c->r[3] = LD32((c->r[29] + (uint32_t)8452));
 c->r[3] = c->r[3] + (uint32_t)1;
 c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
 c->r[3] = ROTL(c->r[3], 1) & 0x1u;
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
 ST32((c->r[29] + (uint32_t)8452), c->r[0]);
 c->r[0] = LD16((c->r[30] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = LD32((c->r[29] + (uint32_t)8452));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_8015DE0C; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8452), c->r[0]);
L_8015DE0C:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DE70; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DE70; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DE70; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[0] = LD32((c->r[3] + (uint32_t)20));
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((CRB(2))) { goto L_8015DE60; }
 if ((!CRB(0))) { goto L_8015DE70; }
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8015DE50; }
 goto L_8015DE70;
L_8015DE50:
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8457), c->r[0]);
 ST32((c->r[29] + (uint32_t)8464), c->r[0]);
 goto L_8015DE70;
L_8015DE60:
 c->r[3] = 0x0u;
 c->r[0] = 0x1u;
 ST8((c->r[29] + (uint32_t)8456), c->r[3]);
 ST32((c->r[29] + (uint32_t)8460), c->r[0]);
L_8015DE70:
 c->r[3] = LD32((c->r[29] + (uint32_t)8460));
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(2))) { goto L_8015DEFC; }
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], 15);
 ST32((c->r[29] + (uint32_t)8460), c->r[0]);
 if ((!CRB(1))) { goto L_8015DEFC; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8460), c->r[0]);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DECC; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DECC; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DECC; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[0] = LD32((c->r[3] + (uint32_t)20));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DECC; }
 h801e01f4(c);
L_8015DECC:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DEFC; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DEFC; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DEFC; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[4] = c->r[29] + (uint32_t)8888;
 h801e0198(c);
L_8015DEFC:
 c->r[3] = LD32((c->r[29] + (uint32_t)8464));
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(2))) { goto L_8015DF88; }
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], 10);
 ST32((c->r[29] + (uint32_t)8464), c->r[0]);
 if ((!CRB(1))) { goto L_8015DF88; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8464), c->r[0]);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DF58; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DF58; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DF58; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[0] = LD32((c->r[3] + (uint32_t)20));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DF58; }
 h801e01f4(c);
L_8015DF58:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DF88; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DF88; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DF88; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[4] = c->r[29] + (uint32_t)8888;
 h801e0198(c);
L_8015DF88:
 c->r[3] = LD32((c->r[29] + (uint32_t)8468));
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(2))) { goto L_8015E014; }
 c->r[0] = c->r[3] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[0], 10);
 ST32((c->r[29] + (uint32_t)8468), c->r[0]);
 if ((!CRB(1))) { goto L_8015E014; }
 c->r[0] = 0x0u;
 ST32((c->r[29] + (uint32_t)8468), c->r[0]);
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015DFE4; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015DFE4; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015DFE4; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[0] = LD32((c->r[3] + (uint32_t)20));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015DFE4; }
 h801e01f4(c);
L_8015DFE4:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((!CRB(2))) { goto L_8015E014; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015E014; }
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_8015E014; }
 c->r[3] = LD32((c->r[29] + (uint32_t)8884));
 c->r[4] = c->r[29] + (uint32_t)8888;
 h801e0198(c);
L_8015E014:
 c->r[0] = LD32((c->r[29] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015E530; }
 if ((!CRB(0))) { goto L_8015E030; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015E03C; }
 goto L_8015F31C;
L_8015E030:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015F31C; }
 goto L_8015EE08;
L_8015E03C:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015E49C; }
 if ((!CRB(0))) { goto L_8015E058; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015E064; }
 goto L_8015E49C;
L_8015E058:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_8015E49C; }
 goto L_8015E218;
L_8015E064:
 { uint32_t ea = (c->r[29] + (uint32_t)3500); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E084; }
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[0].d); }
L_8015E084:
 { uint32_t ea = (c->r[29] + (uint32_t)3512); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.4000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E0A4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[0].d); }
L_8015E0A4:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E0D4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E0F4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
 goto L_8015E0F4;
L_8015E0D4:
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E0F4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
L_8015E0F4:
 { uint32_t ea = (c->r[29] + (uint32_t)3932); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E114; }
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[0].d); }
L_8015E114:
 { uint32_t ea = (c->r[29] + (uint32_t)3620); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3620); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E134; }
 { uint32_t ea = (c->r[29] + (uint32_t)3620); STF32(ea, c->f[0].d); }
L_8015E134:
 { uint32_t ea = (c->r[29] + (uint32_t)3632); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3632); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E15C; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3632); STF32(ea, c->f[0].d); }
L_8015E15C:
 { uint32_t ea = (c->r[29] + (uint32_t)3644); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3644); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E17C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3644); STF32(ea, c->f[0].d); }
L_8015E17C:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[0].d=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3656); STF32(ea, c->f[2].d); }
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3560); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.9000000000000p+6;
 { uint32_t ea = (c->r[29] + (uint32_t)3572); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3584); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3596); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3608); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4160); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4160); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E1C4; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4160); STF32(ea, c->f[0].d); }
L_8015E1C4:
 { uint32_t ea = (c->r[29] + (uint32_t)4172); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.9000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4172); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E1EC; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4172); STF32(ea, c->f[0].d); }
L_8015E1EC:
 c->f[2].d=0x1.0000000000000p+0;
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4544); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)4556); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4496); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4508); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4520); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4532); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4724); STF32(ea, c->f[0].d); }
 goto L_8015E49C;
L_8015E218:
 { uint32_t ea = (c->r[29] + (uint32_t)3500); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E238; }
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[0].d); }
L_8015E238:
 { uint32_t ea = (c->r[29] + (uint32_t)3512); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E258; }
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[0].d); }
L_8015E258:
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E278; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
L_8015E278:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E2A8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3932); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E2C8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[0].d); }
 goto L_8015E2C8;
L_8015E2A8:
 { uint32_t ea = (c->r[29] + (uint32_t)3932); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E2C8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3932); STF32(ea, c->f[0].d); }
L_8015E2C8:
 c->r[0] = LD8((c->r[29] + (uint32_t)8457));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E2F8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3980); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3980); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E318; }
 { uint32_t ea = (c->r[29] + (uint32_t)3980); STF32(ea, c->f[0].d); }
 goto L_8015E318;
L_8015E2F8:
 { uint32_t ea = (c->r[29] + (uint32_t)3980); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.4000000000000p+4;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3980); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E318; }
 { uint32_t ea = (c->r[29] + (uint32_t)3980); STF32(ea, c->f[0].d); }
L_8015E318:
 { uint32_t ea = (c->r[29] + (uint32_t)3620); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3620); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E338; }
 { uint32_t ea = (c->r[29] + (uint32_t)3620); STF32(ea, c->f[0].d); }
L_8015E338:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3632); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[29] + (uint32_t)3644); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3644); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E360; }
 { uint32_t ea = (c->r[29] + (uint32_t)3644); STF32(ea, c->f[0].d); }
L_8015E360:
 { uint32_t ea = (c->r[29] + (uint32_t)3656); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3656); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E388; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3656); STF32(ea, c->f[0].d); }
L_8015E388:
 { uint32_t ea = (c->r[29] + (uint32_t)3560); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3560); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E3B0; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3560); STF32(ea, c->f[0].d); }
L_8015E3B0:
 { uint32_t ea = (c->r[29] + (uint32_t)3572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3572); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E3D8; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3572); STF32(ea, c->f[0].d); }
L_8015E3D8:
 { uint32_t ea = (c->r[29] + (uint32_t)3584); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3584); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E400; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3584); STF32(ea, c->f[0].d); }
L_8015E400:
 { uint32_t ea = (c->r[29] + (uint32_t)3596); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3596); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E428; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3596); STF32(ea, c->f[0].d); }
L_8015E428:
 { uint32_t ea = (c->r[29] + (uint32_t)3608); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3608); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E450; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3608); STF32(ea, c->f[0].d); }
L_8015E450:
 c->f[1].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4160); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.1800000000000p+6;
 { uint32_t ea = (c->r[29] + (uint32_t)4172); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4556); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4496); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4508); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4520); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4532); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4724); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4724); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E49C; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)4724); STF32(ea, c->f[0].d); }
L_8015E49C:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E4EC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3536); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3536); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E4C8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3536); STF32(ea, c->f[0].d); }
L_8015E4C8:
 { uint32_t ea = (c->r[29] + (uint32_t)3548); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3548); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3548); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015E4EC:
 { uint32_t ea = (c->r[29] + (uint32_t)3536); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3536); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E50C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3536); STF32(ea, c->f[0].d); }
L_8015E50C:
 { uint32_t ea = (c->r[29] + (uint32_t)3548); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3548); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3548); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015E530:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015ED04; }
 if ((!CRB(0))) { goto L_8015E550; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015E55C; }
 if ((!CRB(0))) { goto L_8015E7CC; }
 goto L_8015ED04;
L_8015E550:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015ED04; }
 goto L_8015EACC;
L_8015E55C:
 { uint32_t ea = (c->r[29] + (uint32_t)3104); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E57C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[0].d); }
L_8015E57C:
 { uint32_t ea = (c->r[29] + (uint32_t)3116); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E59C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[0].d); }
L_8015E59C:
 { uint32_t ea = (c->r[29] + (uint32_t)3128); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E5BC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[0].d); }
L_8015E5BC:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E5EC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3320); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E60C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[0].d); }
 goto L_8015E60C;
L_8015E5EC:
 { uint32_t ea = (c->r[29] + (uint32_t)3320); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E60C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[0].d); }
L_8015E60C:
 { uint32_t ea = (c->r[29] + (uint32_t)3404); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E62C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[0].d); }
L_8015E62C:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3164); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[29] + (uint32_t)3176); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3212); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3224); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3236); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3248); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E664; }
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[0].d); }
L_8015E664:
 { uint32_t ea = (c->r[29] + (uint32_t)3260); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3260); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E68C; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3260); STF32(ea, c->f[0].d); }
L_8015E68C:
 { uint32_t ea = (c->r[29] + (uint32_t)3272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E6AC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[0].d); }
L_8015E6AC:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3284); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E6D4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[0].d); }
L_8015E6D4:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3308); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.9000000000000p+6;
 { uint32_t ea = (c->r[29] + (uint32_t)4028); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4028); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E704; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4028); STF32(ea, c->f[0].d); }
L_8015E704:
 { uint32_t ea = (c->r[29] + (uint32_t)4040); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.9000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4040); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E72C; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4040); STF32(ea, c->f[0].d); }
L_8015E72C:
 c->f[3].d=0x0.0p+0;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4052); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.e000000000000p+6;
 { uint32_t ea = (c->r[29] + (uint32_t)4064); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4076); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4100); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4112); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4112); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E768; }
 { uint32_t ea = (c->r[29] + (uint32_t)4112); STF32(ea, c->f[3].d); }
L_8015E768:
 { uint32_t ea = (c->r[29] + (uint32_t)4124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4124); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E790; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4124); STF32(ea, c->f[0].d); }
L_8015E790:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4148); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4304); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4316); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4328); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4352); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4364); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4376); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4388); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4400); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4412); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4340); STF32(ea, c->f[1].d); }
 goto L_8015ED04;
L_8015E7CC:
 { uint32_t ea = (c->r[29] + (uint32_t)3104); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E7EC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[0].d); }
L_8015E7EC:
 { uint32_t ea = (c->r[29] + (uint32_t)3116); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E80C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[0].d); }
L_8015E80C:
 { uint32_t ea = (c->r[29] + (uint32_t)3128); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E82C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[0].d); }
L_8015E82C:
 { uint32_t ea = (c->r[29] + (uint32_t)3320); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E84C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[0].d); }
L_8015E84C:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015E87C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3404); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E89C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[0].d); }
 goto L_8015E89C;
L_8015E87C:
 { uint32_t ea = (c->r[29] + (uint32_t)3404); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E89C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[0].d); }
L_8015E89C:
 { uint32_t ea = (c->r[29] + (uint32_t)3164); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3164); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E8C4; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3164); STF32(ea, c->f[0].d); }
L_8015E8C4:
 { uint32_t ea = (c->r[29] + (uint32_t)3176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3176); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E8EC; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3176); STF32(ea, c->f[0].d); }
L_8015E8EC:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3212); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3224); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3236); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3248); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E91C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[0].d); }
L_8015E91C:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3260); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[29] + (uint32_t)3272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015E944; }
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[0].d); }
L_8015E944:
 { uint32_t ea = (c->r[29] + (uint32_t)3284); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3284); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E96C; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3284); STF32(ea, c->f[0].d); }
L_8015E96C:
 { uint32_t ea = (c->r[29] + (uint32_t)3296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015E98C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[0].d); }
L_8015E98C:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[3].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3308); STF32(ea, c->f[0].d); }
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4028); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.6800000000000p+7;
 { uint32_t ea = (c->r[29] + (uint32_t)4040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4052); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4052); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E9C4; }
 { uint32_t ea = (c->r[29] + (uint32_t)4052); STF32(ea, c->f[3].d); }
L_8015E9C4:
 { uint32_t ea = (c->r[29] + (uint32_t)4064); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4064); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015E9EC; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4064); STF32(ea, c->f[0].d); }
L_8015E9EC:
 { uint32_t ea = (c->r[29] + (uint32_t)4076); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4076); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EA14; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4076); STF32(ea, c->f[0].d); }
L_8015EA14:
 { uint32_t ea = (c->r[29] + (uint32_t)4088); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4088); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EA3C; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4088); STF32(ea, c->f[0].d); }
L_8015EA3C:
 c->f[3].d=0x0.0p+0;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4100); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.e000000000000p+6;
 { uint32_t ea = (c->r[29] + (uint32_t)4112); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4124); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4136); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EA70; }
 { uint32_t ea = (c->r[29] + (uint32_t)4136); STF32(ea, c->f[3].d); }
L_8015EA70:
 { uint32_t ea = (c->r[29] + (uint32_t)4148); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4148); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EA98; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4148); STF32(ea, c->f[0].d); }
L_8015EA98:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4304); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4316); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4328); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4376); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4388); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4400); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4412); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4340); STF32(ea, c->f[1].d); }
 goto L_8015ED04;
L_8015EACC:
 { uint32_t ea = (c->r[29] + (uint32_t)3104); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EAEC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3104); STF32(ea, c->f[0].d); }
L_8015EAEC:
 { uint32_t ea = (c->r[29] + (uint32_t)3116); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EB0C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3116); STF32(ea, c->f[0].d); }
L_8015EB0C:
 { uint32_t ea = (c->r[29] + (uint32_t)3128); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015EB2C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3128); STF32(ea, c->f[0].d); }
L_8015EB2C:
 { uint32_t ea = (c->r[29] + (uint32_t)3320); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EB4C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3320); STF32(ea, c->f[0].d); }
L_8015EB4C:
 { uint32_t ea = (c->r[29] + (uint32_t)3404); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EB6C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3404); STF32(ea, c->f[0].d); }
L_8015EB6C:
 c->f[3].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3164); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.f400000000000p+7;
 { uint32_t ea = (c->r[29] + (uint32_t)3176); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3212); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3212); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EB9C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3212); STF32(ea, c->f[3].d); }
L_8015EB9C:
 { uint32_t ea = (c->r[29] + (uint32_t)3224); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3224); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EBC4; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3224); STF32(ea, c->f[0].d); }
L_8015EBC4:
 { uint32_t ea = (c->r[29] + (uint32_t)3236); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3236); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EBEC; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3236); STF32(ea, c->f[0].d); }
L_8015EBEC:
 { uint32_t ea = (c->r[29] + (uint32_t)3248); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EC0C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3248); STF32(ea, c->f[0].d); }
L_8015EC0C:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3260); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EC34; }
 { uint32_t ea = (c->r[29] + (uint32_t)3272); STF32(ea, c->f[0].d); }
L_8015EC34:
 c->f[0].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3284); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[29] + (uint32_t)3296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015EC5C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3296); STF32(ea, c->f[0].d); }
L_8015EC5C:
 { uint32_t ea = (c->r[29] + (uint32_t)3308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3308); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EC84; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3308); STF32(ea, c->f[0].d); }
L_8015EC84:
 c->f[3].d=0x0.0p+0;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4028); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.0400000000000p+8;
 { uint32_t ea = (c->r[29] + (uint32_t)4040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4052); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4064); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4076); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4100); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015ECC4; }
 { uint32_t ea = (c->r[29] + (uint32_t)4100); STF32(ea, c->f[3].d); }
L_8015ECC4:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4112); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4124); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4148); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4304); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4316); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4328); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4364); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4376); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4388); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4400); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4412); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4340); STF32(ea, c->f[0].d); }
L_8015ED04:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015EDA4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3140); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3140); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015ED30; }
 { uint32_t ea = (c->r[29] + (uint32_t)3140); STF32(ea, c->f[0].d); }
L_8015ED30:
 { uint32_t ea = (c->r[29] + (uint32_t)3152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3152); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015ED50; }
 { uint32_t ea = (c->r[29] + (uint32_t)3152); STF32(ea, c->f[0].d); }
L_8015ED50:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_8015ED80; }
 { uint32_t ea = (c->r[29] + (uint32_t)3188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015ED80:
 { uint32_t ea = (c->r[29] + (uint32_t)3188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015EDA4:
 { uint32_t ea = (c->r[29] + (uint32_t)3140); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3140); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EDC4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3140); STF32(ea, c->f[0].d); }
L_8015EDC4:
 { uint32_t ea = (c->r[29] + (uint32_t)3152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3152); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EDE4; }
 { uint32_t ea = (c->r[29] + (uint32_t)3152); STF32(ea, c->f[0].d); }
L_8015EDE4:
 { uint32_t ea = (c->r[29] + (uint32_t)3188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3188); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015EE08:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015F25C; }
 if ((!CRB(0))) { goto L_8015EE24; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(0))) { goto L_8015EE30; }
 goto L_8015F25C;
L_8015EE24:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015F25C; }
 goto L_8015F0A8;
L_8015EE30:
 { uint32_t ea = (c->r[29] + (uint32_t)3500); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015EE50; }
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[0].d); }
L_8015EE50:
 { uint32_t ea = (c->r[29] + (uint32_t)3512); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EE70; }
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[0].d); }
L_8015EE70:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015EEA0; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015EEC0; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
 goto L_8015EEC0;
L_8015EEA0:
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EEC0; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
L_8015EEC0:
 { uint32_t ea = (c->r[29] + (uint32_t)3776); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.3000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3776); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015EEE0; }
 { uint32_t ea = (c->r[29] + (uint32_t)3776); STF32(ea, c->f[0].d); }
L_8015EEE0:
 { uint32_t ea = (c->r[29] + (uint32_t)3788); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3788); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EF08; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3788); STF32(ea, c->f[0].d); }
L_8015EF08:
 { uint32_t ea = (c->r[29] + (uint32_t)3692); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3692); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EF30; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3692); STF32(ea, c->f[0].d); }
L_8015EF30:
 { uint32_t ea = (c->r[29] + (uint32_t)3704); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+5;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3704); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EF58; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3704); STF32(ea, c->f[0].d); }
L_8015EF58:
 { uint32_t ea = (c->r[29] + (uint32_t)3800); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3800); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015EF78; }
 { uint32_t ea = (c->r[29] + (uint32_t)3800); STF32(ea, c->f[0].d); }
L_8015EF78:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3812); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.6800000000000p+7;
 { uint32_t ea = (c->r[29] + (uint32_t)3740); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3752); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3764); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4220); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4220); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EFB4; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4220); STF32(ea, c->f[0].d); }
L_8015EFB4:
 { uint32_t ea = (c->r[29] + (uint32_t)4232); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4232); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015EFDC; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4232); STF32(ea, c->f[0].d); }
L_8015EFDC:
 { uint32_t ea = (c->r[29] + (uint32_t)4244); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4244); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F004; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4244); STF32(ea, c->f[0].d); }
L_8015F004:
 { uint32_t ea = (c->r[29] + (uint32_t)4256); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6800000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4256); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F02C; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4256); STF32(ea, c->f[0].d); }
L_8015F02C:
 { uint32_t ea = (c->r[29] + (uint32_t)4268); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4268); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F054; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4268); STF32(ea, c->f[0].d); }
L_8015F054:
 { uint32_t ea = (c->r[29] + (uint32_t)4280); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.e000000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4280); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F07C; }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4280); STF32(ea, c->f[0].d); }
L_8015F07C:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4208); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4544); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4556); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4580); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4592); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4604); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4616); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4568); STF32(ea, c->f[1].d); }
 goto L_8015F25C;
L_8015F0A8:
 { uint32_t ea = (c->r[29] + (uint32_t)3500); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.2000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F0C8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3500); STF32(ea, c->f[0].d); }
L_8015F0C8:
 { uint32_t ea = (c->r[29] + (uint32_t)3512); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F0E8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3512); STF32(ea, c->f[0].d); }
L_8015F0E8:
 { uint32_t ea = (c->r[29] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F108; }
 { uint32_t ea = (c->r[29] + (uint32_t)3824); STF32(ea, c->f[0].d); }
L_8015F108:
 { uint32_t ea = (c->r[29] + (uint32_t)3776); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3776); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F128; }
 { uint32_t ea = (c->r[29] + (uint32_t)3776); STF32(ea, c->f[0].d); }
L_8015F128:
 c->f[2].d=0x1.4000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)3788); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.3000000000000p+4;
 { uint32_t ea = (c->r[29] + (uint32_t)3692); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3704); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)3800); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3800); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F158; }
 { uint32_t ea = (c->r[29] + (uint32_t)3800); STF32(ea, c->f[0].d); }
L_8015F158:
 { uint32_t ea = (c->r[29] + (uint32_t)3812); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.1800000000000p+6;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3812); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F180; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3812); STF32(ea, c->f[0].d); }
L_8015F180:
 { uint32_t ea = (c->r[29] + (uint32_t)3740); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3740); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F1A8; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3740); STF32(ea, c->f[0].d); }
L_8015F1A8:
 { uint32_t ea = (c->r[29] + (uint32_t)3752); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3752); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F1D0; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3752); STF32(ea, c->f[0].d); }
L_8015F1D0:
 { uint32_t ea = (c->r[29] + (uint32_t)3764); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3764); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F1F8; }
 c->f[0].d=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[29] + (uint32_t)3764); STF32(ea, c->f[0].d); }
L_8015F1F8:
 c->f[3].d=0x0.0p+0;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4220); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.0400000000000p+8;
 { uint32_t ea = (c->r[29] + (uint32_t)4232); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4244); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4256); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4268); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4280); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4208); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)4208); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015F238; }
 { uint32_t ea = (c->r[29] + (uint32_t)4208); STF32(ea, c->f[3].d); }
L_8015F238:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[29] + (uint32_t)4544); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4580); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4592); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4604); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4616); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4568); STF32(ea, c->f[0].d); }
L_8015F25C:
 c->r[0] = LD8((c->r[29] + (uint32_t)8456));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8015F2DC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3680); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3680); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F288; }
 { uint32_t ea = (c->r[29] + (uint32_t)3680); STF32(ea, c->f[0].d); }
L_8015F288:
 c->r[0] = LD32((c->r[29] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(2))) { goto L_8015F2B8; }
 { uint32_t ea = (c->r[29] + (uint32_t)3716); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015F2B8:
 { uint32_t ea = (c->r[29] + (uint32_t)3716); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0900000000000p+8;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[0].d); }
 goto L_8015F31C;
L_8015F2DC:
 { uint32_t ea = (c->r[29] + (uint32_t)3680); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3680); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F2FC; }
 { uint32_t ea = (c->r[29] + (uint32_t)3680); STF32(ea, c->f[0].d); }
L_8015F2FC:
 { uint32_t ea = (c->r[29] + (uint32_t)3716); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.f400000000000p+7;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F31C; }
 { uint32_t ea = (c->r[29] + (uint32_t)3716); STF32(ea, c->f[0].d); }
L_8015F31C:
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h8015f330(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 15);
 if ((!CRB(0))) { goto L_8015FBBC; }
 c->r[3]=hp(c->state->heading);
 h801e7480(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015F3E8; }
 if ((!CRB(0))) { goto L_8015F39C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F3A8; }
 goto L_8015F454;
L_8015F39C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015F454; }
 goto L_8015F414;
L_8015F3A8:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3488); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3524); STF32(ea, c->f[0].d); }
L_8015F3E8:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3092); STF32(ea, c->f[0].d); }
 goto L_8015F454;
L_8015F414:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3488); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)3668); STF32(ea, c->f[0].d); }
L_8015F454:
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015F4E8; }
 if ((!CRB(0))) { goto L_8015F470; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F47C; }
 goto L_8015F590;
L_8015F470:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015F590; }
 goto L_8015F554;
L_8015F47C:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015F4C4; }
 if ((!CRB(0))) { goto L_8015F498; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F4A0; }
 goto L_8015F590;
L_8015F498:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015F590; }
L_8015F4A0:
 { uint32_t ea = (c->r[31] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F590; }
 { uint32_t ea = (c->r[31] + (uint32_t)3824); STF32(ea, c->f[0].d); }
 goto L_8015F590;
L_8015F4C4:
 { uint32_t ea = (c->r[31] + (uint32_t)3932); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)3932); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F590; }
 { uint32_t ea = (c->r[31] + (uint32_t)3932); STF32(ea, c->f[0].d); }
 goto L_8015F590;
L_8015F4E8:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015F50C; }
 if ((!CRB(0))) { goto L_8015F590; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015F50C; }
 if ((!CRB(0))) { goto L_8015F530; }
 goto L_8015F590;
 goto L_8015F590;
L_8015F50C:
 { uint32_t ea = (c->r[31] + (uint32_t)3320); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)3320); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F590; }
 { uint32_t ea = (c->r[31] + (uint32_t)3320); STF32(ea, c->f[0].d); }
 goto L_8015F590;
L_8015F530:
 { uint32_t ea = (c->r[31] + (uint32_t)3404); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)3404); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F590; }
 { uint32_t ea = (c->r[31] + (uint32_t)3404); STF32(ea, c->f[0].d); }
 goto L_8015F590;
L_8015F554:
 c->r[0] = LD32((c->r[31] + (uint32_t)8448));
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(2))) { goto L_8015F590; }
 if ((!CRB(0))) { goto L_8015F590; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F570; }
 goto L_8015F590;
L_8015F570:
 { uint32_t ea = (c->r[31] + (uint32_t)3824); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.0000000000000p+2;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)3824); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015F590; }
 { uint32_t ea = (c->r[31] + (uint32_t)3824); STF32(ea, c->f[0].d); }
L_8015F590:
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015F71C; }
 if ((!CRB(0))) { goto L_8015F5B0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015F5BC; }
 if ((!CRB(0))) { goto L_8015F608; }
 goto L_80160038;
L_8015F5B0:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80160038; }
 goto L_8015F8D0;
L_8015F5BC:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[3] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = c->r[3] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST32((c->r[1] + (uint32_t)20), c->r[3]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015F608:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015F6B0; }
 if ((!CRB(0))) { goto L_80160038; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F624; }
 goto L_80160038;
L_8015F624:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[3] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = c->r[3] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 ST32((c->r[1] + (uint32_t)20), c->r[3]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015F6B0:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 c->r[3] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = c->r[3] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 ST32((c->r[1] + (uint32_t)36), c->r[3]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015F71C:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015F804; }
 if ((!CRB(0))) { goto L_80160038; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F738; }
 goto L_80160038;
L_8015F738:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)32), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015F804:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)32), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015F8D0:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FA04; }
 if ((!CRB(0))) { goto L_8015F8EC; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015F8F8; }
 goto L_80160038;
L_8015F8EC:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80160038; }
 goto L_8015FAD0;
L_8015F8F8:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)32), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)56), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)64), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015FA04:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)64), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)56), c->r[4]);
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)32), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)704); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)728); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)812); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015FAD0:
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[4] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)64), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)56), c->r[4]);
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)32), c->r[4]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)788); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[3] + (uint32_t)75;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)800); STF32(ea, c->f[0].d); }
 goto L_80160038;
L_8015FBBC:
 c->r[3] = LD32((c->r[31] + (uint32_t)424));
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FC78; }
 if ((!CRB(0))) { goto L_8015FBE4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015FBEC; }
 goto L_8015FCA8;
L_8015FBE4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015FCA8; }
L_8015FBEC:
 c->r[3] = LD32((c->r[31] + (uint32_t)3484));
 c->r[4] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3820));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3496));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3508));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[0] = LD32((c->r[31] + (uint32_t)8444));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FCA8; }
 if ((!CRB(0))) { goto L_8015FC2C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015FC38; }
 goto L_8015FCA8;
L_8015FC2C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015FCA8; }
 goto L_8015FC5C;
L_8015FC38:
 c->r[3] = LD32((c->r[31] + (uint32_t)3520));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3532));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3544));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3928));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 goto L_8015FCA8;
L_8015FC5C:
 c->r[3] = LD32((c->r[31] + (uint32_t)3664));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3676));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3712));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 goto L_8015FCA8;
L_8015FC78:
 c->r[3] = LD32((c->r[31] + (uint32_t)3088));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3316));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3400));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3100));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3112));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
 c->r[3] = LD32((c->r[31] + (uint32_t)3124));
 ST8((c->r[3] + (uint32_t)176), c->r[4]);
L_8015FCA8:
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015FE18; }
 if ((!CRB(0))) { goto L_8015FCC8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015FCD4; }
 if ((!CRB(0))) { goto L_8015FD3C; }
 goto L_80160020;
L_8015FCC8:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_80160020; }
 goto L_8015FEF4;
L_8015FCD4:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FD3C:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FDC0; }
 if ((!CRB(0))) { goto L_80160020; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015FD58; }
 goto L_80160020;
L_8015FD58:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FDC0:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FE18:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FE9C; }
 if ((!CRB(0))) { goto L_80160020; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015FE34; }
 goto L_80160020;
L_8015FE34:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FE9C:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FEF4:
 c->r[0] = LD32((c->r[31] + (uint32_t)8440));
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_8015FF84; }
 if ((!CRB(0))) { goto L_8015FF10; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_8015FF1C; }
 goto L_80160020;
L_8015FF10:
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_80160020; }
 goto L_8015FFCC;
L_8015FF1C:
 c->r[3] = LD32((c->r[31] + (uint32_t)460));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)496));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)508));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)520));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)532));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)604));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)616));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)628));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)748));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)760));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)772));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FF84:
 c->r[3] = LD32((c->r[31] + (uint32_t)484));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)580));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)592));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)700));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)712));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)736));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)808));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 goto L_80160020;
L_8015FFCC:
 c->r[3] = LD32((c->r[31] + (uint32_t)472));
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)544));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)556));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)568));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)664));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)676));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)688));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)784));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)796));
 ST8((c->r[3] + (uint32_t)176), c->r[0]);
L_80160020:
 c->r[3] = LD32((c->r[31] + (uint32_t)8416));
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 c->r[3] = LD32((c->r[31] + (uint32_t)8424));
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
L_80160038:
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h80159998(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4] = c->r[31] + (uint32_t)3324;
 h80159b78(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3360;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3372;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3384;
 h80159ad4(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3408;
 h80159b78(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3432;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3444;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3420;
 h80159ad4(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3900;
 h80159b78(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3852;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3864;
 h80159a94(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)3912;
 h80159ad4(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4416;
 h80159c1c(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4428;
 h80159c1c(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4440;
 h80159c1c(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4452;
 h80159c1c(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4620;
 h80159c1c(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[31] + (uint32_t)4632;
 h80159c1c(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80159a94(HCtx*c) {
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.4000000000000p+4;
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80159AB0; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); }
 return;
L_80159AB0:
 c->f[0].d=0x1.c000000000000p+4;
 c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80159ACC; }
 c->f[0].d=0x1.0000000000000p+0;
 { double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); }
 return;
L_80159ACC:
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); }
 return;
}
static void h80159ad4(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.4000000000000p+4;
 c->r[5] = c->r[3];
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[4];
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80159B08; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
 goto L_80159B64;
L_80159B08:
 c->f[0].d=0x1.c000000000000p+4;
 c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80159B60; }
 c->f[0].d=0x1.8000000000000p+4;
 c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
 if ((!CRB(2))) { goto L_80159B4C; }
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 
 c->r[0] = LD32((c->r[5] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerMojiName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
L_80159B4C:
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0;
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 goto L_80159B64;
L_80159B60:
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
L_80159B64:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80159b78(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.4000000000000p+4;
 c->r[5] = c->r[3];
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[4];
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80159BAC; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
 goto L_80159C08;
L_80159BAC:
 c->f[0].d=0x1.c000000000000p+4;
 c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80159C04; }
 c->f[0].d=0x1.8000000000000p+4;
 c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
 if ((!CRB(2))) { goto L_80159BF0; }
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 
 c->r[0] = LD32((c->r[5] + (uint32_t)8452));
 c->r[4]=hp(SceneMenu::mPowerPicName);
 
 c->r[5] = 0x0u;
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 
 c->r[4] = LD32((c->r[4] + c->r[0]));
 c->ctr = c->r[12];
 change(c);
L_80159BF0:
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0;
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 goto L_80159C08;
L_80159C04:
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
L_80159C08:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80159c1c(HCtx*c) {
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x0.0p+0;
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80159C38; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); }
 return;
L_80159C38:
 c->f[0].d=0x1.d000000000000p+4;
 c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80159C54; }
 c->f[0].d=0x1.0000000000000p+0;
 { double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); }
 return;
L_80159C54:
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); }
 return;
}
static void h80159c5c(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[4] = 0x0u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 c->r[0] = 0x3u;
 c->r[5] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[31] = c->r[3];
 c->r[3] = 0x0u;
 c->ctr = c->r[0];
L_80159C84:
 c->r[0] = c->r[4] + (uint32_t)3208;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[0] = LD32((c->r[31] + c->r[0]));
 ST32((c->r[5] + c->r[3]), c->r[0]);
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80159C84; }
 c->r[7] = c->r[1] + (uint32_t)8;
 c->r[8] = 0x0u;
 c->r[3] = 0x0u;
L_80159CA8:
 { uint64_t t = (uint64_t)(uint32_t)~c->r[8] + (uint32_t)2 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[4] = 0x8u;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[8], 2);
 if ((!CRB(0))) { goto L_80159CE4; }
L_80159CBC:
 c->r[6] = LD32((c->r[7] + c->r[4]));
 c->r[5] = LD32((c->r[7] + c->r[3]));
 { uint32_t ea = (c->r[6] + (uint32_t)204); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)204); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_80159CDC; }
 ST32((c->r[7] + c->r[3]), c->r[6]);
 ST32((c->r[7] + c->r[4]), c->r[5]);
L_80159CDC:
 c->r[4] = c->r[4] + (uint32_t)-4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80159CBC; }
L_80159CE4:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[8], 2);
 if ((CRB(0))) {  goto L_80159CA8; }
 c->r[29] = c->r[1] + (uint32_t)8;
 c->r[28] = 0x0u;
 c->r[30] = 0x0u;
L_80159D00:
 c->r[3] = LD32((c->r[31] + (uint32_t)3196));
 c->r[4] = LD32((c->r[29] + c->r[30]));
 h80028d84(c);
 c->r[28] = c->r[28] + (uint32_t)1;
 c->r[30] = c->r[30] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[28], 3);
 if ((CRB(0))) {  goto L_80159D00; }
 c->r[0] = 0x3u;
 c->r[5] = c->r[1] + (uint32_t)8;
 c->r[3] = 0x0u;
 c->r[4] = 0x0u;
 c->ctr = c->r[0];
L_80159D30:
 c->r[0] = c->r[4] + (uint32_t)3736;
 c->r[4] = c->r[4] + (uint32_t)12;
 c->r[0] = LD32((c->r[31] + c->r[0]));
 ST32((c->r[5] + c->r[3]), c->r[0]);
 c->r[3] = c->r[3] + (uint32_t)4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80159D30; }
 c->r[7] = c->r[1] + (uint32_t)8;
 c->r[8] = 0x0u;
 c->r[3] = 0x0u;
L_80159D54:
 { uint64_t t = (uint64_t)(uint32_t)~c->r[8] + (uint32_t)2 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[4] = 0x8u;
 c->ctr = c->r[0];
 c->cr[0] = CMPS((int32_t)c->r[8], 2);
 if ((!CRB(0))) { goto L_80159D90; }
L_80159D68:
 c->r[6] = LD32((c->r[7] + c->r[4]));
 c->r[5] = LD32((c->r[7] + c->r[3]));
 { uint32_t ea = (c->r[6] + (uint32_t)204); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)204); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_80159D88; }
 ST32((c->r[7] + c->r[3]), c->r[6]);
 ST32((c->r[7] + c->r[4]), c->r[5]);
L_80159D88:
 c->r[4] = c->r[4] + (uint32_t)-4;
 c->ctr--; if ((c->ctr != 0)) {  goto L_80159D68; }
L_80159D90:
 c->r[8] = c->r[8] + (uint32_t)1;
 c->r[3] = c->r[3] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[8], 2);
 if ((CRB(0))) {  goto L_80159D54; }
 c->r[29] = c->r[1] + (uint32_t)8;
 c->r[28] = 0x0u;
 c->r[30] = 0x0u;
L_80159DAC:
 c->r[3] = LD32((c->r[31] + (uint32_t)3724));
 c->r[4] = LD32((c->r[29] + c->r[30]));
 h80028d84(c);
 c->r[28] = c->r[28] + (uint32_t)1;
 c->r[30] = c->r[30] + (uint32_t)4;
 c->cr[0] = CMPS((int32_t)c->r[28], 3);
 if ((CRB(0))) {  goto L_80159DAC; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80159ddc(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 15);
 if ((!CRB(0))) { goto L_8015A130; }
 c->r[3]=hp(c->state->heading);
 c->r[4] = 0x0u;
 h801e73a0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = c->r[3] ^ 0x80000000u;
 c->f[1].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)824); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80159F50; }
 if ((!CRB(0))) { goto L_80159E4C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80159E58; }
 if ((!CRB(0))) { goto L_80159ED4; }
 goto L_8015A044;
L_80159E4C:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015A044; }
 goto L_80159FCC;
L_80159E58:
 c->f[3].d=0x1.0000000000000p+0;
 c->f[2].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[3].d); }
 c->f[1].d=0x1.6000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[2].d); }
 goto L_8015A044;
L_80159ED4:
 c->f[3].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[3].d); }
 c->f[1].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.6000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[3].d); }
 goto L_8015A044;
L_80159F50:
 c->f[3].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[3].d); }
 c->f[1].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.6000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[3].d); }
 goto L_8015A044;
L_80159FCC:
 c->f[3].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[3].d); }
 c->f[1].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.6000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[2].d); }
L_8015A044:
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[3] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[3]);
 c->r[0] = c->r[0] ^ 0x80000000u;
 c->f[1].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)16), c->r[3]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)24), c->r[3]);
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)32), c->r[3]);
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)48), c->r[3]);
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 ST32((c->r[1] + (uint32_t)56), c->r[3]);
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)64), c->r[3]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)60), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[0].d); }
 c->r[0] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[0].d); }
 goto L_8015A148;
L_8015A130:
 c->r[4] = LD32((c->r[31] + (uint32_t)8416));
 c->r[3] = 0x1u;
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[4]);
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
L_8015A148:
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h8015a15c(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4]=hp(&gGamePad1P);
 c->r[3] = LD32((c->r[4] + (uint32_t)28));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015A1EC; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)3;
 h80115ea4(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015A1B0; }
 if ((CRB(0))) { goto L_8015A1D0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015A1D0; }
 goto L_8015A1C8;
L_8015A1B0:
 c->r[3] = 0x6u;
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8424), c->r[3]);
 ST32((c->r[31] + (uint32_t)8440), c->r[0]);
 ST32((c->r[31] + (uint32_t)8444), c->r[0]);
 goto L_8015A1D0;
L_8015A1C8:
 c->r[0] = 0x3u;
 ST32((c->r[31] + (uint32_t)8424), c->r[0]);
L_8015A1D0:
 c->r[0] = 0x2u;
 c->r[3] = 0x1u;
 ST32((c->r[31] + (uint32_t)8416), c->r[0]);
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
 goto L_8015A2D4;
L_8015A1EC:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015A264; }
 c->r[3]=hp(System::getDisplay());
 c->r[3]=hp(SYSTEM_GetFader());
 c->r[0]=SYSTEM_GetFader()?SYSTEM_GetFaderStatus():0;
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((!CRB(2))) { goto L_8015A264; }
 c->r[4] = 0x20000u;
 c->r[3]=0;
 c->r[4] = c->r[4] + (uint32_t)4;
 h80115ea4(c);
 c->r[3]=hp(System::getDisplay());
 c->r[3]=hp(SYSTEM_GetFader());
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_8015A23C; }
 
 c->r[4] = 0xFu;
 
 c->ctr = c->r[12];
 SYSTEM_GetFader()->startFadeOut(15);
L_8015A23C:
 c->r[0] = 0xFu;
 c->r[4] = 0x2u;
 ST32((c->r[31] + (uint32_t)8424), c->r[0]);
 c->r[3] = 0x1u;
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8416), c->r[4]);
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
 ST32((c->r[31] + (uint32_t)8432), c->r[0]);
 goto L_8015A2D4;
L_8015A264:
 c->r[3] = LD32((c->r[4] + (uint32_t)48));
 c->r[0] = c->r[3] & 0x8000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015A2A0; }
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8436));
 c->r[3] = c->r[3] + (uint32_t)3;
 c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
 c->r[3] = ROTL(c->r[3], 1) & 0x1u;
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
 ST32((c->r[31] + (uint32_t)8436), c->r[0]);
 goto L_8015A2D4;
L_8015A2A0:
 c->r[0] = c->r[3] & 0x4000000u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8015A2D4; }
 c->r[3]=0;
 c->r[4] = 0x20000u;
 h80115ea4(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8436));
 c->r[3] = c->r[3] + (uint32_t)1;
 c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
 c->r[3] = ROTL(c->r[3], 1) & 0x1u;
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
 { uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
 ST32((c->r[31] + (uint32_t)8436), c->r[0]);
L_8015A2D4:
 c->r[0] = LD32((c->r[31] + (uint32_t)8436));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_8015A668; }
 if ((!CRB(0))) { goto L_8015A2F4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_8015A300; }
 if ((!CRB(0))) { goto L_8015A4B4; }
 goto L_8015A9C8;
L_8015A2F4:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_8015A9C8; }
 goto L_8015A81C;
L_8015A300:
 { uint32_t ea = (c->r[31] + (uint32_t)836); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A320; }
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[0].d); }
L_8015A320:
 { uint32_t ea = (c->r[31] + (uint32_t)848); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A340; }
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[0].d); }
L_8015A340:
 { uint32_t ea = (c->r[31] + (uint32_t)860); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A360; }
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[0].d); }
L_8015A360:
 { uint32_t ea = (c->r[31] + (uint32_t)872); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A380; }
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[0].d); }
L_8015A380:
 c->f[2].d=0x1.0000000000000p+0;
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.6000000000000p+4;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A3B4; }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[0].d); }
L_8015A3B4:
 { uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A3D4; }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
L_8015A3D4:
 { uint32_t ea = (c->r[31] + (uint32_t)908); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A3F4; }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
L_8015A3F4:
 { uint32_t ea = (c->r[31] + (uint32_t)920); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A414; }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
L_8015A414:
 c->f[2].d=0x1.0000000000000p+0;
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.2c00000000000p+6;
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015A450; }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[0].d); }
L_8015A450:
 c->f[2].d=0x1.c000000000000p+3;
 c->f[1].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[2].d); }
 c->f[0].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[0].d); }
 goto L_8015A9C8;
L_8015A4B4:
 { uint32_t ea = (c->r[31] + (uint32_t)836); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A4D4; }
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[0].d); }
L_8015A4D4:
 { uint32_t ea = (c->r[31] + (uint32_t)848); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A4F4; }
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[0].d); }
L_8015A4F4:
 { uint32_t ea = (c->r[31] + (uint32_t)860); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A514; }
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[0].d); }
L_8015A514:
 { uint32_t ea = (c->r[31] + (uint32_t)872); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A534; }
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[0].d); }
L_8015A534:
 c->f[1].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A568; }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[0].d); }
L_8015A568:
 { uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A588; }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
L_8015A588:
 { uint32_t ea = (c->r[31] + (uint32_t)908); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A5A8; }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
L_8015A5A8:
 { uint32_t ea = (c->r[31] + (uint32_t)920); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A5C8; }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
L_8015A5C8:
 c->f[1].d=0x0.0p+0;
 c->f[3].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 c->f[2].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[3].d); }
 c->f[0].d=0x1.2c00000000000p+6;
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)944); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015A608; }
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[2].d); }
L_8015A608:
 c->f[2].d=0x1.c000000000000p+3;
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[2].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[1].d); }
 goto L_8015A9C8;
L_8015A668:
 { uint32_t ea = (c->r[31] + (uint32_t)836); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A688; }
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[0].d); }
L_8015A688:
 { uint32_t ea = (c->r[31] + (uint32_t)848); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A6A8; }
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[0].d); }
L_8015A6A8:
 { uint32_t ea = (c->r[31] + (uint32_t)860); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A6C8; }
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[0].d); }
L_8015A6C8:
 { uint32_t ea = (c->r[31] + (uint32_t)872); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A6E8; }
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[0].d); }
L_8015A6E8:
 c->f[1].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A71C; }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[0].d); }
L_8015A71C:
 { uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A73C; }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
L_8015A73C:
 { uint32_t ea = (c->r[31] + (uint32_t)908); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A75C; }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
L_8015A75C:
 { uint32_t ea = (c->r[31] + (uint32_t)920); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A77C; }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
L_8015A77C:
 c->f[1].d=0x0.0p+0;
 c->f[3].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 c->f[2].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.2c00000000000p+6;
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)956); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015A7C0; }
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[2].d); }
L_8015A7C0:
 c->f[0].d=0x1.c000000000000p+3;
 c->f[1].d=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[1].d); }
 goto L_8015A9C8;
L_8015A81C:
 { uint32_t ea = (c->r[31] + (uint32_t)836); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A83C; }
 { uint32_t ea = (c->r[31] + (uint32_t)836); STF32(ea, c->f[0].d); }
L_8015A83C:
 { uint32_t ea = (c->r[31] + (uint32_t)848); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A85C; }
 { uint32_t ea = (c->r[31] + (uint32_t)848); STF32(ea, c->f[0].d); }
L_8015A85C:
 { uint32_t ea = (c->r[31] + (uint32_t)860); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A87C; }
 { uint32_t ea = (c->r[31] + (uint32_t)860); STF32(ea, c->f[0].d); }
L_8015A87C:
 { uint32_t ea = (c->r[31] + (uint32_t)872); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A89C; }
 { uint32_t ea = (c->r[31] + (uint32_t)872); STF32(ea, c->f[0].d); }
L_8015A89C:
 c->f[1].d=0x0.0p+0;
 c->f[2].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)992); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1016); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1028); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)884); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A8D0; }
 { uint32_t ea = (c->r[31] + (uint32_t)884); STF32(ea, c->f[0].d); }
L_8015A8D0:
 { uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A8F0; }
 { uint32_t ea = (c->r[31] + (uint32_t)896); STF32(ea, c->f[0].d); }
L_8015A8F0:
 { uint32_t ea = (c->r[31] + (uint32_t)908); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.c000000000000p+3;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[1].d); }
 if ((!CRB(0))) { goto L_8015A910; }
 { uint32_t ea = (c->r[31] + (uint32_t)908); STF32(ea, c->f[0].d); }
L_8015A910:
 { uint32_t ea = (c->r[31] + (uint32_t)920); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0;
 c->f[0].d=0x1.6000000000000p+4;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[1].d); }
 if ((!CRB(1))) { goto L_8015A930; }
 { uint32_t ea = (c->r[31] + (uint32_t)920); STF32(ea, c->f[0].d); }
L_8015A930:
 c->f[1].d=0x0.0p+0;
 c->f[3].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 c->f[2].d=0x1.c000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.2c00000000000p+6;
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)932); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)944); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)956); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)968); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8015A978; }
 { uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[2].d); }
L_8015A978:
 c->f[1].d=0x0.0p+0;
 c->f[0].d=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)1040); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1052); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1064); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1076); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1088); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1100); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1112); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1148); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1184); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1196); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1208); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1232); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)1244); STF32(ea, c->f[0].d); }
L_8015A9C8:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8015a9dc(HCtx*c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)8428));
 c->cr[0] = CMPS((int32_t)c->r[0], 15);
 if ((!CRB(0))) { goto L_8015AA30; }
 c->r[3]=hp(c->state->heading);
 h801e7480(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8428));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = c->r[3] + (uint32_t)75;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)824); STF32(ea, c->f[0].d); }
 goto L_8015AA4C;
L_8015AA30:
 c->r[3] = LD32((c->r[31] + (uint32_t)8416));
 c->r[0] = 0x0u;
 ST32((c->r[31] + (uint32_t)8420), c->r[3]);
 c->r[3] = LD32((c->r[31] + (uint32_t)8424));
 ST32((c->r[31] + (uint32_t)8416), c->r[3]);
 ST32((c->r[31] + (uint32_t)8428), c->r[0]);
 ST32((c->r[31] + (uint32_t)8440), c->r[0]);
L_8015AA4C:
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
#include "solo_crew.inc"
struct Tracks{u16 offset,count;u8 owner;const u64 *tags;const char *resource;};
static const Tracks groups[]={
 {0x1a4,33,2,SceneMenu::mPlayerIconBckTag,"playericon.bck"},
 {0x330,13,1,SceneMenu::mHowManyDriversBckTag,"howmanydrivers.bck"},
 {0x3cc,1,1,nullptr,"howmanydrivers.btk"},{0x3d8,22,1,SceneMenu::mHowManyDriversBrkTag,"howmanydrivers.brk"},
 {0x4e0,1,1,nullptr,"howmanydrivers.bpk"},
 {0xc0c,75,0,SceneMenu::mModeBckTag,"selectmode.bck"},{0xf90,26,0,SceneMenu::mModeBtkTag,"selectmode.btk"},
 {0x10c8,30,0,SceneMenu::mModeBrkTag,"selectmode.brk"},{0x1230,6,0,SceneMenu::mModeBpkTag,"selectmode.bpk"}};
static_assert(__builtin_offsetof(J2DPane,mIsVisible)==0xb0 && __builtin_offsetof(J2DPane,mScale)==0xcc && __builtin_offsetof(NameEntryHelper,mAction)==0x14);
static bool haveDrums(){
 auto arc=ResMgr::getArchive(ResMgr::mcArcRace2D);if(!arc||!Kart2DCommon::ptr())return false;
 const char* names[]={"NameEntry.blo","NameEntryReel.blo","NameEntry.bck","NameEntry.btk","NameEntry.brk","NameEntryReel.bck"};
 for(auto n:names)if(!JKRFileLoader::getGlbResource(n,arc))return false;
 return true;
}
__attribute__((noinline)) void State::init(JKRArchive*a,JKRHeap*h,Panel&m,Panel&n,MenuTitleLine*t){
 mode=&m;count=&n;heading=t;
 if(!stock.setPriority("playericon.blo",0x01040000,a))return;
 J2DPane* name[3];for(int i=0;i<3;++i){name[i]=m.screen.search(paneTag("NNM1")+i);if(!name[i])return;}

 // Validate the entire resource set before mutating any bindings. Damaged/incomplete
 // local archives retain existing frontend behavior instead of dereferencing absent panes.
 void *raw[sizeof(groups)/sizeof(*groups)];unsigned k=0;
 for(auto&g:groups){auto&sc=g.owner==2?stock:g.owner?n.screen:m.screen;
   raw[k]=clip(a,h,g.resource);if(!raw[k++])return;
   for(int i=0;i<g.count;i++){auto p=g.tags?sc.search(g.tags[i]):&sc;if(!p)return;at<J2DPane*>(g.offset+12*i+4)=p;}}
 k=0;for(auto&g:groups){for(int i=0;i<g.count;i++){auto o=g.offset+12*i;at<J2DAnmBase*>(o)=J2DAnmLoaderDataBase::load(raw[k]);if(!at<J2DAnmBase*>(o))return;}++k;}
 for(auto&g:groups){auto&sc=g.owner==2?stock:g.owner?n.screen:m.screen;for(int i=0;i<g.count;i++){auto o=g.offset+12*i;auto an=at<J2DAnmBase*>(o);an->searchUpdateMaterialID(&sc);at<J2DPane*>(o+4)->setAnimation(an);}}
 at<J2DScreen*>(0x1f60)=&stock;at<J2DScreen*>(0x1f64)=&n.screen;at<J2DScreen*>(0x1f6c)=&m.screen;
 memcpy(fields+0x22b8,gSystemRecord.mDefaultName,4);if(haveDrums())edit=new(h,0)NameEntryHelper(name,(char*)fields+0x22b8,h,&gGamePad1P,true);
 at<void*>(0x22b4)=edit?(void*)edit:(void*)noEdit;valid=true;
}
void State::reset(int phase,int choice,int engine){
 if(!valid)return;
 if(crewReady()){crewReset();at<int>(0x20e0)=phase;at<int>(0x2100)=choice;at<int>(0x2104)=engine;return;}
 for(auto&g:groups)for(int i=0;i<g.count;i++){unsigned o=g.offset+12*i;at<float>(o+8)=0;if(g.owner==2)at<J2DPane*>(o+4)->hide();}
 const u16 hidden[]={0xd9c,0xeec,0xdc0,0xe50,0xda8,0xdb4,0xc10,0xcf4,0xd48,0xc1c,0xc28,0xc34};
 for(auto o:hidden)at<J2DPane*>(o)->hide();
 memset(fields+0x20e0,0,0x38);at<int>(0x20e0)=phase;at<int>(0x20f0)=10;at<int>(0x2100)=choice;at<int>(0x2104)=engine;
 memcpy(fields+0x22b8,gSystemRecord.mDefaultName,4);if(edit)edit->init((char*)fields+0x22b8);
}
void State::animate(){
 auto loop=[&](unsigned o,float end,float first){auto&f=at<float>(o);if(++f>=end)f=first;};
 for(unsigned o=0x1f4;o<=0x254;o+=12)loop(o,75,14);
 loop(0x3d4,180,0);loop(0x4e8,120,0);
 const u16 roll[]={0xd10,0xd88,0xefc,0xd1c,0xd94,0xf08};for(auto o:roll)loop(o,50,20);
 loop(0x122c,260,0);loop(0x10c4,120,0);
 const u16 uv[]={0xf98,0xfa4,0xfb0,0x1058,0x1064};for(auto o:uv)loop(o,180,0);
 for(unsigned o=0x1238;o<=0x1268;o+=12)loop(o,120,0);
 for(auto&g:groups)for(int i=0;i<g.count;i++){unsigned o=g.offset+12*i;at<J2DAnmBase*>(o)->setFrame(at<float>(o+8));}
 solo167.sample(*this);
 stock.animation();count->screen.animation();mode->screen.animation();solo167.joinBattle270(*this);run(h80159998);run(h80159c5c);
}
__attribute__((noinline)) int State::tick(){
 int n=at<int>(0x20e0);
 switch(n){case 0:run(h80159ddc);break;case 1:run(h8015a15c);break;case 2:run(h8015a9dc);break;
 case 6:run(h8015c678);break;case 7:run(h8015d644);break;case 8:run(h8015f330);break;default:return n;}
 return at<int>(0x20e0);
}
}

#undef LD8
#undef LD16
#undef LDS16
#undef LD32
#undef LD64
#undef LDF32
#undef ST8
#undef ST16
#undef ST32
#undef ST64
#undef STF32
#undef SET_CR0
#undef ROTL
#undef CMPU
#undef CMPS
#undef FCMP
#undef CRB
#undef SET_CRB
#undef GET_CR
