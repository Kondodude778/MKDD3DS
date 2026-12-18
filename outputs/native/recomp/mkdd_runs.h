#pragma once
#include <stdint.h>
#include "mkdd_lod.h"
#include <stddef.h>
#include <string.h>
/* Cache input geometry only. Matrices for position, projection, all BP
 * material state and texture bindings are resolved at submission time. */
typedef struct { uint32_t first,end; } MkddSpan;
typedef struct {
    uint32_t list_bytes,desc[5],matrix[2],arrays[6],texgen,coord,textured,stride,count;
    uint32_t uv_matrix[12];
} MkddRunKey;
typedef struct {
    MkddRunKey key;
    MkddBounds bounds;
    MkddSpan span[3];
    uint64_t palette;
    uint32_t next,offset,first_vertex,low_first,low_count;
} MkddRun;
enum { MKDD_RUN_LIMIT=512, MKDD_RUN_BYTES=512*1024, MKDD_RUN_VERTICES=49152 };
typedef struct {
    MkddRun entries[MKDD_RUN_LIMIT];
    uint32_t head[256],count,bytes,vertices;
    uint8_t snapshots[MKDD_RUN_BYTES];
} MkddRuns;
static inline void mkdd_span_add(MkddSpan *s,uint32_t address,uint32_t bytes) {
    if(!s->end || address<s->first)s->first=address;
    if(address+bytes>s->end)s->end=address+bytes;
}
static inline unsigned mkdd_run_bin(const MkddRunKey *k,const uint8_t *src) {
    unsigned n=k->list_bytes?k->list_bytes:k->stride*k->count;
    uint32_t h=n*2654435761u;
    for(unsigned i=0;i<4;i++)h=(h^src[i]^((unsigned)src[n-i-1]<<8))*16777619u;
    return (h^(h>>16))&255u;
}
static inline const MkddRun *mkdd_run_find(const MkddRuns *c,const MkddRunKey *key,
                                          const uint8_t *src,const uint8_t *ram) {
    for(unsigned j=c->head[mkdd_run_bin(key,src)];j;j=c->entries[j-1].next) {
        const MkddRun *r=&c->entries[j-1];
        if(memcmp(key,&r->key,sizeof *key))continue;
        unsigned n=key->list_bytes?key->list_bytes:key->stride*key->count;
        const uint8_t *p=c->snapshots+r->offset;
        if(memcmp(p,src,n))continue;
        p+=n;
        unsigned i=0;
        for(;i<3;i++) {
            const MkddSpan *s=&r->span[i];
            n=s->end-s->first;
            if(n && memcmp(p,ram+s->first,n))break;
            p+=n;
        }
        if(i==3)return r;
    }
    return NULL;
}
static inline MkddRun *mkdd_run_save(MkddRuns *c,const MkddRunKey *key,
            const uint8_t *src,const uint8_t *ram,const MkddSpan spans[3],uint64_t palette) {
    size_t n=key->list_bytes?key->list_bytes:key->stride*key->count,total=n;
    for(unsigned i=0;i<3;i++)total+=spans[i].end-spans[i].first;
    if(c->count>=MKDD_RUN_LIMIT || key->count>MKDD_RUN_VERTICES-c->vertices ||
       total>MKDD_RUN_BYTES-c->bytes || total>32768)return NULL;
    unsigned bin=mkdd_run_bin(key,src);
    /* Dynamic skinning buffers and projective materials can vary every
       frame. Never evict a buffer referenced by an in-flight GPU command.
       Admit at most two snapshots of the same list and array layout. */
    unsigned versions=0;
    for(unsigned j=c->head[bin];j;j=c->entries[j-1].next) {
        const MkddRun *old=&c->entries[j-1];
        if(memcmp(key,&old->key,offsetof(MkddRunKey,uv_matrix)))continue;
        if(memcmp(c->snapshots+old->offset,src,n))continue;
        if(++versions==2)return NULL;
    }
    MkddRun *r=&c->entries[c->count];
    r->low_count=0;r->key=*key;r->palette=palette;r->first_vertex=c->vertices;r->offset=c->bytes;
    memcpy(r->span,spans,sizeof r->span);
    uint8_t *p=c->snapshots+c->bytes;
    memcpy(p,src,n);p+=n;
    for(unsigned i=0;i<3;i++) {
        n=spans[i].end-spans[i].first;
        if(n)memcpy(p,ram+spans[i].first,n);
        p+=n;
    }
    c->vertices+=key->count;c->bytes+=total;
    r->next=c->head[bin];c->head[bin]=++c->count;
    return r;
}
