#include "mkdd_bounds.h"
#include <assert.h>
#include <stdlib.h>
static float val(void){return ((rand()%20001)-10000)*.01f;}
int main(void){
 unsigned rejected=0;
 for(int n=0;n<20000;n++){
    MkddNativeVertex verts[6];
    float v[12],p[6]={1.2f,.1f,1.5f,-.2f,0,0};
    for(int i=0;i<12;i++) v[i]=val()*.01f;
    float x=val(),y=val(),z=val();
    for(int i=0;i<6;i++)verts[i]=(MkddNativeVertex){x+val()*.1f,y+val()*.1f,z+val()*.1f};
    MkddBounds b=mkdd_bounds(verts,6);
    if(!mkdd_outside(&b,v,p))continue;
    ++rejected;
    unsigned common=15;
    for(int i=0;i<6;i++){
      float a[3];
      for(int j=0;j<3;j++)a[j]=v[j*4]*verts[i].x+v[j*4+1]*verts[i].y+v[j*4+2]*verts[i].z+v[j*4+3];
      float X=p[0]*a[0]+p[1]*a[2],Y=p[2]*a[1]+p[3]*a[2],w=-a[2];
      common&=(X>w)|((X< -w)<<1)|((Y>w)<<2)|((Y< -w)<<3);
    }
    assert(common);
 }
 assert(rejected>0 && rejected<20000);
 printf("20000 bounds checked, %u safely culled\n",rejected);
}
