#pragma once
#include "texture_srt.h"
// PAL J3D type 7: new-format SRT places translation in column 2, then
// concatenates the original 0x80349730 projection and the view rotation.
// As linear forms on the already transformed normal, q = nz. With
// homogeneous stq, normal normalization does not change s/q or t/q.
static inline void ddType7Rows(float sx,float sy,float si,float co,float cx,float cy,float x,float y,float out[2][4]){
    float a[4],c[2];ddOldTextureSrt(sx,sy,si,co,cx,cy,x,y,a,c);
    out[0][0]=a[0]*.5f;out[0][1]=c[0]*-.5f;
    out[0][2]=__builtin_fmaf(c[0],.5f,out[0][0])+a[2];out[0][3]=0.f;
    out[1][0]=c[1]*.5f;out[1][1]=a[1]*-.5f;
    out[1][2]=__builtin_fmaf(a[1],.5f,out[1][0])+a[3];out[1][3]=0.f;
}
