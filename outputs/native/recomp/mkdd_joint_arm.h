#pragma once
/* The active 3x4 transform and the two scale vectors are consecutive in
   this PAL revision. Save the exact 72 bytes, including signed zeroes. */
static int mkdd_joint_walk(CPU *c) {
    const uint32_t obj=c->r[3],sp=c->r[1],lr=c->lr,sda=c->r[13];
    if(!mkdd_recomp_mem1 || c->gqr[0] || obj-0x80000000u>MKDD_GCN_RAM_BYTES-88 ||
       sp-0x800000b0u>MKDD_GCN_RAM_BYTES-184)return 0;
    uint8_t saved[72];
    uint8_t *const state=mkdd_recomp_mem1+0x3b0000u+28500;
    /* Match the original guest stack and link addresses for callbacks and IRQs. */
    ST32(sp-176,sp);ST32(sp+4,lr);c->r[1]=sp-176;
    memcpy(saved,state,sizeof saved);
    uint32_t calc=LD32(obj+84),previous=0;
    int own=calc!=0;
    if(own) {
        previous=LD32(sda-26200);
        ST32(sda-26200,calc);
    } else calc=LD32(sda-26200);
    if(calc) {
        ST32(sda-26204,obj);
        c->r[3]=calc;c->ctr=c->r[12]=LD32(LD32(calc)+40);
        c->lr=own?0x8005c6e4:0x8005c708;
        call_indirect(c,c->ctr);
    }
    const uint32_t hook=LD32(obj+4);
    if(hook) {
        c->r[3]=obj;c->r[4]=0;c->ctr=c->r[12]=hook;
        c->lr=0x8005c728;call_indirect(c,hook);
    }
    uint32_t child=LD32(obj+12);
    if(child) {c->r[3]=child;c->lr=0x8005c738;fn_8005C63C(c);}
    memcpy(state,saved,sizeof saved);
    if(previous)ST32(sda-26200,previous);
    if(hook) {
        c->r[3]=obj;c->r[4]=1;c->ctr=c->r[12]=hook;
        c->lr=0x8005c798;call_indirect(c,hook);
    }
    c->r[3]=LD32(obj+16);
    if(c->r[3]) {c->lr=0x8005c7a8;fn_8005C63C(c);}
    c->r[1]=sp;c->lr=lr;
    return 1;
}
