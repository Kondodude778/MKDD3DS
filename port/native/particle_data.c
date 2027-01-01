// JPAC2-10 numeric data is read through native structs by JParticle.
// Convert only a heap-local copy. TEX1 still contains a big-endian ResTIMG.
#include <stdint.h>
#include <string.h>
typedef uint8_t byte;
static unsigned half(byte *p) {
    uint16_t a = (p[0] << 8) | p[1];
    memcpy(p, &a, 2);
    return a;
}
static unsigned word(byte *p) {
    uint32_t a = ((uint32_t)p[0]<<24) | (p[1]<<16) | (p[2]<<8) | p[3];
    memcpy(p, &a, 4);
    return a;
}
static void words(byte *p, unsigned i, unsigned end) {
    for (; i<end; i+=4) word(p+i);
}
static int shape(byte *b, unsigned n) {
    if (n<52) return 0;
    unsigned flags=word(b+8);
    words(b,16,24);
    half(b+24);
    half(b+36);
    if (flags & 0x01000000) {
        if (n<92) return 0;
        words(b,52,92);
    }
    for (unsigned i=0;i<2;i++) {
        unsigned off=half(b+12+2*i), count=b[34+i];
        if (!(b[33] & (2u<<(2*i)))) continue;
        if (!count || off<52 || off+6*count>n) return 0;
        for (unsigned k=0;k<count;k++) half(b+off+6*k);
    }
    return 1;
}
int ddParticleConvert(byte *p, const byte *src, unsigned len) {
    if (len<16 || memcmp(src,"JPAC2-10",8)) return 0;
    memcpy(p,src,len);
    words(p,0,8);
    unsigned nr=half(p+8), nt=half(p+10), tex=word(p+12), pos=16;
    if (!nr || !nt || tex>len || tex<16) return 0;
    for (unsigned i=0;i<nr;i++) {
        if (tex-pos<8) return 0;
        half(p+pos);
        unsigned count=half(p+pos+2), nf=p[pos+4], nk=p[pos+5], ni=p[pos+6];
        unsigned dyn=0,base=0,table=0;
        pos+=8;
        while (count--) {
            if (tex-pos<8) return 0;
            byte *b=p+pos;
            unsigned n=word(b+4);
            if (n<8 || n>tex-pos || n%4) return 0;
            if (!memcmp(b,"BEM1",4) && n==124) {
                words(b,8,104);
                for (unsigned j=104;j<120;j+=2) half(b+j);
                dyn++;
            } else if (!memcmp(b,"BSP1",4) && shape(b,n)) base++;
            else if (!memcmp(b,"ESP1",4) && n==96) {
                words(b,8,40);
                half(b+40); half(b+42);
                words(b,44,n);
            } else if (!memcmp(b,"SSP1",4) && n==72) {
                words(b,8,52);
                word(b+60);
                half(b+64); half(b+66); half(b+70);
            } else if (!memcmp(b,"ETX1",4) && n==40) words(b,8,36);
            else if (!memcmp(b,"FLD1",4) && n==68 && nf) {
                words(b,8,64);
                nf--;
            } else if (!memcmp(b,"KFA1",4) && n>=28 && nk) {
                words(b,12,n);
                nk--;
            } else if (!memcmp(b,"TDB1",4) && n>=8+ni*2) {
                for (unsigned j=0;j<ni;j++) if (half(b+8+2*j)>=nt) return 0;
                table++;
            } else return 0;
            word(b);
            pos+=n;
        }
        if (nf || nk || dyn!=1 || base!=1 || (ni && table!=1)) return 0;
    }
    for (unsigned i=0;i<nt;i++) {
        if (len-tex<64 || memcmp(p+tex,"TEX1",4)) return 0;
        unsigned n=word(p+tex+4);
        if (n<64 || n>len-tex) return 0;
        word(p+tex);
        tex+=n;
    }
    return 1;
}
