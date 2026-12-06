#include "runtime.h"
#include "hw/jaudio.h"
#include "gcn_recomp_memory.h"
#include <cassert>
#include <cstdio>
#include <vector>
uint8_t *g_aram;
bool g_log_enabled[LOG_COUNT] = {};
void log_msg(LogCat, const char *, ...) {}
uint32_t dma_fit(const char *, uint32_t address, uint32_t length) {
    return address <= RAM_SIZE && length <= RAM_SIZE-address ? length : 0;
}
static std::vector<uint32_t> mails;
void dsp_send_mail(uint32_t mail, bool) { mails.push_back(mail); }
int main() {
    mkdd_gcn_memory memory; assert(mkdd_gcn_memory_init(&memory));
    mkdd_recomp_bind_memory(&memory, nullptr); g_aram=memory.aram;
    assert(jaudio_is_ucode(0x2fcdf1ec) && !jaudio_is_ucode(0x12345678));
    jaudio_boot(0x2fcdf1ec,false);
    assert(mails.size()==2 && mails[0]==0xdcd10000 && mails[1]==0xf3551111);
    jaudio_mail(5); jaudio_mail(0x81000000); jaudio_mail(0x80002000);
    jaudio_mail(0x80003000); jaudio_mail(0x80004000); jaudio_mail(0x80005000);
    assert(mails.size()==4 && mails[2]==0xdcd10004 && mails[3]==0xf3558100);
    memset(memory.ram+0x6000,0xaa,0x200);
    jaudio_mail(3); jaudio_mail(0x82011000); jaudio_mail(0x6000); jaudio_mail(0x6100);
    assert(memory.ram[0x6000]==0 && memory.ram[0x6100]==0);
    assert(mails.size()==7 && mails[6]==0xdcd10005);
    mkdd_recomp_bind_memory(nullptr,nullptr); mkdd_gcn_memory_free(&memory);
    std::puts("Upstream JAudio boot, command and silent frame exercised against checked memory");
}
