#include "gcn_context_bindings.h"
#include <stdlib.h>
#include <string.h>
struct MkddContextBinding {
    uint32_t address, srr0, sp;
    jmp_buf jump;
    CPU snapshot;
    void *owner;
    MkddBindKind kind;
    struct MkddContextBinding *next;
};
struct MkddContextBindings { mkdd_gcn_memory *memory; MkddContextBinding *head; unsigned count; };
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
MkddContextBindings *mkdd_bindings_create(mkdd_gcn_memory *memory) {
    if (!memory) return NULL;
    MkddContextBindings *b=calloc(1,sizeof(*b));if (b) b->memory=memory;return b;
}
void mkdd_bindings_destroy(MkddContextBindings *b) {
    if (!b) return;
    MkddContextBinding *p=b->head;while(p) { MkddContextBinding *next=p->next;free(p);p=next; }free(b);
}
MkddContextBinding *mkdd_binding_get(MkddContextBindings *b,uint32_t address,int create) {
    if (!b || (address&3) || !mkdd_gcn_memory_resolve(b->memory,address,0x2c8)) return NULL;
    for (MkddContextBinding *p=b->head;p;p=p->next) if (p->address==address) return p;
    if (!create || b->count>=256) return NULL;
    MkddContextBinding *p=calloc(1,sizeof(*p));if (!p) return NULL;
    p->address=address;p->next=b->head;b->head=p;b->count++;return p;
}
jmp_buf *mkdd_binding_jmpbuf(MkddContextBinding *b) { return b?&b->jump:NULL; }
int mkdd_binding_save(MkddContextBindings *bindings,MkddContextBinding *b,const CPU *cpu,void *owner,MkddBindKind kind) {
    if (!bindings || !b || !cpu || !owner || (kind!=MKDD_BIND_SAVED && kind!=MKDD_BIND_EXCEPTION)) return 0;
    if (mkdd_binding_get(bindings,b->address,0)!=b) return 0;
    uint8_t *p=mkdd_gcn_memory_resolve(bindings->memory,b->address,0x2c8);if (!p) return 0;
    b->snapshot=*cpu;b->owner=owner;b->kind=kind;b->sp=be32(p+4);b->srr0=be32(p+0x198);return 1;
}
int mkdd_binding_valid(MkddContextBindings *bindings,const MkddContextBinding *b) {
    if (!bindings || !b || b->kind==MKDD_BIND_EMPTY || mkdd_binding_get(bindings,b->address,0)!=b) return 0;
    uint8_t *p=mkdd_gcn_memory_resolve(bindings->memory,b->address,0x2c8);
    return p && be32(p+4)==b->sp && be32(p+0x198)==b->srr0;
}
int mkdd_binding_snapshot(const MkddContextBinding *b,CPU *cpu,void **owner,MkddBindKind *kind) {
    if (!b || b->kind==MKDD_BIND_EMPTY || !cpu || !owner || !kind) return 0;
    *cpu=b->snapshot;*owner=b->owner;*kind=b->kind;return 1;
}
void mkdd_binding_clear(MkddContextBinding *b) { if (b) { b->kind=MKDD_BIND_EMPTY;b->owner=NULL; } }
void mkdd_bindings_retire_owner(MkddContextBindings *b,void *owner) {
    if (!b || !owner) return;
    for (MkddContextBinding *p=b->head;p;p=p->next) if (p->owner==owner) mkdd_binding_clear(p);
}
int mkdd_binding_resume_here(MkddContextBindings *all,MkddContextBinding *b,CPU *cpu,void *current_owner) {
    if (!cpu || !current_owner || !mkdd_binding_valid(all,b) || b->owner!=current_owner) return 0;
    *cpu=b->snapshot;cpu->host=current_owner;
    if (b->kind==MKDD_BIND_SAVED) cpu->r[3]=1;
    b->kind=MKDD_BIND_EMPTY;b->owner=NULL;
    longjmp(b->jump,1);
}
