#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// Index in 32-bit words in a tiled 240 x 400 PICA surface, or UINT_MAX.
unsigned ddCopyOffset(unsigned x,unsigned y,unsigned fbWidth,unsigned fbHeight);
// The caller provides one complete GX block-padded level. For half-size
// captures, the source dimensions are twice those of this output level.
int ddPackCopy(void *dst,const void *tiled,unsigned fbWidth,unsigned fbHeight,
               unsigned x,unsigned y,unsigned w,unsigned h,
               unsigned outW,unsigned outH,unsigned fmt);
#ifdef __cplusplus
}
#endif
