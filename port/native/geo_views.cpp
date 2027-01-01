// DD_J292
// PAL 801f4d74..801f5348. The foreground view pass alone walks backwards.
#include "Sato/GeographyObjMgr.h"
#include "Yamamoto/kartCamera.h"
#include "JSystem/J3D/J3DSys.h"

// J264M. Each active primary view owns its opacity table. Never change a
// shared material, a simulation flag or a model's other view bits.
#include "Kaneshige/Objects/GeoCar.h"
extern "C" {
extern int ddM1Pass,ddLowerUI;
unsigned ddDistance264[18],ddFadeStats[10],ddFadeOpacity,ddFadeCount;
}
extern "C" unsigned ddOptimized268;
extern "C" unsigned ddCastle296;
static inline bool ddCastleHide296(unsigned mask,unsigned kind){
    if(kind==4702)return mask&1;
    if(kind==4706||kind==4707)return mask&2;
    return (kind==4703||kind==4704)&&(mask&4);
}
namespace Distance264 {
enum Group { Wood, Tree, Small, Car, Large, Special, Train, Shadow, Other };
struct Entry { const void *owner; unsigned stamp,alpha; };
static Entry entries[256];
static unsigned stamp,ramp;
static Mtx camera;
static float eye[3],trainD2;
static bool valid,trainChecked;
// DD_SIGHT306. Resolve once per view, only for large scenery.
struct SceneryBand {
    float distance,span,inv;
    constexpr SceneryBand(float d,float w):distance(d),span(w),inv(1.f/w){}
};
static constexpr SceneryBand standardBand{7500.f,1100.f};
static SceneryBand scenery=standardBand;
static SceneryBand courseBand(unsigned plan){
    switch(plan){
        case 4:case 5:return {14000.f,3600.f}; // Desert, DesertL
        case 6:case 7:return {9500.f,2300.f}; // Diddy, DiddyL
        case 8:case 9:return {7500.f,1100.f}; // Donkey, DonkeyL
        case 12:case 15:return {12000.f,3500.f}; // Luigi, LuigiL
        case 13:case 14:return {12000.f,3500.f}; // Luigi2, Luigi2L
        case 16:case 17:return {14000.f,4000.f}; // Mario, MarioL
        case 22:case 23:return {23000.f,6000.f}; // Peach, PeachL
        case 26:case 27:return {9500.f,2000.f}; // Snow, SnowL
        case 28:case 29:return {10500.f,2200.f}; // Waluigi, WaluigiL
        default:return standardBand;
    }
}
static void start(const float *pos,const float (*m)[4],unsigned plan){
    for(int j=0;j<3;++j)if(!(__builtin_fabsf(pos[j])<200000.f))return;
    __builtin_memcpy(eye,pos,sizeof eye);
    __builtin_memcpy(camera,m,sizeof camera);
    scenery=courseBand(plan);
    valid=true;trainChecked=false;
    if(!++stamp){__builtin_memset(entries,0,sizeof entries);stamp=1;}
    ++ddDistance264[0];
}
static bool active(unsigned view,const float (*m)[4]){
    return !view && valid && ramp && !ddM1Pass && ExModel::sClippingOn &&
           !__builtin_memcmp(camera,m,sizeof camera);
}
static Entry *slot(const void *ptr){
    unsigned i=(((unsigned long)ptr>>4)*2654435769u>>24)&255;
    for(unsigned k=0;k<256;++k,i=(i+1)&255){
        auto &e=entries[i];
        if(e.stamp!=stamp||e.owner==ptr)return &e;
    }
    return nullptr;
}
static void record(const void *key,unsigned alpha){
    Entry *e=slot(key);
    if(!e){++ddFadeStats[9];return;}
    *e={key,stamp,alpha};++ddFadeCount;
}
// Keep the original margin for every other distance class.
// The first 12 displayed race views blend out the full intro scenery.
static unsigned opacity(float d2,float nearEdge,const SceneryBand &band=standardBand){
    if(!ramp || !(d2>nearEdge*nearEdge && d2<4.e11f))return 255;
    float farEdge=nearEdge+band.span;
    float t=1.f;
    if(d2<farEdge*farEdge){
        t=(__builtin_sqrtf(d2)-nearEdge)*band.inv;
        t=t*t*(3.f-2.f*t);
    }
    return 255u-unsigned(255.f*t*(float(ramp)*(1.f/12.f))+.5f);
}
static void train(JSUList<GeographyObj> &list){
    trainD2=4.e11f;
    for(auto l=list.getFirst();l;l=l->getNext()){
        auto o=l->getObject();
        if(o->mKind!=4009 && o->mKind!=4010)continue;
        float x=o->mPos.x-eye[0],y=o->mPos.y-eye[1],z=o->mPos.z-eye[2];
        float d=x*x+y*y+z*z;
        if(!(d<4.e11f)){trainD2=0;break;}
        if(d<trainD2)trainD2=d;
    }
    trainChecked=true;
}
static bool decide(GeographyObj *o,JSUList<GeographyObj> &list,float scale){
    constexpr float trafficDistance=15000.f;
    constexpr float trafficShadowDistance=10000.f;
    constexpr float sceneryDistance=5500.f;
    const SceneryBand *band=&standardBand; // DD_LARGE305
    constexpr float interactionDistance=15000.f;
    constexpr float interactionShadowDistance=10000.f;
    constexpr float pickupDistance=13000.f;
    constexpr float pickupShadowDistance=5000.f;
    unsigned group;
    const int id=o->mKind;
    bool pickup=false,interactive=false;
    switch(id){
        // Treat GeoItemCar as a pickup. Keep respawn and acquisition independent of clipping.
        case 1:case 10:case 12:case 3430:case 3502:case 4008:case 9906:
            pickup=true;group=Other;break;
        case 4001: group=Car;break;
        case 4002:case 4003: group=Large;break;
        case 4005:case 4006:case 4007: group=Special;break;
        case 4009:case 4010: group=Train;break;
        case 4095:case 4096:case 4097:case 4098:case 4099: group=Shadow;break;
        // Keep the independent foliage and small-prop counters.
        case 4505: group=Wood;break;
        case 3703: group=Small;break;
        case 3405:case 3455:case 3701:case 4504:case 4516:case 5010:
            group=Tree;break;
        // The large fire-breathing statue belongs to the scenery visible at all distances.
        case 3301: // BabyKanran: wheel and gondolas share a single model.
        case 4703:case 4205:return false; // GeoVision includes both bezel and live image.
        case 7:case 9:case 16:case 17:case 19:case 3401:case 3492:case 3493:
        case 3490:case 3491:case 3503:case 4501:case 4512:case 5009:return false;
        // Visual parents and child hazards share the long range even when
        // their hit flags are temporarily off or held by a different actor.
        case 4701:case 4702:case 4704:case 4705:case 4706:case 4707:
        case 4201:case 4202:case 4203:case 4206: // stadium fire and moving wall
        case 4503:case 4510:case 4511: // rolling rock, geyser and sensor
        case 4513:case 4514:case 4515:case 4517:case 4519:case 4520:
        case 3704:case 3705:case 3706:case 3711:case 3712:case 3713:
        case 3402:case 3504:case 3505:case 3599:case 4903:
        case 5001:case 5003:case 5005:case 5006:case 5007:case 5008:
        case 5101:case 5102:case 5103:case 5104:case 5106:case 5108:
        case 9908:case 3:
            interactive=true;group=Other;break;
        // Spectators and decorative props may have generic bounding shapes.
        case 3404:case 3406:case 3702:case 4207:case 4210:
        case 4507:case 4509:case 4518:
            group=Other;break;
        default:
            if(id>=255&&id<=265)return false;
            group=Other;
            interactive=!(id>=3407&&id<=3421)&&o->mBoundsNum&&!(o->mObjFlag&0x80);
            break;
    }
    const bool vehicle=group==Car||group==Large||group==Special||group==Train;
    float limit=sceneryDistance;
    if(pickup)limit=pickupDistance;
    else if(vehicle)limit=trafficDistance;
    else if(group==Shadow)limit=trafficShadowDistance;
    else if(interactive)limit=interactionDistance;
    else if(group==Wood||group==Tree||
            id==3406||id==4208||id==5107|| // fountain, stadium pipe, large snow lights
            id==3710||id==3714||id==5004)  // airship, mushroom and desert balloons
    {
        band=&scenery;
        limit=band->distance;
    }
    auto &model=o->mModel;
    if(model.mLevelCnt!=1 || !model.isAvailable())return false;
    auto data=model.getModelData();
    if(!data->getJointNum())return false;
    auto joint=data->getJointNodePointer(0);
    if(!joint || !(scale>0.f&&scale<256.f))return false;
    bool shown=model.getModel()?!model.isAllShapePacketHidding(0,0):!(model._1a&1);
    if(!shown&&!o->mShadowMdl)return false;
    float radius=joint->getRadius()*scale;
    if(!(radius>=0.f && radius<200000.f))return false;
    unsigned alpha,shadowAlpha=255;
    if(group==Train || id==4095 || id==4096){
        if(!trainChecked)train(list);
        alpha=opacity(trainD2,limit);
        if(vehicle&&o->mShadowMdl)shadowAlpha=opacity(trainD2,trafficShadowDistance);
    }else{
        float x=o->mPos.x-eye[0],y=o->mPos.y-eye[1],z=o->mPos.z-eye[2];
        float d2=x*x+y*y+z*z;
        if(group>=Car && group<=Special){
            JGeometry::TVec3f dir;
            static_cast<GeoCar*>(o)->getFrontDirection(&dir);
            float approach=-(x*dir.x+z*dir.z);
            if(approach>0.f)limit+=approach<2000.f?approach*.25f:500.f;
        }
        if(group==Shadow && radius>1400.f)radius=1400.f;
        alpha=opacity(d2,limit+radius,*band);
        if(o->mShadowMdl){
            if(pickup)shadowAlpha=opacity(d2,pickupShadowDistance+radius);
            else if(vehicle)shadowAlpha=opacity(d2,trafficShadowDistance+radius);
            else if(interactive)shadowAlpha=opacity(d2,interactionShadowDistance+radius);
        }
    }
    if(!vehicle&&!pickup&&!interactive)shadowAlpha=alpha;
    if(shadowAlpha<255 && o->mShadowMdl)record(o->mShadowMdl,shadowAlpha);
    if(!shown)return false;
    unsigned *stats=group==Other?ddFadeStats:ddDistance264+2+group*2;
    ++stats[0];
    if(!alpha){++stats[1];return true;}
    if(alpha<255){
        ++ddFadeStats[2];
        if(model.getModel())record(model.getModel(),alpha);
        else record(&model,alpha);
    }
    return false;
}
}
extern "C" void ddStartFade264(int go){
    using namespace Distance264;
    if(!go||!ddOptimized268){ramp=0;++ddFadeStats[3];}
    else if(valid){if(ramp<12)++ramp;++ddFadeStats[4];}
}
// Three disjoint islands in Nokonoko shape 0, in authored index order.
// Camera space includes the course root. Keep the 1100-unit prop fade.
extern "C" unsigned ddWhirlMask272(const float v[3][4]){
    if(!ddOptimized268 || !Distance264::ramp || ddM1Pass || ddLowerUI)return 0xffffffu;
    static constexpr float centers[3][3]={{41001.38f,370.56f,29847.01f},
        {10861.18f,71.91f,12948.73f},{1981.28f,116.31f,15650.71f}};
    unsigned mask=0;
    for(unsigned i=0;i<3;i++){
        float d=0;
        for(unsigned j=0;j<3;j++){
            float q=v[j][3];
            for(unsigned k=0;k<3;k++)q+=v[j][k]*centers[i][k];
            d+=q*q;
        }
        mask|=Distance264::opacity(d,15000.f)<<(8*i);
    }
    return mask;
}
extern "C" unsigned ddReadFade264(const void *ptr){
    using namespace Distance264;
    if(!ptr||!valid||!ramp||!ddFadeCount||ddM1Pass||ddLowerUI)return 255;
    auto e=slot(ptr);
    return e&&e->stamp==stamp?e->alpha:255;
}
extern "C" void ddResetDistance264(){
    using namespace Distance264;
    scenery=standardBand;
    valid=trainChecked=false;ramp=stamp=ddFadeOpacity=ddFadeCount=0;
    __builtin_memset(entries,0,sizeof entries);
    __builtin_memset(ddDistance264,0,sizeof ddDistance264);
    __builtin_memset(ddFadeStats,0,sizeof ddFadeStats);
}

