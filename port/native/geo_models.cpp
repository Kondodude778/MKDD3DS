#include "JSystem/J3D/J3DTransform.h"
// PAL 801f2434..801f35a4. Resources are shared per model slot, animation
// clocks and shape state belong to each scene object.
#include "Sato/GeographyObjMgr.h"
#include "Sato/AnmController.h"
#include "Sato/ObjUtility.h"
#include "Sato/stMath.h"
#include "Osako/ResMgr.h"
#include <string.h>
#include <stdio.h>

void ddGeoResetObjects(GeographyObjManager &);
struct DDGeoAnimations {
    struct Track {J3DAnmBase *data; J3DMtxCalc *calc;};
    Track *tracks[5];
    u8 count[5];
};
namespace {
using Material=J3DAnmObjMaterial;
using List=JSUList<GeographyObj>;
int format(const char *name){
    if(!name || strlen(name)<3)return -1;
    const char *suffix=name+strlen(name)-3;
    const char *tags[]={"bck","bpk","btk","btp","brk"};
    if(!strcmp(suffix,"bca"))return 0;
    for(int i=0;i<5;++i)if(!strcmp(suffix,tags[i]))return i;
    return -1;
}
void *lookup(GeographyObj &o,const char *name){
    if(o.mKind>=0x0d67 && o.mKind<=0x0d6c){
        auto award=ResMgr::getArchive(ResMgr::mcArcAward);
        return award?award->getResource(name):nullptr;
    }
    char path[64];
    if(snprintf(path,sizeof path,(o.mObjFlag&32)?"/Objects/%s":"%s",name)>=int(sizeof path))return nullptr;
    if(o.mObjFlag&2){
        if(auto p=ObjUtility::getPtrMainArc(path))return p;
        return ObjUtility::getPtrCourseArc(path);
    }
    if(auto p=ObjUtility::getPtrCourseArc(path))return p;
    if(auto p=ObjUtility::getPtrMainArc(path))return p;
    return ResMgr::getPtr(ResMgr::mcArcMRAMLoc,path);
}
void loadAnimations(GeographyObj &o,DDGeoAnimations *&cache){
    auto table=o.getAnmTbl();
    if(!table){o.loadAnimation();return;}
    const unsigned n=o.getSizeAnmTbl()/sizeof(*table);
    if(!n||n>255)return;
    auto model=o.mModel.getModelData();
    if(!model)return;
    auto a=new DDGeoAnimations{};
    u8 capacity[5]={};
    for(unsigned i=0;i<n;i++){
        int t=format(table[i].fileName);
        if(t>=0)++capacity[t];
    }
    for(int t=0;t<5;t++)if(capacity[t])a->tracks[t]=new DDGeoAnimations::Track[capacity[t]]{};
    for(unsigned i=0;i<n;i++){
        int t=format(table[i].fileName);
        if(t<0)continue;
        void *raw=lookup(o,table[i].fileName);
        auto &slot=a->tracks[t][a->count[t]++];
        if(raw)switch(t){
        case 0:{J3DAnmTransform *p=nullptr;J3DAnmObjTrans::setupTransAnmData(&p,&slot.calc,model,raw);slot.data=p;break;}
        case 1:{J3DAnmColor *p=nullptr;Material::setupColorAnmData(&p,model,raw);slot.data=p;break;}
        case 2:{J3DAnmTextureSRTKey *p=nullptr;Material::setupTexSRTAnmData(&p,model,raw);slot.data=p;break;}
        case 3:{J3DAnmTexPattern *p=nullptr;Material::setupTexPatternAnmData(&p,model,raw);slot.data=p;break;}
        case 4:{J3DAnmTevRegKey *p=nullptr;Material::setupTevRegAnmData(&p,model,raw);slot.data=p;break;}
        }
        // Never renumber the remaining clips if one resource is unavailable.
        if(!slot.data||(!t&&!slot.calc)){
            OSReport("scene animation unavailable: %s\n",table[i].fileName);
            capacity[t]=0;
        }
    }
    for(int t=0;t<5;t++)a->count[t]=capacity[t];
    cache=a;
}
template<class T> void bind(T *ctrl,DDGeoAnimations &a,int type){
    for(unsigned i=0;i<a.count[type];i++){
        auto obj=ctrl->getObj(i);
        obj->mAnmBase=a.tracks[type][i].data;
        obj->initFrameCtrl(obj->mAnmBase);
        ctrl->mNowAnmNo=i;
    }
}
void attach(GeographyObj &o,DDGeoAnimations &a){
    auto c=a.count;
    if(!o.mAnmCtrl)o.mAnmCtrl=new AnmController;
    auto ctrl=o.mAnmCtrl;
    if(c[0]){
        ctrl->InitRegistration(c[0],&o.mModel);
        for(unsigned i=0;i<c[0];i++){
            auto &t=a.tracks[0][i];
            ctrl->RegisterTrans(i,static_cast<J3DAnmTransform*>(t.data),t.calc);
        }
    }
    if(c[1]||c[2]||c[3]||c[4]){
        ctrl->InitRegistrationMat({c[1],c[2],c[3],c[4]},&o.mModel);
        auto mat=ctrl->mMatData;
        bind(mat->mpCtrlColor,a,1);
        bind(mat->mpCtrlSRT,a,2);
        bind(mat->mpCtrlPattern,a,3);
        bind(mat->mpCtrlTevReg,a,4);
    }
}
}

