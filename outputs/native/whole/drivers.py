"""Stage the GM4P01 driver tuning table without checking in binary data."""
from pathlib import Path
import hashlib, os, struct

def adapt(path,s):
    if path=='include/Kawano/driver.h':
        # PAL 801b48a8 copies 95 floats and 801b4aac constructs 20 children.
        s=s.replace('mDriverDataDefault[91][14]','mDriverDataDefault[20][95]')
        s=s.replace('f32 data[91][14];','public:\n    f32 data[95];')
        s=s.replace('msDriverData[14]','msDriverData[20]')
    if path=='src/Kawano/driverAnim.cpp':
        s='#include "Kawano/driver.h"\n'
    return s

def generate(root):
    from kart_data import PAL_SHA256
    default=root/'outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol'
    dol=Path(os.getenv('MKDD_PAL_DOL',default)).read_bytes()
    if hashlib.sha256(dol).hexdigest()!=PAL_SHA256:
        raise ValueError('Expected PAL GM4P01 DOL')
    address=0x80358130
    for i in range(18):
        offset,base,size=[struct.unpack_from('>I',dol,72*j+4*i)[0] for j in range(3)]
        if base<=address and address+7600<=base+size:
            values=struct.unpack_from('>1900f',dol,offset+address-base)
            break
    else:
        raise ValueError('Missing driver data section')
    rows=['{'+','.join(v.hex()+'f' for v in values[i:i+95])+'}' for i in range(0,1900,95)]
    return Path(__file__).with_suffix('.cpp').read_text()+'\nf32 DriverDataChild::mDriverDataDefault[20][95]={'+','.join(rows)+'};\n'
