#include "course_renderer.h"
#include "config.h"
#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <tex3ds.h>
#include <stdint.h>
#include <stdio.h>

extern const unsigned char course_shader_data[];
extern const unsigned int course_shader_size;
static DVLB_s *shader;
static shaderProgram_s program;
static C3D_RenderTarget *target;
static C3D_RenderTarget *target_right;
static int projection_location, view_location;
static bool initialized;
#define MAX_COURSE_TEXTURES 64
static C3D_Tex textures[MAX_COURSE_TEXTURES];
static bool texture_loaded[MAX_COURSE_TEXTURES];
static C3D_Tex kart_texture;
static bool kart_texture_loaded;
static C3D_Tex tire_textures[2];
static bool tire_texture_loaded[2];
#define MAX_DRIVER_TEXTURES 16
static C3D_Tex driver_textures[MAX_DRIVER_TEXTURES];
static bool driver_texture_loaded[MAX_DRIVER_TEXTURES];
#define TRANSFER_FLAGS (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

void course_renderer_set_texture_dir(const char *directory) {
    if (!directory) return;
    for (unsigned i=0;i<MAX_COURSE_TEXTURES;i++) {
        if (texture_loaded[i]) { C3D_TexDelete(&textures[i]); texture_loaded[i]=false; }
        char path[160];
        if (snprintf(path,sizeof(path),"%s/%03u.t3x",directory,i)>=(int)sizeof(path)) continue;
        FILE *f=mkdd_asset_open(path);
        if (!f) continue;
        Tex3DS_Texture imported=Tex3DS_TextureImportStdio(f,&textures[i],NULL,false);
        fclose(f);
        if (!imported) continue;
        Tex3DS_TextureFree(imported);
        C3D_TexSetFilter(&textures[i],GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&textures[i],GPU_REPEAT,GPU_REPEAT);
        texture_loaded[i]=true;
    }
}
void course_renderer_set_driver_texture_dir(const char *directory) {
    if (!directory) return;
    for (unsigned i=0;i<MAX_DRIVER_TEXTURES;i++) {
        if (driver_texture_loaded[i]) { C3D_TexDelete(&driver_textures[i]); driver_texture_loaded[i]=false; }
        char path[160];
        if (snprintf(path,sizeof(path),"%s/%03u.t3x",directory,i)>=(int)sizeof(path)) continue;
        FILE *f=mkdd_asset_open(path);
        if (!f) continue;
        Tex3DS_Texture imported=Tex3DS_TextureImportStdio(f,&driver_textures[i],NULL,false);
        fclose(f);
        if (!imported) continue;
        Tex3DS_TextureFree(imported);
        C3D_TexSetFilter(&driver_textures[i],GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&driver_textures[i],GPU_REPEAT,GPU_REPEAT);
        driver_texture_loaded[i]=true;
    }
}

bool course_renderer_init(void) {
    shader=DVLB_ParseFile((u32 *)(uintptr_t)course_shader_data,course_shader_size);
    if (!shader) return false;
    shaderProgramInit(&program);
    if (R_FAILED(shaderProgramSetVsh(&program,&shader->DVLE[0]))) { shaderProgramFree(&program);DVLB_Free(shader);shader=NULL;return false; }
    projection_location=shaderInstanceGetUniformLocation(program.vertexShader,"projection");
    view_location=shaderInstanceGetUniformLocation(program.vertexShader,"modelView");
    target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    target_right=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    if (!target || !target_right || projection_location<0 || view_location<0) { if (target) C3D_RenderTargetDelete(target);if (target_right) C3D_RenderTargetDelete(target_right); target=NULL;target_right=NULL;shaderProgramFree(&program);DVLB_Free(shader);shader=NULL;return false; }
    C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,TRANSFER_FLAGS);
    C3D_RenderTargetSetOutput(target_right,GFX_TOP,GFX_RIGHT,TRANSFER_FLAGS);
    course_renderer_set_texture_dir("textures/mario-circuit-runtime");
    FILE *kart_file=mkdd_asset_open("karts/converted/mario/textures-runtime/000.t3x");
    if (kart_file) {
        Tex3DS_Texture imported=Tex3DS_TextureImportStdio(kart_file,&kart_texture,NULL,false);
        fclose(kart_file);
        if (imported) {
            Tex3DS_TextureFree(imported);
            C3D_TexSetFilter(&kart_texture,GPU_LINEAR,GPU_LINEAR);
            C3D_TexSetWrap(&kart_texture,GPU_REPEAT,GPU_REPEAT);
            kart_texture_loaded=true;
        }
    }
    for (unsigned i=0;i<2;i++) {
        char path[96];snprintf(path,sizeof(path),"karts/converted/mario/tire-%c/textures-runtime/000.t3x",i==0?'l':'r');
        FILE *f=mkdd_asset_open(path);if (!f) continue;
        Tex3DS_Texture imported=Tex3DS_TextureImportStdio(f,&tire_textures[i],NULL,false);fclose(f);
        if (!imported) continue;
        Tex3DS_TextureFree(imported);C3D_TexSetFilter(&tire_textures[i],GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&tire_textures[i],GPU_REPEAT,GPU_REPEAT);tire_texture_loaded[i]=true;
    }
    initialized=true;
    return true;
}

