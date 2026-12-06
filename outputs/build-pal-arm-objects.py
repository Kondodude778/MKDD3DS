#!/usr/bin/env python3
"""Compile translated PAL code into ARM objects; does not link a game."""
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
import subprocess
import sys

root=Path(__file__).resolve().parent.parent
subprocess.run([sys.executable,str(root/'outputs/prepare-3ds-recomp-header.py')],check=True)
generated=root/'work/pal-recomp/generated'
port=root/'outputs/native/recomp'
runtime=root/'work/upstream/gcn-recomp/runtime'
adapted=root/'work/pal-recomp/3ds-include'
dest=root/'work/pal-recomp/arm-objects'
dest.mkdir(parents=True,exist_ok=True)
gcc=Path('C:/devkitPro/devkitARM/bin/arm-none-eabi-gcc.exe')
sources=sorted(generated.glob('recomp_*.c'))
if len(sources)!=91 or not gcc.is_file():raise SystemExit('Missing translator output or devkitARM')
def build(src):
    out=dest/(src.stem+'.o')
    cmd=[str(gcc),'-std=gnu11','-Os','-mcpu=mpcore','-mfloat-abi=hard',
         '-ffunction-sections','-fdata-sections','-fno-strict-aliasing',
         '-include',str(root/'outputs/native/include/gcn_3ds_compat.h'),
         '-I',str(adapted),'-I',str(port),'-I',str(runtime),'-I',str(generated),
         '-c',str(src),'-o',str(out)]
    p=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    return src.name,p.returncode,p.stdout
fail=[]
with ThreadPoolExecutor(max_workers=2) as pool:
    futures=[pool.submit(build,src) for src in sources]
    for index,future in enumerate(as_completed(futures),1):
        name,code,output=future.result()
        if code: fail.append((name,output))
        if index%10==0 or index==len(sources): print(f'ARM objects: {index}/{len(sources)} processed',flush=True)
(dest/'build-errors.log').write_text('\n'.join(name+'\n'+output for name,output in fail),encoding='utf-8')
if fail:raise SystemExit(f'{len(fail)} ARM translation units failed; see build-errors.log')
print(f'Compiled {len(sources)} translated units; game runtime and final link remain unfinished.')
