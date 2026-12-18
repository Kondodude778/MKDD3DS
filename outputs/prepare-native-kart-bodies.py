#!/usr/bin/env python3
"""Convert user-supplied kart body assets for the experimental 3DS renderer.

The result remains external game data; it is not included in the CIA. This
only converts rigid body meshes and their first-texture materials. Wheels,
effects, animation and full GameCube material fidelity are separate work.
"""
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parent
workspace=root.parent
assets=root/'sd-card/3ds/mkdd/assets'
source=assets/'karts/source/kart'
target=assets/'karts/native-bodies'
env=os.environ.copy()
env['PYTHONPATH']=os.pathsep.join((str(workspace/'work/toolchain/gclib-src/gclib-master'),
                                 str(workspace/'work/toolchain/gclib-pydeps'),env.get('PYTHONPATH','')))
tex3ds=Path('C:/devkitPro/tools/bin/tex3ds.exe')

def run(*args):
    p=subprocess.run([sys.executable,*map(str,args)],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    if p.returncode:
        raise ValueError(p.stdout.strip().splitlines()[-1] if p.stdout.strip() else 'conversion failed')

if not source.is_dir() or not tex3ds.is_file():
    raise SystemExit('Missing extracted kart sources or tex3ds')
target.mkdir(parents=True,exist_ok=True)
results=[]
for model in sorted(source.glob('*/*_k_body.bmd')):
    name=model.stem.removesuffix('_k_body');out=target/name
    result={'kart':name}
    try:
        with TemporaryDirectory(prefix='mkdd-native-body-') as d:
            tmp=Path(d);obj=tmp/'body.obj';materials=tmp/'materials.json'
            out.mkdir(parents=True,exist_ok=True)
            run(root/'export-bmd-geometry.py',model,obj)
            run(root/'inspect-bmd-materials.py',model,materials)
            run(root/'pack-course-mesh.py',obj,materials,out/'body.mk3m')
            run(root/'convert-bmd-textures.py',model,out/'textures','--tex3ds',tex3ds)
            run(root/'prepare-course-textures.py',out/'textures',out/'textures-runtime')
        result['status']='converted; appearance and gameplay unverified'
    except (ValueError,OSError) as e:
        result.update(status='failed',reason=str(e))
    results.append(result)
    print(name,result['status'],result.get('reason',''),flush=True)
(target/'manifest.json').write_text(json.dumps({'format':'mkdd-native-kart-bodies',
    'note':'Original extracted game assets; rigid body geometry only.', 'karts':results},indent=2)+'\n',encoding='utf-8')
if any(x['status']=='failed' for x in results): raise SystemExit('Some kart body conversions failed')
