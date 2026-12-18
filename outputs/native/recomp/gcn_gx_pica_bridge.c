#include "gcn_gx_pica_bridge.h"
#include "gcn_gx_texture.h"
#include "gcn_boot_log.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <3ds.h>
volatile uint32_t g_mkdd_decode_us,g_mkdd_upload_us,g_mkdd_textured_calls;
volatile uint32_t g_mkdd_texture_timed;
volatile uint32_t g_mkdd_draw_samples,g_mkdd_vertex_sample_us,g_mkdd_submit_sample_us;
volatile unsigned mkdd_native_course_scope;
volatile unsigned mkdd_native_course_id;
unsigned mkdd_native_peach_enabled;
unsigned mkdd_native_all_courses_enabled;
volatile unsigned mkdd_native_kart_scope;
extern volatile unsigned mkdd_native_kart_probe_enabled;
extern unsigned mkdd_profile_disable_mask;
extern volatile unsigned mkdd_detailed_race_profiling;

unsigned mkdd_native_course_trace_enabled;
volatile unsigned mkdd_native_course_enable;
volatile unsigned mkdd_cmpr_gpu_reuse=1,mkdd_cmpr_gpu_hits;

extern bool mkdd_can_xf(const MkddPicaFrames *);
extern void mkdd_live_uv(MkddPicaFrames *,const float *);
extern void mkdd_bind_xf(MkddPicaFrames *,const MkddGxFifo *,uint64_t);
#include "mkdd_runs.h"
uint32_t mkdd_run_stats[5];
#ifdef __3DS__
extern MkddClipVertex *mkdd_run_arena(MkddPicaFrames *,unsigned *);
#endif
struct MkddGxPicaBridge {
    MkddRuns *runs;
    unsigned arena_generation;
    MkddSpan spans[3];
    bool recording;
    MkddClipVertex *resident;
    bool gpu_xf,live_uv;
    uint64_t palette_starts;
    MkddGxFifo *fifo; mkdd_gcn_memory *memory; MkddPicaFrames *renderer;
    MkddClipVertex *quad_triangles;
    size_t quad_capacity;
    uint8_t *texture_scratch;
    size_t texture_scratch_capacity;
    MkddGxDecodeCache decode_cache;
    struct {
        MkddGxDecodeCache cache;
        uint8_t *pixels;
        size_t capacity;
        uint32_t image,address;
        uint64_t last_use;
    } texture_cache[51];
    uint64_t texture_use;
    unsigned recent_texture_slot[2];
    unsigned texture_map,texture_coord,texture_source;
    unsigned uv_descriptor,uv_format,uv_components,uv_shift;
    size_t uv_prefix;
    float projection[6];
    float position_matrix[12];
    unsigned position_matrix_index;
    float texture_matrix[12];
    unsigned texture_matrix_index;
    uint32_t isolated_capture_addresses[8];
    unsigned isolated_capture_count;
    unsigned bypassed_depth_draws;
    unsigned road_samples;
    unsigned untextured_course_samples;
    unsigned overlay_samples;
    bool course_capture_seen;
    bool verbose_trace;
    bool low_detail;
    bool flat_course;
    bool native_luigi;
    bool discard_draw;
    unsigned draw_sequence;
    u64 draw_sample_start;
    struct {
        uint8_t encoded[16];
        uint32_t generation;
        MkddClipVertex result;
        uint32_t primitive_id;
    } vertex_cache[128];
    uint32_t vertex_cache_generation, last_epoch, primitive_id, cross_hits, eligible;
    MkddClipVertex *vertices; size_t count, used,capacity; unsigned vat; uint8_t primitive;int textured;
};

