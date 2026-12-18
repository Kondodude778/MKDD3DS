#pragma once
#include <stdint.h>
#include <stddef.h>
/* Only combine pure geometry with one VAT. Validate the entire stream
   before touching the GPU. State changes and nested calls use the FIFO. */
static inline unsigned mkdd_list_size(const uint8_t *p,size_t left,unsigned vat,unsigned stride) {
    unsigned total=0;
    if(!stride || stride>256 || left>65536)return 0;
    while(left) {
        if(!*p){++p;--left;continue;}
        if(left<3 || (*p&7)!=vat)return 0;
        unsigned mode=*p&248,n=((unsigned)p[1]<<8)|p[2];
        if(n<3 || n>(left-3)/stride)return 0;
        if(mode==0x90 && !(n%3))total+=n;
        else if(mode==0x80 && !(n%4))total+=n/4*6;
        else if(mode==0x98 || mode==0xa0)total+=(n-2)*3;
        else return 0;
        if(total>8192)return 0;
        left-=3+n*stride;p+=3+n*stride;
    }
    return total;
}
static inline unsigned mkdd_list_index(unsigned mode,unsigned out) {
    unsigned t=out/3,i=out%3;
    if(mode==0x90)return out;
    if(mode==0x98)return t+(i<2 ? (i^(t&1)):2);
    if(mode==0xa0)return i?t+i:0;
    static const unsigned q[6]={0,1,2,0,2,3};
    return 4*(out/6)+q[out%6];
}
