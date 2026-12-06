#include "runtime.h"
extern "C" {
#include "gcn_dsp_3ds.h"
#include "gcn_jaudio_bridge.h"
#include "gcn_recomp_memory.h"
}
#include <cassert>
#include <cstdio>
#include <cstring>
static int capture(void *opaque, const uint8_t *pcm, size_t frames) {
    size_t *count=static_cast<size_t *>(opaque); *count=frames;
    return pcm[0]==0x12 && pcm[1]==0x34;
}
static void send(MkddDsp *d,uint32_t v) {
    assert(mkdd_dsp_write16(d,0,(uint16_t)(v>>16)));
    assert(mkdd_dsp_write16(d,2,(uint16_t)v));
}
static uint32_t receive(MkddDsp *d) {
    uint16_t hi,lo; assert(mkdd_dsp_read16(d,4,&hi)); assert(hi&0x8000);
    assert(mkdd_dsp_read16(d,6,&lo)); return (uint32_t)hi<<16|lo;
}
int main() {
    mkdd_gcn_memory memory; MkddDsp dsp;
    assert(mkdd_gcn_memory_init(&memory)); mkdd_recomp_bind_memory(&memory,nullptr);
    mkdd_dsp_init(&dsp,&memory,nullptr,nullptr);
    assert(!mkdd_jaudio_attach(&dsp,0x12345678));
    assert(mkdd_jaudio_attach_boot(&dsp));
    assert(receive(&dsp)==0x8071feed);
    /* Synthetic bytes with the known hash: this tests protocol, not game ucode. */
    const uint8_t ucode[]={0,0,0x80,0x20,0x60,0xe0,0x80,0xc0,0xe0,0xc0,0x3d};
    std::memcpy(memory.ram+0x1000,ucode,sizeof(ucode));
    send(&dsp,0x80f3a001); send(&dsp,0x1000);
    send(&dsp,0x80f3a002); send(&dsp,sizeof(ucode));
    send(&dsp,0x80f3d001); send(&dsp,0);
    assert(receive(&dsp)==0xdcd10000 && receive(&dsp)==0xf3551111);
    send(&dsp,5); send(&dsp,0x81000000); send(&dsp,0x80002000);
    send(&dsp,0x80003000); send(&dsp,0x80004000); send(&dsp,0x80005000);
    assert(receive(&dsp)==0xdcd10004 && receive(&dsp)==0xf3558100);
    std::memset(memory.ram+0x6000,0xaa,0x200);
    send(&dsp,3); send(&dsp,0x82011000); send(&dsp,0x6000); send(&dsp,0x6100);
    assert(memory.ram[0x6000]==0 && memory.ram[0x6100]==0);
    assert(receive(&dsp)==0xdcd10004 && receive(&dsp)==0xf355ff00 && receive(&dsp)==0xdcd10005);
    size_t captured=0; memory.ram[0x6000]=0x12; memory.ram[0x6001]=0x34;
    mkdd_dsp_set_audio_sink(&dsp,capture,&captured);
    assert(mkdd_dsp_write16(&dsp,0x30,0) && mkdd_dsp_write16(&dsp,0x32,0x6000));
    assert(mkdd_dsp_write16(&dsp,0x36,0x8001) && mkdd_dsp_audio_pump(&dsp) && captured==8);
    mkdd_jaudio_detach(&dsp); mkdd_recomp_bind_memory(nullptr,nullptr); mkdd_gcn_memory_free(&memory);
    std::puts("JAudio commands and silent frame passed through DSP mail registers");
}
