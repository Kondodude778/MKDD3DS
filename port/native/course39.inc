// PAL 80168418..8016B604, original single-player course selection scene.
// No synthetic texture, font or layout is substituted for a missing archive.
static Grid courseHandoff;
#if !DD_HAVE_CREW_RETURN_MARKER
static bool resumeCrewFromCourse=false; // standalone I39 fallback only
#endif
namespace course39 {
struct Live;
struct HCtx { Live*rt;uint32_t r[32],lr,ctr;unsigned char cr[8],xer_ca;union {double d;uint64_t u;} f[32];double ps1[32];};
template<class T> static inline uint32_t hp(const T*p){return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));}
template<class T> static inline T hld(uint32_t p){if(p<4096)return T{};T v;__builtin_memcpy(&v,(const void*)p,sizeof(T));return v;}
template<class T> static inline void hst(uint32_t p,T v){if(p<4096)return;__builtin_memcpy((void*)p,&v,sizeof(T));}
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
static inline void psq_load(HCtx*c,uint32_t ea,int r,bool one,int){c->f[r].d=LDF32(ea);c->ps1[r]=one?1.f:LDF32(ea+4);}
static inline void psq_store(HCtx*c,uint32_t ea,int r,bool one,int){STF32(ea,c->f[r].d);if(!one)STF32(ea+4,c->ps1[r]);}

#define GCN_CLZ32(v) ((v)?__builtin_clz((unsigned)(v)):32)
static inline double fma(double a,double b,double d){return __builtin_fma(a,b,d);}
template<class T> static T* ptr(unsigned a){return reinterpret_cast<T*>(a);}
template<unsigned PC,unsigned Slot>static inline void vc(HCtx*);
extern "C" int ddOriginalScoreActive();
extern "C" unsigned ddClock192();
// One foreground confirmation at a time. Advance through ordinary ticks,
// never mix on the loader thread and never wait for a looping BGM.
struct Confirm192 {unsigned start,stamp,release;bool armed,draining;};
static Confirm192 cue192;
extern "C" __attribute__((noinline,noipa)) void ddBeginConfirm192(){
    cue192={ddClock192(),0,0,true,false};
}
extern "C" __attribute__((noinline,noipa)) int ddConfirmPending192(){
    auto &q=cue192;
    if(!q.armed)return 0;
    unsigned now=ddClock192(),age=now-q.start;
    if(age<1600){
        bool active=ddOriginalScoreActive();
        auto mgr=active?JAISeMgr::getInstance():nullptr;
        if(mgr)for(auto n=mgr->getCategory(2)->getSeList()->getFirst();n;n=n->getNext()){
            auto se=n->getObject();
            if(se && unsigned(se->getID())==0x20002u){q.draining=false;return 1;}
        }
        if(!q.draining){q.stamp=ddTailStamp190();q.release=now;q.draining=true;}
        // Cover the release envelope and descriptor already held by NDSP.
        // Real time prevents several catch-up ticks spending the guard.
        if(age<420 || now-q.release<100 ||
           (now-q.release<260 && ddTailPending190(q.stamp,active)))return 1;
    }
    q.armed=false;return 0;
}
struct Live {
    alignas(8) u8 original[0x398]{}; alignas(4) u8 seq[0x48]{};
    JKRArchive*arc;JKRHeap*heap;J2DOrthoGraph*ortho;bool ready=true,launched=false; bool load192=false;unsigned course192=0,order192=0; 
    MenuBackground*ownBg=nullptr;MenuTitleLine*ownTitle=nullptr;
    Cup2D*trophies=nullptr;
    CupRow223 row;
    void error(const char*label){if(ready)OSReport("course select asset unavailable: %s\n",label?label:"(null)");ready=false;}
    void next(Scene::SceneType scene){if(!ready||launched)return;auto s=SequenceApp::ptr();if(!s)return;
        if(scene==Scene::SCENE_MENU){resumeCrewFromCourse=true;if(ddSoloVS163){ddResetVS178();gRaceInfo.mRaceMode=GRAND_PRIX;}}
        s->setNextScene(scene);launched=true;
    }
};
alignas(8) static unsigned char image[]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,63,0,0,0,0,1,0,0,0,2,0,0,0,3,0,0,0,4,0,0,0,67,117,112,78,97,109,101,95,77,85,83,72,82,79,79,77,95,67,85,80,46,98,116,105,0,0,0,0,67,117,112,78,97,109,101,95,70,76,79,87,69,82,95,67,85,80,46,98,116,105,0,0,67,117,112,78,97,109,101,95,83,84,65,82,95,67,85,80,46,98,116,105,0,0,0,0,67,117,112,78,97,109,101,95,83,80,69,67,73,65,76,95,67,85,80,46,98,116,105,0,67,117,112,78,97,109,101,95,82,69,86,69,82,83,69,50,95,67,85,80,46,98,116,105,0,0,0,0,83,101,108,67,111,117,114,115,101,95,75,105,110,111,107,111,49,46,98,116,105,0,0,0,83,101,108,67,111,117,114,115,101,95,70,108,111,119,101,114,49,46,98,116,105,0,0,0,83,101,108,67,111,117,114,115,101,95,83,116,97,114,49,46,98,116,105,0,83,101,108,67,111,117,114,115,101,95,83,112,101,99,105,97,108,49,46,98,116,105,0,0,83,101,108,67,111,117,114,115,101,95,82,101,118,101,114,115,101,50,46,98,116,105,0,0,67,111,78,97,109,101,95,76,85,73,71,73,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,0,67,79,80,95,76,85,73,71,73,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,67,111,78,97,109,101,95,80,69,65,67,72,95,66,69,65,67,72,46,98,116,105,0,0,67,79,80,95,80,69,65,67,72,95,66,69,65,67,72,46,98,116,105,0,67,111,78,97,109,101,95,66,65,66,89,95,80,65,82,75,46,98,116,105,0,0,0,0,67,79,80,95,66,65,66,89,95,80,65,82,75,46,98,116,105,0,0,0,67,111,78,97,109,101,95,75,65,82,65,95,75,65,82,65,95,68,69,83,69,82,84,46,98,116,105,0,67,79,80,95,75,65,82,65,95,75,65,82,65,95,68,69,83,69,82,84,46,98,116,105,0,0,0,0,67,111,78,97,109,101,95,75,73,78,79,75,79,95,66,82,73,68,71,69,46,98,116,105,0,0,0,0,67,79,80,95,75,73,78,79,75,79,95,66,82,73,68,71,69,46,98,116,105,0,0,0,67,111,78,97,109,101,95,77,65,82,73,79,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,0,67,79,80,95,77,65,82,73,79,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,67,111,78,97,109,101,95,68,65,73,83,89,95,83,72,73,80,46,98,116,105,0,0,0,67,79,80,95,68,65,73,83,89,95,83,72,73,80,46,98,116,105,0,0,67,111,78,97,109,101,95,87,65,76,85,73,71,73,95,83,84,65,68,73,85,77,46,98,116,105,0,0,67,79,80,95,87,65,76,85,73,71,73,95,83,84,65,68,73,85,77,46,98,116,105,0,67,111,78,97,109,101,95,83,72,69,82,66,69,84,95,76,65,78,68,46,98,116,105,0,67,79,80,95,83,72,69,82,66,69,84,95,76,65,78,68,46,98,116,105,0,0,0,0,67,111,78,97,109,101,95,75,73,78,79,75,79,95,67,73,84,89,46,98,116,105,0,0,67,79,80,95,75,79,78,79,75,79,95,67,73,84,89,46,98,116,105,0,67,111,78,97,109,101,95,89,79,83,72,73,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,0,67,79,80,95,89,79,83,72,73,95,67,73,82,67,85,73,84,46,98,116,105,0,0,0,67,111,78,97,109,101,95,68,75,95,77,79,85,78,84,65,73,78,46,98,116,105,0,0,67,79,80,95,68,75,95,77,79,85,78,84,65,73,78,46,98,116,105,0,67,111,78,97,109,101,95,87,65,82,73,79,95,67,79,76,79,83,83,69,85,77,46,98,116,105,0,0,67,79,80,95,87,65,82,73,79,95,67,79,76,79,83,83,69,85,77,46,98,116,105,0,67,111,78,97,109,101,95,68,73,78,79,95,68,73,78,79,95,74,85,78,71,76,69,46,98,116,105,0,67,79,80,95,68,73,78,79,95,68,73,78,79,95,74,85,78,71,76,69,46,98,116,105,0,0,0,0,67,111,78,97,109,101,95,66,79,87,83,69,82,95,67,65,83,84,76,69,46,98,116,105,0,0,0,0,67,79,80,95,66,79,87,83,69,82,95,67,65,83,84,76,69,46,98,116,105,0,0,0,67,111,78,97,109,101,95,82,65,73,78,66,79,87,95,82,79,65,68,46,98,116,105,0,67,79,80,95,82,65,73,78,66,79,87,95,82,79,65,68,46,98,116,105,0,0,0,0,36,0,0,0,0,0,0,0,0,0,0,0,34,0,0,0,0,0,0,0,0,0,0,0,33,0,0,0,0,0,0,0,0,0,0,0,50,0,0,0,0,0,0,0,0,0,0,0,40,0,0,0,0,0,0,0,0,0,0,0,37,0,0,0,0,0,0,0,0,0,0,0,35,0,0,0,0,0,0,0,0,0,0,0,42,0,0,0,0,0,0,0,0,0,0,0,51,0,0,0,0,0,0,0,0,0,0,0,41,0,0,0,0,0,0,0,0,0,0,0,38,0,0,0,0,0,0,0,0,0,0,0,45,0,0,0,0,0,0,0,0,0,0,0,43,0,0,0,0,0,0,0,0,0,0,0,44,0,0,0,0,0,0,0,0,0,0,0,47,0,0,0,0,0,0,0,0,0,0,0,49,0,0,0,0,0,0,0,0,0,0,0,36,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,95,111,67,78,116,99,105,80,111,67,87,78,101,115,114,117,66,78,0,0,49,116,115,101,67,111,67,78,49,115,114,117,0,0,0,0,75,79,95,78,117,67,0,0,111,114,84,112,112,117,67,0,101,109,97,78,114,117,111,67,49,48,101,115,114,117,111,67,50,48,101,115,114,117,111,67,51,48,101,115,114,117,111,67,52,48,101,115,111,67,102,69,49,48,115,67,111,67,102,69,50,48,115,67,111,67,102,69,51,48,115,67,111,67,102,69,52,48,115,67,111,67,102,69,53,48,115,67,111,67,102,69,54,48,115,67,111,67,102,69,55,48,115,67,111,67,102,69,56,48,115,67,75,79,102,69,49,48,120,66,75,79,102,69,50,48,120,66,75,79,102,69,51,48,120,66,75,79,102,69,52,48,120,66,75,79,102,69,53,48,120,66,75,79,102,69,54,48,120,66,111,67,87,0,101,115,114,117,101,66,0,0,48,84,116,115,101,66,0,0,49,84,116,115,101,66,0,0,50,84,116,115,101,66,0,0,51,84,116,115,101,66,0,0,52,84,116,115,101,66,0,0,53,84,116,115,101,66,0,0,54,84,116,115,101,66,0,0,48,76,116,115,101,66,0,0,49,76,116,115,101,66,0,0,50,76,116,115,101,66,0,0,51,76,116,115,101,66,0,0,52,76,116,115,101,66,0,0,53,76,116,115,101,66,0,0,54,76,116,115,105,104,119,67,49,48,101,116,105,104,119,67,50,48,101,116,67,111,67,0,49,115,114,117,79,111,67,0,120,111,66,75,95,111,67,87,116,99,105,80,111,67,87,0,101,115,114,117,67,0,0,0,66,75,79,111,80,95,111,67,50,116,99,105,67,111,117,114,115,101,83,101,108,101,99,116,95,85,110,100,101,114,46,98,108,111,0,0,67,117,112,67,117,114,115,111,114,46,98,108,111,0,0,0,75,105,110,111,107,111,67,117,112,46,98,108,111,0,0,0,70,108,111,119,101,114,67,117,112,46,98,108,111,0,0,0,83,116,97,114,67,117,112,46,98,108,111,0,83,112,101,99,105,97,108,67,117,112,46,98,108,111,0,0,82,101,118,101,114,115,101,67,117,112,50,46,98,108,111,0,67,111,117,114,115,101,83,101,108,101,99,116,95,85,110,100,101,114,46,98,99,107,0,0,67,111,117,114,115,101,83,101,108,101,99,116,95,85,110,100,101,114,46,98,116,107,0,0,67,111,117,114,115,101,83,101,108,101,99,116,95,85,110,100,101,114,46,98,114,107,0,0,67,111,117,114,115,101,83,101,108,101,99,116,95,85,110,100,101,114,46,98,112,107,0,0,67,117,112,67,117,114,115,111,114,46,98,99,107,0,0,0,67,117,112,67,117,114,115,111,114,46,98,116,107,0,0,0,67,117,112,67,117,114,115,111,114,46,98,114,107,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0,0,0};
static const char*cupNames[]={(char*)image+36,(char*)image+64,(char*)image+88,(char*)image+112,(char*)image+136,(char*)image+164,(char*)image+188,(char*)image+212,(char*)image+232,(char*)image+256};
static void rebase(){static bool done;if(done)return;done=true;ST32(hp(image)+1076,hp(image)+280);ST32(hp(image)+1080,hp(image)+308);ST32(hp(image)+1088,hp(image)+332);ST32(hp(image)+1092,hp(image)+356);ST32(hp(image)+1100,hp(image)+376);ST32(hp(image)+1104,hp(image)+400);ST32(hp(image)+1112,hp(image)+420);ST32(hp(image)+1116,hp(image)+448);ST32(hp(image)+1124,hp(image)+476);ST32(hp(image)+1128,hp(image)+504);ST32(hp(image)+1136,hp(image)+528);ST32(hp(image)+1140,hp(image)+556);ST32(hp(image)+1148,hp(image)+580);ST32(hp(image)+1152,hp(image)+604);ST32(hp(image)+1160,hp(image)+624);ST32(hp(image)+1164,hp(image)+652);ST32(hp(image)+1172,hp(image)+676);ST32(hp(image)+1176,hp(image)+700);ST32(hp(image)+1184,hp(image)+724);ST32(hp(image)+1188,hp(image)+748);ST32(hp(image)+1196,hp(image)+768);ST32(hp(image)+1200,hp(image)+796);ST32(hp(image)+1208,hp(image)+820);ST32(hp(image)+1212,hp(image)+844);ST32(hp(image)+1220,hp(image)+864);ST32(hp(image)+1224,hp(image)+892);ST32(hp(image)+1232,hp(image)+916);ST32(hp(image)+1236,hp(image)+944);ST32(hp(image)+1244,hp(image)+972);ST32(hp(image)+1248,hp(image)+1000);ST32(hp(image)+1256,hp(image)+1024);ST32(hp(image)+1260,hp(image)+1048);ST32(hp(image)+1268,hp(image)+0);ST32(hp(image)+1272,hp(image)+0);ST32(hp(image)+1280,hp(image)+0);ST32(hp(image)+1284,hp(image)+0);ST32(hp(image)+1292,hp(image)+0);ST32(hp(image)+1296,hp(image)+0);ST32(hp(image)+1304,hp(image)+0);ST32(hp(image)+1308,hp(image)+0);}
static void f80014594(HCtx*);
static void f800155A8(HCtx*);
static void f8001563C(HCtx*);
static void f80023274(HCtx*);
static void f8002FFC0(HCtx*);
static void f80030170(HCtx*);
static void f80030F4C(HCtx*);
static void f80031724(HCtx*);
static void f80031774(HCtx*);
static void f8003875C(HCtx*);
static void f800EC36C(HCtx*);
static void f800FF21C(HCtx*);
static void f80115140(HCtx*);
static void f801154C8(HCtx*);
static void f80115EA4(HCtx*);
static void f80116900(HCtx*);
static void f8013FCA4(HCtx*);
static void f8013FCD4(HCtx*);
static void f80168418(HCtx*);
static void f80168B60(HCtx*);
static void f80168EB8(HCtx*);
static void f801691E8(HCtx*);
static void f80169314(HCtx*);
static void f80169A14(HCtx*);
static void f80169BD8(HCtx*);
static void f80169FCC(HCtx*);
static void f8016A1D8(HCtx*);
static void f8016A25C(HCtx*);
static void f8016A3D4(HCtx*);
static void f8016A454(HCtx*);
static void f8016A584(HCtx*);
static void f8016AC0C(HCtx*);
static void f8016B244(HCtx*);
static void f8016B43C(HCtx*);
static void f8016B51C(HCtx*);
static void f80176F5C(HCtx*);
static void f80184234(HCtx*);
static void f801B1D9C(HCtx*);
static void f801CCDF4(HCtx*);
static void f801CEBAC(HCtx*);
static void f801CED5C(HCtx*);
static void f801D98AC(HCtx*);
static void f801D9928(HCtx*);
static void f801DB824(HCtx*);
static void f801DBA60(HCtx*);
static void f801DBBFC(HCtx*);
static void f801DE664(HCtx*);
static void f801E7124(HCtx*);
static void f801E71A8(HCtx*);
static void f801E7210(HCtx*);
static void f801E73A0(HCtx*);
static void f801E7480(HCtx*);
static void f801E748C(HCtx*);
static void f80168418(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[31] = c->r[3];
c->r[29] = c->r[5];
c->r[30]=hp(image);
;
;
;
c->r[0]=0;
c->r[5] = 0x0u;
;
c->r[3] = c->r[31] + (uint32_t)664;
;
c->r[6] = 0x8u;
c->r[7] = 0x5u;
c->lr = 0x80168464u; f800FF21C(c);
;
c->r[3] = c->r[31] + (uint32_t)752;
;
c->r[5] = 0x0u;
c->r[6] = 0x4u;
c->r[7] = 0x2u;
c->lr = 0x80168480u; f800FF21C(c);
;
c->r[3] = c->r[31] + (uint32_t)860;
;
c->r[5] = 0x0u;
c->r[6] = 0x8u;
c->r[7] = 0x5u;
c->lr = 0x8016849Cu; f800FF21C(c);
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x801684ACu; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801684BC; }
c->lr = 0x801684B8u; f8002FFC0(c);
c->r[0] = c->r[3];
L_801684BC:
ST32((c->r[31] + (uint32_t)636), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x801684D0u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801684E0; }
c->lr = 0x801684DCu; f8002FFC0(c);
c->r[0] = c->r[3];
L_801684E0:
ST32((c->r[31] + (uint32_t)640), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x801684F4u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168504; }
c->lr = 0x80168500u; f8002FFC0(c);
c->r[0] = c->r[3];
L_80168504:
ST32((c->r[31] + (uint32_t)644), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x80168518u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168528; }
c->lr = 0x80168524u; f8002FFC0(c);
c->r[0] = c->r[3];
L_80168528:
ST32((c->r[31] + (uint32_t)648), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x8016853Cu; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016854C; }
c->lr = 0x80168548u; f8002FFC0(c);
c->r[0] = c->r[3];
L_8016854C:
ST32((c->r[31] + (uint32_t)652), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x80168560u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168570; }
c->lr = 0x8016856Cu; f8002FFC0(c);
c->r[0] = c->r[3];
L_80168570:
ST32((c->r[31] + (uint32_t)656), c->r[0]); 
c->r[4] = c->r[29];
c->r[3] = 0x118u;
c->r[5] = 0x0u;
c->lr = 0x80168584u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168594; }
c->lr = 0x80168590u; f8002FFC0(c);
c->r[0] = c->r[3];
L_80168594:
ST32((c->r[31] + (uint32_t)660), c->r[0]); 
c->r[0]=hp(MenuBackground::ptr());
c->r[3]=hp(SceneFactory::ptr());
c->cr[0] = CMPU(c->r[0], 0x0u);
 c->r[27] = LD32((c->r[3] + (uint32_t)36));
