#!/usr/bin/env python3
"""Create the SD-side list checked before entering the game runtime."""
import json
import struct
from pathlib import Path

root=Path(__file__).resolve().parent/'sd-card/3ds/mkdd/assets'
receipt=json.loads((root/'disc-original/extraction-manifest.json').read_text(encoding='utf-8-sig'))
if receipt.get('game_id')!='GM4P01' or receipt.get('files_extracted')!=323:
    raise ValueError('Expected the supplied GM4P01 disc extraction')
paths=['disc-original/'+item['path'] for item in receipt['files']]
paths += ['disc-original/sys/main.dol','ui/title-logo.t3x','courses/mario-circuit.mk3m','courses/mario-circuit.mk3r',
          'collision/mario-circuit.mk3c','courses/converted/Mario/actors.mk3o',
          'karts/converted/mario/body.mk3m','karts/converted/mario/tire-l/mesh.mk3m',
          'karts/converted/mario/tire-r/mesh.mk3m','audio/music/circuit.mk3s']
paths += ['disc-original/sys/'+name for name in ('boot.bin','bi2.bin','apploader.img','fst.bin','disc-layout.mk3d')]
layout=(root/'disc-original/sys/disc-layout.mk3d').read_bytes()
if len(layout)<16 or layout[:4]!=b'MK3D':raise ValueError('Invalid disc layout')
version,_,count=struct.unpack_from('<III',layout,4)
if version!=1 or not 0<count<=1024:raise ValueError('Invalid disc layout header')
pos=16
for _ in range(count):
    if pos+12>len(layout):raise ValueError('Truncated disc layout')
    _,_,length,reserved=struct.unpack_from('<IIHH',layout,pos);pos+=12
    if not length or length>240 or reserved or pos+length>len(layout):raise ValueError('Invalid disc layout entry')
    name=layout[pos:pos+length].decode('ascii');pos+=length
    if name.startswith('disc-original/sys/gap-') and name.endswith('.bin'):
        paths.append(name)
if pos!=len(layout):raise ValueError('Trailing disc layout data')
drivers=['babyluigi','babymario','bosspakkun','catherine','daisy','dk','dkjr','kingteresa',
         'kinopico','kinopio','koopa','koopajr','luigi','mario','nokonoko','patapata',
         'peach','waluigi','wario','yoshi']
for name in drivers:
    paths.extend([f'characters/converted/{name}/mesh.mk3m',f'characters/converted/{name}/drive-a.mk3a'])
texture_dirs=['textures/mario-circuit-runtime','karts/converted/mario/textures-runtime',
              'karts/converted/mario/tire-l/textures-runtime','karts/converted/mario/tire-r/textures-runtime']
texture_dirs += [f'characters/converted/{name}/textures-runtime' for name in drivers]
for directory in texture_dirs:
    textures=sorted((root/directory).glob('*.t3x'))
    if not textures:raise FileNotFoundError(f'No runtime textures in {root/directory}')
    paths.extend(p.relative_to(root).as_posix() for p in textures)
if len(paths)!=len(set(paths)):raise ValueError('Duplicate game data path')
lines=['MKDD-REQUIRED-1']
for name in paths:
    p=root/name
    if not p.is_file():raise FileNotFoundError(p)
    if '\t' in name or '\n' in name:raise ValueError('Unsafe game data path')
    lines.append(f'{p.stat().st_size}\t{name}')
(root/'game-files.tsv').write_text('\n'.join(lines)+'\n',encoding='utf-8',newline='\n')
print(f'Prepared startup inventory for {len(paths)} external game-data files')
