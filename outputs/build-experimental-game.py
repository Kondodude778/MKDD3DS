#!/usr/bin/env python3
"""Build a direct, experimental 3DSX. Does not build a CIA or prove boot."""
import os
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parent.parent
out=root/'work/pal-recomp/experimental-game'
out.mkdir(parents=True,exist_ok=True)
devkit=Path('C:/devkitPro')
gcc=devkit/'devkitARM/bin/arm-none-eabi-gcc.exe'
gpp=devkit/'devkitARM/bin/arm-none-eabi-g++.exe'
converter=devkit/'tools/bin/3dsxtool.exe'
combined=root/'work/pal-recomp/partial-link/mkdd-partial.o'
if not combined.is_file(): raise SystemExit('Run outputs/link-pal-runtime.py first')
env=os.environ.copy();env['DEVKITPRO']=str(devkit);env['DEVKITARM']=str(devkit/'devkitARM')
flags=['-mcpu=mpcore','-mfloat-abi=hard','-D__3DS__','-I'+str(devkit/'libctru/include'),
       '-I'+str(root/'outputs/native/include'),'-I'+str(root/'outputs/native/recomp')]
objects=[]
for source in [root/'outputs/native/recomp/gcn_game_entry_3ds.c',root/'outputs/native/recomp/gcn_abort_3ds.c',root/'outputs/native/source/assets.c']:
    obj=out/(source.stem+'.o');subprocess.run([str(gcc),*flags,'-c',str(source),'-o',str(obj)],check=True,env=env);objects.append(obj)
elf=out/'mkdd-experimental.elf';game=out/'mkdd-experimental.3dsx'
subprocess.run([str(gpp),'-mcpu=mpcore','-mfloat-abi=hard','-specs=3dsx.specs','-Wl,--undefined=g_recomp_funcs','-Wl,--wrap=abort','-Wl,--wrap=__system_allocateHeaps',
    *map(str,objects),str(combined),'-Wl,--no-gc-sections','-Wl,--wrap=GX_BindQueue','-L'+str(devkit/'libctru/lib'),'-lcitro3d','-lctru','-lm','-o',str(elf)],check=True,env=env)
icon=root/'outputs/art/icon-companion.smdh'
converter_args=[str(converter),str(elf),str(game)]
if icon.is_file():
    converter_args.append('--smdh='+str(icon))
subprocess.run(converter_args,check=True,env=env)
print('Experimental direct 3DSX:',game)
print('Not a CIA; original game boot, graphics, audio and hardware stability are unverified.')
