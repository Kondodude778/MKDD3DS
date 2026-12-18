#!/usr/bin/env python3
"""Bake available original driving clips for supported driver models."""
import hashlib
import importlib.util
from io import BytesIO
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
assets=root/'sd-card/3ds/mkdd/assets'
# The shared animation groups follow DriverLoader::mscpaDriverFolderName2.
groups={'babymario':'cmn_baby','babyluigi':'cmn_baby','patapata':'cmn_zako','nokonoko':'cmn_zako',
        'peach':'cmn_hime','daisy':'cmn_hime','mario':'cmn_hige','luigi':'cmn_hige',
        'wario':'cmn_waru','waluigi':'cmn_waru','yoshi':'cmn_liz','catherine':'cmn_liz',
        'dk':'cmn_dk','dkjr':'cmn_dk','koopa':'cmn_koopa','koopajr':'cmn_koopa',
        'kinopio':'cmn_baby','kinopico':'cmn_baby','kingteresa':'cmn_hige','bosspakkun':'cmn_waru'}
results=[]
for name,group in groups.items():
    entry={'driver':name};model=assets/'characters/source/driver'/name/'driver.bmd';dest=assets/'characters/converted'/name
    try:
        base=dest/'mesh.mk3m'
        if not base.is_file():raise ValueError('No supported mesh')
        # As in the game, a driver-specific clip overrides its shared clip.
        anim_dir=assets/'animations/source/driveranm'
        specific=anim_dir/name/'a_drive_a.bca';shared=anim_dir/group/'a_drive_a.bca'
        anim=specific if specific.is_file() else shared
        if not anim.is_file():raise ValueError(f'No driver-specific or shared clip ({group})')
        duration,tracks=exporter.read_animation(anim)
        materials=bindings.analyze(BMD(BytesIO(model.read_bytes())))
        base_data=base.read_bytes();magic,version,ranges,vertices=struct.unpack_from('<4sIII',base_data)
        expected=base_data[:16+20*ranges]
        if magic!=b'MK3M' or version!=1:raise ValueError('Unexpected base mesh')
        if duration*vertices*20>16*1024*1024:raise ValueError('Animation exceeds loader memory limit')
        frames=[]
        with TemporaryDirectory(prefix='mkdd-animation-') as d:
            obj=Path(d)/'frame.obj'
            for frame in range(duration):
                exporter.export(model,obj,tracks,frame)
                mesh=packer.pack(obj.read_text(encoding='utf-8'),materials)
                if mesh[:len(expected)]!=expected:raise ValueError('Frame topology differs from base mesh')
                frames.append(mesh[len(expected):])
        data=struct.pack('<4sIII',b'MK3A',1,duration,vertices)+b''.join(frames)
        out=dest/'drive-a.mk3a';out.write_bytes(data)
        entry.update(status='converted',source_animation=f'{anim.parent.name}/{anim.name}',frames=duration,
                     vertices=vertices,bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
    except (ValueError,OSError,struct.error) as exc:entry.update(status='not converted',reason=str(exc))
    results.append(entry);print(name,entry['status'],entry.get('reason',''),flush=True)
(assets/'characters/converted/driving-animation-manifest.json').write_text(json.dumps({
    'format':'mkdd-driving-animation-catalog','schema':1,
    'note':'Experimental baked animations; actual clip rate and hardware performance not verified.',
    'drivers':results},indent=2)+'\n',encoding='utf-8')
