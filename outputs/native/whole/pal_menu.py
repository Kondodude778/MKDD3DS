"""Reuse the recovered mode dialog with PAL-specific layout, text and timing."""
import re
from pathlib import Path


def dialog(base, header):
    rel = 'include/Kameda/PrintProgressive.h' if header else 'src/Kameda/PrintProgressive.cpp'
    s = (base / rel).read_text(encoding='latin1')
    s = s.replace('Kameda/PrintProgressive.h','Kawano/PrintPal.h')
    s = s.replace('PrintProgressive','PrintPal').replace('PRINTPROGRESSIVE_H','PRINTPAL_H')
    if header:
        return s.replace('int getOption()', 'void setOption(int val) { mOption = val; }\n    int getOption()')
    s = s.replace('Screen/progressive.arc','Screen/pal60.arc')
    s = re.sub(r'[Pp]rogressive\.(bck|blo|bpk|btk)',r'Pal_Hz.\1',s)
    # GCC truncates multi-character constants to 32 bits. BLO2 names are u64.
    s = re.sub(r"search\('([a-zA-Z0-9_]+)'\)",
               lambda m:'search(0x'+m[1].encode().hex()+'ULL)',s)
    s = s.replace('mcProgressiveScan','mcEuro60')
    # The two option labels are records 3 and 4 of the same localized BMG.
    s = s.replace('ResMgr::getPtr(ResMgr::mcYesNo)', 'mProgressiveScanRes')
    s = s.replace('mYesNoRes, 1','mYesNoRes, 3').replace('mYesNoRes, 0','mYesNoRes, 4')
    s = s.replace('buffer[15]', 'buffer[63]').replace('char buf[16]', 'char buf[64]')
    s = s.replace('mFrame = 539;', 'mFrame = 419;')
    s = s.replace('startSystemSe(0x2000c)', 'startSystemSe(0x20003)')
    # PAL ignores button input outside the selection screen.
    a = s.index('    else\n    {\n        for (int i = 0; i < 1;',s.index('void PrintPal::calc(int'))
    s = s[:a]+s[s.index('    mSTRKeyFrame +=',a):]
    assert s.count('ULL)')==9 and 'mcYesNo' not in s
    return s


def messages(s):
    # Keep immutable file bytes and decode offsets only when used.
    code = Path(__file__).with_name('pal_messages.inc').read_text()
    s = s[:s.index('    u32 getColor(')] + code + s[s.index('    void tagCnv('):]
    s = s.replace('while (*msg && n--)', 'if (!txtBuf || n <= 0) return;\n        while (msg && *msg && n > 1)')
    s = s.replace('char buf[32];','char buf[32] = {};')
    s = s.replace('*txtBuf++ = *msg++;','*txtBuf++ = *msg++; --n;')
    s = s.replace('*msg++;\n\n            u8 tagSize', '++msg;\n\n            u8 tagSize')
    s = s.replace('u8 tagGroup = *msg++;','if (tagSize < 5 || tagSize > 37) break;\n            u8 tagGroup = *msg++;')
    s = s.replace('u16 tagID = (*msg++ << 8);','u16 tagID = ((u8)*msg++ << 8);').replace('tagID += *msg++;','tagID += (u8)*msg++;')
    s = s.replace('switch (tagGroup)', '''if ((tagGroup == 0 && tagSize < 7) ||
                (tagGroup == 0xff && tagSize < (tagID ? 7 : 6)) ||
                (tagGroup >= 1 && tagGroup <= 3 && tagID >= 10) ||
                (tagGroup == 4 && (tagID >= 5 || !mStr[tagID]))) break;
            switch (tagGroup)''')
    return s.replace('for (char *bufPtr = buf; *bufPtr != 0;)', '''if ((int)strlen(buf) >= n) break;
            for (char *bufPtr = buf; *bufPtr != 0; --n)''')


