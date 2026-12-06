#include "gcn_runtime_3ds.h"
#include "gcn_recomp_memory.h"
#include "gcn_boot_3ds.h"
#include "gcn_guest_clock.h"
#include "gcn_runtime_audio_3ds.h"
#include "gcn_cpu_3ds.h"
#include "gcn_boot_log.h"
#include "gcn_runtime_input_3ds.h"
#include "gcn_pal_video_3ds.h"
#include <stdio.h>
#include <string.h>
#include <3ds.h>
volatile uint32_t g_mkdd_audio_us;
extern FILE *mkdd_asset_open(const char *path);
static MkddRuntime *owner;
static void gx_pe_token(void *opaque,uint16_t token,int interrupt) {
    MkddRuntime *r=opaque;if (r) mkdd_pe_signal_token(&r->pe,token,interrupt);
}
static void gx_pe_finish(void *opaque) {
    MkddRuntime *r=opaque;if (r) mkdd_pe_signal_finish(&r->pe);
}
static void video_retrace(void *opaque,uint64_t now) {
    MkddRuntime *r=opaque;
    mkdd_vi_retrace(&r->vi,now);
    mkdd_runtime_input_sample(&r->si);mkdd_si_poll(&r->si);
    /* Provisional pacing: retrace polls the guest audio clock. This is too
       coarse to claim accurate hardware timing and still needs validation. */
    if (r->audio_active && !r->audio_failed) {
        u64 begin=svcGetSystemTick();
        for (unsigned i=0;i<256;i++) {
            int result=mkdd_runtime_audio_tick(r,now,mkdd_ai_dma_rate(&r->ai));
            if (result<0) { r->audio_failed=true;break; }
            if (!result) break;
        }
        __atomic_add_fetch(&g_mkdd_audio_us,
            (uint32_t)((svcGetSystemTick()-begin)/(SYSCLOCK_ARM11/1000000u)),__ATOMIC_RELAXED);
    }
    mkdd_guest_clock_schedule(now+r->vi.field_ticks,video_retrace,r);
}
bool mkdd_runtime_is_owner(const MkddRuntime *r) { return r && r==owner && r->initialized; }
void mkdd_runtime_repair_mmio(MkddMmio *m) {
    if (!owner || !owner->initialized || m!=&owner->mmio) return;
    m->di=&owner->di;m->gx=&owner->gx;m->dsp=&owner->dsp;m->ai=&owner->ai;
    m->vi=&owner->vi;m->exi=&owner->exi;m->si=&owner->si;m->pe=&owner->pe;
}
static void runtime_interrupt(void *opaque,int asserted) {
    MkddRuntime *r=opaque;
    mkdd_guest_irq_set(asserted);
    if (r->interrupt) r->interrupt(r->interrupt_opaque,asserted);
}
static int translate(uint32_t address, int write, uint32_t *physical) {
    if (!owner) return 0;
    return mkdd_mmu_translate(&owner->mmu, address, write, physical);
}
bool mkdd_runtime_init(MkddRuntime *r, void (*interrupt)(void *, int), void *opaque) {
    if (!r || owner) return false;
    memset(r, 0, sizeof(*r));
    if (!mkdd_gcn_memory_init(&r->memory)) { mkdd_boot_log("Could not allocate GameCube memory");return false; }
    r->disc = gcn_disc_open();
    if (!r->disc) { mkdd_boot_log("Could not open disc layout");mkdd_gcn_memory_free(&r->memory); return false; }
    FILE *dol = mkdd_asset_open("disc-original/sys/main.dol");
    bool loaded = dol && mkdd_gcn_load_dol(dol, &r->memory, &r->dol);
    if (dol) fclose(dol);
    if (!loaded) { mkdd_boot_log("Could not load main.dol");gcn_disc_close(r->disc);mkdd_gcn_memory_free(&r->memory);memset(r,0,sizeof(*r));return false; }
    if (!mkdd_gcn_prepare_boot(r->disc, &r->memory)) { mkdd_boot_log("Could not prepare disc boot data");gcn_disc_close(r->disc); mkdd_gcn_memory_free(&r->memory); memset(r, 0, sizeof(*r)); return false; }
    if (!mkdd_gcn_pal_video_boot_compat(&r->memory)) { mkdd_boot_log("Unexpected PAL video data");gcn_disc_close(r->disc);mkdd_gcn_memory_free(&r->memory);memset(r,0,sizeof(*r));return false; }
    mkdd_di_init(&r->di, r->disc, &r->memory, mkdd_mmio_di_interrupt, &r->mmio);
    mkdd_dtk_init(&r->dtk,r->disc); r->di.dtk=&r->dtk;
    r->interrupt=interrupt;r->interrupt_opaque=opaque;
    mkdd_cpu_reset();mkdd_guest_clock_reset();
    mkdd_mmio_bind(&r->mmio, &r->di, runtime_interrupt, r);
    mkdd_exi_init(&r->exi,&r->memory,mkdd_mmio_exi_interrupt,&r->mmio);r->mmio.exi=&r->exi;
    mkdd_si_init(&r->si,mkdd_mmio_si_interrupt,&r->mmio);r->mmio.si=&r->si;
    mkdd_pe_init(&r->pe,mkdd_mmio_pe_interrupt,&r->mmio);r->mmio.pe=&r->pe;
    const MkddGxPeCallbacks pe_callbacks={gx_pe_token,gx_pe_finish};
    mkdd_gx_set_pe_callbacks(&r->gx,&pe_callbacks,r);
    r->mmio.gx=&r->gx; r->gx.memory=&r->memory;
    mkdd_vi_init(&r->vi,mkdd_mmio_vi_interrupt,&r->mmio,810000); /* provisional PAL 50 Hz */
    r->mmio.vi=&r->vi;mkdd_guest_clock_schedule(r->vi.field_ticks,video_retrace,r);
    mkdd_ai_init(&r->ai,mkdd_mmio_ai_interrupt,&r->mmio); r->mmio.ai=&r->ai;
    mkdd_dsp_init(&r->dsp,&r->memory,mkdd_mmio_dsp_interrupt,&r->mmio);
    r->mmio.dsp=&r->dsp;
    /* Register pointers are runtime-owned, not guest register state. */
    mkdd_mmio_set_devices(&r->mmio,&r->gx,&r->dsp,&r->ai,&r->vi,&r->exi,&r->si,&r->pe);
    if (r->mmio.gx!=&r->gx || r->mmio.dsp!=&r->dsp || r->mmio.ai!=&r->ai ||
        r->mmio.vi!=&r->vi || r->mmio.exi!=&r->exi || r->mmio.si!=&r->si || r->mmio.pe!=&r->pe) {
        mkdd_boot_log("MMIO device binding validation failed"); return false;
    }
    mkdd_mmu_init(&r->mmu, &r->memory);
    mkdd_mmu_bind_hooks(&r->mmu);
    owner = r; mkdd_recomp_bind_memory(&r->memory, translate);
    r->initialized = true;
    return true;
}
void mkdd_runtime_destroy(MkddRuntime *r) {
    if (!r || r != owner || r->guest_state || r->graphics) return;
    mkdd_exi_flush_card(&r->exi);
    mkdd_guest_clock_schedule(0,NULL,NULL);
    mkdd_mmio_bind(NULL, NULL, NULL, NULL); mkdd_recomp_bind_memory(NULL, NULL); mkdd_mmu_bind_hooks(NULL);
    gcn_disc_close(r->disc); mkdd_gcn_memory_free(&r->memory);
    memset(r, 0, sizeof(*r)); owner = NULL;
}
