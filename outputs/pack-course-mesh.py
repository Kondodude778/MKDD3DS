#!/usr/bin/env python3
"""Pack the diagnostic Mario Circuit OBJ and material bindings for 3DS use.

MK3M v1 contains a header, per-shape draw ranges, then unindexed float32
position/UV vertices. Material texture is the first original texture slot,
not a TEV emulation. This file is not itself a renderer.
"""
import argparse
import json
import math
import struct
from pathlib import Path


def pack(obj, bindings):
    if bindings.get('format')!='mkdd-j3d-material-bindings': raise ValueError('Unexpected material binding format')
    mapping={}
    for row in bindings['shape_bindings']:
        if row['shape'] in mapping: raise ValueError('Shape has multiple bindings')
        mapping[row['shape']]=row['material']
    materials=bindings['materials']; positions=[];uvs=[];groups={};shape=None
    for line in obj.splitlines():
        parts=line.split()
        if not parts or parts[0].startswith('#'):continue
        if parts[0]=='v':
            if len(parts)!=4: raise ValueError('Expected xyz vertex')
            v=tuple(float(x) for x in parts[1:]);
            if not all(math.isfinite(x) for x in v):raise ValueError('Non-finite vertex')
            positions.append(v)
        elif parts[0]=='vt':
            if len(parts)<3:raise ValueError('Expected uv')
            uv=tuple(float(x) for x in parts[1:3]);
            if not all(math.isfinite(x) for x in uv):raise ValueError('Non-finite uv')
            uvs.append(uv)
        elif parts[0]=='g':
            if len(parts)!=2 or not parts[1].startswith('shape_'):raise ValueError('Invalid shape group')
            shape=int(parts[1][6:]);
            if shape in groups:raise ValueError('Duplicate shape group')
            groups[shape]=[]
        elif parts[0]=='f':
            if shape is None or len(parts)!=4:raise ValueError('Expected grouped triangle')
            for v in parts[1:]:
                indices=v.split('/')
                if len(indices)!=2:raise ValueError('Missing primary UV')
                pi,ui=(int(x)-1 for x in indices)
                if not (0<=pi<len(positions) and 0<=ui<len(uvs)):raise ValueError('Invalid OBJ index')
                groups[shape].append((*positions[pi],*uvs[ui]))
        else:raise ValueError(f'Unsupported OBJ directive {parts[0]}')
    if set(groups)!=set(mapping):raise ValueError('Shape groups and bindings do not match')
    header=struct.pack('<4sIII',b'MK3M',1,len(groups),sum(len(v) for v in groups.values()))
    records=bytearray();vertices=bytearray();first=0
    for shape,vs in sorted(groups.items()):
        material=mapping[shape]
        if material<0 or material>=len(materials):raise ValueError('Material out of range')
        slots=materials[material]['texture_slots'];texture=slots[0]['texture_index'] if slots else 0xffffffff
        records.extend(struct.pack('<5I',shape,material,texture,first,len(vs)))
        for v in vs:vertices.extend(struct.pack('<5f',*v))
        first+=len(vs)
    return header+records+vertices


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('obj',type=Path);p.add_argument('materials',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    data=pack(a.obj.read_text(encoding='utf-8'),json.loads(a.materials.read_text(encoding='utf-8')))
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(data)
    print(f'Packed {len(data)} bytes: {struct.unpack_from("<I",data,8)[0]} draw ranges and {struct.unpack_from("<I",data,12)[0]} vertices')

if __name__=='__main__':main()
