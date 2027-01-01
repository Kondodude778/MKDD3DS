#include "ice-types159.h"
#include "ice-math159.inc"
extern int ddVerifiedMirrorRace159(void);
/* Called only after authentic original mesh group and palette selected, not for menu, untagged material, shadows, cropped view, or early depth. */
static __attribute__((noinline)) int ddIcePrepare159(const DDMesh*mesh,const DDState*s,DDIceTaken159*out,C3D_Tex**texOut){
 const DDImage*im=&ddTextures.image[0];
 if(!im->data||im->w!=256||im->h!=128||im->fmt!=14||im->s!=2||im->t!=0||im->min!=5||im->mag!=1||im->bias!=0.f||im->low!=0.f||im->high!=4.f||!im->assetId)return 0;
 const EP157*points=ddEyeGet159(mesh,im->data);if(!points)return 0;
 if(width!=608||height!=448||projection!=0||!s->viewportSet||!s->clipped||s->viewport[0]!=0||s->viewport[1]!=0||s->viewport[2]!=608||s->viewport[3]!=448||s->scissor[0]||s->scissor[1]||s->scissor[2]!=608||s->scissor[3]!=448)return 0;
 if(!s->colorWrite||!s->depth[0]||s->depth[1]!=3||!s->depth[2]||s->alphaTest!=0x680||s->blend[0]||ddStagesUsed!=2||ddTextures.indCount||ddTextures.envEnabled||C3D_BoolUnifs[GPU_VERTEX_SHADER]!=2)return 0;
 shaderProgram_s*live;__builtin_memcpy(&live,ddTailContext92+36,4);if(!live||live!=ddEntryOwner147||live->vertexShader!=ddEntryVertex147||live->geometryShader)return 0;
 C3D_Tex*src;__builtin_memcpy(&src,ddTailContext92+280,4);if(!src||src->fmt!=GPU_RGBA8||src->width!=256||src->height!=128||src->minLevel||src->maxLevel!=4||src->lodBias)return 0;
 C3D_FVec *f=C3D_FVUnif[GPU_VERTEX_SHADER],*su=f+uvScale,*cr=su+2;
 if(su->x!=1||su->y!=1||su->z||su->w||cr->x||cr->y||cr->z||cr->w)return 0;
 if(!(f[1].y>0.f&&f[1].y<=16.f&&f[0].x>=-16.f&&f[0].x<=16.f&&(f[0].x>0.f||(f[0].x<0.f&&ddVerifiedMirrorRace159())))||f[0].y||f[0].z||f[0].w||f[1].x||f[1].z||f[1].w||f[3].x||f[3].y||f[3].z!=-1.f||f[3].w)return 0;
 EV157 vp;vp.px=f[0].x;vp.py=f[1].y;for(int r=0;r<3;r++)for(int c=0;c<4;c++)vp.m[4*r+c]=f[palette+r].c[3-c];
 EyeValues157 vals[15];if(!ddIceSolve159(points,&vp,vals,1,0))return 0;
 *texOut=src;return ddEyeCommit159(mesh,im->data,vals,out);
}
static __attribute__((noinline)) int ddIceIssue159(C3D_Tex*src,DDIceTaken159 lease){
 C3D_BufInfo*buf=C3D_GetBufInfo(),saveb=*buf;*buf=*lease.info;
#include "ice-commit159.inc"
 *C3D_GetBufInfo()=saveb;return 1;
}

static __attribute__((noinline)) int ddIceGroup159(const DDMesh*mesh,const DDState*s){
 DDIceTaken159 lease;C3D_Tex*tex;if(!ddIcePrepare159(mesh,s,&lease,&tex))return 0;
 if(!ddIceIssue159(tex,lease))return 0;
 if(replay){alphaPass(s);/* Only the original later alpha pass/target flags change; keep this same texture/lease. */
 (void)ddIceIssue159(tex,lease);endReplay();}
 return 1;
}
