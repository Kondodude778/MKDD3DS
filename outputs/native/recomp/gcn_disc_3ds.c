#include "gcn_disc_3ds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The host and 3DS implementations supply the same checked asset opener. */
extern FILE *mkdd_asset_open(const char *relative_path);
typedef struct { uint32_t offset, size; char path[241]; } Region;
struct GcnDisc {
    uint32_t size, count;
    Region *regions;
    Region *open_region;
    FILE *open_file;
};
static uint32_t u32(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static int safe_path(const char *p) {
    const char *part = p;
    if (!*p || *p == '/') return 0;
    for (;; ++p) {
        if (*p == '\\' || *p == ':') return 0;
        if (*p == '/' || !*p) {
            size_t n = (size_t)(p - part);
            if (!n || (n == 1 && part[0] == '.') || (n == 2 && part[0] == '.' && part[1] == '.')) return 0;
            if (!*p) return 1;
            part = p + 1;
        }
    }
}
void gcn_disc_close(GcnDisc *d) {
    if (!d) return;
    if (d->open_file) fclose(d->open_file);
    free(d->regions);
    free(d);
}
GcnDisc *gcn_disc_open(void) {
    unsigned char h[16], entry[12];
    FILE *f = mkdd_asset_open("disc-original/sys/disc-layout.mk3d");
    GcnDisc *d = NULL;
    uint64_t end = 0;
    if (!f) return NULL;
    if (fread(h, 1, sizeof(h), f) != sizeof(h) || memcmp(h, "MK3D", 4) || u32(h + 4) != 1) goto fail;
    d = calloc(1, sizeof(*d));
    if (!d) goto fail;
    d->size = u32(h + 8); d->count = u32(h + 12);
    if (!d->size || !d->count || d->count > 1024) goto fail;
    d->regions = calloc(d->count, sizeof(*d->regions));
    if (!d->regions) goto fail;
    for (uint32_t i = 0; i < d->count; ++i) {
        if (fread(entry, 1, sizeof(entry), f) != sizeof(entry)) goto fail;
        Region *r = &d->regions[i];
        r->offset = u32(entry); r->size = u32(entry + 4);
        unsigned n = entry[8] | (unsigned)entry[9] << 8;
        if (!n || n > 240 || entry[10] || entry[11] || !r->size || r->offset < end ||
            (uint64_t)r->offset + r->size > d->size || fread(r->path, 1, n, f) != n) goto fail;
        r->path[n] = 0;
        if (strlen(r->path) != n || !safe_path(r->path)) goto fail;
        end = (uint64_t)r->offset + r->size;
    }
    if (fgetc(f) != EOF || ferror(f)) goto fail;
    fclose(f); return d;
fail:
    fclose(f); gcn_disc_close(d); return NULL;
}
int gcn_disc_read(GcnDisc *d, uint32_t offset, void *dst, size_t length) {
    if (!d || (!dst && length) || (uint64_t)offset + length > d->size) return 0;
    if (!length) return 1;
    uint64_t cursor = offset, finish = cursor + length;
    uint32_t start=0, upper=d->count;
    while (start<upper) {
        uint32_t mid=start+(upper-start)/2;
        const Region *region=&d->regions[mid];
        if ((uint64_t)region->offset+region->size<=cursor) start=mid+1;
        else upper=mid;
    }
    uint32_t i = start;
    while (cursor < finish) {
        if (i == d->count || cursor < d->regions[i].offset) return 0;
        uint64_t end = (uint64_t)d->regions[i].offset + d->regions[i].size;
        cursor = end < finish ? end : finish;
        ++i;
    }
    cursor = offset; i = start;
    while (cursor < finish) {
        Region *r = &d->regions[i++];
        uint64_t end = (uint64_t)r->offset + r->size;
        size_t n = (size_t)((end < finish ? end : finish) - cursor);
        if (d->open_region!=r) {
            if (d->open_file) fclose(d->open_file);
            d->open_file=mkdd_asset_open(r->path);
            d->open_region=d->open_file?r:NULL;
        }
        FILE *f=d->open_file;
        if (!f) return 0;
        int ok = fseek(f, (long)(cursor - r->offset), SEEK_SET) == 0 &&
                 fread((unsigned char *)dst + (size_t)(cursor - offset), 1, n, f) == n;
        if (!ok) {
            fclose(f);
            d->open_file=NULL;
            d->open_region=NULL;
            return 0;
        }
        cursor += n;
    }
    return 1;
}
