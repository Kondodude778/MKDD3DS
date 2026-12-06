#pragma once
#include <stddef.h>
#include <stdint.h>
#include "gcn_gx_fifo.h"
/* Decode a single tiled GX texture level to tightly packed RGBA8. The direct
   decoder supports non-paletted formats; state decoding also resolves C4/C8/C14X2. */
size_t mkdd_gx_texture_size(unsigned format,unsigned width,unsigned height);
int mkdd_gx_texture_decode(unsigned format,unsigned width,unsigned height,
                           const uint8_t *source,size_t source_size,
                           uint8_t *rgba,size_t rgba_size);
/* Read texture/TLUT BP state and decode the level from checked guest RAM.
   The caller owns the returned buffer. */
uint8_t *mkdd_gx_texture_from_state(const MkddGxFifo *,unsigned map,unsigned *width,unsigned *height);
typedef struct {
    uint32_t image;
    uint64_t revision;
    size_t size;
    unsigned palette_format;
    uint8_t palette[512];
    uint8_t bytes[32768];
    uint8_t *large_bytes;
    size_t large_capacity;
} MkddGxDecodeCache;
uint8_t *mkdd_gx_texture_decode_reuse(const MkddGxFifo *,unsigned map,unsigned *width,unsigned *height,
                                    uint8_t **scratch,size_t *capacity,MkddGxDecodeCache *cache);
uint8_t *mkdd_gx_texture_decode_reduced_i8(const MkddGxFifo *,unsigned map,unsigned *width,unsigned *height,
                                          uint8_t **scratch,size_t *capacity,MkddGxDecodeCache *cache);
void mkdd_gx_texture_sampler_from_state(const MkddGxFifo *,unsigned map,
                                        unsigned *wrap_s,unsigned *wrap_t,
                                        unsigned *mag_filter,unsigned *min_filter);
