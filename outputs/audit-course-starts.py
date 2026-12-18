#!/usr/bin/env python3
"""Audit prototype start positions against converted collision triangles."""
import json
import math
from pathlib import Path
import struct

root=Path(__file__).resolve().parent/'sd-card/3ds/mkdd/assets/courses/converted'
catalog=json.loads((root/'graphics-manifest.json').read_text(encoding='utf-8'))
results=[]
for entry in catalog['courses']:
    if entry['status']!='converted':continue
    folder=root/Path(entry['archive']).stem
    route=(folder/'route.mk3r').read_bytes()
    magic,version,_,_,center_count,checkpoint_count,start_count=struct.unpack_from('<4s6I',route)
    if magic!=b'MK3R' or version!=1 or not start_count:raise ValueError(f'Invalid route in {folder.name}')
    x,y,z,rx,_,rz=struct.unpack_from('<3f3h',route,28+center_count*12+checkpoint_count*24)
    length=math.hypot(rx,rz);fx,fz=(rx/length,rz/length) if length else (0,1)
    x+=fx*250;z+=fz*250
    data=(folder/'collision.mk3c').read_bytes();magic,version,vertex_count,face_count=struct.unpack_from('<4sIII',data)
    if magic!=b'MK3C' or version!=1:raise ValueError(f'Invalid collision in {folder.name}')
    vertices=[struct.unpack_from('<3f',data,16+i*12) for i in range(vertex_count)]
    offset=16+vertex_count*12;heights=[]
    for i in range(face_count):
        ai,bi,ci=struct.unpack_from('<3I',data,offset+i*16);a,b,c=vertices[ai],vertices[bi],vertices[ci]
        det=(b[2]-c[2])*(a[0]-c[0])+(c[0]-b[0])*(a[2]-c[2])
        if abs(det)<0.0001:continue
        u=((b[2]-c[2])*(x-c[0])+(c[0]-b[0])*(z-c[2]))/det
        v=((c[2]-a[2])*(x-c[0])+(a[0]-c[0])*(z-c[2]))/det
        w=1-u-v
        if min(u,v,w)<-0.00001:continue
        height=u*a[1]+v*b[1]+w*c[1]
        if y-1000<=height<=y+1000:heights.append(height)
    results.append({'course':folder.name,'ground_found':bool(heights),
                    'start': [x,y,z], 'ground_y':max(heights) if heights else None})
    print(folder.name, 'ground found' if heights else 'no nearby ground')
output=root/'start-audit.json'
output.write_text(json.dumps({'note':'Geometric audit only; not an on-device play test.',
                              'courses':results},indent=2)+'\n',encoding='utf-8')
print('Ground found for',sum(x['ground_found'] for x in results),'of',len(results),'courses')
