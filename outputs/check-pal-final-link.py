#!/usr/bin/env python3
"""Attempt a complete ARM link for dependency/size checking only.

This writes an internal ELF under work/, not a launcher, CIA or playable game.
Its entrypoint deliberately returns immediately and must not be distributed.
"""
import os
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parent.parent
out=root/'work/pal-recomp/link-check'
out.mkdir(parents=True,exist_ok=True)
devkit=Path('C:/devkitPro')
gcc=devkit/'devkitARM/bin/arm-none-eabi-gcc.exe'
gpp=devkit/'devkitARM/bin/arm-none-eabi-g++.exe'
size=devkit/'devkitARM/bin/arm-none-eabi-size.exe'
combined=root/'work/pal-recomp/partial-link/mkdd-partial.o'
if not combined.is_file():raise SystemExit('Build the partial ARM link first')
stub=out/'link_check.c';stub.write_text('int main(void) { return 0; }\n',encoding='ascii')
env=os.environ.copy();env['DEVKITPRO']=str(devkit);env['DEVKITARM']=str(devkit/'devkitARM')
flags=['-mcpu=mpcore','-mfloat-abi=hard','-D__3DS__',
       '-I',str(devkit/'libctru/include'),'-I',str(root/'outputs/native/include')]
objects=[]
for source in [stub,root/'outputs/native/source/assets.c']:
    obj=out/(source.stem+'.o')
    subprocess.run([str(gcc),*flags,'-c',str(source),'-o',str(obj)],check=True,env=env)
    objects.append(obj)
elf=out/'internal-link-check.elf'
link=[str(gpp),'-mcpu=mpcore','-mfloat-abi=hard','-specs=3dsx.specs',
      '-Wl,--undefined=g_recomp_funcs',
      *map(str,objects),str(combined),'-Wl,--no-gc-sections',
      '-L'+str(devkit/'libctru/lib'),'-lcitro3d','-lctru','-lm','-o',str(elf)]
p=subprocess.run(link,capture_output=True,text=True,env=env)
(out/'link.log').write_text(p.stdout+p.stderr,encoding='utf-8')
if p.returncode:
    print('Full link failed; see',out/'link.log')
    print((p.stdout+p.stderr)[-4000:])
    raise SystemExit(1)
subprocess.run([str(size),str(elf)],check=True,env=env)
print('Internal dependency/size check only; the ELF does not start the game.')
