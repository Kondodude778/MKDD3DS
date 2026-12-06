#include "gcn_pica_frames.h"
#include "gcn_boot_log.h"
#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const unsigned char mkdd_clip_shader_data[];
extern const unsigned int mkdd_clip_shader_size;
volatile uint32_t g_mkdd_pica_draw_calls;
volatile uint32_t g_mkdd_pica_busy_frames;
volatile uint32_t g_mkdd_pica_submissions;
typedef struct TexNode {
    uint64_t revision;
    bool needs_writeback;
    C3D_Tex texture;
    struct TexNode *next;
    unsigned width,height,sampler;
    unsigned last_frame;
} TexNode;
struct MkddPicaFrames {
    bool low_detail;
    DVLB_s *shader;shaderProgram_s program;C3D_RenderTarget *target;
    C3D_RenderTarget *bottom;
    bool bottom_used,drawing_bottom;
    MkddClipVertex *vertices;uint8_t *readback;size_t capacity,used;bool program_ready,frame_open;
    bool frame_pending;
    bool readback_valid;
    uint32_t pending_clear,pending_depth;
    unsigned pending_mask;
    size_t batch_start,batch_count;
    uint32_t submissions;
    TexNode *textures;
    unsigned frame_number;
    bool font_colors,font_constant_alpha;
    bool material_valid, bound_font, bound_constant_alpha;
    bool raster_valid;
    MkddPicaRasterState last_raster;
    C3D_Tex *bound_texture;
    uint32_t bound_low,bound_high;
    uint32_t font_low,font_high;
};
static MkddPicaFrames *active_frame;
static bool course_intro;
static bool mirror_menu_background;
static void flush_draw_batch(MkddPicaFrames *r) {
    if (!r->batch_count) return;
    C3D_DrawArrays(GPU_TRIANGLES,(int)r->batch_start,(int)r->batch_count);
    ++r->submissions;
    r->batch_count=0;
}
void mkdd_pica_mark_course_intro(void) {
    if (mkdd_pica_frame_prepare(active_frame)) course_intro=true;
}
void mkdd_pica_mirror_menu_background(int enabled) { mirror_menu_background=enabled!=0; }
/* Retained for the generated guest code. Use the original menu placement. */
void mkdd_pica_team_preview(int enabled) { (void)enabled; }
#define TRANSFER_FLAGS (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
MkddPicaFrames *mkdd_pica_frames_create(size_t capacity) {
    if (!capacity || capacity>131072) return NULL;
    MkddPicaFrames *r=calloc(1,sizeof(*r));if (!r) return NULL;
    FILE *detail=fopen("sdmc:/3ds/mkdd/config/low-detail.debug","rb");
    if (detail) { fclose(detail);r->low_detail=true; }
    r->shader=DVLB_ParseFile((u32 *)(uintptr_t)mkdd_clip_shader_data,mkdd_clip_shader_size);
    if (!r->shader) { free(r);return NULL; }
    shaderProgramInit(&r->program);r->program_ready=true;
    if (R_FAILED(shaderProgramSetVsh(&r->program,&r->shader->DVLE[0]))) { mkdd_pica_frames_destroy(r);return NULL; }
    /* The LCD framebuffer uses rotated 240x400 storage. */
    r->target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    r->vertices=linearAlloc(capacity*sizeof(*r->vertices));r->capacity=capacity;
    r->readback=linearAlloc(400u*240u*4u);
    if (!r->target || !r->vertices || !r->readback) { mkdd_pica_frames_destroy(r);return NULL; }
    C3D_RenderTargetSetOutput(r->target,GFX_TOP,GFX_LEFT,TRANSFER_FLAGS);return r;
}
bool mkdd_pica_frame_begin(MkddPicaFrames *r,uint32_t clear) {
    return mkdd_pica_frame_begin_clear(r,clear,0xffffffu,C3D_CLEAR_ALL);
}
bool mkdd_pica_frame_begin_clear(MkddPicaFrames *r,uint32_t clear,uint32_t clear_depth,unsigned clear_mask) {
    if (!r || r->frame_open) return false;
    /* GX display copies run on the guest worker. Keep that worker moving
       if the previous GPU submission has not completed yet. */
    unsigned attempts=0;
    while (!C3D_FrameBegin(C3D_FRAME_NONBLOCK)) {
        if (++attempts>=8) {
        __atomic_add_fetch(&g_mkdd_pica_busy_frames,1,__ATOMIC_RELAXED);
        return false;
        }
        svcSleepThread(1000000);
    }
    ++r->frame_number;
    for (TexNode **link=&r->textures;*link;) {
        TexNode *node=*link;
        if (r->frame_number-node->last_frame>1) {
            *link=node->next;
            C3D_TexDelete(&node->texture);
            free(node);
        } else link=&node->next;
    }
    r->frame_open=true;r->used=0;r->bottom_used=false;r->drawing_bottom=false;
    r->submissions=0;
    r->readback_valid=false;
    course_intro=false;
    r->material_valid=false;
    r->raster_valid=false;
    if (clear_mask) C3D_RenderTargetClear(r->target,(C3D_ClearBits)clear_mask,clear,clear_depth);
    C3D_FrameDrawOn(r->target);C3D_BindProgram(&r->program);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,2,GPU_FLOAT,2);
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf,r->vertices,sizeof(*r->vertices),3,0x210);
    /* GX clip depth is [-w,0] and its viewport maps near to zero.
       Preserve that ordering for the guest's depth comparison functions. */
    C3D_DepthMap(true,1.0f,1.0f);
    C3D_DepthTest(true,GPU_LESS,GPU_WRITE_ALL);C3D_CullFace(GPU_CULL_NONE);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    active_frame=r;
    return true;
}
int mkdd_pica_begin_bottom_ui(void) {
    MkddPicaFrames *r=active_frame;
    if (!mkdd_pica_frame_prepare(r)) return 0;
    flush_draw_batch(r);
    if (!r->bottom) {
        r->bottom=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
        if (!r->bottom) return 0;
        C3D_RenderTargetSetOutput(r->bottom,GFX_BOTTOM,GFX_LEFT,TRANSFER_FLAGS);
    }
    if (!r->bottom_used) C3D_RenderTargetClear(r->bottom,C3D_CLEAR_ALL,0,0xffffffu);
    if (!C3D_FrameDrawOn(r->bottom)) return 0;
    r->bottom_used=true;r->drawing_bottom=true;
    return 1;
}
void mkdd_pica_end_bottom_ui(void) {
    if (active_frame) {
        flush_draw_batch(active_frame);
        C3D_FrameDrawOn(active_frame->target);
        active_frame->drawing_bottom=false;
    }
}
void mkdd_pica_frame_clear(MkddPicaFrames *r,uint32_t clear,uint32_t clear_depth,unsigned clear_mask) {
    if (r && r->frame_open && clear_mask) {
        r->readback_valid=false;
        flush_draw_batch(r);
        C3D_RenderTargetClear(r->target,(C3D_ClearBits)clear_mask,clear,clear_depth);
    }
}
static GPU_TESTFUNC gx_compare(unsigned compare) {
    static const GPU_TESTFUNC map[8]={GPU_NEVER,GPU_LESS,GPU_EQUAL,GPU_LEQUAL,GPU_GREATER,GPU_NOTEQUAL,GPU_GEQUAL,GPU_ALWAYS};
    return map[compare&7];
}
static unsigned gx_compare_not(unsigned c) {
    static const uint8_t map[8]={7,6,5,4,3,2,1,0};return map[c&7];
}
static void gx_alpha_test(const MkddPicaRasterState *s) {
    uint32_t a=s->alpha_compare;
    unsigned c0=(a>>16)&7,c1=(a>>19)&7,op=(a>>22)&3,r0=a&255,r1=(a>>8)&255,c=c0,ref=r0;
    if (op==0) { /* AND */
        if (c0==7) { c=c1;ref=r1; }
        else if (c1==7) { c=c0;ref=r0; }
        else if (c0==c1 && r0==r1) { c=c0;ref=r0; }
        else if ((c0==1||c0==3) && c1==c0) { c=c0;ref=r0<r1?r0:r1; }
        else if ((c0==4||c0==6) && c1==c0) { c=c0;ref=r0>r1?r0:r1; }
        else if (c0==2 && c1==2 && r0!=r1) { c=0;ref=0; }
    } else if (op==1) { /* OR */
        if (c0==7 || c1==7) { c=7;ref=0; }
        else if (c0==0) { c=c1;ref=r1; }
        else if (c1==0) { c=c0;ref=r0; }
        else if (c0==c1 && r0==r1) { c=c0;ref=r0; }
        else if ((c0==1||c0==3) && c1==c0) { c=c0;ref=r0>r1?r0:r1; }
        else if ((c0==4||c0==6) && c1==c0) { c=c0;ref=r0<r1?r0:r1; }
    } else if ((op==2 && c1==7) || (op==3 && c1==7)) {
        c=op==2?gx_compare_not(c0):c0;ref=r0;
    }
    GPU_TESTFUNC func=gx_compare(c);
    C3D_AlphaTest(func!=GPU_ALWAYS,func,(int)ref);
}
void mkdd_pica_apply_gx_raster_state(MkddPicaFrames *r,const MkddPicaRasterState *s) {
    if (!r || !r->frame_open || !s) return;
    MkddPicaRasterState effective=*s;
    effective.zmode &= (s->zmode&1u) ? 31u : 16u;
    effective.pixel_format = ((s->blend&16u) && (s->pixel_format&7u)==1u) ? 1u : 0u;
    if (!effective.pixel_format) effective.blend &= ~16u;
    unsigned blend_mask = (s->blend&2048u) ? 2048u :
        (s->blend&1u) ? 0x7e1u : (s->blend&2u) ? 0xf002u : 0u;
    effective.blend &= blend_mask|24u;
    if (((s->alpha_compare>>16)&0xffu)==0x3fu) effective.alpha_compare=0x3f0000u;
    s=&effective;
    if (r->raster_valid && r->last_raster.zmode==s->zmode &&
        r->last_raster.blend==s->blend &&
        r->last_raster.alpha_compare==s->alpha_compare &&
        r->last_raster.pixel_format==s->pixel_format) return;
    flush_draw_batch(r);
    r->last_raster=*s;
    r->raster_valid=true;
    static const GPU_TESTFUNC depth_func[8]={GPU_NEVER,GPU_LESS,GPU_EQUAL,GPU_LEQUAL,GPU_GREATER,GPU_NOTEQUAL,GPU_GEQUAL,GPU_ALWAYS};
    static const GPU_BLENDFACTOR src_factor[8]={GPU_ZERO,GPU_ONE,GPU_DST_COLOR,GPU_ONE_MINUS_DST_COLOR,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    static const GPU_BLENDFACTOR dst_factor[8]={GPU_ZERO,GPU_ONE,GPU_SRC_COLOR,GPU_ONE_MINUS_SRC_COLOR,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    unsigned zm=s->zmode,bm=s->blend;
    unsigned write_mask=0;
    if (bm&(1u<<3)) write_mask|=GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE;
    if (((bm>>4)&1u) && (s->pixel_format&7u)==1u) write_mask|=GPU_WRITE_ALPHA;
    if (zm&(1u<<4)) write_mask|=GPU_WRITE_DEPTH;
    C3D_DepthTest((zm&1u)!=0,depth_func[(zm>>1)&7u],(GPU_WRITEMASK)write_mask);
    gx_alpha_test(s);
    if (bm&(1u<<11)) {
        C3D_AlphaBlend(GPU_BLEND_REVERSE_SUBTRACT,GPU_BLEND_REVERSE_SUBTRACT,GPU_ONE,GPU_ONE,GPU_ONE,GPU_ONE);
    } else if (bm&1u) {
        GPU_BLENDFACTOR sf=src_factor[(bm>>8)&7u],df=dst_factor[(bm>>5)&7u];
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,sf,df,sf,df);
    } else if (bm&2u) {
        static const GPU_LOGICOP logic[16]={
            GPU_LOGICOP_CLEAR,GPU_LOGICOP_AND,GPU_LOGICOP_AND_REVERSE,GPU_LOGICOP_COPY,
            GPU_LOGICOP_AND_INVERTED,GPU_LOGICOP_NOOP,GPU_LOGICOP_XOR,GPU_LOGICOP_OR,
            GPU_LOGICOP_NOR,GPU_LOGICOP_EQUIV,GPU_LOGICOP_INVERT,GPU_LOGICOP_OR_REVERSE,
            GPU_LOGICOP_COPY_INVERTED,GPU_LOGICOP_OR_INVERTED,GPU_LOGICOP_NAND,GPU_LOGICOP_SET
        };
        C3D_ColorLogicOp(logic[(bm>>12)&15u]);
    } else {
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    }
}
static bool draw(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const float color[4],C3D_Tex *texture,float u_scale,float v_scale) {
    if (!r || !r->frame_open || !v || !color || !count) return false;
    if (!r->drawing_bottom) r->readback_valid=false;
    /* The vertex buffer stays bound for the frame. Draws select a range. */
    size_t start=r->used;
    if (start>r->capacity || count>r->capacity-start) return false;
    GPU_Primitive_t mode;
    switch (primitive) { case 0x90:mode=GPU_TRIANGLES;break;case 0x98:mode=GPU_TRIANGLE_STRIP;break;
    case 0xa0:mode=GPU_TRIANGLE_FAN;break;default:return false; }
    for (size_t i=0;i<count;i++) {
        if (!isfinite(v[i].x) || !isfinite(v[i].y) ||
            !isfinite(v[i].z) || !isfinite(v[i].w)) return false;
    }
    MkddClipVertex *dst=r->vertices+start;memcpy(dst,v,count*sizeof(*dst));
    size_t lower_start=start+count;
    bool split=course_intro && !r->drawing_bottom &&
        lower_start<=r->capacity && count<=r->capacity-lower_start;
    bool mirror=mirror_menu_background && !r->drawing_bottom &&
        lower_start<=r->capacity && count<=r->capacity-lower_start;
    for (size_t i=0;i<count;i++) {
        dst[i].r*=color[0];dst[i].g*=color[1];dst[i].b*=color[2];dst[i].a*=color[3];
        dst[i].u*=u_scale;dst[i].v*=v_scale;
        if (split) dst[i].y=2.0f*dst[i].y-dst[i].w;
        float x=dst[i].x;
        if (r->drawing_bottom && v[i].w!=1.0f)
            dst[i].y*=0.8f;
        /* Rotated LCD storage: logical up maps to positive target X. */
        dst[i].x=dst[i].y;
        dst[i].y=-x;
    }
    bool font=texture && r->font_colors;
    bool combiner_changed=!r->material_valid || (texture!=NULL)!=(r->bound_texture!=NULL) || font!=r->bound_font ||
        (font && (r->font_low!=r->bound_low || r->font_high!=r->bound_high ||
                  r->font_constant_alpha!=r->bound_constant_alpha));
    if (combiner_changed || texture!=r->bound_texture) {
    flush_draw_batch(r);
    if (texture && (!r->material_valid || texture!=r->bound_texture)) C3D_TexBind(0,texture);
    if (combiner_changed) {
    C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
    if (texture) C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
    else C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
    C3D_TexEnvFunc(env,C3D_Both,texture?GPU_MODULATE:GPU_REPLACE);
    C3D_TexEnv *mix=C3D_GetTexEnv(1),*tint=C3D_GetTexEnv(2);
    C3D_TexEnvInit(mix);
    C3D_TexEnvInit(tint);
    if (font) {
        C3D_TexEnvSrc(env,C3D_Both,GPU_CONSTANT,0,0);
        C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
        C3D_TexEnvColor(env,r->font_low);
        C3D_TexEnvSrc(mix,C3D_Both,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE0);
        C3D_TexEnvFunc(mix,C3D_Both,GPU_INTERPOLATE);
        C3D_TexEnvColor(mix,r->font_high);
        if (r->font_constant_alpha) {
            C3D_TexEnvSrc(mix,C3D_Alpha,GPU_CONSTANT,0,0);
            C3D_TexEnvFunc(mix,C3D_Alpha,GPU_REPLACE);
        }
        C3D_TexEnvSrc(tint,C3D_Both,GPU_PREVIOUS,GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(tint,C3D_Both,GPU_MODULATE);
    }
    r->material_valid=true;
    r->bound_texture=texture;
    r->bound_font=font;
    r->bound_low=r->font_low;
    r->bound_high=r->font_high;
    r->bound_constant_alpha=r->font_constant_alpha;
    }
    }
    if (mode==GPU_TRIANGLES && count%3u==0) {
        if (!r->batch_count) r->batch_start=start;
        r->batch_count+=count;
    } else {
        flush_draw_batch(r);
        C3D_DrawArrays(mode,(int)start,(int)count);
        ++r->submissions;
    }
    r->used=start+count;
    if ((split || mirror) && mkdd_pica_begin_bottom_ui()) {
        MkddClipVertex *lower=r->vertices+lower_start;
        for (size_t i=0;i<count;i++) {
            lower[i]=dst[i];
            if (split) lower[i].x+=2.0f*dst[i].w;
        }
        C3D_DrawArrays(mode,(int)lower_start,(int)count);r->used=lower_start+count;
        ++r->submissions;
        mkdd_pica_end_bottom_ui();
    }
    unsigned serial=__atomic_add_fetch(&g_mkdd_pica_draw_calls,1,__ATOMIC_RELAXED);
    if (serial<=4) {
        char line[128];
        snprintf(line,sizeof line,"Startup GPU draw %u: primitive=%02X vertices=%u texture=%u bottom=%u",
            serial,(unsigned)primitive,(unsigned)count,texture!=NULL,r->drawing_bottom);
        mkdd_boot_log(line);
    }
    return true;
}
void mkdd_pica_frame_defer(MkddPicaFrames *r,uint32_t clear,uint32_t depth,unsigned mask) {
    active_frame=r;
    r->pending_clear=clear;
    r->pending_depth=depth;
    r->pending_mask=mask;
    r->frame_pending=true;
}
bool mkdd_pica_frame_prepare(MkddPicaFrames *r) {
    if (!r) return false;
    if (r->frame_open) return true;
    if (!r->frame_pending) return false;
    /* A failed acquisition drops the whole frame. The next GX display copy
       schedules a fresh one, so later draws cannot submit half a frame. */
    r->frame_pending=false;
    return mkdd_pica_frame_begin_clear(r,r->pending_clear,r->pending_depth,r->pending_mask);
}
bool mkdd_pica_draw_is_outside(const MkddPicaFrames *r,const MkddClipVertex *vertices,size_t count) {
    if (course_intro || r->drawing_bottom || !count) return false;
    unsigned planes=15;
    for (size_t i=0;i<count;i++) {
        const MkddClipVertex *v=&vertices[i];
        if (!isfinite(v->w)) return false;
        planes&=(v->x < -v->w ? 1u : 0u) | (v->x > v->w ? 2u : 0u) |
                 (v->y < -v->w ? 4u : 0u) | (v->y > v->w ? 8u : 0u);
        if (!planes) return false;
    }
    return true;
}
bool mkdd_pica_draw_clip(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const float color[4]) { return draw(r,primitive,v,count,color,NULL,1.0f,1.0f); }
void mkdd_pica_set_font_colors(MkddPicaFrames *r,bool enabled,bool constant_alpha,uint32_t low,uint32_t high) {
    r->font_colors=enabled;
    r->font_constant_alpha=constant_alpha;
    r->font_low=low;
    r->font_high=high;
}
static unsigned next_power(unsigned n) { unsigned p=8;while (p<n && p<1024) p*=2;return p; }
static size_t tiled_pixel_index(unsigned x,unsigned y,unsigned stride) {
    unsigned xx=x&7,yy=y&7;
    unsigned m=(xx&1)|((yy&1)<<1)|((xx&2)<<1)|((yy&2)<<2)|((xx&4)<<2)|((yy&4)<<3);
    return ((size_t)(y/8)*(stride/8)+x/8)*64+m;
}
static uint16_t pack_rgba4(const uint8_t *p) {
    return (uint16_t)(((p[0]&240u)<<8)|((p[1]&240u)<<4)|(p[2]&240u)|(p[3]>>4));
}
static bool texture_matches(const TexNode *node,const uint8_t *rgba,unsigned stride,unsigned padded_height) {
    const uint8_t *data=node->texture.data;
    if (node->texture.fmt==GPU_RGBA8 && !(node->width&7u) && !(node->height&7u)) {
        /* Compare complete tiles without recomputing the tile address or
           checking the pixel format for every texel. */
        static const uint8_t x_offset[8]={0,1,4,5,16,17,20,21};
        static const uint8_t y_offset[8]={0,2,8,10,32,34,40,42};
        for (unsigned ty=0;ty<node->height;ty+=8) {
            for (unsigned tx=0;tx<node->width;tx+=8) {
                const uint8_t *tile=data+((size_t)(padded_height-8u-ty)*stride+tx*8u)*4;
                for (unsigned y=0;y<8;y++) {
                    const uint8_t *row=rgba+((size_t)(ty+y)*node->width+tx)*4;
                    for (unsigned x=0;x<8;x++) {
                        uint32_t src,gpu;
                        memcpy(&src,row+4*x,4);
                        memcpy(&gpu,tile+4*(y_offset[7u-y]+x_offset[x]),4);
                        if (__builtin_bswap32(src)!=gpu) return false;
                    }
                }
            }
        }
        return true;
    }
    for (unsigned y=0;y<node->height;y++) for (unsigned x=0;x<node->width;x++) {
        const uint8_t *src=rgba+((size_t)y*node->width+x)*4;
        size_t index=tiled_pixel_index(x,padded_height-1u-y,stride);
        if (node->texture.fmt==GPU_RGBA4) {
            if (((const uint16_t *)data)[index]!=pack_rgba4(src)) return false;
            continue;
        }
        const uint8_t *gpu=data+index*4;
        if (gpu[0]!=src[3] || gpu[1]!=src[2] || gpu[2]!=src[1] || gpu[3]!=src[0]) return false;
    }
    return true;
}
bool mkdd_pica_draw_textured(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const uint8_t *rgba,unsigned width,unsigned height,unsigned wrap_s,unsigned wrap_t,unsigned mag_filter,unsigned min_filter,uint64_t revision,bool already_reduced) {
    if (!r || !r->frame_open || !v || !rgba || !width || !height || width>1024 || height>1024 || !count) return false;
    unsigned w=next_power(width),h=next_power(height);
    unsigned step=r->low_detail && !already_reduced && revision && width>=256 && height>=256 &&
                  width==w && height==h && !r->drawing_bottom && !r->font_colors ? 2u : 1u;
    unsigned upload_width=width/step,upload_height=height/step;
    w/=step;h/=step;
    unsigned sampler=wrap_s|(wrap_t<<2)|(mag_filter<<4)|(min_filter<<5);
    const float white[4]={1,1,1,1};
    if (revision) {
        for (TexNode *cached=r->textures;cached;cached=cached->next) {
            if (cached->revision==revision && cached->width==width &&
                cached->height==height && cached->sampler==sampler &&
                cached->texture.width==w && cached->texture.height==h) {
                cached->last_frame=r->frame_number;
                return draw(r,primitive,v,count,white,&cached->texture,(float)upload_width/w,(float)upload_height/h);
            }
        }
    }
    /* Keep one GPU allocation for identical uploads within a frame. */
    for (TexNode *cached=r->textures;step==1 && cached;cached=cached->next) {
        if (cached->width==width && cached->height==height &&
            cached->sampler==sampler && cached->texture.width==w && cached->texture.height==h &&
            texture_matches(cached,rgba,w,h)) {
            cached->revision=revision;
            cached->last_frame=r->frame_number;
            return draw(r,primitive,v,count,white,&cached->texture,(float)width/w,(float)height/h);
        }
    }
    TexNode *node=calloc(1,sizeof(*node));
    /* Large textures put the most pressure on the shared linear heap.
       Keep small textures at full precision and preserve alpha on both paths. */
    GPU_TEXCOLOR preferred=(size_t)w*h>=262144u ? GPU_RGBA4 : GPU_RGBA8;
    GPU_TEXCOLOR alternate=preferred==GPU_RGBA4 ? GPU_RGBA8 : GPU_RGBA4;
    if (!node || (!C3D_TexInit(&node->texture,w,h,preferred) &&
                  !C3D_TexInit(&node->texture,w,h,alternate))) {
        static unsigned failures;
        if (failures++<8) {
            char line[128];
            snprintf(line,sizeof line,"PICA texture %ux%u: %s, linear free=%lu bytes",
                w,h,node?"GPU allocation failed":"texture metadata allocation failed",
                (unsigned long)linearSpaceFree());
            mkdd_boot_log(line);
        }
        free(node);
        return false;
    }
    node->width=width;node->height=height;node->sampler=sampler;
    node->revision=revision;
    node->last_frame=r->frame_number;
    uint8_t *dst=node->texture.data;
    bool compact=node->texture.fmt==GPU_RGBA4;
    if (upload_width!=w || upload_height!=h) memset(dst,0,(size_t)w*h*(compact?2:4));
    static const unsigned morton_x[8]={0,1,4,5,16,17,20,21};
    static const unsigned morton_y[8]={0,2,8,10,32,34,40,42};
    for (unsigned y=0;y<upload_height;y++) {
        unsigned row=h-1u-y;
        size_t row_base=(size_t)(row/8u)*w*8u+morton_y[row&7u];
        const uint8_t *src_row=rgba+(size_t)y*step*width*4u;
        for (unsigned x=0;x<upload_width;x++) {
        /* GX decode starts at the top; PICA texture memory starts at the bottom. */
        size_t index=row_base+(x/8u)*64u+morton_x[x&7u];
        const uint8_t *s=src_row+x*step*4u;
        if (compact) ((uint16_t *)dst)[index]=pack_rgba4(s);
        else { size_t offset=index*4;dst[offset]=s[3];dst[offset+1]=s[2];dst[offset+2]=s[1];dst[offset+3]=s[0]; }
        }
    }
    node->needs_writeback=true;
    static const GPU_TEXTURE_WRAP_PARAM wrap_modes[3]={GPU_CLAMP_TO_EDGE,GPU_REPEAT,GPU_MIRRORED_REPEAT};
    /* GX wrap value 3 is undefined; match the hardware-observed clamp result. */
    C3D_TexSetWrap(&node->texture,wrap_modes[wrap_s<3?wrap_s:0],wrap_modes[wrap_t<3?wrap_t:0]);
    C3D_TexSetFilter(&node->texture,mag_filter?GPU_LINEAR:GPU_NEAREST,min_filter?GPU_LINEAR:GPU_NEAREST);
    bool ok=draw(r,primitive,v,count,white,&node->texture,(float)upload_width/w,(float)upload_height/h);
    if (!ok) {
        static unsigned rejected;
        if (rejected++<8) mkdd_boot_log("PICA texture uploaded successfully; vertex submission rejected");
        C3D_TexDelete(&node->texture);free(node);return false;
    }
    node->next=r->textures;r->textures=node;return true;
}
static void flush_gpu_inputs(MkddPicaFrames *r) {
    if (r->used)
        GSPGPU_FlushDataCache(r->vertices,(u32)(r->used*sizeof(*r->vertices)));
    for (TexNode *node=r->textures;node;node=node->next) {
        if (node->needs_writeback) {
            C3D_TexFlush(&node->texture);
            node->needs_writeback=false;
        }
    }
}
void mkdd_pica_frame_end(MkddPicaFrames *r) {
    if (!r || !r->frame_open) return;
    active_frame=NULL;
    flush_draw_batch(r);
    flush_gpu_inputs(r);
    __atomic_add_fetch(&g_mkdd_pica_submissions,r->submissions,__ATOMIC_RELAXED);
    C3D_FrameEnd(GX_CMDLIST_FLUSH);r->frame_open=false;
}
const uint8_t *mkdd_pica_frame_read_rgba(MkddPicaFrames *r,size_t *byte_count) {
    const size_t bytes=400u*240u*4u;
    if (byte_count) *byte_count=0;
    if (!mkdd_pica_frame_prepare(r) || !r->target || !r->readback) return NULL;
    if (r->readback_valid) {
        if (byte_count) *byte_count=bytes;
        return r->readback;
    }
    flush_draw_batch(r);
    /* Citro3D queues transfers while a frame is open. Submit this segment
       before waiting, and detach LCD outputs so the partial frame stays hidden. */
    flush_gpu_inputs(r);
    C3D_FrameSplit(GX_CMDLIST_FLUSH);
    C3D_SyncDisplayTransfer((u32 *)r->target->frameBuf.colorBuf,GX_BUFFER_DIM(240,400),
                        (u32 *)r->readback,GX_BUFFER_DIM(240,400),
                        GX_TRANSFER_OUT_TILED(0)|
                        GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|
                        GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGBA8)|
                        GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    C3D_RenderTargetDetachOutput(r->target);
    if (r->bottom) C3D_RenderTargetDetachOutput(r->bottom);
    C3D_FrameEnd(GX_CMDLIST_FLUSH);
    C3D_RenderTargetSetOutput(r->target,GFX_TOP,GFX_LEFT,TRANSFER_FLAGS);
    if (r->bottom) C3D_RenderTargetSetOutput(r->bottom,GFX_BOTTOM,GFX_LEFT,TRANSFER_FLAGS);
    r->frame_open=false;
    active_frame=NULL;
    for (unsigned attempt=0;;attempt++) {
        if (C3D_FrameBegin(C3D_FRAME_NONBLOCK)) break;
        if (attempt>=32) {
            __atomic_add_fetch(&g_mkdd_pica_busy_frames,1,__ATOMIC_RELAXED);
            return NULL;
        }
        svcSleepThread(1000000);
    }
    r->frame_open=true;
    active_frame=r;
    /* The submitted segment has completed, so its vertex storage is free
       for the rest of this guest frame, including large course scenes. */
    r->used=0;
    GSPGPU_InvalidateDataCache(r->readback,(u32)bytes);
    if (!C3D_FrameDrawOn(r->drawing_bottom?r->bottom:r->target)) return NULL;
    r->readback_valid=true;
    if (byte_count) *byte_count=bytes;
    return r->readback;
}
void mkdd_pica_frames_destroy(MkddPicaFrames *r) {
    if (!r) return;
    if (r->frame_open) mkdd_pica_frame_end(r);
    if (active_frame==r) active_frame=NULL;
    C3D_FrameSync();
    while (r->textures) { TexNode *next=r->textures->next;C3D_TexDelete(&r->textures->texture);free(r->textures);r->textures=next; }
    if (r->vertices) linearFree(r->vertices);
    if (r->readback) linearFree(r->readback);
    if (r->target) C3D_RenderTargetDelete(r->target);
    if (r->bottom) C3D_RenderTargetDelete(r->bottom);
    /* Citro3D retains the address of the bound program and cannot bind NULL.
       Keep that storage alive until process exit. */
    if (r->program_ready) return;
    if (r->shader) DVLB_Free(r->shader);
    free(r);
}
