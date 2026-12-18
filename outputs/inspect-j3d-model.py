#!/usr/bin/env python3
"""Inspect bounded J3D BMD/BDL chunks and shape bounds for course conversion."""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path


def inspect(data):
    if len(data)<0x20 or data[:4] not in (b'J3D1',b'J3D2') or data[4:8] not in (b'bmd3',b'bdl4'):
        raise ValueError('Expected J3D BMD/BDL model')
    length,count=struct.unpack_from('>II',data,8)
    if length>len(data) or length<0x20 or count>1024: raise ValueError('Invalid model header')
    chunks=[]; shapes=[]; off=0x20
    for _ in range(count):
        if off+8>length: raise ValueError('Truncated chunk header')
        tag=data[off:off+4].decode('ascii','strict'); size=struct.unpack_from('>I',data,off+4)[0]
        if size<8 or off+size>length: raise ValueError(f'Invalid {tag} chunk size')
        chunks.append({'type':tag,'offset':off,'bytes':size})
        if tag=='SHP1':
            if size<0x2c: raise ValueError('Truncated SHP1 header')
            n=struct.unpack_from('>H',data,off+8)[0]; shape_offset=struct.unpack_from('>I',data,off+12)[0]
            if shape_offset+n*40>size: raise ValueError('SHP1 shape table exceeds chunk')
            for i in range(n):
                at=off+shape_offset+i*40
                matrix_type,_,groups,attrib,matrix_index,group_index,_=struct.unpack_from('>BB5H',data,at)
                radius,*bounds=struct.unpack_from('>7f',data,at+12)
                if not all(math.isfinite(v) for v in [radius,*bounds]): raise ValueError('Non-finite shape bounds')
                shapes.append({'index':i,'matrix_type':matrix_type,'packet_count':groups,'attribute_offset':attrib,
                    'matrix_data_index':matrix_index,'packet_index':group_index,'radius':radius,
                    'bounds_min':bounds[:3],'bounds_max':bounds[3:]})
        off+=size
    return {'format':'mkdd-j3d-inspection','schema':1,'model_type':data[4:8].decode('ascii'),
            'model_bytes':length,'model_sha256':hashlib.sha256(data).hexdigest(),'chunks':chunks,'shapes':shapes,
            'note':'Metadata only; geometry, transformations, materials and textures are not converted.'}


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('model',type=Path);parser.add_argument('output',type=Path)
    args=parser.parse_args(); result=inspect(args.model.read_bytes()); args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(f"Inspected {len(result['chunks'])} chunks and {len(result['shapes'])} shapes in {args.model.name}")

if __name__=='__main__':main()
