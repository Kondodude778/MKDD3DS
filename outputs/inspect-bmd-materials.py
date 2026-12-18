#!/usr/bin/env python3
"""Extract J3D shape-to-material and material-to-texture bindings as JSON.

Requires gclib. This is metadata for a future renderer; GX TEV stages and
texture transforms are not translated by this tool.
"""
import argparse
import hashlib
import json
from io import BytesIO
from pathlib import Path


def analyze(model):
    from gclib.j3d_chunks.inf1 import INF1NodeType
    nodes=model.inf1.flat_hierarchy
    bindings=[]
    visited=set()
    def walk(index, material):
        if index in visited: raise ValueError('Repeated hierarchy node')
        if index < 0 or index >= len(nodes): raise ValueError('Hierarchy node out of range')
        visited.add(index)
        node=nodes[index]
        if node.type==INF1NodeType.MATERIAL:
            if node.index>=len(model.mat3.materials): raise ValueError('Material index out of range')
            material=node.index
        elif node.type==INF1NodeType.SHAPE:
            if node.index>=model.shp1.shape_count: raise ValueError('Shape index out of range')
            if material is None: raise ValueError('Shape has no material context')
            bindings.append({'shape':node.index,'material':material})
        for child in node.child_indexes: walk(child,material)
    # All top-level drawable nodes are identified from the hierarchy structure.
    children={i for node in nodes for i in node.child_indexes}
    for i,node in enumerate(nodes):
        if i not in children and node.type in (INF1NodeType.JOINT,INF1NodeType.MATERIAL,INF1NodeType.SHAPE): walk(i,None)
    materials=[]
    for i,mat in enumerate(model.mat3.materials):
        slots=[]
        for slot,index in enumerate(mat.textures):
            if index is None: continue
            if index < 0 or index>=len(model.tex1.texture_names): raise ValueError(f'Material {i}: texture index out of range')
            slots.append({'slot':slot,'texture_index':index,'texture_name':model.tex1.texture_names[index]})
        materials.append({'index':i,'name':model.mat3.mat_names[i],'texture_slots':slots,
                          'tev_stage_count':mat.num_tev_stages,'texture_generator_count':mat.num_tex_gens})
    return {'format':'mkdd-j3d-material-bindings','schema':1,'shape_bindings':bindings,'materials':materials,
            'note':'Original slot references only; TEV, alpha, blending, UV transforms, and animation are not implemented.'}


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('model',type=Path);p.add_argument('output',type=Path);args=p.parse_args()
    from gclib.j3d import BMD
    data=args.model.read_bytes();result=analyze(BMD(BytesIO(data)));result['source_sha256']=hashlib.sha256(data).hexdigest()
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(f"Found {len(result['shape_bindings'])} shape bindings and {len(result['materials'])} materials")

if __name__=='__main__':main()
