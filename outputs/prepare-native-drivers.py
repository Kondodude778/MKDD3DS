"""Build local MKDS packs and exact-match dispatch index from the supplied PAL assets."""
from pathlib import Path
import subprocess
import sys,struct,json,importlib,tempfile,base64
root=Path(__file__).resolve().parent.parent
sys.path.extend(str(root/'work/toolchain'/d) for d in ('gclib-src/gclib-master','gclib-pydeps'))
export=importlib.import_module('export-rigid-driver').export
pack=importlib.import_module('pack-native-driver').pack
def build(assets):
    dest=assets/'characters/native'
    dest.mkdir(exist_ok=True)
    rows={}
    with tempfile.TemporaryDirectory() as tmp:
        skin=Path(tmp)/'mesh.json'
        models=[(f.parent.name,f) for f in sorted((assets/'characters/source/driver').glob('*/driver.bmd'))]
        models+=[('kart_'+f.stem.removesuffix('_k_body'),f) for f in sorted((assets/'karts/source/kart').glob('*/*_k_body.bmd'))]
        for kind,prefix in (('tire_l','wl'),('tire_r','wr'),('shock','sus'),('arm','arm')):
            models.extend((prefix+'_'+f.stem.split('_k_')[0],f) for f in sorted((assets/'karts/source/kart').glob('*/*_k_'+kind+'.bmd')))
        for name,source in models:
            if len(name)>=16 or not name.replace('_','').isalpha() or not name.isascii():
                raise ValueError('Invalid model name: '+name)
            part=name.startswith(('wl_','wr_','arm_','sus_'))
            try:
                export(source,Path(tmp)/'model.obj',skin_output=skin)
            except (ValueError,IndexError,NotImplementedError) as e:
                if not part: raise
                print('GX fallback',name,e)
                continue
            data=json.loads(skin.read_text())
            blob=pack(data)
            if blob[:8]!=struct.pack('<4sI',b'MKDS',3):
                raise ValueError('Missing exact display-list data in '+name)
            folder=('karts/native-bodies/'+name[5:] if name.startswith('kart_') else 'characters/converted/'+name)
            if part:
                from gclib.j3d import BMD
                from io import BytesIO
                folder='karts/native-parts/'+name
                textures=assets/folder/'textures-runtime'
                textures.mkdir(exist_ok=True,parents=True)
                model=BMD(BytesIO(source.read_bytes()))
                for idx,t in enumerate(model.tex1.textures):
                    png=Path(tmp)/'texture.png'
                    t.render().save(png)
                    subprocess.run(['C:/devkitPro/tools/bin/tex3ds.exe','-f','rgba8','-o',str(textures/f'{idx:03}.t3x'),str(png)],check=True)
            for i in range(len(data['packets'])):
                texture=struct.unpack_from('<I',blob,32+24*i)[0]
                if not (assets/folder/'textures-runtime'/f'{texture:03}.t3x').is_file():
                    raise ValueError(f'Missing runtime texture {texture} for {name}')
            (dest/(name+'.mkds')).write_bytes(blob)
            for i,p in enumerate(data['packets']):
                raw=base64.b64decode(p['gx_base64'])
                if len(raw)<8: continue
                key=(len(raw),raw[:4],raw[len(raw)//2:len(raw)//2+4],raw[-4:])
                rows.setdefault((key,name.split('_')[-1] if '_' in name else ''),[]).append((name,i))
            print(name,len(blob),flush=True)
    entries=[struct.pack('<I4s4s4s16sI',*key,v[0][0].encode(),v[0][1]) for (key,_),v in rows.items() if len(v)==1]
    print('unique',len(entries),'ambiguous',len(rows)-len(entries))
    if not 1<=len(entries)<=256 or len(models)>128:
        raise ValueError('Driver catalog does not fit renderer')
    (dest/'drivers.idx').write_bytes(struct.pack('<4sI',b'DRV1',len(entries))+b''.join(entries))
if __name__=='__main__':
    build(Path(sys.argv[1]))
