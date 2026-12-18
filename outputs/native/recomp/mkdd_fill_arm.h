#pragma once
/* PAL __fill_mem: bulk-fill a direct RAM span only if no interrupt can
   intervene. Preserve the exact loop-edge count and guest output registers. */
static int mkdd_fast_fill(CPU *c) {
    uint32_t dst=c->r[3],value=c->r[4]&255u,n=c->r[5];
    uint32_t offset=dst-0x80000000u;
    if(!mkdd_recomp_mem1||n<32||n>MKDD_GCN_RAM_BYTES||offset>MKDD_GCN_RAM_BYTES-n)return 0;
    unsigned align=(-dst)&3u,remaining=n-align;
    unsigned blocks=remaining/32,words=(remaining/4)&7u,tail=remaining&3u;
    unsigned edges=(align?align-1:0)+(blocks?blocks-1:0)+(words?words-1:0)+(tail?tail-1:0);
    uint64_t now=mkdd_guest_edge_count();
    if(now>=g_vlimit||edges>=g_vlimit-now)return 0;
    memset(mkdd_recomp_mem1+offset,value,n);
    mkdd_guest_advance_edges(edges);
    c->r[0]=value?value*0x01010100u:~(dst-1u);
    c->r[3]=0;c->r[4]=dst+align-4u+blocks*32u+words*4u;
    c->r[5]=0;c->r[6]=dst+n-1u;c->r[7]=value*0x01010101u;
    c->xer_ca=1;SET_CR0(0);
    return 1;
}
