#ifndef MKDD_GCN_DISC_3DS_H
#define MKDD_GCN_DISC_3DS_H
#include <stddef.h>
#include <stdint.h>

typedef struct GcnDisc GcnDisc;
/* Returns NULL for missing or invalid indexes. */
GcnDisc *gcn_disc_open(void);
void gcn_disc_close(GcnDisc *disc);
/* Unsupported gaps and out-of-bounds reads fail before modifying dst.
   An I/O failure after validation can leave a partially written buffer. */
int gcn_disc_read(GcnDisc *disc, uint32_t offset, void *dst, size_t length);
#endif