if ((!CRB(2))) { goto L_801685CC; }
c->r[3] = 0x120u;
c->lr = 0x801685B4u; f800155A8(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801685C8; }
c->r[4] = c->r[27];
c->lr = 0x801685C4u; f801E7124(c);
c->r[0] = c->r[3];
L_801685C8:
;
L_801685CC:
c->r[0]=hp(MenuTitleLine::ptr());
c->r[3]=hp(SceneFactory::ptr());
c->cr[0] = CMPU(c->r[0], 0x0u);
 c->r[27] = LD32((c->r[3] + (uint32_t)32));
if ((!CRB(2))) { goto L_80168608; }
c->r[3] = 0x160u;
c->r[4] = 0x0u;
c->r[5] = 0x0u;
c->lr = 0x801685F0u; f8001563C(c);
c->r[0] = c->r[3]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168604; }
c->r[4] = c->r[27];
c->lr = 0x80168600u; f801E7210(c);
c->r[0] = c->r[3];
L_80168604:
;
L_80168608:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[4] = c->r[30] + (uint32_t)1696;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x8016861Cu; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
c->r[4] = c->r[30] + (uint32_t)1720;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x80168630u; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)644));
c->r[4] = c->r[30] + (uint32_t)1736;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x80168644u; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)648));
c->r[4] = c->r[30] + (uint32_t)1752;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x80168658u; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)652));
c->r[4] = c->r[30] + (uint32_t)1768;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x8016866Cu; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)656));
c->r[4] = c->r[30] + (uint32_t)1780;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x80168680u; f80030170(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)660));
c->r[4] = c->r[30] + (uint32_t)1796;
 c->r[6] = LD32(c->r[31]);
c->r[5] = 0x1040000u;
c->lr = 0x80168694u; f80030170(c);
c->r[27] = c->r[30] + (uint32_t)1312;
c->r[26] = 0x0u;
c->r[28] = 0x0u;
c->r[29] = 0x0u;
L_801686A4:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
{ uint32_t x = c->r[27], y = c->r[29], r = x + y; c->r[6] = r; }
 c->r[5] = LD32(c->r[6]);
 c->r[12] = LD32(c->r[3]);
 c->r[6] = LD32((c->r[6] + (uint32_t)4));
;
;
vc<0x801686c0,0x3c>(c);
c->r[0] = c->r[28] + (uint32_t)16;
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[3] = c->r[30] + (uint32_t)1812;
 c->r[4] = LD32(c->r[31]);
c->lr = 0x801686D8u; f80014594(c);
c->lr = 0x801686DCu; f8003875C(c);
c->r[0] = c->r[28] + (uint32_t)12;
{ uint32_t x = c->r[31], y = c->r[28], r = x + y; c->r[4] = r; }
ST32((c->r[31] + c->r[0]), c->r[3]); 
 c->r[3] = LD32((c->r[4] + (uint32_t)16));
 c->r[4] = LD32((c->r[4] + (uint32_t)12));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801686fc,0x60>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)8;
c->cr[0] = CMPS((int32_t)c->r[26], 42);
c->r[28] = c->r[28] + (uint32_t)12;
if ((CRB(0))) {  goto L_801686A4; }
c->r[27] = c->r[30] + (uint32_t)1648;
c->r[26] = 0x0u;
c->r[28] = 0x0u;
c->r[29] = 0x0u;
L_80168724:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
{ uint32_t x = c->r[27], y = c->r[29], r = x + y; c->r[6] = r; }
 c->r[5] = LD32(c->r[6]);
 c->r[12] = LD32(c->r[3]);
 c->r[6] = LD32((c->r[6] + (uint32_t)4));
;
;
vc<0x80168740,0x3c>(c);
c->r[0] = c->r[28] + (uint32_t)520;
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[3] = c->r[30] + (uint32_t)1836;
 c->r[4] = LD32(c->r[31]);
c->lr = 0x80168758u; f80014594(c);
c->lr = 0x8016875Cu; f8003875C(c);
c->r[0] = c->r[28] + (uint32_t)516;
ST32((c->r[31] + c->r[0]), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[4] = LD32((c->r[31] + (uint32_t)636));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168778,0xc>(c);
{ uint32_t x = c->r[31], y = c->r[28], r = x + y; c->r[4] = r; }
 c->r[3] = LD32((c->r[4] + (uint32_t)520));
 c->r[4] = LD32((c->r[4] + (uint32_t)516));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168794,0x6c>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)8;
c->cr[0] = CMPS((int32_t)c->r[26], 4);
c->r[28] = c->r[28] + (uint32_t)12;
if ((CRB(0))) {  goto L_80168724; }
 c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[30] + (uint32_t)1860;
c->lr = 0x801687B8u; f80014594(c);
c->lr = 0x801687BCu; f8003875C(c);
ST32((c->r[31] + (uint32_t)564), c->r[3]); 
 c->r[3] = LD32((c->r[31] + (uint32_t)564));
 c->r[4] = LD32((c->r[31] + (uint32_t)636));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801687d4,0xc>(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
 c->r[4] = LD32((c->r[31] + (uint32_t)564));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801687ec,0x70>(c);
c->r[27] = c->r[30] + (uint32_t)1680;
c->r[26] = 0x0u;
c->r[29] = 0x0u;
c->r[28] = 0x0u;
L_80168800:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
{ uint32_t x = c->r[27], y = c->r[28], r = x + y; c->r[6] = r; }
 c->r[5] = LD32(c->r[6]);
 c->r[12] = LD32(c->r[3]);
 c->r[6] = LD32((c->r[6] + (uint32_t)4));
;
;
vc<0x8016881c,0x3c>(c);
c->r[0] = c->r[29] + (uint32_t)580;
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[3] = c->r[30] + (uint32_t)1884;
 c->r[4] = LD32(c->r[31]);
c->lr = 0x80168834u; f80014594(c);
c->lr = 0x80168838u; f8003875C(c);
c->r[0] = c->r[29] + (uint32_t)576;
ST32((c->r[31] + c->r[0]), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[4] = LD32((c->r[31] + (uint32_t)636));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168854,0xc>(c);
{ uint32_t x = c->r[31], y = c->r[29], r = x + y; c->r[4] = r; }
 c->r[3] = LD32((c->r[4] + (uint32_t)580));
 c->r[4] = LD32((c->r[4] + (uint32_t)576));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168870,0x64>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[28] = c->r[28] + (uint32_t)8;
c->cr[0] = CMPS((int32_t)c->r[26], 2);
c->r[29] = c->r[29] + (uint32_t)12;
if ((CRB(0))) {  goto L_80168800; }
 c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[30] + (uint32_t)1908;
c->lr = 0x80168894u; f80014594(c);
c->lr = 0x80168898u; f8003875C(c);
ST32((c->r[31] + (uint32_t)600), c->r[3]); 
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 c->r[4] = LD32((c->r[31] + (uint32_t)600));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801688b0,0x60>(c);
 c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[30] + (uint32_t)1924;
c->lr = 0x801688C0u; f80014594(c);
c->lr = 0x801688C4u; f8003875C(c);
ST32((c->r[31] + (uint32_t)612), c->r[3]); 
 c->r[3] = LD32((c->r[31] + (uint32_t)612));
 c->r[4] = LD32((c->r[31] + (uint32_t)640));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801688dc,0xc>(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 c->r[4] = LD32((c->r[31] + (uint32_t)612));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801688f4,0x6c>(c);
 c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[30] + (uint32_t)1940;
c->lr = 0x80168904u; f80014594(c);
c->lr = 0x80168908u; f8003875C(c);
ST32((c->r[31] + (uint32_t)624), c->r[3]); 
 c->r[3] = LD32((c->r[31] + (uint32_t)624));
 c->r[4] = LD32((c->r[31] + (uint32_t)640));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168920,0xc>(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
 c->r[4] = LD32((c->r[31] + (uint32_t)624));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168938,0x70>(c);
 c->r[4] = LD32((c->r[31] + (uint32_t)88));
c->r[0] = 0x4u;
c->r[3] = 0x0u;
ST32((c->r[31] + (uint32_t)704), c->r[4]); 
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_80168954:
c->r[5] = c->r[4] + (uint32_t)100;
c->r[0] = c->r[3] + (uint32_t)708;
 c->r[5] = LD32((c->r[31] + c->r[5]));
c->r[3] = c->r[3] + (uint32_t)4;
c->r[4] = c->r[4] + (uint32_t)12;
ST32((c->r[31] + c->r[0]), c->r[5]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_80168954; }
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[5] = 0x50690000u;
c->r[4] = 0x430000u;
 c->r[12] = LD32(c->r[3]);
c->r[6] = c->r[5] + (uint32_t)25460;
c->r[5] = c->r[4] + (uint32_t)28511;
;
;
vc<0x80168990,0x3c>(c);
ST32((c->r[31] + (uint32_t)724), c->r[3]); 
c->r[5] = 0x69630000u;
c->r[4] = 0x436F0000u;
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[6] = c->r[5] + (uint32_t)29746;
c->r[5] = c->r[4] + (uint32_t)24400;
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801689b8,0x3c>(c);
c->r[4] = 0x43750000u;
ST32((c->r[31] + (uint32_t)728), c->r[3]); 
c->r[30] = c->r[4] + (uint32_t)28721;
c->r[26] = 0x0u;
c->r[29] = 0x0u;
c->r[28] = 0x0u;
L_801689D4:
c->r[3] = c->r[29] + (uint32_t)644;
{ int32_t x = (int32_t)c->r[26]; c->r[0] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
 c->r[3] = LD32((c->r[31] + c->r[3]));
{ uint32_t x = c->r[26], y = c->r[30]; uint64_t t = (uint64_t)x + y + 0; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = c->r[0], y = c->r[28]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x801689f4,0x3c>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[0] = c->r[29] + (uint32_t)732;
c->cr[0] = CMPS((int32_t)c->r[26], 5);
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[29] = c->r[29] + (uint32_t)4;
if ((CRB(0))) {  goto L_801689D4; }
c->r[26] = 0x0u;
c->r[29] = 0x0u;
c->r[30] = 0x0u;
L_80168A1C:
c->r[0] = c->r[30] + (uint32_t)496;
c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = LD32((c->r[31] + c->r[0]));
 c->r[12] = LD32(c->r[4]);
;
;
vc<0x80168a34,0x138>(c);
 c->r[3] = LD8((c->r[1] + (uint32_t)8));
c->r[0] = c->r[29] + (uint32_t)752;
c->r[26] = c->r[26] + (uint32_t)1;
c->r[4] = c->r[29] + (uint32_t)753;
ST8((c->r[31] + c->r[0]), c->r[3]); 
c->r[3] = c->r[29] + (uint32_t)754;
c->r[0] = c->r[29] + (uint32_t)755;
c->cr[0] = CMPS((int32_t)c->r[26], 2);
 c->r[5] = LD8((c->r[1] + (uint32_t)9));
c->r[29] = c->r[29] + (uint32_t)4;
c->r[30] = c->r[30] + (uint32_t)12;
ST8((c->r[31] + c->r[4]), c->r[5]); 
 c->r[4] = LD8((c->r[1] + (uint32_t)10));
ST8((c->r[31] + c->r[3]), c->r[4]); 
 c->r[3] = LD8((c->r[1] + (uint32_t)11));
ST8((c->r[31] + c->r[0]), c->r[3]); 
if ((CRB(0))) {  goto L_80168A1C; }
 c->r[3] = LD32((c->r[31] + (uint32_t)316));
c->r[4] = 0x0u;
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168a90,0xb8>(c);
c->r[4] = 0x73740000u;
ST32((c->r[31] + (uint32_t)760), c->r[3]); 
c->r[30] = c->r[4] + (uint32_t)21552;
c->r[26] = 0x0u;
c->r[29] = 0x0u;
c->r[28] = 0x4265u;
L_80168AAC:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
{ int32_t x = (int32_t)c->r[26]; c->r[0] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
{ uint32_t x = c->r[26], y = c->r[30]; uint64_t t = (uint64_t)x + y + 0; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[12] = LD32(c->r[3]);
{ uint32_t x = c->r[0], y = c->r[28]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
;
;
vc<0x80168ac8,0x3c>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[0] = c->r[29] + (uint32_t)764;
c->cr[0] = CMPS((int32_t)c->r[26], 7);
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[29] = c->r[29] + (uint32_t)4;
if ((CRB(0))) {  goto L_80168AAC; }
c->r[3] = 0x73740000u;
c->r[26] = 0x0u;
c->r[30] = c->r[3] + (uint32_t)19504;
c->r[29] = 0x0u;
c->r[28] = 0x4265u;
L_80168AF8:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
{ int32_t x = (int32_t)c->r[26]; c->r[0] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
{ uint32_t x = c->r[26], y = c->r[30]; uint64_t t = (uint64_t)x + y + 0; uint32_t r = (uint32_t)t; c->r[6] = r; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[12] = LD32(c->r[3]);
{ uint32_t x = c->r[0], y = c->r[28]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[5] = r; c->xer_ca = (uint8_t)(t >> 32); }
;
;
vc<0x80168b14,0x3c>(c);
c->r[26] = c->r[26] + (uint32_t)1;
c->r[0] = c->r[29] + (uint32_t)792;
c->cr[0] = CMPS((int32_t)c->r[26], 7);
ST32((c->r[31] + c->r[0]), c->r[3]); 
c->r[29] = c->r[29] + (uint32_t)4;
if ((CRB(0))) {  goto L_80168AF8; }
c->r[0] = 0x0u;
c->r[3] = c->r[31];
SceneCourseSelect::mCup=c->r[0];
SceneCourseSelect::mCourse=c->r[0];
ST32((c->r[31] + (uint32_t)820), c->r[0]); 
c->lr = 0x80168B48u; f80168B60(c);
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
return;
}
static void f80168B60(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[0] = 0x2Au;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_80168B8C:
c->r[0] = c->r[3] + (uint32_t)20;
c->r[3] = c->r[3] + (uint32_t)12;
{ uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_80168B8C; }
c->r[0] = 0x4u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_80168BAC:
c->r[0] = c->r[3] + (uint32_t)524;
c->r[3] = c->r[3] + (uint32_t)12;
{ uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_80168BAC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = 0x2u;
c->r[3] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)572); STF32(ea, c->f[0].d); } 
c->ctr = c->r[0];
L_80168BD0:
c->r[0] = c->r[3] + (uint32_t)584;
c->r[3] = c->r[3] + (uint32_t)12;
{ uint32_t ea = (c->r[30] + c->r[0]); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_80168BD0; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[4] = 0x0u;
c->r[0] = 0xAu;
c->f[0].d=c->ps1[0]=0x1.2c00000000000p+9;
{ uint32_t ea = (c->r[30] + (uint32_t)608); STF32(ea, c->f[1].d); } 
c->r[5] = 0x0u;
c->r[3] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)620); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)632); STF32(ea, c->f[1].d); } 
ST32((c->r[30] + (uint32_t)824), c->r[4]); 
ST32((c->r[30] + (uint32_t)828), c->r[4]); 
ST32((c->r[30] + (uint32_t)832), c->r[4]); 
ST32((c->r[30] + (uint32_t)836), c->r[4]); 
ST32((c->r[30] + (uint32_t)840), c->r[4]); 
ST32((c->r[30] + (uint32_t)844), c->r[4]); 
ST32((c->r[30] + (uint32_t)848), c->r[0]); 
ST32((c->r[30] + (uint32_t)836), c->r[4]); 
ST32((c->r[30] + (uint32_t)852), c->r[4]); 
{ uint32_t ea = (c->r[30] + (uint32_t)856); STF32(ea, c->f[0].d); } 
goto L_80168C4C;
L_80168C30:
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[5] = c->r[5] + (uint32_t)1;
 { uint32_t ea = (c->r[4] + (uint32_t)664); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[3] + (uint32_t)8;
{ uint32_t ea = (c->r[4] + (uint32_t)860); STF32(ea, c->f[0].d); } 
 { uint32_t ea = (c->r[4] + (uint32_t)668); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)864); STF32(ea, c->f[0].d); } 
L_80168C4C:
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80168C30; }
c->r[4] = 0x0u;
;
ST32((c->r[30] + (uint32_t)900), c->r[4]); 
c->r[31]=hp(&gRaceInfo);
ST32((c->r[30] + (uint32_t)904), c->r[4]); 
ST32((c->r[30] + (uint32_t)908), c->r[4]); 
ST32((c->r[30] + (uint32_t)916), c->r[4]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80168C90; }
 c->r[3] = LD32((c->r[30] + (uint32_t)40));
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80168C98;
L_80168C90:
 c->r[3] = LD32((c->r[30] + (uint32_t)40));
ST8((c->r[3] + (uint32_t)176), c->r[4]); 
L_80168C98:
 c->r[3] = LD32((c->r[30] + (uint32_t)76));
c->r[0] = 0x0u;
c->f[31].d=c->ps1[31]=0x1.0000000000000p+0;
c->r[28] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
c->r[29] = 0x0u;
 c->r[3] = LD32((c->r[30] + (uint32_t)64));
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80168CE4;
L_80168CBC:
c->r[0] = c->r[29] + (uint32_t)644;
 c->r[3] = LD32((c->r[30] + c->r[0]));
{ uint32_t ea = (c->r[3] + (uint32_t)204); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)208); STF32(ea, c->f[31].d); } 
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168cd8,0x2c>(c);
c->r[28] = c->r[28] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
L_80168CE4:
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[28], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80168CBC; }
c->r[0] = 0x3u;
;
ST32((c->r[30] + (uint32_t)912), c->r[0]); 
c->r[4]=hp(&gSystemRecord);
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168D18; }
 c->r[3] = LD32((c->r[30] + (uint32_t)912));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[30] + (uint32_t)912), c->r[0]); 
