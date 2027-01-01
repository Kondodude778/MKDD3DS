/* Tightly bounded, true J3D type 11 raw texgen matrix for a shell draw.
 * The shader for other materials consumes a camera-cancelled two-row basis;
 * do not substitute this here without also changing that interface.
 * Inputs: result of SRT times fixed type-7 projection, real effect 4x4,
 * and local model rotation/scale 3x4 (translation removed by ExModel). */
void ddRawShellType11(float out[3][4],const float b[3][4],const float e[4][4],const float m[3][4]){
 float a[3][4];
 for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
  float z=b[r][0]*e[0][j];
  z=__builtin_fmaf(b[r][1],e[1][j],z);
  z=__builtin_fmaf(b[r][2],e[2][j],z);
  a[r][j]=__builtin_fmaf(b[r][3],e[3][j],z);
 }
 for(unsigned r=0;r<3;r++)for(unsigned j=0;j<4;j++){
  float z=a[r][0]*m[0][j];
  z=__builtin_fmaf(a[r][1],m[1][j],z);
  z=__builtin_fmaf(a[r][2],m[2][j],z);
  if(j==3)z=__builtin_fmaf(1.f,a[r][3],z);
  out[r][j]=z;
 }
}
