#include "gcn_runtime_3ds.h"
#include "gcn_boot_log.h"
#include "gcn_guest_scheduler_3ds.h"
#include "gcn_dispatch_3ds.h"
extern bool mkdd_runtime_is_owner(const MkddRuntime *runtime);
bool mkdd_runtime_start_guest(MkddRuntime *r,size_t stack_bytes,int priority) {
    if (!mkdd_runtime_is_owner(r) || r->guest_state) { mkdd_boot_log("Invalid worker runtime state");return false; }
    if (!mkdd_recomp_dispatch_init()) { mkdd_boot_log("Invalid dispatch table");return false; }
    if (!mkdd_recomp_find(r->dol.entry)) { mkdd_boot_log("Missing PAL entry point");return false; }
    if (!mkdd_guest_scheduler_start(&r->memory,r->dol.entry,stack_bytes,priority)) return false;
    r->guest_state=1;return true;
}
bool mkdd_runtime_finish_guest(MkddRuntime *r,uint64_t timeout_ns) {
    if (!mkdd_runtime_is_owner(r) || !r->guest_state) return false;
    if (r->guest_state==1) {
        if (!mkdd_guest_scheduler_join_boot(timeout_ns)) return false;
        r->guest_state=2;
    }
    if (!mkdd_guest_scheduler_stop(timeout_ns)) return false;
    r->guest_state=0;return true;
}