def screen(s):
    # Keep the *source* stream alive and unchanged. Native pane constructors
    # copy the decoded fields, reference lists and materials into owned storage.
    s = s.replace('{ private_set(stream, flags, nullptr); }','{ return private_set(stream, flags, nullptr); }')
    s = s.replace('READU32_BE(blockbuf, 0x14)', 'blocks[0]._14')
    s = s.replace('u16 strSize = offset;', 'u32 strSize = offset;').replace('for (u16 i = 0; i < strSize;', 'for (u32 i = 0; i < strSize;')
    s = s.replace('bool J2DScreen::private_set(', '''extern "C" int ddDecodeBlo(void*,unsigned);
extern "C" void *ddBloAlloc(unsigned);
extern "C" void ddBloFree(void*);
bool J2DScreen::private_set(JSURandomInputStream* stream,u32 flags,JKRArchive* archive)
{
    if (!stream || stream->getAvailable()<32) return false;
    unsigned char header[12];
    if (stream->peek(header,sizeof header)!=sizeof header) return false;
    if (__builtin_memcmp(header,"SCRNblo2",8)) return false;
    unsigned size=(unsigned(header[8])<<24)|(unsigned(header[9])<<16)|
                  (unsigned(header[10])<<8)|header[11];
    if (size<32 || size>unsigned(stream->getAvailable())) return false;
    void *bytes=ddBloAlloc(size);
    if (!bytes) return false;
    bool ok=false;
    if (stream->read(bytes,size)==size && ddDecodeBlo(bytes,size)) {
        JSUMemoryInputStream native(bytes,size);
        ok=ddSetDecoded(&native,flags,archive);
    }
    ddBloFree(bytes);
    return ok;
}

bool J2DScreen::ddSetDecoded(''')
    return s


def clips(s):
    prefix = '''#include "JSystem/JKernel/JKRHeap.h"
extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);
template<typename T,typename Loader>
static J2DAnmBase *ddMenuAnimation(const void *src){
    unsigned size;
    __builtin_memcpy(&size,(const u8 *)src+8,4);
    size=__builtin_bswap32(size);
    if(size<64||size>0x1000000)return nullptr;
    void *storage=::operator new(sizeof(T)+size);
    if(!storage)return nullptr;
    auto data=(u8 *)storage+sizeof(T);
    if(!ddDecodeMenuClip(data,src,size)){
        ::operator delete(storage);
        return nullptr;
    }
    Loader loader;
    loader.mResource=new(storage) T();
    return loader.load(data);
}
'''
    anchor='J2DAnmBase* J2DAnmLoaderDataBase::load(const void* data)\n{'
    dispatch = '''
    if(data && !__builtin_memcmp(data,"J3D1",4)){
        unsigned type;
        __builtin_memcpy(&type,(const u8 *)data+4,4);
        switch(__builtin_bswap32(type)){
        case 'bck1':return ddMenuAnimation<J2DAnmTransformKey,J2DAnmKeyLoader_v15>(data);
        case 'bpk1':return ddMenuAnimation<J2DAnmColorKey,J2DAnmKeyLoader_v15>(data);
        case 'btk1':return ddMenuAnimation<J2DAnmTextureSRTKey,J2DAnmKeyLoader_v15>(data);
        case 'brk1':return ddMenuAnimation<J2DAnmTevRegKey,J2DAnmKeyLoader_v15>(data);
        case 'btp1':return ddMenuAnimation<J2DAnmTexPattern,J2DAnmFullLoader_v15>(data);
        default:return nullptr;
        }
    }'''
    assert anchor in s
    return s.replace(anchor,prefix+anchor+dispatch)


def font_header(s):
    # Preserve the address of shared glyph pages. Their texture bytes are
    # already in the format consumed by GXInitTexObj and the PICA cache.
    start=s.index('struct BlockHeader\n')
    end=s.index('struct JUTResFont :',start)
    data=s[start:end]
    data=re.sub(r'\b(u16|u32) (m\w+);',r'DDFontBE<\1> \2;',data)
    return s[:start]+'''template<class T> struct DDFontBE {
    T bytes;
    operator T() const {
        if constexpr(sizeof(T)==2)return __builtin_bswap16(bytes);
        else return __builtin_bswap32(bytes);
    }
};
'''+data+'''static_assert(sizeof(ResFONT)==32 && sizeof(ResFONT::GlyphBlock)==32);
static_assert(sizeof(ResFONT::InfoBlock)==20 && sizeof(BlockHeader)==8);
'''+s[end:]


