#!/usr/bin/env python3
"""Convert original driver textures while recording skeletal requirements."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
from io import BytesIO

root = Path(__file__).resolve().parent
workspace = root.parent
for path in (workspace/'work/toolchain/gclib-src/gclib-master', workspace/'work/toolchain/gclib-pydeps'):
    sys.path.insert(0, str(path))
from gclib.j3d import BMD

env = os.environ.copy()
env['PYTHONPATH'] = os.pathsep.join([str(workspace/'work/toolchain/gclib-src/gclib-master'),
                                    str(workspace/'work/toolchain/gclib-pydeps'), env.get('PYTHONPATH','')])
assets=root/'sd-card/3ds/mkdd/assets'
source=assets/'characters/source/driver'
dest=assets/'characters/converted'
dest.mkdir(parents=True,exist_ok=True)
results=[]
for model in sorted(source.glob('*/driver.bmd')):
    name=model.parent.name
    entry={'driver':name}
    try:
        bmd=BMD(BytesIO(model.read_bytes()))
        data=bmd.drw1.data.getvalue()
        count=struct.unpack_from('>H',data,8)[0]
        flags=struct.unpack_from('>I',data,12)[0]
        if flags+count>len(data): raise ValueError('Draw matrix flags exceed DRW1')
        entry.update(joints=len(bmd.jnt1.joints),draw_matrices=count,
                     weighted_matrices=sum(1 for x in data[flags:flags+count] if x))
        out=dest/name
        run=subprocess.run([sys.executable,str(root/'convert-bmd-textures.py'),str(model),str(out/'textures'),
                            '--tex3ds','C:/devkitPro/tools/bin/tex3ds.exe'],
                           env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        if run.returncode:
            raise ValueError(run.stdout.strip().splitlines()[-1] if run.stdout.strip() else 'texture conversion failed')
        run=subprocess.run([sys.executable,str(root/'prepare-course-textures.py'),str(out/'textures'),str(out/'textures-runtime')],
                           env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        if run.returncode:
            raise ValueError(run.stdout.strip().splitlines()[-1] if run.stdout.strip() else 'texture preparation failed')
        entry.update(status='textures converted',textures=len(json.loads((out/'textures/textures-manifest.json').read_text())['textures']))
    except Exception as exc:
        entry.update(status='not converted',reason=str(exc))
    results.append(entry)
    print(name,entry['status'],entry.get('reason',''),flush=True)
(dest/'manifest.json').write_text(json.dumps({'format':'mkdd-driver-catalog','schema':1,
    'note':'Textures only; geometry, skeletons, animation and gameplay are not implemented.',
    'drivers':results},indent=2)+'\n',encoding='utf-8')
