"""Export original raster state for existing native course meshes."""
import argparse
import importlib.util
from pathlib import Path
from io import BytesIO
import struct
import tempfile
from gclib.j3d import BMD

spec=importlib.util.spec_from_file_location("rarc",Path(__file__).with_name("extract-rarc.py"))
rarc=importlib.util.module_from_spec(spec)
spec.loader.exec_module(rarc)


def states(model):
    for material in model.mat3.materials:
        z=material.z_mode
        a=material.alpha_compare
        b=material.blend_mode
        depth=int(z.depth_test)|(z.depth_func.value<<1)|(int(z.depth_write)<<4)
        blend=24
        if b.mode.value==1:
            blend|=1|(b.destination_factor.value<<5)|(b.source_factor.value<<8)
        elif b.mode.value==2:
            blend|=2|(b.logic_op.value<<12)
        elif b.mode.value==3:
            blend|=2048
        alpha=a.ref0|(a.ref1<<8)|(a.comp0.value<<16)|(a.comp1.value<<19)|(a.operation.value<<22)
        yield depth,blend,alpha,0


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("assets",type=Path)
    args=p.parse_args()
    converted=args.assets/"courses/converted"
    for folder in sorted(converted.iterdir()):
        mesh=folder/"mesh.mk3m"
        archive=args.assets/"disc-original/Course"/(folder.name+".arc")
        if not mesh.is_file() or not archive.is_file():continue
        with tempfile.TemporaryDirectory() as tmp:
            temp=Path(tmp)
            files=rarc.extract(archive.read_bytes(),temp,include=lambda path:path.lower().endswith("_course.bmd"))
            if len(files)!=1:raise ValueError(f"{folder.name}: course BMD not unique")
            model=BMD(BytesIO((temp/files[0]["path"]).read_bytes()))
            material=tuple(states(model))
        data=mesh.read_bytes()
        count=struct.unpack_from("<I",data,8)[0]
        records=[]
        for _,index,_,_,_ in struct.iter_unpack("<5I",data[16:16+20*count]):
            records.append(material[index])
        (folder/"raster.mk3a").write_bytes(struct.pack("<4sI",b"MK3A",len(records))+
            b"".join(struct.pack("<4I",*r) for r in records))
        print(folder.name,len(records),flush=True)


if __name__=="__main__":
    main()
