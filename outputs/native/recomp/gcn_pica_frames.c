#include "gcn_pica_frames.h"
#include "gcn_boot_log.h"
#include "gcn_native_gpu_mesh.h"
#include "mkdd_lod.h"
#include "mkdd_movie.h"
extern uint32_t mkdd_packet_stats[5];
#include "gcn_gx_fifo.h"
#include <3ds.h>
#include <citro3d.h>
#include <tex3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const unsigned char mkdd_clip_shader_data[];
extern const unsigned int mkdd_clip_shader_size;
extern const unsigned char mkdd_native_shader_data[];
extern const unsigned int mkdd_native_shader_size;
extern const unsigned char mkdd_driver_shader_data[];
extern const unsigned int mkdd_driver_shader_size;
extern FILE *mkdd_asset_open(const char *path);
typedef MkddNativeVertex NativeCourseVertex;
typedef MkddNativeRange NativeCourseRange;
typedef struct { uint32_t range,first,count; MkddBounds bounds; } NativeCourseBlock;
typedef struct {
    MkddNativeGpuMesh gpu,sky;
    MkddBounds *bounds;
    MkddPicaRasterState *materials;
    NativeCourseBlock *blocks;
    uint16_t *indices;
    unsigned block_count;
    uint32_t last_frame,course_id;
    DVLB_s *shader;
    shaderProgram_s program;
    int view_location,projection_location,uv_location;
    float last_view[12],last_projection[6];
    bool ready,attempted,disable_depth,clear_depth;
} NativeCourse;
static NativeCourse native_course;
static MkddNativeGpuMesh native_kart_probe[21];
static bool native_kart_probe_ready[21];
static uint32_t native_kart_probe_frame[8];
volatile unsigned mkdd_native_kart_probe_enabled;
volatile unsigned mkdd_native_kart_current_id,mkdd_native_kart_current_slot;
volatile float mkdd_native_kart_last_transform[18];
volatile uint32_t mkdd_native_range_mask=UINT32_MAX;
volatile uint32_t mkdd_native_depth_mode;
volatile uint32_t g_mkdd_pica_draw_calls;
volatile uint32_t g_mkdd_pica_busy_frames;
volatile uint32_t g_mkdd_pica_submissions;
volatile uint32_t g_mkdd_profile_cpu_us,g_mkdd_profile_gpu_us,g_mkdd_profile_wait_us;
typedef struct TexNode {
    uint64_t revision;
    uint8_t *cmpr_source;
    unsigned cmpr_size,cmpr_address;
    bool needs_writeback;
    C3D_Tex texture;
    struct TexNode *next,*source_next;
    unsigned width,height,sampler;
    unsigned last_frame;
} TexNode;
struct MkddPicaFrames {
    bool low_detail;
    DVLB_s *shader;shaderProgram_s program;C3D_RenderTarget *target;
    C3D_RenderTarget *bottom,*right;
    float stereo;
    int eye_clip,xf_switch,xf_rows,xf_projection,xf_uv,xf_tint;
    float uv_coeff[8],material_sent[12];
    bool xf_material_valid;
    bool xf_active;
    uint32_t xf_saved[66][4];
    uint32_t xf_last_proj[6];
    uint8_t xf_valid[66];
    bool eye_failure,batch_ui;
    bool bottom_used,drawing_bottom,bottom_was_used;
    C3D_Tex *stars,star_sampler,movie;
    unsigned movie_generation;
    MkddClipVertex star_quad[6];
    unsigned star_count,star_prim;
    bool bottom_rank;
    bool bottom_map, capture_fade, bottom_fade;
    float fade_rgba[4],wipe_alpha;
    bool race_layer,hold_black;
    MkddClipVertex *vertices;uint8_t *readback;size_t capacity,used;bool program_ready,frame_open;
    bool frame_pending;
    bool readback_valid;
    uint32_t pending_clear,pending_depth;
    unsigned pending_mask;
    size_t batch_start,batch_count;
    uint32_t submissions;
    TexNode *textures,*source_bins[256];
    TexNode *texture_revision_hint[256];
    size_t cmpr_cache_bytes;
    size_t texture_cache_bytes;
    unsigned frame_number;
    MkddClipVertex *arena;
    bool arena_bound,batch_arena;
    unsigned arena_gen,arena_course,arena_retry;
    bool arena_for_grid;
    bool font_colors,font_constant_alpha;
    bool material_valid, bound_font, bound_constant_alpha;
    bool raster_valid;
    MkddPicaRasterState last_raster;
    C3D_Tex *bound_texture;
    uint32_t bound_low,bound_high;
    uint32_t font_low,font_high;
    bool driver_bound,driver_proj_valid;
    const void *driver_geometry;
    C3D_Tex *driver_texture;
    uint32_t driver_row_mask;
    float driver_rows[30][4],driver_projection[6],driver_uv[4];
};
unsigned mkdd_driver_program_binds,mkdd_driver_program_reuses,mkdd_driver_uniform_reuses;
static void restore_clip_program(MkddPicaFrames *r) {
    if(!r->driver_bound)return;
    C3D_BindProgram(&r->program);
    C3D_AttrInfo *a=C3D_GetAttrInfo();AttrInfo_Init(a);
    AttrInfo_AddLoader(a,0,GPU_FLOAT,4);AttrInfo_AddLoader(a,1,GPU_FLOAT,4);AttrInfo_AddLoader(a,2,GPU_FLOAT,2);
    C3D_BufInfo *b=C3D_GetBufInfo();BufInfo_Init(b);
    BufInfo_Add(b,r->vertices,sizeof(*r->vertices),3,0x210);
    C3D_SetAttrInfo(a);C3D_SetBufInfo(b);
    r->arena_bound=false;r->driver_bound=false;r->material_valid=false;
    r->bound_texture=NULL;r->xf_active=false;
    if(r->xf_switch>=0)C3D_BoolUnifSet(GPU_VERTEX_SHADER,r->xf_switch,false);
    memset(r->xf_valid,0,sizeof r->xf_valid);r->xf_material_valid=false;
}
static unsigned source_bin(unsigned address) {
    return ((address>>5)^(address>>13)^(address>>21)^(address>>26))&255;
}
#include "mkdd_runs.h"
extern uint32_t mkdd_run_stats[5];
extern volatile unsigned mkdd_native_course_id;
MkddClipVertex *mkdd_run_arena(MkddPicaFrames *r,unsigned *generation) {
    if(!r || !r->frame_open || !r->xf_switch)return NULL;
    if(!r->arena && r->frame_number>=r->arena_retry) {
        unsigned bytes=MKDD_RUN_VERTICES*sizeof(MkddClipVertex);
        if(linearSpaceFree()>bytes+6*1024*1024)r->arena=linearAlloc(bytes);
        r->arena_retry=r->frame_number+120;
    }
    *generation=r->arena_gen;
    return r->arena;
}
static MkddPicaFrames *active_frame;
extern int mkdd_profile_display;
extern unsigned mkdd_profile_disable_mask;
static bool course_intro;
static bool mirror_menu_background,race_hud;
static bool race_map;
void mkdd_race_hud(int active) { race_hud=active!=0; }
static void draw_stars(MkddPicaFrames *);
static int eye_mesh,eye_driver;
uint32_t mkdd_xf_stats[4]; /* submissions, vertices, rows uploaded, clip submissions */
static void submit_views(MkddPicaFrames *r,int loc,GPU_Primitive_t mode,int first,int count,bool hud) {
    if(loc==r->eye_clip && r->xf_active) {
        hud=false;
        __atomic_fetch_add(&mkdd_xf_stats[0],1,__ATOMIC_RELAXED);
        __atomic_fetch_add(&mkdd_xf_stats[1],count,__ATOMIC_RELAXED);
    } else if(loc==r->eye_clip && !r->drawing_bottom)
        __atomic_fetch_add(&mkdd_xf_stats[3],1,__ATOMIC_RELAXED);
    float depth=r->drawing_bottom?0:r->stereo;
    // Off-axis projection on the rotated LCD. UI uses a fixed depth.
    float slope=hud?0:-.009f*depth, offset=(hud?.006f:4.05f)*depth;
    if(loc>=0) C3D_FVUnifSet(GPU_VERTEX_SHADER,loc,-slope,-offset,.018f*depth,0);
    C3D_DrawArrays(mode,first,count);
    ++r->submissions;
    if(depth>0 && loc>=0 && C3D_FrameDrawOn(r->right)) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER,loc,slope,offset,.018f*depth,0);
        C3D_DrawArrays(mode,first,count);
        ++r->submissions;
        C3D_FrameDrawOn(r->target);
    }
}
static void bind_clip_buffer(MkddPicaFrames *r,bool arena) {
    if(r->arena_bound==arena)return;
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf,arena?r->arena:r->vertices,sizeof(MkddClipVertex),3,0x210);
    C3D_SetBufInfo(buf);
    r->arena_bound=arena;
}
static void flush_draw_batch(MkddPicaFrames *r) {
    if (!r->batch_count) return;
    bind_clip_buffer(r,r->batch_arena);
    submit_views(r,r->eye_clip,GPU_TRIANGLES,r->batch_start,r->batch_count,r->batch_ui);
    r->batch_count=0;
}
/* Palette entries are GX row addresses. Keep overlapping triples legal. */
bool mkdd_can_xf(const MkddPicaFrames *r) {
    return r && r->xf_switch>=0x68 && r->xf_switch<0x78 && r->xf_rows>=0 &&
        r->xf_uv>=0 && r->xf_tint>=0 && r->xf_projection>=0 && !course_intro && !r->bottom_map && !r->bottom_rank && !race_hud;
}
/* Geometry is immutable across animation frames. Resolve texgen, NPOT
 * padding and material tint only at submission, including cache hits. */
