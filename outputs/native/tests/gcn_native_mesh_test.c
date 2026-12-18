#include "gcn_native_mesh.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_file(const char *path) {
    FILE *f=fopen(path,"rb");assert(f);
    MkddNativeMesh mesh={0};
    assert(mkdd_native_mesh_read(f,&mesh,malloc,free));
    assert(mesh.range_count && mesh.vertex_count);
    mkdd_native_mesh_free(&mesh,free);
    assert(!mesh.vertices && !mesh.ranges);
    fclose(f);
}
static void check_bad(int bad_range,int bad_vertex,int trailing) {
    FILE *f=tmpfile();assert(f);
    const uint32_t header[3]={1,1,3};
    MkddNativeRange range={0,0,0,0,3};
    MkddNativeVertex vertices[3]={{0}};
    if (bad_range) range.count=6;
    if (bad_vertex) vertices[0].x=NAN;
    fwrite("MK3M",1,4,f);fwrite(header,sizeof(header),1,f);
    fwrite(&range,sizeof(range),1,f);fwrite(vertices,sizeof(vertices),1,f);
    if (trailing) fputc(1,f);
    rewind(f);
    MkddNativeMesh mesh={0};
    assert(!mkdd_native_mesh_read(f,&mesh,malloc,free));
    assert(!mesh.vertices && !mesh.ranges);
    fclose(f);
}
int main(int argc,char **argv) {
    for (int i=1;i<argc;i++) check_file(argv[i]);
    check_bad(1,0,0);check_bad(0,1,0);check_bad(0,0,1);
    puts("Native mesh loader: real assets and malformed inputs passed");
    return 0;
}
