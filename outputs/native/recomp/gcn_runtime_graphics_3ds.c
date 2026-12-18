#include "gcn_runtime_graphics_3ds.h"
#include "gcn_gx_pica_bridge.h"
#include "gcn_pica_frames.h"
#include "gcn_boot_log.h"
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

volatile uint32_t g_mkdd_display_copy_attempts;
volatile uint32_t g_mkdd_texture_copy_attempts;
volatile uint32_t g_mkdd_presented_frames;
volatile uint32_t g_mkdd_unsupported_copies;
volatile uint32_t g_mkdd_readback_us, g_mkdd_readback_attempts;

typedef struct {
    MkddPicaFrames *renderer;
    MkddGxPicaBridge *bridge;
    bool frame_open;
    bool isolate_depth;
    bool low_detail;
} RuntimeGraphics;

static unsigned clamp_byte(unsigned v) { return v>255?255:v; }
static unsigned intensity(const uint8_t *p) {
    return clamp_byte((257u*p[0]+504u*p[1]+98u*p[2]+500u)/1000u+16u);
}
static size_t copy_bytes(unsigned fmt,unsigned w,unsigned h) {
    if (fmt==0) return ((w+7u)/8u)*((h+7u)/8u)*32u;
    if (fmt==2 || fmt==1 || (fmt>=7 && fmt<=10)) return ((w+7u)/8u)*((h+3u)/4u)*32u;
    if (fmt==6) return ((w+3u)/4u)*((h+3u)/4u)*64u;
    if (fmt==3 || (fmt>=11 && fmt<=12) || (fmt>=4 && fmt<=5)) return ((w+3u)/4u)*((h+3u)/4u)*32u;
    return 0;
}
static void encode_copy_texel(uint8_t *out,unsigned fmt,const uint8_t *rgba,int intensity_mode,unsigned slot) {
    unsigned red=rgba[0],green=rgba[1],blue=rgba[2],alpha=rgba[3],y=intensity_mode?intensity(rgba):red;
    if (fmt==0) { unsigned nib=(intensity_mode?(y>>4):(red>>4))&15u;out[slot>>1]|=(uint8_t)(nib<<((slot&1u)?0:4)); }
    else if (fmt==1) out[slot]=(uint8_t)y;
    else if (fmt==2) out[slot]=(uint8_t)((alpha&0xf0u)|((y>>4)&15u));
    else if (fmt==3) { out[slot*2]=(uint8_t)alpha;out[slot*2+1]=(uint8_t)y; }
    else if (fmt==4) { unsigned v=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);out[slot*2]=(uint8_t)(v>>8);out[slot*2+1]=(uint8_t)v; }
    else if (fmt==5) {
        unsigned v;
        if (alpha>=0xe0) v=0x8000u|((red>>3)<<10)|((green>>3)<<5)|(blue>>3);
        else v=((alpha>>5)<<12)|((red>>4)<<8)|((green>>4)<<4)|(blue>>4);
        out[slot*2]=(uint8_t)(v>>8);out[slot*2+1]=(uint8_t)v;
    } else if (fmt==6) { out[slot*2]=(uint8_t)alpha;out[slot*2+1]=(uint8_t)red;out[32+slot*2]=(uint8_t)green;out[33+slot*2]=(uint8_t)blue; }
    else if (fmt==7) out[slot]=(uint8_t)alpha;
    else if (fmt==8) out[slot]=(uint8_t)red;
    else if (fmt==9) out[slot]=(uint8_t)green;
    else if (fmt==10) out[slot]=(uint8_t)blue;
    else if (fmt==11) { out[slot*2]=(uint8_t)red;out[slot*2+1]=(uint8_t)green; }
    else if (fmt==12) { out[slot*2]=(uint8_t)green;out[slot*2+1]=(uint8_t)blue; }
}
static int efb_texture_copy(MkddRuntime *r,uint32_t destination,uint32_t control) {
    unsigned sx=r->gx.bp[0x49]&0x3ffu,sy=(r->gx.bp[0x49]>>10)&0x3ffu;
    unsigned sw=(r->gx.bp[0x4a]&0x3ffu)+1u,sh=((r->gx.bp[0x4a]>>10)&0x3ffu)+1u;
    unsigned half=(control>>9)&1u,w=half?sw/2u:sw,h=half?sh/2u:sh;
    unsigned tf=(control>>3)&15u,fmt=tf/2u+(tf&1u)*8u;
    RuntimeGraphics *graphics=r->graphics;
    if (graphics && sw>=256 && sh>=224) mkdd_gx_pica_note_course_capture(graphics->bridge);
    if (graphics && graphics->low_detail && half && !sx && !sy && sw==608 && sh==448 &&
        (fmt==4 || fmt==7 || fmt==11)) {
        mkdd_gx_pica_mark_skipped_depth(graphics->bridge,destination);
        goto clear_after_copy;
    }
    if (graphics && graphics->isolate_depth && sw>=256 && sh>=224)
        mkdd_gx_pica_mark_skipped_depth(graphics->bridge,destination);
    static unsigned seen_formats;
    unsigned kind=fmt+((r->gx.bp[0x43]&7u)==3u?16u:0u);
    if (!(seen_formats&(1u<<kind))) {
        seen_formats|=1u<<kind;
        char line[240];
        snprintf(line,sizeof line,"GX capture: ctrl=%06lX EFB=%lu fmt=%u rect=%u,%u %ux%u dst=%08lX stride=%lu half=%u XF viewport=%08lX/%08lX/%08lX/%08lX BP scissor=%06lX/%06lX",
                 (unsigned long)control,(unsigned long)(r->gx.bp[0x43]&7u),fmt,sx,sy,sw,sh,
                 (unsigned long)destination,(unsigned long)((r->gx.bp[0x4d]&0x3ffu)*32u),half,
                 (unsigned long)r->gx.xf_registers[0x1a],(unsigned long)r->gx.xf_registers[0x1b],
                 (unsigned long)r->gx.xf_registers[0x1d],(unsigned long)r->gx.xf_registers[0x1e],
                 (unsigned long)r->gx.bp[0x20],(unsigned long)r->gx.bp[0x21]);
        mkdd_boot_log(line);
    }
    size_t bytes=copy_bytes(fmt,w,h),rgba_bytes=0;
    bool depth_copy=(r->gx.bp[0x43]&7u)==3u;
    if (!bytes || !w || !h || depth_copy) {
        /* The color readback cannot produce a depth texture. Suppress
           screen-sized overlay quads reading this unwritten destination. */
        if (depth_copy && graphics && sw>=256 && sh>=224)
            mkdd_gx_pica_mark_skipped_depth(graphics->bridge,destination);
        static unsigned logged;
        if (logged++<8) {
            char line[100];
            snprintf(line,sizeof line,"GX EFB copy skipped: EFB format=%u copy format=%u size=%ux%u",
                     (unsigned)(r->gx.bp[0x43]&7u),fmt,w,h);
            mkdd_boot_log(line);
        }
        __atomic_add_fetch(&g_mkdd_unsupported_copies,1,__ATOMIC_RELAXED);
        goto clear_after_copy;
    }
    unsigned tw=(fmt==0||fmt==1||fmt==2||(fmt>=7&&fmt<=10))?8u:4u;
    unsigned th=fmt==0?8u:4u,bw=(w+tw-1u)/tw,bh=(h+th-1u)/th;
    size_t block_bytes=fmt==6?64u:32u;
    size_t row_bytes=bw*block_bytes;
    size_t stride=(r->gx.bp[0x4d]&0x3ffu)*32u;
    if (!stride) stride=row_bytes;
    size_t span=(bh-1u)*stride+row_bytes;
    uint8_t *dst=mkdd_gcn_memory_resolve(&r->memory,destination,span);
    if (!dst) { __atomic_add_fetch(&g_mkdd_unsupported_copies,1,__ATOMIC_RELAXED);return 1; }
    u64 readback_start=svcGetSystemTick();
    const uint8_t *rgba=mkdd_pica_frame_read_rgba(((RuntimeGraphics *)r->graphics)->renderer,&rgba_bytes);
    __atomic_add_fetch(&g_mkdd_readback_us,(uint32_t)((svcGetSystemTick()-readback_start)/268u),__ATOMIC_RELAXED);
    __atomic_add_fetch(&g_mkdd_readback_attempts,1,__ATOMIC_RELAXED);
    if (!rgba || rgba_bytes<400u*240u*4u) {
        __atomic_add_fetch(&g_mkdd_unsupported_copies,1,__ATOMIC_RELAXED);
        return 1;
    }
    int intensity_mode=(control>>15)&1u;
    /* GX copy dimensions are ten-bit fields. Precompute the rotated source
       offsets once per axis, including the edge texels in partial tiles. */
    unsigned x_offset[1024],y_offset[1024];
    unsigned step=half?2u:1u;
    for (unsigned x=0;x<w;x++) {
        unsigned px=(sx+x*step+half)*400u/640u;
        x_offset[x]=(399u-(px>399?399:px))*240u;
    }
    for (unsigned y=0;y<h;y++) {
        unsigned py=(sy+y*step+half)*240u/528u;
        y_offset[y]=239u-(py>239?239:py);
    }
    for (unsigned by=0;by<bh;by++) for (unsigned bx=0;bx<bw;bx++) {
        size_t block=by*stride+bx*block_bytes;
        if (fmt==0) memset(dst+block,0,block_bytes);
        for (unsigned iy=0;iy<th;iy++) for (unsigned ix=0;ix<tw;ix++) {
            unsigned x=bx*tw+ix,y=by*th+iy;if(x>=w)x=w-1;if(y>=h)y=h-1;
            const uint8_t *packed=rgba+(x_offset[x]+y_offset[y])*4u;
            /* PICA RGBA8 is word-packed. ARM reads its bytes as A,B,G,R. */
            const uint8_t pixel[4]={packed[3],packed[2],packed[1],packed[0]};
            unsigned slot=iy*tw+ix;
            encode_copy_texel(dst+block,fmt,pixel,intensity_mode,slot);
        }
    }
clear_after_copy:
    if (control&(1u<<11)) {
        unsigned mask=0;uint32_t color=0,depth=0,bp_color=r->gx.bp[0x4f],bp_greenblue=r->gx.bp[0x50];
        if (r->gx.bp[0x41]&((1u<<3)|(1u<<4))) mask|=C3D_CLEAR_COLOR;
        if (r->gx.bp[0x40]&(1u<<4)) mask|=C3D_CLEAR_DEPTH;
        uint32_t red=bp_color&255u,alpha=(bp_color>>8)&255u;
        uint32_t green=(bp_greenblue>>8)&255u,blue=bp_greenblue&255u;
        color=(red<<24)|(green<<16)|(blue<<8)|alpha;depth=r->gx.bp[0x51]&0x00ffffffu;
        mkdd_pica_frame_clear(((RuntimeGraphics *)r->graphics)->renderer,color,depth,mask);
    }
    return 1;
}

