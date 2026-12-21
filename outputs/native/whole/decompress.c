// The JKR API passes an output budget and a decoded byte offset. Retain
// skipped bytes in the dictionary so a partial read can reference its prefix.
// Compressed source length is not supplied by the recovered interface.
typedef unsigned char Byte;
typedef unsigned int Word;
static Word be32(const Byte *p){
    return ((Word)p[0]<<24)|((Word)p[1]<<16)|((Word)p[2]<<8)|p[3];
}
void ddExpand(const Byte *src,Byte *dst,unsigned long budget,unsigned long skip){
    if(!src||!dst||!budget)return;
    Word size=be32(src+4),kind=be32(src);
    if(skip>=size)return;
    int yay=kind==0x59617930;
    if(!yay&&kind!=0x59617a30)return;
    Word pos=0,limit=size-skip<budget?size:skip+budget;
    Word control=16,link=yay?be32(src+8):0,data=yay?be32(src+12):16;
    if(yay&&(link<16||data<link))return;
    Word bits=0,mask=0;
    Byte dictionary[4096];
    while(pos<limit){
        if(!mask){
            if(yay&&control>=be32(src+8))return;
            bits=src[yay?control++:data++];mask=128;
        }
        Word count=1,back=0;
        if(!(bits&mask)){
            if(yay&&(be32(src+12)-link<2))return;
            Word pair=yay?link:data;
            if(yay)link+=2;else data+=2;
            Byte first=src[pair];
            back=(((first&15)<<8)|src[pair+1])+1;
            if(back>pos)return;
            count=first>>4;
            count=count?count+2:src[data++]+18;
            if(count>limit-pos)count=limit-pos;
        }
        mask>>=1;
        do{
            Byte value=back?dictionary[(pos-back)&4095]:src[data++];
            dictionary[pos&4095]=value;
            if(pos>=skip)dst[pos-skip]=value;
            pos++;
        }while(--count);
    }
}
