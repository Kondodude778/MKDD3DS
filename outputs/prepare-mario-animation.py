#!/usr/bin/env python3
"""Bake Mario's original driving BCA into a diagnostic vertex animation."""
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parent;workspace=root.parent
for path in (workspace/'work/toolchain/gclib-src/gclib-master',workspace/'work/toolchain/gclib-pydeps'):
    sys.path.insert(0,str(path))
def load(name,path):
    spec=importlib.util.spec_from_file_location(name,root/path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module
exporter=load('rigid_exporter','export-rigid-driver.py');bindings=load('material_bindings','inspect-bmd-materials.py');packer=load('mesh_packer','pack-course-mesh.py')
from gclib.j3d import BMD
from io import BytesIO
assets=root/'sd-card/3ds/mkdd/assets'
model=assets/'characters/source/driver/mario/driver.bmd'
anim=assets/'animations/source/driveranm/cmn_hige/a_drive_a.bca'
dest=assets/'characters/converted/mario'
duration,tracks=exporter.read_animation(anim)
materials=bindings.analyze(BMD(BytesIO(model.read_bytes())))
frames=[];reference=None
with TemporaryDirectory(prefix='mkdd-animation-') as d:
    obj=Path(d)/'frame.obj'
    for frame in range(duration):
        exporter.export(model,obj,tracks,frame)
        mesh=packer.pack(obj.read_text(encoding='utf-8'),materials)
        magic,version,ranges,vertices=struct.unpack_from('<4sIII',mesh)
        header=mesh[:16+20*ranges]
        if reference is None:reference=(magic,version,ranges,vertices,header)
        elif (magic,version,ranges,vertices,header)!=reference:raise ValueError('Animation frames have different mesh topology')
        frames.append(mesh[len(header):]);print(f'Baked frame {frame+1}/{duration}',flush=True)
data=struct.pack('<4sIII',b'MK3A',1,duration,reference[3])+b''.join(frames)
dest.mkdir(parents=True,exist_ok=True);(dest/'drive-a.mk3a').write_bytes(data)
(dest/'drive-a-manifest.json').write_text(json.dumps({'source_model':model.name,'source_animation':'cmn_hige/a_drive_a.bca',
    'frames':duration,'vertices':reference[3],'sha256':hashlib.sha256(data).hexdigest(),
    'note':'Experimental baked rigid animation. Playback rate is provisional and hardware unverified.'},indent=2)+'\n',encoding='utf-8')
