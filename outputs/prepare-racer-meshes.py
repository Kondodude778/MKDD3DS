#!/usr/bin/env python3
"""Cook supported driver bind poses for renderer bring-up."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parent;workspace=root.parent
assets=root/'sd-card/3ds/mkdd/assets';source=assets/'characters/source/driver';dest=assets/'characters/converted'
env=os.environ.copy();env['PYTHONPATH']=os.pathsep.join([str(workspace/'work/toolchain/gclib-src/gclib-master'),
    str(workspace/'work/toolchain/gclib-pydeps'),env.get('PYTHONPATH','')])

def run(*args):
    p=subprocess.run([sys.executable,*map(str,args)],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:raise ValueError(p.stdout.strip().splitlines()[-1] if p.stdout.strip() else 'conversion failed')
    return p.stdout.strip()

results=[]
for model in sorted(source.glob('*/driver.bmd')):
    name=model.parent.name;out=dest/name;entry={'driver':name}
    try:
        with TemporaryDirectory(prefix='mkdd-driver-') as directory:
            temp=Path(directory);obj=temp/'mesh.obj';material=temp/'materials.json';packed=temp/'mesh.mk3m'
            report=json.loads(run(root/'export-rigid-driver.py',model,obj))
            run(root/'inspect-bmd-materials.py',model,material)
            run(root/'pack-course-mesh.py',obj,material,packed)
            data=packed.read_bytes();out.mkdir(parents=True,exist_ok=True);(out/'mesh.mk3m').write_bytes(data)
            entry.update(status='bind pose converted',triangles=report['triangles'],joints=report['joints'],
                         weighted_draw_matrices=report['weighted_draw_matrices'],
                         mesh_sha256=hashlib.sha256(data).hexdigest())
    except (ValueError,OSError) as exc:entry.update(status='not converted',reason=str(exc))
    results.append(entry);print(name,entry['status'],entry.get('reason',''),flush=True)
(dest/'geometry-manifest.json').write_text(json.dumps({'format':'mkdd-driver-geometry-catalog','schema':1,
    'note':'Baked bind poses with limited material support; hardware appearance not validated.',
    'drivers':results},indent=2)+'\n',encoding='utf-8')
