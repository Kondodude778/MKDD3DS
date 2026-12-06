#include "runtime.h"
#include "hw/jaudio.h"
extern "C" {
#include "gcn_jaudio_bridge.h"
}
#include <cstdlib>

/* JAudio expects these services from the shared desktop runtime. */
uint8_t *g_aram;
bool g_log_enabled[LOG_COUNT] = {};
void log_msg(LogCat, const char *, ...) {}
uint32_t dma_fit(const char *, uint32_t address, uint32_t length) {
    return address <= RAM_SIZE && length <= RAM_SIZE-address ? length : 0;
}
static MkddDsp *attached;
static bool boot_mode, waiting_value;
static uint32_t boot_key, boot_address, boot_length;
static int reset(void *) {
    if (!attached) return 0;
    boot_mode=true;waiting_value=false;boot_key=boot_address=boot_length=0;
    return mkdd_dsp_send_mail(attached,0x8071feedu,false);
}
void dsp_send_mail(uint32_t value, bool interrupt) {
    if (!attached || !mkdd_dsp_send_mail(attached,value,interrupt)) std::abort();
}
static int receive(void *, uint32_t value) {
    if (!boot_mode) return jaudio_mail(value)==JAudioNext::Stay;
    if (!waiting_value) {
        if ((value&0xffff0000u)!=0x80f30000u) return 0;
        boot_key=value&0xffff; waiting_value=true; return 1;
    }
    waiting_value=false;
    switch (boot_key) {
    case 0xa001: boot_address=value; return 1;
    case 0xa002: boot_length=value; return 1;
    case 0xc002: case 0xb002: return 1;
    case 0xd001: {
        if (!boot_length) return 0;
        const uint8_t *src=mkdd_gcn_memory_resolve(attached->memory,boot_address & 0x01ffffffu,boot_length);
        if (!src) return 0;
        uint32_t hash=0;
        for (uint32_t i=0;i<boot_length;i++) { hash^=src[i]; hash=(hash<<3)|(hash>>29); }
        if (!jaudio_is_ucode(hash)) return 0;
        boot_mode=false; jaudio_boot(hash,false); return 1;
    }
    default:return 0;
    }
}
extern "C" int mkdd_jaudio_attach(MkddDsp *dsp, uint32_t hash) {
    if (!dsp || !dsp->memory || !dsp->memory->aram || attached || !jaudio_is_ucode(hash)) return 0;
    attached=dsp; g_aram=dsp->memory->aram;
    boot_mode=false;
    mkdd_dsp_set_mail_handler(dsp,receive,nullptr);
    mkdd_dsp_set_reset_handler(dsp,reset);
    jaudio_boot(hash,false);
    return 1;
}
extern "C" int mkdd_jaudio_attach_boot(MkddDsp *dsp) {
    if (!dsp || !dsp->memory || !dsp->memory->aram || attached) return 0;
    attached=dsp; g_aram=dsp->memory->aram;
    boot_mode=true; waiting_value=false; boot_key=boot_address=boot_length=0;
    mkdd_dsp_set_mail_handler(dsp,receive,nullptr);
    mkdd_dsp_set_reset_handler(dsp,reset);
    if (!mkdd_dsp_send_mail(dsp,0x8071feed,false)) { mkdd_jaudio_detach(dsp); return 0; }
    return 1;
}
extern "C" void mkdd_jaudio_detach(MkddDsp *dsp) {
    if (dsp!=attached) return;
    mkdd_dsp_set_mail_handler(dsp,nullptr,nullptr);mkdd_dsp_set_reset_handler(dsp,nullptr);attached=nullptr; g_aram=nullptr;
}