L_80168D18:
 c->r[0] = LD16((c->r[4] + (uint32_t)6));
c->r[0] = c->r[0] & 0x10u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80168D30; }
 c->r[3] = LD32((c->r[30] + (uint32_t)912));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[30] + (uint32_t)912), c->r[0]); 
L_80168D30:
 if(ddSoloVS163){ST32(c->r[30]+912,4);goto L_80168D88;}
 c->r[0] = LD32((c->r[31] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80168D58; }
if ((!CRB(0))) { goto L_80168D4C; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(0))) { goto L_80168D88; }
goto L_80168DDC;
L_80168D4C:
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(0))) { goto L_80168DDC; }
goto L_80168D88;
L_80168D58:
 c->r[0] = LD32((c->r[30] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80168D70; }
c->r[0] = 0x0u;
SceneCourseSelect::mCup=c->r[0];
SceneCourseSelect::mCourse=c->r[0];
L_80168D70:
c->r[0] = 0x1u;
c->r[4] = 0x6u;
ST32((c->r[30] + (uint32_t)820), c->r[0]); 
c->r[3]=hp(MenuTitleLine::ptr());
c->lr = 0x80168D84u; f801E73A0(c);
goto L_80168DDC;
L_80168D88:
 c->r[0] = LD32((c->r[30] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80168DA0; }
c->r[0] = 0x0u;
SceneCourseSelect::mCup=c->r[0];
SceneCourseSelect::mCourse=c->r[0];
L_80168DA0:
c->r[0] = 0x2u;
c->r[4] = 0x4u;
ST32((c->r[30] + (uint32_t)820), c->r[0]); 
c->r[3]=hp(MenuTitleLine::ptr());
c->lr = 0x80168DB4u; f801E73A0(c);
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_80168DDC; }
c->r[0] = 0x4u;
ST32((c->r[30] + (uint32_t)912), c->r[0]); 
c->r[0]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(2))) { goto L_80168DDC; }
c->r[0] = 0x0u;
SceneCourseSelect::mCup=c->r[0];
L_80168DDC:
c->f[6].d=c->ps1[6]=0x1.b000000000000p+8;
c->r[7] = 0x0u;
c->f[5].d=c->ps1[5]=0x1.0000000000000p+1;
c->r[3] = 0x0u;
c->f[4].d=0x1.0000080000000p+52;
c->r[4] = 0x0u;
c->f[2].d=c->ps1[2]=0x1.5400000000000p+6;
c->r[5] = 0x43300000u;
c->f[0].d=c->ps1[0]=0x1.1800000000000p+7;
goto L_80168E54;
L_80168E04:
c->r[6] = c->r[0] ^ 0x80000000u;
c->r[0] = c->r[4] + (uint32_t)1;
ST32((c->r[1] + (uint32_t)12), c->r[6]); 
c->r[0] = c->r[0] ^ 0x80000000u;
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[6] = r; }
c->r[7] = c->r[7] + (uint32_t)1;
ST32((c->r[1] + (uint32_t)8), c->r[5]); 
c->r[3] = c->r[3] + (uint32_t)8;
c->r[4] = c->r[4] + (uint32_t)2;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;   }
ST32((c->r[1] + (uint32_t)16), c->r[5]); 
{ double v = (double)(float)(c->f[5].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;   }
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[6].d / c->f[3].d); c->f[3].d = v; c->ps1[3] = v;   }
{ double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;   }
{ uint32_t ea = (c->r[6] + (uint32_t)664); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)668); STF32(ea, c->f[0].d); } 
L_80168E54:
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[7], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80168E04; }
c->r[5] = 0x0u;
c->r[3] = 0x0u;
goto L_80168E88;
L_80168E6C:
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[5] = c->r[5] + (uint32_t)1;
 { uint32_t ea = (c->r[4] + (uint32_t)664); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[3] + (uint32_t)8;
{ uint32_t ea = (c->r[4] + (uint32_t)860); STF32(ea, c->f[0].d); } 
 { uint32_t ea = (c->r[4] + (uint32_t)668); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)864); STF32(ea, c->f[0].d); } 
L_80168E88:
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80168E6C; }
c->r[3] = c->r[30];
c->lr = 0x80168E9Cu; f8016A584(c);
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
return;
}
static void f80168EB8(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
;
c->r[5]=hp(c->rt->seq);
c->r[4]=hp(&gSequenceInfo);
c->r[30] = c->r[3];
 c->r[0] = LD8((c->r[4] + (uint32_t)40));
 c->r[29] = LD32((c->r[5] + (uint32_t)64));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80168F04; }
c->r[29] = 0xCu;
L_80168F04:
c->r[0] = 0x0u;
c->cr[0] = CMPS((int32_t)c->r[29], 11);
ST8((c->r[4] + (uint32_t)40), c->r[0]); 
if ((!CRB(2))) { goto L_80168F20; }
c->r[3] = c->r[30];
c->lr = 0x80168F1Cu; f80168B60(c);
goto L_80169120;
L_80168F20:
c->r[3]=hp(GetGameAudioMain());
c->lr = 0x80168F28u; f801154C8(c);
c->r[0] = c->r[3] + 0xFF000000u;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((CRB(2))) { goto L_80168F44; }
c->r[4] = 0x1000000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)1;
c->lr = 0x80168F44u; f80115140(c);
L_80168F44:
c->r[3] = c->r[30];
c->lr = 0x80168F4Cu; f80168B60(c);
 c->r[0] = LD32((c->r[30] + (uint32_t)828));
ST32((c->r[30] + (uint32_t)824), c->r[0]); 
ST32((c->r[30] + (uint32_t)848), c->r[29]); 
 c->r[0] = LD32((c->r[30] + (uint32_t)848));
c->cr[0] = CMPS((int32_t)c->r[0], 12);
if ((CRB(2))) { goto L_80168F6C; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(2))) { goto L_8016900C; }
L_80168F6C:
c->r[5] = 0x1u;
;
ST32((c->r[30] + (uint32_t)848), c->r[5]); 
c->r[4]=hp(&gSequenceInfo);
c->r[31] = 0x0u;
c->f[29].d=c->ps1[29]=0x0.0p+0;
 c->r[3] = LD32((c->r[4] + (uint32_t)144));
c->r[28] = 0x0u;
 c->r[0] = LD32((c->r[4] + (uint32_t)148));
c->r[29] = 0x0u;
SceneCourseSelect::mCup=c->r[3];
c->f[30].d=c->ps1[30]=0x1.2d00000000000p+8;
SceneCourseSelect::mCourse=c->r[0];
c->f[31].d=c->ps1[31]=0x1.1800000000000p+7;
ST32((c->r[30] + (uint32_t)908), c->r[31]); 
ST32((c->r[30] + (uint32_t)900), c->r[5]); 
goto L_80168FF8;
L_80168FB0:
c->r[0]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[28]);
if ((CRB(2))) { goto L_80168FE0; }
c->r[0] = c->r[31] + (uint32_t)644;
 c->r[3] = LD32((c->r[30] + c->r[0]));
{ uint32_t ea = (c->r[3] + (uint32_t)204); STF32(ea, c->f[29].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)208); STF32(ea, c->f[29].d); } 
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80168fd8,0x2c>(c);
goto L_80168FEC;
L_80168FE0:
{ uint32_t x = c->r[30], y = c->r[29], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)860); STF32(ea, c->f[30].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)864); STF32(ea, c->f[31].d); } 
L_80168FEC:
c->r[28] = c->r[28] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)8;
c->r[31] = c->r[31] + (uint32_t)4;
L_80168FF8:
 c->r[0] = LD32((c->r[30] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[28], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80168FB0; }
c->f[0].d=c->ps1[0]=0x1.2000000000000p+3;
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
L_8016900C:
c->r[3]=hp(c->rt->seq);
 c->r[4] = LD32((c->r[30] + (uint32_t)848));
c->lr = 0x80169018u; f801D98AC(c);
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169048; }
;
c->r[0]=LD32(hp(&gSystemRecord));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80169048; }
c->r[3]=hp(c->rt->seq);
c->r[4] = 0x7u;
c->lr = 0x80169048u; f801D98AC(c);
L_80169048:
c->r[31] = 0x0u;
c->r[29] = 0x0u;
L_80169050:
c->r[5]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[5], 4);
if ((!CRB(2))) { goto L_801690A0; }
c->r[0] = c->r[29] + (uint32_t)724;
 c->r[5] = LD32((c->r[30] + (uint32_t)852));
 c->r[3] = LD32((c->r[30] + c->r[0]));
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[6] = (uint32_t)((int32_t)c->r[5] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[4]=hp(image+0x430);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[4], y = c->r[6], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x80169098,0x114>(c);
goto L_801690DC;
L_801690A0:
c->r[3] = c->r[29] + (uint32_t)724;
c->r[0]=SceneCourseSelect::mCourse;
 c->r[3] = LD32((c->r[30] + c->r[3]));
;
c->r[6] = (uint32_t)((int32_t)c->r[5] * 48);
c->r[5] = 0x0u;
 c->r[12] = LD32(c->r[3]);
c->r[4]=hp(image+0x430);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[4], y = c->r[6], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x801690d8,0x114>(c);
L_801690DC:
c->r[31] = c->r[31] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 2);
if ((CRB(0))) {  goto L_80169050; }
c->r[3] = c->r[30];
c->lr = 0x801690F4u; f8016AC0C(c);
c->r[3] = c->r[30];
c->lr = 0x801690FCu; f8016A584(c);
c->r[3]=hp(System::getDisplay());
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80169120; }
 c->r[12] = LD32(c->r[3]);
c->r[4] = 0xFu;
;
;
vc<0x8016911c,0xc>(c);
L_80169120:
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
return;
}
static void f801691E8(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[28] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016920c,0x14>(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3]=hp(MenuBackground::ptr());
c->f[2].u = c->f[1].u;
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
c->lr = 0x80169224u; f80030F4C(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3]=hp(MenuTitleLine::ptr());
c->f[2].u = c->f[1].u;
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
c->r[3] = c->r[3] + (uint32_t)8;
c->lr = 0x8016923Cu; f80030F4C(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
 c->r[3] = LD32((c->r[28] + (uint32_t)636));
c->f[2].u = c->f[1].u;
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
c->lr = 0x80169250u; f80030F4C(c);
c->r[29] = 0x0u;
c->r[31] = 0x0u;
c->r[30] = 0x0u;
goto L_8016929C;
L_80169260:
c->r[0]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[29]);
if ((CRB(2))) { goto L_80169290; }
{ uint32_t x = c->r[28], y = c->r[30], r = x + y; c->r[4] = r; }
c->r[0] = c->r[31] + (uint32_t)644;
 { uint32_t ea = (c->r[28] + (uint32_t)856); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)860); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[28] + c->r[0]));
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
 { uint32_t ea = (c->r[4] + (uint32_t)864); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
c->lr = 0x80169290u; f80030F4C(c);
L_80169290:
c->r[29] = c->r[29] + (uint32_t)1;
c->r[31] = c->r[31] + (uint32_t)4;
c->r[30] = c->r[30] + (uint32_t)8;
L_8016929C:
 c->r[0] = LD32((c->r[28] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[29], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80169260; }
c->r[0]=SceneCourseSelect::mCup;
 { uint32_t ea = (c->r[28] + (uint32_t)856); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
 c->r[3] = LD32((c->r[28] + (uint32_t)640));
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[5] = r; }
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
 { uint32_t ea = (c->r[5] + (uint32_t)860); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)864); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
c->lr = 0x801692D0u; f80030F4C(c);
c->r[0]=SceneCourseSelect::mCup;
 { uint32_t ea = (c->r[28] + (uint32_t)856); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = ROTL(c->r[0], 3) & 0xFFFFFFF8u;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[28], y = c->r[3], r = x + y; c->r[5] = r; }
 c->r[4] = LD32((c->r[28] + (uint32_t)4));
 { uint32_t ea = (c->r[5] + (uint32_t)860); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[3] = LD32((c->r[3] + (uint32_t)644));
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;   }
 { uint32_t ea = (c->r[5] + (uint32_t)864); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x80169300u; f80030F4C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
return;
}
static void f80169314(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)824));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80169368; }
if ((!CRB(0))) { goto L_80169348; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80169358; }
if ((!CRB(0))) { goto L_80169360; }
goto L_8016937C;
L_80169348:
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((CRB(2))) { goto L_80169378; }
if ((!CRB(0))) { goto L_8016937C; }
goto L_80169370;
L_80169358:
c->lr = 0x8016935Cu; f80169A14(c);
goto L_8016937C;
L_80169360:
c->lr = 0x80169364u; f80169BD8(c);
goto L_8016937C;
L_80169368:
c->lr = 0x8016936Cu; f8016A25C(c);
goto L_8016937C;
L_80169370:
c->lr = 0x80169374u; f8016A3D4(c);
goto L_8016937C;
L_80169378:
c->lr = 0x8016937Cu; f8016A454(c);
L_8016937C:
c->r[3]=hp(MenuBackground::ptr());
c->lr = 0x80169384u; f801E71A8(c);
c->r[3]=hp(MenuTitleLine::ptr());
c->lr = 0x8016938Cu; f801E748C(c);
 { uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801693B4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[0].d); } 
L_801693B4:
 { uint32_t ea = (c->r[31] + (uint32_t)164); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801693DC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
L_801693DC:
 { uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)176); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169404; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)176); STF32(ea, c->f[0].d); } 
L_80169404:
 { uint32_t ea = (c->r[31] + (uint32_t)188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)188); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016942C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)188); STF32(ea, c->f[0].d); } 
L_8016942C:
 { uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169454; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
L_80169454:
 { uint32_t ea = (c->r[31] + (uint32_t)212); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)212); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016947C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)212); STF32(ea, c->f[0].d); } 
L_8016947C:
 { uint32_t ea = (c->r[31] + (uint32_t)224); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)224); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801694A4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)224); STF32(ea, c->f[0].d); } 
L_801694A4:
 { uint32_t ea = (c->r[31] + (uint32_t)236); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)236); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801694CC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)236); STF32(ea, c->f[0].d); } 