// J243. Scene table index is set only after the course fingerprint and run map match.
// View masks never feed the collision, AI, kart, held item or animation systems.
extern "C" {
 extern unsigned ddStats230[7];
 unsigned ddProps243[8];
 int ddPropsScope243;
}
namespace Props243 {
struct Eye { unsigned key; unsigned short offset,count; };
struct Plan { unsigned short n,views; const unsigned *keys; const Eye *eye; const unsigned char *bits; };
#include "tables/prop_visibility.inc"
#line 369

// At most 127 distinct keys in a plan. A zero word terminates every probe.
static const Eye *cached;
static unsigned slots[256];
static unsigned bucket(unsigned k){return (k*2654435769u)>>24;}
static bool identity;
static float viewed[3][4];
static const Eye *current;
static float local[3][4];
static unsigned key(int x,int y,int z){
 if((unsigned(x+128)|unsigned(y+128)|unsigned(z+128))>=256u)return ~0u;
 return (unsigned(x+128)<<16)|(unsigned(y+128)<<8)|unsigned(z+128);
}
static int down(float t){int i=int(t);return i-(t<float(i));}
static float coord(int i,float x,float y,float z){
 return (x-local[0][3])*local[0][i]+(y-local[1][3])*local[1][i]+(z-local[2][3])*local[2][i];
}
}
// The model transform includes any ship motion and the authored root.
extern "C" __attribute__((noinline,noclone)) int ddView243(unsigned id,const float (*m)[4],const float (*v)[4]){
 using namespace Props243;
 current=nullptr;ddPropsScope243=0;Distance264::valid=false;ddFadeCount=0;
 if(!id||id>sizeof(plans)/sizeof(*plans)||!m||!v)return 0;
 const Plan& p=plans[id-1];++ddProps243[0];

 float eye[3];
 for(int i=0;i<3;i++){
  for(int j=0;j<=i;j++)for(int h=0;h<2;h++){auto a=h?m:v;
   float d=a[i][0]*a[j][0]+a[i][1]*a[j][1]+a[i][2]*a[j][2];
   if(!(__builtin_fabsf(d-(i==j?1.f:0.f))<.00005f))return 0;
  }
  eye[i]=-(v[0][i]*v[0][3]+v[1][i]*v[1][3]+v[2][i]*v[2][3]);
 }
 if(ddOptimized268)Distance264::start(eye,v,id);
 if(!p.views)return 0;
 __builtin_memcpy(local,m,sizeof local);
 float x=coord(0,eye[0],eye[1],eye[2]),y=coord(1,eye[0],eye[1],eye[2]),z=coord(2,eye[0],eye[1],eye[2]);
 if(!(__builtin_fabsf(x)<131072&&__builtin_fabsf(y)<131072&&__builtin_fabsf(z)<131072))return 0;
 unsigned k=key(down(x*(1.f/1600)),down(y*.001f),down(z*(1.f/1600)));
 unsigned lo=0,hi=p.views;
 while(lo<hi){unsigned mid=(lo+hi)/2;if(p.eye[mid].key<k)lo=mid+1;else hi=mid;}
 if(lo==p.views||p.eye[lo].key!=k)return 0;
 current=p.eye+lo;
 if(current!=cached){
  __builtin_memset(slots,0,sizeof slots);
  for(unsigned i=0;i<current->count;i++){
   unsigned code=p.bits[current->offset+i],target=p.keys[code>>1],h=bucket(target);
   while(slots[h])h=(h+1)&255;
   slots[h]=target|((1u+(code&1))<<24);
  }
  cached=current;
 }
 static const float unit[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}};
 identity=!__builtin_memcmp(m,unit,sizeof unit);
 __builtin_memcpy(viewed,v,sizeof viewed);
 ++ddProps243[1];return 1;
}
extern "C" __attribute__((noinline,noclone)) int ddBlocked243(float x,float y,float z,float radius){
 using namespace Props243;
 if(!current||!(radius>0.f&&radius<1536.f))return 0;
 ++ddProps243[2];
 float a=x,b=y,c=z;
 if(!identity){a=coord(0,x,y,z);b=coord(1,x,y,z);c=coord(2,x,y,z);}
 if(!(__builtin_fabsf(a)<131072&&__builtin_fabsf(b)<131072&&__builtin_fabsf(c)<131072))return 0;
 int u=down(a*(1.f/1024)+.5f),v=down(b*(1.f/1024)+.5f),w=down(c*(1.f/1024)+.5f);
 unsigned k=key(u,v,w);
 unsigned h=bucket(k),word=slots[h];
 while(word&&(word&0xffffffu)!=k){h=(h+1)&255;word=slots[h];}
 if(!word)return 0;
 // Entire live sphere must fit. Never borrow a neighbour's occlusion.
 float reach=((word>>24)==2?1536.f:768.f)-radius-8.f;
 if(!(__builtin_fabsf(a-u*1024)<reach&&__builtin_fabsf(b-v*1024)<reach&&__builtin_fabsf(c-w*1024)<reach))return 0;
 ++ddProps243[3];return 1;
}

