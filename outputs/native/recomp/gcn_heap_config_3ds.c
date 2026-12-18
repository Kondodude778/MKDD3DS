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
            /* 48 MiB launchers must still boot: the guest needs 24 MiB RAM +
               16 MiB ARAM, and the remaining budget covers decode buffers. */
            const u32 minimum_heap = 40u * 1024u * 1024u;
            const u32 minimum_linear = 4u * 1024u * 1024u;
            const s64 available = maximum - used;
            mkdd_launch_memory_limit = maximum;
            mkdd_launch_memory_used = used;
            mkdd_available_launch_memory = available;
            if (available < (s64)minimum_heap + minimum_linear) {
                mkdd_low_memory_launch = 1;
                __ctru_heap_size = 0;
                __ctru_linear_heap_size = 0;
            } else if (available < (s64)__ctru_heap_size + __ctru_linear_heap_size) {
                /* Leave one page-aligned megabyte for kernel bookkeeping so a
                   launcher that reports exactly 48 MiB still boots. Keep the
                   preferred heap and give the rest to textures, but never
                   starve the linear heap below the texture minimum. */
                const s64 usable = (available > 1024*1024)
                    ? ((available - 1024*1024) & ~(s64)0xfff) : 0;
                if (usable < (s64)minimum_heap + minimum_linear) {
                    mkdd_low_memory_launch = 1;
                    __ctru_heap_size = 0;
                    __ctru_linear_heap_size = 0;
                } else {
                    s64 heap = __ctru_heap_size;
                    s64 linear = usable - heap;
                    if (linear < (s64)minimum_linear) {
                        linear = minimum_linear;
                        heap = usable - linear;
                    }
                    __ctru_heap_size = (u32)heap & ~0xfffu;
                    __ctru_linear_heap_size = (u32)linear & ~0xfffu;
                }
            } else {
                /* RGBA decode buffers and texture records use the normal heap.
                   A full race can exhaust it while linear memory is still free. */
                const s64 spare = available - __ctru_heap_size - __ctru_linear_heap_size
                                          - 8 * 1024 * 1024;
                if (spare > 0) {
                    const u32 extra = spare > 16 * 1024 * 1024 ? 16u * 1024u * 1024u : (u32)spare;
                    __ctru_heap_size += extra & ~0xfffu;
                }
            }
        }
    }
    __real___system_allocateHeaps();
}
