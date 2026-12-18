#!/usr/bin/env python3
"""Export indexed J3D BMD/BDL triangles to diagnostic OBJ (positions only).

Requires gclib. Supports a single rigid draw matrix on an unparented root
joint with identity scale and rotation; its translation is applied. Exports
positions and primary texture coordinates, but not materials or animations.
Output is an intermediate and is not a complete game model.
"""
import argparse
import json
import struct
from collections import Counter
from io import BytesIO
from pathlib import Path


def triangles(op, vertices):
    if op==0x90:
        if len(vertices)%3: raise ValueError('Invalid triangle count')
        return [vertices[i:i+3] for i in range(0,len(vertices),3)]
    if op==0x98:
        return [[vertices[i],vertices[i+1],vertices[i+2]] if i%2==0 else
                [vertices[i+1],vertices[i],vertices[i+2]] for i in range(len(vertices)-2)]
    if op==0xA0:
        return [[vertices[0],vertices[i],vertices[i+1]] for i in range(1,len(vertices)-1)]
    if op==0x80:
        if len(vertices)%4: raise ValueError('Invalid quad count')
        return [triangle for i in range(0,len(vertices),4) for triangle in
                ([vertices[i],vertices[i+1],vertices[i+2]],[vertices[i],vertices[i+2],vertices[i+3]])]
    raise ValueError(f'Unsupported GX primitive {op:#x}')


def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('model',type=Path);ap.add_argument('output',type=Path);args=ap.parse_args()
    from gclib.j3d import BMD
    from gclib.gx_enums import Attr
    b=args.model.read_bytes(); model=BMD(BytesIO(b)); positions=model.vtx1.attributes[Attr.Position]
    texcoords=model.vtx1.attributes.get(Attr.Tex0, [])
    if not model.jnt1.joints:
        raise ValueError('Model has no joints')
    joint = model.jnt1.joints[0]
    if (joint.scale.x, joint.scale.y, joint.scale.z) != (1.0, 1.0, 1.0) or \
       (joint.rotation.x, joint.rotation.y, joint.rotation.z) != (0, 0, 0):
        raise ValueError('Root joint scale or rotation is unsupported')
    from gclib.j3d_chunks.inf1 import INF1NodeType
    joint_nodes = [(i, n) for i, n in enumerate(model.inf1.flat_hierarchy)
                   if n.type == INF1NodeType.JOINT and n.index == 0]
    if len(joint_nodes) != 1 or any(joint_nodes[0][0] in n.child_indexes
                                    for n in model.inf1.flat_hierarchy if n.type == INF1NodeType.JOINT):
        raise ValueError('Draw joint must be an unparented root')
    translation = (joint.translation.x, joint.translation.y, joint.translation.z)
    draw = model.drw1.data.getvalue()
    draw_count = struct.unpack_from('>H', draw, 8)[0]
    flags_offset, joints_offset = struct.unpack_from('>II', draw, 0x0c)
    if draw_count != 1 or flags_offset >= len(draw) or joints_offset + 2 > len(draw) or \
       draw[flags_offset] != 0 or struct.unpack_from('>H', draw, joints_offset)[0] != 0:
        raise ValueError('Only one rigid draw matrix referencing joint 0 is supported')
    off=0x20
    for _ in range(int.from_bytes(b[12:16],'big')):
        size=int.from_bytes(b[off+4:off+8],'big')
        if b[off:off+4]==b'SHP1': break
        off+=size
    else: raise ValueError('Missing SHP1')
    end=off+size
    def rd(fmt,at):
        if at<off or at+struct.calcsize(fmt)>end: raise ValueError('SHP1 range outside chunk')
        return struct.unpack_from(fmt,b,at)
    shape_base,_,_,attr_base,matrix_table,primitive_base,matrix_data,packet_base=rd('>8I',off+12)
    result=[]; counts=Counter(); skipped=0
    for shape_index in range(model.shp1.shape_count):
        mt,_,packet_count,attr_offset,matrix_index,packet_index,_=rd('>BB5H',off+shape_base+shape_index*40)
        if mt!=0: raise ValueError(f'Shape {shape_index}: matrix mode {mt} unsupported')
        attrs=[]
        for i in range(32):
            attr,mode=rd('>II',off+attr_base+attr_offset+i*8)
            if attr==0xff: break
            if mode not in (2,3): raise ValueError(f'Unsupported attribute mode {mode}')
            attrs.append((attr,mode))
        else: raise ValueError('Unterminated attribute list')
        if sum(attr==9 for attr,_ in attrs)!=1: raise ValueError('Expected one position attribute')
        stride=sum(1 if mode==2 else 2 for _,mode in attrs)
        for j in range(packet_count):
            _, matrix_count, first_matrix = rd('>HHI', off+matrix_data+(matrix_index+j)*8)
            if matrix_count != 1 or rd('>H', off+matrix_table+first_matrix*2)[0] != 0:
                raise ValueError('Packet uses an unsupported draw matrix')
            packet_size,packet_offset=rd('>II',off+packet_base+(packet_index+j)*8)
            cursor=off+primitive_base+packet_offset; packet_end=cursor+packet_size
            if packet_end>end: raise ValueError('Packet exceeds SHP1')
            while cursor<packet_end:
                opcode=b[cursor];cursor+=1
                if opcode==0:
                    if any(b[cursor:packet_end]): raise ValueError('Unexpected data after packet padding')
                    break
                if cursor+2>packet_end: raise ValueError('Truncated primitive')
                count=int.from_bytes(b[cursor:cursor+2],'big');cursor+=2
                if cursor+count*stride>packet_end: raise ValueError('Truncated primitive vertices')
                verts=[]
                for _ in range(count):
                    pos=None; uv=None
                    for attr,mode in attrs:
                        n=1 if mode==2 else 2
                        value=int.from_bytes(b[cursor:cursor+n],'big');cursor+=n
                        if attr==9:pos=value
                        if attr==13:uv=value
                    if pos>=len(positions):raise ValueError('Position index out of range')
                    if uv is not None and uv>=len(texcoords):raise ValueError('Texture coordinate index out of range')
                    verts.append((pos,uv))
                op=opcode&0xf8;counts[f'{op:#04x}']+=1
                for tri in triangles(op,verts):
                    if len({vertex[0] for vertex in tri})<3: skipped+=1;continue
                    result.append((shape_index,tri))
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with args.output.open('w',encoding='utf-8',newline='\n') as f:
        f.write('# Diagnostic geometry; identity joint verified; materials not applied\n')
        for pos in positions:f.write('v '+' '.join(str(x+t) for x,t in zip(pos,translation))+'\n')
        for uv in texcoords:f.write('vt '+' '.join(str(x) for x in uv[:2])+'\n')
        group=None
        for shape,tri in result:
            if shape!=group:group=shape;f.write(f'g shape_{shape}\n')
            f.write('f '+' '.join(f'{pos+1}/{uv+1}' if uv is not None else str(pos+1) for pos,uv in tri)+'\n')
    report={'vertices':len(positions),'triangles':len(result),'degenerate_triangles_skipped':skipped,
            'primitive_counts':dict(counts),'joint_transform':'single rigid root joint; translation applied',
            'root_translation':translation,
            'texture_coordinates':len(texcoords),
            'limitations':'materials, colors, additional texture coordinates and animations not exported'}
    args.output.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(report))

if __name__=='__main__':main()
