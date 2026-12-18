#!/usr/bin/env python3
"""Cook supported retail course geometry and textures for renderer development."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parent
workspace = root.parent
assets = root / 'sd-card/3ds/mkdd/assets'
catalog = assets / 'courses/converted/manifest.json'
spec = importlib.util.spec_from_file_location('mkdd_rarc', root / 'extract-rarc.py')
rarc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rarc)
env = os.environ.copy()
env['PYTHONPATH'] = os.pathsep.join([str(workspace/'work/toolchain/gclib-src/gclib-master'),
                                    str(workspace/'work/toolchain/gclib-pydeps'), env.get('PYTHONPATH','')])
tex3ds = Path('C:/devkitPro/tools/bin/tex3ds.exe')
if not tex3ds.exists():
    raise SystemExit(f'Texture converter unavailable: {tex3ds}')

def run(*args):
    result = subprocess.run([sys.executable, *map(str,args)], env=env, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        raise ValueError(result.stdout.strip().splitlines()[-1] if result.stdout.strip() else 'converter failed')

results = []
for item in json.loads(catalog.read_text(encoding='utf-8'))['courses']:
    if item['status'] != 'converted' or item['archive'] == 'Award.arc':
        continue
    archive = assets/'disc-original/Course'/item['archive']
    name = archive.stem
    entry = {'archive': archive.name}
    try:
        with TemporaryDirectory(prefix='mkdd-graphics-') as temp:
            temp = Path(temp)
            files = rarc.extract(archive.read_bytes(),temp,
                                 include=lambda p: p.lower().endswith('_course.bmd'))
            if len(files)!=1:
                raise ValueError(f'Expected one course model, found {len(files)}')
            model=temp/files[0]['path']
            out=assets/'courses/converted'/name
            obj=temp/'model.obj'; bindings=temp/'materials.json'
            run(root/'export-bmd-geometry.py', model, obj)
            run(root/'inspect-bmd-materials.py', model, bindings)
            run(root/'pack-course-mesh.py', obj, bindings, out/'mesh.mk3m')
            run(root/'convert-bmd-textures.py', model, out/'textures', '--tex3ds', tex3ds)
            run(root/'prepare-course-textures.py', out/'textures', out/'textures-runtime')
            entry.update(status='converted', mesh='mesh.mk3m',
                         mesh_sha256=hashlib.sha256((out/'mesh.mk3m').read_bytes()).hexdigest(),
                         textures=len(json.loads((out/'textures/textures-manifest.json').read_text())['textures']))
    except (ValueError, OSError) as exc:
        entry.update(status='not converted', reason=str(exc))
    results.append(entry)
    print(name,entry['status'],entry.get('reason',''),flush=True)
out=assets/'courses/converted/graphics-manifest.json'
out.write_text(json.dumps({'format':'mkdd-course-graphics-catalog','schema':1,
    'note':'Experimental rigid geometry and first-texture materials; no game logic or full GX rendering.',
    'courses':results},indent=2)+'\n',encoding='utf-8')
