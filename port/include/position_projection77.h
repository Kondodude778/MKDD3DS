#pragma once
#include "traffic_project.h"
// PAL 80054CB4: new-format SRT * 80349730 * authored 4x4 effect * joint.
// q is the original homogeneous third coordinate, not the camera-space normal.
static inline void ddPosProject77(float sx,float sy,float si,float co,float cx,float cy,float tx,float ty,
 const float e[4][4],const float joint[3][4],float out[3][4]){
    float st[2][4],base[3][4];ddType7Rows(sx,sy,si,co,cx,cy,tx,ty,st);
    for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
      if(r==2){base[r][j]=e[2][j];continue;}
      float x=st[r][0]*e[0][j];
      x=__builtin_fmaf(st[r][1],e[1][j],x);
      base[r][j]=__builtin_fmaf(st[r][2],e[2][j],x);
    }
    if(!joint){__builtin_memcpy(out,base,sizeof base);return;}
    for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
      float x=base[r][0]*joint[0][j];
      x=__builtin_fmaf(base[r][1],joint[1][j],x);
      x=__builtin_fmaf(base[r][2],joint[2][j],x);
      out[r][j]=j==3?x+base[r][3]:x;
    }
}
