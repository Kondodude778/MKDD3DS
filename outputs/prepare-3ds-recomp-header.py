#!/usr/bin/env python3
"""Adapt the pinned generated-code runtime header to discontiguous 3DS memory."""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
source = root / 'work/upstream/gcn-recomp/runtime/recomp.h'
dest = root / 'work/pal-recomp/3ds-include/recomp.h'
text = source.read_text(encoding='utf-8')
old = '#define HOST(a) (GCN_MEM + guest_off((uint32_t)(a)))\n#define HOST_W(a) (GCN_MEM + guest_off_w((uint32_t)(a)))'
new = ('#include "gcn_recomp_memory.h"\n'
       '#define HOST(a) mkdd_recomp_host((uint32_t)(a), 1, 0)\n'
       '#define HOST_W(a) mkdd_recomp_host((uint32_t)(a), 1, 1)')
if text.count(old) != 1:
    raise ValueError('Unexpected upstream memory macros')
text = text.replace(old, new)
for size in (2, 4, 8):
    for orig, replacement in ((f'HOST(a), {size}', f'mkdd_recomp_host(a, {size}, 0), {size}'),
                              (f'HOST_W(a), &', f'HOST_W(a), &')):
        if orig != replacement:
            if text.count(orig) != 1:
                raise ValueError('Unexpected load form: ' + orig)
            text = text.replace(orig, replacement)
for size in (2, 4, 8):
    old_store = f'memcpy(HOST_W(a), &'+('h' if size == 2 else 'v')+f', {size})'
    new_store = old_store.replace('HOST_W(a)', f'mkdd_recomp_host(a, {size}, 1)')
    if text.count(old_store) != 1:
        raise ValueError('Unexpected store form: ' + old_store)
    text = text.replace(old_store, new_store)
# The upstream write-gather helpers assume one CPU.  The 3DS port starts
# multiple host threads, so route every FIFO append through the locked runtime
# implementation; otherwise concurrent vertex streams can overwrite adjacent
# host globals (including MMIO device bindings).
old_gp = '''extern uint8_t g_gp_buf[64];
extern uint32_t g_gp_len;
void gp_flush_line(void);
static inline int gp_store32(uint32_t a, uint32_t v) {
#ifndef GCN_CALL_TRACE
    if ((a & 0xFFFFF000u) == 0xCC008000u) {
        v = GCN_BSWAP32(v);
        memcpy(g_gp_buf + g_gp_len, &v, 4);
        g_gp_len += 4;
        if (g_gp_len >= 32) gp_flush_line();
        return 1;
    }
#else
    (void)a; (void)v;
#endif
    return 0;
}'''
new_gp = '''extern uint8_t g_gp_buf[64];
extern uint32_t g_gp_len;
void gp_flush_line(void);
int gp_store32_safe(uint32_t a, uint32_t v);
int gp_store16_safe(uint32_t a, uint32_t v);
int gp_store8_safe(uint32_t a, uint32_t v);
static inline int gp_store32(uint32_t a, uint32_t v) {
#ifndef GCN_CALL_TRACE
    if ((a & 0xFFFFF000u) == 0xCC008000u) return gp_store32_safe(a,v);
#else
    (void)a; (void)v;
#endif
    return 0;
}'''
if text.count(old_gp) != 1:
    raise ValueError('Unexpected upstream GP store32 helper')
text = text.replace(old_gp, new_gp)
old_gp16 = '''static inline int gp_store16(uint32_t a, uint32_t v) {
    if ((a & 0xFFFFF000u) == 0xCC008000u) {
        g_gp_buf[g_gp_len] = (uint8_t)(v >> 8);
        g_gp_buf[g_gp_len + 1] = (uint8_t)v;
        g_gp_len += 2;
        if (g_gp_len >= 32) gp_flush_line();
        return 1;
    }
    return 0;
}
static inline int gp_store8(uint32_t a, uint32_t v) {
    if ((a & 0xFFFFF000u) == 0xCC008000u) {
        g_gp_buf[g_gp_len++] = (uint8_t)v;
        if (g_gp_len >= 32) gp_flush_line();
        return 1;
    }
    return 0;
}'''
new_gp16 = '''static inline int gp_store16(uint32_t a, uint32_t v) {
    if ((a & 0xFFFFF000u) == 0xCC008000u) return gp_store16_safe(a,v);
    return 0;
}
static inline int gp_store8(uint32_t a, uint32_t v) {
    if ((a & 0xFFFFF000u) == 0xCC008000u) return gp_store8_safe(a,v);
    return 0;
}'''
if text.count(old_gp16) != 1:
    raise ValueError('Unexpected upstream GP narrow-store helpers')
text = text.replace(old_gp16, new_gp16)
# Keep a single atomic guest-function breadcrumb in the hardware build.  This
# lets the main thread record where a black-screen boot is spending time
# without writing to SD from the guest worker or changing guest CPU state.
text += '''\n/* New 3DS one-word runtime trace; deliberately no per-call logging. */
extern uint32_t g_mkdd_last_guest_pc;
/* New 3DS X hold state and the guest KartCam currently under the race-only
   rear-view override. Written by the input poller, consumed by KartCam. */
extern volatile uint32_t g_mkdd_rear_view_held;
extern uint32_t g_mkdd_rear_view_override_owner;
#undef ENTER
void mkdd_log_startup_scene(uint32_t address,uint32_t argument);
#define ENTER(addr) do { __atomic_store_n(&g_mkdd_last_guest_pc, (uint32_t)(addr), __ATOMIC_RELAXED); if ((addr)==0x80140DD0u || (addr)==0x801D2290u || (addr)==0x801CF914u || (addr)==0x801CFFF8u || (addr)==0x8012D8B0u) mkdd_log_startup_scene((addr),c->r[3]); } while (0)
'''
dest.parent.mkdir(parents=True, exist_ok=True)
clock_check = '#define IRQ_CHECK() do { if (UNLIKELY(++g_vcount >= g_vlimit)) irq_poll(c); } while (0)'
if text.count(clock_check) != 1:
    raise ValueError('Unexpected upstream guest clock macro')
text = text.replace(clock_check, '''
#if defined(__arm__) || defined(MKDD_TEST_EDGE_CLOCK)
extern volatile int32_t g_mkdd_edge_budget;
uint64_t mkdd_guest_edge_count(void);
void mkdd_guest_advance_edges(uint32_t n);
#define IRQ_CHECK() do { if (UNLIKELY(--g_mkdd_edge_budget <= 0)) irq_poll(c); } while (0)
#else
''' + clock_check + '''
#endif
''')
# The guest scheduler hands execution to one worker at a time. The monitor
# reads separate atomic samples rather than the hot guest-owned clock.
text = text.replace('mkdd_recomp_host(', 'mkdd_recomp_host_fast(')
dest.write_text(text, encoding='utf-8', newline='\n')
print('Prepared 3DS translated-code memory header:', dest)