bool course_renderer_draw(const mkdd_course_mesh *mesh,const mkdd_course_route *route,
                          const mkdd_course_mesh *kart,const mkdd_course_mesh *tire_l,
                          const mkdd_course_mesh *tire_r,const mkdd_course_mesh *driver,
                          const mkdd_kart_prototype *state,float orbit,float height,bool rear_view,
                          bool right_eye,float eye_separation) {
    if (!initialized || !mesh || !mesh->vertices || !mesh->vertex_count || !route || !route->starts || !route->start_count) return false;
    C3D_RenderTarget *eye_target=right_eye ? target_right : target;
    C3D_RenderTargetClear(eye_target,C3D_CLEAR_ALL,0x446688FF,0);
    C3D_FrameDrawOn(eye_target);
    C3D_BindProgram(&program);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,2);AttrInfo_AddFixed(attrs,2);
    C3D_FixedAttribSet(2,0.8f,0.8f,0.8f,1.0f);
    C3D_BufInfo *buffer=C3D_GetBufInfo();BufInfo_Init(buffer);
    BufInfo_Add(buffer,mesh->vertices,sizeof(mkdd_mesh_vertex),2,0x10);
    C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    C3D_Mtx projection,view;
    Mtx_PerspStereoTilt(&projection,C3D_AngleFromDegrees(60.0f),C3D_AspectRatioTop,
                        10.0f,60000.0f,right_eye ? eye_separation : -eye_separation,1400.0f,false);
    const mkdd_start_point *s=&route->starts[0];
    float fx=(float)s->rotation[0]*0.0001f, fz=(float)s->rotation[2]*0.0001f;
    if (fx*fx+fz*fz<0.01f) { fx=0.0f;fz=1.0f; }
    mkdd_collision_vertex pos=s->position;
    if (state && state->on_ground) { pos=state->position;fx=sinf(state->heading);fz=cosf(state->heading); }
    float cs=cosf(orbit), sn=sinf(orbit), ox=fx*cs+fz*sn, oz=fz*cs-fx*sn;
    C3D_FVec eye=FVec3_New(pos.x-ox*1000.0f,pos.y+height,pos.z-oz*1000.0f);
    C3D_FVec at=FVec3_New(pos.x+fx*500.0f,pos.y,pos.z+fz*500.0f);
    if (rear_view && state && state->on_ground) {
        eye=FVec3_New(pos.x+fx*700.0f,pos.y+350.0f,pos.z+fz*700.0f);
        at=FVec3_New(pos.x-fx*450.0f,pos.y+130.0f,pos.z-fz*450.0f);
    }
    Mtx_LookAt(&view,eye,at,FVec3_New(0.0f,1.0f,0.0f),false);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection_location,&projection);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,view_location,&view);
    int bound_course_texture=-1;
    bool bound_course_textured=false;
    for (uint32_t i=0;i<mesh->range_count;i++) {
        const mkdd_mesh_range *range=&mesh->ranges[i];
        bool have_texture=range->texture<MAX_COURSE_TEXTURES && texture_loaded[range->texture];
        int texture_key=have_texture ? (int)range->texture : -1;
        if (texture_key!=bound_course_texture || have_texture!=bound_course_textured) {
            if (have_texture) {
                C3D_TexBind(0,&textures[range->texture]);
                C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);
            } else {
                C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
            }
            C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
            bound_course_texture=texture_key;
            bound_course_textured=have_texture;
        }
        C3D_DrawArrays(GPU_TRIANGLES,range->first,range->count);
    }
    if (kart && kart->vertices && kart->vertex_count) {
        C3D_Mtx kart_view;
        Mtx_Copy(&kart_view,&view);
        Mtx_Translate(&kart_view,pos.x,pos.y,pos.z,true);
        Mtx_RotateY(&kart_view,atan2f(fx,fz),true);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,view_location,&kart_view);
        BufInfo_Init(buffer);
        BufInfo_Add(buffer,kart->vertices,sizeof(mkdd_mesh_vertex),2,0x10);
        int bound_kart_textured=-1;
        for (uint32_t i=0;i<kart->range_count;i++) {
            const mkdd_mesh_range *range=&kart->ranges[i];
            int textured=(kart_texture_loaded && range->texture==0) ? 1 : 0;
            if (textured!=bound_kart_textured) {
                if (textured) {
                    C3D_TexBind(0,&kart_texture);
                    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);
                } else C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
                C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
                bound_kart_textured=textured;
            }
            C3D_DrawArrays(GPU_TRIANGLES,range->first,range->count);
        }
    }
    const mkdd_course_mesh *tires[2]={tire_l,tire_r};
    for (unsigned side=0;side<2;side++) {
        const mkdd_course_mesh *wheel=tires[side];
        if (!wheel || !wheel->vertices || !wheel->vertex_count) continue;
        for (unsigned axle=0;axle<2;axle++) {
            C3D_Mtx wheel_view;Mtx_Copy(&wheel_view,&view);
            Mtx_Translate(&wheel_view,pos.x,pos.y,pos.z,true);
            Mtx_RotateY(&wheel_view,atan2f(fx,fz),true);
            /* Provisional offsets based on the supplied Red Fire model. */
            Mtx_Translate(&wheel_view,side==0?-62.0f:62.0f,33.1f,axle==0?-70.0f:75.0f,true);
            if (state) Mtx_RotateX(&wheel_view,state->wheel_angle,true);
            C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,view_location,&wheel_view);
            BufInfo_Init(buffer);BufInfo_Add(buffer,wheel->vertices,sizeof(mkdd_mesh_vertex),2,0x10);
            int bound_tire_textured=-1;
            for (uint32_t i=0;i<wheel->range_count;i++) {
                const mkdd_mesh_range *range=&wheel->ranges[i];
                int textured=(tire_texture_loaded[side] && range->texture==0) ? 1 : 0;
                if (textured!=bound_tire_textured) {
                    if (textured) {
                        C3D_TexBind(0,&tire_textures[side]);
                        C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);
                    } else C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
                    C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
                    bound_tire_textured=textured;
                }
                C3D_DrawArrays(GPU_TRIANGLES,range->first,range->count);
            }
        }
    }
    if (driver && driver->vertices && driver->vertex_count) {
        C3D_Mtx driver_view;
        Mtx_Copy(&driver_view,&view);
        /* Temporary display position: not a final kart seat attachment. */
        Mtx_Translate(&driver_view,pos.x,pos.y+120.0f,pos.z,true);
        Mtx_RotateY(&driver_view,atan2f(fx,fz),true);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,view_location,&driver_view);
        BufInfo_Init(buffer); BufInfo_Add(buffer,driver->vertices,sizeof(mkdd_mesh_vertex),2,0x10);
        int bound_driver_texture=-1;
        for (uint32_t i=0;i<driver->range_count;i++) {
            const mkdd_mesh_range *range=&driver->ranges[i];
            int texture_key=(range->texture<MAX_DRIVER_TEXTURES && driver_texture_loaded[range->texture]) ? (int)range->texture : -1;
            if (texture_key!=bound_driver_texture) {
                if (texture_key>=0) {
                    C3D_TexBind(0,&driver_textures[range->texture]);
                    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,0,0);
                } else C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
                C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
                bound_driver_texture=texture_key;
            }
            C3D_DrawArrays(GPU_TRIANGLES,range->first,range->count);
        }
    }
    return true;
}
C3D_RenderTarget *course_renderer_target(bool right_eye) { return right_eye ? target_right : target; }
void course_renderer_exit(void) {
    if (!initialized) return;
    for (unsigned i=0;i<MAX_COURSE_TEXTURES;i++) if (texture_loaded[i]) { C3D_TexDelete(&textures[i]);texture_loaded[i]=false; }
    if (kart_texture_loaded) { C3D_TexDelete(&kart_texture);kart_texture_loaded=false; }
    for (unsigned i=0;i<2;i++) if (tire_texture_loaded[i]) { C3D_TexDelete(&tire_textures[i]);tire_texture_loaded[i]=false; }
    for (unsigned i=0;i<MAX_DRIVER_TEXTURES;i++) if (driver_texture_loaded[i]) { C3D_TexDelete(&driver_textures[i]);driver_texture_loaded[i]=false; }
    C3D_RenderTargetDelete(target);C3D_RenderTargetDelete(target_right);shaderProgramFree(&program);DVLB_Free(shader);
    initialized=false;target=NULL;target_right=NULL;shader=NULL;
}
