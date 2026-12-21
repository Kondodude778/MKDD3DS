/* Native ARM11 implementations of the paired-single entry points used by
 * game and JSystem. All operands are host values, never raw archive data. */
#include <dolphin/mtx.h>

// Binary32 words referenced by the recovered MSL float.h and math.h.
int __float_epsilon[]={0x34000000};
int __float_huge[]={0x7f800000};

void PSVECAdd(const Vec *a,const Vec *b,Vec *out){
    *out=(Vec){a->x+b->x,a->y+b->y,a->z+b->z};
}
void PSVECSubtract(const Vec *a,const Vec *b,Vec *out){
    *out=(Vec){a->x-b->x,a->y-b->y,a->z-b->z};
}
void PSVECScale(const Vec *v,Vec *out,float s){
    *out=(Vec){v->x*s,v->y*s,v->z*s};
}
float PSVECDotProduct(const Vec *a,const Vec *b){
    return (a->x*b->x+a->y*b->y)+a->z*b->z;
}
void PSVECCrossProduct(const Vec *a,const Vec *b,Vec *out){
    Vec result={a->y*b->z-a->z*b->y,a->z*b->x-a->x*b->z,a->x*b->y-a->y*b->x};
    *out=result;
}
float PSVECSquareMag(const Vec *v){return PSVECDotProduct(v,v);}
float PSVECMag(const Vec *v){return __builtin_sqrtf(PSVECSquareMag(v));}
void PSVECNormalize(const Vec *v,Vec *out){PSVECScale(v,out,1.f/PSVECMag(v));}
float PSVECSquareDistance(const Vec *a,const Vec *b){
    Vec delta;
    PSVECSubtract(a,b,&delta);
    return PSVECSquareMag(&delta);
}
float PSVECDistance(const Vec *a,const Vec *b){return __builtin_sqrtf(PSVECSquareDistance(a,b));}

float PSQUATDotProduct(const Quaternion *a,const Quaternion *b){
    return (a->x*b->x+a->z*b->z)+(a->y*b->y+a->w*b->w);
}
void PSQUATScale(const Quaternion *v,Quaternion *out,float s){
    *out=(Quaternion){v->x*s,v->y*s,v->z*s,v->w*s};
}
void PSQUATMultiply(const Quaternion *a,const Quaternion *b,Quaternion *out){
    Quaternion q={
        a->w*b->x+a->x*b->w+a->y*b->z-a->z*b->y,
        a->w*b->y-a->x*b->z+a->y*b->w+a->z*b->x,
        a->w*b->z+a->x*b->y-a->y*b->x+a->z*b->w,
        a->w*b->w-a->x*b->x-a->y*b->y-a->z*b->z};
    *out=q;
}
void PSMTXIdentity(Mtx m){
    __builtin_memset(m,0,sizeof(Mtx));
    m[0][0]=m[1][1]=m[2][2]=1.f;
}
void PSMTXCopy(const Mtx src,Mtx dst){__builtin_memmove(dst,src,sizeof(Mtx));}
void PSMTXConcat(const Mtx a,const Mtx b,Mtx dst){
    Mtx result;
    for(int i=0;i<3;i++){
        for(int j=0;j<4;j++)
            result[i][j]=(a[i][0]*b[0][j]+a[i][1]*b[1][j])+a[i][2]*b[2][j];
        result[i][3]+=a[i][3];
    }
    PSMTXCopy(result,dst);
}
static inline float dot3(const float *row,Vec v){
    return (row[0]*v.x+row[1]*v.y)+row[2]*v.z;
}
void PSMTXMultVecSR(const Mtx m,const Vec *src,Vec *dst){
    Vec v=*src;
    *dst=(Vec){dot3(m[0],v),dot3(m[1],v),dot3(m[2],v)};
}
void PSMTXMultVecArraySR(const Mtx m,const Vec *src,Vec *dst,u32 n){
    for(u32 i=0;i<n;i++)PSMTXMultVecSR(m,src+i,dst+i);
}
void PSMTXMultVec(const Mtx m,const Vec *src,Vec *dst){
    Vec v=*src;
    *dst=(Vec){dot3(m[0],v)+m[0][3],dot3(m[1],v)+m[1][3],dot3(m[2],v)+m[2][3]};
}
void PSMTX44MultVec(const Mtx44 m,const Vec *src,Vec *dst){
    float inv=1.f/(dot3(m[3],*src)+m[3][3]);
    PSMTXMultVec(m,src,dst);
    PSVECScale(dst,dst,inv);
}
void PSMTXScale(Mtx m,float x,float y,float z){
    PSMTXIdentity(m);
    m[0][0]=x;m[1][1]=y;m[2][2]=z;
}
void PSMTXScaleApply(const Mtx src,Mtx dst,float x,float y,float z){
    for(int j=0;j<4;j++){
        dst[0][j]=x*src[0][j];dst[1][j]=y*src[1][j];dst[2][j]=z*src[2][j];
    }
}
void PSMTXTrans(Mtx m,float x,float y,float z){
    PSMTXIdentity(m);
    m[0][3]=x;m[1][3]=y;m[2][3]=z;
}
void PSMTXTransApply(const Mtx src,Mtx dst,float x,float y,float z){
    PSMTXCopy(src,dst);
    dst[0][3]+=x;dst[1][3]+=y;dst[2][3]+=z;
}
void PSMTXRotTrig(Mtx m,char axis,float s,float c){
    unsigned k=(axis|32)-'x';
    if(k>2)return;
    unsigned a=(k+1)%3,b=(k+2)%3;
    PSMTXIdentity(m);
    m[a][a]=m[b][b]=c;m[a][b]=-s;m[b][a]=s;
}
void PSMTXRotRad(Mtx m,char axis,float rad){
    PSMTXRotTrig(m,axis,__builtin_sinf(rad),__builtin_cosf(rad));
}
void PSMTXRotAxisRad(Mtx m,const Vec *axis,float rad){
    Vec v;
    PSVECNormalize(axis,&v);
    float x=v.x,y=v.y,z=v.z,s=__builtin_sinf(rad),c=__builtin_cosf(rad),t=1.f-c;
    Mtx r={{c+t*x*x,t*x*y-s*z,t*x*z+s*y,0},
           {t*x*y+s*z,c+t*y*y,t*y*z-s*x,0},
           {t*x*z-s*y,t*y*z+s*x,c+t*z*z,0}};
    PSMTXCopy(r,m);
}
