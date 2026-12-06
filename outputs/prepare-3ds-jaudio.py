#!/usr/bin/env python3
"""Stage the pinned JAudio source against the 3DS checked-memory header.

This is an integration experiment, not a functional DSP or an audio build.
"""
from pathlib import Path
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parent.parent
source = root / 'work/upstream/gcn-recomp/runtime'
dest = root / 'work/pal-recomp/jaudio-3ds'
subprocess.run([sys.executable, str(root/'outputs/prepare-3ds-recomp-header.py')], check=True)
(dest/'hw').mkdir(parents=True, exist_ok=True)
for name in ('runtime.h', 'compat.h'):
    shutil.copyfile(source/name, dest/name)
shutil.copyfile(root/'work/pal-recomp/3ds-include/recomp.h',dest/'recomp.h')
for name in ('jaudio.cpp','jaudio.h','dsp_hle.h'):
    shutil.copyfile(source/'hw'/name,dest/'hw'/name)
print('Staged JAudio against checked GameCube memory access')
