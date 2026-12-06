extern "C" {
#include "gcn_host_thread_3ds.h"
}
#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
struct Event { std::mutex mutex;std::condition_variable cv;bool signaled=false; };
struct TestThread { std::thread thread;std::mutex mutex;std::condition_variable cv;bool done=false; };
extern "C" void LightEvent_Init(LightEvent *e,int) { e->opaque=new Event; }
extern "C" void mkdd_boot_log(const char *) {}
extern "C" Thread threadGetCurrent(void) { return nullptr; }
extern "C" void LightEvent_Signal(LightEvent *e) {
    auto *x=static_cast<Event *>(e->opaque);std::lock_guard<std::mutex> lock(x->mutex);x->signaled=true;x->cv.notify_one();
}
extern "C" void LightEvent_Wait(LightEvent *e) {
    auto *x=static_cast<Event *>(e->opaque);std::unique_lock<std::mutex> lock(x->mutex);
    x->cv.wait(lock,[&]{return x->signaled;});x->signaled=false;
}
extern "C" Thread threadCreate(void (*entry)(void *),void *arg,size_t,int,int,bool) {
    auto *t=new TestThread;
    t->thread=std::thread([=]{entry(arg);std::lock_guard<std::mutex> lock(t->mutex);t->done=true;t->cv.notify_one();});
    return t;
}
extern "C" Result threadJoin(Thread t,u64 ns) {
    std::unique_lock<std::mutex> lock(t->mutex);
    if (!t->cv.wait_for(lock,std::chrono::nanoseconds(ns),[&]{return t->done;})) return 0x09401bfe;
    lock.unlock();t->thread.join();return 0;
}
extern "C" void threadFree(Thread t) { delete t; }
static void worker(MkddHostThread *thread,void *opaque) {
    auto *phase=static_cast<std::atomic<int> *>(opaque);*phase=1;
    mkdd_host_thread_wait(thread);*phase=2;
}
static bool wait_phase(std::atomic<int> &phase,int wanted) {
    for (int i=0;i<1000 && phase.load()!=wanted;i++) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return phase.load()==wanted;
}
struct Exchange { MkddHostThread *a=nullptr,*b=nullptr;std::atomic<int> phase{0}; };
static void player_a(MkddHostThread *self,void *opaque) {
    auto *x=static_cast<Exchange *>(opaque);assert(x->phase==0);x->phase=1;
    assert(mkdd_host_thread_transfer(self,x->b));assert(x->phase==2);x->phase=3;
    mkdd_host_thread_signal(x->b);
}
static void player_b(MkddHostThread *self,void *opaque) {
    auto *x=static_cast<Exchange *>(opaque);assert(x->phase==1);x->phase=2;
    assert(mkdd_host_thread_transfer(self,x->a));assert(x->phase==3);x->phase=4;
}
int main() {
    std::atomic<int> phase{0};
    assert(!mkdd_host_thread_create(worker,&phase,1024,0x30));
    auto *t=mkdd_host_thread_create(worker,&phase,65536,0x30);assert(t);
    assert(!mkdd_host_thread_join(t,1000000));assert(phase==0);
    mkdd_host_thread_signal(t);assert(wait_phase(phase,1));
    assert(!mkdd_host_thread_join(t,1000000));
    mkdd_host_thread_signal(t);assert(wait_phase(phase,2));assert(mkdd_host_thread_join(t,1000000000));
    Exchange x;x.a=mkdd_host_thread_create(player_a,&x,65536,0x30);x.b=mkdd_host_thread_create(player_b,&x,65536,0x30);
    assert(x.a && x.b && !mkdd_host_thread_transfer(x.a,x.a));
    mkdd_host_thread_signal(x.a);assert(wait_phase(x.phase,4));
    assert(mkdd_host_thread_join(x.a,1000000000));assert(mkdd_host_thread_join(x.b,1000000000));
    std::puts("Host thread startup, wake, wait and join passed using simulated 3DS events");
    return 0;
}
