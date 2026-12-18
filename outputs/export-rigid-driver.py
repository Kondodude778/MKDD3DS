#!/usr/bin/env python3
"""Export a J3D driver's bind pose or a baked animation frame."""
import argparse
from collections import Counter
from io import BytesIO
import json
import math
from pathlib import Path
import struct
import hashlib
import base64

from gclib.j3d import BMD, BCA
from gclib.gx_enums import Attr
from gclib.j3d_chunks.inf1 import INF1NodeType, INF1MatrixScalingRule
from importlib.util import spec_from_file_location, module_from_spec

spec=spec_from_file_location('geometry',Path(__file__).with_name('export-bmd-geometry.py'))
geometry=module_from_spec(spec); spec.loader.exec_module(geometry)

def multiply(a,b):
    return [[sum(a[i][k]*b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]

def local_matrix(j, animated=None):
    if animated is None:
        scale=(j.scale.x,j.scale.y,j.scale.z); t=(j.translation.x,j.translation.y,j.translation.z)
        angles=tuple(v*math.pi/32768.0 for v in (j.rotation.x,j.rotation.y,j.rotation.z))
    else:
        scale,angles,t=animated
    x,y,z=angles
    cx,sx=math.cos(x),math.sin(x);cy,sy=math.cos(y),math.sin(y);cz,sz=math.cos(z),math.sin(z)
    rot=((cz*cy,cz*sy*sx-sz*cx,cz*sy*cx+sz*sx),
         (sz*cy,sz*sy*sx+cz*cx,sz*sy*cx-cz*sx),(-sy,cy*sx,cy*cx))
    return [[*(rot[i][k]*scale[k] for k in range(3)),t[i]] for i in range(3)]+[[0,0,0,1]]

def read_animation(path):
    anim=BCA(BytesIO(path.read_bytes())).anf1
    raw=anim.data.getvalue()
    if anim.duration<1 or anim.anims_count<1:raise ValueError('Empty BCA animation')
    tables=[]
    for off,count,fmt,width in ((anim.scale_table_offset,anim.scale_table_count,'f',4),
                                (anim.rotation_table_offset,anim.rotation_table_count,'h',2),
                                (anim.translation_table_offset,anim.translation_table_count,'f',4)):
        if off+count*width>len(raw):raise ValueError('Animation value table exceeds ANF1')
        tables.append(struct.unpack_from('>'+str(count)+fmt,raw,off))
    if anim.anims_offset+anim.anims_count*36>len(raw):raise ValueError('Animation track table exceeds ANF1')
    tracks=[]
    for joint in range(anim.anims_count):
        pairs=struct.unpack_from('>18H',raw,anim.anims_offset+joint*36)
        row=[]
        for track in range(9):
            n,start=pairs[2*track:2*track+2]; table=tables[track%3]
            if not n or start+n>len(table):raise ValueError('Invalid animation track')
            values=table[start:start+n]
            if not all(math.isfinite(x) for x in values):raise ValueError('Non-finite animation value')
            row.append(values)
        tracks.append(row)
    return anim.duration, tracks

def export(source,output,animation=None,frame=0,skin_output=None):
    data=source.read_bytes(); model=BMD(BytesIO(data))
    joints=model.jnt1.joints; nodes=model.inf1.flat_hierarchy; matrices={}
    identity=[[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]
    children={i for n in nodes for i in n.child_indexes}
    if animation is not None and len(animation)!=len(joints):raise ValueError('Animation/model joint count mismatch')
    def walk(index,parent,parent_scale):
        node=nodes[index]
        if node.type==INF1NodeType.JOINT:
            if node.index>=len(joints) or node.index in matrices:raise ValueError('Invalid joint hierarchy')
            animated=None
            if animation is not None:
                tracks=animation[node.index]
                values=[track[min(frame,len(track)-1)] for track in tracks]
                animated=([values[i] for i in (0,3,6)],
                          [values[i]*math.pi/32767.0 for i in (1,4,7)],
                          [values[i] for i in (2,5,8)])
            joint=joints[node.index];local=local_matrix(joint,animated)
            if model.inf1.matrix_scaling_rule==INF1MatrixScalingRule.MAYA and bool(joint.no_inherit_scale):
                if any(abs(v)<1e-8 for v in parent_scale):raise ValueError('Cannot compensate zero parent scale')
                for row in range(3):
                    for col in range(3):local[row][col]/=parent_scale[row]
            parent=multiply(parent,local);matrices[node.index]=parent
            parent_scale=animated[0] if animated is not None else (joint.scale.x,joint.scale.y,joint.scale.z)
        for child in node.child_indexes:walk(child,parent,parent_scale)
    for i,node in enumerate(nodes):
        if i not in children and node.type in (INF1NodeType.JOINT,INF1NodeType.MATERIAL,INF1NodeType.SHAPE):walk(i,identity,(1,1,1))
    draw=model.drw1.data.getvalue();count=struct.unpack_from('>H',draw,8)[0]
    flags,indices=struct.unpack_from('>II',draw,12)
    if flags+count>len(draw) or indices+count*2>len(draw):raise ValueError('Truncated draw matrix table')
    kinds=list(draw[flags:flags+count]);params=[struct.unpack_from('>H',draw,indices+2*i)[0] for i in range(count)]
    if any(k not in (0,1) for k in kinds):raise ValueError('Unsupported draw matrix kind')
    envelopes=[];inverses={}
    if any(kinds):
        if model.evp1 is None:raise ValueError('Missing envelope data')
        evp=model.evp1.data.getvalue()
        if len(evp)<28:raise ValueError('Truncated EVP1')
        num=struct.unpack_from('>H',evp,8)[0]
        counts_off,joints_off,weights_off,inverse_off=struct.unpack_from('>4I',evp,12)
        if counts_off+num>len(evp):raise ValueError('Envelope counts exceed EVP1')
        cursor=0
        for i in range(num):
            n=evp[counts_off+i]
            if not n or joints_off+(cursor+n)*2>len(evp) or weights_off+(cursor+n)*4>len(evp):
                raise ValueError('Invalid envelope range')
            bones=[]
            for k in range(n):
                j=struct.unpack_from('>H',evp,joints_off+(cursor+k)*2)[0]
                w=struct.unpack_from('>f',evp,weights_off+(cursor+k)*4)[0]
                if j not in matrices or not math.isfinite(w) or w<0:raise ValueError('Invalid envelope influence')
                if j not in inverses:
                    at=inverse_off+j*48
                    if at+48>len(evp):raise ValueError('Inverse bind matrix exceeds EVP1')
                    v=struct.unpack_from('>12f',evp,at)
                    if not all(math.isfinite(x) for x in v):raise ValueError('Invalid inverse bind matrix')
                    inverses[j]=[list(v[i*4:i*4+4]) for i in range(3)]+[[0,0,0,1]]
                bones.append((j,w))
            if abs(sum(w for _,w in bones)-1.0)>0.01:raise ValueError('Envelope weights do not sum to one')
            envelopes.append(bones);cursor+=n
    draw_matrices=[]
    for kind,param in zip(kinds,params):
        if kind==0:
            if param not in matrices:raise ValueError('Draw matrix references missing joint')
            draw_matrices.append(matrices[param])
        else:
            if param>=len(envelopes):raise ValueError('Draw matrix references missing envelope')
            combined=[[0.0]*4 for _ in range(4)]
            for j,w in envelopes[param]:
                skin=multiply(matrices[j],inverses[j])
                for a in range(4):
                    for b in range(4):combined[a][b]+=w*skin[a][b]
            draw_matrices.append(combined)
    positions=model.vtx1.attributes[Attr.Position];uvs=model.vtx1.attributes.get(Attr.Tex0,[])
    off=0x20
    for _ in range(int.from_bytes(data[12:16],'big')):
        size=int.from_bytes(data[off+4:off+8],'big')
        if data[off:off+4]==b'SHP1':break
        off+=size
    else:raise ValueError('Missing SHP1')
    end=off+size
    def rd(fmt,at):
        if at<off or at+struct.calcsize(fmt)>end:raise ValueError('SHP1 range outside chunk')
        return struct.unpack_from(fmt,data,at)
    shape_base,_,_,attr_base,matrix_table,primitive_base,matrix_data,packet_base=rd('>8I',off+12)
    lines=['# Baked driver geometry; normals and TEV not included'];vertex=0;triangles=0;counts=Counter()
    skin_vertices=[]
    skin_packets=[]
    for shape in range(model.shp1.shape_count):
        typ,_,packets,attr_offset,matrix_index,packet_index,_=rd('>BB5H',off+shape_base+shape*40)
        if typ not in (0,3):raise ValueError(f'Unsupported shape matrix type {typ}')
        attrs=[]
        for i in range(32):
            attr,mode=rd('>II',off+attr_base+attr_offset+i*8)
            if attr==0xff:break
            if mode==1 and attr not in range(0,9):raise ValueError('Unsupported direct attribute')
            if mode not in (1,2,3):raise ValueError(f'Unsupported vertex mode {mode}')
            attrs.append((attr,mode))
        else:raise ValueError('Unterminated attributes')
        stride=sum(1 if mode in (1,2) else 2 for _,mode in attrs)
        lines.append(f'g shape_{shape}');palette=[]
        for p in range(packets):
            _,matrix_count,first=rd('>HHI',off+matrix_data+(matrix_index+p)*8)
            new=[]
            for slot in range(matrix_count):
                value=rd('>H',off+matrix_table+(first+slot)*2)[0]
                if value==0xffff:
                    if slot>=len(palette):raise ValueError('Matrix reuse has no previous slot')
                    value=palette[slot]
                if value>=count:raise ValueError('Draw matrix out of bounds')
                new.append(value)
            palette=new
            packet_first=len(skin_vertices)
            length,start=rd('>II',off+packet_base+(packet_index+p)*8)
            cursor=off+primitive_base+start;stop=cursor+length
            if stop>end:raise ValueError('Packet exceeds SHP1')
            while cursor<stop:
                op=data[cursor];cursor+=1
                if op==0:
                    if any(data[cursor:stop]):raise ValueError('Nonzero packet padding')
                    break
                if cursor+2>stop:raise ValueError('Truncated primitive')
                n=int.from_bytes(data[cursor:cursor+2],'big');cursor+=2
                if cursor+n*stride>stop:raise ValueError('Truncated primitive vertices')
                verts=[]
                for _ in range(n):
                    pos=uv=None;slot=0
                    for attr,mode in attrs:
                        width=1 if mode in (1,2) else 2
                        value=int.from_bytes(data[cursor:cursor+width],'big');cursor+=width
                        if attr==0:
                            if value%3:raise ValueError('Invalid position matrix index')
                            slot=value//3
                        elif attr==9:pos=value
                        elif attr==13:uv=value
                    if pos is None or pos>=len(positions) or uv is None or uv>=len(uvs) or slot>=len(palette):
                        raise ValueError('Invalid vertex indices')
                    matrix=draw_matrices[palette[slot]];point=positions[pos]
                    xyz=tuple(sum(matrix[i][k]*point[k] for k in range(3))+matrix[i][3] for i in range(3))
                    if not all(math.isfinite(v) for v in xyz):raise ValueError('Non-finite transformed vertex')
                    verts.append((xyz,uvs[uv][:2],tuple(point),palette[slot],slot))
                counts[f'{op&0xf8:#04x}']+=1
                for tri in geometry.triangles(op&0xf8,verts):
                    for xyz,uv,original_pos,vertex_matrix_index,palette_slot in tri:
                        if skin_output is not None:
                            skin_vertices.append([*original_pos,*uv,vertex_matrix_index,shape,palette_slot])
                        lines.append('v '+' '.join(map(str,xyz)));lines.append('vt '+' '.join(map(str,uv)))
                    lines.append('f '+' '.join(f'{vertex+i}/{vertex+i}' for i in (1,2,3)))
                    vertex+=3;triangles+=1
            if skin_output is not None and len(skin_vertices)>packet_first:
                skin_packets.append({'shape':shape, 'first':packet_first,
                                     'count':len(skin_vertices)-packet_first,
                                     'draw_matrices':list(palette),
                                     'gx_bytes':length,
                                     'gx_sha256':hashlib.sha256(data[off+primitive_base+start:stop]).hexdigest(),
                                     'gx_base64':base64.b64encode(data[off+primitive_base+start:stop]).decode('ascii')})
    if skin_output is not None:
        material_spec=spec_from_file_location('driver_materials',Path(__file__).with_name('inspect-bmd-materials.py'))
        material_module=module_from_spec(material_spec)
        material_spec.loader.exec_module(material_module)
        material_bindings=material_module.analyze(model)
        skin_output.parent.mkdir(parents=True,exist_ok=True)
        skin_output.write_text(json.dumps({
            'version':1, 'vertices':skin_vertices, 'packets':skin_packets,
            'draw_matrix_kinds':kinds,
            'draw_matrix_parameters':params, 'envelopes':envelopes,
            'inverse_bind_matrices':inverses, 'material_bindings':material_bindings,
            'bind_joint_matrices':matrices,
            'hierarchy':[{'type':int(node.type.value), 'index':node.index,
                          'children':list(node.child_indexes)} for node in nodes],
        },separators=(',',':')),encoding='utf-8')
    output.parent.mkdir(parents=True,exist_ok=True);output.write_text('\n'.join(lines)+'\n',encoding='utf-8')
    return {'joints':len(joints),'triangles':triangles,'draw_matrices':count,'primitive_counts':counts,
            'weighted_draw_matrices':sum(kinds),
            'limitations':'Baked geometry only; normals and original materials not included'}

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--skin-output', type=Path)
    parser.add_argument('--animation', type=Path, help='J3D BCA animation to sample')
    parser.add_argument('--frame', type=int, default=0)
    parser.add_argument('--joint-tracks', type=Path,
                        help='Export source joint tracks with timing for a 60-tick banner')
    parser.add_argument('--source-fps', type=int, choices=(30, 60), default=30,
                        help='Rate of source animation samples')
    args = parser.parse_args()
    if args.frame < 0 or (args.frame and args.animation is None):
        parser.error('--frame must be nonnegative and requires --animation')
    if args.joint_tracks and args.animation is None:
        parser.error('--joint-tracks requires --animation')
    animation = None
    if args.animation is not None:
        duration, animation = read_animation(args.animation)
        if args.frame >= duration:
            parser.error(f'--frame must be less than the clip duration ({duration})')
    print(json.dumps(export(args.source, args.output, animation=animation,
                            frame=args.frame, skin_output=args.skin_output)))
    if args.joint_tracks:
        model = BMD(BytesIO(args.source.read_bytes()))
        channels = []
        for index, tracks in enumerate(animation):
            frames = []
            for frame in range(duration):
                values = [track[min(frame, len(track) - 1)] for track in tracks]
                frames.append({
                    'tick': frame * (60 // args.source_fps),
                    'scale': [values[i] for i in (0, 3, 6)],
                    'rotationRadians': [values[i] * math.pi / 32767.0 for i in (1, 4, 7)],
                    'translation': [values[i] for i in (2, 5, 8)],
                })
            channels.append({'jointIndex': index, 'frames': frames})
        args.joint_tracks.parent.mkdir(parents=True, exist_ok=True)
        args.joint_tracks.write_text(json.dumps({
            'sourceFps': args.source_fps, 'bannerTicksPerSecond': 60,
            'durationTicks': duration * (60 // args.source_fps),
            'jointCount': len(model.jnt1.joints),
            'channels': channels,
        }), encoding='utf-8')
