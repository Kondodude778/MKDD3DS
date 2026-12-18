#include "gcn_native_animation.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc,char **argv) {
    assert(argc==3);
    FILE *mesh_file=fopen(argv[1],"rb");assert(mesh_file);
    MkddNativeMesh mesh={0};
    assert(mkdd_native_mesh_read(mesh_file,&mesh,malloc,free));fclose(mesh_file);
    FILE *clip=fopen(argv[2],"rb");assert(clip);
    MkddNativeAnimation anim={0};
    assert(!mkdd_native_animation_open(clip,mesh.vertex_count+1,&anim));
    assert(mkdd_native_animation_open(clip,mesh.vertex_count,&anim));
    MkddNativeVertex *frame=malloc((size_t)anim.vertex_count*sizeof(*frame));assert(frame);
    assert(mkdd_native_animation_frame(&anim,0,frame,anim.vertex_count));
    assert(mkdd_native_animation_frame(&anim,anim.frame_count-1,frame,anim.vertex_count));
    assert(!mkdd_native_animation_frame(&anim,anim.frame_count,frame,anim.vertex_count));
    assert(!mkdd_native_animation_frame(&anim,0,frame,anim.vertex_count-1));
    free(frame);fclose(clip);mkdd_native_mesh_free(&mesh,free);
    puts("Native animation stream: first/last frames and bounds passed");return 0;
}
