// Explicit definitions for the recovered template declarations. One owner
// per instance and pool, with constructors run by the ARM C++ startup.
#include <JSystem/JAudio/System/JASAudioThread.h>
#include <JSystem/JAudio/System/JASBankTable.h>
#include <JSystem/JAudio/System/JASTrack.h>
#include <JSystem/JAudio/Interface/JAISeMgr.h>
#include <JSystem/JAudio/JAUSectionHeap.h>

template<> JAISoundInfo *JASGlobalInstance<JAISoundInfo>::sInstance=nullptr;
template<> JASAudioThread *JASGlobalInstance<JASAudioThread>::sInstance=nullptr;
template<> JAUSectionHeap *JASGlobalInstance<JAUSectionHeap>::sInstance=nullptr;
template<> JAISoundStarter *JASGlobalInstance<JAISoundStarter>::sInstance=nullptr;
template<> JASDefaultBankTable *JASGlobalInstance<JASDefaultBankTable>::sInstance=nullptr;
template<> JAISeMgr *JASGlobalInstance<JAISeMgr>::sInstance=nullptr;
template<> JASMemPool<JAISe> JASPoolAllocObject<JAISe>::memPool_{};
template<> JASMemPool_MultiThreaded<JASChannel> JASPoolAllocObject_MultiThreaded<JASChannel>::memPool_{};
template<> JASMemPool_MultiThreaded<JASTrack> JASPoolAllocObject_MultiThreaded<JASTrack>::memPool_{};
template<> JASMemPool_MultiThreaded<JASTrack::TChannelMgr> JASPoolAllocObject_MultiThreaded<JASTrack::TChannelMgr>::memPool_{};
#include <JSystem/JAudio/JAUAudience.h>
template<> JAUSoundInfo *JASGlobalInstance<JAUSoundInfo>::sInstance=nullptr;
template<> JASMemPool<JAUDopplerAudible<4>> JASPoolAllocObject<JAUDopplerAudible<4>>::memPool_{};
#include <JSystem/JAudio/JAUSoundMgr.h>
template<> JAIStreamMgr *JASGlobalInstance<JAIStreamMgr>::sInstance=nullptr;
template<> JAISeqMgr *JASGlobalInstance<JAISeqMgr>::sInstance=nullptr;
template<> JASMemPool<JAISoundChild> JASPoolAllocObject<JAISoundChild>::memPool_{};
template<> JASMemPool<JAISeq> JASPoolAllocObject<JAISeq>::memPool_{};
template<> JASMemPool<JAIStream> JASPoolAllocObject<JAIStream>::memPool_{};
