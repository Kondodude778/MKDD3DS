#!/usr/bin/env python3
"""Extract the verified PAL executable to the user's local SD data tree."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile

EXPECTED_ID=b'GM4P01'
EXPECTED_SHA1='f3bf225dd81cd9eb094fa9f8415f95f6bbcb9d10'

def extract(image,dest):
    with image.open('rb') as f:
        f.seek(0,os.SEEK_END);image_size=f.tell();f.seek(0);header=f.read(0x440)
        if len(header)!=0x440 or header[:6]!=EXPECTED_ID:raise ValueError('Expected the GM4P01 PAL disc')
        dol_offset=struct.unpack_from('>I',header,0x420)[0]
        if dol_offset<0x440 or dol_offset+0x100>image_size:raise ValueError('Invalid DOL offset')
        f.seek(dol_offset);dol_header=f.read(0x100)
        offsets=struct.unpack_from('>18I',dol_header,0);sizes=struct.unpack_from('>18I',dol_header,0x90)
        end=0x100
        for off,size in zip(offsets,sizes):
            if not size:continue
            if off<0x100 or off+size>image_size-dol_offset:raise ValueError('Invalid DOL section')
            end=max(end,off+size)
        if end>32*1024*1024:raise ValueError('DOL is unexpectedly large')
        f.seek(dol_offset);data=f.read(end)
    if len(data)!=end or hashlib.sha1(data).hexdigest()!=EXPECTED_SHA1:
        raise ValueError('PAL executable SHA-1 mismatch')
    dest.parent.mkdir(parents=True,exist_ok=True)
    fd,temp=tempfile.mkstemp(prefix='.mkdd-dol-',dir=dest.parent)
    try:
        with os.fdopen(fd,'wb') as f:f.write(data)
        os.replace(temp,dest)
    except BaseException:
        try:os.unlink(temp)
        except FileNotFoundError:pass
        raise
    return {'disc_id':'GM4P01','sha1':EXPECTED_SHA1,'sha256':hashlib.sha256(data).hexdigest(),
            'bytes':len(data),'source_image':image.name}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('image',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    receipt=extract(a.image,a.output)
    a.output.with_suffix('.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print(f"Verified {receipt['disc_id']} executable: {receipt['bytes']} bytes, SHA-1 {receipt['sha1']}")