void mkdd_live_uv(MkddPicaFrames *r,const float *matrix) {
    static const float identity[8]={1,0,0,0,0,1,0,0};
    memcpy(r->uv_coeff,matrix?matrix:identity,sizeof r->uv_coeff);
}
static void apply_xf_material(MkddPicaFrames *r,float us,float vs,const float *color) {
    float m[12];
    for(unsigned i=0;i<4;i++) {
        m[i]=r->uv_coeff[i]*us;
        m[i+4]=r->uv_coeff[i+4]*vs;
        m[i+8]=color[i];
    }
    for(unsigned i=0;i<12;i+=4) {
        if(r->xf_material_valid && !memcmp(m+i,r->material_sent+i,4*sizeof(float)))continue;
        flush_draw_batch(r);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,i==8?r->xf_tint:r->xf_uv+i/4,
                       m[i],m[i+1],m[i+2],m[i+3]);
        memcpy(r->material_sent+i,m+i,4*sizeof(float));
    }
    r->xf_material_valid=true;
}
void mkdd_bind_xf(MkddPicaFrames *r,const MkddGxFifo *fifo,uint64_t starts) {
    restore_clip_program(r);
    if(!starts && !r->xf_active)return;
    bool reset=!r->xf_active;
    if(reset || !starts){
        flush_draw_batch(r);
        r->xf_active=starts!=0;
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,r->xf_switch,r->xf_active);
        if(!starts)return;
        memset(r->xf_valid,0,sizeof r->xf_valid);
        r->xf_material_valid=false;
    }
    const uint32_t *proj=fifo->xf_registers+0x20;
    if(reset || memcmp(r->xf_last_proj,proj,24)){
        flush_draw_batch(r);
        float q[6];memcpy(q,proj,24);memcpy(r->xf_last_proj,proj,24);
        if(r->drawing_bottom){q[2]*=.8f;q[3]*=.8f;}
        C3D_FVUnifSet(GPU_VERTEX_SHADER,r->xf_projection,q[0],q[1],q[2],q[3]);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,r->xf_projection+1,q[4],q[5],0,0);
    }
    unsigned uploads=0;
    while(starts){
        unsigned first=__builtin_ctzll(starts);starts&=starts-1;
        for(unsigned i=first;i<first+3;i++){
            const uint32_t *raw=fifo->xf_memory+4*i;
            if(r->xf_valid[i] && !memcmp(r->xf_saved[i],raw,16))continue;
            flush_draw_batch(r);
            float m[4];memcpy(m,raw,16);memcpy(r->xf_saved[i],raw,16);
            ++uploads;r->xf_valid[i]=1;
            C3D_FVUnifSet(GPU_VERTEX_SHADER,r->xf_rows+i,m[0],m[1],m[2],m[3]);
        }
    }
    if(uploads)__atomic_fetch_add(&mkdd_xf_stats[2],uploads,__ATOMIC_RELAXED);
}
static void native_course_release(void) {
    free(native_course.bounds);
    free(native_course.materials);
    free(native_course.blocks);
    if(native_course.indices)linearFree(native_course.indices);
    mkdd_native_gpu_mesh_free(&native_course.sky);
    mkdd_native_gpu_mesh_free(&native_course.gpu);
    if (native_course.shader) {
        shaderProgramFree(&native_course.program);
        DVLB_Free(native_course.shader);
    }
    memset(&native_course,0,sizeof native_course);
}
static const char *const native_course_names[0x3c]={
    [0x21]="BabyLuigi", [0x22]="Peach", [0x23]="Daisy", [0x24]="Luigi",
    [0x25]="Mario", [0x26]="Yoshi", [0x28]="Nokonoko", [0x29]="Patapata",
    [0x2a]="Waluigi", [0x2b]="Wario", [0x2c]="Diddy", [0x2d]="Donkey",
    [0x2f]="Koopa", [0x31]="Rainbow", [0x32]="Desert", [0x33]="Snow",
    [0x34]="Mini1", [0x35]="Mini2", [0x36]="Mini3",
    [0x38]="Mini5", [0x3a]="Mini7", [0x3b]="Mini8",
};
int mkdd_pica_native_course_available(unsigned course_id) {
    return course_id<sizeof native_course_names/sizeof *native_course_names &&
           native_course_names[course_id]!=NULL;
}
static void native_course_load_indexed(const char *name) {
    MkddNativeMesh *mesh=&native_course.gpu.mesh;
    char path[120];snprintf(path,sizeof path,"courses/converted/%s/indexed.mk3i",name);
    FILE *f=mkdd_asset_open(path);if(!f)return;
    uint32_t h[5];
    bool valid=fread(h,4,5,f)==5&&h[0]==0x49334b4du&&h[1]==mesh->range_count&&
        h[2]==mesh->vertex_count&&h[3]>0&&h[3]<=65535&&h[3]<=h[2]&&h[4]>0&&h[4]<=4096;
    NativeCourseBlock *blocks=NULL;
    uint16_t *indices=NULL;
    MkddNativeVertex *vertices=NULL;
    if(valid){
        blocks=malloc(h[4]*sizeof *blocks);indices=linearAlloc(h[2]*sizeof *indices);
        vertices=linearAlloc(h[3]*sizeof *vertices);
        valid=blocks&&indices&&vertices&&fread(blocks,sizeof *blocks,h[4],f)==h[4]&&
            fread(vertices,sizeof *vertices,h[3],f)==h[3]&&fread(indices,sizeof *indices,h[2],f)==h[2]&&fgetc(f)==EOF;
    }
    fclose(f);
    unsigned cursor=0;
    for(unsigned i=0;valid&&i<h[4];i++){
        NativeCourseBlock *b=blocks+i;
        valid=b->range<mesh->range_count&&b->first==cursor&&b->count>0&&b->count%3==0&&b->count<=h[2]-cursor;
        if(valid){
            MkddNativeRange *range=mesh->ranges+b->range;
            valid=b->first>=range->first&&b->first-range->first<=range->count&&
                b->count<=range->count-(b->first-range->first);
        }
        if(valid)for(unsigned j=0;j<3;j++)valid=valid&&isfinite(b->bounds.lo[j])&&isfinite(b->bounds.hi[j])&&b->bounds.lo[j]<=b->bounds.hi[j];
        if(valid)cursor+=b->count;
    }
    valid=valid&&cursor==h[2];
    for(unsigned i=0;valid&&i<h[2];i++)valid=indices[i]<h[3];
    if(!valid){
        free(blocks);if(indices)linearFree(indices);if(vertices)linearFree(vertices);return;
    }
    linearFree(mesh->vertices);
    mesh->vertices=vertices;
    GSPGPU_FlushDataCache(vertices,h[3]*sizeof *vertices);
    GSPGPU_FlushDataCache(indices,h[2]*sizeof *indices);
    native_course.blocks=blocks;native_course.block_count=h[4];native_course.indices=indices;
    char line[96];snprintf(line,sizeof line,"Indexed course %s vertices=%u/%u blocks=%u",name,h[3],h[2],h[4]);
    mkdd_boot_log(line);
}
static bool native_course_load(unsigned course_id) {
    if (!mkdd_pica_native_course_available(course_id)) return false;
    const char *name=native_course_names[course_id];
    char mesh[96], textures[96];
    snprintf(mesh,sizeof mesh,"courses/converted/%s/mesh.mk3m",name);
    snprintf(textures,sizeof textures,"courses/converted/%s/textures-runtime",name);
    char course_line[128];
    snprintf(course_line,sizeof course_line,"Course load begin id=%02X mesh=%s linear_free=%lu",course_id,name,(unsigned long)linearSpaceFree());
    mkdd_boot_log(course_line);
    bool ok=mkdd_native_gpu_mesh_load(&native_course.gpu,mesh,textures);
    if(ok){
        char material_path[100];snprintf(material_path,sizeof material_path,"courses/converted/%s/raster.mk3a",name);
        FILE *material_file=mkdd_asset_open(material_path);
        if(material_file){
            uint32_t header[2];unsigned n=native_course.gpu.mesh.range_count;
            if(fread(header,4,2,material_file)==2&&header[0]==0x41334b4du&&header[1]==n){
                native_course.materials=calloc(n,sizeof(*native_course.materials));
                if(native_course.materials&&fread(native_course.materials,sizeof(*native_course.materials),n,material_file)!=n){
                    free(native_course.materials);native_course.materials=NULL;
                }
            }
            fclose(material_file);
        }
    }
    if (ok) {
        native_course.shader=DVLB_ParseFile((u32 *)(uintptr_t)mkdd_native_shader_data,mkdd_native_shader_size);
        ok=native_course.shader!=NULL;
        if (ok) {
            shaderProgramInit(&native_course.program);
            ok=R_SUCCEEDED(shaderProgramSetVsh(&native_course.program,&native_course.shader->DVLE[0]));
            if (ok) {
                eye_mesh=shaderInstanceGetUniformLocation(native_course.program.vertexShader,"eyeParams");
                native_course.view_location=shaderInstanceGetUniformLocation(native_course.program.vertexShader,"view");
                native_course.projection_location=shaderInstanceGetUniformLocation(native_course.program.vertexShader,"gxproj");
                native_course.uv_location=shaderInstanceGetUniformLocation(native_course.program.vertexShader,"uvrect");
                ok=native_course.view_location>=0 && native_course.projection_location>=0 && native_course.uv_location>=0;
            }
        }
    }
    if (!ok) { mkdd_boot_log("Native course load failed: validation or shader");native_course_release();return false; }
    snprintf(mesh,sizeof mesh,"courses/converted/%s/sky.mk3m",name);
    FILE *skyfile=mkdd_asset_open(mesh);
    if(skyfile) {
        fclose(skyfile);
        snprintf(textures,sizeof textures,"courses/converted/%s/sky-runtime",name);
        if(mkdd_native_gpu_mesh_load(&native_course.sky,mesh,textures))
            mkdd_boot_log("Loaded native sky dome");
    }
    MkddNativeMesh *mesh_data=&native_course.gpu.mesh;
    native_course.bounds=malloc(mesh_data->range_count*sizeof(MkddBounds));
    if(native_course.bounds) for(unsigned i=0;i<mesh_data->range_count;i++) {
        const MkddNativeRange *range=&mesh_data->ranges[i];
        native_course.bounds[i]=mkdd_bounds(mesh_data->vertices+range->first,range->count);
    }
    native_course_load_indexed(name);
    native_course.course_id=course_id;
    native_course.ready=true;
    return true;
}
static const char *const body_names[21]={"mario","dk","yoshi","noko","peach","baby","wario","koopa",
            "luigi","diddy","cathy","pata","daisy","bblui","walui","jr","kpio","kpico","teres","pakku","extra"};
static bool load_kart_body(unsigned id) {
    static bool tried[21];
    if (id>=21) return false;
    if (native_kart_probe_ready[id] || tried[id]) return native_kart_probe_ready[id];
    tried[id]=true;
        char mesh[96],textures[96];
        snprintf(mesh,sizeof mesh,"karts/native-bodies/%s/body.mk3m",body_names[id]);
        snprintf(textures,sizeof textures,"karts/native-bodies/%s/textures-runtime",body_names[id]);
        native_kart_probe_ready[id]=mkdd_native_gpu_mesh_load(&native_kart_probe[id],mesh,textures);

    return native_kart_probe_ready[id];
}
static void native_gpu_asset_check(void) {
    FILE *flag=fopen("sdmc:/3ds/mkdd/config/native-gpu-mesh-check.debug","rb");
    if (!flag) return;
    fclose(flag);
    MkddNativeGpuMesh *gpu=calloc(1,sizeof(*gpu));
    if (!gpu) { mkdd_boot_log("Native GPU asset check: allocation failed");return; }
    static const struct { const char *mesh,*textures,*name; } cases[]={
        {"karts/converted/mario/body.mk3m","karts/converted/mario/textures-runtime","Mario kart"},
        {"characters/converted/mario/mesh.mk3m","characters/converted/mario/textures-runtime","Mario racer"},
        {"karts/native-bodies/dk/body.mk3m","karts/native-bodies/dk/textures-runtime","DK kart"},
    };
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        bool ok=mkdd_native_gpu_mesh_load(gpu,cases[i].mesh,cases[i].textures);
        char line[128];snprintf(line,sizeof line,"Native GPU asset check: %s %s",cases[i].name,ok?"loaded":"failed");
        mkdd_boot_log(line);
        mkdd_native_gpu_mesh_free(gpu);
    }
    free(gpu);
}
void mkdd_pica_mark_course_intro(void) {
    if (mkdd_pica_frame_prepare(active_frame)) course_intro=true;
}
void mkdd_pica_mirror_menu_background(int enabled) {
    mirror_menu_background=enabled!=0;

}
/* Retained for the generated guest code. Use the original menu placement. */
void mkdd_pica_team_preview(int enabled) { (void)enabled; }
#define TRANSFER_FLAGS (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
/* Packed driver data is retained for the experimental native driver path. */
typedef struct {
    uint32_t first,count,shape,material,texture,palette_count;
} MkddDriverPacket;

