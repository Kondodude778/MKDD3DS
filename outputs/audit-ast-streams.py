#!/usr/bin/env python3
"""Validate the original PAL disc's AST stream structure without converting it."""
import json
import struct
from collections import Counter
from pathlib import Path

root=Path(__file__).resolve().parent
assets=root/'sd-card/3ds/mkdd/assets/disc-original/AudioRes/Stream'
files=sorted(assets.glob('*.ast'))
if len(files)!=38: raise ValueError(f'Expected 38 extracted streams, found {len(files)}')
report=[]
for path in files:
    with path.open('rb') as f:
        header=f.read(64)
        if len(header)!=64 or header[:4]!=b'STRM': raise ValueError(f'Bad AST header: {path.name}')
        size,codec,bits,channels,loop,rate,samples,start,end=struct.unpack_from('>I4H4I',header,4)
        if size+64!=path.stat().st_size or (codec,bits,channels,rate)!=(1,16,2,32000):
            raise ValueError(f'Unsupported AST format: {path.name}')
        if not samples or (loop and not 0<=start<end<=samples): raise ValueError(f'Bad AST loop: {path.name}')
        frames=blocks=0
        warnings=[]
        short_final=False
        while f.tell()<path.stat().st_size:
            block=f.read(32)
            if len(block)!=32 or block[:4]!=b'BLCK': raise ValueError(f'Bad AST block header: {path.name}')
            n=struct.unpack_from('>I',block,4)[0]
            if not n or n%2: raise ValueError(f'Bad AST block length: {path.name}')
            if f.tell()+n*channels>path.stat().st_size:
                remaining=path.stat().st_size-f.tell()
                # Several PAL streams have a shortened final block. Record it
                # without assuming whether channels use compact or padded layout.
                short_final=True
                warnings.append(f'final block declares {n*channels} bytes; {remaining} available; layout needs verification')
                break
            f.seek(n*channels,1); frames+=n//2;blocks+=1
        if frames<samples: warnings.append(f'complete blocks cover {frames} of {samples} frames')
        report.append({'name':path.name,'rate':rate,'samples':samples,'loop':bool(loop),
                       'loop_start':start if loop else 0,'loop_end':end if loop else samples,
                       'blocks':blocks,'bytes':path.stat().st_size,'short_final':short_final,'warnings':warnings})
out=root/'sd-card/3ds/mkdd/assets/disc-original/ast-audit.json'
out.write_text(json.dumps({'format':'mkdd-ast-audit','schema':1,'streams':report},indent=2)+'\n',encoding='utf-8')
print(f'Inspected {len(report)} stereo PCM16 AST streams; rates={dict(Counter(x["rate"] for x in report))}, looped={sum(x["loop"] for x in report)}, final-block warnings={sum(bool(x["warnings"]) for x in report)}')