volatile uint32_t mkdd_cross_hits,mkdd_cache_eligible;
extern volatile uint32_t g_mkdd_presented_frames;
extern uint32_t g_mkdd_last_guest_pc;
volatile unsigned mkdd_guest_draw_limit=~0u,mkdd_guest_draw_trace_enabled;
volatile unsigned mkdd_guest_draw_count,mkdd_guest_draw_frame;
unsigned mkdd_clear_quad_depth_fixes;
volatile unsigned mkdd_clear_quad_mode=2;
uint32_t mkdd_guest_draw_trace[2048][12];
volatile uint32_t g_mkdd_unsupported_draws;
volatile uint32_t g_mkdd_texture_fallbacks;
static uint32_t read32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static float bits_float(uint32_t u) { float f; memcpy(&f,&u,sizeof f); return f; }
static float component(const uint8_t *p,unsigned fmt,unsigned shift) {
    float v;
    switch(fmt) {
    case 0:v=p[0];break; case 1:v=(int8_t)p[0];break;
    case 2:v=(uint16_t)((unsigned)p[0]<<8|p[1]);break;
    case 3:v=(int16_t)((unsigned)p[0]<<8|p[1]);break;
    default:return bits_float(read32(p));
    }
    /* GX fractional fields are 0..31, so 2^-shift is always a normal float. */
    return v*bits_float((127u-shift)<<23);
}
static void decode_color(const uint8_t *p,unsigned fmt,float rgba[4]) {
    rgba[0]=rgba[1]=rgba[2]=rgba[3]=1.0f;
    if (!p) return;
    switch (fmt) {
    case 0: {
        unsigned v=((unsigned)p[0]<<8)|p[1];
        rgba[0]=((v>>11)&31)/31.0f;rgba[1]=((v>>5)&63)/63.0f;rgba[2]=(v&31)/31.0f;break;
    }
    case 1:rgba[0]=p[0]/255.0f;rgba[1]=p[1]/255.0f;rgba[2]=p[2]/255.0f;break;
    case 2:rgba[0]=p[0]/255.0f;rgba[1]=p[1]/255.0f;rgba[2]=p[2]/255.0f;break;
    case 3: {
        unsigned v=((unsigned)p[0]<<8)|p[1];
        rgba[0]=((v>>12)&15)/15.0f;rgba[1]=((v>>8)&15)/15.0f;
        rgba[2]=((v>>4)&15)/15.0f;rgba[3]=(v&15)/15.0f;break;
    }
    case 4: {
        unsigned v=((unsigned)p[0]<<16)|((unsigned)p[1]<<8)|p[2];
        rgba[0]=((v>>18)&63)/63.0f;rgba[1]=((v>>12)&63)/63.0f;
        rgba[2]=((v>>6)&63)/63.0f;rgba[3]=(v&63)/63.0f;break;
    }
    case 5:rgba[0]=p[0]/255.0f;rgba[1]=p[1]/255.0f;rgba[2]=p[2]/255.0f;rgba[3]=p[3]/255.0f;break;
    default:break;
    }
}
static MkddClipVertex offset_clip_vertex(MkddClipVertex v,float x,float y) {
    v.x+=x*v.w;v.y+=y*v.w;return v;
}
static void emit_quad(MkddClipVertex *out,size_t *at,MkddClipVertex a,MkddClipVertex b,
                      float x,float y) {
    MkddClipVertex a0=offset_clip_vertex(a,x,y),a1=offset_clip_vertex(a,-x,-y);
    MkddClipVertex b0=offset_clip_vertex(b,x,y),b1=offset_clip_vertex(b,-x,-y);
    out[(*at)++]=a0;out[(*at)++]=a1;out[(*at)++]=b0;
    out[(*at)++]=b0;out[(*at)++]=a1;out[(*at)++]=b1;
}
static MkddClipVertex *expand_lines_points(const MkddClipVertex *in,size_t count,
                                            uint8_t primitive,size_t *out_count) {
    size_t segments=primitive==0xa8?count/2:primitive==0xb0?(count?count-1:0):count;
    if (!segments || segments>SIZE_MAX/(6*sizeof(*in))) { *out_count=0;return NULL; }
    MkddClipVertex *out=malloc(segments*6*sizeof(*out));if (!out) { *out_count=0;return NULL; }
    size_t at=0;
    if (primitive==0xb8) {
        const float hx=2.0f/400.0f,hy=2.0f/240.0f;
        for (size_t i=0;i<count;i++) {
            MkddClipVertex c=in[i];
            MkddClipVertex tl=offset_clip_vertex(c,-hx,hy),bl=offset_clip_vertex(c,-hx,-hy);
            MkddClipVertex tr=offset_clip_vertex(c,hx,hy),br=offset_clip_vertex(c,hx,-hy);
            out[at++]=tl;out[at++]=bl;out[at++]=tr;out[at++]=tr;out[at++]=bl;out[at++]=br;
        }
    } else {
        for (size_t i=0;i<segments;i++) {
            size_t ia=primitive==0xa8?2*i:i,ib=primitive==0xa8?2*i+1:i+1;
            MkddClipVertex a=in[ia],b=in[ib];
            if (fabsf(a.w)<1e-6f || fabsf(b.w)<1e-6f) continue;
            float dx=(b.x/b.w-a.x/a.w)*200.0f,dy=(b.y/b.w-a.y/a.w)*120.0f;
            float length=sqrtf(dx*dx+dy*dy);if (!isfinite(length)||length<1e-5f) continue;
            float nx=(-dy/length)*(1.5f/400.0f),ny=(dx/length)*(1.5f/240.0f);
            emit_quad(out,&at,a,b,nx,ny);
        }
    }
    *out_count=at;return out;
}
static int begin(void *opaque,const MkddGxFifo *f,uint8_t primitive,uint8_t vat,uint16_t count,size_t stride) {
    MkddGxPicaBridge *b=opaque; (void)stride;
    if(mkdd_guest_draw_trace_enabled||mkdd_guest_draw_limit!=~0u){
        unsigned frame=g_mkdd_presented_frames;
        if(mkdd_guest_draw_frame!=frame){mkdd_guest_draw_frame=frame;mkdd_guest_draw_count=0;}
        unsigned i=mkdd_guest_draw_count++;
        if(i<2048){
            uint32_t *t=mkdd_guest_draw_trace[i];
            t[0]=g_mkdd_last_guest_pc;t[1]=primitive;t[2]=count;t[3]=f->bp[0x40];t[4]=f->bp[0x41];
            t[5]=f->xf_registers[0x26];t[6]=f->bp[0x28];t[7]=f->cp[0x50];t[8]=f->cp[0x60];
            t[9]=f->bp[0x30];t[10]=f->bp[0x43];t[11]=f->bp[0xf3];
        }
        if(i>=mkdd_guest_draw_limit){b->discard_draw=true;return 2;}
    }
    /* Match the exact primitive isolated in the race trace before any
       vertex decoding or cache lookup can bypass submit_draw(). The
       native frame already has its color and depth buffer cleared. */
    if(mkdd_clear_quad_mode==2&&mkdd_pica_native_course_recent(b->renderer)&&
       primitive==0x80&&count==4&&f->xf_registers[0x26]==1&&
       f->bp[0x40]==0x1f&&(f->bp[0x41]&~4u)==0x5018&&
       f->cp[0x50]==0x200&&f->cp[0x60]==1&&(f->bp[0x28]&0xfffu)==0x3c0&&
       f->bp[0x43]==1&&f->bp[0xf3]==0x7f0000){
        ++mkdd_clear_quad_depth_fixes;b->discard_draw=true;return 2;
    }
    /* Diagnostic only. Consume the complete primitive without interpreting
       vertices. Register writes, copies, simulation and audio still run. */
    if (mkdd_profile_disable_mask & 64u) {
        b->discard_draw=true;
        return 2;
    }
    unsigned desc=(f->cp[0x50]>>9)&3, fmt=(f->cp[0x70+vat]>>1)&7;
    if ((primitive!=0x80 && primitive!=0x90 && primitive!=0x98 && primitive!=0xa0 &&
         primitive!=0xa8 && primitive!=0xb0 && primitive!=0xb8) || !desc || fmt>4 ||
        (primitive==0x80 && count%4) || (primitive==0xa8 && count%2)) {
        static unsigned reports;
        if (reports++<16) {
            char line[140];
            snprintf(line,sizeof line,"GX draw rejected: primitive=%02X vat=%u count=%u stride=%lu desc=%u fmt=%u",
                     primitive,vat,count,(unsigned long)stride,desc,fmt);
            mkdd_boot_log(line);
        }
        return 0;
    }
    if (mkdd_native_kart_scope && mkdd_native_kart_probe_enabled!=4 && !f->xf_registers[0x26]) {
        bool submitted=mkdd_pica_native_kart_probe_submitted(b->renderer);
        if (!submitted) {
            unsigned matrix=(f->xf_registers[0x18]&63u)*4u;
            float view[12],projection[6];
            if (matrix+11u<2048u) {
                for (unsigned i=0;i<12;i++) view[i]=bits_float(f->xf_memory[matrix+i]);
                for (unsigned i=0;i<6;i++) projection[i]=bits_float(f->xf_registers[0x20+i]);
                submitted=mkdd_pica_native_kart_probe(b->renderer,view,projection);
            }
        }
        /* Mode 3 is a diagnostic replacement of the player's body only.
           The original wheels, drivers and all other karts remain active. */
        if (submitted && (mkdd_native_kart_probe_enabled==3 || mkdd_native_kart_probe_enabled==4)) {
            b->discard_draw=true;return 2;
        }
    }
    if (b->native_luigi && mkdd_native_course_enable && mkdd_native_course_scope && !f->xf_registers[0x26]) {
        /* Once the native mesh has been submitted for this open frame,
           remaining GX course draws need no matrix extraction or submission. */
        if (mkdd_pica_native_luigi_submitted(b->renderer)) {
            b->discard_draw=true;
            return 2;
        }
        static unsigned native_depth_reports;
        if (native_depth_reports++<4) {
            char line[128];
            snprintf(line,sizeof line,"Native course GX state: zmode=%06lX blend=%06lX clear_depth=%06lX",
                (unsigned long)f->bp[0x40],(unsigned long)f->bp[0x41],(unsigned long)f->bp[0x51]);
            mkdd_boot_log(line);
        }
        unsigned matrix=(f->xf_registers[0x18]&63u)*4u;
        float view[12],projection[6];
        if (matrix+11u<2048u) {
            for (unsigned i=0;i<12;i++) view[i]=bits_float(f->xf_memory[matrix+i]);
            for (unsigned i=0;i<6;i++) projection[i]=bits_float(f->xf_registers[0x20+i]);
            if (mkdd_pica_native_luigi(b->renderer,view,projection)) {
                b->discard_draw=true;
                return 2;
            }
        }
    }
    /* The FIFO still consumes every vertex byte. Draws with both write
       masks disabled need no CPU vertex expansion or texture work. */
    b->discard_draw=!(f->bp[0x41]&24u) && !(f->bp[0x40]&16u);
    if (b->discard_draw) return 2;
    if (count>b->capacity) {
        MkddClipVertex *vertices=realloc(b->vertices,(size_t)count*sizeof(*vertices));
        while (!vertices) {
            unsigned oldest=51;
            for (unsigned i=0;i<51;i++) {
                if (b->texture_cache[i].last_use &&
                    (oldest==51 || b->texture_cache[i].last_use<b->texture_cache[oldest].last_use))
                    oldest=i;
            }
            if (oldest==51) break;
            free(b->texture_cache[oldest].cache.large_bytes);
            free(b->texture_cache[oldest].pixels);
            memset(&b->texture_cache[oldest],0,sizeof(b->texture_cache[oldest]));
            vertices=realloc(b->vertices,(size_t)count*sizeof(*vertices));
        }
        if (!vertices) {
            static unsigned reports;
            if (reports++<8) mkdd_boot_log("GX draw rejected: vertex allocation failed");
            return 0;
        }
        b->vertices=vertices;b->capacity=count;
    }
    /* The FIFO executes a list synchronously. Only adjacent draws with
       identical format and no intervening state writes can share results. */
    bool gpu_xf=primitive<=0xa0 && !f->xf_registers[0x26] &&
        count>=12 && !b->verbose_trace && mkdd_can_xf(b->renderer);
    bool reuse=gpu_xf==b->gpu_xf && f->display_list_depth && b->last_epoch==f->transform_epoch &&
               b->vat==vat && b->vertex_cache_generation;
    b->resident=NULL;b->recording=false;
    b->gpu_xf=gpu_xf;
    b->palette_starts=0;
    b->last_epoch=f->transform_epoch;
    ++b->primitive_id;
    b->count=count; b->used=0; b->vat=vat; b->primitive=primitive;
    if (!reuse && ++b->vertex_cache_generation==0) {
        memset(b->vertex_cache,0,sizeof b->vertex_cache);
        b->vertex_cache_generation=1;
    }
    b->draw_sample_start=mkdd_detailed_race_profiling && (++b->draw_sequence&255u)==0
        ? svcGetSystemTick() : 0;
    b->position_matrix_index=64;
    b->texture_matrix_index=64;
    for (unsigned i=0;i<6;i++) b->projection[i]=bits_float(f->xf_registers[0x20+i]);
    /* TEV stage zero controls sampling. A TEX0 vertex attribute can remain
       enabled on untextured overlays and does not imply a texture lookup. */
    b->texture_map=f->bp[0x28]&7u;
    b->texture_coord=(f->bp[0x28]>>3)&7u;
    unsigned row=(f->xf_registers[0x40+b->texture_coord]>>7)&31u;
    b->texture_source=row>=5 && row<=12 ? row-5 : 0;
    b->textured=(f->bp[0x28]&64u) &&
                ((f->cp[0x60]>>(2*b->texture_source))&3u);
    if (b->flat_course && b->course_capture_seen && !f->xf_registers[0x26]) b->textured=0;
    /* Only a single affine matrix per draw can move to the shader.
       Keep per-vertex matrix indices, position sources and STQ on the CPU. */
    b->live_uv=false;
    unsigned tc=b->texture_coord;
    if(b->gpu_xf && b->textured && row!=0 &&
       !(f->cp[0x50]&(2u<<tc)) && !(f->xf_registers[0x40+tc]&0x72u)) {
        unsigned mt=tc<4?(f->xf_registers[0x18]>>(6+6*tc))&63u:
                         (f->xf_registers[0x19]>>(6*(tc-4)))&63u;
        if(mt!=60) {
            memcpy(b->texture_matrix,f->xf_memory+4*mt,8*sizeof(float));
            b->live_uv=true;
            for(unsigned i=0;i<8;i++) if(!isfinite(b->texture_matrix[i])) b->live_uv=false;
        }
    }
    /* VAT and VCD cannot change within a primitive. Resolve the selected
       texture array and the byte widths of preceding coordinates once. */
    if (b->textured) {
        static const unsigned bytes_per_component[]={1,1,2,2,4};
        uint32_t va=f->cp[0x70+vat],vb=f->cp[0x80+vat],vc=f->cp[0x90+vat];
        unsigned fields[]={va>>21,vb,vb>>9,vb>>18,vb>>27,vc>>5,vc>>14,vc>>23};
        unsigned shifts[]={(va>>25)&31,(vb>>4)&31,(vb>>13)&31,(vb>>22)&31,
                           vc&31,(vc>>9)&31,(vc>>18)&31,(vc>>27)&31};
        b->uv_prefix=0;
        for (unsigned i=0;i<=b->texture_source;i++) {
            unsigned descriptor=(f->cp[0x60]>>(2*i))&3;
            unsigned components=1+(fields[i]&1),format=(fields[i]>>1)&7;
            if (i==b->texture_source) {
                b->uv_descriptor=descriptor;b->uv_components=components;
                b->uv_format=format;b->uv_shift=shifts[i];
            } else if (descriptor==1) {
                if (format>=5) return 0;
                b->uv_prefix+=components*bytes_per_component[format];
            } else if (descriptor>=2) b->uv_prefix+=descriptor-1;
        }
    }
    return 1;
}
static inline const uint8_t *vertex_array_element(MkddGxPicaBridge *b,
        unsigned array, unsigned index, size_t bytes) {
    const MkddGxFifo *f=b->fifo;
    /* GX array bases are 26-bit physical addresses. Even the largest
       16-bit index and 8-bit stride cannot overflow a 32-bit sum. */
    uint32_t address=(f->cp[0xa0+array]&0x03ffffffu)+index*(f->cp[0xb0+array]&255u);
    if (!b->memory->ram || address>=MKDD_GCN_RAM_BYTES ||
        !bytes || bytes>MKDD_GCN_RAM_BYTES-address) return NULL;
    if(b->recording)mkdd_span_add(&b->spans[array==0?0:array==2?1:2],address,bytes);
    return b->memory->ram+address;
}

