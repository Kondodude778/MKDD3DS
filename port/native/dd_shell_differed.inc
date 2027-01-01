/* GX differing packet: type11 uses B*E*inv(scene view)*draw position
 * palette, then explicitly clears translation. Source normal is the original
 * vertex Normal. This entry implements ordinary (non-post) GX texgen slot
 * 33; post slot 67 is not asserted to be equivalent. */
int ddPacketShellType11(float o[3][4],const float b[3][4],const float e[4][4],const float scene[3][4],const float draw[3][4]){
 float inv[3][4],co[3][3],tmp[3][4];
 for(unsigned r=0;r<3;r++){const float *v=scene[(r+1)%3],*w=scene[(r+2)%3];
  co[r][0]=__builtin_fmaf(v[1],w[2],-v[2]*w[1]);co[r][1]=__builtin_fmaf(v[2],w[0],-v[0]*w[2]);co[r][2]=__builtin_fmaf(v[0],w[1],-v[1]*w[0]);}
 float det=scene[0][0]*co[0][0];det=__builtin_fmaf(scene[0][1],co[0][1],det);det=__builtin_fmaf(scene[0][2],co[0][2],det);
 if(det==0.f||!__builtin_isfinite(det))return 0;float s=1.f/det;
 for(unsigned r=0;r<3;r++){for(unsigned j=0;j<3;j++)inv[r][j]=co[j][r]*s;inv[r][3]=0;}
 ddRawShellType11(tmp,b,e,inv);
 for(unsigned r=0;r<3;r++){for(unsigned j=0;j<3;j++){
  float z=tmp[r][0]*draw[0][j];z=__builtin_fmaf(tmp[r][1],draw[1][j],z);
  o[r][j]=__builtin_fmaf(tmp[r][2],draw[2][j],z);
 }o[r][3]=0.f;}return 1;
}