typedef struct { uint32_t byte_count; uint8_t sha256[32]; } MkddDriverSignature;
typedef struct {
    MkddDriverPacket *packets;
    uint32_t (*palettes)[10];
    MkddDriverSignature *signatures;
    uint8_t *source_packets;
    uint32_t source_size;
    MkddDriverVertex *vertices,*low;
    MkddPacketDetail *detail;
    uint32_t packet_count,vertex_count;
} MkddPackedDriver;
typedef struct {
    char name[16];
    MkddPackedDriver model;
    C3D_Tex textures[64];
    float rect[64][4];
    uint8_t state[64];
    bool attempted;
} RaceDriver;
typedef struct { uint32_t size; uint8_t key[12]; char name[16]; uint32_t packet; } DriverRow;
_Static_assert(sizeof(DriverRow)==36,"driver index ABI");
extern volatile unsigned mkdd_native_kart_scope;
static RaceDriver roster[128];
static DriverRow rows_index[256];
static unsigned row_count;
static uint16_t row_head[256],row_next[256];
volatile uint32_t native_part_packets;
/* The packed index contains the first, middle and final four bytes.
   Bucket by all three as many unrelated parts have identical lengths.
   The full source bytes are still compared before replacing a draw. */
static unsigned row_offsets[256];
static unsigned row_bucket(unsigned n,const unsigned char *a,const unsigned char *b,const unsigned char *c){
    uint32_t x,y,z;memcpy(&x,a,4);memcpy(&y,b,4);memcpy(&z,c,4);
    x=(x^n)*0x9e3779b1u+y*0x85ebca6bu+z;
    return (x^(x>>11)^(x>>19))&255;
}
static uint8_t row_owner[256];
static DVLB_s *driver_shader;
static shaderProgram_s driver_program;
static bool driver_program_ready;
static int palette_loc,projection_loc,rect_loc;
static bool load_packed_driver(const char *,MkddPackedDriver *);
static void prepare_driver_probe(void);
volatile uint32_t mkdd_native_bodies,mkdd_driver_lists,mkdd_culled_ranges;
static bool read_driver_index(void) {
    FILE *file=mkdd_asset_open("characters/native/drivers.idx");
    if (!file) return false;
    uint32_t h[2];
    bool ok=fread(h,4,2,file)==2 && h[0]==0x31565244u && h[1] && h[1]<=256 &&
            fread(rows_index,sizeof(DriverRow),h[1],file)==h[1];
    fclose(file);
    if (!ok) return false;
    unsigned n=0;
    for (unsigned i=0;i<h[1];i++) {
        DriverRow *r=&rows_index[i];
        if (!r->name[0] || r->name[15] || strspn(r->name,"abcdefghijklmnopqrstuvwxyz_")!=strlen(r->name)) return false;
        unsigned k=0;
        while(k<n && strcmp(roster[k].name,r->name)) ++k;
        if (k==n) {
            if(n==128) return false;
            strcpy(roster[n++].name,r->name);
        }
        row_owner[i]=k;
        unsigned h=row_bucket(r->size,r->key,r->key+4,r->key+8);
        row_next[i]=row_head[h];
        row_head[h]=i+1;
    }
    row_count=h[1];
    return true;
}
int mkdd_pica_match_driver_packet(const uint8_t *bytes,size_t size) {
    if (!bytes || size<8) return -1;
    prepare_driver_probe();
    if (!driver_program_ready) return -1;
    __atomic_add_fetch(&mkdd_driver_lists,1,__ATOMIC_RELAXED);
    for(unsigned r=row_head[row_bucket(size,bytes,bytes+size/2,bytes+size-4)];r;r=row_next[r-1]) {
        unsigned i=r-1;
        const DriverRow *row=&rows_index[i];
        if (row->size!=size || memcmp(row->key,bytes,4) ||
            memcmp(row->key+4,bytes+size/2,4) || memcmp(row->key+8,bytes+size-4,4)) continue;
        RaceDriver *owner=&roster[row_owner[i]];
        const char *suffix=strchr(owner->name,'_');
        if (suffix) {
            unsigned id=mkdd_native_kart_current_id;
            if (!mkdd_native_kart_scope || id>=21 || strcmp(suffix+1,body_names[id])) continue;
            if ((mkdd_native_kart_scope==1) != !strncmp(owner->name,"kart_",5)) continue;
        } else if (mkdd_native_kart_scope) continue;
        MkddPackedDriver *d=&owner->model;
        if (!owner->attempted) {
            owner->attempted=true;
            char path[128];
            snprintf(path,sizeof path,"sdmc:/3ds/mkdd/assets/characters/native/%s.mkds",owner->name);
            if (!load_packed_driver(path,d)) return -1;
            if(d->source_packets){
                for(unsigned j=0;j<row_count;j++)if(row_owner[j]==row_owner[i]){
                    unsigned offset=0,packet=rows_index[j].packet;
                    if(packet>=d->packet_count)continue;
                    for(unsigned k=0;k<packet;k++)offset+=d->signatures[k].byte_count;
                    row_offsets[j]=offset;
                }
            }
        }
        if (!d->source_packets || row->packet>=d->packet_count ||
            d->signatures[row->packet].byte_count!=size) continue;
        if(!memcmp(d->source_packets+row_offsets[i],bytes,size))return (int)i;
    }
    return -1;
}
static bool load_driver_texture(RaceDriver *owner,unsigned index) {
    if (index>=64) return false;
    if (owner->state[index]) return owner->state[index]==1;
    owner->state[index]=2;
    char path[128];
    if(!strncmp(owner->name,"kart_",5))
        snprintf(path,sizeof path,"karts/native-bodies/%s/textures-runtime/%03u.t3x",owner->name+5,index);
    else if(strchr(owner->name,'_'))
        snprintf(path,sizeof path,"karts/native-parts/%s/textures-runtime/%03u.t3x",owner->name,index);
    else snprintf(path,sizeof path,"characters/converted/%s/textures-runtime/%03u.t3x",owner->name,index);
    FILE *file=mkdd_asset_open(path);
    if (!file) return false;
    Tex3DS_Texture texture=Tex3DS_TextureImportStdio(file,&owner->textures[index],NULL,false);
    fclose(file);
    if (!texture) return false;
    const Tex3DS_SubTexture *sub=Tex3DS_GetSubTexture(texture,0);
    if (!sub || Tex3DS_SubTextureRotated(sub)) {
        Tex3DS_TextureFree(texture); C3D_TexDelete(&owner->textures[index]); return false;
    }
    float *uv=owner->rect[index];
    uv[0]=sub->left; uv[1]=sub->top; uv[2]=sub->right-sub->left; uv[3]=sub->bottom-sub->top;
    Tex3DS_TextureFree(texture);
    C3D_TexSetFilter(&owner->textures[index],GPU_LINEAR,GPU_LINEAR);
    C3D_TexSetWrap(&owner->textures[index],GPU_REPEAT,GPU_REPEAT);
    owner->state[index]=1;
    return true;
}
int mkdd_pica_draw_driver_packet(unsigned index,const MkddGxFifo *fifo) {
    MkddPicaFrames *r=active_frame;
    if (!r || !fifo || !driver_program_ready || index>=row_count ||
        fifo->xf_registers[0x26] || !mkdd_pica_frame_prepare(r)) return 0;
    RaceDriver *owner=&roster[row_owner[index]];
    if (rows_index[index].packet>=owner->model.packet_count) return 0;
    const MkddDriverPacket *packet=&owner->model.packets[rows_index[index].packet];

    int palette=palette_loc,projection=projection_loc,uv_location=rect_loc;
    float rows[10][12],proj[6];
    const MkddPacketDetail *d=owner->model.detail?owner->model.detail+rows_index[index].packet:NULL;
    const unsigned active=d?d->mask:(1u<<packet->palette_count)-1u;
    for(unsigned mask=active;mask;mask&=mask-1) {
        unsigned k=__builtin_ctz(mask);
        memcpy(rows[k],fifo->xf_memory+12*k,sizeof rows[k]);
        for(unsigned j=0;j<12;j++)if(!isfinite(rows[k][j]))return 0;
    }
    memcpy(proj,fifo->xf_registers+0x20,sizeof proj);
    for(unsigned j=0;j<6;j++)if(!isfinite(proj[j]))return 0;
    unsigned start=packet->first,count=packet->count;
    const MkddDriverVertex *geometry=owner->model.vertices;
    if(d && !r->drawing_bottom && !course_intro) {
        float pixels=mkdd_joint_extent(d,rows,proj);
        if(pixels<1.f) {
            __atomic_fetch_add(&mkdd_packet_stats[3],1,__ATOMIC_RELAXED);
            return 1;
        }
        if(pixels<(mkdd_native_kart_scope?46.f:36.f) && d->count && owner->model.low) {
            start=d->first;count=d->count;geometry=owner->model.low;
            __atomic_fetch_add(&mkdd_packet_stats[4],1,__ATOMIC_RELAXED);
        }
    }
    if (!load_driver_texture(owner,packet->texture)) return 0;
    flush_draw_batch(r);
    MkddPicaRasterState raster={fifo->bp[0x40],fifo->bp[0x41],fifo->bp[0xf3],fifo->bp[0x43]};
    mkdd_pica_apply_gx_raster_state(r,&raster);
    if(!r->driver_bound) {
        mkdd_bind_xf(r,NULL,0);
        C3D_BindProgram(&driver_program);
        C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
        AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,2);
        AttrInfo_AddLoader(attrs,2,GPU_UNSIGNED_BYTE,1);C3D_SetAttrInfo(attrs);
        C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
        C3D_TexEnvInit(C3D_GetTexEnv(1));C3D_TexEnvInit(C3D_GetTexEnv(2));
        r->driver_bound=true;r->driver_geometry=NULL;r->driver_texture=NULL;
        r->driver_row_mask=0;r->driver_proj_valid=false;
        ++mkdd_driver_program_binds;
    } else ++mkdd_driver_program_reuses;
    if(r->driver_geometry!=geometry){
        C3D_BufInfo *buffer=C3D_GetBufInfo();BufInfo_Init(buffer);
        BufInfo_Add(buffer,geometry,sizeof(MkddDriverVertex),3,0x210);C3D_SetBufInfo(buffer);
        r->driver_geometry=geometry;
    }
    for (unsigned mask=active;mask;mask&=mask-1) {
        unsigned slot=__builtin_ctz(mask);
        for (unsigned row=0;row<3;row++) {
            const float *m=&rows[slot][row*4];
            unsigned at=slot*3+row,bit=1u<<at;
            if((r->driver_row_mask&bit)&&!memcmp(r->driver_rows[at],m,16)){++mkdd_driver_uniform_reuses;continue;}
            C3D_FVUnifSet(GPU_VERTEX_SHADER,palette+at,m[0],m[1],m[2],m[3]);
            memcpy(r->driver_rows[at],m,16);r->driver_row_mask|=bit;
        }
    }
    if(!r->driver_proj_valid||memcmp(r->driver_projection,proj,sizeof proj)){
        C3D_FVUnifSet(GPU_VERTEX_SHADER,projection,proj[0],proj[1],proj[2],proj[3]);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,projection+1,proj[4],proj[5],0,0);
        memcpy(r->driver_projection,proj,sizeof proj);r->driver_proj_valid=true;
    }
    const float *uv=owner->rect[packet->texture];
    C3D_Tex *texture=&owner->textures[packet->texture];
    if(r->driver_texture!=texture||memcmp(r->driver_uv,uv,16)){
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uv_location,uv[0],uv[1],uv[2],uv[3]);
        C3D_TexBind(0,texture);memcpy(r->driver_uv,uv,16);r->driver_texture=texture;
    }
    if(mkdd_native_kart_scope==2) __atomic_add_fetch(&native_part_packets,1,__ATOMIC_RELAXED);
    if(!strncmp(owner->name,"kart_",5)) __atomic_add_fetch(&mkdd_native_bodies,1,__ATOMIC_RELAXED);
    submit_views(r,eye_driver,GPU_TRIANGLES,start,count,false);
    r->material_valid=false;r->bound_texture=NULL;r->readback_valid=false;
    return 1;
}
static void free_packed_driver(MkddPackedDriver *driver) {
    free(driver->packets); free(driver->palettes); free(driver->signatures); free(driver->source_packets);
    if (driver->vertices) linearFree(driver->vertices);
    free(driver->detail);
    if(driver->low)linearFree(driver->low);
    memset(driver,0,sizeof(*driver));
}
static bool load_packed_driver(const char *path,MkddPackedDriver *driver) {
    FILE *file=fopen(path,"rb");
    if (!file) return false;
    MkddPackedDriver d={0}; uint32_t header[4],next=0;
    bool ok=fread(header,sizeof(uint32_t),4,file)==4 &&
        header[0]==0x53444b4du && (header[1]>=1 && header[1]<=3) &&
        header[2]>0 && header[2]<=4096 && header[3]>0 &&
        header[3]<=200000 && header[3]%3==0;
    if (ok) {
        d.packet_count=header[2];d.vertex_count=header[3];
        d.packets=malloc((size_t)d.packet_count*sizeof(*d.packets));
        d.palettes=malloc((size_t)d.packet_count*sizeof(*d.palettes));
        d.vertices=linearAlloc((size_t)d.vertex_count*sizeof(*d.vertices));
        if (header[1]>=2) d.signatures=malloc((size_t)d.packet_count*sizeof(*d.signatures));
        ok=d.packets && d.palettes && d.vertices && (header[1]==1 || d.signatures) &&
            fread(d.packets,sizeof(*d.packets),d.packet_count,file)==d.packet_count &&
            fread(d.palettes,sizeof(*d.palettes),d.packet_count,file)==d.packet_count &&
            (header[1]==1 || fread(d.signatures,sizeof(*d.signatures),d.packet_count,file)==d.packet_count);
        if (ok && header[1]==3) {
            for (uint32_t i=0;i<d.packet_count;i++) {
                uint32_t n=d.signatures[i].byte_count;
                if (!n || n>16777216u || n>16777216u-d.source_size) { ok=false; break; }
                d.source_size+=n;
            }
            if (ok) {
                d.source_packets=malloc(d.source_size);
                ok=d.source_packets && fread(d.source_packets,1,d.source_size,file)==d.source_size;
            }
        }
        ok=ok && fread(d.vertices,sizeof(*d.vertices),d.vertex_count,file)==d.vertex_count &&
            fgetc(file)==EOF && !ferror(file);
    }
    for (uint32_t i=0;ok && i<d.packet_count;i++) {
        MkddDriverPacket *p=&d.packets[i];
        if (d.signatures && (!d.signatures[i].byte_count || d.signatures[i].byte_count>16777216u)) { ok=false; break; }
        if (p->first!=next || !p->count || p->count%3 || p->count>d.vertex_count-next ||
            !p->palette_count || p->palette_count>10 || p->texture>=64) { ok=false; break; }
        for (uint32_t j=0;j<p->count;j++) {
            MkddDriverVertex *v=&d.vertices[next+j];
            if (v->palette_slot>=p->palette_count || !isfinite(v->x) || !isfinite(v->y) ||
                !isfinite(v->z) || !isfinite(v->u) || !isfinite(v->v)) { ok=false; break; }
        }
        next+=p->count;
    }
    fclose(file);
    if (!ok || next!=d.vertex_count) { free_packed_driver(&d); return false; }
    GSPGPU_FlushDataCache(d.vertices,(u32)((size_t)d.vertex_count*sizeof(*d.vertices)));
    d.detail=calloc(d.packet_count,sizeof(*d.detail));
    if(d.detail) {
        size_t bytes=d.vertex_count*sizeof(*d.vertices);
        bool room=linearSpaceFree()>6*1024*1024+bytes;
        MkddDriverVertex *tmp=room?malloc(bytes):NULL;
        unsigned *grid=tmp?malloc(5120*sizeof(*grid)):NULL;
        unsigned total=0;
        for(unsigned i=0;i<d.packet_count;i++) {
            MkddDriverPacket *a=d.packets+i;
            MkddPacketDetail *detail=d.detail+i;
            unsigned n=mkdd_cluster(detail,d.vertices+a->first,a->count,tmp?tmp+total:NULL,grid);
            detail->first=total;detail->count=n;total+=n;
        }
        free(grid);
        if(total) {
            bytes=total*sizeof(*tmp);
            d.low=linearAlloc(bytes);
            if(d.low) {
                memcpy(d.low,tmp,bytes);
                GSPGPU_FlushDataCache(d.low,(u32)bytes);
            }
        }
        free(tmp);
    }
    *driver=d; return true;
}
static void prepare_driver_probe(void) {
    static bool attempted;
    if (attempted) return;
    attempted=true;
    if (read_driver_index()) {
        driver_shader=DVLB_ParseFile((u32 *)(uintptr_t)mkdd_driver_shader_data,mkdd_driver_shader_size);
        if (driver_shader) {
            shaderProgramInit(&driver_program);
            driver_program_ready=R_SUCCEEDED(shaderProgramSetVsh(&driver_program,&driver_shader->DVLE[0]));
            if (driver_program_ready) {
                eye_driver=shaderInstanceGetUniformLocation(driver_program.vertexShader,"eyeParams");
                int palette=shaderInstanceGetUniformLocation(driver_program.vertexShader,"palette");
                int projection=shaderInstanceGetUniformLocation(driver_program.vertexShader,"gxproj");
                int uv=shaderInstanceGetUniformLocation(driver_program.vertexShader,"uvrect");
                /* PICA exposes 96 float uniforms. Each of ten matrix slots
                   consumes three consecutive vector registers. */
                palette_loc=palette; projection_loc=projection; rect_loc=uv;
                driver_program_ready=palette>=0 && palette<=66 && projection>=0 &&
                                     projection<=94 && uv>=0 && uv<96;
            }
            if (!driver_program_ready) shaderProgramFree(&driver_program);
        }
        mkdd_boot_log(driver_program_ready ? "Driver index and matrix palette ready" :
                                            "Roster loaded; palette shader unavailable");
    }
}
MkddPicaFrames *mkdd_pica_frames_create(size_t capacity) {
    if (!capacity || capacity>131072) return NULL;
    MkddPicaFrames *r=calloc(1,sizeof(*r));if (!r) return NULL;
    FILE *detail=fopen("sdmc:/3ds/mkdd/config/low-detail.debug","rb");
    r->low_detail=true;
    FILE *full_detail=fopen("sdmc:/3ds/mkdd/config/full-detail.debug","rb");
    if (full_detail) { r->low_detail=false; fclose(full_detail); }
    if (detail) fclose(detail);
    r->shader=DVLB_ParseFile((u32 *)(uintptr_t)mkdd_clip_shader_data,mkdd_clip_shader_size);
    if (!r->shader) { free(r);return NULL; }
    shaderProgramInit(&r->program);r->program_ready=true;
    if (R_FAILED(shaderProgramSetVsh(&r->program,&r->shader->DVLE[0]))) { mkdd_pica_frames_destroy(r);return NULL; }
    /* The LCD framebuffer uses rotated 240x400 storage. */
    r->xf_switch=shaderInstanceGetUniformLocation(r->program.vertexShader,"useXF");
    r->xf_rows=shaderInstanceGetUniformLocation(r->program.vertexShader,"xfRows");
    r->xf_uv=shaderInstanceGetUniformLocation(r->program.vertexShader,"xfUV");
    r->xf_tint=shaderInstanceGetUniformLocation(r->program.vertexShader,"xfTint");
    r->xf_projection=shaderInstanceGetUniformLocation(r->program.vertexShader,"xfProj");
    r->eye_clip=shaderInstanceGetUniformLocation(r->program.vertexShader,"eyeParams");
    r->target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    r->vertices=linearAlloc(capacity*sizeof(*r->vertices));r->capacity=capacity;
    r->readback=linearAlloc(400u*240u*4u);
    if (!r->target || !r->vertices || !r->readback) { mkdd_pica_frames_destroy(r);return NULL; }
    FILE *native_flag=fopen("sdmc:/3ds/mkdd/config/native-luigi.debug","rb");
    if (native_flag) {
        fclose(native_flag);
        if (native_course_load(0x24u)) {
            FILE *depth_flag=fopen("sdmc:/3ds/mkdd/config/native-nodepth.debug","rb");
            if (depth_flag) { fclose(depth_flag);native_course.disable_depth=true; }
            FILE *clear_flag=fopen("sdmc:/3ds/mkdd/config/native-cleardepth.debug","rb");
            if (clear_flag) { fclose(clear_flag);native_course.clear_depth=true; }
            mkdd_boot_log("Experimental native Luigi course preloaded");
        }
        else { native_course.attempted=true;mkdd_boot_log("Native Luigi preload failed; original renderer remains active"); }
    }
    /* Mode 4 opens the guest kart scope for exact display-list matching. */
    mkdd_native_kart_probe_enabled=4;
    native_gpu_asset_check();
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
    u64 wait_start=svcGetSystemTick();
    while (!C3D_FrameBegin(C3D_FRAME_NONBLOCK)) {
        if (++attempts>=8) {
        __atomic_add_fetch(&g_mkdd_pica_busy_frames,1,__ATOMIC_RELAXED);
        return false;
        }
        svcSleepThread(1000000);
    }
    __atomic_add_fetch(&g_mkdd_profile_wait_us,(uint32_t)((svcGetSystemTick()-wait_start)/268u),__ATOMIC_RELAXED);
    float slider=osGet3DSliderState();
    if(!(slider>.015f && slider<=1.01f) || r->eye_failure) slider=0;
    if(slider && !r->right) {
        r->right=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
        if(!r->right){slider=0;r->eye_failure=true;}
    }
    if(slider && !r->stereo) {
        gfxSet3D(true);
        C3D_RenderTargetSetOutput(r->right,GFX_TOP,GFX_RIGHT,TRANSFER_FLAGS);
        C3D_RenderTargetClear(r->right,C3D_CLEAR_ALL,clear,clear_depth);
    } else if(!slider && r->stereo) {
        C3D_RenderTargetDetachOutput(r->right);
        gfxSet3D(false);
    }
    r->stereo=slider;
    ++r->frame_number;
    /* FrameBegin has retired the previous queue. Reuse storage only here. */
    unsigned course_now=mkdd_native_course_id;
    bool changed=course_now!=r->arena_course;
    /* The opening flyover can occupy the entire persistent vertex cache.
       Reclaim it once on the first retired HUD frame, never mid-list. */
    if(changed || course_intro)r->arena_for_grid=false;
    if(!changed && r->race_layer && !r->arena_for_grid && !course_intro){
        ++r->arena_gen;
        r->arena_for_grid=true;
    }
    if(course_now!=r->arena_course) {
        ++r->arena_gen;r->arena_course=course_now;
        /* Retire stale entries through the regular eviction loop. The star
           sampler aliases a live menu texture, which must survive the switch. */
        r->bound_texture=NULL;
        r->material_valid=false;
    }
    size_t linear_free=linearSpaceFree();
    for (TexNode **link=&r->textures;*link;) {
        TexNode *node=*link;
        unsigned age=r->frame_number-node->last_frame;
        size_t bytes=node->texture.size;
        /* Retain small, identified textures through brief visibility gaps.
           Fall back to the old lifetime under linear-memory pressure. */
        bool retain=node->revision && bytes<=128u*1024u && age<=24 &&
                    r->texture_cache_bytes<=3u*1024u*1024u &&
                    linear_free>=8u*1024u*1024u;
        if ((changed || (age>1 && !retain)) && &node->texture!=r->stars) {
            *link=node->next;
            if(node->cmpr_source) {
                TexNode **slot=&r->source_bins[source_bin(node->cmpr_address)];
                while(*slot && *slot!=node) slot=&(*slot)->source_next;
                if(*slot) *slot=node->source_next;
            }
            unsigned slot=(unsigned)node->revision&255u;
            if (r->texture_revision_hint[slot]==node)
                r->texture_revision_hint[slot]=NULL;
            C3D_TexDelete(&node->texture);
            r->texture_cache_bytes-=bytes;
            r->cmpr_cache_bytes-=node->cmpr_size;
            linear_free+=bytes+node->cmpr_size;
            linearFree(node->cmpr_source);
            free(node);
        } else link=&node->next;
    }
    r->xf_active=false;
    r->frame_open=true;r->used=0;r->bottom_used=false;r->drawing_bottom=false;r->driver_bound=false;
    r->bottom_map=false;r->bottom_fade=false;r->wipe_alpha=0;r->race_layer=false;
    r->submissions=0;
    r->readback_valid=false;
    course_intro=false;
    r->material_valid=false;
    r->raster_valid=false;
    if (clear_mask) { C3D_RenderTargetClear(r->target,(C3D_ClearBits)clear_mask,clear,clear_depth); if(r->stereo)C3D_RenderTargetClear(r->right,(C3D_ClearBits)clear_mask,clear,clear_depth); }
    C3D_FrameDrawOn(r->target);C3D_BindProgram(&r->program);
    if(r->xf_switch>=0x68)C3D_BoolUnifSet(GPU_VERTEX_SHADER,r->xf_switch,false);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,2,GPU_FLOAT,2);
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf,r->vertices,sizeof(*r->vertices),3,0x210);r->arena_bound=false;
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
    mkdd_bind_xf(r,NULL,0);
    if (mkdd_profile_display || (mkdd_profile_disable_mask&16u)) {
        r->drawing_bottom=true;
        return 1;
    }
    if (!r->bottom) {
        r->bottom=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
        if (!r->bottom) return 0;
        C3D_RenderTargetSetOutput(r->bottom,GFX_BOTTOM,GFX_LEFT,TRANSFER_FLAGS);
    }
    if (!r->bottom_used) C3D_RenderTargetClear(r->bottom,C3D_CLEAR_ALL,0,0xffffffu);
    if (!C3D_FrameDrawOn(r->bottom)) return 0;
    bool first=!r->bottom_used;
    r->bottom_used=true;r->drawing_bottom=true;
    if(race_map || race_hud)r->race_layer=true;
    if(first && r->stars && (race_map || race_hud) && !mirror_menu_background && !course_intro) draw_stars(r);
    return 1;
}
int mkdd_pica_begin_bottom_map(void) {
    race_map=true;
    int active=mkdd_pica_begin_bottom_ui();
    race_map=false;
    if (active) active_frame->bottom_map=true;
    return active;
}
void mkdd_pica_wipe_out(unsigned state,int tick,int duration) {
    MkddPicaFrames *r=active_frame;
    if(!r || state>5)return;
    float progress=duration<=1?1.f:(float)tick/(float)(duration-1);
    float alpha=state==0 || state==5?1.f:state==1?1.f-progress:state==4?progress:0.f;
    if(state<=2)r->hold_black=false;
    if(alpha>r->wipe_alpha)r->wipe_alpha=alpha>1.f?1.f:alpha;
}
void mkdd_pica_capture_fade(int enabled) {
    if (active_frame) active_frame->capture_fade=enabled!=0;
}
void mkdd_pica_end_bottom_ui(void) {
    if (active_frame) {
        flush_draw_batch(active_frame);
        mkdd_bind_xf(active_frame,NULL,0);
        C3D_FrameDrawOn(active_frame->target);
        active_frame->drawing_bottom=false;
        active_frame->bottom_map=false;
    }
}
void mkdd_pica_frame_clear(MkddPicaFrames *r,uint32_t clear,uint32_t clear_depth,unsigned clear_mask) {
    if (r && r->frame_open && clear_mask) {
        r->readback_valid=false;
        flush_draw_batch(r);
        { C3D_RenderTargetClear(r->target,(C3D_ClearBits)clear_mask,clear,clear_depth); if(r->stereo)C3D_RenderTargetClear(r->right,(C3D_ClearBits)clear_mask,clear,clear_depth); }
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
static bool draw_inner(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const float color[4],C3D_Tex *texture,float u_scale,float v_scale) {
    if(r)restore_clip_program(r);
    if(race_hud&&!r->drawing_bottom)return true;
    if (!r || !r->frame_open || !v || !color || !count) return false;
    if (r->drawing_bottom && (mkdd_profile_display || (mkdd_profile_disable_mask&16u))) return true;
    if (r->capture_fade && !r->drawing_bottom && !texture && count==6 && v[0].w==1.0f) {
        for (unsigned i=0;i<4;++i)
            r->fade_rgba[i]=color[i]*(i==0?v[0].r:i==1?v[0].g:i==2?v[0].b:v[0].a);
        r->bottom_fade=r->fade_rgba[3]>0.0f;
    }
    if (!r->drawing_bottom) r->readback_valid=false;
    /* The vertex buffer stays bound for the frame. Draws select a range. */
    size_t start=r->used;
    uintptr_t offset=(uintptr_t)v-(uintptr_t)r->arena;
    if(r->xf_active) {
        static const float white[4]={1,1,1,1};
        apply_xf_material(r,u_scale,v_scale,color);
        u_scale=v_scale=1.0f;
        color=white;
    }
    bool resident=r->arena && r->xf_active && !r->bottom_map && !r->bottom_rank &&
        !course_intro && !mirror_menu_background && offset<MKDD_RUN_VERTICES*sizeof(*v) &&
        count<=MKDD_RUN_VERTICES-offset/sizeof(*v) &&
        u_scale==1 && v_scale==1 && color[0]==1 && color[1]==1 && color[2]==1 && color[3]==1;
    if (!resident && (start>r->capacity || count>r->capacity-start)) return false;
    GPU_Primitive_t mode;
    switch (primitive) { case 0x90:mode=GPU_TRIANGLES;break;case 0x98:mode=GPU_TRIANGLE_STRIP;break;
    case 0xa0:mode=GPU_TRIANGLE_FAN;break;default:return false; }
    if(!resident) for (size_t i=0;i<count;i++) {
        if (!isfinite(v[i].x) || !isfinite(v[i].y) ||
            !isfinite(v[i].z) || !isfinite(v[i].w)) return false;
    }
    MkddClipVertex *dst=r->vertices+start;if(!resident)memcpy(dst,v,count*sizeof(*dst));
    size_t lower_start=start+count;
    bool split=false,mirror=false;
    bool tint=color[0]!=1 || color[1]!=1 || color[2]!=1 || color[3]!=1;
    bool scale_uv=u_scale!=1 || v_scale!=1;
    if (!resident && (tint || scale_uv || split || r->drawing_bottom)) {
        for (size_t i=0;i<count;i++) {
            if (tint) {
                dst[i].r*=color[0];dst[i].g*=color[1];dst[i].b*=color[2];dst[i].a*=color[3];
            }
            if (scale_uv) { dst[i].u*=u_scale;dst[i].v*=v_scale; }
            if (split) dst[i].y=2.0f*dst[i].y-dst[i].w;
            if (r->drawing_bottom && !r->xf_active && dst[i].w!=1.0f) dst[i].y*=0.8f;
        }
    }
    if(mirror && texture && (count==6 || count==4)) {
        float xmin=1,xmax=-1,ymin=1,ymax=-1;
        for(unsigned i=0;i<count;i++) {
            if(dst[i].x<xmin)xmin=dst[i].x;
            if(dst[i].x>xmax)xmax=dst[i].x;
            if(dst[i].y<ymin)ymin=dst[i].y;
            if(dst[i].y>ymax)ymax=dst[i].y;
        }
        if(xmax-xmin>1.6f && ymax-ymin>1.5f) {
            r->star_sampler=*texture;
            C3D_TexSetWrap(&r->star_sampler,GPU_REPEAT,GPU_REPEAT);
            r->stars=texture;r->star_count=count;r->star_prim=primitive;
            memcpy(r->star_quad,dst,count*sizeof(*dst));
        }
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
    r->bound_font=font;
    r->bound_low=r->font_low;
    r->bound_high=r->font_high;
    r->bound_constant_alpha=r->font_constant_alpha;
    }
    r->bound_texture=texture;
    }
    size_t first=resident?offset/sizeof(*v):start;
    if(resident)__atomic_fetch_add(&mkdd_run_stats[4],1,__ATOMIC_RELAXED);
    if(mode==GPU_TRIANGLES && count%3u==0) {
        bool ui=!r->xf_active && v[0].w==1.f;
        /* Only consecutive ranges with identical state may share a draw. */
        if(r->batch_count && (r->batch_arena!=resident ||
           r->batch_start+r->batch_count!=first || (r->stereo && ui!=r->batch_ui)))
            flush_draw_batch(r);
        if(!r->batch_count){
            r->batch_start=first;r->batch_ui=ui;r->batch_arena=resident;
        }
        r->batch_count+=count;
    } else {
        flush_draw_batch(r);
        bind_clip_buffer(r,resident);
        submit_views(r,r->eye_clip,mode,first,count,!r->xf_active && v[0].w==1.f);
    }
    if(!resident)r->used=start+count;
    if ((split || mirror) && mkdd_pica_begin_bottom_ui()) {
        MkddClipVertex *lower=r->vertices+lower_start;
        for (size_t i=0;i<count;i++) {
            lower[i]=dst[i];
            if (split) lower[i].y+=2.0f*dst[i].w;
        }
        submit_views(r,r->eye_clip,mode,lower_start,count,true);
        r->used=lower_start+count;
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
static bool draw(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const float color[4],C3D_Tex *texture,float u_scale,float v_scale) {
    return draw_inner(r,primitive,v,count,color,texture,u_scale,v_scale);
}
#include "mkdd_companion.h"
static void draw_stars(MkddPicaFrames *r) {
    MkddPicaRasterState saved=r->last_raster,bg={0,0x18,0x3f0000,0};
    bool valid=r->raster_valid,font=r->font_colors;
    r->font_colors=false;
    mkdd_pica_apply_gx_raster_state(r,&bg);
    MkddClipVertex q[6];
    float phase=(float)(osGetTime()%12000u)/12000.f;
    const float tint[]={.26f,.31f,.46f,1};
    for(unsigned i=0;i<r->star_count;i++) {
        q[i]=r->star_quad[i];q[i].u+=phase;q[i].v-=phase;

        q[i].r=q[i].g=q[i].b=q[i].a=1;
    }
    draw_inner(r,r->star_prim,q,r->star_count,tint,&r->star_sampler,1,1);
    flush_draw_batch(r);
    r->font_colors=font;
    if(valid)mkdd_pica_apply_gx_raster_state(r,&saved);
    else r->raster_valid=false;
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
extern volatile unsigned mkdd_native_course_id;
bool mkdd_pica_native_luigi_submitted(const MkddPicaFrames *r) {
    return r && r->frame_open && native_course.ready && native_course.course_id==mkdd_native_course_id &&
           native_course.last_frame==r->frame_number;
}
int mkdd_pica_native_course_recent(const MkddPicaFrames *r) {
    return r&&native_course.ready&&native_course.course_id==mkdd_native_course_id&&
           r->frame_number-native_course.last_frame<=1u;
}
int mkdd_pica_native_course_active(const float view[12],const float projection[6]) {
    return mkdd_pica_native_luigi(active_frame,view,projection);
}
unsigned mkdd_kart_tree_culls;
int mkdd_kart_draw_outside(unsigned sda,unsigned drawer,unsigned viewport) {
    MkddPicaFrames *r=active_frame;
    if(!r||viewport||!mkdd_pica_native_luigi_submitted(r)||!companion_span(drawer,4))return 0;
    unsigned kart=companion_u(drawer,4),manager=companion_u(sda-23576u,4);
    if(kart>=8||!companion_span(manager,0x68))return 0;
    unsigned info=companion_u(manager+0x38,4);
    if(!companion_span(info,0x2a0)||companion_u(info+0x20,2)!=1||
       kart>=companion_u(info+0x1c,2)||kart==companion_u(info+0x114,2))return 0;
    unsigned control=companion_u(sda-20088u,4),body=companion_u(control+0xa0+4*kart,4);
    if(!companion_span(body,0x140))return 0;
    float x=companion_f(body+0x11c),y=companion_f(body+0x12c),z=companion_f(body+0x13c);
    if(!isfinite(x)||!isfinite(y)||!isfinite(z))return 0;
    /* A deliberately large envelope includes both riders, tires, held items
       and exaggerated animation poses. Only wholly invisible karts are cut. */
    MkddBounds box={{x-900,y-900,z-900},{x+900,y+900,z+900}};
    if(mkdd_extent_pixels(&box,native_course.last_view,native_course.last_projection)!=0.f)return 0;
    ++mkdd_kart_tree_culls;return 1;
}
bool mkdd_pica_native_kart_probe_submitted(const MkddPicaFrames *r) {
    unsigned id=mkdd_native_kart_current_id,slot=mkdd_native_kart_current_slot;
    return r && r->frame_open && id<21 && slot<8 && native_kart_probe_ready[id] &&
           native_kart_probe_frame[slot]==r->frame_number;
}
bool mkdd_pica_native_kart_probe(MkddPicaFrames *r,const float view[12],const float projection[6]) {
    unsigned id=mkdd_native_kart_current_id,slot=mkdd_native_kart_current_slot;
    if (!r || !view || !projection || id>=21 || slot>=8 || !native_course.ready ||
        !mkdd_pica_frame_prepare(r)) return false;
    if (!load_kart_body(id)) return false;
    if (native_kart_probe_frame[slot]==r->frame_number) return true;
    MkddNativeGpuMesh *model=&native_kart_probe[id];
    for (unsigned i=0;i<12;i++) mkdd_native_kart_last_transform[i]=view[i];
    for (unsigned i=0;i<6;i++) mkdd_native_kart_last_transform[12+i]=projection[i];
    static unsigned reports;
    if (reports++<4) {
        char line[256];snprintf(line,sizeof line,"Native kart probe draw: frame=%u position=%.2f/%.2f/%.2f",
                                r->frame_number,view[3],view[7],view[11]);
        mkdd_boot_log(line);
        snprintf(line,sizeof line,"Native kart view: %.5g %.5g %.5g %.5g / %.5g %.5g %.5g %.5g / %.5g %.5g %.5g %.5g",
                 view[0],view[1],view[2],view[3],view[4],view[5],view[6],view[7],view[8],view[9],view[10],view[11]);
        mkdd_boot_log(line);
        snprintf(line,sizeof line,"Native kart projection: %.5g %.5g %.5g %.5g %.5g %.5g",
                 projection[0],projection[1],projection[2],projection[3],projection[4],projection[5]);
        mkdd_boot_log(line);
    }
    flush_draw_batch(r);
    mkdd_bind_xf(r,NULL,0);
    C3D_BindProgram(&native_course.program);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,2);
    C3D_BufInfo *buffer=C3D_GetBufInfo();BufInfo_Init(buffer);
    BufInfo_Add(buffer,model->mesh.vertices,sizeof(MkddNativeVertex),2,0x10);
    /* Mark both structures dirty before the native draw. Merely editing
       Citro3D-owned structures can leave the previous GX VBO bound. */
    C3D_SetAttrInfo(attrs);
    C3D_SetBufInfo(buffer);
    for (unsigned row=0;row<3;row++)
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.view_location+(int)row,
                      view[row*4],view[row*4+1],view[row*4+2],view[row*4+3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location,
                  projection[0],projection[1],projection[2],projection[3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location+1,projection[4],projection[5],0,0);
    C3D_DepthTest(true,GPU_LEQUAL,GPU_WRITE_ALL);C3D_CullFace(GPU_CULL_NONE);
    C3D_AlphaTest(true,GPU_GREATER,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
    C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    C3D_TexEnvInit(C3D_GetTexEnv(1));C3D_TexEnvInit(C3D_GetTexEnv(2));
    unsigned last_texture=UINT32_MAX;
    for (unsigned i=0;i<model->mesh.range_count;i++) {
        MkddNativeRange *range=&model->mesh.ranges[i];
        if(last_texture!=range->texture) {
        last_texture=range->texture;
        const float *uv=model->uv_rect[range->texture];
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.uv_location,uv[0],uv[1],uv[2],uv[3]);
        C3D_TexBind(0,&model->textures[range->texture]);
        }
        if (mkdd_native_kart_probe_enabled!=2) {
            submit_views(r,eye_mesh,GPU_TRIANGLES,range->first,range->count,false);
        }
    }
    __atomic_add_fetch(&mkdd_native_bodies,1,__ATOMIC_RELAXED);
    native_kart_probe_frame[slot]=r->frame_number;
    C3D_BindProgram(&r->program);AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,2,GPU_FLOAT,2);
    BufInfo_Init(buffer);BufInfo_Add(buffer,r->vertices,sizeof(*r->vertices),3,0x210);r->arena_bound=false;
    /* Native draw consumed Citro3D's dirty flags. Mutating the returned
       structures alone does not rebind the original vertex layout/VBO. */
    C3D_SetAttrInfo(attrs);C3D_SetBufInfo(buffer);
    r->material_valid=false;r->raster_valid=false;r->bound_texture=NULL;r->readback_valid=false;
    return true;
}
/* Large sky domes extend beyond the ordinary race camera far plane.
   Preserve projection X/Y and orientation. The sky is at infinity, with
   no translation or depth writes. Three courses embed it in the track. */
static bool embedded_sky(unsigned id,unsigned texture) {
    return texture==1 && (id==0x22 || id==0x2c || id==0x2d);
}
static void submit_course_indices(MkddPicaFrames *r,unsigned first,unsigned count) {
    float depth=r->stereo;
    C3D_FVUnifSet(GPU_VERTEX_SHADER,eye_mesh,-.009f*depth,-4.05f*depth,.018f*depth,0);
    C3D_DrawElements(GPU_TRIANGLES,count,C3D_UNSIGNED_SHORT,native_course.indices+first);
    ++r->submissions;
    if(depth>0&&C3D_FrameDrawOn(r->right)){
        C3D_FVUnifSet(GPU_VERTEX_SHADER,eye_mesh,-.009f*depth,4.05f*depth,.018f*depth,0);
        C3D_DrawElements(GPU_TRIANGLES,count,C3D_UNSIGNED_SHORT,native_course.indices+first);
        ++r->submissions;C3D_FrameDrawOn(r->target);
    }
}
static void draw_course_sky(MkddPicaFrames *r,const float *view,C3D_BufInfo *buffer) {
    bool separate=native_course.sky.mesh.range_count!=0;
    if(!separate && !embedded_sky(native_course.course_id,1))return;
    MkddNativeGpuMesh *model=separate?&native_course.sky:&native_course.gpu;
    BufInfo_Init(buffer);
    BufInfo_Add(buffer,model->mesh.vertices,sizeof(NativeCourseVertex),2,0x10);
    C3D_SetBufInfo(buffer);
    for(int i=0;i<3;i++)
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.view_location+i,view[4*i],view[4*i+1],view[4*i+2],0);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location+1,0.00001f,0,0,0);
    C3D_DepthTest(true,mkdd_native_depth_mode==1?GPU_GEQUAL:GPU_LEQUAL,GPU_WRITE_COLOR);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    for(unsigned i=0;i<model->mesh.range_count;i++){
        const NativeCourseRange *a=&model->mesh.ranges[i];
        if(!separate && !embedded_sky(native_course.course_id,a->texture))continue;
        const float *uv=model->uv_rect[a->texture];
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.uv_location,uv[0],uv[1],uv[2],uv[3]);
        C3D_TexBind(0,&model->textures[a->texture]);
        if(!separate&&native_course.indices)submit_course_indices(r,a->first,a->count);
        else submit_views(r,eye_mesh,GPU_TRIANGLES,a->first,a->count,false);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
    }
    C3D_AlphaTest(true,GPU_GREATER,0);
}
bool mkdd_pica_native_luigi(MkddPicaFrames *r,const float view[12],const float projection[6]) {
    if (!r || !view || !projection || !mkdd_pica_frame_prepare(r)) return false;
    if (native_course.course_id!=mkdd_native_course_id) {
        /* FrameBegin has acquired the GPU queue. Preserve a mesh if this
           command list already references it. */
        if (native_course.ready && native_course.last_frame==r->frame_number) return false;
        native_course_release();
        native_course.course_id=mkdd_native_course_id;
    }
    if (native_course.ready && native_course.last_frame==r->frame_number) return true;
    if (!native_course.ready && !native_course.attempted) {
        native_course.attempted=true;
        if (!native_course_load(mkdd_native_course_id)) {
            native_course.attempted=true;
            native_course.course_id=mkdd_native_course_id;
            mkdd_boot_log("Native course unavailable; using original renderer");
            return false;
        }
        char line[96];
        snprintf(line,sizeof line,"Native course loaded: %s",native_course_names[mkdd_native_course_id]);
        mkdd_boot_log(line);
    }
    if (!native_course.ready) return false;
    /* A sky pass alone cannot replace the GX course. A first matrix can
       belong to a local object. Keep consuming GX until we have a usable view. */
    if(native_course.last_frame!=r->frame_number) {
        unsigned i=0;
        for(;i<native_course.gpu.mesh.range_count;++i) {
            NativeCourseRange *a=&native_course.gpu.mesh.ranges[i];
            if(!a->count || (!native_course.sky.mesh.range_count && embedded_sky(native_course.course_id,a->texture)))continue;
            if(!native_course.bounds || !mkdd_outside(&native_course.bounds[i],view,projection))break;
        }
        if(i==native_course.gpu.mesh.range_count)return false;
    }
    flush_draw_batch(r);
    if (native_course.clear_depth || mkdd_native_depth_mode==2)
        { C3D_RenderTargetClear(r->target,C3D_CLEAR_DEPTH,0,0xffffffu); if(r->stereo)C3D_RenderTargetClear(r->right,C3D_CLEAR_DEPTH,0,0xffffffu); }
    if (mkdd_native_depth_mode==1) {
        { C3D_RenderTargetClear(r->target,C3D_CLEAR_DEPTH,0,0); if(r->stereo)C3D_RenderTargetClear(r->right,C3D_CLEAR_DEPTH,0,0); }
        C3D_DepthMap(true,-1.0f,0.0f);
    }
    mkdd_bind_xf(r,NULL,0);
    C3D_BindProgram(&native_course.program);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);
    AttrInfo_AddLoader(attrs,1,GPU_FLOAT,2);
    C3D_BufInfo *buffer=C3D_GetBufInfo();BufInfo_Init(buffer);
    BufInfo_Add(buffer,native_course.gpu.mesh.vertices,sizeof(NativeCourseVertex),2,0x10);
    /* Mark both structures dirty before the native draw. Merely editing
       Citro3D-owned structures can leave the previous GX VBO bound. */
    C3D_SetAttrInfo(attrs);
    C3D_SetBufInfo(buffer);
    for (unsigned row=0;row<3;row++)
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.view_location+(int)row,
                      view[row*4],view[row*4+1],view[row*4+2],view[row*4+3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location,
                  projection[0],projection[1],projection[2],projection[3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location+1,
                  projection[4],projection[5],0,0);
    /* The original Luigi course pass uses GX_LEQUAL (zmode 0x17).
       Equal-depth course fragments must survive prior depth writes. */
    C3D_DepthTest(!native_course.disable_depth,mkdd_native_depth_mode==1?GPU_GEQUAL:GPU_LEQUAL,
                  native_course.disable_depth?GPU_WRITE_COLOR:GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);
    /* Transparent texels must not cover the road or write depth. */
    C3D_AlphaTest(true,GPU_GREATER,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
    C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);
    C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    C3D_TexEnvInit(C3D_GetTexEnv(1));C3D_TexEnvInit(C3D_GetTexEnv(2));
    if(native_course.sky.mesh.range_count || embedded_sky(native_course.course_id,1)){
        draw_course_sky(r,view,buffer);
        BufInfo_Init(buffer);
        BufInfo_Add(buffer,native_course.gpu.mesh.vertices,sizeof(NativeCourseVertex),2,0x10);
        C3D_SetBufInfo(buffer);
        for(int i=0;i<3;i++)
            C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.view_location+i,view[4*i],view[4*i+1],view[4*i+2],view[4*i+3]);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.projection_location+1,projection[4],projection[5],0,0);
    }
    r->raster_valid=false;
    unsigned last_texture=UINT32_MAX,culled=0;
    MkddPicaRasterState previous={~0u,~0u,~0u,~0u};
    for (unsigned pass=0;pass<2;pass++) {
        for (unsigned i=0;i<native_course.gpu.mesh.range_count;i++) {
            NativeCourseRange *range=&native_course.gpu.mesh.ranges[i];
            if(!native_course.sky.mesh.range_count && embedded_sky(native_course.course_id,range->texture))continue;
            MkddPicaRasterState state=native_course.materials?native_course.materials[i]:(MkddPicaRasterState){0x17,0x4a9,0x3f0000,0};
            bool translucent=(state.blend&1u)!=0;
            if(translucent!=(pass!=0)||(i<32&&!(mkdd_native_range_mask&(1u<<i))))continue;
            if (native_course.bounds && mkdd_outside(&native_course.bounds[i],view,projection)) {
                ++culled;
                continue;
            }
            if(last_texture!=range->texture) {
                last_texture=range->texture;
                const float *uv=native_course.gpu.uv_rect[range->texture];
                C3D_FVUnifSet(GPU_VERTEX_SHADER,native_course.uv_location,uv[0],uv[1],uv[2],uv[3]);
                C3D_TexBind(0,&native_course.gpu.textures[range->texture]);
            }
            if(memcmp(&previous,&state,sizeof state)){
                /* Apply the source material's alpha cutout and blending.
                   Keep depth shared across every native range and guest kart. */
                mkdd_pica_apply_gx_raster_state(r,&state);
                if(native_course.disable_depth)C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
                previous=state;
            }
            if(!native_course.indices)submit_views(r,eye_mesh,GPU_TRIANGLES,range->first,range->count,false);
            else{
                unsigned first=0,count=0;
                for(unsigned j=0;j<native_course.block_count;j++){
                    NativeCourseBlock *b=&native_course.blocks[j];
                    if(b->range!=i)continue;
                    if(mkdd_outside(&b->bounds,view,projection)){
                        if(count)submit_course_indices(r,first,count);
                        count=0;++culled;continue;
                    }
                    if(!count)first=b->first;
                    count+=b->count;
                }
                if(count)submit_course_indices(r,first,count);
            }
        }
    }
    __atomic_add_fetch(&mkdd_culled_ranges,culled,__ATOMIC_RELAXED);
    native_course.last_frame=r->frame_number;
    memcpy(native_course.last_view,view,sizeof native_course.last_view);
    memcpy(native_course.last_projection,projection,sizeof native_course.last_projection);
    if (mkdd_native_depth_mode==1) C3D_DepthMap(true,1.0f,1.0f);
    C3D_BindProgram(&r->program);
    AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);AttrInfo_AddLoader(attrs,2,GPU_FLOAT,2);
    BufInfo_Init(buffer);BufInfo_Add(buffer,r->vertices,sizeof(*r->vertices),3,0x210);r->arena_bound=false;
    C3D_SetAttrInfo(attrs);C3D_SetBufInfo(buffer);
    r->material_valid=false;r->raster_valid=false;r->bound_texture=NULL;r->readback_valid=false;
    return true;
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
/* THPGXYuv2RgbDraw binds I8 units 0/1/2. Do not render just the
   final TEV input, which is a greyscale chroma plane. */