namespace {
using List = JSUList<GeographyObj>;
void updateNormal(List &list) {
    for (auto link=list.getFirst(); link; link=link->getNext())
        link->getObject()->update_norm();
}
void setView(List &list,u32 view) {
    for (auto link=list.getFirst(); link; link=link->getNext())
        link->getObject()->setCurrentViewNo(view);
}
template<bool reverse=false>
void clipView(List &list,u32 view,J3DUClipper *clipper) {
    const bool distance264=Distance264::active(view,j3dSys.getViewMtx());
    const unsigned block296=(!view && !ddM1Pass)?ddCastle296:0;
    const bool primary243=!view && Props243::current &&
        !__builtin_memcmp(Props243::viewed,j3dSys.getViewMtx(),sizeof Props243::viewed);
    for (auto link=reverse?list.getLast():list.getFirst(); link;
         link=reverse?link->getPrev():link->getNext()) {
        auto obj=link->getObject();
        if (obj->mGeoObjFlag & 0x20)
            obj->mModel.hide();
        else if (block296 && !(obj->mObjFlag & 0x200) && ddCastleHide296(block296,obj->mKind)){
            // Same view bits that clipBySphere restores on re-entry.
            obj->mModel.hide(view);
        }
        else if (!(obj->mObjFlag & 0x200)){
            ddPropsScope243=(primary243 && obj->mModel.mLevelCnt==1);
            float scale=obj->getAxisMaxScale();
            obj->mModel.clipBySphere(view,clipper,j3dSys.getViewMtx(),scale);
            ddPropsScope243=0;
            if(distance264){
                ++ddDistance264[1];
                if(Distance264::decide(obj,list,scale))obj->mModel.hide(view);
            }
        }
        obj->viewCalc(view);
    }
}
}

