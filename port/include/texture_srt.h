#ifndef DD_TEXTURE_SRT_H
#define DD_TEXTURE_SRT_H
/* GX/J3D mode 0 uses the old 2x4 SRT. PAL old routine first rounds
 * each scaled sin/cos to single; the translation preserves its paired
 * multiply-add order. All coordinates use the authored centre. */
static inline void ddOldTextureSrt(float sx,float sy,float si,float co,
    float cx,float cy,float tx,float ty,float diag[4],float cross[2])
{
    float sinx=sx*si,cosx=sx*co,siny=sy*si,cosy=sy*co;
    float x=__builtin_fmaf(-cosx,cx,sinx*cy);
    float y=__builtin_fmaf(-siny,cx,-(cosy*cy));
    diag[0]=cosx;diag[1]=cosy;
    cross[0]=-sinx;cross[1]=siny;
    diag[2]=tx+(cx+x);diag[3]=ty+(cy+y);
}
static inline void ddType6Rows(float sx,float sy,float si,float co,float cx,float cy,float tx,float ty,float out[2][4]){
    float d[4],c[2];ddOldTextureSrt(sx,sy,si,co,cx,cy,tx,ty,d,c);
    out[0][0]=d[0]*.5f;out[0][1]=c[0]*-.5f;out[0][2]=0.f;
    out[0][3]=__builtin_fmaf(1.f,d[2],__builtin_fmaf(c[0],.5f,out[0][0]));
    out[1][0]=c[1]*.5f;out[1][1]=d[1]*-.5f;out[1][2]=0.f;
    out[1][3]=__builtin_fmaf(1.f,d[3],__builtin_fmaf(d[1],.5f,out[1][0]));
}
#endif
