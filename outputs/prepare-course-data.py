#!/usr/bin/env python3
"""Convert course BOL/BCO files to SD-side route and collision data.

These files are preparation for the port. They do not include renderable
geometry, the game's race logic or a playable runtime.
"""
import hashlib
import importlib.util
import json
import struct
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parent
assets = root / 'sd-card' / '3ds' / 'mkdd' / 'assets'

def load(name, filename):
    spec = importlib.util.spec_from_file_location(name, root / filename)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

rarc = load('rarc', 'extract-rarc.py')
bol = load('bol', 'convert-bol-route.py')
bco = load('bco', 'convert-bco-collision.py')

def pack_route(route):
    out = bytearray(struct.pack('<4s6I', b'MK3R', 1, route['course_id'], route['laps'],
                                len(route['centerline']), len(route['checkpoints']), len(route['start_points'])))
    for point in route['centerline']:
        out.extend(struct.pack('<3f', *point['position']))
    for point in route['checkpoints']:
        out.extend(struct.pack('<6f', *point['start'], *point['end']))
    for point in route['start_points']:
        out.extend(struct.pack('<3f3hBBh2x', *point['position'], *point['rotation'],
                               point['orientation'], point['player_id'], point['respawn_offset_y']))
    return out

source = assets / 'disc-original' / 'Course'
dest = assets / 'courses' / 'converted'
dest.mkdir(parents=True, exist_ok=True)
results = []
for archive in sorted(source.glob('*.arc')):
    if archive.stem.endswith('L'):
        continue
    entry = {'archive': archive.name}
    try:
        with TemporaryDirectory(prefix='mkdd-course-') as tmp:
            temp = Path(tmp)
            files = rarc.extract(archive.read_bytes(), temp,
                                 include=lambda name: name.lower().endswith(('.bol', '.bco')))
            routes = [f for f in files if f['path'].lower().endswith('.bol')]
            collision = [f for f in files if f['path'].lower().endswith('.bco')]
            if len(routes) != 1 or len(collision) != 1:
                raise ValueError(f'Expected one BOL and one BCO; got {len(routes)} and {len(collision)}')
            route = bol.read_course((temp / routes[0]['path']).read_bytes())
            route_bytes = pack_route(route)
            collision_bytes, vertices, faces = bco.convert((temp / collision[0]['path']).read_bytes())
            # The current native loaders reject missing route/checkpoint data or large meshes.
            if not (route['laps'] > 0 and route['centerline'] and route['checkpoints'] and route['start_points']):
                raise ValueError('Route is missing data required by the current loader')
            if vertices > 100000 or faces > 100000:
                raise ValueError('Collision exceeds current loader limits')
            outdir = dest / archive.stem
            outdir.mkdir(exist_ok=True)
            (outdir / 'route.mk3r').write_bytes(route_bytes)
            (outdir / 'collision.mk3c').write_bytes(collision_bytes)
            entry.update(status='converted', course_id=route['course_id'], laps=route['laps'],
                         route_points=len(route['centerline']), checkpoints=len(route['checkpoints']),
                         collision_vertices=vertices, collision_faces=faces,
                         route_sha256=hashlib.sha256(route_bytes).hexdigest(),
                         collision_sha256=hashlib.sha256(collision_bytes).hexdigest())
    except (ValueError, OSError, struct.error) as exc:
        entry.update(status='not converted', reason=str(exc))
    results.append(entry)
    print(f"{entry['archive']}: {entry['status']}" + (f" ({entry['reason']})" if 'reason' in entry else ''))

receipt = {'format': 'mkdd-course-data-catalog', 'schema': 1,
           'note': 'Converted route and collision data only; not a playable port.', 'courses': results}
(dest / 'manifest.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
