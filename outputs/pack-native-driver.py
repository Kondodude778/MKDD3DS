#!/usr/bin/env python3
"""Pack exported driver vertices and GX packet palettes for native rendering."""
import argparse
import base64
import hashlib
import json
import math
import struct
from pathlib import Path


def pack(data):
    vertices = data['vertices']
    packets = data['packets']
    bindings = data['material_bindings']
    materials = {row['index']: row for row in bindings['materials']}
    shapes = {}
    for row in bindings['shape_bindings']:
        if row['shape'] in shapes:
            raise ValueError('Shape has multiple material bindings')
        shapes[row['shape']] = row['material']
    if not vertices or len(vertices) > 200000 or len(vertices) % 3 or len(packets) > 4096:
        raise ValueError('Invalid geometry size')
    version = 3 if all('gx_base64' in p for p in packets) else (2 if all('gx_bytes' in p and 'gx_sha256' in p for p in packets) else 1)
    result = bytearray(struct.pack('<4sIII', b'MKDS', version, len(packets), len(vertices)))
    next_vertex = 0
    palettes = bytearray()
    records = bytearray()
    signatures = bytearray()
    source_packets = bytearray()
    for packet in packets:
        first, count, shape = packet['first'], packet['count'], packet['shape']
        palette = packet['draw_matrices']
        if first != next_vertex or not count or count % 3 or first + count > len(vertices):
            raise ValueError('Invalid packet vertex range')
        if not palette or len(palette) > 10 or shape not in shapes:
            raise ValueError('Invalid packet palette or shape')
        material_id = shapes[shape]
        material = materials[material_id]
        slots = material['texture_slots']
        texture = slots[0]['texture_index'] if slots else 0xffffffff
        if texture != 0xffffffff and not 0 <= texture < 64:
            raise ValueError('Texture index out of range')
        for vertex in vertices[first:first+count]:
            if len(vertex) != 8 or vertex[6] != shape or not 0 <= vertex[7] < len(palette) or palette[vertex[7]] != vertex[5]:
                raise ValueError('Vertex palette reference mismatch')
            if not all(math.isfinite(value) for value in vertex[:5]):
                raise ValueError('Non-finite vertex')
        if any(not 0 <= item < len(data['draw_matrix_kinds']) for item in palette):
            raise ValueError('Draw matrix reference out of range')
        records.extend(struct.pack('<6I', first, count, shape, material_id, texture, len(palette)))
        palettes.extend(struct.pack('<10I', *(palette + [0xffffffff] * (10-len(palette)))))
        if version >= 2:
            digest = bytes.fromhex(packet['gx_sha256'])
            byte_count = packet['gx_bytes']
            if len(digest) != 32 or not 0 < byte_count <= 16777216:
                raise ValueError('Invalid GX packet signature')
            signatures.extend(struct.pack('<I', byte_count))
            signatures.extend(digest)
            if version == 3:
                raw = base64.b64decode(packet['gx_base64'], validate=True)
                if len(raw) != byte_count or hashlib.sha256(raw).digest() != digest:
                    raise ValueError('GX packet bytes do not match signature')
                source_packets.extend(raw)
        next_vertex += count
    if next_vertex != len(vertices):
        raise ValueError('Packets do not cover vertices')
    result.extend(records)
    result.extend(palettes)
    result.extend(signatures)
    result.extend(source_packets)
    for vertex in vertices:
        result.extend(struct.pack('<5fI', *vertex[:5], vertex[7]))
    return bytes(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    packed = pack(json.loads(args.source.read_text(encoding='utf-8')))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(packed)
    print(f'Packed {len(packed)} bytes')


if __name__ == '__main__':
    main()
