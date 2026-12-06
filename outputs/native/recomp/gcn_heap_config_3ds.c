#include <3ds/svc.h>
#include <3ds/result.h>
/* New 3DS game executable only: libctru's automatic application heap can cap
   at 24 MiB, less than the 24 MiB RAM + 16 MiB ARAM + cache required here.
   These are provisional budgets; actual use must be measured on hardware. */
u32 __ctru_heap_size=52u*1024u*1024u;
/* Course textures share linear memory with the renderer's vertex arena. */
u32 __ctru_linear_heap_size=32u*1024u*1024u;
int mkdd_low_memory_launch;
s64 mkdd_available_launch_memory;
s64 mkdd_launch_memory_limit, mkdd_launch_memory_used;
void __real___system_allocateHeaps(void);

void __wrap___system_allocateHeaps(void) {
    Handle limit;
    if (R_SUCCEEDED(svcGetResourceLimit(&limit, CUR_PROCESS_HANDLE))) {
        ResourceLimitType type = RESLIMIT_COMMIT;
        s64 maximum = 0, used = 0;
        Result max_result = svcGetResourceLimitLimitValues(&maximum, limit, &type, 1);
        Result used_result = svcGetResourceLimitCurrentValues(&used, limit, &type, 1);
        svcCloseHandle(limit);
        if (R_SUCCEEDED(max_result) && R_SUCCEEDED(used_result)) {
            const u32 minimum_heap = 44u * 1024u * 1024u;
            const u32 minimum_linear = 5u * 1024u * 1024u;
            const s64 available = maximum - used;
            mkdd_launch_memory_limit = maximum;
            mkdd_launch_memory_used = used;
            mkdd_available_launch_memory = available;
            if (available < (s64)minimum_heap + minimum_linear) {
                mkdd_low_memory_launch = 1;
                __ctru_heap_size = 0;
                __ctru_linear_heap_size = 0;
            } else if (available < (s64)__ctru_heap_size + __ctru_linear_heap_size) {
                if (available < (s64)__ctru_heap_size + minimum_linear)
                    __ctru_heap_size = ((u32)available - minimum_linear) & ~0xfffu;
                __ctru_linear_heap_size = ((u32)available - __ctru_heap_size) & ~0xfffu;
            }
        }
    }
    __real___system_allocateHeaps();
}
