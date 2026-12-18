#!/usr/bin/env python3
"""List only original disc data required by the experimental SD runtime."""
import struct
from pathlib import Path, PurePosixPath

assets=Path(__file__).resolve().parent/'sd-card/3ds/mkdd/assets'
layout=(assets/'disc-original/sys/disc-layout.mk3d').read_bytes()
if len(layout)<16 or layout[:4]!=b'MK3D':raise ValueError('Invalid disc layout')
version,disc_size,count=struct.unpack_from('<III',layout,4)
if version!=1 or not disc_size or not 323<=count<=1024:raise ValueError('Invalid disc layout header')
pos=16;names=[];end=0
for _ in range(count):
    if pos+12>len(layout):raise ValueError('Truncated disc layout')
    offset,size,n,reserved=struct.unpack_from('<IIHH',layout,pos);pos+=12
    if not n or n>240 or reserved or pos+n>len(layout) or not size or offset<end or offset+size>disc_size:
        raise ValueError('Invalid disc layout entry')
    name=layout[pos:pos+n].decode('ascii');pos+=n;path=PurePosixPath(name)
    if not name.startswith('disc-original/') or path.is_absolute() or any(x in ('.','..') for x in path.parts) or '\\' in name or ':' in name:
        raise ValueError('Unsafe disc layout path')
    file=assets.joinpath(*path.parts)
    if not file.is_file() or file.stat().st_size!=size:raise ValueError('Missing or wrong-sized disc data: '+name)
    names.append((name,size));end=offset+size
if pos!=len(layout) or len(set(name for name,_ in names))!=len(names):raise ValueError('Invalid disc layout termination')
names.append(('disc-original/sys/disc-layout.mk3d',len(layout)))
lines=['MKDD-ORIGINAL-1',str(len(names))]+[f'{size}\t{name}' for name,size in names]
target=assets/'original-game-files.tsv';temp=target.with_suffix('.tmp')
temp.write_text('\n'.join(lines)+'\n',encoding='ascii',newline='\n');temp.replace(target)
print(f'Prepared original-disc inventory for {len(names)} external files')