static int vertex(void *opaque,const uint8_t *data,size_t length) {
    MkddGxPicaBridge *b=opaque; const MkddGxFifo *f=b->fifo;
    if (b->discard_draw) return 1;
    if (b->used>=b->count) return 0;
    unsigned cache_slot=0;
    /* While recording a run, reuse only vertices decoded in this very
       primitive. Their array spans were already added to this snapshot. */
    bool cacheable=(b->recording || f->display_list_depth) && length>=4 && length<=16;
    if (cacheable) {
        ++b->eligible;
        uint32_t hash=read32(data)^(read32(data+length-4)*0x9e3779b1u);
        cache_slot=(hash^(hash>>16))&127u;
        if (b->vertex_cache[cache_slot].generation==b->vertex_cache_generation &&
            (!b->recording || b->vertex_cache[cache_slot].primitive_id==b->primitive_id) &&
            !memcmp(b->vertex_cache[cache_slot].encoded,data,length)) {
            b->cross_hits+=b->vertex_cache[cache_slot].primitive_id!=b->primitive_id;
            if(b->gpu_xf)b->palette_starts|=1ull<<(unsigned)b->vertex_cache[cache_slot].result.w;
            b->vertices[b->used++]=b->vertex_cache[cache_slot].result;
            return 1;
        }
    }
    uint32_t lo=f->cp[0x50],a=f->cp[0x70+b->vat];
    unsigned desc=(lo>>9)&3,fmt=(a>>1)&7,n=(a&1)?3:2,shift=(a>>4)&31;
    static const unsigned sizes[]={1,1,2,2,4};
    size_t offset=0; unsigned matrix=f->xf_registers[0x18]&63;
    unsigned coord=b->texture_coord;
    unsigned texmatrix=coord<4 ? (f->xf_registers[0x18]>>(6+6*coord))&63u
                               : (f->xf_registers[0x19]>>(6*(coord-4)))&63u;
    if (lo&1) { if (offset>=length) return 0; matrix=data[offset++]&63; }
    for (unsigned i=0;i<8;i++) if (lo&(2u<<i)) {
        if (offset>=length) return 0;
        if (i==b->texture_coord) texmatrix=data[offset]&63;
        offset++;
    }
    if (offset>length || fmt>4 || b->used>=b->count) return 0;
    const uint8_t *p=data+offset; size_t bytes=n*sizes[fmt];
    if (desc==1) { if (bytes>length-offset) return 0; }
    else {
        size_t index_bytes=desc==2?1:2;
        if (index_bytes>length-offset) return 0;
        unsigned index=desc==2?p[0]:((unsigned)p[0]<<8|p[1]);
        if (!(p=vertex_array_element(b,0,index,bytes))) return 0;
    }
    offset+=desc==1?bytes:desc==2?1:2;
    unsigned normal=(lo>>11)&3,nfmt=(a>>10)&7;
    if (normal==1) { if (nfmt>4) return 0;offset+=(((a>>9)&1)?9:3)*sizes[nfmt]; }
    else if (normal>=2) offset+=(normal==2?1:2)*((((a>>9)&1)&&((a>>31)&1))?3:1);
    static const unsigned colors[]={2,3,4,2,3,4};
    const uint8_t *color0=NULL;unsigned color0_fmt=0;
    for (unsigned i=0;i<2;i++) {
        unsigned cd=(lo>>(13+2*i))&3,cf=(a>>(14+4*i))&7;
        if (cd==1) {
            if (cf>=6) return 0;
            if (i==0) { if (colors[cf]>length-offset) return 0;color0=data+offset;color0_fmt=cf; }
            offset+=colors[cf];
        }
        else if (cd>=2) {
            if (cf>=6) return 0;
            size_t index_bytes=cd==2?1:2;
            if (index_bytes>length-offset) return 0;
            if (i==0) {
                unsigned index=cd==2?data[offset]:((unsigned)data[offset]<<8|data[offset+1]);
                if (!(color0=vertex_array_element(b,2,index,colors[cf]))) return 0;
                color0_fmt=cf;
            }
            offset+=index_bytes;
        }
    }
    float v[4]={0,0,0,1},view[3];
    const float *proj=b->projection;
    for (unsigned i=0;i<n;i++) v[i]=component(p+i*sizes[fmt],fmt,shift);
    /* GX supplies an XF row index, not an ordinal matrix number.
       A matrix consumes three consecutive rows of four words each. */
    unsigned base=matrix*4;
    if (base+11>=2048) return 0;
    if (!b->gpu_xf && matrix!=b->position_matrix_index) {
        for (unsigned i=0;i<12;i++) b->position_matrix[i]=bits_float(f->xf_memory[base+i]);
        b->position_matrix_index=matrix;
    }
    if (mkdd_native_course_scope && b->verbose_trace) {
        static unsigned camera_reports;
        if (camera_reports++<4) {
            char line[240];
            snprintf(line,sizeof line,
                "Native course camera: matrix=%u m0=%.5g,%.5g,%.5g,%.5g m1=%.5g,%.5g,%.5g,%.5g m2=%.5g,%.5g,%.5g,%.5g",
                matrix,b->position_matrix[0],b->position_matrix[1],b->position_matrix[2],b->position_matrix[3],
                b->position_matrix[4],b->position_matrix[5],b->position_matrix[6],b->position_matrix[7],
                b->position_matrix[8],b->position_matrix[9],b->position_matrix[10],b->position_matrix[11]);
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"Native course projection: %.5g,%.5g,%.5g,%.5g,%.5g,%.5g type=%lu",
                proj[0],proj[1],proj[2],proj[3],proj[4],proj[5],(unsigned long)f->xf_registers[0x26]);
            mkdd_boot_log(line);
        }
    }
    if(!b->gpu_xf) for (unsigned row=0;row<3;row++) {
        const float *m=b->position_matrix+row*4;
        view[row]=((m[0]*v[0]+m[1]*v[1])+m[2]*v[2])+m[3];
    }
    MkddClipVertex *out=&b->vertices[b->used++];
    float rgba[4];decode_color(color0,color0_fmt,rgba);
    out->r=rgba[0];out->g=rgba[1];out->b=rgba[2];out->a=rgba[3];
    if(b->gpu_xf) {
        b->palette_starts|=1ull<<matrix;
        out->x=v[0];out->y=v[1];out->z=v[2];out->w=(float)matrix;
    } else if (f->xf_registers[0x26]) {
        out->x=proj[0]*view[0]+proj[1]; out->y=proj[2]*view[1]+proj[3]; out->w=1;
    } else {
        out->x=proj[0]*view[0]+proj[1]*view[2]; out->y=proj[2]*view[1]+proj[3]*view[2]; out->w=-view[2];
    }
    if(!b->gpu_xf) out->z=proj[4]*view[2]+proj[5];
    out->u=out->v=0;
    if (b->textured) {
        unsigned td=b->uv_descriptor,tf=b->uv_format,tn=b->uv_components,ts=b->uv_shift;
        offset+=b->uv_prefix;
        if (tf>4 || offset>length) return 0;
        size_t tbytes=tn*sizes[tf];const uint8_t *t=data+offset;
        if (td==1) { if (tbytes>length-offset) return 0; }
        else {
            size_t index_bytes=td==2?1:2;if (index_bytes>length-offset) return 0;
            unsigned index=td==2?t[0]:((unsigned)t[0]<<8|t[1]);
            if (!(t=vertex_array_element(b,4+b->texture_source,index,tbytes))) return 0;
        }
        out->u=component(t,tf,ts);if (tn==2) out->v=component(t+sizes[tf],tf,ts);
        /* Capture actual glyph draws after the splash samples are exhausted.
           The font emits direct unsigned 16-bit UV pairs with 15 fractional bits. */
        if (b->used==1 && td==1 && tf==2 && tn==2 && ts==15 &&
            f->xf_registers[0x26]!=0) {
            static unsigned glyph_samples;
            if (glyph_samples<24) {
                ++glyph_samples;
                unsigned map=b->texture_map;
                unsigned base=map<4?0x80+map:0xa0+map-4;
                char line[192];
                snprintf(line,sizeof line,"GX glyph %u: raw_uv=%02x%02x/%02x%02x uv=%.5f/%.5f image=%06lx image_base=%06lx sampler=%06lx texmatrix=%u texgen=%06lx",
                    glyph_samples,(unsigned)t[0],(unsigned)t[1],(unsigned)t[2],(unsigned)t[3],
                    out->u,out->v,(unsigned long)f->bp[base+8],(unsigned long)f->bp[base+0x14],
                    (unsigned long)f->bp[base],texmatrix,(unsigned long)f->xf_registers[0x40]);
                mkdd_boot_log(line);
            }
        }
        if (!isfinite(out->u) || !isfinite(out->v)) return 0;
        /* GX's first texgen selects its source from XF 0x1040. Most ordinary
           material coordinates use TEX0 (row 5); environment coordinates
           commonly use the object-space position (row 0). Preserve that
           distinction before applying the indexed 3x4 texture matrix. */
        uint32_t texgen=f->xf_registers[0x40+b->texture_coord];
        unsigned texgen_type=(texgen>>4)&7u;
        unsigned texgen_row=(texgen>>7)&31u;
        float source[4]={out->u,out->v,1.0f,1.0f};
        if (texgen_type==0 && texgen_row==0) {
            source[0]=v[0];source[1]=v[1];source[2]=v[2];source[3]=v[3];
        }
        if (((texgen>>2)&1u)==0 && texgen_row<5) source[2]=1.0f;
        /* GX emboss/color texgens pass the selected coordinate through. Their
           multi-coordinate dependencies need more of the vertex descriptor;
           retain the current coordinate as the conservative fallback. */
        if (b->live_uv || texgen_type!=0 || texmatrix==60u) {
            /* GX_IDENTITY bypasses XF texture matrix memory. */
            out->u=source[0];out->v=source[1];
        } else {
            /* GX texture matrices are 3x4 blocks; index N starts at XF word
               N*4. The third matrix column is significant for position
               texgens and must not be dropped. */
            unsigned texbase=texmatrix*4;
            if (texbase+11>=2048) return 0;
            if (texmatrix!=b->texture_matrix_index) {
                for (unsigned i=0;i<12;i++) b->texture_matrix[i]=bits_float(f->xf_memory[texbase+i]);
                b->texture_matrix_index=texmatrix;
            }
            const float *m=b->texture_matrix;
            float s=m[0]*source[0]+m[1]*source[1]+m[2]*source[2]+m[3]*source[3];
            float t=m[4]*source[0]+m[5]*source[1]+m[6]*source[2]+m[7]*source[3];
            if ((texgen&2u)!=0) {
                float q=m[8]*source[0]+m[9]*source[1]+m[10]*source[2]+m[11]*source[3];
                if (fabsf(q)>1e-8f) { s/=q;t/=q; }
            }
            out->u=s;out->v=t;
        }
        if (!isfinite(out->u) || !isfinite(out->v)) return 0;
    }
    if (!isfinite(out->x)||!isfinite(out->y)||!isfinite(out->z)||!isfinite(out->w)) return 0;
    if (cacheable) {
        memcpy(b->vertex_cache[cache_slot].encoded,data,length);
        b->vertex_cache[cache_slot].generation=b->vertex_cache_generation;
        b->vertex_cache[cache_slot].result=*out;
        b->vertex_cache[cache_slot].primitive_id=b->primitive_id;
    }
    return 1;
}
static int run_vertices(void *opaque,const uint8_t *data,size_t stride,size_t count) {
    MkddGxPicaBridge *b=opaque;
    if(!stride || b->used>b->count || count>b->count-b->used)return 0;
#ifdef __3DS__
    const MkddGxFifo *f=b->fifo;
    unsigned coord=b->texture_coord;
    /* Per-vertex UV matrix selection needs a separate set of dependencies.
       Leave those streams on the general path. */
    if(!b->used && b->gpu_xf && f->display_list_depth && count==b->count &&
       count>=18 && count<=2048 && stride<=64 && b->primitive!=0x80 &&
       (!b->textured || !(f->cp[0x50]&(2u<<coord))) && b->memory->ram) {
        unsigned gen=0;
        MkddClipVertex *arena=mkdd_run_arena(b->renderer,&gen);
        if(arena && !b->runs)b->runs=calloc(1,sizeof *b->runs);
        if(arena && b->runs) {
            MkddRuns *cache=b->runs;
            if(gen!=b->arena_generation) {
                memset(cache->head,0,sizeof cache->head);
                cache->count=cache->vertices=cache->bytes=0;
                b->arena_generation=gen;
            }
            unsigned vat=b->vat;
            MkddRunKey key={.desc={f->cp[0x50],f->cp[0x60],f->cp[0x70+vat],
                f->cp[0x80+vat],f->cp[0x90+vat]},.coord=coord,.textured=b->textured,
                .stride=stride,.count=count,.texgen=f->xf_registers[0x40+coord]};
            key.matrix[0]=(key.desc[0]&1)?0:f->xf_registers[0x18]&63;
            if(b->textured) {
                unsigned tex=coord<4?(f->xf_registers[0x18]>>(6+6*coord))&63:
                                    (f->xf_registers[0x19]>>(6*(coord-4)))&63;
                key.matrix[1]=b->live_uv?60:tex;
                if(!b->live_uv && tex!=60 && !(key.texgen&0x70))
                    memcpy(key.uv_matrix,f->xf_memory+4*tex,sizeof key.uv_matrix);
            }
            for(unsigned i=0;i<3;i++) {
                unsigned a=i==0?0:i==1?2:4+b->texture_source;
                key.arrays[i*2]=f->cp[0xa0+a];
                key.arrays[i*2+1]=f->cp[0xb0+a];
            }
            const MkddRun *hit=mkdd_run_find(cache,&key,data,b->memory->ram);
            if(hit) {
                b->used=count;b->palette_starts=hit->palette;
                b->resident=arena+hit->first_vertex;
                __atomic_fetch_add(&mkdd_run_stats[0],1,__ATOMIC_RELAXED);
                __atomic_fetch_add(&mkdd_run_stats[1],count,__ATOMIC_RELAXED);
                return 1;
            }
            __atomic_fetch_add(&mkdd_run_stats[2],1,__ATOMIC_RELAXED);
            if(cache->count<MKDD_RUN_LIMIT && count<=MKDD_RUN_VERTICES-cache->vertices &&
               count*stride<=MKDD_RUN_BYTES-cache->bytes) {
                memset(b->spans,0,sizeof b->spans);b->recording=true;
                for(size_t i=0;i<count;i++)if(!vertex(b,data+i*stride,stride)){
                    b->recording=false;return 0;
                }
                b->recording=false;
                const MkddRun *saved=mkdd_run_save(cache,&key,data,b->memory->ram,b->spans,b->palette_starts);
                if(saved) {
                    b->resident=arena+saved->first_vertex;
                    memcpy(b->resident,b->vertices,count*sizeof(*arena));
                    GSPGPU_FlushDataCache(b->resident,count*sizeof(*arena));
                    __atomic_fetch_add(&mkdd_run_stats[3],1,__ATOMIC_RELAXED);
                }
                return 1;
            }
        }
    }
#endif
    for(size_t i=0;i<count;i++,data+=stride)
        if(!vertex(b,data,stride))return 0;
    return 1;
}
static uint32_t tev_rgba(const MkddGxFifo *fifo,unsigned reg) {
    uint32_t ra=fifo->tev_regular[reg-0xe0],bg=fifo->tev_regular[reg+1-0xe0];
    return (ra&255u)|((bg>>4)&0xff00u)|((bg&255u)<<16)|((ra<<12)&0xff000000u);
}
static int submit_draw(void *opaque) {
    MkddGxPicaBridge *b=opaque; float white[4]={1,1,1,1};
    if (!b->count) return 1;
    if (b->used!=b->count) return 0;
    if (!(b->fifo->bp[0x41]&24u) && !(b->fifo->bp[0x40]&16u)) return 1;
    if (b->verbose_trace && b->course_capture_seen && b->overlay_samples<16 && b->fifo->xf_registers[0x26] &&
        (b->count==4 || b->count==6)) {
        float left=1.0f,right=-1.0f,bottom=1.0f,top=-1.0f;
        for (size_t i=0;i<b->count;i++) {
            const MkddClipVertex *v=&b->vertices[i];
            left=fminf(left,v->x);right=fmaxf(right,v->x);
            bottom=fminf(bottom,v->y);top=fmaxf(top,v->y);
        }
        if (right-left>=1.5f && top-bottom>=0.6f) {
            const uint32_t *bp=b->fifo->bp;
            unsigned map=bp[0x28]&7u,base=map<4?0x80+map:0xa0+map-4;
            char line[240];
            snprintf(line,sizeof line,"GX course overlay %u: bounds=%.2f,%.2f %.2f,%.2f map=%u tex=%08lX order=%06lX tev=%06lX/%06lX blend=%06lX depth=%06lX",
                     ++b->overlay_samples,left,bottom,right,top,map,(unsigned long)((bp[base+0x14]&0x1fffffu)<<5),
                     (unsigned long)bp[0x28],(unsigned long)bp[0xc0],(unsigned long)bp[0xc1],
                     (unsigned long)bp[0x41],(unsigned long)bp[0x40]);
            mkdd_boot_log(line);
        }
    }
    if (b->isolated_capture_count && b->count==4 && b->fifo->xf_registers[0x26]) {
        unsigned stages=((b->fifo->bp[0]>>10)&15u)+1u;
        for (unsigned stage=0;stage<stages;stage++) {
            unsigned order=b->fifo->bp[0x28+stage/2]>>(12*(stage&1u));
            if (!(order&64u)) continue;
            unsigned map=order&7u;
            unsigned base=map<4?0x80+map:0xa0+map-4;
            unsigned address=(b->fifo->bp[base+0x14]&0x1fffffu)<<5;
            unsigned index=0;
            while (index<b->isolated_capture_count && b->isolated_capture_addresses[index]!=address) ++index;
            if (index==b->isolated_capture_count) continue;
            if (++b->bypassed_depth_draws<=4) {
                char line[120];
                snprintf(line,sizeof line,"GX capture isolation: bypassed TEV stage %u map %u destination %08lX vertices %lu",
                         stage,map,(unsigned long)address,(unsigned long)b->count);
                mkdd_boot_log(line);
            }
            return 1;
        }
    }
    if (!mkdd_pica_frame_prepare(b->renderer)) return 1;
    /* Keep intersecting and near-plane geometry. Only discard whole
       perspective triangle streams outside the same horizontal/vertical plane. */
    mkdd_bind_xf(b->renderer,b->fifo,b->palette_starts);
    if(b->palette_starts)mkdd_live_uv(b->renderer,b->live_uv?b->texture_matrix:NULL);
    if (!b->gpu_xf && b->fifo->xf_registers[0x26]==0 && (b->primitive&0xf8u)<=0xa0u &&
        mkdd_pica_draw_is_outside(b->renderer,b->vertices,b->count)) return 1;
    static unsigned draws;
    static u64 last_sample;
    static unsigned ui_samples;
    unsigned sequence=++draws;
    bool ui=b->verbose_trace && b->fifo->xf_registers[0x26]!=0 && ui_samples<48;
    if (ui) ++ui_samples;
    /* Diagnostics need periodic samples, not a kernel tick on every draw. */
    u64 now=b->verbose_trace && (ui || sequence<=12 || (sequence&255u)==0)
        ? svcGetSystemTick() : last_sample;
    if (b->verbose_trace && (ui || sequence<=12 || now-last_sample>=SYSCLOCK_ARM11)) {
        const MkddGxFifo *f=b->fifo;
        const MkddClipVertex *v=b->vertices;
        char line[250];
        last_sample=now;
        snprintf(line,sizeof line,"GX draw %u: prim=%02x n=%u vcd=%08lx/%08lx vat=%08lx texgen=%08lx order=%08lx tev=%06lx/%06lx matrix=%08lx projection=%lu",
            sequence,b->primitive,(unsigned)b->count,(unsigned long)f->cp[0x50],
            (unsigned long)f->cp[0x60],(unsigned long)f->cp[0x70+b->vat],
            (unsigned long)f->xf_registers[0x40],(unsigned long)f->bp[0x28],
            (unsigned long)f->bp[0xc0],(unsigned long)f->bp[0xc1],
            (unsigned long)f->xf_registers[0x18],(unsigned long)f->xf_registers[0x26]);
        mkdd_boot_log(line);
        if (ui) {
            unsigned map=b->texture_map;
            unsigned base=map<4?0x80+map:0xa0+map-4;
            snprintf(line,sizeof line,"GX UI %u: map=%u textured=%d image=%06lx genmode=%06lx order1=%06lx tev1=%06lx/%06lx color0=%06lx/%06lx",
                ui_samples,map,b->textured,(unsigned long)f->bp[base+8],
                (unsigned long)f->bp[0],(unsigned long)f->bp[0x29],
                (unsigned long)f->bp[0xc2],(unsigned long)f->bp[0xc3],
                (unsigned long)f->bp[0xe0],(unsigned long)f->bp[0xe1]);
            mkdd_boot_log(line);
        }
        for (unsigned i=0;i<3 && i<b->count;i++) {
            snprintf(line,sizeof line,"GX vertex %u: clip=(%.3g,%.3g,%.3g,%.3g) uv=(%.3g,%.3g) rgba=(%.3g,%.3g,%.3g,%.3g)",
                i,v[i].x,v[i].y,v[i].z,v[i].w,v[i].u,v[i].v,v[i].r,v[i].g,v[i].b,v[i].a);
            mkdd_boot_log(line);
        }
    }
    MkddPicaRasterState raster={b->fifo->bp[0x40],b->fifo->bp[0x41],b->fifo->bp[0xf3],b->fifo->bp[0x43]};
    /* The PAL EFB clear quad uses an orthographic projection, four vertices,
       direct positions and ALWAYS depth comparison. The PICA render target
       was already cleared to far depth at FrameBegin; writing the quad's
       translated near depth occludes subsequent world geometry. Preserve
       its color write and suppress only that redundant depth write. */
    if(b->primitive==0x80 && b->count==4 && b->fifo->xf_registers[0x26]==1 &&
       raster.zmode==0x1f && (raster.blend&~4u)==0x5018 &&
       b->fifo->cp[0x50]==0x200 && b->fifo->cp[0x60]==1 &&
       (b->fifo->bp[0x28]&0xfffu)==0x3c0&&b->fifo->bp[0x43]==1&&b->fifo->bp[0xf3]==0x7f0000){
        if(mkdd_clear_quad_mode==1){
            ++mkdd_clear_quad_depth_fixes;
            raster.zmode=0x0f;
        }
    }
    mkdd_pica_apply_gx_raster_state(b->renderer,&raster);
    const uint32_t *bp=b->fifo->bp;
    if (b->course_capture_seen && !b->fifo->xf_registers[0x26] && !b->textured &&
        b->untextured_course_samples<12 && (b->draw_sequence&63u)==0) {
        char line[144];
        ++b->untextured_course_samples;
        snprintf(line,sizeof line,"GX course untextured: order=%06lX tev=%06lX/%06lX descriptor=%08lX vertices=%lu",
                 (unsigned long)bp[0x28],(unsigned long)bp[0xc0],(unsigned long)bp[0xc1],
                 (unsigned long)b->fifo->cp[0x60],(unsigned long)b->count);
        mkdd_boot_log(line);
    }
    /* A stage that outputs C0/A0 directly does not sample its bound
       texture. The PAL startup background uses this material. */
    bool constant_color=((bp[0]>>10)&15u)==0 &&
        bp[0xc0]==0x08fff2u && bp[0xc1]==0x08ff90u;
    /* Some course/lap surfaces reach the bridge as untextured GX draws.
       When the TEV constant color is pure black this manifests as black
       patches. Keep debug/overlay constant draws, but avoid replacing a
       solid black untextured course surface with an opaque black overlay. */
    static int no_black_fix=-1;
    if (no_black_fix<0) {
        FILE *f=fopen("sdmc:/3ds/mkdd/config/no-black-const-fix.debug","rb");
        no_black_fix=f?1:0; if(f) fclose(f);
    }
    bool likely_course_surface=!b->fifo->xf_registers[0x26] && !b->textured &&
        b->course_capture_seen;
    uint32_t const_color=tev_rgba(b->fifo,0xe2);
    if (constant_color) {
        bool black=(const_color&0x00ffffffu)==0 && ((const_color>>24)&255u)>=240u;
        if (!no_black_fix && likely_course_surface && black) {
            /* Heuristic: avoid painting opaque black over course surfaces when
               TEV constant resolves to solid black (seen as black patches).
               Disable with config/no-black-const-fix.debug for diagnosis. */
            constant_color=false;
        } else {
            for (unsigned i=0;i<4;i++) white[i]=((const_color>>(8*i))&255u)/255.0f;
        }
    }
    /* The dialog font interpolates two register colors with the glyph
       intensity and alpha, then multiplies by the vertex tint. */
    bool constant_alpha=bp[0xc1]==0x08ffa0u;
    bool font=((bp[0]>>10)&15u)==1 &&
        bp[0xc0]==0x08248fu && (bp[0xc1]==0x082a70u || constant_alpha) &&
        bp[0xc2]==0x08fa0fu && bp[0xc3]==0x08f470u;
    mkdd_pica_set_font_colors(b->renderer,font,constant_alpha,const_color,
                             tev_rgba(b->fifo,0xe4));
    if(b->resident && constant_color)
        memcpy(b->vertices,b->resident,b->count*sizeof(*b->vertices));
    MkddClipVertex *vertices=b->resident && !constant_color?b->resident:b->vertices;
    size_t count=b->count;
    MkddClipVertex quad_triangles[42];
    bool short_strip=b->primitive==0x98u && count>=3 && count<=16;
    bool single_quad=b->primitive==0x80 && count==4;
    if (single_quad) {
        /* Match the winding and diagonal of the multi-quad path. Triangle
           lists can share a submission with adjacent draws using this state. */
        quad_triangles[0]=vertices[0];
        quad_triangles[1]=vertices[1];
        quad_triangles[2]=vertices[2];
        quad_triangles[3]=vertices[0];
        quad_triangles[4]=vertices[2];
        quad_triangles[5]=vertices[3];
        vertices=quad_triangles;
        count=6;
    } else if (short_strip && count>3) {
        for (size_t i=0;i<count-2;i++) {
            quad_triangles[i*3]=vertices[i+(i&1u)];
            quad_triangles[i*3+1]=vertices[i+1u-(i&1u)];
            quad_triangles[i*3+2]=vertices[i+2];
        }
        vertices=quad_triangles;
        count=(count-2)*3;
    } else if (b->primitive==0x80) {
        count=b->count/4*6;
        if (count>b->quad_capacity) {
            MkddClipVertex *grown=realloc(b->quad_triangles,count*sizeof(*grown));
            if (!grown) return 0;
            b->quad_triangles=grown;
            b->quad_capacity=count;
        }
        MkddClipVertex *triangles=b->quad_triangles;
        for (size_t src=0,dst=0;src<b->count;src+=4,dst+=6) {
            triangles[dst]=b->vertices[src];triangles[dst+1]=b->vertices[src+1];triangles[dst+2]=b->vertices[src+2];
            triangles[dst+3]=b->vertices[src];triangles[dst+4]=b->vertices[src+2];triangles[dst+5]=b->vertices[src+3];
        }
        vertices=triangles;
    } else if (b->primitive==0xa8 || b->primitive==0xb0 || b->primitive==0xb8) {
        vertices=expand_lines_points(b->vertices,b->count,b->primitive,&count);
        if (!vertices || !count) { free(vertices);return 1; }
    }
    uint8_t primitive=(short_strip || b->primitive==0x80 || b->primitive==0xa8 || b->primitive==0xb0 || b->primitive==0xb8)
        ?0x90:b->primitive;
    int ok;
    if (constant_color) {
        for (size_t i=0;i<count;i++) {
            vertices[i].r=vertices[i].g=vertices[i].b=vertices[i].a=1.0f;
        }
        ok=mkdd_pica_draw_clip(b->renderer,primitive,vertices,count,white);
    } else if (b->textured) {
        extern bool mkdd_movie_draw(MkddPicaFrames *,const MkddGxFifo *,uint8_t,const MkddClipVertex *,unsigned);
        if((b->fifo->bp[0x88]&0xffffff)==((1u<<20)|(447u<<10)|607u) &&
           mkdd_movie_draw(b->renderer,b->fifo,primitive,vertices,count)) {ok=1;goto draw_done;}
        unsigned w,h,ws=0,wt=0,mag=0,min=0;
        /* Sample instead of issuing three kernel calls for every texture. */
        static uint32_t sample_sequence;
        bool timed=mkdd_detailed_race_profiling && (++sample_sequence&31u)==0;
        u64 begin=timed?svcGetSystemTick():0;
        unsigned map=b->texture_map;
        unsigned base=map<4?0x80+map:0xa0+map-4;
        uint32_t image=b->fifo->bp[base+8], address=b->fifo->bp[base+0x14];
        unsigned width=(image&1023u)+1,height=((image>>10)&1023u)+1;
        MkddGxDecodeCache *cache=&b->decode_cache;
        uint8_t **pixels=&b->texture_scratch;
        size_t *capacity=&b->texture_scratch_capacity;
        /* Reserve separate entries for larger menu and course textures,
           so they cannot evict the small font and sprite pages. */
        unsigned format=(image>>20)&15u;
        mkdd_gx_texture_sampler_from_state(b->fifo,map,&ws,&wt,&mag,&min);
        unsigned source_size=0,source_address=(address&0x1fffffu)<<5;
        const uint8_t *source=NULL;
        /* I4 and IA4 menu pages can outlive their CPU decode slots.
           Key by format too, and compare every source byte before reuse. */
        if ((format==14 || format==0 || format==2 || (format>=3 && format<=6) || (format==1 && width*height!=524288u)) && mkdd_cmpr_gpu_reuse && !b->verbose_trace) {
            source_size=mkdd_gx_texture_size(format,width,height);
            if (source_size && source_size<=131072)
                source=mkdd_gcn_memory_resolve(b->memory,source_address,source_size);
            source_address|=format<<26;
            unsigned sampler=ws|(wt<<2)|(mag<<4)|(min<<5);
            if (source && mkdd_pica_draw_cached_cmpr(b->renderer,primitive,vertices,count,
                    source,source_size,source_address,width,height,sampler)) {
                ++mkdd_cmpr_gpu_hits;
                __atomic_add_fetch(&g_mkdd_textured_calls,1,__ATOMIC_RELAXED);
                ok=1;
                goto draw_done;
            }
        }
        if (width*height<=65536u && format!=10) {
            /* Adjacent font pages can hash to the same slot. Keep all
               frequently used pages resident even when addresses collide. */
            unsigned first=width*height<=16384u?0:48;
            unsigned limit=first?51:48;
            unsigned group=first!=0;
            unsigned recent=b->recent_texture_slot[group];
            unsigned slot=first;
            if (recent>=first && recent<limit &&
                b->texture_cache[recent].last_use &&
                b->texture_cache[recent].address==address &&
                b->texture_cache[recent].image==image) {
                slot=recent;
            } else for (unsigned i=first;i<limit;i++) {
                if (b->texture_cache[i].last_use &&
                    b->texture_cache[i].address==address &&
                    b->texture_cache[i].image==image) {
                    slot=i;
                    break;
                }
                if (b->texture_cache[i].last_use<b->texture_cache[slot].last_use)
                    slot=i;
            }
            b->recent_texture_slot[group]=slot;
            b->texture_cache[slot].address=address;
            b->texture_cache[slot].image=image;
            b->texture_cache[slot].last_use=++b->texture_use;
            cache=&b->texture_cache[slot].cache;
            pixels=&b->texture_cache[slot].pixels;
            capacity=&b->texture_cache[slot].capacity;
        }
        bool reduced=b->low_detail && !font && bp[0x0] && !b->fifo->xf_registers[0x26] &&
                     format==1 && width*height==524288u && !(width&7u) && !(height&3u);
        uint8_t *rgba=reduced ? mkdd_gx_texture_decode_reduced_i8(b->fifo,map,&w,&h,pixels,capacity,cache)
                              : mkdd_gx_texture_decode_reuse(b->fifo,map,&w,&h,pixels,capacity,cache);
        /* Reclaim CPU copies only. GPU resources may still be in flight.
           Do not evict the current decode destination or its source key. */
        if (!rgba && width && height && width<=1024 && height<=1024) {
            size_t need=(size_t)width*height*(reduced?1u:4u);
            while (*capacity<need) {
                unsigned victim=51;
                for(unsigned j=0;j<51;++j) {
                    if (&b->texture_cache[j].pixels==pixels || !b->texture_cache[j].capacity) continue;
                    if(victim==51 || b->texture_cache[j].last_use<b->texture_cache[victim].last_use) victim=j;
                }
                if(victim==51) break;
                free(b->texture_cache[victim].cache.large_bytes);
                free(b->texture_cache[victim].pixels);
                memset(&b->texture_cache[victim],0,sizeof b->texture_cache[victim]);
                uint8_t *grown=realloc(*pixels,need);
                if(grown){ *pixels=grown; *capacity=need; break; }
            }
            if (*capacity>=need)
                rgba=reduced ? mkdd_gx_texture_decode_reduced_i8(b->fifo,map,&w,&h,pixels,capacity,cache)
                             : mkdd_gx_texture_decode_reuse(b->fifo,map,&w,&h,pixels,capacity,cache);
        }
        if (!rgba && pixels!=&b->texture_scratch && (size_t)width*height*4u<=b->texture_scratch_capacity) {
            /* The scratch buffer and shared decode cache always travel
               together. Reuse that cache here too: decoding with NULL used
               to invalidate it and decode the same fallback texture again
               on every draw when the dedicated allocation could not grow. */
            cache=&b->decode_cache;
            rgba=mkdd_gx_texture_decode_reuse(b->fifo,map,&w,&h,&b->texture_scratch,
                                             &b->texture_scratch_capacity,cache);
        }

        u64 decoded_at=timed?svcGetSystemTick():0;
        if (timed && decoded_at-begin>268000u) {
            static unsigned slow_texture_samples;
            if (slow_texture_samples++<32) {
                char line[150];
                snprintf(line,sizeof line,"Slow texture: fmt=%u size=%ux%u address=%08lX time_us=%lu",
                         format,width,height,(unsigned long)(address<<5),
                         (unsigned long)((decoded_at-begin)/268u));
                mkdd_boot_log(line);
            }
        }
        bool decoded=rgba!=NULL;
        uint64_t revision=cache && cache->size ? cache->revision : 0;
        ok=decoded && mkdd_pica_draw_textured(b->renderer,primitive,vertices,count,rgba,w,h,ws,wt,mag,min,revision,reduced);
        if (ok && source && revision)
            mkdd_pica_remember_cmpr(b->renderer,source,source_size,source_address,revision);
        if (b->verbose_trace && b->course_capture_seen && !b->fifo->xf_registers[0x26] && count>=3 && b->road_samples<24) {
            unsigned sample=++b->road_samples;
            char line[270];
            snprintf(line,sizeof line,"GX course material %u: map=%u coord=%u source=%u tex=%08lX image=%06lX order=%06lX tev=%06lX/%06lX wrap=%u/%u uv=(%.3f,%.3f)/(%.3f,%.3f)/(%.3f,%.3f) decoded=%d submitted=%d",
                     sample,map,b->texture_coord,b->texture_source,(unsigned long)((address&0x1fffffu)<<5),
                     (unsigned long)image,(unsigned long)bp[0x28],(unsigned long)bp[0xc0],(unsigned long)bp[0xc1],ws,wt,
                     vertices[0].u,vertices[0].v,vertices[1].u,vertices[1].v,vertices[2].u,vertices[2].v,decoded,ok);
            mkdd_boot_log(line);
            unsigned stages=((bp[0]>>10)&15u)+1u;
            for (unsigned stage=0;stage<stages;stage++) {
                uint32_t order=bp[0x28+stage/2]>>((stage&1u)*12u);
                unsigned stage_map=order&7u,stage_coord=(order>>3)&7u;
                unsigned stage_base=stage_map<4?0x80+stage_map:0xa0+stage_map-4;
                snprintf(line,sizeof line,
                    "GX course stage %u.%u: enabled=%u map=%u coord=%u address=%08lX image=%06lX color=%06lX alpha=%06lX",
                    sample,stage,(order>>6)&1u,stage_map,stage_coord,
                    (unsigned long)((bp[stage_base+0x14]&0x1fffffu)<<5),
                    (unsigned long)bp[stage_base+8],
                    (unsigned long)bp[0xc0+2*stage],(unsigned long)bp[0xc1+2*stage]);
                mkdd_boot_log(line);
            }
        }
        if (timed) {
            __atomic_add_fetch(&g_mkdd_decode_us,(uint32_t)((decoded_at-begin)/268),__ATOMIC_RELAXED);
            __atomic_add_fetch(&g_mkdd_upload_us,(uint32_t)((svcGetSystemTick()-decoded_at)/268),__ATOMIC_RELAXED);
            __atomic_add_fetch(&g_mkdd_texture_timed,1,__ATOMIC_RELAXED);
        }
        __atomic_add_fetch(&g_mkdd_textured_calls,1,__ATOMIC_RELAXED);
        if (!ok) {
            /* Preserve valid guest execution when the GX texture format or
               renderer state is unsupported; the geometry still helps make
               the scene visible while texture support is completed. */
            unsigned number=__atomic_add_fetch(&g_mkdd_texture_fallbacks,1,__ATOMIC_RELAXED);
            if (number<=8) {
                unsigned map=b->texture_map;
                unsigned base=map<4?0x80+map:0xa0+map-4;
                uint32_t image=b->fifo->bp[base+8];
                uint32_t address=(b->fifo->bp[base+0x14]&0x1fffffu)<<5;
                char line[160];
                snprintf(line,sizeof line,"GX texture fallback %u: stage=%s fmt=%u size=%ux%u address=%08lX vertices=%u",
                    number,decoded?"upload or draw":"lookup or decode",
                    (unsigned)((image>>20)&15u),(unsigned)((image&1023u)+1),
                    (unsigned)(((image>>10)&1023u)+1),(unsigned long)address,(unsigned)count);
                mkdd_boot_log(line);
            }
            ok=mkdd_pica_draw_clip(b->renderer,primitive,vertices,count,white);
        }
    } else ok=mkdd_pica_draw_clip(b->renderer,primitive,vertices,count,white);
draw_done:
    if (vertices!=b->resident && vertices!=b->vertices && vertices!=b->quad_triangles && vertices!=quad_triangles) free(vertices);
    if (!ok) __atomic_add_fetch(&g_mkdd_unsupported_draws,1,__ATOMIC_RELAXED);
    /* A missing PICA feature is a dropped draw, not a malformed GX command.
       Never turn a visual limitation into a guest CPU abort. */
    return 1;
}
static int end(void *opaque) {
    MkddGxPicaBridge *stats=opaque;
    if (stats->eligible>=4096) {
        __atomic_add_fetch(&mkdd_cross_hits,stats->cross_hits,__ATOMIC_RELAXED);
        __atomic_add_fetch(&mkdd_cache_eligible,stats->eligible,__ATOMIC_RELAXED);
        stats->eligible=stats->cross_hits=0;
    }
    MkddGxPicaBridge *b=opaque;
    if (b->discard_draw) return 1;
    u64 start=b->draw_sample_start;
    if (!start) return submit_draw(opaque);
    u64 decoded=svcGetSystemTick();
    int result=submit_draw(opaque);
    u64 submitted=svcGetSystemTick();
    __atomic_add_fetch(&g_mkdd_vertex_sample_us,(uint32_t)((decoded-start)/268u),__ATOMIC_RELAXED);
    __atomic_add_fetch(&g_mkdd_submit_sample_us,(uint32_t)((submitted-decoded)/268u),__ATOMIC_RELAXED);
    __atomic_add_fetch(&g_mkdd_draw_samples,1,__ATOMIC_RELAXED);
    return result;
}
#ifdef __3DS__
#include "mkdd_packet.h"
uint32_t mkdd_packet_stats[5];
/* For rigid scenery, item boxes and other world objects. Never evaluate
   UI, mixed matrix meshes or a stale model-view transform. */
