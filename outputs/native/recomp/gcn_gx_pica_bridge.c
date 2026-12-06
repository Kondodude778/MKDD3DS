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

struct MkddGxPicaBridge {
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
    } texture_cache[10];
    uint64_t texture_use;
    unsigned texture_map,texture_coord,texture_source;
    float projection[6];
    float position_matrix[12];
    unsigned position_matrix_index;
    float texture_matrix[12];
    unsigned texture_matrix_index;
    uint32_t isolated_capture_addresses[8];
    unsigned isolated_capture_count;
    unsigned bypassed_depth_draws;
    unsigned road_samples;
    unsigned overlay_samples;
    bool course_capture_seen;
    bool verbose_trace;
    bool low_detail;
    unsigned draw_sequence;
    u64 draw_sample_start;
    MkddClipVertex *vertices; size_t count, used,capacity; unsigned vat; uint8_t primitive;int textured;
};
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
    unsigned desc=(f->cp[0x50]>>9)&3, fmt=(f->cp[0x70+vat]>>1)&7;
    if ((primitive!=0x80 && primitive!=0x90 && primitive!=0x98 && primitive!=0xa0 &&
         primitive!=0xa8 && primitive!=0xb0 && primitive!=0xb8) || !desc || fmt>4 ||
        (primitive==0x80 && count%4) || (primitive==0xa8 && count%2)) return 0;
    if (count>b->capacity) {
        MkddClipVertex *vertices=realloc(b->vertices,(size_t)count*sizeof(*vertices));
        if (!vertices) return 0;
        b->vertices=vertices;b->capacity=count;
    }
    b->count=count; b->used=0; b->vat=vat; b->primitive=primitive;
    b->draw_sample_start=(++b->draw_sequence&255u)==0 ? svcGetSystemTick() : 0;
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
    return 1;
}
static int vertex(void *opaque,const uint8_t *data,size_t length) {
    MkddGxPicaBridge *b=opaque; const MkddGxFifo *f=b->fifo;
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
        uint64_t address=(uint64_t)(f->cp[0xa0]&0x03ffffff)+(uint64_t)index*(f->cp[0xb0]&255);
        if (address>UINT32_MAX || !(p=mkdd_gcn_memory_resolve(b->memory,(uint32_t)address,bytes))) return 0;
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
                uint64_t address=(uint64_t)(f->cp[0xa2]&0x03ffffff)+(uint64_t)index*(f->cp[0xb2]&255);
                if (address>UINT32_MAX || !(color0=mkdd_gcn_memory_resolve(b->memory,(uint32_t)address,colors[cf]))) return 0;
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
    if (matrix!=b->position_matrix_index) {
        for (unsigned i=0;i<12;i++) b->position_matrix[i]=bits_float(f->xf_memory[base+i]);
        b->position_matrix_index=matrix;
    }
    for (unsigned row=0;row<3;row++) {
        const float *m=b->position_matrix+row*4;
        view[row]=((m[0]*v[0]+m[1]*v[1])+m[2]*v[2])+m[3];
    }
    MkddClipVertex *out=&b->vertices[b->used++];
    float rgba[4];decode_color(color0,color0_fmt,rgba);
    out->r=rgba[0];out->g=rgba[1];out->b=rgba[2];out->a=rgba[3];
    if (f->xf_registers[0x26]) {
        out->x=proj[0]*view[0]+proj[1]; out->y=proj[2]*view[1]+proj[3]; out->w=1;
    } else {
        out->x=proj[0]*view[0]+proj[1]*view[2]; out->y=proj[2]*view[1]+proj[3]*view[2]; out->w=-view[2];
    }
    out->z=proj[4]*view[2]+proj[5];
    out->u=out->v=0;
    if (b->textured) {
        unsigned td=f->cp[0x60]&3,tf=(a>>22)&7,tn=((a>>21)&1)?2:1,ts=(a>>25)&31;
        if (b->texture_source!=0) {
            uint32_t vat_b=f->cp[0x80+b->vat];
            uint32_t vat_c=f->cp[0x90+b->vat];
            unsigned counts[]={tn,1+(vat_b&1),1+((vat_b>>9)&1),1+((vat_b>>18)&1),1+((vat_b>>27)&1),1+((vat_c>>5)&1),1+((vat_c>>14)&1),1+((vat_c>>23)&1)};
            unsigned types[]={tf,(vat_b>>1)&7,(vat_b>>10)&7,(vat_b>>19)&7,(vat_b>>28)&7,(vat_c>>6)&7,(vat_c>>15)&7,(vat_c>>24)&7};
            unsigned shifts[]={ts,(vat_b>>4)&31,(vat_b>>13)&31,(vat_b>>22)&31,vat_c&31,(vat_c>>9)&31,(vat_c>>18)&31,(vat_c>>27)&31};
            for (unsigned i=0;i<b->texture_source;i++) {
                unsigned descriptor=(f->cp[0x60]>>(2*i))&3;
                if (descriptor==1 && types[i]>4) return 0;
                offset+=descriptor==1 ? counts[i]*sizes[types[i]] : descriptor==2 ? 1 : descriptor==3 ? 2 : 0;
            }
            td=(f->cp[0x60]>>(2*b->texture_source))&3;
            tf=types[b->texture_source];
            tn=counts[b->texture_source];
            ts=shifts[b->texture_source];
        }
        if (tf>4 || offset>length) return 0;
        size_t tbytes=tn*sizes[tf];const uint8_t *t=data+offset;
        if (td==1) { if (tbytes>length-offset) return 0; }
        else {
            size_t index_bytes=td==2?1:2;if (index_bytes>length-offset) return 0;
            unsigned index=td==2?t[0]:((unsigned)t[0]<<8|t[1]);
            unsigned array=b->texture_source;
            uint64_t address=(uint64_t)(f->cp[0xa4+array]&0x03ffffff)+(uint64_t)index*(f->cp[0xb4+array]&255);
            if (address>UINT32_MAX || !(t=mkdd_gcn_memory_resolve(b->memory,(uint32_t)address,tbytes))) return 0;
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
        if (texgen_type!=0 || texmatrix==60u) {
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
    return isfinite(out->x)&&isfinite(out->y)&&isfinite(out->z)&&isfinite(out->w);
}
static uint32_t tev_rgba(const MkddGxFifo *fifo,unsigned reg) {
    uint32_t ra=fifo->tev_regular[reg-0xe0],bg=fifo->tev_regular[reg+1-0xe0];
    return (ra&255u)|((bg>>4)&0xff00u)|((bg&255u)<<16)|((ra<<12)&0xff000000u);
}
static int submit_draw(void *opaque) {
    MkddGxPicaBridge *b=opaque; float white[4]={1,1,1,1};
    if (!b->count) return 1;
    if (b->used!=b->count) return 0;
    /* A tiny perspective draw can cost a full texture decode and upload.
       Keep any geometry that crosses the near plane or covers visible area. */
    if (b->low_detail && !b->fifo->xf_registers[0x26] && b->count<=32 &&
        b->primitive>=0x80 && b->primitive<=0xa0) {
        float min_x=INFINITY,min_y=INFINITY,max_x=-INFINITY,max_y=-INFINITY;
        bool projectable=true;
        for (size_t i=0;i<b->count;i++) {
            const MkddClipVertex *v=&b->vertices[i];
            if (!(v->w>0.0f) || v->z < -v->w || v->z > 0.0f) { projectable=false;break; }
            float inv_w=1.0f/v->w;
            float x=v->x*inv_w,y=v->y*inv_w;
            min_x=fminf(min_x,x);max_x=fmaxf(max_x,x);
            min_y=fminf(min_y,y);max_y=fmaxf(max_y,y);
            if ((max_x-min_x)*200.0f>2.0f || (max_y-min_y)*120.0f>2.0f) {
                projectable=false;
                break;
            }
        }
        if (projectable) return 1;
    }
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
    if (b->fifo->xf_registers[0x26]==0 && (b->primitive&0xf8u)<=0xa0u &&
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
    mkdd_pica_apply_gx_raster_state(b->renderer,&raster);
    const uint32_t *bp=b->fifo->bp;
    /* A stage that outputs C0/A0 directly does not sample its bound
       texture. The PAL startup background uses this material. */
    bool constant_color=((bp[0]>>10)&15u)==0 &&
        bp[0xc0]==0x08fff2u && bp[0xc1]==0x08ff90u;
    if (constant_color) {
        uint32_t color=tev_rgba(b->fifo,0xe2);
        for (unsigned i=0;i<4;i++) white[i]=((color>>(8*i))&255u)/255.0f;
    }
    /* The dialog font interpolates two register colors with the glyph
       intensity and alpha, then multiplies by the vertex tint. */
    bool constant_alpha=bp[0xc1]==0x08ffa0u;
    bool font=((bp[0]>>10)&15u)==1 &&
        bp[0xc0]==0x08248fu && (bp[0xc1]==0x082a70u || constant_alpha) &&
        bp[0xc2]==0x08fa0fu && bp[0xc3]==0x08f470u;
    mkdd_pica_set_font_colors(b->renderer,font,constant_alpha,tev_rgba(b->fifo,0xe2),
                             tev_rgba(b->fifo,0xe4));
    MkddClipVertex *vertices=b->vertices;size_t count=b->count;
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
        unsigned w,h,ws=0,wt=0,mag=0,min=0;
        /* Sample instead of issuing three kernel calls for every texture. */
        static uint32_t sample_sequence;
        bool timed=(++sample_sequence&31u)==0;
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
        if (width*height<=65536u && format!=10) {
            /* Adjacent font pages can hash to the same slot. Keep all
               frequently used pages resident even when addresses collide. */
            unsigned first=width*height<=16384u?0:8;
            unsigned limit=first?10:8;
            unsigned slot=first;
            for (unsigned i=first;i<limit;i++) {
                if (b->texture_cache[i].last_use &&
                    b->texture_cache[i].address==address &&
                    b->texture_cache[i].image==image) {
                    slot=i;
                    break;
                }
                if (b->texture_cache[i].last_use<b->texture_cache[slot].last_use)
                    slot=i;
            }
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
        if (!rgba && pixels!=&b->texture_scratch && (size_t)width*height*4u<=b->texture_scratch_capacity) {
            /* The fallback overwrites the same decoded pixels that the
               shared cache references. Invalidate its previous cache key. */
            b->decode_cache.size=0;
            cache=NULL;
            rgba=mkdd_gx_texture_decode_reuse(b->fifo,map,&w,&h,&b->texture_scratch,
                                             &b->texture_scratch_capacity,NULL);
        }
        mkdd_gx_texture_sampler_from_state(b->fifo,b->texture_map,&ws,&wt,&mag,&min);
        u64 decoded_at=timed?svcGetSystemTick():0;
        bool decoded=rgba!=NULL;
        uint64_t revision=cache && cache->size ? cache->revision : 0;
        ok=decoded && mkdd_pica_draw_textured(b->renderer,primitive,vertices,count,rgba,w,h,ws,wt,mag,min,revision,reduced);
        if (b->verbose_trace && b->course_capture_seen && !b->fifo->xf_registers[0x26] && count>=3 && b->road_samples<24) {
            unsigned sample=++b->road_samples;
            char line[270];
            snprintf(line,sizeof line,"GX course material %u: map=%u coord=%u source=%u tex=%08lX image=%06lX order=%06lX tev=%06lX/%06lX wrap=%u/%u uv=(%.3f,%.3f)/(%.3f,%.3f)/(%.3f,%.3f) decoded=%d submitted=%d",
                     sample,map,b->texture_coord,b->texture_source,(unsigned long)((address&0x1fffffu)<<5),
                     (unsigned long)image,(unsigned long)bp[0x28],(unsigned long)bp[0xc0],(unsigned long)bp[0xc1],ws,wt,
                     vertices[0].u,vertices[0].v,vertices[1].u,vertices[1].v,vertices[2].u,vertices[2].v,decoded,ok);
            mkdd_boot_log(line);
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
    if (vertices!=b->vertices && vertices!=b->quad_triangles && vertices!=quad_triangles) free(vertices);
    if (!ok) __atomic_add_fetch(&g_mkdd_unsupported_draws,1,__ATOMIC_RELAXED);
    /* A missing PICA feature is a dropped draw, not a malformed GX command.
       Never turn a visual limitation into a guest CPU abort. */
    return 1;
}
static int end(void *opaque) {
    MkddGxPicaBridge *b=opaque;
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
MkddGxPicaBridge *mkdd_gx_pica_attach(MkddGxFifo *fifo,mkdd_gcn_memory *memory,MkddPicaFrames *renderer) {
    if (!fifo || !memory || !renderer || fifo->draw.begin || fifo->draw.vertex || fifo->draw.end || fifo->pending_size || fifo->vertices_remaining) return NULL;
    MkddGxPicaBridge *b=calloc(1,sizeof(*b)); if (!b) return NULL;
    FILE *trace=fopen("sdmc:/3ds/mkdd/config/trace-gx.debug","rb");
    if (trace) {
        fclose(trace);
        b->verbose_trace=true;
    }
    FILE *detail=fopen("sdmc:/3ds/mkdd/config/low-detail.debug","rb");
    if (detail) {
        fclose(detail);
        b->low_detail=true;
        mkdd_boot_log("Low detail: skip perspective draws within a 2x2 pixel box");
    }
    /* Reserve space for common course textures before guest workers and
       persistent caches consume the remaining application heap. */
    size_t scratch_bytes=2u*1024u*1024u;
    b->texture_scratch=malloc(scratch_bytes);
    if (b->texture_scratch) b->texture_scratch_capacity=scratch_bytes;
    if (b->texture_scratch) {
        size_t source_bytes=512u*1024u;
        b->decode_cache.large_bytes=malloc(source_bytes);
        if (b->decode_cache.large_bytes) b->decode_cache.large_capacity=source_bytes;
    }
    b->fifo=fifo;b->memory=memory;b->renderer=renderer;
    const MkddGxDrawCallbacks callbacks={begin,vertex,end}; mkdd_gx_set_draw_callbacks(fifo,&callbacks,b); return b;
}
void mkdd_gx_pica_detach(MkddGxPicaBridge *b) {
    if (!b) return;
    if (b->fifo->draw_opaque==b) mkdd_gx_set_draw_callbacks(b->fifo,NULL,NULL);
    free(b->texture_scratch);
    free(b->quad_triangles);
    free(b->decode_cache.large_bytes);
    for (unsigned i=0;i<10;i++) {
        free(b->texture_cache[i].cache.large_bytes);
        free(b->texture_cache[i].pixels);
    }
    free(b->vertices);free(b);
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
