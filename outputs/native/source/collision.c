#include "collision.h"
#include "config.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(mkdd_collision_vertex) == 12, "collision vertex layout mismatch");
_Static_assert(sizeof(mkdd_collision_face) == 16, "collision face layout mismatch");

void mkdd_collision_free(mkdd_collision_mesh *mesh) {
    if (!mesh) return;
    free(mesh->vertices);
    free(mesh->faces);
    free(mesh->bounds);
    memset(mesh, 0, sizeof(*mesh));
}

bool mkdd_collision_load(mkdd_collision_mesh *mesh, const char *asset_path) {
    if (!mesh || !asset_path) return false;
    memset(mesh, 0, sizeof(*mesh));
    FILE *f = mkdd_asset_open(asset_path);
    if (!f) return false;
    unsigned char magic[4];
    uint32_t header[3];
    bool ok = fread(magic, 1, 4, f) == 4 && memcmp(magic, "MK3C", 4) == 0 &&
              fread(header, sizeof(uint32_t), 3, f) == 3 && header[0] == 1 &&
              header[1] > 0 && header[1] <= 100000 && header[2] > 0 && header[2] <= 100000;
    if (ok) {
        mesh->vertex_count = header[1]; mesh->face_count = header[2];
        mesh->vertices = malloc((size_t)mesh->vertex_count * sizeof(*mesh->vertices));
        mesh->faces = malloc((size_t)mesh->face_count * sizeof(*mesh->faces));
        ok = mesh->vertices && mesh->faces &&
             fread(mesh->vertices, sizeof(*mesh->vertices), mesh->vertex_count, f) == mesh->vertex_count &&
             fread(mesh->faces, sizeof(*mesh->faces), mesh->face_count, f) == mesh->face_count &&
             fgetc(f) == EOF && !ferror(f);
    }
    if (ok) {
        for (uint32_t i = 0; i < mesh->vertex_count; ++i) {
            const mkdd_collision_vertex *v = &mesh->vertices[i];
            if (!isfinite(v->x) || !isfinite(v->y) || !isfinite(v->z)) { ok = false; break; }
        }
        for (uint32_t i = 0; ok && i < mesh->face_count; ++i) {
            const mkdd_collision_face *face = &mesh->faces[i];
            if (face->a >= mesh->vertex_count || face->b >= mesh->vertex_count || face->c >= mesh->vertex_count) ok = false;
        }
    }
    fclose(f);
    if (!ok) mkdd_collision_free(mesh);
    else {
        /* Optional broad phase: preserves the same triangle tests if allocation fails. */
        mesh->bounds=malloc((size_t)mesh->face_count*sizeof(*mesh->bounds));
        if (mesh->bounds) for (uint32_t i=0;i<mesh->face_count;i++) {
            const mkdd_collision_face *face=&mesh->faces[i];
            const mkdd_collision_vertex *a=&mesh->vertices[face->a],*b=&mesh->vertices[face->b],*c=&mesh->vertices[face->c];
            mesh->bounds[i]=(mkdd_collision_bounds){fminf(a->x,fminf(b->x,c->x)),fmaxf(a->x,fmaxf(b->x,c->x)),
                                                     fminf(a->z,fminf(b->z,c->z)),fmaxf(a->z,fmaxf(b->z,c->z))};
        }
    }
    return ok;
}

bool mkdd_collision_ground(const mkdd_collision_mesh *mesh, float x, float z,
                           float min_y, float max_y, float *out_y, uint8_t *out_surface) {
    if (!mesh || !mesh->vertices || !mesh->faces || !out_y || !isfinite(x) || !isfinite(z) ||
        !isfinite(min_y) || !isfinite(max_y) || min_y > max_y) return false;
    bool found = false; float best = min_y;
    for (uint32_t i = 0; i < mesh->face_count; ++i) {
        const mkdd_collision_face *f = &mesh->faces[i];
        const mkdd_collision_vertex *a = &mesh->vertices[f->a], *b = &mesh->vertices[f->b], *c = &mesh->vertices[f->c];
        float xmin,xmax,zmin,zmax;
        if (mesh->bounds) {
            const mkdd_collision_bounds *bounds=&mesh->bounds[i];
            xmin=bounds->min_x;xmax=bounds->max_x;zmin=bounds->min_z;zmax=bounds->max_z;
        } else {
            xmin=fminf(a->x,fminf(b->x,c->x));xmax=fmaxf(a->x,fmaxf(b->x,c->x));
            zmin=fminf(a->z,fminf(b->z,c->z));zmax=fmaxf(a->z,fmaxf(b->z,c->z));
        }
        if (x < xmin - 0.001f || x > xmax + 0.001f || z < zmin - 0.001f || z > zmax + 0.001f) continue;
        float det = (b->z-c->z)*(a->x-c->x) + (c->x-b->x)*(a->z-c->z);
        if (fabsf(det) < 0.0001f) continue;
        float u = ((b->z-c->z)*(x-c->x) + (c->x-b->x)*(z-c->z))/det;
        float v = ((c->z-a->z)*(x-c->x) + (a->x-c->x)*(z-c->z))/det;
        float w = 1.0f-u-v;
        if (u < -0.00001f || v < -0.00001f || w < -0.00001f) continue;
        float y = u*a->y + v*b->y + w*c->y;
        if (y < min_y || y > max_y || (found && y <= best)) continue;
        best = y; found = true;
        if (out_surface) *out_surface = f->surface;
    }
    if (found) *out_y = best;
    return found;
}
