#!/usr/bin/env python3
"""Syntax-check locally translated PAL game code with devkitARM.

This is not a link test, runtime test, or proof that the game runs on 3DS.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys

root=Path(__file__).resolve().parent.parent
generated=root/'work/pal-recomp/generated';runtime=root/'work/upstream/gcn-recomp/runtime'
adapted=root/'work/pal-recomp/3ds-include'; port=root/'outputs/native/recomp'
subprocess.run([sys.executable,str(root/'outputs/prepare-3ds-recomp-header.py')],check=True)
gcc=Path('C:/devkitPro/devkitARM/bin/arm-none-eabi-gcc.exe')
files=sorted(generated.glob('recomp_*.c'))
if not gcc.is_file() or not files:raise SystemExit('Missing devkitARM or generated PAL sources')
def check(source):
    cmd=[str(gcc),'-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard',
         '-include',str(root/'outputs/native/include/gcn_3ds_compat.h'),
         '-I',str(adapted),'-I',str(port),'-I',str(runtime),'-I',str(generated),'-fsyntax-only',str(source)]
    result=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    return source.name,result.returncode,result.stdout
with ThreadPoolExecutor(max_workers=2) as pool:results=list(pool.map(check,files))
failures=[r for r in results if r[1]]
log=root/'work/pal-recomp/arm-syntax.log'
log.write_text('\n'.join(f'{name}:\n{output}' for name,_,output in failures),encoding='utf-8')
print(f'ARM syntax checks: {len(results)-len(failures)}/{len(results)} passed')
for name,_,output in failures[:5]:print(name,output[-1200:])
if failures:sys.exit(1)
