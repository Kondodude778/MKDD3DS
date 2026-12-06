#pragma once
#include "recomp.h"
#include "gcn_memory_3ds.h"
#include <setjmp.h>
typedef struct MkddContextBindings MkddContextBindings;
typedef struct MkddContextBinding MkddContextBinding;
typedef enum { MKDD_BIND_EMPTY, MKDD_BIND_SAVED, MKDD_BIND_EXCEPTION } MkddBindKind;
/* Bindings retain stable jump-buffer addresses. Guest code must only longjmp
   from the host thread and live stack that originally executed setjmp. */
MkddContextBindings *mkdd_bindings_create(mkdd_gcn_memory *memory);
void mkdd_bindings_destroy(MkddContextBindings *bindings);
MkddContextBinding *mkdd_binding_get(MkddContextBindings *bindings,uint32_t context,int create);
jmp_buf *mkdd_binding_jmpbuf(MkddContextBinding *binding);
int mkdd_binding_save(MkddContextBindings *bindings,MkddContextBinding *binding,
                      const CPU *cpu,void *owner,MkddBindKind kind);
int mkdd_binding_valid(MkddContextBindings *bindings,const MkddContextBinding *binding);
int mkdd_binding_snapshot(const MkddContextBinding *binding,CPU *cpu,void **owner,MkddBindKind *kind);
void mkdd_binding_clear(MkddContextBinding *binding);
void mkdd_bindings_retire_owner(MkddContextBindings *bindings,void *owner);
/* Resume only from the same live host thread that saved this binding. Returns
   zero on invalid, stale or wrong-owner input; successful calls do not return. */
int mkdd_binding_resume_here(MkddContextBindings *bindings,MkddContextBinding *binding,CPU *cpu,void *current_owner);