L_801694CC:
 { uint32_t ea = (c->r[31] + (uint32_t)248); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)248); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801694F4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)248); STF32(ea, c->f[0].d); } 
L_801694F4:
 { uint32_t ea = (c->r[31] + (uint32_t)260); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)260); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016951C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)260); STF32(ea, c->f[0].d); } 
L_8016951C:
 { uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169544; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
L_80169544:
 { uint32_t ea = (c->r[31] + (uint32_t)284); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016956C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[0].d); } 
L_8016956C:
 { uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169594; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
L_80169594:
 { uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801695BC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
L_801695BC:
 { uint32_t ea = (c->r[31] + (uint32_t)524); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_801695E4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); } 
L_801695E4:
 { uint32_t ea = (c->r[31] + (uint32_t)536); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.e000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)536); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016960C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)536); STF32(ea, c->f[0].d); } 
L_8016960C:
 { uint32_t ea = (c->r[31] + (uint32_t)548); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)548); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169634; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)548); STF32(ea, c->f[0].d); } 
L_80169634:
 { uint32_t ea = (c->r[31] + (uint32_t)560); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)560); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016965C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)560); STF32(ea, c->f[0].d); } 
L_8016965C:
 { uint32_t ea = (c->r[31] + (uint32_t)584); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)584); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169684; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)584); STF32(ea, c->f[0].d); } 
L_80169684:
c->r[0] = 0x2Au;
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_80169690:
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = LD32((c->r[4] + (uint32_t)12));
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_80169690; }
c->r[0] = 0x4u;
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_801696B4:
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[4] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = LD32((c->r[4] + (uint32_t)516));
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_801696B4; }
 { uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x2u;
 c->r[4] = LD32((c->r[31] + (uint32_t)564));
c->r[3] = 0x0u;
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->ctr = c->r[0];
L_801696E4:
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[3] = c->r[3] + (uint32_t)12;
 { uint32_t ea = (c->r[4] + (uint32_t)584); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = LD32((c->r[4] + (uint32_t)576));
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_801696E4; }
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->lr = 0x80169704u; f80031774(c);
 { uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8016972C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); } 
L_8016972C:
 { uint32_t ea = (c->r[31] + (uint32_t)620); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.e000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[1].d); } 
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80169754; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); } 
L_80169754:
 { uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)600));
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); } 
 { uint32_t ea = (c->r[31] + (uint32_t)620); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)612));
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); } 
 { uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)624));
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); } 
 c->r[3] = LD32((c->r[31] + (uint32_t)640));
c->lr = 0x80169780u; f80031774(c);
c->f[3].d=c->ps1[3]=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
if ((CRB(2))) { goto L_801697AC; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+4;
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_801697AC; }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[3].d); } 
L_801697AC:
 c->r[0] = LD32((c->r[31] + (uint32_t)840));
c->cr[0] = CMPS((int32_t)c->r[0], 21);
if ((!CRB(0))) { goto L_801697DC; }
c->r[3] = c->r[0] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)596); STF32(ea, c->f[0].d); } 
goto L_80169868;
L_801697DC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)596); STF32(ea, c->f[0].d); } 
c->r[4]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(2))) { goto L_80169830; }
 c->r[4] = LD32((c->r[31] + (uint32_t)852));
;
 c->r[3] = LD32((c->r[31] + (uint32_t)728));
c->r[6]=hp(image+0x430);
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x80169828,0x114>(c);
goto L_80169868;
L_80169830:
 c->r[3] = LD32((c->r[31] + (uint32_t)728));
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[6]=hp(image+0x430);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x80169864,0x114>(c);
L_80169868:
 c->r[3] = LD32((c->r[31] + (uint32_t)836));
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)836), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169A00; }
 c->r[3] = LD32((c->r[31] + (uint32_t)840));
c->r[0] = c->r[3] + (uint32_t)1;
c->cr[0] = CMPS((int32_t)c->r[0], 90);
ST32((c->r[31] + (uint32_t)840), c->r[0]); 
if ((CRB(0))) { goto L_80169940; }
c->r[3]=SceneCourseSelect::mCourse;
c->r[0] = 0x0u;
c->r[4] = c->r[3] + (uint32_t)1;
c->r[3] = ROTL(c->r[4], 30) & 0xC0000000u;
c->r[4] = ROTL(c->r[4], 1) & 0x1u;
{ uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[3] = r; }
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFFu;
{ uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[3] = r; }
SceneCourseSelect::mCourse=c->r[3];
ST32((c->r[31] + (uint32_t)840), c->r[0]); 
c->r[4]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(2))) { goto L_80169908; }
 c->r[4] = LD32((c->r[31] + (uint32_t)852));
;
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
c->r[6]=hp(image+0x430);
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x80169900,0x114>(c);
goto L_80169940;
L_80169908:
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[6]=hp(image+0x430);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x8016993c,0x114>(c);
L_80169940:
 c->r[3] = LD32((c->r[31] + (uint32_t)844));
c->r[0] = c->r[3] + (uint32_t)1;
c->cr[0] = CMPS((int32_t)c->r[0], 360);
ST32((c->r[31] + (uint32_t)844), c->r[0]); 
if ((CRB(0))) { goto L_80169A00; }
 c->r[3] = LD32((c->r[31] + (uint32_t)852));
c->r[0] = 0x0u;
c->r[4] = c->r[3] + (uint32_t)1;
c->r[3] = ROTL(c->r[4], 30) & 0xC0000000u;
c->r[4] = ROTL(c->r[4], 1) & 0x1u;
{ uint32_t x = ~c->r[4], y = c->r[3], r = y - c->r[4]; c->r[3] = r; }
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFFu;
{ uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[3] = r; }
ST32((c->r[31] + (uint32_t)852), c->r[3]); 
ST32((c->r[31] + (uint32_t)844), c->r[0]); 
c->r[4]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(2))) { goto L_801699C8; }
 c->r[4] = LD32((c->r[31] + (uint32_t)852));
;
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
c->r[6]=hp(image+0x430);
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x801699c0,0x114>(c);
goto L_80169A00;
L_801699C8:
 c->r[3] = LD32((c->r[31] + (uint32_t)724));
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[6]=hp(image+0x430);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x801699fc,0x114>(c);
L_80169A00:
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
return;
}
static void f80169A14(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)836));
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((!CRB(0))) { goto L_80169B8C; }
 c->r[3] = LD32((c->r[31] + (uint32_t)28));
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)836));
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((!CRB(0))) { goto L_80169A6C; }
c->r[3] = c->r[0] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
L_80169A6C:
 c->r[3] = LD32((c->r[31] + (uint32_t)836));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
c->f[3].d=c->ps1[3]=0x1.2c00000000000p+9;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)856); STF32(ea, c->f[0].d); } 
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169B0C; }
c->r[3]=hp(MenuTitleLine::ptr());
c->r[4] = 0x6u;
c->lr = 0x80169ABCu; f801E73A0(c);
 c->r[5] = LD32((c->r[31] + (uint32_t)76));
c->r[0] = 0x1u;
c->r[4] = 0x6E640000u;
c->r[3] = 0x4E0000u;
ST8((c->r[5] + (uint32_t)176), c->r[0]); 
c->r[6] = c->r[4] + (uint32_t)28525;
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[5] = c->r[3] + (uint32_t)21089;
 c->r[3] = LD32((c->r[31] + (uint32_t)64));
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x80169afc,0x3c>(c);
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80169BB4;
L_80169B0C:
c->r[3]=hp(MenuTitleLine::ptr());
c->r[4] = 0x4u;
c->lr = 0x80169B18u; f801E73A0(c);
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80169B5C; }
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[5] = 0x6E640000u;
c->r[4] = 0x4E0000u;
 c->r[12] = LD32(c->r[3]);
c->r[6] = c->r[5] + (uint32_t)28525;
c->r[5] = c->r[4] + (uint32_t)21089;
;
;
vc<0x80169b4c,0x3c>(c);
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80169BB4;
L_80169B5C:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[5] = 0x6E640000u;
c->r[4] = 0x4E0000u;
 c->r[12] = LD32(c->r[3]);
c->r[6] = c->r[5] + (uint32_t)28525;
c->r[5] = c->r[4] + (uint32_t)21089;
;
;
vc<0x80169b7c,0x3c>(c);
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80169BB4;
L_80169B8C:
 c->r[4] = LD32((c->r[31] + (uint32_t)824));
c->r[3] = 0x1u;
c->r[0] = 0x0u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST32((c->r[31] + (uint32_t)828), c->r[4]); 
ST32((c->r[31] + (uint32_t)824), c->r[3]); 
ST32((c->r[31] + (uint32_t)836), c->r[0]); 
ST32((c->r[31] + (uint32_t)840), c->r[0]); 
ST32((c->r[31] + (uint32_t)844), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)856); STF32(ea, c->f[0].d); } 
L_80169BB4:
c->f[1].d=c->ps1[1]=0x1.4000000000000p+3;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)596); STF32(ea, c->f[0].d); } 
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
return;
}
static void f80169BD8(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80169C48; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_80169C48; }
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80169C48; }
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[5] = 0x6E640000u;
c->r[4] = 0x4E0000u;
 c->r[12] = LD32(c->r[3]);
c->r[6] = c->r[5] + (uint32_t)28525;
c->r[5] = c->r[4] + (uint32_t)21089;
;
;
vc<0x80169c38,0x3c>(c);
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_80169C74;
L_80169C48:
 c->r[3] = LD32((c->r[31] + (uint32_t)636));
c->r[5] = 0x6E640000u;
c->r[4] = 0x4E0000u;
 c->r[12] = LD32(c->r[3]);
c->r[6] = c->r[5] + (uint32_t)28525;
c->r[5] = c->r[4] + (uint32_t)21089;
;
;
vc<0x80169c68,0x3c>(c);
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_80169C74:
 c->r[3] = LD32((c->r[31] + (uint32_t)916));
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_80169D48; }
 c->r[0] = LD32((c->r[31] + (uint32_t)904));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_80169FB0; }
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)916), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80169D1C; }
if ((!CRB(0))) { goto L_80169FB0; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_80169CB0; }
goto L_80169FB0;
L_80169CB0:
;
c->r[4] = 0x0u;
c->r[3]=hp(gpaGamePad);
 c->r[3] = LD32(c->r[3]);
 c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->r[0] = c->r[3] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169CD8; }
c->r[0] = c->r[3] & 0x40u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169CD8; }
c->r[4] = 0x1u;
L_80169CD8:
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80169CEC; }
 c->r[0] = LD32((c->r[31] + (uint32_t)916));
c->cr[0] = CMPS((int32_t)c->r[0], 30);
if ((!CRB(0))) { goto L_80169CF8; }
L_80169CEC:
c->r[3] = c->r[31];
c->lr = 0x80169CF4u; f8016B51C(c);
goto L_80169FB0;
L_80169CF8:
c->r[3] = c->r[31];
c->lr = 0x80169D00u; f80169FCC(c);
c->r[4] = 0x20000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)40;
c->lr = 0x80169D10u; f80115EA4(c);
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)916), c->r[0]); 
goto L_80169FB0;
L_80169D1C:
 c->r[0] = LD32((c->r[31] + (uint32_t)916));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_80169D34; }
c->r[3] = c->r[31];
c->lr = 0x80169D30u; f8016B51C(c);
goto L_80169FB0;
L_80169D34:
c->r[3] = c->r[31];
c->lr = 0x80169D3Cu; f80169FCC(c);
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)916), c->r[0]); 
goto L_80169FB0;
L_80169D48:
 c->r[0] = LD32((c->r[31] + (uint32_t)904));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_80169FB0; }
c->f[1].d=c->ps1[1]=0x1.4000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_80169FB0; }
;
;
c->r[6]=LD32(hp(gpaGamePad));
c->r[4]=hp(&gRaceInfo);
 c->r[5] = LD32((c->r[6] + (uint32_t)28));
c->r[0] = (c->r[5] & 0x100u)||(gRaceInfo.getRaceMode()!=TIME_ATTACK&&(ddEdges&4)); SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169DD0; }
c->r[3]=hp(System::getDisplay());
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[0] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169DD0; }
c->r[3] = c->r[31];
c->lr = 0x80169D9Cu; f80169FCC(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80169DBC; }
c->r[4] = 0x20000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)2;
c->lr = 0x80169DB8u; f80115EA4(c); ddARMStart(gRaceInfo.getRaceMode()!=TIME_ATTACK&&(ddEdges&4)); ddBeginConfirm192();
goto L_80169FB0;
L_80169DBC:
c->r[4] = 0x20000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)3;
c->lr = 0x80169DCCu; f80115EA4(c);
goto L_80169FB0;
L_80169DD0:
c->r[0] = c->r[5] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169DF8; }
c->r[3]=hp(System::getDisplay());
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[0] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169DF8; }
c->r[3] = c->r[31];
c->lr = 0x80169DF4u; f8016A1D8(c);
goto L_80169FB0;
L_80169DF8:
 c->r[3] = LD32((c->r[6] + (uint32_t)48));
 if(LD32(c->r[31]+900)==0&&LD32(c->r[31]+912)==5&&(c->r[3]&0xc000000)){
    static int homeColumn=2;
    if(SceneCourseSelect::mCup<4){homeColumn=SceneCourseSelect::mCup;SceneCourseSelect::mCup=4;}
    else SceneCourseSelect::mCup=homeColumn;
    c->r[3]=hp(GetGameAudioMain());c->r[4]=0x20000u;
    c->lr=0x80169ECCu;f80115EA4(c);
    SceneCourseSelect::mCourse=0;
    ST32(c->r[31]+852,0);ST32(c->r[31]+840,0);ST32(c->r[31]+844,0);STF32(c->r[31]+20,11.f);
    goto L_80169FB0;
 }
c->r[0] = c->r[3] & 0x8000000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169E54; }
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80169FB0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169FB0; }
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0x20000u;
c->lr = 0x80169E28u; f80115EA4(c);
c->r[3]=SceneCourseSelect::mCourse;
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
c->r[3] = c->r[3] + (uint32_t)3;
c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
c->r[3] = ROTL(c->r[3], 1) & 0x1u;
{ uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
SceneCourseSelect::mCourse=c->r[0];
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80169FB0;
L_80169E54:
c->r[0] = c->r[3] & 0x4000000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169EAC; }
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80169FB0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_80169FB0; }
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0x20000u;
c->lr = 0x80169E80u; f80115EA4(c);
c->r[3]=SceneCourseSelect::mCourse;
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
c->r[3] = c->r[3] + (uint32_t)1;
c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
c->r[3] = ROTL(c->r[3], 1) & 0x1u;
{ uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
SceneCourseSelect::mCourse=c->r[0];
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80169FB0;
L_80169EAC:
c->r[0] = c->r[3] & 0x1000000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169F0C; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_80169FB0; }
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0x20000u;
c->lr = 0x80169ECCu; f80115EA4(c);
 c->r[5] = LD32((c->r[31] + (uint32_t)912));
c->r[0] = 0x0u;
c->r[3]=SceneCourseSelect::mCup;
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
{ uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
c->r[4] = c->r[3] + (uint32_t)-1;
{ int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[5]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[3] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
{ int64_t p = (int64_t)(int32_t)c->r[3] * (int32_t)c->r[5]; c->r[3] = (uint32_t)p; }
{ uint32_t x = ~c->r[3], y = c->r[4], r = y - c->r[3]; c->r[3] = r; }
SceneCourseSelect::mCup=c->r[3];
ST32((c->r[31] + (uint32_t)852), c->r[0]); 
SceneCourseSelect::mCourse=c->r[0];
ST32((c->r[31] + (uint32_t)840), c->r[0]); 
ST32((c->r[31] + (uint32_t)844), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80169FB0;
L_80169F0C:
c->r[0] = c->r[3] & 0x2000000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169F68; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_80169FB0; }
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0x20000u;
c->lr = 0x80169F2Cu; f80115EA4(c);
c->r[3]=SceneCourseSelect::mCup;
c->r[0] = 0x0u;
 c->r[4] = LD32((c->r[31] + (uint32_t)912));
c->r[5] = c->r[3] + (uint32_t)1;
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
{ int32_t x = (int32_t)c->r[5], y = (int32_t)c->r[4]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[3] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
{ int64_t p = (int64_t)(int32_t)c->r[3] * (int32_t)c->r[4]; c->r[3] = (uint32_t)p; }
{ uint32_t x = ~c->r[3], y = c->r[5], r = y - c->r[3]; c->r[3] = r; }
SceneCourseSelect::mCup=c->r[3];
ST32((c->r[31] + (uint32_t)852), c->r[0]); 
SceneCourseSelect::mCourse=c->r[0];
ST32((c->r[31] + (uint32_t)840), c->r[0]); 
ST32((c->r[31] + (uint32_t)844), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80169FB0;
L_80169F68:
 c->r[3] = LD32((c->r[6] + (uint32_t)24));
c->r[0] = c->r[3] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169FB0; }
c->r[0] = c->r[3] & 0x40u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80169FB0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_80169FB0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80169F9C; }
if ((CRB(0))) { goto L_80169FB0; }
goto L_80169FB0;
L_80169F9C:
 c->r[0] = LD32((c->r[4] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_80169FB0; }
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)916), c->r[0]); 
L_80169FB0:
c->r[3] = c->r[31];
c->lr = 0x80169FB8u; f8016A584(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
static void f80169FCC(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_8016A1B4; }
c->f[1].d=c->ps1[1]=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_8016A1C4; }
;
c->r[30]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[30] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A020; }
;
c->r[0]=LD32(hp(&gSystemRecord));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016A050; }
L_8016A020:
c->r[3]=hp(System::getDisplay());
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_8016A044; }
 c->r[12] = LD32(c->r[3]);
