#!/usr/bin/env python3
"""Read Double Dash BOL course route data using the CrsData layout.

Input is the unpacked big-endian retail course file. The JSON is an intermediate
for a future 3DS loader; it does not implement game logic or physics.
"""
import argparse
import json
import math
import struct
from pathlib import Path


def read_course(data):
    if len(data) < 0x7c or data[:4] != b'0015':
        raise ValueError('Expected a complete BOL version 0015 header')
    def read(fmt, offset):
        size = struct.calcsize(fmt)
        if offset < 0 or offset + size > len(data):
            raise ValueError(f'BOL data outside file at {offset:#x}')
        values = struct.unpack_from(fmt, data, offset)
        if any(isinstance(x, float) and not math.isfinite(x) for x in values):
            raise ValueError(f'Non-finite coordinate at {offset:#x}')
        return values
    def vec(offset):
        return list(read('>3f', offset))
    lap_count, course_id = read('>BB', 0x18)
    cl_count, check_group_count = read('>HH', 0x1a)
    start_count = data[0x3b]
    cl_offset, check_offset = read('>II', 0x44)
    start_offset = read('>I', 0x58)[0]
    cl_points = []
    for i in range(cl_count):
        at = cl_offset + i * 0x20
        pos = vec(at)
        drift_dir, group_id, scale = read('>Hhf', at + 12)
        cl_points.append({'position': pos, 'drift_direction': drift_dir, 'group_id': group_id, 'scale': scale})
    groups, checkpoints = [], []
    checkpoint_offset = check_offset + check_group_count * 0x14
    for i in range(check_group_count):
        at = check_offset + i * 0x14
        point_count, link, *connections = read('>HH4H4h', at)
        groups.append({'first_checkpoint': len(checkpoints), 'count': point_count, 'link': link,
                       'previous': connections[:4], 'next': connections[4:]})
        for _ in range(point_count):
            at = checkpoint_offset + len(checkpoints) * 0x1c
            start, end = vec(at), vec(at + 12)
            shortcut, flags, reverse, reserved = read('>4B', at + 24)
            checkpoints.append({'start': start, 'end': end, 'shortcut': shortcut,
                                'flags': flags, 'reverse_search': bool(reverse), 'reserved': reserved})
    starts = []
    # A zero count means the original game still reads one default start record.
    for i in range(max(start_count, 1)):
        at = start_offset + i * 0x28
        rotation = list(read('>3h', at + 0x18))
        orientation, player, jugem_y = read('>BBh', at + 0x24)
        starts.append({'position': vec(at), 'scale': vec(at + 12), 'rotation': rotation,
                       'orientation': orientation, 'player_id': player, 'respawn_offset_y': jugem_y})
    return {'format': 'mkdd-bol-route', 'schema': 1, 'source_version': '0015',
            'course_id': course_id, 'laps': lap_count, 'centerline': cl_points,
            'checkpoint_groups': groups, 'checkpoints': checkpoints, 'start_points': starts}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--binary', type=Path, help='write compact little-endian 3DS route data')
    args = parser.parse_args()
    result = read_course(args.source.read_bytes())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    if args.binary:
        data = bytearray(struct.pack('<4s6I', b'MK3R', 1, result['course_id'], result['laps'],
                                     len(result['centerline']), len(result['checkpoints']), len(result['start_points'])))
        for point in result['centerline']:
            data.extend(struct.pack('<3f', *point['position']))
        for point in result['checkpoints']:
            data.extend(struct.pack('<6f', *point['start'], *point['end']))
        for point in result['start_points']:
            data.extend(struct.pack('<3f3hBBh2x', *point['position'], *point['rotation'],
                                    point['orientation'], point['player_id'], point['respawn_offset_y']))
        args.binary.parent.mkdir(parents=True, exist_ok=True)
        args.binary.write_bytes(data)
    print(f"Course {result['course_id']}: {len(result['centerline'])} route points, "
          f"{len(result['checkpoints'])} checkpoints, {len(result['start_points'])} starts")


if __name__ == '__main__':
    main()
