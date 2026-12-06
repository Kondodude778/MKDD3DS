#include "gcn_disc_3ds.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FILE *mkdd_asset_open(const char *path) {
    char full[512];
    if (snprintf(full, sizeof(full), "outputs/sd-card/3ds/mkdd/assets/%s", path) >= (int)sizeof(full)) return NULL;
    return fopen(full, "rb");
}
static uint32_t u32(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static void check(int ok, const char *what) { if (!ok) { fprintf(stderr, "%s\n", what); exit(1); } }
int main(int argc, char **argv) {
    check(argc == 2, "Expected ISO path");
    FILE *iso = fopen(argv[1], "rb"), *index = mkdd_asset_open("disc-original/sys/disc-layout.mk3d");
    check(iso && index, "Cannot open test inputs");
    GcnDisc *disc = gcn_disc_open(); check(disc != NULL, "Cannot open disc index");
    unsigned char h[16], e[12], expected[512], actual[512];
    check(fread(h, 1, 16, index) == 16, "Bad index header");
    uint32_t count = u32(h + 12), prior_end = 0;
    unsigned gaps = 0, adjacent = 0;
    for (uint32_t i = 0; i < count; ++i) {
        check(fread(e, 1, 12, index) == 12, "Bad region");
        uint32_t offset = u32(e), size = u32(e + 4);
        unsigned n = e[8] | (unsigned)e[9] << 8;
        check(fseek(index, n, SEEK_CUR) == 0, "Bad region path");
        if (offset > prior_end) {
            memset(actual, 0x5a, sizeof(actual));
            check(!gcn_disc_read(disc, prior_end, actual, 1) && actual[0] == 0x5a, "Gap accepted");
            ++gaps;
        } else if (i && size >= 4) {
            check(fseek(iso, offset - 4, SEEK_SET) == 0 && fread(expected, 1, 8, iso) == 8, "ISO cross-boundary read failed");
            check(gcn_disc_read(disc, offset - 4, actual, 8) && !memcmp(actual, expected, 8), "Adjacent read mismatch");
            ++adjacent;
        }
        size_t sample = size < sizeof(actual) ? size : sizeof(actual);
        for (int tail = 0; tail < 2; ++tail) {
            uint32_t pos = offset + (tail ? size - (uint32_t)sample : 0);
            check(fseek(iso, pos, SEEK_SET) == 0 && fread(expected, 1, sample, iso) == sample, "ISO sample failed");
            check(gcn_disc_read(disc, pos, actual, sample) && !memcmp(actual, expected, sample), "Disc sample mismatch");
        }
        prior_end = offset + size;
    }
    memset(actual, 0x5a, sizeof(actual));
    check(!gcn_disc_read(disc, u32(h + 8) - 1, actual, 2) && actual[0] == 0x5a, "Out-of-range read accepted");
    check(gcn_disc_read(disc, u32(h + 8), NULL, 0), "Empty read failed");
    printf("Matched start and end of %u regions; rejected %u gaps; checked %u adjacent boundaries\n", count, gaps, adjacent);
    gcn_disc_close(disc); fclose(index); fclose(iso); return 0;
}