c->r[4] = 0xFu;
;
;
vc<0x8016a040,0x10>(c);
L_8016A044:
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0xFu;
c->lr = 0x8016A050u; f80116900(c);
L_8016A050:
 c->r[0] = LD32((c->r[30] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A090; }
;
c->r[0]=LD32(hp(&gSystemRecord));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8016A090; }
c->r[0] = 0x3u;
;
ST32((c->r[31] + (uint32_t)832), c->r[0]); 
c->r[4] = 0x7u;
c->r[3]=hp(&gSequenceInfo);
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)848), c->r[4]); 
ST8((c->r[3] + (uint32_t)52), c->r[0]); 
goto L_8016A098;
L_8016A090:
c->r[0] = 0x4u;
ST32((c->r[31] + (uint32_t)832), c->r[0]); 
L_8016A098:
c->r[0] = 0x2u;
c->r[3] = 0x1u;
ST32((c->r[31] + (uint32_t)824), c->r[0]); 
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)828), c->r[3]); 
ST32((c->r[31] + (uint32_t)836), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A128; }
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LDS16((c->r[3] + (uint32_t)34));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(0))) { goto L_8016A0F0; }
c->r[0]=SceneCourseSelect::mCup;
;
c->r[3]=hp(image+0x430);
c->r[4] = 0x2u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
 c->r[3] = LD32((c->r[3] + c->r[0]));
c->lr = 0x8016A0ECu; f801CEBAC(c);
goto L_8016A10C;
L_8016A0F0:
c->r[0]=SceneCourseSelect::mCup;
;
c->r[3]=hp(image+0x430);
c->r[4] = 0x1u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
 c->r[3] = LD32((c->r[3] + c->r[0]));
c->lr = 0x8016A10Cu; f801CEBAC(c);
L_8016A10C:
;
c->r[4]=SceneCourseSelect::mCup;
c->r[3]=hp(&gSequenceInfo);
c->r[0] = 0x0u;
ST32((c->r[3] + (uint32_t)144), c->r[4]); 
ST32((c->r[3] + (uint32_t)148), c->r[0]); 
goto L_8016A1C4;
L_8016A128:
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_8016A1C4; }
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LDS16((c->r[3] + (uint32_t)34));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(0))) { goto L_8016A170; }
c->r[4]=SceneCourseSelect::mCup;
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[3]=hp(image+0x430);
c->r[5] = (uint32_t)((int32_t)c->r[4] * 48);
c->r[4] = 0x2u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[3] = LD32((c->r[3] + c->r[0]));
c->lr = 0x8016A16Cu; f801CEBAC(c);
goto L_8016A198;
L_8016A170:
c->r[4]=SceneCourseSelect::mCup;
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[3]=hp(image+0x430);
c->r[5] = (uint32_t)((int32_t)c->r[4] * 48);
c->r[4] = 0x1u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
 c->r[3] = LD32((c->r[3] + c->r[0]));
c->lr = 0x8016A198u; f801CEBAC(c);
L_8016A198:
;
c->r[4]=SceneCourseSelect::mCup;
c->r[3]=hp(&gSequenceInfo);
c->r[0]=SceneCourseSelect::mCourse;
ST32((c->r[3] + (uint32_t)144), c->r[4]); 
ST32((c->r[3] + (uint32_t)148), c->r[0]); 
goto L_8016A1C4;
L_8016A1B4:
c->r[3] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)904), c->r[3]); 
ST32((c->r[31] + (uint32_t)908), c->r[0]); 
L_8016A1C4:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
static void f8016A1D8(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_8016A22C; }
c->r[4] = 0x20000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)5;
c->lr = 0x8016A208u; f80115EA4(c);
c->r[0] = 0x3u;
c->r[4] = 0x2u;
ST32((c->r[31] + (uint32_t)832), c->r[0]); 
c->r[3] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)824), c->r[4]); 
ST32((c->r[31] + (uint32_t)828), c->r[3]); 
ST32((c->r[31] + (uint32_t)836), c->r[0]); 
goto L_8016A248;
L_8016A22C:
c->r[4] = 0x20000u;
c->r[3]=hp(GetGameAudioMain());
c->r[4] = c->r[4] + (uint32_t)5;
c->lr = 0x8016A23Cu; f80115EA4(c);
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
ST32((c->r[31] + (uint32_t)908), c->r[0]); 
L_8016A248:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
static void f8016A25C(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_8016A28C; }
 c->r[3] = LD32((c->r[31] + (uint32_t)40));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_8016A2BC;
L_8016A28C:
;
c->r[3]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A2B0; }
 c->r[3] = LD32((c->r[31] + (uint32_t)40));
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_8016A2BC;
L_8016A2B0:
 c->r[3] = LD32((c->r[31] + (uint32_t)40));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_8016A2BC:
 c->r[0] = LD32((c->r[31] + (uint32_t)836));
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((!CRB(0))) { goto L_8016A398; }
c->r[3]=hp(MenuTitleLine::ptr());
c->lr = 0x8016A2D0u; f801E7480(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)836));
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((!CRB(1))) { goto L_8016A360; }
{ uint64_t t = (uint64_t)(uint32_t)~c->r[0] + (uint32_t)15 + 1; c->r[3] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[0] = 0x43300000u;
c->r[3] = c->r[3] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;   }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[2].d); } 
 c->r[0] = LD32((c->r[31] + (uint32_t)836));
{ uint64_t t = (uint64_t)(uint32_t)~c->r[0] + (uint32_t)15 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[2].u = LD64(ea); }
{ double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[2].d); } 
 { uint32_t ea = (c->r[31] + (uint32_t)80); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[1].d); } 
if ((!CRB(0))) { goto L_8016A340; }
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
L_8016A340:
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[1].d); } 
if ((!CRB(0))) { goto L_8016A360; }
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
L_8016A360:
 c->r[3] = LD32((c->r[31] + (uint32_t)836));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->f[3].d=c->ps1[3]=-0x1.2c00000000000p+9;
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)856); STF32(ea, c->f[0].d); } 
goto L_8016A3C0;
L_8016A398:
 c->r[3] = LD32((c->r[31] + (uint32_t)28));
c->r[4] = 0x0u;
c->f[0].d=c->ps1[0]=-0x1.2c00000000000p+9;
ST8((c->r[3] + (uint32_t)176), c->r[4]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)824));
ST32((c->r[31] + (uint32_t)828), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)832));
ST32((c->r[31] + (uint32_t)824), c->r[0]); 
ST32((c->r[31] + (uint32_t)836), c->r[4]); 
{ uint32_t ea = (c->r[31] + (uint32_t)856); STF32(ea, c->f[0].d); } 
L_8016A3C0:
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
return;
}
static void f8016A3D4(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
 c->r[0] = LD32((c->r[3] + (uint32_t)848));
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(2))) { goto L_8016A418; }
c->r[3] = 0x3u;
c->lr = 0x8016A3FCu; f801CED5C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016A440; }
c->r[3]=hp(c->rt->seq);
c->lr = 0x8016A40Cu; f801D9928(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8016A418; }
goto L_8016A440;
L_8016A418:
c->r[3]=hp(c->rt->seq);
 c->r[4] = LD32((c->r[31] + (uint32_t)848));
c->lr = 0x8016A424u; f801D98AC(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016A440; }
 c->r[4] = LD32((c->r[31] + (uint32_t)848));
c->r[0] = 0x0u;
c->r[3]=hp(c->rt->seq);
c->rt->next(Scene::SceneType(c->r[4]));
ST32((c->r[3] + (uint32_t)68), c->r[0]); 
L_8016A440:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
static void f8016A454(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = 0x3u;
c->lr = 0x8016A470u; f801CED5C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016A570; }
c->r[3]=hp(c->rt->seq);
c->lr = 0x8016A480u; f801D9928(c);
if(c->r[3] && (c->rt->load192 || ddConfirmPending192()))c->r[3]=0;
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016A570; }
;
c->r[3]=hp(&gSequenceInfo);
c->lr = 0x8016A494u; f8013FCA4(c);
if(ddSoloVS163){
    gRaceInfo.mRaceMode=GRAND_PRIX;
    ddLaunchVS178();
}
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if (!ddSoloVS163 && !CRB(2)) { goto L_8016A4AC; }
c->r[3] = c->r[31];
c->lr = 0x8016A4A8u; f8016B244(c);
goto L_8016A4B4;
L_8016A4AC:
c->r[3] = c->r[31];
c->lr = 0x8016A4B4u; f8016B43C(c);
L_8016A4B4:
c->r[0]=0;
;
;
c->r[10] = 0x0u;
c->r[0] = c->r[0] | 0x1u;
c->r[6]=hp(&gRaceInfo);
AppMgr::deleteCurrentApp();
c->r[5]=hp(&gSequenceInfo);
c->r[3] = 0x0u;
c->r[4] = 0x0u;
goto L_8016A504;
L_8016A4E0:
{ uint32_t x = c->r[5], y = c->r[4], r = x + y; c->r[8] = r; }
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[9] = r; }
 c->r[7] = LD32((c->r[8] + (uint32_t)4));
c->r[10] = c->r[10] + (uint32_t)1;
 c->r[0] = LD32((c->r[8] + (uint32_t)664));
c->r[3] = c->r[3] + (uint32_t)2;
ST16((c->r[9] + (uint32_t)240), c->r[7]); 
c->r[4] = c->r[4] + (uint32_t)4;
ST16((c->r[9] + (uint32_t)256), c->r[0]); 
L_8016A504:
 c->r[0] = LDS16((c->r[6] + (uint32_t)28));
c->cr[0] = CMPS((int32_t)c->r[10], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_8016A4E0; }
;
c->r[4]=hp(&gRaceInfo);
 c->r[0] = LD32((c->r[4] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_8016A534; }
;
c->r[3]=hp(&gSequenceInfo);
 c->r[0] = LD32((c->r[3] + (uint32_t)148));
ST16((c->r[4] + (uint32_t)38), c->r[0]); 
L_8016A534:
if(ddSoloVS163)gRaceInfo.mGpStageNo=0;
c->r[0]=SceneCourseSelect::mCup;
;
;
;
c->r[6]=hp(&gSystemRecord);
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=hp(image+0x10);
 c->r[4] = LD8((c->r[6] + (uint32_t)10));
c->r[5]=hp(&gRaceInfo);
 c->r[6] = LD8((c->r[6] + (uint32_t)9));
 c->r[0] = LD32((c->r[3] + c->r[0]));
ST32((c->r[5] + (uint32_t)20), c->r[6]); 
ST16((c->r[5] + (uint32_t)24), c->r[4]); 
ST32((c->r[5] + (uint32_t)12), c->r[0]); 
c->lr = 0x8016A570u; f801CCDF4(c);
L_8016A570:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
static void f8016A584(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = c->r[3];
c->f[1].d=c->ps1[1]=0x1.a000000000000p+3;
 { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_8016A5B4; }
c->lr = 0x8016A5B4u; f8016AC0C(c);
L_8016A5B4:
c->r[30] = 0x0u;
c->r[29] = 0x0u;
goto L_8016A600;
L_8016A5C0:
c->r[3]=SceneCourseSelect::mCup;
c->r[0] = c->r[29] + (uint32_t)732;
c->r[4] = c->r[1] + (uint32_t)20;
{ uint32_t x = ~c->r[3], y = c->r[30], r = y - c->r[3]; c->r[3] = r; }
c->r[3] = c->r[3] ? (uint32_t)GCN_CLZ32(c->r[3]) : 32;
c->r[3] = ROTL(c->r[3], 29) & 0x1FFFFFFCu;
c->r[3] = c->r[3] + (uint32_t)752;
 c->r[3] = LD32((c->r[31] + c->r[3]));
ST32((c->r[1] + (uint32_t)20), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016a5f4,0x12c>(c);
c->r[30] = c->r[30] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
L_8016A600:
 c->r[0] = LD32((c->r[31] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_8016A5C0; }
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A664; }
 c->r[3] = LD32((c->r[31] + (uint32_t)52));
c->r[0] = 0x0u;
c->r[30] = 0x0u;
c->r[29] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_8016A62C:
 c->r[3] = LD32((c->r[31] + (uint32_t)756));
c->r[0] = c->r[29] + (uint32_t)708;
c->r[4] = c->r[1] + (uint32_t)16;
ST32((c->r[1] + (uint32_t)16), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016a64c,0x12c>(c);
c->r[30] = c->r[30] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 4);
if ((CRB(0))) {  goto L_8016A62C; }
goto L_8016A73C;
L_8016A664:
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_8016A6BC; }
 c->r[3] = LD32((c->r[31] + (uint32_t)52));
c->r[0] = 0x0u;
c->r[30] = 0x0u;
c->r[29] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_8016A684:
 c->r[3] = LD32((c->r[31] + (uint32_t)752));
c->r[0] = c->r[29] + (uint32_t)708;
c->r[4] = c->r[1] + (uint32_t)12;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016a6a4,0x12c>(c);
c->r[30] = c->r[30] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 4);
if ((CRB(0))) {  goto L_8016A684; }
goto L_8016A73C;
L_8016A6BC:
 c->r[3] = LD32((c->r[31] + (uint32_t)52));
c->r[0] = 0x1u;
c->r[30] = 0x0u;
c->r[29] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_8016A6D0:
c->r[3]=SceneCourseSelect::mCourse;
c->r[0] = c->r[29] + (uint32_t)708;
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t x = ~c->r[3], y = c->r[30], r = y - c->r[3]; c->r[3] = r; }
c->r[3] = c->r[3] ? (uint32_t)GCN_CLZ32(c->r[3]) : 32;
c->r[3] = ROTL(c->r[3], 29) & 0x1FFFFFFCu;
c->r[3] = c->r[3] + (uint32_t)752;
 c->r[3] = LD32((c->r[31] + c->r[3]));
ST32((c->r[1] + (uint32_t)8), c->r[3]); 
 c->r[3] = LD32((c->r[31] + c->r[0]));
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016a704,0x12c>(c);
c->r[30] = c->r[30] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 4);
if ((CRB(0))) {  goto L_8016A6D0; }
c->r[3]=SceneCourseSelect::mCourse;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
L_8016A73C:
 c->r[3] = LD32((c->r[31] + (uint32_t)904));
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(2))) { goto L_8016AA38; }
c->r[0] = c->r[3] + (uint32_t)1;
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
 c->r[0] = LD32((c->r[31] + (uint32_t)908));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_8016A820; }
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_8016A800; }
if ((!CRB(0))) { goto L_8016A8D8; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_8016A77C; }
goto L_8016A8D8;
goto L_8016A8D8;
L_8016A77C:
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A7C4; }
c->r[4] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8016A8D8; }
c->r[4] = 0x2u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[4]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
goto L_8016A8D8;
L_8016A7C4:
c->r[4] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8016A8D8; }
c->r[4] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[4]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
goto L_8016A8D8;
L_8016A800:
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_8016A8D8; }
c->r[4] = 0x2u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[4]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
goto L_8016A8D8;
L_8016A820:
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_8016A840; }
if ((!CRB(0))) { goto L_8016A834; }
goto L_8016A8D8;
L_8016A834:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_8016A8D8; }
goto L_8016A884;
L_8016A840:
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_8016A8D8; }
c->r[4] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8016A8D8; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[0]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
goto L_8016A8D8;
L_8016A884:
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016A8C8; }
c->r[4] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8016A8D8; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[0]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
goto L_8016A8D8;
L_8016A8C8:
c->r[4] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)900), c->r[4]); 
ST32((c->r[31] + (uint32_t)904), c->r[0]); 
L_8016A8D8:
 c->r[0] = LD32((c->r[31] + (uint32_t)904));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_8016AA38; }
 c->r[0] = LD32((c->r[31] + (uint32_t)908));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_8016A920; }
c->r[3] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)76), c->r[3]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[31].d = v; c->ps1[31] = v;   }
goto L_8016A944;
L_8016A920:
c->r[3] = c->r[3] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)84), c->r[3]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)80), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;   }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[31].d = v; c->ps1[31] = v;   }
L_8016A944:
c->r[28] = 0x0u;
c->r[30] = 0x0u;
c->r[29] = 0x0u;
goto L_8016AA04;
L_8016A954:
c->r[0]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[28]);
if ((CRB(2))) { goto L_8016A984; }
c->r[0] = c->r[29] + (uint32_t)644;
 c->r[3] = LD32((c->r[31] + c->r[0]));
{ uint32_t ea = (c->r[3] + (uint32_t)204); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)208); STF32(ea, c->f[31].d); } 
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016a97c,0x2c>(c);
goto L_8016A9F8;
L_8016A984:
{ uint32_t x = c->r[31], y = c->r[30], r = x + y; c->r[3] = r; }
c->f[7].d=c->ps1[7]=0x1.2d00000000000p+8;
 { uint32_t ea = (c->r[3] + (uint32_t)664); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)668); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[7].d); c->f[6].d = v; c->ps1[6] = v;   }
