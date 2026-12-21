"""Resolve PAL engine, impacts and race voice sample references at build time."""
from pal_cues import u
import struct

def generate(baa):
    def section(data,tag,idx):
        p=4
        while data[p:p+4]!=b'>_AA':
            kind=data[p:p+4]
            if kind==tag and u(data,p+4)==idx:
                a=u(data,p+8)
                return data[a:a+u(data,a+4)]
            p+=16 if kind in (b'ws  ',b'bms ') else 8 if kind==b'bsft' else 12
        raise ValueError(tag)
    def chunk(tag):
        p=baa.index(tag,4,0x154)
        return baa[u(baa,p+4):u(baa,p+8)]
    seq=chunk(b'bsc ')
    dyn=chunk(b'baac')
    select=dyn[u(dyn,4):u(dyn,8)]
    race=dyn[u(dyn,8):u(dyn,12)]
    def bank(data,num,name):
        inst=section(data,b'bnk ',num)
        ws=section(data,b'ws  ',num)
        desc=u(ws,u(ws,16)+8)
        assert ws[desc:].startswith(name+b'\0')
        ctrl=u(ws,u(ws,u(ws,20)+12)+12)
        waves={}
        for j in range(u(ws,ctrl+4)):
            wid=u(ws,u(ws,ctrl+8+4*j))&65535
            off=u(ws,desc+116+4*j)
            waves[wid]=ws[off:off+36]
        return inst,waves
    banks={0:bank(baa,1,b'se00_0.aw'),2:bank(race,3,b'Voice_0.aw'),6:bank(select,3,b'SelectVoice_0.aw')}
    def sample(prog,key,vel):
        # waves.cpp chooses the archive by sound group. Refuse to feed
        # an offset in another archive to that runtime dispatch.
        expected=(0,0,6,2)[sound_id>>16]
        assert prog>>8==expected,(hex(sound_id),hex(prog))
        b,waves=banks[prog>>8]
        p=u(b,36+4*(prog&255))
        def region(o,v):
            for i in range(u(b,o)):
                r=u(b,o+4+i*4)
                if v<=b[r]:return r
            raise ValueError((prog,key,vel))
        drum=b[p:p+4]==b'PER2'
        if drum:
            r=u(b,p+136+key*4)
            v=region(r+16,vel)
            gain,pitch=struct.unpack_from('>ff',b,r)
        else:
            assert b[p:p+4]==b'INST',(prog,key)
            v=region(region(p+40,key)+4,vel)
            gain,pitch=struct.unpack_from('>ff',b,p+8)
        vg,vp=struct.unpack_from('>ff',b,v+8)
        w=waves[u(b,v+4)&65535]
        rate=struct.unpack_from('>f',w,4)[0]*pitch*vp*(1 if drum else 2**((key-w[2])/12))
        end=u(w,24) if u(w,16) else 0
        n=end or u(w,28)
        assert w[1] in (0,2) and n<=(u(w,12) if w[1]==2 else u(w,12)//9*16),(prog,key,n,u(w,12))
        return u(w,8),n,w[1],u(w,20) if end else 0,end,round(rate),round(gain*vg*(vel/127)**2*4096)
    def tracks(idx):
        g=u(seq,8+4*(idx>>16))
        p=u(seq,g+4+4*(idx&65535))
        reg=0
        if seq[p]==0xd8:
            reg=u(seq,p+2,2)
            p=u(seq,p+5,3)
            if seq[p]==0xd1:p+=3
        if seq[p]==0xe0:p+=3
        if seq[p]!=193:yield p,reg
        while seq[p]==193:
            yield u(seq,p+2,3),reg
            p+=5
    def first(pc,reg):
        prog=None
        for _ in range(32):
            op=seq[pc];pc+=1
            if op==225:prog=u(seq,pc,2);pc+=2
            elif op in (234,195,216):pc+=3
            elif op==214:pc+=2
            elif op==233:pc+=10
            elif op==199:pc=u(seq,pc,3)
            elif op==184:pc+=2
            elif op in (180,240,241):pc+=1
            elif op==147 and seq[pc:pc+2]==b'\x40\xb3':
                return sample(prog,reg,seq[pc+4])
            elif op<128 and prog!=None:
                if not seq[pc+1]:return None
                return sample(prog,op,seq[pc+1])
            else:return None
    impacts=[0x15,0x16,0x17,0x18,0x19,0x1a,0x1d,0x1e,0x21,0x22,0x23,0x24,0x53,0x54,0x56,0x57,0x67,0x68,0x7d,0x7e,0x11,0x1b,0x1c,0x28,0x35,0x44]
    # KartSoundMgr ground material tables, brake, spin and slip programs.
    impacts=sorted(set(impacts).union(range(10),[12,0x36,0x3a,0x3b,0x4d,0x4e,0x4f,0x57,0x58,
        0x59,0x5c,0x5f,0x69,0x82,0xb3],range(0x45,0x4b),range(0x6e,0x78),range(0x9d,0xb1),range(0xb5,0xc9)))
    for sound_id in [*range(16),*range(20,36),*(0x10000+j for j in sorted(impacts)),0x20001,*range(0x2000e,0x20022),*range(0x20048,0x2005c),*range(0x30000,0x30000+820)]:
        for pc,reg in tracks(sound_id):
            s=first(pc,reg)
            if s:
                yield (sound_id,*s)
                break

def metadata(root):
    import os
    from pathlib import Path
    disc=Path(os.environ.get('MKDD_PAL_DOL',root/'outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol')).parent.parent
    rows=list(generate((disc/'AudioRes/GCKart.baa').read_bytes()))
    # Voice 0x25 per driver is an award sequence in bank 7.
    assert {r[0] for r in rows if r[0]>>16==3}=={0x30000+i for i in range(820) if i%41!=37}
    assert len(rows)==979 and rows==sorted(rows)
    return ',\n'.join('{'+','.join(map(str,n))+'}' for n in rows)
