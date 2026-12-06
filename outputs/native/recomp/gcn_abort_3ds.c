#include <3ds.h>
#include "gcn_boot_log.h"
#include <stdio.h>
extern uint32_t g_mkdd_last_guest_pc;
/* A guest failure may occur on a worker while another thread is doing SD I/O.
   Do not run libc process-exit cleanup concurrently with active guest threads.
   Break at the original caller so a Luma dump preserves the failure site. */
__attribute__((noreturn)) void __wrap_abort(void) {
    char line[112];
    /* Persist the actual call site before asking Luma to stop the process.
       This makes otherwise opaque unsupported-device failures diagnosable
       from the SD card after a hardware run. */
    snprintf(line,sizeof line,"Runtime abort native=%p guest=%08lX",
             __builtin_return_address(0),
             (unsigned long)__atomic_load_n(&g_mkdd_last_guest_pc,__ATOMIC_RELAXED));
    mkdd_boot_log(line);
    svcBreak(USERBREAK_PANIC);
    for (;;) svcSleepThread(1000000000LL);
}
