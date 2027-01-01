#pragma once
struct J3DJointTree;
// For J3D2 bmd3 files. Query with null storage, then pass the byte count
// and a 4-byte aligned block that lives as long as the model data. Returns
// zero for invalid records or insufficient capacity. The tree must have
// been constructed before the second call. No resource pointers retained.
extern "C" unsigned ddReadSkeleton(J3DJointTree *tree,const void *src,unsigned capacity,
                                   void *storage,unsigned available);
