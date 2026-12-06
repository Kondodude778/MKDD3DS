#include "recomp.h"
#include "gcn_guest_clock.h"
#include <limits.h>
#include <stdlib.h>
/* The guest worker that owns execution also owns the clock. The monitor
   samples the last retrace through separate atomic values. */
volatile uint64_t g_vcount;
volatile uint64_t g_vlimit=UINT64_MAX;
volatile uint64_t g_mkdd_clock_sample,g_mkdd_deadline_sample=UINT64_MAX;
static uint64_t tb_offset,dec_start,dec_due;
static uint32_t dec_value;
static int dec_enabled,external_pending;
static MkddGuestInterrupt interrupt_handler;
static MkddGuestClockEvent clock_event;
static void *event_opaque;
static uint64_t event_due=UINT64_MAX;
static uint64_t count_now(void) { return g_vcount; }
static uint64_t ticks(void) { return count_now()*2u; }
static void set_limit(uint64_t limit) { g_vlimit=limit; }
void mkdd_guest_idle_until_event(CPU *cpu) {
    const uint64_t deadline=g_vlimit;
    uint64_t current=count_now();
    /* The scheduler has no runnable guest work on this path. */
    if (deadline!=UINT64_MAX && current<deadline) g_vcount=deadline;
    irq_poll(cpu);
}
static void update_limit(void) {
    if (external_pending) { set_limit(count_now());return; }
    uint64_t due=dec_enabled?dec_due:UINT64_MAX;
    if (clock_event && event_due<due) due=event_due;
    set_limit(due==UINT64_MAX?UINT64_MAX:due/2u+(due&1u));
}
void mkdd_guest_clock_reset(void) {
    g_vcount=0;
    __atomic_store_n(&g_mkdd_clock_sample,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_deadline_sample,UINT64_MAX,__ATOMIC_RELAXED);
    set_limit(UINT64_MAX);tb_offset=0;dec_start=dec_due=0;
    dec_value=0;dec_enabled=external_pending=0;interrupt_handler=NULL;
    clock_event=NULL;event_opaque=NULL;event_due=UINT64_MAX;
}
void mkdd_guest_irq_set(int pending) { external_pending=!!pending;update_limit(); }
void mkdd_guest_set_interrupt_handler(MkddGuestInterrupt handler) { interrupt_handler=handler; }
uint64_t mkdd_guest_clock_ticks(void) { return ticks(); }
void mkdd_guest_clock_schedule(uint64_t due,MkddGuestClockEvent event,void *opaque) {
    clock_event=event;event_opaque=opaque;event_due=event?due:UINT64_MAX;update_limit();
}
uint32_t mkdd_guest_clock_read_spr(uint32_t spr) {
    uint64_t time=ticks()+tb_offset;
    if (spr==268) return (uint32_t)time;
    if (spr==269) return (uint32_t)(time>>32);
    if (spr==22) return dec_value-(uint32_t)(ticks()-dec_start);
    abort();
}
int mkdd_guest_clock_write_spr(uint32_t spr,uint32_t value) {
    uint64_t now=ticks(),time=now+tb_offset;
    if (spr==284) tb_offset=((time&0xffffffff00000000ull)|value)-now;
    else if (spr==285) tb_offset=(((uint64_t)value<<32)|(uint32_t)time)-now;
    else if (spr==22) {
        dec_value=value;dec_start=now;dec_enabled=!(value&0x80000000u);
        dec_due=dec_enabled?now+(uint64_t)value+1:UINT64_MAX;
        update_limit();
    } else return 0;
    return 1;
}
void irq_poll(CPU *cpu) {
    if (!cpu) abort();
    if (clock_event && ticks()>=event_due) {
        MkddGuestClockEvent callback=clock_event;void *opaque=event_opaque;
        clock_event=NULL;event_due=UINT64_MAX;event_opaque=NULL;
        callback(opaque,ticks());
        __atomic_store_n(&g_mkdd_clock_sample,g_vcount,__ATOMIC_RELAXED);
        __atomic_store_n(&g_mkdd_deadline_sample,g_vlimit,__ATOMIC_RELAXED);
    }
    int due=external_pending || (dec_enabled && ticks()>=dec_due);
    if (due && (cpu->msr&MSR_EE)) {
        if (!interrupt_handler) abort();
        uint32_t exception=external_pending?4:8;
        if (exception==8) dec_enabled=0;
        update_limit();
        interrupt_handler(cpu,exception);
        return;
    }
    if (due) set_limit(count_now()); else update_limit();
}
