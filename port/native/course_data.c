// Mounted course archives stay writable. Validate offsets before the first
// write and use the numeric version to recognize a repeat resource request.
#include <stdint.h>
typedef uint8_t B;
typedef uint32_t U;
static U half(const B *p,int native){
    uint16_t v;__builtin_memcpy(&v,p,2);return native?v:__builtin_bswap16(v);
}
static U word(const B *p,int native){
    U v;__builtin_memcpy(&v,p,4);return native?v:__builtin_bswap32(v);
}
static void h(B *p,U n){
    while(n--){uint16_t v=half(p,0);__builtin_memcpy(p,&v,2);p+=2;}
}
static void w(B *p,U n){
    while(n--){U v=word(p,0);__builtin_memcpy(p,&v,4);p+=4;}
}
static int objects(B *p,U len,int native){
    if(len<124)return 0;
    U off[12],size[11];
    off[11]=len;
    for(int i=10;i>=0;--i){
        off[i]=word(p+68+4*i,native);
        if(off[i]<124||off[i]>off[i+1]||(off[i]&3))return 0;
        size[i]=off[i+1]-off[i];
    }
    U paths=half(p+28,native);
    U expected[]={32*half(p+26,native),paths*20,16*half(p+36,native),size[3]&~31u,
        64*half(p+30,native),40*p[59],56*half(p+32,native),72*half(p+34,native),
        32*half(p+38,native),20*p[61],8*p[62]};
    if(expected[1]>size[1])return 0;
    U remaining=size[1]-expected[1];
    for(U i=0;i<paths;i++){
        U bytes=28*half(p+off[1]+20*i,native);
        if(bytes>remaining)return 0;
        remaining-=bytes;
    }
    if(remaining)return 0;
    for(int i=0;i<11;i++)if(i!=1&&size[i]!=expected[i])return 0;
    if(native)return 1;
    w(p,1);w(p+12,3);h(p+26,7);w(p+44,2);w(p+64,12);
    for(B *q=p+off[0];q<p+off[1];q+=32){w(q,3);h(q+12,2);w(q+16,1);}
    h(p+off[1],paths*10);
    for(B *q=p+off[1]+paths*20;q<p+off[2];q+=28)w(q,6);
    for(B *q=p+off[2];q<p+off[3];q+=16)h(q,4);
    for(B *q=p+off[3];q<p+off[4];q+=32)w(q,4);
    for(B *q=p+off[4];q<p+off[5];q+=64){w(q,6);h(q+24,10);h(q+48,8);}
    for(B *q=p+off[5];q<p+off[6];q+=40){w(q,6);h(q+24,6);h(q+38,1);}
    for(B *q=p+off[6];q<p+off[7];q+=56){w(q,6);h(q+24,6);h(q+38,1);w(q+40,2);h(q+48,4);}
    for(B *q=p+off[7];q<p+off[8];q+=72){w(q,3);h(q+12,6);w(q+24,6);h(q+48,10);w(q+68,1);}
    for(B *q=p+off[8];q<p+off[9];q+=32){w(q,3);h(q+12,10);}
    for(B *q=p+off[9];q<p+off[10];q+=20)w(q+4,3);
    h(p+off[10],size[10]/2);
    return 1;
}
static int collision(B *p,U len,int native){
    if(len<44)return 0;
    U ix=word(p+28,native),tri=word(p+32,native),vtx=word(p+36,native),mat=word(p+40,native);
    if(ix<44||ix>tri||tri>vtx||vtx>mat||mat>len||((ix-44)%8)||((tri-ix)%2)||
       ((vtx-tri)%36)||((mat-vtx)%12)||half(p+24,native)>(len-mat)/12)return 0;
    if(half(p+4,native)*half(p+6,native)>(ix-44)/8)return 0;
    if(native)return 1;
    w(p,1);h(p+4,2);w(p+8,4);h(p+24,1);w(p+28,4);
    for(B *q=p+44;q<p+ix;q+=8){h(q+2,1);w(q+4,1);}
    h(p+ix,(tri-ix)/2);
    for(B *q=p+tri;q<p+vtx;q+=36){
        w(q,4);h(q+16,3);h(q+26,3);
        // GCC ARM allocates bit fields from the opposite end of a byte.
        U v=q[24];q[24]=(v>>6)|((v>>2)&12)|((v<<2)&48)|(v<<6);
        q[32]=(q[32]>>4)|(q[32]<<4);q[34]=(q[34]>>4)|(q[34]<<4);
    }
    w(p+vtx,(mat-vtx)/4);
    for(U i=0;i<half(p+24,1);i++){B *q=p+mat+12*i;h(q+2,1);w(q+4,2);}
    return 1;
}
int ddCourseData(void *buffer,unsigned long size,int bol){
    B *p=buffer;
    if(!p||size<4)return 0;
    U tag=bol?0x30303135:0x30303033;
    int native=word(p,1)==tag;
    if(!native&&word(p,0)!=tag)return 0;
    return bol?objects(p,size,native):collision(p,size,native);
}