bool mkdd_movie_draw(MkddPicaFrames *r,const MkddGxFifo *f,uint8_t primitive,const MkddClipVertex *v,unsigned n) {
    if(!r || !r->frame_open || !f->memory || r->drawing_bottom || r->xf_active || (n!=4 && n!=6))return false;
    const uint8_t *plane[3];
    for(unsigned k=0;k<3;k++){
        unsigned w=k?304:608,h=k?224:448;
        uint32_t desc=f->bp[0x88+k];
        if((desc&0xffffff)!=((1u<<20)|((h-1)<<10)|(w-1)))return false;
        plane[k]=mkdd_gcn_memory_resolve(f->memory,(f->bp[0x94+k]&0x1fffff)<<5,w*h);
        if(!plane[k])return false;
    }
    if(!r->movie.data){
        if(!C3D_TexInit(&r->movie,512,256,GPU_RGB565))return false;
        C3D_TexSetFilter(&r->movie,GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&r->movie,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
        memset(r->movie.data,0,r->movie.size);
        r->movie_generation=r->frame_number-1;
        mkdd_boot_log("THP three-plane YUV playback active");
    }
    if(r->movie_generation!=r->frame_number){
        uint16_t *out=r->movie.data;
        for(unsigned y=0;y<=224;y++) {
            unsigned row=y==224?223:y;
            for(unsigned x=0;x<=304;x++)
                out[tiled_pixel_index(x,255-y,512)]=mkdd_movie_sample(plane[0],plane[1],plane[2],x==304?303:x,row,304);
        }
        GSPGPU_FlushDataCache(out,r->movie.size);
        r->movie_generation=r->frame_number;
    }
    MkddClipVertex quad[6];
    memcpy(quad,v,n*sizeof(*v));
    for(unsigned i=0;i<n;i++)quad[i].r=quad[i].g=quad[i].b=quad[i].a=1;
    const float white[]={1,1,1,1};
    return draw(r,primitive,quad,n,white,&r->movie,304.f/512,224.f/256);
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
/* A GX address can be reused or overwritten between two draws. Match the
   original compressed bytes before reusing the GPU texture, including when
   the RGBA decode cache has evicted its entry. */
bool mkdd_pica_draw_cached_cmpr(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,
    size_t count,const uint8_t *source,unsigned size,unsigned address,unsigned width,unsigned height,
    unsigned sampler) {
    if (!r || !source || !r->frame_open) return false;
    unsigned w=next_power(width),h=next_power(height);
    bool reduced=r->low_detail && width>=128 && height>=128 && (width>=256 || height>=256) && width==w && height==h &&
                 !r->font_colors;
    for (TexNode *n=r->source_bins[source_bin(address)];n;n=n->source_next) {
        if (n->cmpr_size!=size || n->cmpr_address!=address || n->width!=width ||
            n->height!=height || n->sampler!=sampler || n->texture.width!=(w>>reduced) ||
            n->texture.height!=(h>>reduced) || memcmp(n->cmpr_source,source,size)) continue;
        n->last_frame=r->frame_number;
        const float white[4]={1,1,1,1};
        return draw(r,primitive,v,count,white,&n->texture,(float)width/w,(float)height/h);
    }
    return false;
}

void mkdd_pica_remember_cmpr(MkddPicaFrames *r,const uint8_t *source,unsigned size,unsigned address,uint64_t revision) {
    if (!source || !size || size>131072 || !r->bound_texture) return;
    for (TexNode *n=r->textures;n;n=n->next) {
        if (&n->texture!=r->bound_texture || n->revision!=revision) continue;
        if (n->cmpr_source || r->cmpr_cache_bytes+size>1024u*1024u ||
            linearSpaceFree()<size+4u*1024u*1024u) return;
        n->cmpr_source=linearAlloc(size);
        if (!n->cmpr_source) return;
        memcpy(n->cmpr_source,source,size);
        n->cmpr_size=size;n->cmpr_address=address;r->cmpr_cache_bytes+=size;
        unsigned bucket=source_bin(address);
        n->source_next=r->source_bins[bucket];
        r->source_bins[bucket]=n;
        return;
    }
}
bool mkdd_pica_draw_textured(MkddPicaFrames *r,uint8_t primitive,const MkddClipVertex *v,size_t count,const uint8_t *rgba,unsigned width,unsigned height,unsigned wrap_s,unsigned wrap_t,unsigned mag_filter,unsigned min_filter,uint64_t revision,bool already_reduced) {
    if (!r || !r->frame_open || !v || !rgba || !width || !height || width>1024 || height>1024 || !count) return false;
    unsigned w=next_power(width),h=next_power(height);
    unsigned step=r->low_detail && !already_reduced && revision && width>=128 && height>=128 && (width>=256 || height>=256) &&
                  width==w && height==h && !r->font_colors ? 2u : 1u;
    unsigned upload_width=width/step,upload_height=height/step;
    w/=step;h/=step;
    unsigned sampler=wrap_s|(wrap_t<<2)|(mag_filter<<4)|(min_filter<<5);
    const float white[4]={1,1,1,1};
    unsigned revision_slot=(unsigned)revision&255u;
    if (revision) {
        TexNode *hint=r->texture_revision_hint[revision_slot];
        if (hint && hint->revision==revision && hint->width==width &&
            hint->height==height && hint->sampler==sampler &&
            hint->texture.width==w && hint->texture.height==h) {
            hint->last_frame=r->frame_number;
            return draw(r,primitive,v,count,white,&hint->texture,
                        (float)upload_width/w,(float)upload_height/h);
        }
        for (TexNode *cached=r->textures;cached;cached=cached->next) {
            if (cached->revision==revision && cached->width==width &&
                cached->height==height && cached->sampler==sampler &&
                cached->texture.width==w && cached->texture.height==h) {
                cached->last_frame=r->frame_number;
                r->texture_revision_hint[revision_slot]=cached;
                return draw(r,primitive,v,count,white,&cached->texture,(float)upload_width/w,(float)upload_height/h);
            }
        }
    }
    /* Pixel-by-pixel dedupe is expensive on CPU; only enable when explicitly
       requested. Revision/address caches handle the common case. */
    static int pixel_dedupe=-1;
    if (pixel_dedupe<0) { FILE *f=fopen("sdmc:/3ds/mkdd/config/tex-pixel-dedupe.debug","rb"); pixel_dedupe=f?1:0; if(f) fclose(f); }
    if (pixel_dedupe) {
    for (TexNode *cached=r->textures;step==1 && cached;cached=cached->next) {
        if (cached->width==width && cached->height==height &&
            cached->sampler==sampler && cached->texture.width==w && cached->texture.height==h &&
            texture_matches(cached,rgba,w,h)) {
            unsigned old_slot=(unsigned)cached->revision&255u;
            if (r->texture_revision_hint[old_slot]==cached)
                r->texture_revision_hint[old_slot]=NULL;
            cached->revision=revision;
            if (revision) r->texture_revision_hint[revision_slot]=cached;
            cached->last_frame=r->frame_number;
            return draw(r,primitive,v,count,white,&cached->texture,(float)width/w,(float)height/h);
        }
    }
    }
    TexNode *node=calloc(1,sizeof(*node));
    /* Large textures put the most pressure on the shared linear heap.
       Keep small textures at full precision and preserve alpha on both paths. */
    GPU_TEXCOLOR preferred=(size_t)w*h>=(r->low_detail && !r->font_colors?65536u:262144u) ? GPU_RGBA4 : GPU_RGBA8;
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
    /* Extend the border into the padded allocation so linear filtering at
       the logical GX texture edge cannot sample black padding. */
    static const unsigned morton_x[8]={0,1,4,5,16,17,20,21};
    static const unsigned morton_y[8]={0,2,8,10,32,34,40,42};
    for (unsigned y=0;y<h;y++) {
        unsigned row=h-1u-y;
        size_t row_base=(size_t)(row/8u)*w*8u+morton_y[row&7u];
        unsigned source_y=y<upload_height?y:upload_height-1u;
        const uint8_t *src_row=rgba+(size_t)source_y*step*width*4u;
        for (unsigned x=0;x<w;x++) {
        /* GX decode starts at the top; PICA texture memory starts at the bottom. */
        size_t index=row_base+(x/8u)*64u+morton_x[x&7u];
        unsigned source_x=x<upload_width?x:upload_width-1u;
        const uint8_t *s=src_row+source_x*step*4u;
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
    node->next=r->textures;r->textures=node;
    r->texture_cache_bytes+=node->texture.size;
    if (revision) r->texture_revision_hint[revision_slot]=node;
    return true;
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
/* Distribution of intervals between completed submissions containing draws.
   Ignore readback segments and empty frames. Publish every 32 intervals. */
uint32_t mkdd_frame_stats_us[5];
static void record_draw_interval(void) {
    static u64 last;
    static uint32_t samples[32], count;
    u64 now=svcGetSystemTick(), ticks=now-last;
    if (last) {
        samples[count++]=(uint32_t)(ticks*1000000ull/SYSCLOCK_ARM11);
        if (count==32) {
            uint64_t sum=0;
            for (unsigned i=0;i<count;i++) {
                uint32_t current=samples[i];
                sum+=current;
                unsigned j=i;
                while (j && samples[j-1]>current) {
                    samples[j]=samples[j-1];
                    --j;
                }
                samples[j]=current;
            }
            uint32_t stats[]={sum/32,(samples[15]+(uint64_t)samples[16])/2,samples[30],samples[31],samples[0]};
            for (unsigned i=0;i<5;i++)
                __atomic_store_n(&mkdd_frame_stats_us[i],stats[i],__ATOMIC_RELAXED);
            count=0;
        }
    }
    last=now;
}
void mkdd_pica_frame_end(MkddPicaFrames *r) {
    if (!r || !r->frame_open) return;
    if(!r->bottom_used && !r->hold_black && r->wipe_alpha<1.f)companion_idle(r);
    /* Clear the previous bottom target once on transition to a top-only
       scene. Never issue a second copy of a title, options or record draw. */
    if (!r->bottom_used && r->bottom && r->bottom_was_used) {
        flush_draw_batch(r);
        C3D_RenderTargetClear(r->bottom,C3D_CLEAR_ALL,0,0xffffffu);
        C3D_FrameDrawOn(r->bottom);
        C3D_FrameDrawOn(r->target);
    }
    /* An opaque exit stays opaque on leftover race HUD frames. Release
       the latch only after the HUD is retired or a new scene draws. */
    if (!r->race_layer)r->hold_black=false;
    if (r->bottom_used && r->race_layer) {
        if (r->wipe_alpha>=1.f)r->hold_black=true;
        if (r->hold_black)r->wipe_alpha=1.f;
        if (r->wipe_alpha>0.f && (!r->bottom_fade || r->fade_rgba[3]<r->wipe_alpha)) {
            r->bottom_fade=true;
            r->fade_rgba[0]=r->fade_rgba[1]=r->fade_rgba[2]=0.f;
            r->fade_rgba[3]=r->wipe_alpha;
        }
    }
    r->bottom_was_used=r->bottom_used;
    if(r->bottom_used && r->bottom_fade && r->fade_rgba[3]>=1.f &&
       r->fade_rgba[0]==0 && r->fade_rgba[1]==0 && r->fade_rgba[2]==0) {
        flush_draw_batch(r);
        C3D_RenderTargetClear(r->bottom,C3D_CLEAR_ALL,0,0xffffffu);
        C3D_FrameDrawOn(r->bottom);C3D_FrameDrawOn(r->target);
    } else if (r->bottom_used && r->bottom_fade && mkdd_pica_begin_bottom_ui()) {
        const MkddPicaRasterState fade_state={0,0x4a9,0x3f0000,0};
        const MkddClipVertex quad[]={
            {-1,-1,-0.5f,1,1,1,1,1,0,0},{1,-1,-0.5f,1,1,1,1,1,0,0},
            {1,1,-0.5f,1,1,1,1,1,0,0},{-1,-1,-0.5f,1,1,1,1,1,0,0},
            {1,1,-0.5f,1,1,1,1,1,0,0},{-1,1,-0.5f,1,1,1,1,1,0,0}};
        mkdd_pica_apply_gx_raster_state(r,&fade_state);
        draw(r,0x90,quad,6,r->fade_rgba,NULL,1,1);
        mkdd_pica_end_bottom_ui();
    }
    active_frame=NULL;
    flush_draw_batch(r);
    flush_gpu_inputs(r);
    __atomic_add_fetch(&g_mkdd_pica_submissions,r->submissions,__ATOMIC_RELAXED);
    C3D_FrameEnd(GX_CMDLIST_FLUSH);r->frame_open=false;
    if (r->submissions) record_draw_interval();
    __atomic_store_n(&g_mkdd_profile_cpu_us,(uint32_t)(C3D_GetProcessingTime()*1000.0f),__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_profile_gpu_us,(uint32_t)(C3D_GetDrawingTime()*1000.0f),__ATOMIC_RELAXED);
    if ((r->frame_number&127u)==0) {
        char line[192];
        snprintf(line,sizeof line,
                 "PICA frame %u: cpu_ms=%.3f prev_gpu_ms=%.3f cmd_fraction=%.4f submissions=%lu linear_free=%lu",
                 r->frame_number,C3D_GetProcessingTime(),C3D_GetDrawingTime(),
                 C3D_GetCmdBufUsage(),(unsigned long)r->submissions,
                 (unsigned long)linearSpaceFree());
        mkdd_boot_log(line);
    }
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
    if(r->stereo)C3D_RenderTargetDetachOutput(r->right);
    C3D_RenderTargetDetachOutput(r->target);
    if (r->bottom) C3D_RenderTargetDetachOutput(r->bottom);
    C3D_FrameEnd(GX_CMDLIST_FLUSH);
    C3D_RenderTargetSetOutput(r->target,GFX_TOP,GFX_LEFT,TRANSFER_FLAGS);
    if(r->stereo)C3D_RenderTargetSetOutput(r->right,GFX_TOP,GFX_RIGHT,TRANSFER_FLAGS);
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
    if(r->movie.data)C3D_TexDelete(&r->movie);
    C3D_FrameSync();
    if(r->arena)linearFree(r->arena);
    for(unsigned d=0;d<128;d++) {
        free_packed_driver(&roster[d].model);
        for(unsigned i=0;i<64;i++) if(roster[d].state[i]==1) C3D_TexDelete(&roster[d].textures[i]);
    }
    if (driver_program_ready) { shaderProgramFree(&driver_program); driver_program_ready=false; }
    if (driver_shader) { DVLB_Free(driver_shader); driver_shader=NULL; }
    for (unsigned i=0;i<21;i++) if (native_kart_probe_ready[i]) {
        mkdd_native_gpu_mesh_free(&native_kart_probe[i]);native_kart_probe_ready[i]=false;
    }
    if (native_course.ready) native_course_release();
    while (r->textures) { TexNode *next=r->textures->next;C3D_TexDelete(&r->textures->texture);linearFree(r->textures->cmpr_source);free(r->textures);r->textures=next; }
    if (r->vertices) linearFree(r->vertices);
    if (r->readback) linearFree(r->readback);
    if(r->right)C3D_RenderTargetDelete(r->right);
    if(r->stereo)gfxSet3D(false);
    if (r->target) C3D_RenderTargetDelete(r->target);
    if (r->bottom) C3D_RenderTargetDelete(r->bottom);
    /* Citro3D retains the address of the bound program and cannot bind NULL.
       Keep that storage alive until process exit. */
    if (r->program_ready) return;
    if (r->shader) DVLB_Free(r->shader);
    free(r);
}
