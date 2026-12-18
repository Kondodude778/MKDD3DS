#!/usr/bin/env python3
"""Prepare stable numeric filenames for already converted T3X course textures."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

p=argparse.ArgumentParser(description=__doc__);p.add_argument('texture_dir',type=Path);p.add_argument('destination',type=Path);a=p.parse_args()
m=json.loads((a.texture_dir/'textures-manifest.json').read_text(encoding='utf-8'))
a.destination.mkdir(parents=True,exist_ok=True);seen=set()
for item in m['textures']:
 index=item['index'];name=item['t3x']
 if not isinstance(index,int) or index<0 or index>=256 or index in seen or Path(name).name!=name:raise ValueError('Invalid texture manifest')
 seen.add(index);src=a.texture_dir/name;data=src.read_bytes()
 if len(data)!=item['bytes'] or hashlib.sha256(data).hexdigest()!=item['sha256']:raise ValueError(f'Texture checksum mismatch: {name}')
 shutil.copyfile(src,a.destination/f'{index:03d}.t3x')
print(f'Prepared {len(seen)} checked texture files')
