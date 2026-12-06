#!/usr/bin/env python3
"""Prepare verified PAL-only steering data for an experimental recompiler.

Generated code is derived from the user's disc and must stay local. This does
not provide a 3DS runtime, graphics backend or a playable build.
"""
import hashlib
from pathlib import Path
import re

root=Path(__file__).resolve().parent.parent
work=root/'work/pal-recomp'
dol=work/'main.dol'
expected='f3bf225dd81cd9eb094fa9f8415f95f6bbcb9d10'
if hashlib.sha1(dol.read_bytes()).hexdigest()!=expected:raise ValueError('Unexpected PAL executable')
manual=(root/'work/upstream/mkdd-main/config/Release_eu/symbols.yml').read_text(encoding='utf-8')
generated=(work/'symbols.txt').read_text(encoding='utf-8')
names=['OSSaveContext','OSLoadContext','OSReport','OSPanic']
addresses={}
for name in names:
    known=re.findall(r'^\s*0x([0-9a-fA-F]+):\s*'+re.escape(name)+r'(?:\s|$)',manual,re.MULTILINE)
    inferred=re.findall(r'^'+re.escape(name)+r' = \.\w+:0x([0-9a-fA-F]+); // type:function',generated,re.MULTILINE)
    if len(known)!=1 or len(inferred)!=1 or int(known[0],16)!=int(inferred[0],16):
        raise ValueError(f'PAL address not independently confirmed: {name}')
    addresses[name]=int(known[0],16)
tables=work/'recomp';tables.mkdir(parents=True,exist_ok=True)
(tables/'hle.txt').write_text('# Independently confirmed PAL OS hooks\n'+'\n'.join(names)+'\n',encoding='utf-8')
(tables/'special_calls.txt').write_text(f"{addresses['OSSaveContext']:08X} OSSaveContext\n",encoding='utf-8')
(tables/'names.txt').write_text(''.join(f'{addresses[n]:08X} {n}\n' for n in names),encoding='utf-8')
print('PAL OS hook addresses verified:',', '.join(f'{name}=0x{addresses[name]:08X}' for name in names))
print('Scheduler idle patch and other region-specific steering remain unverified and were not copied from the US build.')
