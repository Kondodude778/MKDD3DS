// PAL SceneFactory and persistent J2D screens. Animation controllers are
// independent per pane, with one decoded copy per clip per screen.
#include "Kameda/SceneFactory.h"
#include "Kameda/SceneTitle.h"
#include "Inagaki/GameAudioMain.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/J2D/J2DGrafContext.h"
#include "Osako/SequenceApp.h"
#include "Osako/MenuBackground.h"
#include "Osako/MenuTitleLine.h"
#include "Osako/system.h"
#include "Osako/kartPad.h"
#include "kartLocale.h"
#include <stdio.h>
#include "Kameda/SceneMenu.h"
#include "Kameda/SceneCourseSelect.h"
#include "Kameda/SequenceInfo.h"
#include "Kaneshige/RaceInfo.h"
#include "Osako/AppMgr.h"
#include "Osako/RaceApp.h"
#include "Osako/ResMgr.h"
#include "Osako/Kart2DCommon.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/J2D/J2DMaterial.h"
extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);
namespace {
void *clip(JKRArchive *arc,JKRHeap *heap,const char *name){
    auto src=JKRFileLoader::getGlbResource(name,arc);
    if(!src)return nullptr;
    unsigned size=arc->getExpandedResSize(src);
    if(size<64||size>0x1000000)return nullptr;
    auto dst=heap->alloc(size,4);
    if(dst&&ddDecodeMenuClip(dst,src,size))return dst;
    if(dst)heap->free(dst);
    return nullptr;
}
J2DAnmBase *bindClip(J2DScreen &screen,J2DPane *pane,void *data){
    if(!data||!pane)return nullptr;
    auto a=J2DAnmLoaderDataBase::load(data);
    if(!a)return nullptr;
    a->searchUpdateMaterialID(&screen);
    pane->setAnimation(a);
    return a;
}
void menuCue(unsigned id){
    if(auto audio=GetGameAudioMain())audio->startSystemSe(id);
}
bool confirm(){return gGamePad1P.testTrigger(JUTGamePad::A|JUTGamePad::START);}
int direction(){
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_UP|JUTGamePad::DPAD_UP))return -1;
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_DOWN|JUTGamePad::DPAD_DOWN))return 1;
    return 0;
}
class Title final:public SceneTitle {
    J2DScreen screen;
    J2DPane *pane[13]{};
    J2DAnmBase *transform[13]{},*color[13]{},*scroll=nullptr;
    unsigned phase=0,selected=0,age[4]{},pulse[4]{};
    bool opened=false;
public:
    Title(JKRArchive *a,JKRHeap *h):SceneTitle(a,h){
        if(!screen.setPriority("title.blo",0x40000,a))OSPanic(__FILE__,__LINE__,"title layout");
        auto bck=clip(a,h,"title.bck"),brk=clip(a,h,"title.brk");
        for(int i=0;i<13;i++){
            pane[i]=screen.search(mTitleBckBrkTag[i]);
            transform[i]=bindClip(screen,pane[i],bck);
            color[i]=bindClip(screen,pane[i],brk);
            if(!transform[i]||!color[i])OSPanic(__FILE__,__LINE__,"title pane %d",i);
        }
        scroll=bindClip(screen,pane[12],clip(a,h,"title.btk"));
        if(!scroll)OSPanic(__FILE__,__LINE__,"title scroll");
    }
    void init() override{
        phase=selected=0;opened=false;
        for(int i=0;i<4;i++)age[i]=pulse[i]=0;
        for(int i=0;i<12;i++)pane[i]->hide();
        pane[12]->show();
        SYSTEM_StartFadeIn(15);
    }
    void draw() override{
        mOrtho->setPort();
        screen.draw(0,0,mOrtho);
    }
    void calc() override{
        if(SYSTEM_IsFadingIn()){
            if(!opened){
                if(confirm()){menuCue(0x20001);opened=true;}
            }else if(gGamePad1P.testTrigger(JUTGamePad::B)){
                menuCue(0x20004);opened=false;selected=0;
            }else{
                int delta=direction();
                if(delta)menuCue(0x20000);
                if(confirm())menuCue(0x20002);
                selected=(selected+4+delta)%4;
                if(confirm()&&selected==0)SequenceApp::ptr()->setNextScene(SCENE_MENU);
            }
        }
        // PAL 8012d98c and 8012e328. The arrows and label use
        // different frame ranges even though they share the BCK.
        phase=(phase+1)%240;
        scroll->setFrame(phase);
        color[12]->setFrame(phase);
        if(opened)pane[12]->hide();else pane[12]->show();
        for(unsigned i=0;i<4;i++){
            bool active=opened&&selected==i;
            if(active){
                if(age[i]<89)++age[i];
                if(pulse[i]<4)++pulse[i];
            }else{
                age[i]=0;
                if(pulse[i])--pulse[i];
            }
            for(unsigned k=i;k<12;k+=4){
                if(opened)pane[k]->show();else pane[k]->hide();
                transform[k]->setFrame(k<8?age[i]:pulse[i]);
                color[k]->setFrame(k<8?age[i]:unsigned(active));
            }
        }
        screen.animation();
    }
};
#include "selection.inc"
}
SceneFactory *SceneFactory::mspSceneFactory;
SceneFactory::SceneFactory():mArchives{},mCourseName(nullptr),mBattleName(nullptr),mCup(nullptr){}
SceneFactory::~SceneFactory(){
    for(auto a:mArchives)if(a)a->unmount();
    if(mspSceneFactory==this)mspSceneFactory=nullptr;
}
void SceneFactory::loadData(Scene::SceneType type,JKRHeap *heap){
    if(type!=Scene::SCENE_TITLE&&type!=Scene::SCENE_MENU&&type!=Scene::SCENE_COURSE)return;
    auto &a=mArchives[type];
    if(a)return;
    char path[96];
    // The PAL factory stores the common background and localized title
    // line in archive slots 9 and 8. Publish menu after both mounts.
    if(type==Scene::SCENE_MENU){
        if(!mArchives[9])mArchives[9]=JKRMountArchive("/SceneData/back.arc",JKRArchive::MOUNT_MEM,heap,JKRArchive::MOUNT_DIRECTION_HEAD);
        snprintf(path,sizeof path,"/SceneData/%s/titleline.arc",KartLocale::getLanguageName());
        if(!mArchives[8])mArchives[8]=JKRMountArchive(path,JKRArchive::MOUNT_MEM,heap,JKRArchive::MOUNT_DIRECTION_HEAD);
    }
    snprintf(path,sizeof path,"/SceneData/%s/%s.arc",KartLocale::getLanguageName(),
             type==Scene::SCENE_TITLE?"title":type==Scene::SCENE_COURSE?"courseselect":"menu");
    a=JKRMountArchive(path,JKRArchive::MOUNT_MEM,heap,JKRArchive::MOUNT_DIRECTION_HEAD);
    if(!a)OSReport("Missing scene %s\n",path);
}
Scene *SceneFactory::createScene(Scene::SceneType type,JKRHeap *heap){
    if(type==Scene::SCENE_TITLE&&mArchives[type])return new(heap,4) Title(mArchives[type],heap);
    if(type==Scene::SCENE_MENU&&mArchives[type])return new(heap,4) DriverCount(mArchives[type],heap);
    OSReport("Unavailable scene %d\n",int(type));
    return nullptr;
}
