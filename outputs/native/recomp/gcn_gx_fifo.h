#pragma once
#include <stddef.h>
#include <stdint.h>
#include "gcn_memory_3ds.h"
/* Draw callbacks consume raw GX vertex bytes; decoding and rendering remain
   the backend's responsibility. */
typedef struct MkddGxFifo MkddGxFifo;
typedef struct {
    int (*begin)(void *,const MkddGxFifo *,uint8_t primitive,uint8_t vat,uint16_t count,size_t stride);
    int (*vertex)(void *,const uint8_t *bytes,size_t length);
    int (*end)(void *);
} MkddGxDrawCallbacks;
typedef struct {
    void (*token)(void *,uint16_t,int);
    void (*finish)(void *);
} MkddGxPeCallbacks;
struct MkddGxFifo {
    uint32_t cp[256], bp[256], xf_memory[2048], xf_registers[256];
    uint32_t tev_regular[8];
    /* GX TLUT occupies TMEM from 0x80000 to 0xFFFFF. */
    uint8_t tlut[0x80000];
    uint8_t pending[69];
    size_t pending_size;
    MkddGxDrawCallbacks draw;
    void *draw_opaque;
    MkddGxPeCallbacks pe;
    void *pe_opaque;
    uint8_t vertex[256];
    size_t vertex_size,vertex_received;
    size_t discarded_vertex_bytes;
    uint16_t draw_stride[8];
    uint16_t vertices_remaining;
    mkdd_gcn_memory *memory;
    unsigned display_list_depth;
    uint32_t bp_write_mask;
    int bp_mask_pending;
    int (*efb_copy)(void *opaque,uint32_t destination,uint32_t control);
    void *efb_copy_opaque;
    uint32_t transform_epoch;
    int (*native_list)(void *,const uint8_t *,size_t);
    int (*run_vertices)(void *,const uint8_t *,size_t,size_t);
};
/* Returns zero for unsupported or invalid attribute formats. */
size_t mkdd_gx_vertex_size(const MkddGxFifo *fifo,unsigned vat);
void mkdd_gx_set_draw_callbacks(MkddGxFifo *fifo,const MkddGxDrawCallbacks *callbacks,void *opaque);
void mkdd_gx_set_pe_callbacks(MkddGxFifo *fifo,const MkddGxPeCallbacks *callbacks,void *opaque);
int mkdd_gx_run_list(MkddGxFifo *f,uint32_t address,uint32_t size);
int mkdd_gx_fifo_feed(MkddGxFifo *fifo, const uint8_t *data, size_t size);
/* Drop incomplete FIFO command/primitive state after a PI FIFO reset. */
void mkdd_gx_fifo_abort_frame(MkddGxFifo *fifo);
