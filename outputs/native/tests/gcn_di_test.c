#include "gcn_di_3ds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
FILE *mkdd_asset_open(const char *path) {
    char full[512];
    if (snprintf(full, sizeof(full), "outputs/sd-card/3ds/mkdd/assets/%s", path) >= (int)sizeof(full)) return NULL;
    return fopen(full, "rb");
}
static void check(int ok, const char *s) { if (!ok) { fprintf(stderr, "%s\n", s); exit(1); } }
static void irq(void *opaque, int asserted) { *(int *)opaque = asserted; }
int main(void) {
    int interrupt = 0; MkddDi di; mkdd_gcn_memory mem;
    GcnDisc *disc = gcn_disc_open();
    check(disc && mkdd_gcn_memory_init(&mem), "setup failed");
    mkdd_di_init(&di, disc, &mem, irq, &interrupt);
    mkdd_di_write(&di, 0, 0x0a); /* Enable transfer-complete and error interrupts. */
    mkdd_di_write(&di, 8, 0xa8400000); /* Read disc ID. */
    mkdd_di_write(&di, 0x14, 0x1000); mkdd_di_write(&di, 0x18, 32);
    mkdd_di_write(&di, 0x1c, 3);
    check(!memcmp(mem.ram + 0x1000, "GM4P01", 6), "disc ID mismatch");
    check(interrupt && (mkdd_di_read(&di, 0) & 0x10) && !mkdd_di_read(&di, 0x18), "completion mismatch");
    mkdd_di_write(&di, 0, 0x1a); check(!interrupt, "completion did not clear");
    mkdd_di_write(&di, 8, 0xa8000000); mkdd_di_write(&di, 0x0c, 0x400000);
    mkdd_di_write(&di, 0x14, 0x1000); mkdd_di_write(&di, 0x18, 32); mkdd_di_write(&di, 0x1c, 3);
    check(interrupt && (mkdd_di_read(&di, 0) & 4), "unmapped read did not signal error");
    mkdd_di_write(&di, 0, 0x0e); mkdd_di_write(&di, 8, 0xe0000000); mkdd_di_write(&di, 0x1c, 1);
    check(mkdd_di_read(&di, 0x20) != 0, "request error lost failure");
    mkdd_gcn_memory_free(&mem); gcn_disc_close(disc);
    puts("DI disc ID, completion interrupt, gap error and request-error passed"); return 0;
}
