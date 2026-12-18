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

from concurrent.futures import ThreadPoolExecutor
import runpy
sky=runpy.run_path(str(root/'prepare-course-skies.py'))['convert']
def build(number):
    item={'archive':f'Mini{number}.arc'}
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
            out.mkdir(parents=True,exist_ok=True)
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
    if entry['status']=='converted':
        entry['sky']=sky(out)
    print(entry,flush=True)
    return entry
if __name__=='__main__':
    with ThreadPoolExecutor(3) as pool:
        entries=list(pool.map(build,[1,2,3,5,7,8]))
    if any(e['status']!='converted' for e in entries):sys.exit(1)
