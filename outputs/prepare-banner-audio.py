#!/usr/bin/env python3
"""Prepare stereo PCM16 banner audio shorter than the HOME Menu CWAV limit.

Requires soundfile and numpy. Uses the first 2.95 seconds, with a short fade
at the end, and leaves the source file untouched.
"""
import argparse
from pathlib import Path
import numpy as np
import soundfile as sf

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('input',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
data,rate=sf.read(a.input,dtype='float32',always_2d=True)
if rate<=0 or len(data)==0: raise ValueError('Source audio is empty or has an invalid sample rate')
if data.shape[1]==1: data=np.repeat(data,2,axis=1)
elif data.shape[1]!=2: raise ValueError('Expected mono or stereo input')
count=min(len(data),int(rate*2.95)); data=data[:count].copy()
fade=min(count,int(rate*0.05))
if fade: data[-fade:]*=np.linspace(1.0,0.0,fade,dtype=np.float32)[:,None]
a.output.parent.mkdir(parents=True,exist_ok=True)
sf.write(a.output,data,rate,subtype='PCM_16',format='WAV')
print(f'Prepared stereo PCM16: {count} frames at {rate} Hz ({count/rate:.3f} seconds)')
