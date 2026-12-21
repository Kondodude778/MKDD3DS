#pragma once
// GX combines two comparisons. Reduce the constant intervals to one PICA
// test only when it gives exactly the same answer for every byte.
static inline int ddCompare(unsigned a,unsigned f,unsigned b){
    switch(f){
        case 0:return 0;case 1:return a<b;case 2:return a==b;case 3:return a<=b;
        case 4:return a>b;case 5:return a!=b;case 6:return a>=b;default:return 1;
    }
}
static inline unsigned ddAlpha(unsigned f,unsigned a,unsigned op,unsigned g,unsigned b){
    unsigned lo=a<b?a:b,hi=a<b?b:a;
    unsigned edges[]={0,lo,lo+1,hi==lo?lo+1:hi,hi+1,256};
    unsigned start=0,end=0,runs=0,gap=0;
    for(unsigned i=0;i<5;i++){
        unsigned x=edges[i],y=edges[i+1];
        if(x>=y)continue;
        int l=ddCompare(x,f,a),r=ddCompare(x,g,b);
        if(!(op==0?l&r:op==1?l|r:op==2?l^r:l==r))continue;
        if(!runs||end!=x){
            if(!runs)start=x;
            else if(start||end+1!=x||runs>1)return 0x800;
            else gap=end;
            runs++;
        }
        end=y;
    }
    if(!runs)return 0;
    if(runs==2)return end==256?0x500|gap:0x800;
    if(!start)return end==256?0x700:0x100|end;
    if(end==256)return 0x600|start;
    return end==start+1?0x200|start:0x800;
}

// The rotated display maps increasing GX x to decreasing framebuffer y.
static inline int ddRange(unsigned x,unsigned size,unsigned extent,unsigned pixels,unsigned *lo,unsigned *hi){
    if(!size||x>=extent)return 0;
    if(size>extent-x)size=extent-x;
    *hi=pixels-(x*pixels+extent/2)/extent;
    *lo=pixels-((x+size)*pixels+extent/2)/extent;
    return *hi>*lo;
}
