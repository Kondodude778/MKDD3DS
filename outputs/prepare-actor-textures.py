#!/usr/bin/env python3
"""Convert textures embedded in extracted course actor models.

This does not implement actor geometry, placement, animation or behavior.
Models with identical source hashes share one conversion.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

root=Path(__file__).resolve().parent;workspace=root.parent
assets=root/'sd-card/3ds/mkdd/assets';courses=assets/'courses/converted'
dest=assets/'objects/converted';dest.mkdir(parents=True,exist_ok=True)
env=os.environ.copy();env['PYTHONPATH']=os.pathsep.join([str(workspace/'work/toolchain/gclib-src/gclib-master'),
    str(workspace/'work/toolchain/gclib-pydeps'),env.get('PYTHONPATH','')])
catalog=json.loads((courses/'actor-manifest.json').read_text(encoding='utf-8'))
conversions={};references=[]
def run(*args):
    p=subprocess.run([sys.executable,*map(str,args)],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:raise ValueError(p.stdout.strip().splitlines()[-1] if p.stdout.strip() else 'conversion failed')

for course in catalog['courses']:
    if course['status']!='extracted':continue
    source=courses/course['course']/'actors-source'
    manifest=json.loads((source/'manifest.json').read_text(encoding='utf-8'))
    for f in manifest['files']:
        if not f['path'].lower().endswith(('.bmd','.bdl')):continue
        model=source/f['path'];digest=hashlib.sha256(model.read_bytes()).hexdigest()
        if digest!=f['sha256']:raise ValueError(f'Actor source hash mismatch: {model}')
        references.append({'course':course['course'],'model':f['path'],'sha256':digest})
        if digest in conversions:continue
        record={'sha256':digest,'example':f['path']};out=dest/digest
        try:
            run(root/'convert-bmd-textures.py',model,out/'textures','--tex3ds','C:/devkitPro/tools/bin/tex3ds.exe')
            run(root/'prepare-course-textures.py',out/'textures',out/'textures-runtime')
            texture_manifest=json.loads((out/'textures/textures-manifest.json').read_text(encoding='utf-8'))
            record.update(status='converted',textures=len(texture_manifest['textures']))
        except (ValueError,OSError) as exc:record.update(status='not converted',reason=str(exc))
        conversions[digest]=record
        print(len(conversions),course['course'],f['path'],record['status'],record.get('reason',''),flush=True)
(dest/'manifest.json').write_text(json.dumps({'format':'mkdd-actor-textures','schema':1,
    'note':'Texture preparation only; no actor rendering or behavior is implemented.',
    'models':list(conversions.values()),'references':references},indent=2)+'\n',encoding='utf-8')