c->f[5].d=c->ps1[5]=0x1.1800000000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[4].d = v; c->ps1[4] = v;   }
{ double v = (double)(float)c->f[6].d; c->f[1].d = v; c->ps1[1] = v;   }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)c->f[4].d; c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[7].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[3].d = v; c->ps1[3] = v;   }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[2].d = v; c->ps1[2] = v;   }
{ double v = (double)(float)(c->f[7].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;   }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[5].d + c->f[2].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)860); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)864); STF32(ea, c->f[0].d); } 
L_8016A9F8:
c->r[28] = c->r[28] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)8;
c->r[29] = c->r[29] + (uint32_t)4;
L_8016AA04:
 c->r[0] = LD32((c->r[31] + (uint32_t)912));
c->cr[0] = CMPS((int32_t)c->r[28], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_8016A954; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[1].d=c->ps1[1]=0x1.2000000000000p+3;
{ double v = (double)(float)(c->f[0].d - c->f[31].d); c->f[0].d = v; c->ps1[0] = v;   }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); } 
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016AA38; }
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
L_8016AA38:
 c->r[0] = LD32((c->r[31] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016AB78; }
c->r[0]=SceneCourseSelect::mCup;
;
;
;
c->r[5]=hp(&gRaceInfo);
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4]=hp(image+0x10);
 c->r[5] = LD32((c->r[5] + (uint32_t)16));
 c->r[4] = LD32((c->r[4] + c->r[0]));
c->r[3]=hp(&gSystemRecord);
c->lr = 0x8016AA70u; f801DBBFC(c);
 c->r[7] = LD8((c->r[3] + (uint32_t)6));
c->r[4] = 0x0u;
 c->r[12] = LD16(c->r[3]);
c->r[0] = c->r[7] & 0x1u; SET_CR0(c->r[0]);
 c->r[11] = LD8((c->r[3] + (uint32_t)2));
 c->r[10] = LD8((c->r[3] + (uint32_t)3));
 c->r[9] = LD8((c->r[3] + (uint32_t)4));
 c->r[8] = LD8((c->r[3] + (uint32_t)5));
 c->r[6] = LD8((c->r[3] + (uint32_t)7));
 c->r[5] = LD32((c->r[3] + (uint32_t)8));
 c->r[0] = LD32((c->r[3] + (uint32_t)12));
ST16((c->r[1] + (uint32_t)56), c->r[12]); 
ST8((c->r[1] + (uint32_t)58), c->r[11]); 
ST8((c->r[1] + (uint32_t)59), c->r[10]); 
ST8((c->r[1] + (uint32_t)60), c->r[9]); 
ST8((c->r[1] + (uint32_t)61), c->r[8]); 
ST8((c->r[1] + (uint32_t)62), c->r[7]); 
ST8((c->r[1] + (uint32_t)63), c->r[6]); 
ST32((c->r[1] + (uint32_t)64), c->r[5]); 
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
if ((CRB(2))) { goto L_8016AAF8; }
c->cr[0] = CMPU(c->r[11], 0x15u);
if ((!CRB(0))) { goto L_8016AAF8; }
 c->r[0] = LD8((c->r[1] + (uint32_t)56));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016AAF8; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016AAF8; }
 c->r[0] = LD8((c->r[1] + (uint32_t)57));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016AAF8; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016AAF8; }
c->r[4] = 0x1u;
L_8016AAF8:
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016AB68; }
 c->r[5] = LD8((c->r[1] + (uint32_t)60));
c->cr[0] = CMPU(c->r[5], 0x3u);
if ((!CRB(0))) { goto L_8016AB58; }
 c->r[4] = LD32((c->r[31] + (uint32_t)76));
c->r[0] = 0x1u;
;
ST8((c->r[4] + (uint32_t)176), c->r[0]); 
c->r[4]=hp(image+0x10);
c->r[0]=SceneCourseSelect::mCup;
 c->r[28] = LD32((c->r[31] + (uint32_t)76));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=hp(c->rt->trophies);
 c->r[4] = LD32((c->r[4] + c->r[0]));
c->lr = 0x8016AB38u; f80176F5C(c);
 c->r[12] = LD32(c->r[28]);
c->r[4] = c->r[3];
c->r[3] = c->r[28];
c->r[5] = 0x0u;
;
;
vc<0x8016ab50,0x110>(c);
goto L_8016ABF0;
L_8016AB58:
 c->r[3] = LD32((c->r[31] + (uint32_t)76));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_8016ABF0;
L_8016AB68:
 c->r[3] = LD32((c->r[31] + (uint32_t)76));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
goto L_8016ABF0;
L_8016AB78:
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_8016ABB4; }
 c->r[3] = LD32((c->r[31] + (uint32_t)64));
c->r[0] = 0x1u;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.2000000000000p+3;
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[1].d); } 
if ((!CRB(1))) { goto L_8016ABF0; }
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
goto L_8016ABF0;
L_8016ABB4:
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;   }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[1].d); } 
if ((!CRB(0))) { goto L_8016ABD4; }
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
L_8016ABD4:
c->f[1].d=c->ps1[1]=0x0.0p+0;
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_8016ABF0; }
 c->r[3] = LD32((c->r[31] + (uint32_t)64));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)176), c->r[0]); 
L_8016ABF0:
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
return;
}
static void f8016AC0C(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
c->r[5] = 0x0u;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
c->r[4]=hp(cupNames);
{ uint32_t ea = (c->r[1] + (uint32_t)60); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[30] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)704));
c->r[0]=SceneCourseSelect::mCup;
 c->r[12] = LD32(c->r[3]);
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
;
 c->r[4] = LD32((c->r[4] + c->r[0]));
;
vc<0x8016ac48,0x114>(c);
 c->r[0] = LD32((c->r[30] + (uint32_t)820));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016ADB4; }
c->r[0]=SceneCourseSelect::mCup;
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(2))) { goto L_8016AD00; }
;
c->r[31] = 0x0u;
c->r[28]=hp(cupNames);
c->r[29] = 0x0u;
L_8016AC74:
c->r[0] = c->r[29] + (uint32_t)708;
 c->r[4] = LD32((c->r[28] + c->r[29]));
 c->r[3] = LD32((c->r[30] + c->r[0]));
c->r[5] = 0x0u;
 c->r[12] = LD32(c->r[3]);
;
;
vc<0x8016ac90,0x114>(c);
c->r[31] = c->r[31] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 4);
if ((CRB(0))) {  goto L_8016AC74; }
;
c->r[31] = 0x0u;
c->r[28]=hp(image+0x430);
c->r[29] = 0x0u;
L_8016ACB4:
c->r[0] = c->r[29] + (uint32_t)724;
 c->r[4] = LD32((c->r[30] + (uint32_t)852));
 c->r[3] = LD32((c->r[30] + c->r[0]));
c->r[5] = 0x0u;
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x8016ace8,0x114>(c);
c->r[31] = c->r[31] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 2);
if ((CRB(0))) {  goto L_8016ACB4; }
goto L_8016AE48;
L_8016AD00:
;
c->r[27] = 0x0u;
c->r[28]=hp(image+0x430);
c->r[29] = 0x0u;
c->r[31] = 0x0u;
L_8016AD14:
c->r[3] = c->r[31] + (uint32_t)708;
c->r[0]=SceneCourseSelect::mCup;
 c->r[3] = LD32((c->r[30] + c->r[3]));
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
 c->r[12] = LD32(c->r[3]);
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[0] = r; }
;
{ uint32_t x = c->r[0], y = c->r[29], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)4));
;
vc<0x8016ad40,0x114>(c);
c->r[27] = c->r[27] + (uint32_t)1;
c->r[31] = c->r[31] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[27], 4);
c->r[29] = c->r[29] + (uint32_t)12;
if ((CRB(0))) {  goto L_8016AD14; }
;
c->r[27] = 0x0u;
c->r[28]=hp(image+0x430);
c->r[29] = 0x0u;
L_8016AD68:
c->r[0] = c->r[29] + (uint32_t)724;
c->r[4]=SceneCourseSelect::mCup;
 c->r[3] = LD32((c->r[30] + c->r[0]));
c->r[5] = 0x0u;
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[28], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x8016ad9c,0x114>(c);
c->r[27] = c->r[27] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[27], 2);
if ((CRB(0))) {  goto L_8016AD68; }
goto L_8016AE48;
L_8016ADB4:
;
c->r[27] = 0x0u;
c->r[28]=hp(image+0x430);
c->r[31] = 0x0u;
c->r[29] = 0x0u;
L_8016ADC8:
c->r[3] = c->r[29] + (uint32_t)708;
c->r[0]=SceneCourseSelect::mCup;
 c->r[3] = LD32((c->r[30] + c->r[3]));
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 48);
 c->r[12] = LD32(c->r[3]);
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[0] = r; }
;
{ uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)4));
;
vc<0x8016adf4,0x114>(c);
c->r[27] = c->r[27] + (uint32_t)1;
c->r[29] = c->r[29] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[27], 4);
c->r[31] = c->r[31] + (uint32_t)12;
if ((CRB(0))) {  goto L_8016ADC8; }
c->r[4]=SceneCourseSelect::mCup;
;
 c->r[3] = LD32((c->r[30] + (uint32_t)728));
c->r[6]=hp(image+0x430);
c->r[0]=SceneCourseSelect::mCourse;
c->r[4] = (uint32_t)((int32_t)c->r[4] * 48);
 c->r[12] = LD32(c->r[3]);
c->r[5] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
;
{ uint32_t x = c->r[6], y = c->r[4], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
;
vc<0x8016ae44,0x114>(c);
L_8016AE48:
c->r[0]=SceneCourseSelect::mCup;
;
c->r[3]=hp(cupNames+5);
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[3] = LD32((c->r[3] + c->r[0]));
c->lr = 0x8016AE60u; f80031724(c);
c->r[0] = c->r[3];
 c->r[3] = LD32((c->r[30] + (uint32_t)760));
c->r[4] = c->r[0];
c->r[5] = 0x0u;
c->lr = 0x8016AE74u; f80023274(c);
c->r[4]=SceneCourseSelect::mCup;
c->r[0] = 0x43300000u;
;
ST32((c->r[1] + (uint32_t)40), c->r[0]); 
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
c->r[3]=hp(&gRaceInfo);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;   }
{ uint32_t ea = (c->r[30] + (uint32_t)572); STF32(ea, c->f[0].d); } 
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(2))) { goto L_8016B230; }
c->r[4]=SceneCourseSelect::mCup;
;
c->r[0]=SceneCourseSelect::mCourse;
c->r[6] = 0x5C0000u;
c->r[5] = (uint32_t)((int32_t)c->r[4] * 48);
c->r[4]=hp(image+0x430);
c->r[3] = c->r[6] + (uint32_t)-29313;
c->r[31]=hp(Kart2DCommon::ptr());
c->r[6] = 0xFFu;
ST32((c->r[1] + (uint32_t)36), c->r[3]); 
{ uint32_t x = c->r[4], y = c->r[5], r = x + y; c->r[4] = r; }
;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
ST8((c->r[1] + (uint32_t)30), c->r[6]); 
c->r[3]=hp(&gSystemRecord);
c->r[5] = 0x0u;
 c->r[27] = LD32((c->r[4] + c->r[0]));
c->r[4] = c->r[27];
c->lr = 0x8016AEF8u; f801DB824(c);
 c->r[7] = LD8((c->r[3] + (uint32_t)2));
c->r[4] = 0x0u;
 c->r[8] = LD16(c->r[3]);
 c->r[6] = LD8((c->r[3] + (uint32_t)3));
c->cr[0] = CMPU(c->r[7], 0x15u);
 c->r[5] = LD32((c->r[3] + (uint32_t)4));
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
ST16((c->r[1] + (uint32_t)28), c->r[8]); 
ST8((c->r[1] + (uint32_t)30), c->r[7]); 
ST8((c->r[1] + (uint32_t)31), c->r[6]); 
ST32((c->r[1] + (uint32_t)32), c->r[5]); 
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
if ((!CRB(0))) { goto L_8016AF58; }
 c->r[0] = LD8((c->r[1] + (uint32_t)28));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016AF58; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016AF58; }
 c->r[0] = LD8((c->r[1] + (uint32_t)29));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016AF58; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016AF58; }
c->r[4] = 0x1u;
L_8016AF58:
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016B038; }
 c->r[3] = LD32((c->r[1] + (uint32_t)36));
c->r[0] = c->r[3] + 0xFFA50000u;
c->cr[0] = CMPU(c->r[0], 0x8D7Fu);
if ((CRB(2))) { goto L_8016AFE0; }
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->r[3] = c->r[1] + (uint32_t)12;
c->r[4] = c->r[1] + (uint32_t)24;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[6] = c->r[1] + (uint32_t)16;
c->lr = 0x8016AF88u; f801B1D9C(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)24));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)784;
c->r[6] = 0x2u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x8016AFA4u; f801DE664(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)776;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x0u;
c->lr = 0x8016AFC0u; f801DE664(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)16));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)764;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x0u;
c->lr = 0x8016AFDCu; f801DE664(c);
goto L_8016B08C;
L_8016AFE0:
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)784;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016AFFCu; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)776;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B018u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)764;
c->r[4] = 0x0u;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B034u; f801DE664(c);
goto L_8016B08C;
L_8016B038:
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)784;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B054u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)776;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B070u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)764;
c->r[4] = 0x0u;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B08Cu; f801DE664(c);
L_8016B08C:
;
c->r[4] = c->r[27];
c->r[3]=hp(&gSystemRecord);
c->lr = 0x8016B09Cu; f801DBA60(c);
 c->r[7] = LD8((c->r[3] + (uint32_t)2));
c->r[4] = 0x0u;
 c->r[8] = LD16(c->r[3]);
 c->r[6] = LD8((c->r[3] + (uint32_t)3));
c->cr[0] = CMPU(c->r[7], 0x15u);
 c->r[5] = LD32((c->r[3] + (uint32_t)4));
 c->r[0] = LD32((c->r[3] + (uint32_t)8));
ST16((c->r[1] + (uint32_t)28), c->r[8]); 
ST8((c->r[1] + (uint32_t)30), c->r[7]); 
ST8((c->r[1] + (uint32_t)31), c->r[6]); 
ST32((c->r[1] + (uint32_t)32), c->r[5]); 
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
if ((!CRB(0))) { goto L_8016B0FC; }
 c->r[0] = LD8((c->r[1] + (uint32_t)28));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016B0FC; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016B0FC; }
 c->r[0] = LD8((c->r[1] + (uint32_t)29));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8016B0FC; }
c->cr[0] = CMPU(c->r[0], 0x15u);
if ((!CRB(0))) { goto L_8016B0FC; }
c->r[4] = 0x1u;
L_8016B0FC:
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8016B1DC; }
 c->r[3] = LD32((c->r[1] + (uint32_t)36));
c->r[0] = c->r[3] + 0xFFA50000u;
c->cr[0] = CMPU(c->r[0], 0x8D7Fu);
if ((CRB(2))) { goto L_8016B184; }
ST32((c->r[1] + (uint32_t)8), c->r[3]); 
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)24;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[6] = c->r[1] + (uint32_t)16;
c->lr = 0x8016B12Cu; f801B1D9C(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)24));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)812;
c->r[6] = 0x2u;
c->r[7] = 0x0u;
c->r[8] = 0x0u;
c->lr = 0x8016B148u; f801DE664(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)804;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x0u;
c->lr = 0x8016B164u; f801DE664(c);
 c->r[4] = LD32((c->r[1] + (uint32_t)16));
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)792;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x0u;
c->lr = 0x8016B180u; f801DE664(c);
goto L_8016B230;
L_8016B184:
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)812;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B1A0u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)804;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B1BCu; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)792;
c->r[4] = 0x0u;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B1D8u; f801DE664(c);
goto L_8016B230;
L_8016B1DC:
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)812;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B1F8u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)804;
c->r[4] = 0x0u;
c->r[6] = 0x2u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B214u; f801DE664(c);
c->r[3] = c->r[31];
c->r[5] = c->r[30] + (uint32_t)792;
c->r[4] = 0x0u;
c->r[6] = 0x3u;
c->r[7] = 0x1u;
c->r[8] = 0x1u;
c->lr = 0x8016B230u; f801DE664(c);
L_8016B230:
{ uint32_t ea = (c->r[1] + (uint32_t)60); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
return;
}
static void f8016B244(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
c->r[5] = 0x0u;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
c->r[0] = 0x8u;
c->r[3]=hp(&gRaceInfo);
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)100); ST32(ea + 0, c->r[21]); ST32(ea + 4, c->r[22]); ST32(ea + 8, c->r[23]); ST32(ea + 12, c->r[24]); ST32(ea + 16, c->r[25]); ST32(ea + 20, c->r[26]); ST32(ea + 24, c->r[27]); ST32(ea + 28, c->r[28]); ST32(ea + 32, c->r[29]); ST32(ea + 36, c->r[30]); ST32(ea + 40, c->r[31]); } 
 c->r[30] = LDS16((c->r[3] + (uint32_t)30));
