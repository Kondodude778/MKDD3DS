"""Cook local course sky domes separately so their camera origin can follow the race camera."""
from pathlib import Path
import os, sys, runpy, subprocess, tempfile, concurrent.futures,struct
root=Path(__file__).resolve().parent
assets=root/'sd-card/3ds/mkdd/assets'
rarc=runpy.run_path(str(root/'extract-rarc.py'))['extract']
env=dict(os.environ)
env['PYTHONPATH']=os.pathsep.join(str(root.parent/'work/toolchain'/p) for p in ('gclib-src/gclib-master','gclib-pydeps'))
def convert(folder):
 arc=assets/'disc-original/Course'/(folder.name+'.arc')
 def run(script,*args):
  r=subprocess.run([sys.executable,root/script,*args],env=env,capture_output=True,text=True)
  if r.returncode:raise ValueError((r.stderr+r.stdout)[-195:])
 try:
  with tempfile.TemporaryDirectory() as t:
   temp=Path(t)
   f=rarc(arc.read_bytes(),temp,include=lambda p:p.lower().endswith('_sky.bmd'))
   if not f and folder.name in ('Diddy','Donkey','Peach','Rainbow'):
    print('Embedded',folder.name,flush=True);return True
   if len(f)!=1:raise ValueError('missing sky model')
   bmd=temp/f[0]['path']
   run('export-bmd-geometry.py',bmd,temp/'sky.obj')
   run('inspect-bmd-materials.py',bmd,temp/'sky.json')
   run('pack-course-mesh.py',temp/'sky.obj',temp/'sky.json',temp/'sky.mk3m')
   run('convert-bmd-textures.py',bmd,temp/'tex','--tex3ds','C:/devkitPro/tools/bin/tex3ds.exe')
   run('prepare-course-textures.py',temp/'tex',folder/'sky-runtime')
   mesh=(temp/'sky.mk3m').read_bytes()
   (folder/'sky.mk3m').write_bytes(mesh)
   print(folder.name,len(mesh),flush=True)
 except Exception as e:print('ERROR',folder.name,e,flush=True);return False
 return True
if __name__=='__main__':
 with concurrent.futures.ThreadPoolExecutor(3) as pool:
  results=list(pool.map(convert,[f.parent for f in (assets/'courses/converted').glob('*/route.mk3r') if f.parent.name not in ('Luigi2','Award')]))
 if not all(results):sys.exit(1)
