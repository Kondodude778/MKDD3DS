// PAL Course::Area::drawDebugModel (8017bfb8). Positions are in local
// coordinates. Course sets the pose and nonuniform scale before each draw.
#include <dolphin/gx.h>
#include "direct.h"

static DDVertex vertex(float x,float y,float z,float nx,float ny,float nz){
    return (DDVertex){{x,y,z},{255,255,255,255},{0,0},{nx,ny,nz}};
}

// 800c1cac and 800c1a94. Each face is its normal plus or minus the
// screen-space U and V axes. The cube's circumsphere has radius one.
static void cube(DDVertex *out,unsigned count,int tex0,const void *context){
    (void)count;(void)context;
    static const signed char face[6][3][3]={
        {{-1,0,0},{0,0,-1},{0,1,0}},
        {{1,0,0},{0,1,0},{0,0,-1}},
        {{0,-1,0},{-1,0,0},{0,0,1}},
        {{0,1,0},{0,0,1},{-1,0,0}},
        {{0,0,-1},{0,-1,0},{1,0,0}},
        {{0,0,1},{1,0,0},{0,-1,0}}
    };
    for(unsigned i=0;i<6;i++){
        const signed char (*f)[3]=face[i];
        for(unsigned j=0;j<4;j++,out++){
            int u=j==0||j==3,v=j<2;
            *out=vertex(0,0,0,f[0][0],f[0][1],f[0][2]);
            for(unsigned k=0;k<3;k++)
                out->xyz[k]=(f[0][k]+(2*u-1)*f[1][k]+(2*v-1)*f[2][k])*.57735026919f;
            if(tex0){out->uv[0]=u;out->uv[1]=v;}
        }
    }
}
void GXDrawCube(void){ddPrimitive(GX_QUADS,24,cube,0);}

// 800c13c8. Share one ring across the strip and both caps. PAL traverses
// the upper rim with inverted Y to retain clockwise winding.
typedef struct { float x,y; } Point;
typedef struct {const Point *ring; float z;} Cap;
static void wall(DDVertex *out,unsigned count,int tex0,const void *context){
    (void)tex0;
    const Point *ring=context;
    for(unsigned i=0;i<count/2;i++){
        float x=ring[i].x,y=ring[i].y;
        out[2*i]=vertex(x,y,-1,x,y,0);
        out[2*i+1]=vertex(x,y,1,x,y,0);
    }
}
static void cap(DDVertex *out,unsigned count,int tex0,const void *context){
    (void)tex0;
    const Cap *c=context;
    out[0]=vertex(0,0,c->z,0,0,c->z);
    for(unsigned i=1;i<count;i++)
        out[i]=vertex(c->ring[i-1].x,-c->z*c->ring[i-1].y,c->z,0,0,c->z);
}
void GXDrawCylinder(u8 edges){
    if(edges<3)return;
    Point ring[edges+1];
    for(unsigned i=0;i<=edges;i++){
        float a=3.14159265359f*(2.f*i)/edges;
        ring[i]=(Point){__builtin_cosf(a),__builtin_sinf(a)};
    }
    ddPrimitive(GX_TRIANGLESTRIP,2*(edges+1),wall,ring);
    ddPrimitive(GX_TRIANGLEFAN,edges+2,cap,&(Cap){ring,1});
    ddPrimitive(GX_TRIANGLEFAN,edges+2,cap,&(Cap){ring,-1});
}