c->r[3] = 0x0u;
c->ctr = c->r[0];
L_8016B274:
ST32((c->r[4] + c->r[3]), c->r[5]); 
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_8016B274; }
;
{ uint64_t t = (uint64_t)(uint32_t)~c->r[30] + (uint32_t)8 + 1; c->r[21] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[22]=hp(&gSequenceInfo);
c->r[24] = c->r[1] + (uint32_t)8;
c->r[25] = 0x0u;
c->r[23] = 0x0u;
goto L_8016B2D8;
L_8016B2A0:
c->r[3] = c->r[22];
c->lr = 0x8016B2A8u; f8013FCD4(c);
{ uint32_t x = ~c->r[25], y = c->r[21], r = y - c->r[25]; c->r[4] = r; }
 c->r[5] = LD32((c->r[24] + c->r[23]));
{ uint32_t x = c->r[3], y = c->r[4]; c->r[0] = y ? x / y : 0; }
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = c->r[25], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[25] = c->r[25] + (uint32_t)1;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[0] = LD32((c->r[24] + c->r[3]));
ST32((c->r[24] + c->r[23]), c->r[0]); 
c->r[23] = c->r[23] + (uint32_t)4;
ST32((c->r[24] + c->r[3]), c->r[5]); 
L_8016B2D8:
c->cr[0] = CMPS((int32_t)c->r[25], (int32_t)c->r[21]);
if ((CRB(0))) {  goto L_8016B2A0; }
;
c->r[0] = 0x6u;
c->r[3]=hp(image+0x7a4);
c->r[5] = c->r[1] + (uint32_t)36;
c->r[4] = c->r[3] + (uint32_t)-4;
c->ctr = c->r[0];
L_8016B2F8:
 c->r[3] = LD32((c->r[4] + (uint32_t)4));
 { uint32_t ea = (c->r[4] + (uint32_t)8); c->r[0] = LD32(ea); c->r[4] = ea; }
ST32((c->r[5] + (uint32_t)4), c->r[3]); 
{ uint32_t ea = (c->r[5] + (uint32_t)8); ST32(ea, c->r[0]); c->r[5] = ea; } 
c->ctr--; if ((c->ctr != 0)) {  goto L_8016B2F8; }
;
c->r[28] = c->r[1] + (uint32_t)40;
c->r[31]=hp(&gRaceInfo);
{ uint64_t t = (uint64_t)(uint32_t)~c->r[30] + (uint32_t)7 + 1; c->r[29] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
 c->r[0] = LD32((c->r[31] + (uint32_t)16));
c->r[27] = c->r[1] + (uint32_t)8;
c->r[26] = 0x0u;
c->r[24] = 0x0u;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[28] = r; }
goto L_8016B3E8;
L_8016B338:
c->r[25] = c->r[29];
c->r[23] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
goto L_8016B3D8;
L_8016B344:
 c->r[0] = LD32((c->r[27] + c->r[24]));
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[0] = (uint32_t)((int32_t)c->r[0] * 24);
{ uint32_t x = c->r[31], y = c->r[0], r = x + y; c->r[3] = r; }
 c->r[3] = LD32((c->r[3] + (uint32_t)48));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_8016B368; }
 c->r[3] = LD32(c->r[3]);
goto L_8016B36C;
L_8016B368:
c->r[3] = 0xFFu;
L_8016B36C:
 c->r[0] = LD32((c->r[27] + c->r[23]));
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[0] = (uint32_t)((int32_t)c->r[0] * 24);
{ uint32_t x = c->r[31], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[4] = c->r[4] + (uint32_t)48;
 c->r[4] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_8016B394; }
 c->r[21] = LD32(c->r[4]);
goto L_8016B398;
L_8016B394:
c->r[21] = 0xFFu;
L_8016B398:
c->lr = 0x8016B39Cu; f80184234(c);
c->r[22] = c->r[3];
c->r[3] = c->r[21];
c->lr = 0x8016B3A8u; f80184234(c);
c->r[4] = ROTL(c->r[22], 2) & 0xFFFFFFFCu;
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
 c->r[3] = LD32((c->r[28] + c->r[4]));
 c->r[0] = LD32((c->r[28] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_8016B3D0; }
 c->r[3] = LD32((c->r[27] + c->r[24]));
 c->r[0] = LD32((c->r[27] + c->r[23]));
ST32((c->r[27] + c->r[24]), c->r[0]); 
ST32((c->r[27] + c->r[23]), c->r[3]); 
L_8016B3D0:
c->r[25] = c->r[25] + (uint32_t)-1;
c->r[23] = c->r[23] + (uint32_t)-4;
L_8016B3D8:
c->cr[0] = CMPS((int32_t)c->r[25], (int32_t)c->r[26]);
if ((CRB(1))) {  goto L_8016B344; }
c->r[26] = c->r[26] + (uint32_t)1;
c->r[24] = c->r[24] + (uint32_t)4;
L_8016B3E8:
c->cr[0] = CMPS((int32_t)c->r[26], (int32_t)c->r[29]);
if ((CRB(0))) {  goto L_8016B338; }
;
c->r[0] = 0x2u;
c->r[6]=hp(&gRaceInfo);
c->r[7] = c->r[1] + (uint32_t)8;
c->r[3] = 0x0u;
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_8016B40C:
 c->r[0] = LD32((c->r[7] + c->r[4]));
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[5] = r; }
c->r[3] = c->r[3] + (uint32_t)2;
c->r[4] = c->r[4] + (uint32_t)4;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[0] = r; }
ST16((c->r[5] + (uint32_t)272), c->r[0]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_8016B40C; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); c->r[21] = LD32(ea + 0); c->r[22] = LD32(ea + 4); c->r[23] = LD32(ea + 8); c->r[24] = LD32(ea + 12); c->r[25] = LD32(ea + 16); c->r[26] = LD32(ea + 20); c->r[27] = LD32(ea + 24); c->r[28] = LD32(ea + 28); c->r[29] = LD32(ea + 32); c->r[30] = LD32(ea + 36); c->r[31] = LD32(ea + 40); }
 c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
return;
}
static void f8016B43C(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
c->r[5] = 0x0u;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
c->r[3]=hp(&gRaceInfo);
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)44); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
 c->r[29] = LDS16((c->r[3] + (uint32_t)28));
c->r[3] = 0x0u;
c->ctr = c->r[29];
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((!CRB(1))) { goto L_8016B480; }
L_8016B470:
ST32((c->r[4] + c->r[3]), c->r[5]); 
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_8016B470; }
L_8016B480:
;
c->r[28] = c->r[1] + (uint32_t)8;
c->r[30]=hp(&gSequenceInfo);
c->r[27] = 0x0u;
c->r[31] = 0x0u;
goto L_8016B4D0;
L_8016B498:
c->r[3] = c->r[30];
c->lr = 0x8016B4A0u; f8013FCD4(c);
{ uint32_t x = ~c->r[27], y = c->r[29], r = y - c->r[27]; c->r[4] = r; }
 c->r[5] = LD32((c->r[28] + c->r[31]));
{ uint32_t x = c->r[3], y = c->r[4]; c->r[0] = y ? x / y : 0; }
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[0] = r; }
{ uint32_t x = c->r[27], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[27] = c->r[27] + (uint32_t)1;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[0] = LD32((c->r[28] + c->r[3]));
ST32((c->r[28] + c->r[31]), c->r[0]); 
c->r[31] = c->r[31] + (uint32_t)4;
ST32((c->r[28] + c->r[3]), c->r[5]); 
L_8016B4D0:
c->cr[0] = CMPS((int32_t)c->r[27], (int32_t)c->r[29]);
if ((CRB(0))) {  goto L_8016B498; }
;
c->r[6] = c->r[1] + (uint32_t)8;
c->r[0]=hp(&gSequenceInfo);
c->r[3] = 0x0u;
c->ctr = c->r[29];
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((!CRB(1))) { goto L_8016B508; }
L_8016B4F4:
 c->r[5] = LD32((c->r[6] + c->r[3]));
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[4] = r; }
c->r[3] = c->r[3] + (uint32_t)4;
ST32((c->r[4] + (uint32_t)4), c->r[5]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_8016B4F4; }
L_8016B508:
{ uint32_t ea = (c->r[1] + (uint32_t)44); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
return;
}
static void f8016B51C(HCtx* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->lr = 0x8016B534u; f800EC36C(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)900));
c->r[30] = c->r[4];
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_8016B5B4; }
if ((!CRB(0))) { goto L_8016B5F0; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_8016B554; }
goto L_8016B5F0;
L_8016B554:
 c->r[4] = LD32((c->r[31] + (uint32_t)836));
c->r[3] = 0x7u;
{ int32_t x = (int32_t)c->r[4], y = (int32_t)c->r[3]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; } SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8016B5F0; }
c->r[3]=hp(GetGameAudioMain());
c->r[4] = 0x20000u;
c->lr = 0x8016B578u; f80115EA4(c);
 c->r[5] = LD32((c->r[31] + (uint32_t)912));
c->r[3]=SceneCourseSelect::mCup;
c->r[4] = c->r[5] + (uint32_t)-1;
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
{ uint32_t x = c->r[30], y = c->r[4]; c->r[0] = y ? x / y : 0; }
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[30], r = y - c->r[0]; c->r[4] = r; }
c->r[0] = c->r[4] + (uint32_t)1;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[5]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[5]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[0] = r; }
SceneCourseSelect::mCup=c->r[0];
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_8016B5F0;
L_8016B5B4:
c->r[3] = 0x3u;
c->r[4]=SceneCourseSelect::mCourse;
{ uint32_t x = c->r[30], y = c->r[3]; c->r[0] = y ? x / y : 0; }
c->f[0].d=c->ps1[0]=0x1.6000000000000p+3;
{ int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[3]; c->r[0] = (uint32_t)p; }
{ uint32_t x = ~c->r[0], y = c->r[30], r = y - c->r[0]; c->r[3] = r; }
c->r[0] = c->r[3] + (uint32_t)1;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[0] = ROTL(c->r[3], 30) & 0xC0000000u;
c->r[3] = ROTL(c->r[3], 1) & 0x1u;
{ uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; }
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFFu;
{ uint32_t x = c->r[0], y = c->r[3], r = x + y; c->r[0] = r; }
SceneCourseSelect::mCourse=c->r[0];
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_8016B5F0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
return;
}
#define R(i) c->r[i]
#define THIS(T) ptr<T>(R(3))
static void f800EC36C(HCtx*c){u64 now=OSGetTime();R(3)=now>>32;R(4)=now;}
static void f800FF21C(HCtx*c){if(R(6)==4)for(unsigned i=0;i<R(7);++i)ST32(R(3)+4*i,0xffffffffu);} // Vector default ctors do nothing; original state is zero-initialized.
static void f8001563C(HCtx*c){size_t n=R(3);auto h=ptr<JKRHeap>(R(4));R(3)=hp(::operator new(n,h?h:c->rt->heap,int(R(5))));if(!R(3))c->rt->error("scene heap");}
static void f800155A8(HCtx*c){R(3)=hp(::operator new(R(3),c->rt->heap,0));}
static void f8002FFC0(HCtx*c){static_assert(sizeof(J2DScreen)==0x118,"retail screen allocation size");if(R(3))new(THIS(J2DScreen))J2DScreen;}
static void f801E7124(HCtx*c){static_assert(sizeof(MenuBackground)<=0x120,"retail background allocation size");if(R(3)&&R(4)){c->rt->ownBg=new(THIS(MenuBackground))MenuBackground(ptr<JKRArchive>(R(4)));R(3)=hp(c->rt->ownBg);}}
static void f801E7210(HCtx*c){static_assert(sizeof(MenuTitleLine)<=0x160,"retail title allocation size");if(R(3)&&R(4)){c->rt->ownTitle=new(THIS(MenuTitleLine))MenuTitleLine(ptr<JKRArchive>(R(4)));R(3)=hp(c->rt->ownTitle);}}
static void f80030170(HCtx*c){auto name=ptr<char>(R(4));if(!c->rt->ready||!R(3)||!R(6)||!THIS(J2DScreen)->setPriority(name,R(5),ptr<JKRArchive>(R(6)))){c->rt->error(name);R(3)=0;}else R(3)=1;}
static void f80014594(HCtx*c){auto name=THIS(const char);auto a=ptr<JKRArchive>(R(4));R(3)=a?hp(clip(a,c->rt->heap,name)):0;if(!R(3))c->rt->error(name);}
static void f8003875C(HCtx*c){R(3)=R(3)?hp(J2DAnmLoaderDataBase::load(THIS(void))):0;if(!R(3))c->rt->error("animation");}
static void f80030F4C(HCtx*c){
    auto graf=ptr<J2DGrafContext>(R(4));
    float x=float(c->f[1].d),y=float(c->f[2].d);
    if(c->lr==0x80169250u){y-=64;ddGroupUI=11;}
    if(c->lr==0x80169290u||c->lr==0x801692D0u||c->lr==0x80169300u){
        int j=c->lr==0x80169290u?int(c->r[29]):int(SceneCourseSelect::mCup);
        int count=LD32(c->r[28]+912);
        // The PAL screen table begins at +644. Read the scale of a neighbour
        // to handle a restored course selection as well as normal entry.
        auto neighbour=ptr<J2DScreen>(LD32(c->r[28]+644+(SceneCourseSelect::mCup==0?4:0)));
        float spread=neighbour?neighbour->getScaleX():1.f;
        if(R(3))c->rt->row.draw(*THIS(J2DScreen),graf,j,count,LDF32(c->r[28]+856),spread,c->lr==0x801692D0u);
        if(c->lr==0x80169300u)ddSetLCD(0);
        return;
    }
    if(R(3))THIS(J2DScreen)->draw(x,y,graf);
    if(c->lr==0x80169250u)ddGroupUI=0;
    if(c->lr==0x80169250u&&ddSetLCD(1)&&MenuBackground::ptr())MenuBackground::ptr()->draw(graf);
}
static void f80031774(HCtx*c){if(R(3))THIS(J2DScreen)->animation();}
static void f80031724(HCtx*c){R(3)=hp(J2DScreen::getNameResource(THIS(const char)));}
static void f80023274(HCtx*c){if(R(3)&&R(4))THIS(JUTTexture)->storeTIMG(ptr<const ResTIMG>(R(4)),(u8)R(5));}
static void f801154C8(HCtx*c){R(3)=R(3)?THIS(GameAudio::Main)->getPlayingSequenceID():0;}
static void f80115140(HCtx*c){if(R(3))THIS(GameAudio::Main)->startSequenceBgm(R(4));}
static void f80115EA4(HCtx*c){if(R(3))THIS(GameAudio::Main)->startSystemSe(R(4));}
static void f80116900(HCtx*c){if(R(3))THIS(GameAudio::Main)->fadeOutAll(R(4));}
static void f801E71A8(HCtx*c){if(R(3))THIS(MenuBackground)->calc();}
static void f801E73A0(HCtx*c){if(R(3))THIS(MenuTitleLine)->drop(MenuTitleLine::Title(R(4)));}
static void f801E7480(HCtx*c){if(R(3))THIS(MenuTitleLine)->lift();}
static void f801E748C(HCtx*c){if(R(3))THIS(MenuTitleLine)->calc();}
static void f80176F5C(HCtx*c){R(3)=R(3)?hp(THIS(Cup2D)->getCupTexture(ERaceGpCup(R(4)),R(5))):0;}
static void f801DBBFC(HCtx*c){R(3)=hp(&gSystemRecord.getGPRecord(ERaceGpCup(R(4)),ERaceLevel(R(5))));}
static void f801DB824(HCtx*c){R(3)=hp(gSystemRecord.getTARecord(ECourseID(R(4)),R(5)));}
static void f801DBA60(HCtx*c){R(3)=hp(gSystemRecord.getBestLap(ECourseID(R(4))));}
static void f801B1D9C(HCtx*c){THIS(RaceTime)->get(ptr<int>(R(4)),ptr<int>(R(5)),ptr<int>(R(6)));}
static void f801DE664(HCtx*c){if(R(3)&&R(5)){auto pp=ptr<J2DPicture*>(R(5));for(unsigned j=0;j<R(6);j++)if(!pp[j])return;THIS(Kart2DCommon)->changeNumberTexture(R(4),pp,R(6),R(7),R(8));}}
// PAL can request the course before issuing the click on this same tick.
static void f801CEBAC(HCtx*c){
    c->rt->course192=R(3);c->rt->order192=R(4);c->rt->load192=true;
}
static __attribute__((noinline,noipa)) bool pump192(Live &v){
    if(!v.load192)return true;
    if(ddConfirmPending192())return false;
    v.load192=false;
    remember291(false);
    ResMgr::loadCourseData(ECourseID(v.course192),ResMgr::CourseOrder(v.order192));
    return true;
}
static void f801CED5C(HCtx*c){R(3)=ResMgr::isFinishLoadingArc(ResMgr::ArchiveId(R(3)))&&ResMgr::getArchive(ResMgr::ArchiveId(R(3)))!=nullptr;}
static void f801D98AC(HCtx*c){R(3)=SequenceApp::ptr()&&SequenceApp::ptr()->ready(Scene::SceneType(R(4)));}
static void f801D9928(HCtx*c){R(3)=SequenceApp::ptr()&&SequenceApp::ptr()->checkFinishAllLoading();}
static void f8013FCA4(HCtx*c){gSequenceInfo.setRandomSeed();}
static void f8013FCD4(HCtx*c){R(3)=gSequenceInfo.getRandom();}
static void f80184234(HCtx*c){R(3)=KartInfo::getKartWeight(EKartID(R(3)));}
static void f801CCDF4(HCtx*c){if(c->rt->ready&&!c->rt->launched){c->rt->launched=true;RaceApp::call();}}
template<unsigned PC,unsigned Slot>static inline void vc(HCtx*c){
    if constexpr(PC==0x8016911c||PC==0x8016a040){
        if(R(3)){if constexpr(PC==0x8016911c)SYSTEM_StartFadeIn(R(4));else SYSTEM_StartFadeOut(R(4));}
    }else if constexpr(Slot==0x3c){u64 tag=u64(R(5))<<32|R(6);R(3)=R(3)?hp(THIS(J2DPane)->search(tag)):0;if(!R(3))c->rt->error("required J2D pane");}
    else if constexpr(Slot==0xc){if(R(3)&&R(4))THIS(J2DAnmBase)->searchUpdateMaterialID(ptr<J2DScreen>(R(4)));}
    else if constexpr(Slot==0x60){if(R(3)&&R(4))THIS(J2DPane)->setAnimation(ptr<J2DAnmTransform>(R(4)));}
    else if constexpr(Slot==0x64){if(R(3)&&R(4))THIS(J2DPane)->setAnimation(ptr<J2DAnmColor>(R(4)));}
    else if constexpr(Slot==0x6c){if(R(3)&&R(4))THIS(J2DPane)->setAnimation(ptr<J2DAnmTextureSRTKey>(R(4)));}
    else if constexpr(Slot==0x70){if(R(3)&&R(4))THIS(J2DPane)->setAnimation(ptr<J2DAnmTevRegKey>(R(4)));}
    else if constexpr(Slot==0x138){if(R(3)&&R(4))*THIS(JUtility::TColor)=ptr<J2DPicture>(R(4))->getWhite();}
    else if constexpr(Slot==0x12c){if(R(3)&&R(4))THIS(J2DPicture)->setWhite(*ptr<JUtility::TColor>(R(4)));}
    else if constexpr(Slot==0xb8){R(3)=R(3)?hp(THIS(J2DWindow)->getContentsTexture(R(4))):0;}
    else if constexpr(Slot==0x14){if(R(3))THIS(J2DOrthoGraph)->setPort();}
    else if constexpr(Slot==0x2c){if(R(3))THIS(J2DPane)->calcMtx();}
    else if constexpr(Slot==0x110){if(R(3)&&R(4))THIS(J2DPicture)->changeTexture(ptr<const ResTIMG>(R(4)),R(5));}
    else if constexpr(Slot==0x114){if(R(3)&&R(4))THIS(J2DPicture)->changeTexture(ptr<const char>(R(4)),R(5));}
    else static_assert(Slot==~0u,"unadapted retail course virtual");
}
template<void(*F)(HCtx*)>static void step(Live&v,unsigned r4=0,unsigned r5=0){
 HCtx c{};alignas(16) u8 stack[1536];c.rt=&v;c.r[1]=hp(stack+sizeof(stack)-32);c.r[3]=hp(v.original);c.r[4]=r4;c.r[5]=r5;F(&c);
}
}
#undef R
#undef THIS
#undef GCN_CLZ32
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

