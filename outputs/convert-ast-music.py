#!/usr/bin/env python3
"""Convert a Double Dash PCM AST to little-endian interleaved SD music."""
import argparse
from array import array
import hashlib
import json
from pathlib import Path
import struct

def convert(source,dest):
    data=source.read_bytes()
    if len(data)<0x60 or data[:4]!=b'STRM':raise ValueError('Expected big-endian AST')
    size,codec,bits,channels,loop,rate,samples,loop_start,loop_end=struct.unpack_from('>I4H4I',data,4)
    if size+0x40!=len(data) or codec!=1 or bits!=16 or channels!=2:
        raise ValueError('Only complete stereo PCM16 AST files are supported')
    if not 8000<=rate<=48000 or not samples or (loop and (loop_start>=loop_end or loop_end>samples)):
        raise ValueError('Invalid AST sample rate or loop range')
    if not loop:loop_start=0;loop_end=samples
    pcm=bytearray();offset=0x40;decoded=0
    while offset<len(data) and decoded<samples:
        if offset+32>len(data) or data[offset:offset+4]!=b'BLCK':raise ValueError('Invalid AST block')
        block=struct.unpack_from('>I',data,offset+4)[0];start=offset+32
        if block==0 or block%2:raise ValueError('Invalid AST block size')
        if start+block*channels>len(data):
            available=len(data)-start
            raise ValueError(f'Truncated AST block: declares {block*channels} bytes, only {available} available; cannot safely reconstruct channels')
        left=array('h');left.frombytes(data[start:start+block]);right=array('h');right.frombytes(data[start+block:start+2*block])
        if struct.pack('=H',1)==b'\x01\x00':left.byteswap();right.byteswap()
        keep=min(len(left),samples-decoded);interleaved=array('h',[0])*(keep*2)
        interleaved[0::2]=left[:keep];interleaved[1::2]=right[:keep]
        if struct.pack('=H',1)!=b'\x01\x00':interleaved.byteswap()
        pcm.extend(interleaved.tobytes());decoded+=keep;offset=start+block*channels
    if decoded!=samples:raise ValueError('AST is shorter than its advertised sample count')
    output=struct.pack('<4s6I',b'MK3S',1,rate,channels,samples,loop_start,loop_end)+pcm
    dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(output)
    return {'source':source.name,'sample_rate':rate,'channels':channels,'samples':samples,
            'loop_start':loop_start,'loop_end':loop_end,'bytes':len(output),'sha256':hashlib.sha256(output).hexdigest()}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('dest',type=Path);a=p.parse_args()
    receipt=convert(a.source,a.dest);a.dest.with_suffix('.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8');print(json.dumps(receipt))
