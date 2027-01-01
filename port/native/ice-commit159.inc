    C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnv*e1=C3D_GetTexEnv(1);C3D_TexEnv keep0=*e,keep1=*e1;C3D_TexEnv*e2=C3D_GetTexEnv(2);C3D_TexEnv keep2=*e2;C3D_TexEnv*e3=C3D_GetTexEnv(3);C3D_TexEnv keep3=*e3;unsigned maskBefore;__builtin_memcpy(&maskBefore,ddTailContext92+412,4);
    if(keep0.srcRgb!=0x003||keep0.srcAlpha!=0x003||keep0.opRgb||keep0.opAlpha||keep0.funcRgb!=GPU_MODULATE||keep0.funcAlpha!=GPU_MODULATE||
       keep1.srcRgb!=0x5fe||keep1.srcAlpha!=0x00f||keep1.opRgb!=0x200||keep1.opAlpha||keep1.funcRgb!=GPU_INTERPOLATE||keep1.funcAlpha!=GPU_REPLACE){*C3D_GetBufInfo()=saveb;return 0;}
    C3D_Tex *oldTex1,*curTex0;__builtin_memcpy(&curTex0,ddTailContext92+280,4);__builtin_memcpy(&oldTex1,ddTailContext92+284,4);
    if(src!=curTex0){*C3D_GetBufInfo()=saveb;return 0;}
    C3D_Tex active=*src;C3D_TexSetLodBias(&active,-230.f/256.f);C3D_TexBind(1,&active);
    /* Important: apply primary color to each actual filtered texture BEFORE the selector. Selecting raw TEX first quantizes it early (54 one-LSB blue changes on stock body). */
    *e=keep0;*e1=keep0;*e3=keep1;
    C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,0,0);C3D_TexEnvOpAlpha(e,0,0,0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_REPLACE);
    C3D_TexEnvSrc(e1,C3D_RGB,GPU_TEXTURE1,GPU_PRIMARY_COLOR,0);C3D_TexEnvSrc(e1,C3D_Alpha,GPU_TEXTURE1,0,0);C3D_TexEnvOpAlpha(e1,0,0,0);C3D_TexEnvFunc(e1,C3D_Alpha,GPU_REPLACE);
    C3D_TexEnvBufUpdate(C3D_Both,1);
    C3D_TexEnvInit(e2);C3D_TexEnvSrc(e2,C3D_Both,GPU_PREVIOUS,GPU_PREVIOUS_BUFFER,GPU_PRIMARY_COLOR);
    C3D_TexEnvOpRgb(e2,0,0,GPU_TEVOP_RGB_SRC_ALPHA);C3D_TexEnvFunc(e2,C3D_Both,GPU_INTERPOLATE);
    unsigned bf=C3D_BoolUnifs[GPU_VERTEX_SHADER],ba=(bf>>(regAlpha-104))&1;C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,false);
    C3D_FVec*sc1=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,uvScale+1,1);C3D_FVec old=*sc1;*sc1=C3D_FVUnif[GPU_VERTEX_SHADER][uvScale];
    C3Di_UpdateContext();GPUCMD_AddWrite(GPUREG_VSH_ENTRYPOINT,0x7fff0000u|501u);C3D_DrawElements(GPU_TRIANGLES,291,C3D_UNSIGNED_SHORT,lease.index);GPUCMD_AddWrite(GPUREG_VSH_ENTRYPOINT,0x7fff0000u);
    *C3D_GetTexEnv(0)=keep0;*C3D_GetTexEnv(1)=keep1;*C3D_GetTexEnv(2)=keep2;*C3D_GetTexEnv(3)=keep3;C3D_TexEnvBufUpdate(C3D_RGB,(maskBefore>>8)&15);C3D_TexEnvBufUpdate(C3D_Alpha,(maskBefore>>12)&15);if(oldTex1)C3D_TexBind(1,oldTex1);else{const unsigned none=0;unsigned dirty;__builtin_memcpy(ddTailContext92+284,&none,4);__builtin_memcpy(&dirty,ddTailContext92+32,4);dirty|=1u<<24;__builtin_memcpy(ddTailContext92+32,&dirty,4);}C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,ba!=0);*C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,uvScale+1,1)=old;
