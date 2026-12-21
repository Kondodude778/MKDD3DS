"""Adapt PAL movie code at staging time, keeping source media big endian."""
from pathlib import Path

def decoder(recomp):
    code=(recomp/'movie_decode.inc').read_text()
    helper=(recomp/'mkdd_movie.h').read_text().replace('#pragma once','')
    return code.replace('#include <stddef.h>','').replace('#include "mkdd_movie.h"',helper)+Path(__file__).with_name('thp.c').read_text()

def adapt(path,s):
    if path=='include/Kaneshige/THP/THPPlayer.h':
        return s.replace('void PrepareReady(int msg);','').replace('extern THPPlayer ActivePlayer;',"""extern THPPlayer ActivePlayer;
void PrepareReady(int msg);
int ddTHPFrame(const u8 *,unsigned,unsigned);
int ddTHPStream(const u8 *,unsigned,unsigned,unsigned,unsigned);""")
    if not path.startswith('src/Kaneshige/THP/'):return s
    if path.endswith('THPPlayer.c'):
        s=s.replace('    LCEnable();','').replace('    LCDisable();','')
        for field,start,end in [('header.magic',1,12),('compInfo',0,1),('videoInfo',0,3),('audioInfo',0,4)]:
            key='memcpy(&ActivePlayer.'+field+','
            assert s.count(key)==1
            s=s.replace(key,f'for(int k={start};k<{end};++k) WorkBuffer[k]=__builtin_bswap32(WorkBuffer[k]);\n    '+key)
        s=s.replace('strcmp(ActivePlayer.header.magic, "THP")','memcmp(ActivePlayer.header.magic, "THP", 4)')
        s=s.replace('ActivePlayer.header.version != 0x11000','''ActivePlayer.header.version != 0x11000 ||
        ActivePlayer.header.bufsize>65536 || !ActivePlayer.header.numFrames ||
        ActivePlayer.header.audioMaxSamples>644 ||
        ActivePlayer.header.movieDataOffsets>ActivePlayer.fileInfo.length ||
        ActivePlayer.header.movieDataSize>ActivePlayer.fileInfo.length-ActivePlayer.header.movieDataOffsets''')
        s=s.replace('offset += sizeof(THPFrameCompInfo);','''if(ActivePlayer.compInfo.numComponents!=2 || ActivePlayer.compInfo.frameComp[0]!=0 ||
       ActivePlayer.compInfo.frameComp[1]!=1){DVDClose(&ActivePlayer.fileInfo);return FALSE;}
    offset += sizeof(THPFrameCompInfo);''')
        s=s.replace('    ActivePlayer.internalState = 0;', '''    if(ActivePlayer.videoInfo.xSize!=608 || ActivePlayer.videoInfo.ySize!=448 ||
       ActivePlayer.audioInfo.sndChannels!=2 || ActivePlayer.audioInfo.sndNumTracks!=1 ||
       ActivePlayer.audioInfo.sndFrequency!=32000){DVDClose(&ActivePlayer.fileInfo);return FALSE;}
    ActivePlayer.internalState = 0;''',1)
        s=s.replace('ActivePlayer.header.movieDataOffsets + WorkBuffer[0]','ActivePlayer.header.movieDataOffsets + __builtin_bswap32(WorkBuffer[0])')
        s=s.replace('WorkBuffer[1] - WorkBuffer[0]','__builtin_bswap32(WorkBuffer[1]) - __builtin_bswap32(WorkBuffer[0])')
        s=s.replace('            threadData = ActivePlayer.movieData', '''            if(!ddTHPStream(ActivePlayer.movieData,ActivePlayer.header.movieDataSize,
                    ActivePlayer.header.firstFrameSize,ActivePlayer.header.numFrames,
                    ActivePlayer.header.audioMaxSamples))return FALSE;
            threadData = ActivePlayer.movieData''')
    if path.endswith('THPRead.c'):
        s=s.replace('status = DVDReadPrio','status = (initReadSize<16 || (u32)initReadSize>ActivePlayer.header.bufsize) ? -1 : DVDReadPrio')
        s=s.replace('if (status != initReadSize)','if (status < 0 || status != initReadSize || !ddTHPFrame(buf->ptr,status,ActivePlayer.header.audioMaxSamples))')
        s=s.replace('if (status == -1)\n                ActivePlayer.dvdError','ActivePlayer.dvdError')
        s=s.replace('OSSuspendThread(&ReadThread);','OSSuspendThread(&ReadThread);\n            return NULL;',1)
        s=s.replace('PushReadedBuffer(buf);','').replace('initReadSize = *(s32*)buf->ptr;', '''initReadSize = __builtin_bswap32(*(u32*)buf->ptr);
        PushReadedBuffer(buf);''')
    if path.endswith('Decode.c'):
        s=s.replace('*(s32 *)readBuffer.ptr','__builtin_bswap32(*(u32 *)readBuffer.ptr)')
        for key in ('*offsets','*tileOffsets'):
            s=s.replace('+= '+key+';', '+= __builtin_bswap32('+key+');')
        s=s.replace('*offsets * ActivePlayer.curAudioTrack','__builtin_bswap32(*offsets) * ActivePlayer.curAudioTrack')
    return s