void GeographyObjManager::createModel(JKRSolidHeap *heap,u32 flags){
    auto shared=new GeographyObj*[modelCount]();
    if(!animations)animations=new DDGeoAnimations*[modelCount]();
    for(auto l=supervisors.getFirst();l;l=l->getNext())l->getObject()->createModel(heap,flags);
    enum Pass {Normal,ShadowOnly,Block,Special};
    auto visit=[&](List &list,Pass pass){
        for(auto l=list.getFirst();l;l=l->getNext()){
            auto &o=*l->getObject();
            unsigned id=o._110;
            if(id>=modelCount){OSReport("scene model index out of range: %u\n",id);continue;}
            if(pass==Normal&&!shared[id])loadAnimations(o,animations[id]);
            if(pass==Normal||pass==Block)o.createModel(heap,flags);
            if(pass==Normal){
                if(animations[id])attach(o,*animations[id]);
                o.configAnimationMode();
            }
            if(pass!=ShadowOnly&&!shared[id]){
                o.makeSharedDL();
                shared[id]=&o;
            }
            if(pass==Special)continue;
            o.createShadowModel(heap,flags);
            auto shadow=o.mShadowMdl;
            if(shadow&&!shared[id])shadow->makeSharedDL();
            o.lockMdl();
            if(shadow){
                if(shadow->getModel())shadow->getModel()->lock();
                if(o.mObjFlag&8)shadow->_18|=1;
            }
            if(pass==Normal&&(o.mObjFlag&4))o.mModel._18|=1;
        }
    };
    visit(contactLists[0],Normal);
    visit(viewLists[1],Normal);
    visit(contactLists[1],Normal);
    visit(contactLists[2],ShadowOnly);
    for(auto &pool:subLists)visit(pool,Normal);
    visit(viewLists[0],Normal);
    visit(viewLists[2],Block);
    visit(viewLists[3],Special);
    delete[] shared;
    stSetRndPermission(1,true);
    ddGeoResetObjects(*this);
}

// 801f3cd0. Populate model slots before constructing any instance buffers.
#include "JSystem/J3D/J3DModelLoader.h"
#include "Kaneshige/TexLODControl.h"
#include "Kaneshige/RaceMgr.h"
void ddGeoLoadModels(GeographyObjManager &g){
    enum Kind {Both,Shadow,Body};
    auto load=[&](List &list,Kind kind){
        for(auto l=list.getFirst();l;l=l->getNext()){
            auto &o=*l->getObject();
            unsigned id=o._110;
            if(id>=g.modelCount)continue;
            if(kind!=Shadow){
                auto &m=g.sceneModels[id];
                if(!m){
                    auto flags=0x19200010|o.getJ3DModelDataTevStageNum();
                    auto name=o.getBmdFileName();
                    auto raw=name?lookup(o,name):nullptr;
                    if(raw)m=J3DModelLoaderDataBase::load(raw,flags);
                    if(m){
                        if(o.mKind>=0xff && o.mKind<0x10a)ExModel::setLightMask(m,GX_LIGHT1);
                        if(o.mObjFlag&0x400)ExModel::setLightMask(m,GX_LIGHT7);
                        ExModel::patchModelData(m);
                        if(o.mObjFlag&0x100)ExModel::setLODBias(m,TexLODControl::getGeographyLODBias());
                        RCMGetCourse()->setFogInfo(m);
                        m->newSharedDisplayList(0x40000);
                        if(o.mObjFlag&1){
                            m->simpleCalcMaterial(j3dDefaultMtx);
                            m->makeSharedDL();
                            g.simpleEnabled[id]=o.mKind!=0x26ae;
                        }
                    }else if(name)OSReport("scene model unavailable: %s\n",name);
                }
                o.loadmodel(m);
            }
            if(kind==Body)continue;
            auto &s=g.shadowModels[id];
            if(!s){
                auto name=o.getShadowBmdFileName();
                auto raw=name?lookup(o,name):nullptr;
                if(raw)s=J3DModelLoaderDataBase::load(raw,0x19210010);
                if(s){ExModel::patchModelData(s);s->newSharedDisplayList(0x40000);}
                else if(name)OSReport("scene shadow unavailable: %s\n",name);
            }
            o.loadShadowModel(s,o.mKind);
        }
    };
    load(g.contactLists[0],Both);
    for(auto &pool:g.subLists)load(pool,Both);
    load(g.viewLists[1],Both);
    load(g.contactLists[1],Both);
    load(g.viewLists[0],Both);
    load(g.contactLists[2],Shadow);
    load(g.viewLists[2],Both);
    for(auto l=g.supervisors.getFirst();l;l=l->getNext())l->getObject()->load();
    load(g.viewLists[3],Body);
}