/* Generate the distant version of repeated rigid GX item/prop packets
   only at admission. Snap XYZ to a common grid but keep UVs and colors. */
static void cache_distance_mesh(MkddRuns *cache,MkddRun *run,MkddClipVertex *arena) {
    unsigned n=run->key.count;
    if(n<48 || n>1536 || !run->palette || (run->palette&(run->palette-1)) ||
        n>MKDD_RUN_VERTICES-cache->vertices)return;
    const MkddClipVertex *src=arena+run->first_vertex;
    MkddClipVertex *out=arena+cache->vertices;
    unsigned short grid[512]={0};
    unsigned total=0;
    for(unsigned i=0;i<n;i+=3){
        unsigned ids[3];
        for(unsigned j=0;j<3;j++){
            const MkddClipVertex *v=src+i+j;
            float p[3]={v->x,v->y,v->z};
            unsigned cell=0;
            for(unsigned a=0;a<3;a++){
                float span=run->bounds.hi[a]-run->bounds.lo[a];
                float t=span>0?7.999f*(p[a]-run->bounds.lo[a])/span:0;
                cell=8*cell+(t>=0 && t<8?(unsigned)t:0);
            }
            if(!grid[cell])grid[cell]=i+j+1;
            ids[j]=grid[cell]-1;
        }
        if(ids[0]==ids[1] || ids[1]==ids[2] || ids[2]==ids[0])continue;
        for(unsigned j=0;j<3;j++) {
            const MkddClipVertex *v=src+ids[j];
            out[total]=src[i+j];out[total].x=v->x;out[total].y=v->y;out[total].z=v->z;
            ++total;
        }
    }
    if(total<n/4 || total*10>9*n)return;
    run->low_first=cache->vertices;run->low_count=total;cache->vertices+=total;
    GSPGPU_FlushDataCache(out,total*sizeof(*out));
}
static bool skip_world_list(MkddGxPicaBridge *b,const MkddRun *run,const MkddGxFifo *f,MkddClipVertex *arena) {
    if(!run->palette || (run->palette&(run->palette-1)))return false;
    float view[12],proj[6];
    memcpy(view,f->xf_memory+4*__builtin_ctzll(run->palette),sizeof view);
    memcpy(proj,f->xf_registers+0x20,sizeof proj);
    float pixels=mkdd_extent_pixels(&run->bounds,view,proj);
    if(pixels>=1.f){
        if(pixels<(mkdd_native_kart_scope?46.f:32.f) && run->low_count){
            b->resident=arena+run->low_first;
            b->used=b->count=run->low_count;
            __atomic_fetch_add(&mkdd_packet_stats[4],1,__ATOMIC_RELAXED);
        }
        return false;
    }
    __atomic_fetch_add(&mkdd_packet_stats[3],1,__ATOMIC_RELAXED);
    return true;
}
/* The raw list, all referenced vertex arrays, and baked texture matrices
   are validated on reuse. XF position matrices remain live on PICA. */
