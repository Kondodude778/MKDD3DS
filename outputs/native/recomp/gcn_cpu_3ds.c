#include "recomp.h"
#include "gcn_mmu_3ds.h"
#include "gcn_recomp_memory.h"
#include "gcn_guest_clock.h"
#include "gcn_cpu_3ds.h"
#include <stdlib.h>
#include <string.h>

/* Partial CPU helpers. Timers and exception handling remain incomplete. */
static uint32_t hw_spr[1024];
void mkdd_cpu_reset(void) { memset(hw_spr,0,sizeof(hw_spr)); }
static int is_hardware(uint32_t s) {
    return s==25 || (s>=528 && s<=543) || (s>=920 && s<=923) ||
           (s>=936 && s<=958) || s==1008 || s==1009 || (s>=1013 && s<=1019);
}
static uint32_t *reg(CPU *c,uint32_t s) { s&=1023; return is_hardware(s)?&hw_spr[s]:&c->spr[s]; }
uint32_t hle_mfspr(CPU *c,uint32_t s) {
    s&=1023;
    if (s==22 || s==268 || s==269) return mkdd_guest_clock_read_spr(s);
    uint32_t v=*reg(c,s);
    if (s==921) return v&~1u;
    if (s==920) return v&~0x0f000000u;
    return v;
}
void hle_mtspr(CPU *c,uint32_t s,uint32_t v) {
    s&=1023;
    if (s==22 || s==284 || s==285) { if (!mkdd_guest_clock_write_spr(s,v)) abort();return; }
    if (s==25 && !mkdd_mmu_set_bound_sdr1(v)) abort();
    if (s==921) g_gp_len=0;
    if (s==923 && (v&2)) {
        uint32_t upper=hw_spr[922];
        uint32_t blocks=((upper&31u)<<2)|((v>>2)&3u);
        if (!blocks) blocks=128;
        size_t bytes=(size_t)blocks*32;
        uint32_t main_address=upper&~31u,cache_address=v&~31u;
        uint8_t *main=mkdd_recomp_host(main_address,bytes,!(v&0x10));
        uint8_t *cache=mkdd_recomp_host(cache_address,bytes,!!(v&0x10));
        if (v&0x10) memcpy(cache,main,bytes);else memcpy(main,cache,bytes);
        v&=~2u;
    }
    *reg(c,s)=v;
}
void hle_mtmsr(CPU *c,uint32_t v) { c->msr=v; }
void hle_set_fpscr(CPU *c,uint32_t v) { c->fpscr=v;c->fprf_pending=0; }
void hle_rfi(CPU *c,uint32_t pc) {
    (void)pc;c->msr=c->spr[27];
    if (c->spr[26]!=c->lr) call_indirect(c,c->spr[26]|0x80000000u);
}
void hle_dcbz(CPU *c,uint32_t ea) { (void)c;memset(mkdd_recomp_host(ea&~31u,32,1),0,32); }
void hle_dcbz_l(CPU *c,uint32_t ea) { hle_dcbz(c,ea); }
void hle_dcbi(CPU *c,uint32_t ea) { (void)c;(void)ea; }
