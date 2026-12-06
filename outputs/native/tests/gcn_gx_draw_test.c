#include "gcn_gx_fifo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { unsigned starts,vertices,ends;uint8_t data[36]; } Capture;
static int begin(void *p,const MkddGxFifo *gx,uint8_t primitive,uint8_t vat,uint16_t count,size_t stride) {
    Capture *c=p;(void)gx;assert(primitive==0x90 && vat==0 && count==3 && stride==12);c->starts++;return 1;
}
static int vertex(void *p,const uint8_t *bytes,size_t n) {
    Capture *c=p;assert(n==12 && c->vertices<3);memcpy(c->data+c->vertices*12,bytes,n);c->vertices++;return 1;
}
static int end(void *p) { ((Capture *)p)->ends++;return 1; }
int main(void) {
    MkddGxFifo f={0};Capture c={0};MkddGxDrawCallbacks cb={begin,vertex,end};
    f.cp[0x50]=1u<<9;f.cp[0x70]=1u|(4u<<1);
    assert(mkdd_gx_vertex_size(&f,0)==12);
    mkdd_gx_set_draw_callbacks(&f,&cb,&c);
    uint8_t cmd[39]={0x90,0,3};for (unsigned i=0;i<36;i++) cmd[3+i]=(uint8_t)i;
    for (unsigned i=0;i<sizeof(cmd);i++) assert(mkdd_gx_fifo_feed(&f,cmd+i,1));
    assert(c.starts==1 && c.vertices==3 && c.ends==1);
    for (unsigned i=0;i<36;i++) assert(c.data[i]==i);
    f.cp[0x70]=1u|(7u<<1);assert(!mkdd_gx_vertex_size(&f,0));
    puts("GX draw framing and streamed vertex boundaries passed");return 0;
}
