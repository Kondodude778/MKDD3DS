#!/usr/bin/env python3
"""Convert Double Dash BCO 0003 collision vertices and faces to little endian.

MK3C v1: magic, version, vertex count, face count, then float32 xyz
vertices and faces (three uint32 indices, uint8 surface and attribute index,
two reserved bytes). Values remain in original course coordinates.
"""
import argparse
import math
import struct
from pathlib import Path


def convert(data):
    if len(data) < 0x2c or data[:4] != b'0003':
        raise ValueError('Expected BCO version 0003')
    index_offset, ground_offset, vertex_offset, material_offset = struct.unpack_from('>4I', data, 0x1c)
    if not (0x2c <= index_offset <= ground_offset <= vertex_offset <= material_offset <= len(data)):
        raise ValueError('Invalid BCO section offsets')
    if (vertex_offset-ground_offset) % 36 or (material_offset-vertex_offset) % 12:
        raise ValueError('Misaligned BCO geometry sections')
    face_count = (vertex_offset-ground_offset)//36
    vertex_count = (material_offset-vertex_offset)//12
    if not vertex_count or not face_count or vertex_count > 1000000 or face_count > 1000000:
        raise ValueError('Invalid geometry counts')
    out = bytearray(struct.pack('<4sIII', b'MK3C', 1, vertex_count, face_count))
    for i in range(vertex_count):
        xyz = struct.unpack_from('>3f', data, vertex_offset+i*12)
        if not all(math.isfinite(v) for v in xyz): raise ValueError(f'Invalid vertex {i}')
        out.extend(struct.pack('<3f', *xyz))
    for i in range(face_count):
        at = ground_offset+i*36
        indices = struct.unpack_from('>3i', data, at)
        if any(index < 0 or index >= vertex_count for index in indices):
            raise ValueError(f'Out of range vertex in face {i}')
        surface, attribute_index = struct.unpack_from('>2B', data, at+0x16)
        out.extend(struct.pack('<3IBBH', *indices, surface, attribute_index, 0))
    return out, vertex_count, face_count


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    result, vertices, faces=convert(args.input.read_bytes())
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(result)
    print(f'Converted {vertices} vertices and {faces} collision faces to {args.output}')

if __name__=='__main__':
    main()
