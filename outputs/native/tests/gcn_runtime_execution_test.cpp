extern "C" {
#include "gcn_runtime_3ds.h"
#include "gcn_dispatch_3ds.h"
}
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
static std::atomic<bool> started{false},release_worker{false};
static MkddRuntime *active;
extern "C" FILE *mkdd_asset_open(const char *path) {
    char full[512];if (std::snprintf(full,sizeof(full),"outputs/sd-card/3ds/mkdd/assets/%s",path)>=(int)sizeof(full)) return nullptr;
    return std::fopen(full,"rb");
}
static void translated_stub(CPU *) {}
extern "C" RecompFn mkdd_recomp_find(uint32_t address) { return address==0x80003154?translated_stub:nullptr; }
extern "C" void orig_OSSaveContext(CPU *) { assert(false); }
extern "C" void call_indirect(CPU *cpu,uint32_t address) {
    assert(address==0x80003154 && cpu->msr==0x2032);
    assert(active && active->memory.ram[0]== 'G' && active->dol.entry==address);
    started=true;
    while (!release_worker) std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
int main() {
    MkddRuntime runtime{};active=&runtime;
    assert(mkdd_runtime_init(&runtime,nullptr,nullptr));assert(runtime.dol.entry==0x80003154);
    assert(!mkdd_runtime_start_guest(&runtime,1024,0x30));
    assert(mkdd_runtime_start_guest(&runtime,65536,0x30));
    for (int i=0;i<1000 && !started;i++) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(started);mkdd_runtime_destroy(&runtime);assert(runtime.initialized && runtime.memory.ram);
    assert(!mkdd_runtime_finish_guest(&runtime,1000000));release_worker=true;
    assert(mkdd_runtime_finish_guest(&runtime,5000000000ULL));
    mkdd_runtime_destroy(&runtime);assert(!runtime.initialized);
    std::puts("Verified PAL data -> runtime -> mocked translated entry and safe teardown");
}
