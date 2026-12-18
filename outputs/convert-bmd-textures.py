#!/usr/bin/env python3
"""Extract BMD TEX1 textures and cook them as individual Citro2D T3X files.

Requires gclib and Pillow in the Python environment, plus devkitPro tex3ds.
The source BMD must be provided locally. This does not convert geometry/materials.
"""
import argparse
import hashlib
import json
import re
import subprocess
from io import BytesIO
from pathlib import Path


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--tex3ds',type=Path,required=True)
    args=parser.parse_args()
    from gclib.j3d import BMD
    model=BMD(BytesIO(args.model.read_bytes()))
    if model.tex1 is None: raise ValueError('Model has no TEX1 chunk')
    args.output.mkdir(parents=True,exist_ok=True)
    receipt=[]
    for index,(name,texture) in enumerate(zip(model.tex1.texture_names,model.tex1.textures,strict=True)):
        safe=re.sub(r'[^A-Za-z0-9_.-]+','_',name).strip('. ')[:80] or 'texture'
        stem=f'{index:03d}-{safe}'
        png=args.output/(stem+'.png'); out=args.output/(stem+'.t3x')
        texture.render().save(png)
        subprocess.run([str(args.tex3ds),'-f','rgba8','-o',str(out),str(png)],check=True)
        receipt.append({'index':index,'name':name,'width':texture.width,'height':texture.height,
                        'source_format':texture.image_format.name,'t3x':out.name,
                        'bytes':out.stat().st_size,'sha256':hashlib.sha256(out.read_bytes()).hexdigest()})
        print(f'{index+1}/{len(model.tex1.textures)} {name}: {texture.width}x{texture.height}',flush=True)
    (args.output/'textures-manifest.json').write_text(json.dumps({'source_model':args.model.name,
        'model_sha256':hashlib.sha256(args.model.read_bytes()).hexdigest(),'textures':receipt},indent=2)+'\n',encoding='utf-8')
    print(f'Converted {len(receipt)} textures; geometry and material conversion still required')

if __name__=='__main__': main()