void GeographyObjManager::update() {
    updateNormal(contactLists[0]);
    updateNormal(viewLists[1]);
}
void GeographyObjManager::update_foreground() {
    updateNormal(viewLists[0]);
}
void GeographyObjManager::update_groundObj() {
    List *ground[]={&contactLists[1],&viewLists[2],&viewLists[3]};
    for (auto list:ground)
        for (auto link=list->getFirst(); link; link=link->getNext())
            link->getObject()->update();
}

void GeographyObjManager::viewCalc(u32 view) {
    auto clipper=GetKartCtrl()->getKartCam(view)->GetClipper();
    clipView(contactLists[0],view,clipper);
    clipView(viewLists[1],view,clipper);
}
void GeographyObjManager::viewCalc_foreground(u32 view) {
    clipView<true>(viewLists[0],view,GetKartCtrl()->getKartCam(view)->GetClipper());
}
void GeographyObjManager::viewCalc_groundObj(u32 view) {
    auto clipper=GetKartCtrl()->getKartCam(view)->GetClipper();
    clipView(contactLists[1],view,clipper);
    clipView(viewLists[2],view,clipper);
    for (auto link=viewLists[3].getFirst(); link; link=link->getNext())
        link->getObject()->viewCalc(view);
}

void GeographyObjManager::setCurrentViewNo(u32 view) {
    setView(contactLists[0],view);
    setView(viewLists[1],view);
}
void GeographyObjManager::setCurrentViewNo_foreground(u32 view) {
    setView(viewLists[0],view);
}
void GeographyObjManager::setCurrentViewNo_groundObj(u32 view) {
    setView(contactLists[1],view);
    setView(viewLists[2],view);
    setView(viewLists[3],view);
}

