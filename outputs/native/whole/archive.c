// RARC tables are writable runtime structures. Convert exactly once on mount.
// Leave string bytes and every embedded resource untouched.
typedef unsigned char Byte;
typedef unsigned int Word;
static Word read32(const Byte *p,int native){
    Word w;__builtin_memcpy(&w,p,4);
    return native?w:__builtin_bswap32(w);
}
static Word read16(const Byte *p,int native){
    unsigned short w;__builtin_memcpy(&w,p,2);
    return native?w:__builtin_bswap16(w);
}
static void flip32(Byte *p){Word w=read32(p,0);__builtin_memcpy(p,&w,4);}
static void flip16(Byte *p){unsigned short w=read16(p,0);__builtin_memcpy(p,&w,2);}
static int named(Byte *names,Word len,Word pos){
    return pos<len&&__builtin_memchr(names+pos,0,len-pos)!=0;
}
int ddMountArchive(void *buffer,unsigned long capacity){
    Byte *b=buffer;
    if(!b||capacity<64)return 0;
    int native=read32(b,1)==0x52415243;
    if(!native&&read32(b,0)!=0x52415243)return 0;
    Word total=read32(b+4,native),header=read32(b+8,native);
    Word meta=read32(b+12,native),payload=read32(b+16,native);
    if(header!=32||total>capacity||total<64||meta<32||meta>total-header||
       payload>total-header-meta)return 0;
    Byte *info=b+header;
    Word nodes=read32(info,native),nd=read32(info+4,native);
    Word files=read32(info+8,native),fd=read32(info+12,native);
    Word len=read32(info+16,native),st=read32(info+20,native);
    if(!nodes||nd<32||nd>fd||fd>st||st>meta||len>meta-st||
       nodes>(fd-nd)/16||files>(st-fd)/20||((nd|fd)&3))return 0;
    for(Word i=0;i<nodes;i++){
        Byte *p=info+nd+16*i;
        Word first=read32(p+12,native);
        if(first>files||read16(p+10,native)>files-first||
           !named(info+st,len,read32(p+4,native)))return 0;
    }
    for(Word i=0;i<files;i++){
        Byte *p=info+fd+20*i;
        Word flags=read32(p+4,native),off=read32(p+8,native);
        if(!named(info+st,len,flags&0xffffff))return 0;
        if(flags&0x02000000){
            if(off>=nodes&&off!=0xffffffff)return 0;
        }else if(off>payload||read32(p+12,native)>payload-off)return 0;
    }
    if(native)return 1;
    for(Word i=0;i<32;i+=4)flip32(b+i);
    for(Word i=0;i<24;i+=4)flip32(info+i);
    flip16(info+24);
    for(Word i=0;i<nodes;i++){
        Byte *p=info+nd+16*i;
        flip32(p);flip32(p+4);flip16(p+8);flip16(p+10);flip32(p+12);
    }
    for(Word i=0;i<files;i++){
        Byte *p=info+fd+20*i;
        flip16(p);flip16(p+2);flip32(p+4);flip32(p+8);flip32(p+12);
        __builtin_memset(p+16,0,4);
    }
    return 1;
}