/* Display copies present the active GX frame; texture copies split the PICA
   command list, read the EFB, and write GameCube-tiled texels into guest RAM. */
static int efb_copy(void *opaque,uint32_t destination,uint32_t control) {
    MkddRuntime *r=opaque;
    if (!(control&(1u<<14))) {
        __atomic_add_fetch(&g_mkdd_texture_copy_attempts,1,__ATOMIC_RELAXED);
        return efb_texture_copy(r,destination,control);
    }
    __atomic_add_fetch(&g_mkdd_display_copy_attempts,1,__ATOMIC_RELAXED);
    RuntimeGraphics *g=r->graphics;
    if (g && (!g->frame_open || mkdd_runtime_graphics_present(r))) {
        uint32_t mask=0,color=0,depth=0;
        if (control&(1u<<11)) {
            uint32_t bp_color=r->gx.bp[0x4f],bp_greenblue=r->gx.bp[0x50];
            if ((r->gx.bp[0x41]&(1u<<3)) || (r->gx.bp[0x41]&(1u<<4))) mask|=C3D_CLEAR_COLOR;
            if (r->gx.bp[0x40]&(1u<<4)) mask|=C3D_CLEAR_DEPTH;
            uint32_t red=bp_color&255u,alpha=(bp_color>>8)&255u;
            uint32_t green=(bp_greenblue>>8)&255u,blue=bp_greenblue&255u;
            color=(red<<24)|(green<<16)|(blue<<8)|alpha;
            depth=r->gx.bp[0x51]&0x00ffffffu;
        }
        /* Let guest work overlap the previous GPU submission. Acquire the
           next frame only when its first draw or EFB copy needs the target. */
        mkdd_pica_frame_defer(g->renderer,color,depth,mask);
        g->frame_open=true;
    }
    /* Display-copy is a valid GX command even if an incomplete draw stream or
       an allocation limit prevents this provisional backend from presenting. */
    return 1;
}

