#include "gcn_context_bindings.h"
#include <assert.h>
#include <stdio.h>
static void put32(uint8_t *p,uint32_t v) { p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }
int main(void) {
    mkdd_gcn_memory memory;assert(mkdd_gcn_memory_init(&memory));
    MkddContextBindings *all=mkdd_bindings_create(&memory);assert(all);
    MkddContextBinding *a=mkdd_binding_get(all,0x80010000,1);
    MkddContextBinding *b=mkdd_binding_get(all,0x80011000,1);assert(a && b && a!=b);
    jmp_buf *saved=mkdd_binding_jmpbuf(a);assert(saved==mkdd_binding_jmpbuf(mkdd_binding_get(all,0x80010000,0)));
    put32(memory.ram+0x10004,0x80012340);put32(memory.ram+0x10198,0x80003450);
    CPU cpu={0},copy={0};cpu.r[5]=123;int owner_a,owner_b;void *owner;MkddBindKind kind;
    assert(mkdd_binding_save(all,a,&cpu,&owner_a,MKDD_BIND_SAVED));
    assert(mkdd_binding_valid(all,a));assert(mkdd_binding_snapshot(a,&copy,&owner,&kind));
    assert(copy.r[5]==123 && owner==&owner_a && kind==MKDD_BIND_SAVED);
    put32(memory.ram+0x10198,0x80000000);assert(!mkdd_binding_valid(all,a));
    assert(mkdd_binding_save(all,b,&cpu,&owner_b,MKDD_BIND_EXCEPTION));
    mkdd_bindings_retire_owner(all,&owner_b);assert(!mkdd_binding_valid(all,b));
    static CPU live;
    live.r[5]=456;
    if (setjmp(*mkdd_binding_jmpbuf(b))==0) {
        assert(mkdd_binding_save(all,b,&live,&owner_b,MKDD_BIND_SAVED));
        assert(!mkdd_binding_resume_here(all,b,&live,&owner_a));
        live.r[5]=999;
        mkdd_binding_resume_here(all,b,&live,&owner_b);
        assert(0);
    } else {
        assert(live.r[5]==456 && live.r[3]==1 && live.host==&owner_b);
        assert(!mkdd_binding_valid(all,b));
    }
    assert(!mkdd_binding_get(all,0x817ffff0,1));mkdd_bindings_destroy(all);mkdd_gcn_memory_free(&memory);
    puts("Context bindings, stable jump buffers, stale contexts and retirement passed");return 0;
}