struct ArenaPage {
    // PAL 8033C878: Set1..Set6 run down the columns, not across the rows.
    static constexpr ECourseID maps[6]={MINI_7,MINI_2,MINI_3,MINI_8,MINI_1,MINI_5};
    static constexpr int snap[6]={1,3,2,4,6,5};
    static constexpr ERaceMode rules[3]={BALLOON_BATTLE,ESCAPE_BATTLE,BOMB_BATTLE};
    struct Art {
        Panel layout,card[6],confirmPlate;
        const ResTIMG *words[3]{},*icons[3]{};
        J2DAnmBase *glow[6]{},*ok{};
        J2DAnmBase *slide{},*random{},*accept{},*okTint{};
        J2DAnmBase *sizeMap[6]{},*sizeName[6]{},*sizeRing[6]{},*tintMap[6]{},*tintName[6]{};
        MenuBackground* back{};
        MenuTitleLine* title{};
        int lastRule=-1;
        Art(JKRHeap *h,SceneFactory *f){
            auto a=f->getArchive(1),m=f->getArchive(4),names=f->getArchive(11);
            back=MenuBackground::ptr();title=MenuTitleLine::ptr();
            if(!back)back=new(h,4) MenuBackground(f->getArchive(9));
            if(!title)title=MenuTitleLine::create(f->getArchive(8),h);
            layout.open(m,h,"selectmaplayout",false,0x01040000);
            confirmPlate.open(f->getArchive(3),h,"courseselect_under");
            auto root=confirmPlate.screen.search(paneTag("ROOT"));
            for(auto p=root?root->getFirstChildPane():nullptr;p;p=p->getNextChildPane()){
                if(p->lcdTag()==paneTag("N_OK"))p->show();else p->hide();
            }
            const char *symbols[]={"balloon00.bti","shine00.bti","bomb00.bti"};
            for(int i=0;i<3;i++){
                char key[40];
                snprintf(key,sizeof key,"Mozi_Battle%d.bti",i+1);words[i]=menuImage(names,key);
                icons[i]=menuImage(a,symbols[i]);
            }
            // PAL 8017252C: independently clock the layout, OK and L+R panes.
            layout.show(paneTag("NRemove"),false);
            auto &ls=layout.screen;
            auto enter=clip(m,h,"selectmaplayout.bck");
            slide=bindClip(ls,ls.search(paneTag("NSlMap")),enter);
            accept=bindClip(ls,ls.search(paneTag("OK_wb11")),enter);
            random=bindClip(ls,ls.search(paneTag("NRandom")),enter);
            ok=bindClip(ls,&ls,clip(m,h,"selectmaplayout.btk"));
            okTint=bindClip(ls,&ls,clip(m,h,"selectmaplayout.bpk"));
            auto sparkle=clip(m,h,"selectmap1.bpk");
            auto spring=clip(m,h,"selectmap1.bck");
            auto tint=clip(m,h,"selectmap1.brk");
            for(int i=0;i<6;i++){
                char key[40];auto &c=card[i];auto &cs=c.screen;
                c.open(m,h,"selectmap1",false,0x01040000);
                snprintf(key,sizeof key,"BattleMapSnap%d.bti",snap[i]);
                c.set(paneTag("MapPict"),menuImage(m,key));
                snprintf(key,sizeof key,"Mozi_Map%d.bti",snap[i]);
                c.set(paneTag("Name"),menuImage(m,key));
                sizeMap[i]=bindClip(cs,cs.search(paneTag("NMap")),spring);
                sizeName[i]=bindClip(cs,cs.search(paneTag("Name")),spring);
                sizeRing[i]=bindClip(cs,cs.search(paneTag("HighL")),spring);
                tintMap[i]=bindClip(cs,cs.search(paneTag("MapPict")),tint);
                tintName[i]=bindClip(cs,cs.search(paneTag("Name")),tint);
                glow[i]=bindClip(cs,cs.search(paneTag("HighL")),sparkle);
                c.show(paneTag("NMap"),true);
                c.show(paneTag("NName"),true);
                c.show(paneTag("WMap"),true);
            }
        }
        void selectRule(){
            if(lastRule==ruleIdx)return;
            lastRule=ruleIdx;
            layout.set(paneTag("SubM"),words[ruleIdx]);
            layout.set(paneTag("BtlPict"),icons[ruleIdx]);
        }
    };
    // PAL 80173974: the two zoom tracks settle in eight frames. A separate
    // 60-frame ring pulse and name colour cycle start when the cursor moves.
    int zoom[6]{},pulseFrame=0,nameFrame=0,okFrame=0,mapAge=0,roulette=0,leave=0;
    void openMaps(){
        for(int &z:zoom)z=0;
        pulseFrame=nameFrame=okFrame=mapAge=roulette=leave=0;
        art->title->drop(MenuTitleLine::mcMapSelect);
    }
    void advanceMaps(){
        ++mapAge;
        for(int i=0;i<6;i++){
            if(i==arenaIdx){if(zoom[i]<8)++zoom[i];}
            else if(zoom[i])--zoom[i];
        }
        if(++pulseFrame==60)pulseFrame=0;
        if(++nameFrame==60)nameFrame=1;
        if(stage>=2){if(okFrame<9)++okFrame;}
        else if(okFrame)--okFrame;
    }
    void moveMap(int next){
        arenaIdx=next;nameFrame=pulseFrame=0;
        menuCue(0x20000);
    }
    bool mapInput(course39::Live &v){
        // PAL 80173158..3690. Lock the cursor during the OK transition.
        if(leave){
            if(++leave>15)v.next(Scene::SCENE_MENU);
            return false;
        }
        if(mapAge<15||okFrame!=(stage==2?9:0))return false;
        const bool both=gGamePad1P.testButton(JUTGamePad::L)&&gGamePad1P.testButton(JUTGamePad::R);
        if(roulette){
            if(++roulette>=30&&!both){
                roulette=0;stage=2;menuCue(0x20028);
            }else if((mapAge-15)%5==0)moveMap((arenaIdx+1+unsigned(OSGetTime())%5)%6);
            return false;
        }
        if(confirm()||(stage==2&&(ddEdges&4)))return true;
        if(gGamePad1P.testTrigger(JUTGamePad::B)){
            menuCue(0x20005);
            if(stage==2)stage=1;
            else{leave=1;art->title->lift();}
        }else if(stage==1){
            if(direction())moveMap(arenaIdx^1);
            else if(int x=horizontal())moveMap((arenaIdx+6+2*x)%6);
            else if(both)roulette=1;
        }
        return false;
    }
    static void pose(J2DAnmBase *t,int frame){if(t)t->setFrame(frame);}
    void prepareMaps(J2DOrthoGraph *g){
        Art &a=*art;
        int entry=leave?(leave<15?15-leave:0):mapAge;
        pose(a.slide,entry<9?entry:9);
        pose(a.accept,okFrame);pose(a.random,okFrame);
        pose(a.ok,mapAge%120);pose(a.okTint,mapAge%120);
        a.layout.show(paneTag("NRandom"),okFrame<6);
        a.layout.show(paneTag("OK_wb11"),false);
        if(okFrame)a.confirmPlate.advance(okFrame);
        a.layout.screen.animation();
        for(int i=0;i<6;i++){
            const bool here=i==arenaIdx;
            pose(a.sizeMap[i],zoom[i]);pose(a.sizeName[i],zoom[i]);
            pose(a.sizeRing[i],here?pulseFrame:0);pose(a.glow[i],here?pulseFrame:0);
            pose(a.tintMap[i],here||stage==1?1:0);
            pose(a.tintName[i],here?nameFrame:0);
            a.card[i].show(paneTag("HighL"),here);
            a.card[i].screen.animation();
        }
        // The upper LCD shares the selected photo. Restore its animated
        // geometry before drawing all six named windows on the lower LCD.
        auto &c=a.card[arenaIdx];
        auto q=c.screen.search(paneTag("NMap"));
        float sx=q->getScaleX(),sy=q->getScaleY();
        q->updateScale(2.10f);c.show(paneTag("HighL"),false);
        // Take the entire framed card and name off the upper LCD before
        // the page is swapped. Do not change the lower grid's matrices.
        float t264=leave>=15?1.f:leave?float(leave-1)/14.f:0.f;
        float dx264=610.f*t264*t264*(3.f-2.f*t264);
        c.screen.draw(304.f+dx264-q->getTranslateX(),220.f-q->getTranslateY(),g);
        q->updateScale(sx,sy);c.show(paneTag("HighL"),true);
    }
    void drawMaps(J2DOrthoGraph *g){
        Art &a=*art;
        a.layout.screen.draw(0,-33,g);
        if(okFrame){
            auto ok=a.confirmPlate.screen.search(paneTag("N_OK"));
            if(ok)a.confirmPlate.screen.draw(-30,-32,g);
        }
        auto base=a.layout.screen.search(paneTag("NSlMap"));
        for(int i=0;i<6;i++){
            auto anchor=a.layout.screen.search(paneTag("Set1")+i);
            a.card[i].screen.draw(base->getTranslateX()+anchor->getTranslateX(),
                                  base->getTranslateY()+anchor->getTranslateY()-18.f,g);
        }
    }
    Art *art=nullptr;
    int stage=1;
    void start(JKRHeap*h){
        stage=1;ddWantAuto=ddCinema=ddHideTop=0;
        auto f=SceneFactory::ptr();
        if(!f->getArchive(4)||!f->getArchive(1)||!f->getArchive(11))f->loadData(Scene::SCENE_COURSE,h);
        if(!art)art=new(h,4) Art(h,f);
        art->selectRule();
        // CHANGE STAGE returns directly from RaceApp, bypassing player selection.
        ddRetailMenuSequence(DDMusicMain);
        openMaps();
        SYSTEM_StartFadeIn(15);
    }
    void tick(course39::Live&v){
        if(v.launched)return;
        art->back->calc();art->title->calc();
        if(stage==3){
            if(course39::ddConfirmPending192())return;
            remember291(true);
            ResMgr::loadCourseData(maps[arenaIdx],ResMgr::mcOrder_2);
            stage=4;return;
        }
        if(stage==4){
            if(SYSTEM_IsFadingOut()&&ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)&&
              ResMgr::getArchive(ResMgr::mcArcCourse)&&SequenceApp::ptr()->checkFinishAllLoading()){
                v.launched=true;AppMgr::deleteCurrentApp();RaceApp::call();
            }
            return;
        }
        if(!mapInput(v)){advanceMaps();return;}
        if(stage==2){
            gSequenceInfo.setRandomSeed();gRaceInfo.setRandomSeed(OSGetTime());
            ddARMStart(2*int(rules[ruleIdx])+int(bool(ddEdges&4)));
            // DD_J280: match course OK. Fade the existing mix before
            // issuing the click. Only the blocking load waits for its tail.
            SYSTEM_StartFadeOut(15);
            if(auto audio=GetGameAudioMain())audio->fadeOutAll(15);
            menuCue(0x20002);course39::ddBeginConfirm192();
        }else menuCue(0x20003);
        ++stage;
        advanceMaps();
    }
    void paint(J2DOrthoGraph*g){
        if(!art)return;
        g->setPort();art->back->draw(g);
        prepareMaps(g);
        art->title->draw(g);
        if(!ddSetLCD(1))return;
        g->setPort();art->back->draw(g);
        drawMaps(g);
        ddSetLCD(0);
    }
};

class RetailCourseScene final:public Scene{
    ArenaPage arena;
    course39::Live v{};
public:
    RetailCourseScene(JKRArchive*a,JKRHeap*h,Cup2D*borrow):Scene(a,h){
        using namespace course39;rebase();v.arc=a;v.heap=h;v.ortho=mOrtho;
        if(!a||!h||!SceneFactory::ptr()){v.error("course archive");return;}
        if((!MenuBackground::ptr()&&!SceneFactory::ptr()->getArchive(9))||(!MenuTitleLine::ptr()&&!SceneFactory::ptr()->getArchive(8))){v.error("background/titleline");return;}
        hst(hp(v.original),hp(a));hst(hp(v.original)+4,hp(mOrtho));
        v.trophies=borrow; // Factory owns the shared Course/Records atlas.
        step<f80168418>(v,hp(a),hp(h));
    }
    ~RetailCourseScene()override{
        // PAL 80169174/194 explicitly delete under + cursor; the remaining
        // cup screens belong to the sequence heap. Background/title are
        // independently destroyed by SequenceApp *after* scenes and factory.
        delete course39::ptr<J2DScreen>(course39::hld<u32>(course39::hp(v.original)+0x27c));
        delete course39::ptr<J2DScreen>(course39::hld<u32>(course39::hp(v.original)+0x280));
    }
    void init()override{
        if(!v.ready)return;v.launched=false;v.load192=false;course39::cue192={};int prev=Scene::SCENE_NONE;
        if(arenaSelected){arena.start(v.heap);return;}
        if(auto app=SequenceApp::ptr())prev=app->ddCoursePrevious();
        // Solo178. Newly constructed SequenceApp has SCENE_NONE after a race.
        // Use PAL race return (12) for saved cup/track, back target and fade-in.
        if(ddSoloVS163 && prev==Scene::SCENE_NONE)prev=Scene::SCENE_12;
        __builtin_memcpy(v.seq+0x40,&prev,4);if(ddSoloVS163)gRaceInfo.mRaceMode=VERSUS_RACE;course39::step<course39::f80168EB8>(v);
        v.row.reset(SceneCourseSelect::mCup);
    }
    void calc()override{if(arenaSelected){arena.tick(v);return;}if(v.ready&&!v.launched&&course39::pump192(v)){
        course39::step<course39::f80169314>(v);
        v.row.tick(SceneCourseSelect::mCup);
    }}
    void draw()override{if(arenaSelected){arena.paint(mOrtho);return;}if(v.ready)course39::step<course39::f801691E8>(v);}
};
