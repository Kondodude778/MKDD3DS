#!/usr/bin/env python3
"""Extract a GameCube RARC archive to a local directory, preserving paths."""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def extract(data, output, include=None):
    def read(fmt, at):
        size = struct.calcsize(fmt)
        if at < 0 or at + size > len(data): raise ValueError('Truncated RARC')
        return struct.unpack_from(fmt, data, at)
    if len(data) < 0x40 or data[:4] != b'RARC': raise ValueError('Expected RARC archive')
    total, base, files_base = read('>III', 4)
    if total > len(data) or base != 0x20: raise ValueError('Invalid RARC header')
    files_base += base
    nodes, node_rel, entries, entry_rel, strings_size, strings_rel = read('>6I', base)
    node_base, entry_base, strings_base = node_rel+base, entry_rel+base, strings_rel+base
    if not nodes or nodes > 100000 or entries > 1000000: raise ValueError('Invalid RARC counts')
    if node_base + nodes*16 > total or entry_base + entries*20 > total or strings_base+strings_size > total or files_base > total:
        raise ValueError('Invalid RARC table ranges')
    root=output.resolve(); root.mkdir(parents=True, exist_ok=True)
    receipt=[]; seen=set()
    def visit(index, parts):
        if index >= nodes or index in seen: raise ValueError('Invalid or repeated RARC directory node')
        seen.add(index)
        count, first=read('>HI',node_base+index*16+10)
        if first+count > entries: raise ValueError('Invalid RARC directory entries')
        for i in range(first,first+count):
            flags_name, offset, size=read('>III',entry_base+i*20+4)
            start=strings_base+(flags_name & 0xffffff)
            if start >= strings_base+strings_size: raise ValueError('Invalid RARC filename')
            end=data.find(b'\0',start,strings_base+strings_size)
            if end < 0: raise ValueError('Unterminated RARC filename')
            name=data[start:end].decode('shift_jis')
            if name in ('.','..'): continue
            if not name or any(c in name for c in '/\\:') or name.endswith(('.', ' ')):
                raise ValueError('Unsafe RARC path component')
            relative=parts+[name]
            if flags_name>>24 & 2:
                visit(offset,relative)
            else:
                if files_base+offset+size > total: raise ValueError('RARC file exceeds archive')
                if include is not None and not include('/'.join(relative)):
                    continue
                target=root.joinpath(*relative)
                if not target.resolve().is_relative_to(root): raise ValueError('RARC path escapes output')
                target.parent.mkdir(parents=True,exist_ok=True)
                payload=data[files_base+offset:files_base+offset+size]
                target.write_bytes(payload)
                receipt.append({'path':'/'.join(relative),'bytes':len(payload),'sha256':hashlib.sha256(payload).hexdigest()})
    visit(0,[])
    return receipt


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive',type=Path); parser.add_argument('output',type=Path)
    args=parser.parse_args()
    files=extract(args.archive.read_bytes(),args.output)
    (args.output/'archive-manifest.json').write_text(json.dumps({'source':args.archive.name,'files':files},indent=2)+'\n',encoding='utf-8')
    print(f'Extracted {len(files)} RARC files to {args.output}')

if __name__=='__main__': main()
