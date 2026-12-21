// J2DPrint::parse keeps one font and transform throughout the drawing pass.
// Merge only the PAL 24px I4 font, leaving standalone glyphs and other
// formats on the normal JUTResFont path. All calls are on the GX producer.
namespace {
struct DDLetter {
    f32 x0,y0,x1,y1;
    u16 u,v;
    GXColor colors[4];
};
static DDLetter letters[80];
static unsigned letterCount;
static bool printing;
static const u8 *atlasSource;
static u8 atlasPixels[512*512/2] __attribute__((aligned(32)));
static GXTexObj atlasImage;

void emitLetters(DDVertex *out,unsigned count,int,const void *){
    const u8 order[]={0,1,2,3};
    for(unsigned i=0;i<count/4;i++){
        const auto &g=letters[i];
        for(auto j:order){
            bool right=j==1||j==2, bottom=j>=2;
            const auto &c=g.colors[j];
            *out++=DDVertex{{right?g.x1:g.x0,bottom?g.y1:g.y0,0},
                            {c.r,c.g,c.b,c.a},
                            {(g.u+24*right)/512.f,(g.v+24*bottom)/512.f},{0,0,1}};
        }
    }
}
void flushLetters(){
    if(!letterCount)return;
    GXLoadTexObj(&atlasImage,GX_TEXMAP0);
    ddPrimitive(GX_QUADS,letterCount*4,emitLetters,nullptr);
    letterCount=0;
}
bool useAtlas(const ResFONT::GlyphBlock *g){
    if(atlasSource)return atlasSource==g->mData;
    if(g->mCellWidth!=24||g->mCellHeight!=24||g->mTextureFormat!=GX_TF_I4||
       g->mTextureWidth!=128||g->mTextureHeight!=128||g->mTextureSize!=8192||
       g->mNumRows!=5||g->mNumColumns!=5||g->mStartCode!=0||g->mEndCode!=224||
       g->mSize!=32+9*8192)return false;
    // Copy 8x8 I4 tile rows. Leave an eight-pixel gutter on all sides
    // and extend the left/top edges for the bilinear filter.
    for(unsigned page=0;page<9;page++){
        const u8 *src=g->mData+page*8192;
        unsigned ox=(page%3)*18+1,oy=(page/3)*18+1;
        for(unsigned row=0;row<16;row++){
            u8 *dst=atlasPixels+((oy+row)*64+ox)*32;
            __builtin_memcpy(dst,src+row*512,512);
            for(unsigned y=0;y<8;y++){
                u8 edge=dst[4*y]>>4;
                __builtin_memset(dst-32+4*y,edge*17,4);
            }
            if(!row)for(int tile=-1;tile<16;tile++)
                for(unsigned y=0;y<8;y++)
                    __builtin_memcpy(dst-2048+tile*32+4*y,dst+tile*32,4);
        }
    }
    GXInitTexObj(&atlasImage,atlasPixels,512,512,GX_TF_I4,GX_CLAMP,GX_CLAMP,0);
    GXInitTexObjLOD(&atlasImage,GX_LINEAR,GX_LINEAR,0,0,0,0,0,GX_ANISO_1);
    atlasSource=g->mData;
    return true;
}
}
extern "C" void ddBeginLetters(){printing=true;}
extern "C" void ddEndLetters(){flushLetters();printing=false;}
