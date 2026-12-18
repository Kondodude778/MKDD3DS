#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct MkddPicaFrames MkddPicaFrames;
typedef struct { float x,y,z,w,r,g,b,a,u,v; } MkddClipVertex;
typedef struct { uint32_t zmode,blend,alpha_compare,pixel_format; } MkddPicaRasterState;
/* Caller initializes gfx and Citro3D. Input must already be transformed to
   PICA clip space; materials, textures and GX decoding are not handled here. */
MkddPicaFrames *mkdd_pica_frames_create(size_t max_vertices);
bool mkdd_pica_frame_begin(MkddPicaFrames *renderer,uint32_t clear_rgba);
void mkdd_pica_frame_defer(MkddPicaFrames *renderer,uint32_t clear_rgba,uint32_t clear_depth,unsigned clear_mask);
bool mkdd_pica_frame_prepare(MkddPicaFrames *renderer);
bool mkdd_pica_draw_is_outside(const MkddPicaFrames *renderer,const MkddClipVertex *vertices,size_t count);
bool mkdd_pica_native_luigi(MkddPicaFrames *renderer,const float view[12],const float projection[6]);
bool mkdd_pica_native_luigi_submitted(const MkddPicaFrames *renderer);
int mkdd_pica_native_course_active(const float view[12],const float projection[6]);
int mkdd_pica_native_course_available(unsigned course_id);
int mkdd_pica_native_course_recent(const MkddPicaFrames *renderer);
bool mkdd_pica_native_kart_probe(MkddPicaFrames *renderer,const float view[12],const float projection[6]);
bool mkdd_pica_native_kart_probe_submitted(const MkddPicaFrames *renderer);
bool mkdd_pica_frame_begin_clear(MkddPicaFrames *renderer,uint32_t clear_rgba,uint32_t clear_depth,unsigned clear_mask);
void mkdd_pica_frame_clear(MkddPicaFrames *renderer,uint32_t clear_rgba,uint32_t clear_depth,unsigned clear_mask);
/* Apply the GX per-draw depth, blend and alpha-test registers. */
void mkdd_pica_apply_gx_raster_state(MkddPicaFrames *renderer,const MkddPicaRasterState *state);
void mkdd_pica_set_font_colors(MkddPicaFrames *renderer,bool enabled,bool constant_alpha,uint32_t low,uint32_t high);
/* Supports GX triangles, strips, fans, quads, lines, line strips and points. */
bool mkdd_pica_draw_clip(MkddPicaFrames *renderer,uint8_t primitive,const MkddClipVertex *vertices,size_t count,const float color[4]);
bool mkdd_pica_draw_cached_cmpr(MkddPicaFrames *,uint8_t,const MkddClipVertex *,size_t,const uint8_t *,unsigned,unsigned,unsigned,unsigned,unsigned);
void mkdd_pica_remember_cmpr(MkddPicaFrames *,const uint8_t *,unsigned,unsigned,uint64_t);
bool mkdd_pica_draw_textured(MkddPicaFrames *renderer,uint8_t primitive,const MkddClipVertex *vertices,size_t count,const uint8_t *rgba,unsigned width,unsigned height,unsigned wrap_s,unsigned wrap_t,unsigned mag_filter,unsigned min_filter,uint64_t revision,bool already_reduced);
/* Flush submitted draws and read the current 400x240 EFB as RGBA8. The
   returned linear buffer belongs to the renderer and is reused next call. */
const uint8_t *mkdd_pica_frame_read_rgba(MkddPicaFrames *renderer,size_t *byte_count);
void mkdd_pica_frame_end(MkddPicaFrames *renderer);
void mkdd_pica_frames_destroy(MkddPicaFrames *renderer);
/* Bottom-screen helpers used by the generated scene wrappers. */
void mkdd_pica_mirror_menu_background(int enabled);
void mkdd_pica_menu_bottom_ui(int enabled);
void mkdd_pica_menu_blur_background(int enabled);