static int native_list(void *opaque,const uint8_t *data,size_t size) {
    MkddGxPicaBridge *b=opaque;
    MkddGxFifo *f=b->fifo;
    /* Geometry lists sometimes start with alignment NOPs. Skip these
       before decoding VAT, but leave non-geometry lists to the FIFO. */
    while(size && !*data){++data;--size;}
    if(!size || *data<0x80 || size>32768 || f->xf_registers[0x26] ||
       b->verbose_trace || !b->memory->ram || !mkdd_can_xf(b->renderer))return 0;
    unsigned vat=data[0]&7;
    unsigned stride=f->draw_stride[vat];
    if(!stride)stride=mkdd_gx_vertex_size(f,vat);
    unsigned count=mkdd_list_size(data,size,vat,stride);
    if(count<12)return 0;
    int mode=begin(b,f,0x90,vat,count,stride);
    if(mode==2)return 1;
    if(mode!=1 || !b->gpu_xf)return 0;
    unsigned coord=b->texture_coord,gen=0;
    MkddClipVertex *arena=mkdd_run_arena(b->renderer,&gen);
    if(arena && !b->runs)b->runs=calloc(1,sizeof *b->runs);
    MkddRuns *cache=arena?b->runs:NULL;
    if(b->textured && (f->cp[0x50]&(2u<<coord)))cache=NULL;
    MkddRunKey key={0};
    if(cache) {
        if(gen!=b->arena_generation) {
            memset(cache->head,0,sizeof cache->head);
            cache->count=cache->vertices=cache->bytes=0;
            b->arena_generation=gen;
        }
        key.desc[0]=f->cp[0x50];key.desc[1]=f->cp[0x60];
        key.desc[2]=f->cp[0x70+vat];key.desc[3]=f->cp[0x80+vat];key.desc[4]=f->cp[0x90+vat];
        key.coord=coord;key.textured=b->textured;key.stride=stride;key.count=count;
        key.list_bytes=size;key.texgen=f->xf_registers[0x40+coord];
        key.matrix[0]=(key.desc[0]&1)?0:f->xf_registers[0x18]&63;
        if(b->textured) {
            unsigned tex=coord<4?(f->xf_registers[0x18]>>(6+6*coord))&63:
                                  (f->xf_registers[0x19]>>(6*(coord-4)))&63;
            key.matrix[1]=b->live_uv?60:tex;
            if(!b->live_uv && tex!=60 && !(key.texgen&0x70))memcpy(key.uv_matrix,f->xf_memory+4*tex,sizeof key.uv_matrix);
        }
        for(unsigned i=0;i<3;i++){
            unsigned a=i==0?0:i==1?2:4+b->texture_source;
            key.arrays[2*i]=f->cp[0xa0+a];key.arrays[2*i+1]=f->cp[0xb0+a];
        }
        const MkddRun *hit=mkdd_run_find(cache,&key,data,b->memory->ram);
        if(hit) {
            b->used=count;b->palette_starts=hit->palette;
            b->resident=arena+hit->first_vertex;
            if(skip_world_list(b,hit,f,arena))return 1;
            __atomic_fetch_add(&mkdd_packet_stats[1],1,__ATOMIC_RELAXED);
            __atomic_fetch_add(&mkdd_packet_stats[2],b->count,__ATOMIC_RELAXED);
            return end(b);
        }
        if(cache->count==MKDD_RUN_LIMIT || count>MKDD_RUN_VERTICES-cache->vertices ||
           size>MKDD_RUN_BYTES-cache->bytes)cache=NULL;
    }
    __atomic_fetch_add(&mkdd_packet_stats[0],1,__ATOMIC_RELAXED);
    memset(b->spans,0,sizeof b->spans);b->recording=cache!=NULL;
    const uint8_t *p=data,*limit=data+size;
    while(p<limit) {
        if(!*p){++p;continue;}
        unsigned mode=*p&248,n=((unsigned)p[1]<<8)|p[2];
        p+=3;
        unsigned first=b->used;
        for(unsigned i=0;i<n;i++,p+=stride)if(!vertex(b,p,stride)){
            b->recording=false;return 0;
        }
        if(mode!=0x90) {
            unsigned expanded=mode==0x80?n/4*6:(n-2)*3;
            /* Expand backwards. The first triangle is always 0,1,2. */
            for(unsigned j=expanded;j-->3;)b->vertices[first+j]=b->vertices[first+mkdd_list_index(mode,j)];
            b->used=first+expanded;
        }
    }
    b->recording=false;
    if(cache) {
        MkddRun *saved=mkdd_run_save(cache,&key,data,b->memory->ram,b->spans,b->palette_starts);
        if(saved) {
            if(saved->palette && !(saved->palette&(saved->palette-1))) {
                for(unsigned i=0;i<count;i++){
                    const MkddClipVertex *v=b->vertices+i;
                    mkdd_extend(&saved->bounds,v->x,v->y,v->z,i==0);
                }
            }
            b->resident=arena+saved->first_vertex;
            memcpy(b->resident,b->vertices,count*sizeof(*arena));
            GSPGPU_FlushDataCache(b->resident,count*sizeof(*arena));
            cache_distance_mesh(cache,saved,arena);
        }
    }
    return end(b);
}
#endif
MkddGxPicaBridge *mkdd_gx_pica_attach(MkddGxFifo *fifo,mkdd_gcn_memory *memory,MkddPicaFrames *renderer) {
    if (!fifo || !memory || !renderer || fifo->draw.begin || fifo->draw.vertex || fifo->draw.end || fifo->pending_size || fifo->vertices_remaining) return NULL;
    MkddGxPicaBridge *b=calloc(1,sizeof(*b)); if (!b) return NULL;
    FILE *trace=fopen("sdmc:/3ds/mkdd/config/trace-gx.debug","rb");
    if (trace) {
        fclose(trace);
        b->verbose_trace=true;
        mkdd_native_course_trace_enabled=1;
    }
    /* Use the converted Luigi mesh when available. Course ID gating and the
       native loader retain the original path for other or missing assets. */
    FILE *disable_native=fopen("sdmc:/3ds/mkdd/config/disable-native-luigi.debug","rb");
    if (disable_native) fclose(disable_native);
    else {
        b->native_luigi=true;
        mkdd_native_course_enable=1;
        mkdd_native_course_trace_enabled=1;
        mkdd_boot_log("Native course path enabled; original fallback available");
    }
    FILE *peach=fopen("sdmc:/3ds/mkdd/config/native-peach.debug","rb");
    if (peach) { fclose(peach); mkdd_native_peach_enabled=1; }
    /* Keep a per-install rollback to Luigi-only and the global GX override. */
    FILE *legacy=fopen("sdmc:/3ds/mkdd/config/luigi-only.debug","rb");
    mkdd_native_all_courses_enabled=b->native_luigi && !legacy;
    if (legacy) fclose(legacy);
    if (mkdd_native_all_courses_enabled)
        mkdd_boot_log("v44032 native course dispatch: all converted courses");
    FILE *detail=fopen("sdmc:/3ds/mkdd/config/low-detail.debug","rb");
    b->low_detail=true;
    FILE *full_detail=fopen("sdmc:/3ds/mkdd/config/full-detail.debug","rb");
    if (full_detail) { b->low_detail=false; fclose(full_detail); }
    FILE *flat=fopen("sdmc:/3ds/mkdd/config/flat-course.debug","rb");
    if (flat) {
        fclose(flat);
        b->flat_course=true;
        mkdd_boot_log("Flat course texture bypass enabled");
    }
    if (detail) fclose(detail);
    if (b->low_detail) {
        mkdd_boot_log("Low detail: texture reduction enabled");
    }
    /* Reserve space for common course textures before guest workers and
       persistent caches consume the remaining application heap. */
    extern int64_t mkdd_available_launch_memory;
    bool compact=mkdd_available_launch_memory>0 && mkdd_available_launch_memory<64ll*1024*1024;
    size_t scratch_bytes=compact?64u*1024u:2u*1024u*1024u;
    b->texture_scratch=malloc(scratch_bytes);
    if (b->texture_scratch) b->texture_scratch_capacity=scratch_bytes;
    if (b->texture_scratch) {
        size_t source_bytes=compact?16384u:512u*1024u;
        b->decode_cache.large_bytes=malloc(source_bytes);
        if (b->decode_cache.large_bytes) b->decode_cache.large_capacity=source_bytes;
    }
    b->fifo=fifo;b->memory=memory;b->renderer=renderer;
    const MkddGxDrawCallbacks callbacks={begin,vertex,end}; mkdd_gx_set_draw_callbacks(fifo,&callbacks,b);
#ifdef __3DS__
    fifo->native_list=native_list;
#endif
    fifo->run_vertices=run_vertices;return b;
}
void mkdd_gx_pica_detach(MkddGxPicaBridge *b) {
    if (!b) return;
    if (b->fifo->draw_opaque==b) mkdd_gx_set_draw_callbacks(b->fifo,NULL,NULL);
    free(b->texture_scratch);
    free(b->quad_triangles);
    free(b->decode_cache.large_bytes);
    for (unsigned i=0;i<51;i++) {
        free(b->texture_cache[i].cache.large_bytes);
        free(b->texture_cache[i].pixels);
    }
    free(b->runs);free(b->vertices);free(b);
}
void mkdd_gx_pica_mark_skipped_depth(MkddGxPicaBridge *b,uint32_t destination) {
    if (!b || !destination) return;
    for (unsigned i=0;i<b->isolated_capture_count;i++)
        if (b->isolated_capture_addresses[i]==destination) return;
    if (b->isolated_capture_count<8)
        b->isolated_capture_addresses[b->isolated_capture_count++]=destination;
}
void mkdd_gx_pica_note_course_capture(MkddGxPicaBridge *b) {
    if (b) b->course_capture_seen=true;
}
