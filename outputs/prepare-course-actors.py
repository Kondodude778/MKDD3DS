#!/usr/bin/env python3
"""Extract course actor source assets and placement records from retail archives.

These records are preparation data; they do not implement actor rendering,
behavior, collision, animation or race interactions.
"""
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import struct

root=Path(__file__).resolve().parent
assets=root/'sd-card/3ds/mkdd/assets'
spec=importlib.util.spec_from_file_location('rarc',root/'extract-rarc.py')
rarc=importlib.util.module_from_spec(spec);spec.loader.exec_module(rarc)
catalog=json.loads((assets/'courses/converted/graphics-manifest.json').read_text(encoding='utf-8'))
results=[]
for course in catalog['courses']:
    if course['status']!='converted':continue
    archive=assets/'disc-original/Course'/course['archive'];name=archive.stem
    dest=assets/'courses/converted'/name/'actors-source';dest.mkdir(parents=True,exist_ok=True)
    entry={'course':name}
    try:
        source=archive.read_bytes()
        files=rarc.extract(source,dest,include=lambda p:p.lower().startswith('objects/') or p.lower().endswith('.bol'))
        routes=[x for x in files if x['path'].lower().endswith('.bol')]
        if len(routes)!=1:raise ValueError(f'Expected one BOL, got {len(routes)}')
        bol=(dest/routes[0]['path']).read_bytes()
        if len(bol)<0x7c or bol[:4]!=b'0015':raise ValueError('Unsupported course BOL')
        count=struct.unpack_from('>H',bol,0x1e)[0];offset=struct.unpack_from('>I',bol,0x54)[0]
        if count>10000 or offset+count*64>len(bol):raise ValueError('Actor table exceeds BOL')
        records=[];packed=bytearray(struct.pack('<4sII',b'MK3O',1,count))
        for index in range(count):
            values=struct.unpack_from('>6f6h4H4B8h',bol,offset+index*64)
            if not all(math.isfinite(v) for v in values[:6]):raise ValueError(f'Actor {index} has invalid transform')
            packed.extend(struct.pack('<6f6h4H4B8h',*values))
            records.append({'position':values[:3],'scale':values[3:6],
                'forward':values[6:9],'up':values[9:12],'id':values[12],
                'path_id':values[13],'unknown':values[14],'point_index':values[15],
                'filter':values[16],'presence':values[17],'collision_flag':values[18],
                'reserved':values[19],'parameters':values[20:28]})
        output=dest.parent/'actors.mk3o';output.write_bytes(packed)
        manifest={'source_archive':archive.name,'archive_sha256':hashlib.sha256(source).hexdigest(),
                  'placements':records,'files':files,'note':'Original assets and placements; actor behavior is not implemented.'}
        (dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
        entry.update(status='extracted',placements=count,source_files=len(files),
                     model_files=sum(x['path'].lower().endswith(('.bmd','.bdl')) for x in files),
                     placement_sha256=hashlib.sha256(packed).hexdigest())
    except (OSError,ValueError,struct.error) as exc:entry.update(status='not extracted',reason=str(exc))
    results.append(entry);print(name,entry['status'],entry.get('placements',''),entry.get('reason',''),flush=True)
out=assets/'courses/converted/actor-manifest.json'
out.write_text(json.dumps({'format':'mkdd-course-actors','schema':1,'courses':results},indent=2)+'\n',encoding='utf-8')