bool mkdd_runtime_graphics_attach(MkddRuntime *r,size_t capacity) {
    if (!r || !r->initialized || r->guest_state || r->graphics || r->gx.efb_copy) return false;
    RuntimeGraphics *g=calloc(1,sizeof(*g)); if (!g) return false;
    g->renderer=mkdd_pica_frames_create(capacity);
    if (!g->renderer) { free(g); return false; }
    g->bridge=mkdd_gx_pica_attach(&r->gx,&r->memory,g->renderer);
    if (!g->bridge) { mkdd_pica_frames_destroy(g->renderer);free(g);return false; }
    FILE *detail=fopen("sdmc:/3ds/mkdd/config/full-detail.debug","rb");
    g->low_detail=!detail;
    if (detail) fclose(detail);
    if (g->low_detail) {
        mkdd_boot_log("Low detail: bypass course post-processing captures");
    }
    FILE *isolation=fopen("sdmc:/3ds/mkdd/config/isolate-course-depth.debug","rb");
    if (isolation) {
        fclose(isolation);
        g->isolate_depth=true;
        mkdd_boot_log("GX depth isolation enabled");
    }
    r->graphics=g;r->gx.efb_copy=efb_copy;r->gx.efb_copy_opaque=r;return true;
}
bool mkdd_runtime_graphics_begin(MkddRuntime *r,uint32_t clear) {
    if (!r || !r->initialized || !r->graphics) return false;
    RuntimeGraphics *g=r->graphics;
    if (g->frame_open || !mkdd_pica_frame_begin(g->renderer,clear)) return false;
    g->frame_open=true;return true;
}
bool mkdd_runtime_graphics_present(MkddRuntime *r) {
    if (!r || !r->initialized || !r->graphics) return false;
    RuntimeGraphics *g=r->graphics;
    /* Do not present a partially submitted GX vertex stream. */
    if (!g->frame_open || r->gx.vertices_remaining || r->gx.pending_size) return false;
    if (mkdd_pica_frame_prepare(g->renderer)) {
        mkdd_pica_frame_end(g->renderer);
        __atomic_add_fetch(&g_mkdd_presented_frames,1,__ATOMIC_RELAXED);
    }
    g->frame_open=false;
    return true;
}
bool mkdd_runtime_graphics_detach(MkddRuntime *r) {
    if (!r || !r->graphics || r->guest_state) return false;
    RuntimeGraphics *g=r->graphics;
    if (g->frame_open) mkdd_pica_frame_end(g->renderer);
    r->gx.efb_copy=NULL;r->gx.efb_copy_opaque=NULL;
    mkdd_gx_pica_detach(g->bridge);mkdd_pica_frames_destroy(g->renderer);
    free(g);r->graphics=NULL;return true;
}
