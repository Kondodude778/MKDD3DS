// Resolve only single-voice special engine programs against the original
// BSC, IBNK and WSYS that Main::init already received from the user's disc.
// No wave allocation, generated samples, network fallback, or game-data writes.
// Complex/layered or unrecognised programs are deliberately not substituted.
class EngineView {
public:
    const u8 *b;unsigned n;
    bool has(unsigned i,unsigned len) const {return i<=n && len<=n-i;}
    unsigned u(unsigned i,unsigned len) const {
        unsigned v=0;if(!len||len>4||!has(i,len))return ~0u;
        while(len--)v=(v<<8)|b[i++];
        return v;
    }
    float f(unsigned i)const{u32 raw=u(i,4);float x;__builtin_memcpy(&x,&raw,4);return x;}
    bool tag(unsigned i,const char *t)const{return has(i,4)&&!__builtin_memcmp(b+i,t,4);}
    EngineView at(unsigned i,unsigned len) const{return has(i,len)?EngineView{b+i,len}:EngineView{nullptr,0};}
};
static RaceSample engineExtras[8];
static unsigned engineExtraPublished;
static unsigned engineKey(unsigned i){return i<4?16+i:32+i;} // 16..19, 36..39
static bool engRegion(EngineView b,unsigned base,unsigned value,unsigned &hit){
    unsigned count=b.u(base,4);if(!count||count>128||!b.has(base,4+4*count))return false;
    for(unsigned k=0;k<count;++k){unsigned p=b.u(base+4+k*4,4);if(!b.has(p,16))return false;
        if(value<=b.u(p,1)){hit=p;return true;}}
    return false;
}
static bool engineProgram(EngineView sc,EngineView bank,EngineView ws,unsigned id,RaceSample &out){
    if(!sc.tag(0,"SC  ")&&!(sc.has(0,12)&&sc.b[0]=='S'&&sc.b[1]=='C'))return false;
    if(!bank.tag(0,"IBNK")||!ws.tag(0,"WSYS"))return false;
    unsigned group=sc.u(8,4);
    if (!sc.has(group,4+4*(id+1)))return false;
    unsigned pc=sc.u(group+4+4*id,4),reg=0;
    if(!sc.has(pc,1))return false;
    if(sc.u(pc,1)==0xd8){
        if(!sc.has(pc,8))return false;
        reg=sc.u(pc+2,2);pc=sc.u(pc+5,3);
        if(!sc.has(pc,1))return false;
        if(sc.u(pc,1)==0xd1){if(!sc.has(pc,3))return false;pc+=3;}
    }
    if(sc.u(pc,1)==0xe0){if(!sc.has(pc,3))return false;pc+=3;}
    if(sc.u(pc,1)==0xc1){if(!sc.has(pc,6)||sc.u(pc+5,1)==0xc1)return false;pc=sc.u(pc+2,3);}
    unsigned prog=~0u,key=0,vel=0;
    for(unsigned k=0;k<32;k++){
        if(!sc.has(pc,1))return false;
        unsigned op=sc.u(pc++,1);
        switch(op){
        case 0xe1:if(!sc.has(pc,2))return false;prog=sc.u(pc,2);pc+=2;continue;
        case 0xc7:pc=sc.u(pc,3);continue;
        case 0xf0: // Before attack only an explicit zero-duration wait is equivalent.
            if(!sc.has(pc,1)||sc.u(pc++,1)!=0)return false;
            continue;
        default:
            if(op>=128||!sc.has(pc,2))return false;
            key=op;{
                unsigned flags=sc.u(pc++,1);vel=sc.u(pc++,1);
                if(flags!=0)return false; // ties, sweeps and multi-voice MIDI are not a single sample.
                if(!sc.has(pc,2)||sc.u(pc++,1)!=0||sc.u(pc,1)!=0xff)return false;
            }
        }
        break;
    }
    if(key>127||!vel||vel>127||prog>255)return false;
    unsigned p=bank.u(36+4*prog,4),v=0,r=0;float gain,pitch;
    if(bank.tag(p,"PER2")){
        if(!bank.has(p,140+4*key))return false;
        r=bank.u(p+136+4*key,4);if(!bank.has(r,20)||!engRegion(bank,r+16,vel,v))return false;
        gain=bank.f(r);pitch=bank.f(r+4);
    }else if(bank.tag(p,"INST")){
        if(!bank.has(p,44)||!engRegion(bank,p+40,key,r)||!bank.has(r,8)||!engRegion(bank,r+4,vel,v))return false;
        gain=bank.f(p+8);pitch=bank.f(p+12);
    }else return false;
    unsigned win=ws.u(16,4),wbct=ws.u(20,4);
    if(!ws.has(win,12)||!ws.has(wbct,16))return false;
    unsigned desc=ws.u(win+8,4),group2=ws.u(wbct+12,4);
    if(!ws.has(group2,16)||!ws.has(desc,116)||__builtin_memcmp(ws.b+desc,"se00_0.aw",10))return false;
    unsigned ctrl=ws.u(group2+12,4);
    if(!ws.has(ctrl,8))return false;
    unsigned cnt=ws.u(ctrl+4,4);if(!cnt||cnt>4096||!ws.has(ctrl,8+4*cnt)||!ws.has(desc,116+4*cnt))return false;
    unsigned target=bank.u(v+4,4)&65535;
    for(unsigned j=0;j<cnt;++j){
        unsigned off=ws.u(ctrl+8+4*j,4);if(!ws.has(off,4))return false;
        if((ws.u(off,4)&65535)!=target)continue;
        unsigned w=ws.u(desc+116+4*j,4);if(!ws.has(w,36))return false;
        unsigned codec=ws.u(w+1,1),bytes=ws.u(w+12,4),end=ws.u(w+16,4)?ws.u(w+24,4):0;
        unsigned sampleCount=end?end:ws.u(w+28,4),loop=end?ws.u(w+20,4):0;
        if((codec!=0&&codec!=2)||!sampleCount||sampleCount>170000||(end&&loop>=end)||
           (codec==0?((sampleCount+15)/16)*9:sampleCount)>bytes)return false;
        float rate=ws.f(w+4)*pitch*bank.f(v+12);
        if(bank.tag(p,"INST"))rate*=__builtin_exp2f(((int)key-(int)ws.u(w+2,1))/12.f);
        float velocity=vel/127.f,level=gain*bank.f(v+8)*velocity*velocity*4096.f;
        if(!(rate>=1000.f&&rate<=96000.f&&level>=0.f&&level<=65535.f))return false;
        out={id,ws.u(w+8,4),sampleCount,codec,loop,end,unsigned(rate+.5f),unsigned(level+.5f)};return true;
    }
    return false;
}
static void loadEngineExtras(const u8 *bytes,unsigned len){
    if(__atomic_load_n(&engineExtraPublished,__ATOMIC_ACQUIRE))return;
    EngineView baa{bytes,len},bank{},ws{},sc{};
    for(unsigned at=4;baa.has(at,4)&&!baa.tag(at,">_AA");){
        unsigned step=baa.tag(at,"ws  ")||baa.tag(at,"bms ")?16:baa.tag(at,"bsft")?8:12;
        if(!baa.has(at,step))return;
        if((baa.tag(at,"bnk ")||baa.tag(at,"ws  "))&&baa.u(at+4,4)==1){
            unsigned p=baa.u(at+8,4);if(!baa.has(p,8))return;
            EngineView v=baa.at(p,baa.u(p+4,4));if(baa.tag(at,"bnk "))bank=v;else ws=v;
        }else if(baa.tag(at,"bsc ")){
            unsigned p=baa.u(at+4,4),end=baa.u(at+8,4);if(end<p)return;sc=baa.at(p,end-p);
        }
        at+=step;
    }
    unsigned resolved=0;
    for(unsigned i=0;i<8;i++){engineExtras[i]={};if(engineProgram(sc,bank,ws,engineKey(i),engineExtras[i]))++resolved;}
    __atomic_store_n(&engineExtraPublished,1,__ATOMIC_RELEASE);
    OSReport("MKDD audio: resolved %u/8 special engine sample references\n",resolved);
}
