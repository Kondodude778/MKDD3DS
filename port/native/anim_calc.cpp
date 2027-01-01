// PAL 8005ad28 and 80074ec0. A standalone binding is enabled by default.
// A new material disables all slots until the first registration.
#include "JSystem/J3D/J3DMaterial.h"
#include "JSystem/J3D/J3DMaterialAnm.h"
#include "JSystem/J3D/J3DColorBlock.h"
#include "JSystem/J3D/J3DTexMtx.h"

J3DMatColorAnm::J3DMatColorAnm():mIndex(0),mAnmFlag(1),mAnm(nullptr){}
J3DTexNoAnm::J3DTexNoAnm():_04(0),mAnmFlag(1),mAnm(nullptr){}
J3DTexMtxAnm::J3DTexMtxAnm():mIndex(0),mAnmFlag(1),mAnm(nullptr){}
J3DTevColorAnm::J3DTevColorAnm():mIndex(0),mAnmFlag(1),mAnm(nullptr){}
J3DTevKColorAnm::J3DTevKColorAnm():mIndex(0),mAnmFlag(1),mAnm(nullptr){}
J3DMatColorAnm::~J3DMatColorAnm()=default;
J3DTexNoAnm::~J3DTexNoAnm()=default;
J3DTexMtxAnm::~J3DTexMtxAnm()=default;
J3DTevColorAnm::~J3DTevColorAnm()=default;
J3DTevKColorAnm::~J3DTevKColorAnm()=default;

void J3DTexNoAnm::calc(u16 *value) const{mAnm->getTexNo(_04,value);}

void J3DMaterialAnm::initialize(){
    for(auto &a:mMatColAnmList)a.setAnmFlag(false);
    for(auto &a:mTexNoAnmList)a.setAnmFlag(false);
    for(auto &a:mTexMtxAnmList)a.setAnmFlag(false);
    for(auto &a:mTevColAnmList)a.setAnmFlag(false);
    for(auto &a:mTevKColAnmList)a.setAnmFlag(false);
}
template<class T,unsigned N> static void assignSlot(T (&slots)[N],int i,T *value){
    if((unsigned)i>=N)return;
    if(value)slots[i]=*value;
    else slots[i].setAnmFlag(false);
}
void J3DMaterialAnm::setMatColorAnm(int i,J3DMatColorAnm *p){assignSlot(mMatColAnmList,i,p);}
void J3DMaterialAnm::setTexNoAnm(int i,J3DTexNoAnm *p){assignSlot(mTexNoAnmList,i,p);}
void J3DMaterialAnm::setTexMtxAnm(int i,J3DTexMtxAnm *p){assignSlot(mTexMtxAnmList,i,p);}
void J3DMaterialAnm::setTevColorAnm(int i,J3DTevColorAnm *p){assignSlot(mTevColAnmList,i,p);}
void J3DMaterialAnm::setTevKColorAnm(int i,J3DTevKColorAnm *p){assignSlot(mTevKColAnmList,i,p);}

void J3DMaterialAnm::calc(J3DMaterial *material) const{
    // A140 unroll fixed animation lists. Test the live flag and pointer
    // in order, including after callbacks that can modify later slots.
    auto color=material->getColorBlock();
    auto tev=material->getTevBlock();
    if(color)
    #pragma GCC unroll 2
    for(unsigned i=0;i<2;++i){
        const auto &a=mMatColAnmList[i];
        if(a.mAnmFlag&&a.mAnm)a.calc(color->getMatColor(i));
    }
    if(tev){
        #pragma GCC unroll 8
        for(unsigned i=0;i<8;++i){
            const auto &a=mTexNoAnmList[i];
            if(a.mAnmFlag&&a.mAnm){
                u16 tex;
                a.calc(&tex);
                tev->setTexNo(i,tex);
            }
        }
        // The PAL loop updates REG0..2, leaving PREV untouched.
        #pragma GCC unroll 3
        for(unsigned i=0;i<3;++i){
            const auto &a=mTevColAnmList[i];
            if(a.mAnmFlag&&a.mAnm)a.calc(tev->getTevColor(i));
        }
        #pragma GCC unroll 4
        for(unsigned i=0;i<4;++i){
            const auto &a=mTevKColAnmList[i];
            if(a.mAnmFlag&&a.mAnm)a.calc(tev->getTevKColor(i));
        }
    }
    auto gen=material->getTexGenBlock();
    if(gen)
    #pragma GCC unroll 8
    for(unsigned i=0;i<8;++i){
        const auto &a=mTexMtxAnmList[i];
        if(a.mAnmFlag&&a.mAnm)
            if(auto m=gen->getTexMtx(i))a.calc(&m->getTexMtxInfo().mSRT);
    }
}