def font_source(s):
    s=s.replace('u16 *leading_temp =','auto *leading_temp =')
    s=s.replace('u16 *phi_r5_2 = nullptr;', 'u16 lead=0, *phi_r5_2 = nullptr;')
    s=s.replace('phi_r5_2 = &mMapBlocks[i]->mLeading;', 'lead=mMapBlocks[i]->mLeading; phi_r5_2=&lead;')
    s=s.replace('(GXTexFmt)mGlyphBlocks[i]->mTextureFormat','(GXTexFmt)(u16)mGlyphBlocks[i]->mTextureFormat')
    assert s.count('GXPosition2u16(')==4
    s=s.replace('GXPosition2u16(', 'GXTexCoord2u16(')
    s=s.replace('GX_VA_TEX0, GX_CLR_RGBA, GX_RGBX8, 15','GX_VA_TEX0, GX_TEX_ST, GX_U16, 15')
    s=s.replace('GX_VA_POS, GX_CLR_RGBA, GX_RGBA4, 0','GX_VA_POS, GX_POS_XYZ, GX_S16, 0')
    s=s.replace('int shift_height = t_height + used_glyphs->mCellHeight << 15;',
                'int shift_height = (t_height + used_glyphs->mCellHeight) << 15;')
    anchor='f32 JUTResFont::drawChar_scale('
    s=s.replace(anchor,Path(__file__).with_name('font_batch.inc').read_text()+'\n'+anchor)
    return s.replace('    u16 tex_width = used_glyphs->mTextureWidth;', """
    if(printing && useAtlas(used_glyphs)){
        if(letterCount==80)flushLetters();
        unsigned page=_44;
        letters[letterCount++]={posMinX,posMinY,posMaxX,posMaxY,
            (u16)(8+(page%3)*144+mWidth),(u16)(8+(page/3)*144+mHeight),
            {mColor1,mColor2,mColor4,mColor3}};
        return retval;
    }
    u16 tex_width = used_glyphs->mTextureWidth;""")


def debug_font(root):
    import hashlib, os
    from kart_data import PAL_SHA256
    default=root/'outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol'
    dol=Path(os.getenv('MKDD_PAL_DOL',default)).read_bytes()
    if hashlib.sha256(dol).hexdigest()!=PAL_SHA256:
        raise ValueError('Expected PAL GM4P01 DOL')
    # Release_eu/symbols.yml maps this resource to 0x8032db80.
    blob=dol[0x32ab80:0x32ab80+16736]
    assert blob[:8]==b'FONTbfn1' and int.from_bytes(blob[8:12],'big')==len(blob)
    return 'const unsigned char JUTResFONT_Ascfont_fix12[] __attribute__((aligned(32)))={' + ','.join(map(str,blob))+'};\n'


def text_batch(s):
    s='extern "C" void ddBeginLetters(),ddEndLetters();\n'+s
    s=s.replace('    const u8* originalInput = inputString;',
                '    if (isDrawing) ddBeginLetters();\n    const u8* originalInput = inputString;')
    return s.replace('    return maxLineHeight - initialCursorY;',
                     '    if (isDrawing) ddEndLetters();\n    return maxLineHeight - initialCursorY;')

def window(s):
    # Per-window lifetime. All panes target one material table but each
    # controller still has its own clock. Never mutate the packed RARC.
    s='extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);\n'+s
    anchor='    mScreen->J2DScreen::set("Window.blo", 0x40000, mArchive);'
    assert anchor in s
    s=s.replace(anchor,anchor+'''
    auto clip=[&](const char *name)->void *{
        auto source=JKRFileLoader::getGlbResource(name,mArchive);
        if(!source)return nullptr;
        unsigned size=mArchive->getExpandedResSize(source);
        if(size<64||size>0x1000000)return nullptr;
        void *copy=heap->alloc(size,4);
        if(copy && ddDecodeMenuClip(copy,source,size))return copy;
        if(copy)heap->free(copy);
        return nullptr;
    };
    void *bck=clip("Window.bck"),*btk=clip("Window.btk"),*brk=clip("Window.brk");
    if(!bck||!btk||!brk)OSPanic(__FILE__,__LINE__,"Window animation load failed");
''')
    for ext in ('bck','btk','brk'):
        key='JKRFileLoader::getGlbResource("Window.'+ext+'", mArchive)'
        assert s.count(key)==1
        s=s.replace(key,ext)
    return s
