"""Cook indexed static meshes with spatial blocks from the local course data."""
import argparse
from pathlib import Path
import math
import struct


def morton(x,z):
    return sum(((x>>b)&1)<<(2*b) | ((z>>b)&1)<<(2*b+1) for b in range(10))


def cook(folder):
    data=(folder/"mesh.mk3m").read_bytes()
    n,v=struct.unpack_from("<II",data,8)
    ranges=list(struct.iter_unpack("<5I",data[16:16+20*n]))
    vertices=[data[i:i+20] for i in range(16+20*n,len(data),20)]
    assert len(vertices)==v and v<65536
    positions=[struct.unpack_from("<3f",b) for b in vertices]
    raster=(folder/"raster.mk3a").read_bytes()
    assert raster[:4]==b"MK3A" and struct.unpack_from("<I",raster,4)[0]==n
    states=list(struct.iter_unpack("<4I",raster[8:]))
    unique={}
    compact=[]
    indices=[]
    blocks=[]
    for ri,(_,_,_,start,count) in enumerate(ranges):
        triangles=[(i,i+1,i+2) for i in range(start,start+count,3)]
        if not (states[ri][1]&1) and len(triangles)>128:
            def center(tri,k):return sum(positions[i][k] for i in tri)/3
            centers=[(center(t,0),center(t,2),t) for t in triangles]
            minx=min(c[0] for c in centers);maxx=max(c[0] for c in centers)
            minz=min(c[1] for c in centers);maxz=max(c[1] for c in centers)
            dx=max(maxx-minx,1);dz=max(maxz-minz,1)
            centers.sort(key=lambda c:morton(int((c[0]-minx)/dx*1023),int((c[1]-minz)/dz*1023)))
            triangles=[t for _,_,t in centers]
            size=128
        else:size=len(triangles)
        for at in range(0,len(triangles),size):
            points=[i for tri in triangles[at:at+size] for i in tri]
            lo=[min(positions[i][k] for i in points) for k in range(3)]
            hi=[max(positions[i][k] for i in points) for k in range(3)]
            assert all(math.isfinite(x) for x in lo+hi)
            blocks.append((ri,len(indices),len(points),*lo,*hi))
            for i in points:
                key=vertices[i]
                if key not in unique:
                    unique[key]=len(compact);compact.append(key)
                indices.append(unique[key])
    assert len(indices)==v
    header=struct.pack("<4s4I",b"MK3I",n,v,len(compact),len(blocks))
    records=b"".join(struct.pack("<3I6f",*b) for b in blocks)
    (folder/"indexed.mk3i").write_bytes(header+records+b"".join(compact)+struct.pack("<"+"H"*v,*indices))
    print(folder.name,v,len(compact),len(blocks),flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("converted",type=Path)
    args=p.parse_args()
    for mesh in sorted(args.converted.glob("*/mesh.mk3m")):
        if (mesh.parent/"raster.mk3a").is_file():cook(mesh.parent)


if __name__=="__main__":main()