// PAL 801f54d0..801f56dc. A drawer can request several passes per model.
// Keep the per-pass order across the normal and generated object lists.
#include "Kaneshige/SimpleDrawer.h"
namespace {
// Object slots and list membership are fixed while SimpleDrawer visits
// one model. Cache only the order, never visibility or material results.
struct Pass129 {
    GeographyObj *ordered[48];
    unsigned count=0;
    __attribute__((always_inline)) bool append(List &list,unsigned id){
        for(auto link=list.getFirst();link;link=link->getNext()){
            auto obj=link->getObject();
            if(obj->_110!=id)continue;
            if(count==48)return false;
            ordered[count++]=obj;
        }
        return true;
    }
    // Scene225 shared slots. Only these object classes set their shared
    // BTP/BTK frame and constant TEV register, then call GeographyObj::simpleDraw.
    // They neither advance a clock nor consume those writes before that call.
    // Only collapse an overwritten prefix. Retain the final writer unconditionally.
    bool canFold(u32 view,J3DModelData *model) const {
        if(count<2 || view>=4)return false;
        int id=ordered[0]->mKind;
        switch(id){
        case 4001: case 4002: case 4003: case 4005: case 4006: case 4010: break;
        default:return false;
        }
        for(unsigned j=0;j<count;++j){
            auto *o=ordered[j];
            if(o->mKind!=id || o->mModel.getModelData()!=model ||
               !o->tstObjFlagSimpleDraw())return false;
        }
        return true;
    }
    void sharedDraw(u32 view,SimpleDrawer &drawer) const {
        const bool checking=drawer.isPhaseCheckHidding();
        const unsigned bit=1u<<view;
        for(unsigned j=0;j+1<count;++j){
            auto *o=ordered[j];
            if(checking || (o->mModel._1a&bit))
                o->GeographyObj::simpleDraw(view);
            else o->simpleDraw(view);
        }
        ordered[count-1]->simpleDraw(view);
    }
    __attribute__((always_inline)) void draw(u32 view)const{
        for(unsigned j=0;j<count;++j)ordered[j]->simpleDraw(view);
    }
};
void drawGroup(List &list,unsigned id,u32 view){
    for(auto link=list.getFirst();link;link=link->getNext()){
        auto obj=link->getObject();
        if(obj->_110==id)obj->simpleDraw(view);
    }
}
}
void GeographyObjManager::drawSimpleModel(u32 view){
    SimpleDrawer drawer;
    for(unsigned i=0;i<normalCount;++i){
        if(!simpleEnabled[i]||!sceneModels[i])continue;
        drawer.drawInit(sceneModels[i]);
        if(!drawer.loadPreDrawSetting())continue;
        Pass129 p;
        if(p.append(contactLists[0],i)&&p.append(viewLists[1],i)){
            if(p.canFold(view,sceneModels[i])){
                do p.sharedDraw(view,drawer); while(drawer.loadPreDrawSetting());
            }else do p.draw(view); while(drawer.loadPreDrawSetting());
        }else do {
            drawGroup(contactLists[0],i,view);
            drawGroup(viewLists[1],i,view);
        } while(drawer.loadPreDrawSetting());
    }
}
void GeographyObjManager::drawSimpleModel_groundObj(u32 view){
    SimpleDrawer drawer;
    for(unsigned i=normalCount;i<unsigned(normalCount)+groundCount;++i){
        if(!simpleEnabled[i]||!sceneModels[i])continue;
        drawer.drawInit(sceneModels[i]);
        if(!drawer.loadPreDrawSetting())continue;
        Pass129 p;
        if(p.append(contactLists[1],i)){
            do p.draw(view); while(drawer.loadPreDrawSetting());
        }else do drawGroup(contactLists[1],i,view); while(drawer.loadPreDrawSetting());
    }
    for(auto link=viewLists[3].getFirst();link;link=link->getNext())
        link->getObject()->simpleDraw(view);
}
TJugem *GeographyObjManager::getJugem(int view) const{
    return mJugem[view];
}
TBalloonManager *GeographyObjManager::getBalloonMgr(int kart) const{
    return balloons[kart];
}
