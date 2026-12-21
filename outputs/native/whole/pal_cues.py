"""Resolve PAL BSC system cues to the resident SE wave set. Emit note
metadata only. Wave bytes stay on the SD and are decoded at runtime."""
import math
import os
from pathlib import Path
import struct

def u(d,p,n=4):
    if not 0<=p<=len(d)-n:raise ValueError(p)
    return int.from_bytes(d[p:p+n],'big')

SYSTEM=(0,2,3,4,5,6,7,8,9,10,11,12,13)
KART=(0x1000f,0x10010,0x10013,0x10030,0x10014,0x10033,0x10034,0x10037,0x100cd)

# One iteration of each moving item's BSC loop. NDSP owns repetition.
LEVEL=(0x40001,0x40002,0x40003,0x40061,0x4008b)
OBJECT=(0x40000,0x40021,0x4001f,0x4002b,0x4002c,0x4003f,0x4005f,0x40060,0x4008e)

EVENT=(0x1000b,0x10029,0x1002a,0x1002e,0x1002f,0x10031,0x10032,
       0x10038,0x10039,0x1003e,0x10041,0x10042,0x10043,0x1005a,0x10064,
       0x2005c,0x2005d,0x20065,0x20066,0x20067,0x40005)

def parse(baa):
    sections={}
    p=4
    while baa[p:p+4]!=b'>_AA':
        tag=baa[p:p+4]
        if tag in (b'ws  ',b'bnk ') and u(baa,p+4)==1:
            a=u(baa,p+8)
            sections[tag]=baa[a:a+u(baa,a+4)]
        if tag==b'bsc ':sections[tag]=baa[u(baa,p+4):u(baa,p+8)]
        p+=16 if tag in (b'ws  ',b'bms ') else 8 if tag==b'bsft' else 12
        if p>=len(baa):raise ValueError('BAA directory')
    bank,ws,sc=(sections[k] for k in (b'bnk ',b'ws  ',b'bsc '))
    if not (bank.startswith(b'IBNK') and ws.startswith(b'WSYS') and sc.startswith(b'SC')):raise ValueError('PAL audio sections')
    desc=u(ws,u(ws,16)+8)
    ctrl=u(ws,u(ws,u(ws,20)+12)+12)
    waves={}
    for j in range(u(ws,ctrl+4)):
        wid=u(ws,u(ws,ctrl+8+4*j))&65535
        off=u(ws,desc+116+4*j)
        waves[wid]=ws[off:off+36]
    def instrument(program,key,velocity,target):
        inst=u(bank,36+4*program)
        kind=bank[inst:inst+4]
        if kind not in (b'INST',b'PER2'):raise ValueError(program)
        def region(off,value):
            for i in range(u(bank,off)):
                q=u(bank,off+4+4*i)
                if value<=bank[q]:return q
            raise ValueError(value)
        if kind==b'PER2':
            drum=u(bank,inst+136+key*4)
            if not drum:raise ValueError((program,key))
            v=region(drum+16,velocity)
            gain,pitch=struct.unpack_from('>ff',bank,drum)
        else:
            k=region(inst+40,key)
            v=region(k+4,velocity)
            gain,pitch=struct.unpack_from('>ff',bank,inst+8)
        wid=u(bank,v+4)&65535
        w=waves[wid]
        if w[1]!=0:raise ValueError('wave codec')
        vg,vp=struct.unpack_from('>ff',bank,v+8)
        rate=struct.unpack_from('>f',w,4)[0]*pitch*vp*(1 if kind==b'PER2' else 2**((key-w[2])/12))
        final=rate*2**((target-key)/12)
        # Looping instruments only need the prefix up to the loop end.
        # SE00 wave 123 declares 3966 samples but stores 3840, exactly
        # its loop endpoint. Never decode into the next wave.
        end=u(w,24) if u(w,16) else 0
        count=end or u(w,28)
        if count>u(w,12)//9*16 or (end and u(w,20)>=end):raise ValueError((wid,count))
        return (u(w,8),u(w,12),count,u(w,20),end,round(rate),round(final),round(gain*vg*4096))
    for idx in SYSTEM+KART+OBJECT+LEVEL+EVENT:
        group=u(sc,8+4*(idx>>16) if idx>>16 else 16)
        p=u(sc,group+4+4*(idx&65535))
        while sc[p]==0xc1:
            pc=u(sc,p+2,3)
            p+=5
            tick=0
            vol=127
            program=None
            previous=60
            adsr=(0,0,0,32767,0)
            def read(n=1):
                nonlocal pc
                x=u(sc,pc,n)
                pc+=n
                return x
            def midi():
                x=0
                for _ in range(4):
                    val=read()
                    x=(x<<7)|(val&127)
                    if val<128:return x
                raise ValueError('unterminated gate')
            for _ in range(256):
                op=read()
                if op==0xff:break
                if op==0xc7:
                    if idx in LEVEL:break
                    pc=read(3)
                    # Both rolling tracks jump back over their last three
                    # notes. Include the echo tail and a full 27-tick loop.
                    if idx in (0x1000f,0x10010) and tick>=120:break
                elif op in (0xea,0xd8):read(3)
                elif op==0xf0:tick+=midi()
                elif op==0xe1:program=read(2)
                elif op==0xe8:
                    if idx not in (0x20065,0x20066):raise ValueError(idx)
                    read(4) # oscillator table, sustained in hardware
                elif op==0xba:
                    param,value,duration=read(),read(),read(2)
                    if param==0:vol=value
                elif op==0xe9:adsr=tuple(read(2) for _ in range(5))
                elif op==0xb4:previous=read()
                elif op in (0xb8,0xb9):
                    param=read()
                    val=read(1 if op==0xb8 else 2)
                    if param==0:vol=val if op==0xb8 else val>>8
                elif op<128:
                    flags,vel=read(),read()
                    if flags&7:raise ValueError('MIDI note')
                    gate=midi()
                    if idx in (0x1000f,0x10010):
                        gate=min(gate,120-tick)
                        if gate<=0:break
                    start=previous if flags&128 else op
                    previous=op
                    wave=instrument(program,start,vel,op)
                    if idx==0x4008b and not gate:
                        # Sustained wing noise under a 100 tick attack.
                        # Keep its last five WSYS periods for hardware repeat.
                        assert wave[4]>wave[3] and wave[5]==wave[6]
                        gate=132
                    if idx in (0x20065,0x20066):
                        # Retain a short attack then loop complete periods.
                        gate=32
                    if not gate and idx in OBJECT+EVENT:
                        # A zero gate means play the one-shot until its end.
                        assert not wave[4]
                        # The renderer sweeps exponentially in semitones.
                        # Integrate its rate over the note so the final key
                        # coincides with the end of the sample.
                        start_hz,end_hz=wave[5:7]
                        mean=start_hz if start_hz==end_hz else (end_hz-start_hz)/math.log(end_hz/start_hz)
                        gate=math.ceil(wave[2]*96/mean)
                    yield (idx,tick,gate,vel,vol,*wave,*adsr)
                    tick+=gate
                else:raise ValueError((idx,hex(pc-1),hex(op)))
            else:raise ValueError('cyclic cue')

def generate(root):
    disc=Path(os.environ.get('MKDD_PAL_DOL',root/'outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol')).parent.parent
    notes=list(parse((disc/'AudioRes/GCKart.baa').read_bytes()))
    if {n[0] for n in notes}!=set(SYSTEM+KART+OBJECT+LEVEL+EVENT):raise ValueError('missing PAL system cues')
    return ',\n'.join('{'+','.join(map(str,n))+'}' for n in notes)
if __name__=='__main__':print(generate(Path(__file__).resolve().parents[3]))
