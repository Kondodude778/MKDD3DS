#!/usr/bin/env python3
"""Build a disc-offset index over locally extracted PAL game files."""
import hashlib
import importlib.util
import json
import struct
import sys
from pathlib import Path

root = Path(__file__).resolve().parent
assets = root / 'sd-card/3ds/mkdd/assets'
original = assets / 'disc-original'
disc = Path(sys.argv[1])
spec = importlib.util.spec_from_file_location('disc_inventory', root / 'inventory-mkdd-iso.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
info = module.inventory(disc)
receipt = json.loads((original / 'extraction-manifest.json').read_text(encoding='utf-8-sig'))
if info['game_id'] != 'GM4P01' or receipt.get('game_id') != 'GM4P01':
    raise ValueError('Expected the supplied PAL disc and extraction')
records = {entry['path']: entry for entry in receipt['files']}
if len(records) != 323 or len(info['files']) != 323:
    raise ValueError('Unexpected disc file count')
regions = []
with disc.open('rb') as source:
    source.seek(0x2440)
    header = source.read(32)
    app_size = 32 + struct.unpack_from('>I', header, 0x14)[0] + struct.unpack_from('>I', header, 0x18)[0]
    system = [('boot.bin', 0, 0x440), ('bi2.bin', 0x440, 0x2000),
              ('apploader.img', 0x2440, app_size),
              ('fst.bin', info['fst_offset'], info['fst_size'])]
    sysdir = original / 'sys'
    sysdir.mkdir(parents=True, exist_ok=True)
    for name, offset, size in system:
        source.seek(offset)
        data = source.read(size)
        if len(data) != size:
            raise ValueError('Truncated system data')
        (sysdir / name).write_bytes(data)
        regions.append((offset, size, 'disc-original/sys/' + name))
    dol = sysdir / 'main.dol'
    if hashlib.sha1(dol.read_bytes()).hexdigest() != 'f3bf225dd81cd9eb094fa9f8415f95f6bbcb9d10':
        raise ValueError('Unexpected PAL executable')
    regions.append((info['dol_offset'], dol.stat().st_size, 'disc-original/sys/main.dol'))
    for entry in info['files']:
        path = entry['path']
        record = records.get(path)
        if not record or record['bytes'] != entry['size']:
            raise ValueError('Extraction inventory mismatch: ' + path)
        file = original / path
        digest = hashlib.sha256()
        with file.open('rb') as f:
            while chunk := f.read(1024 * 1024):
                digest.update(chunk)
        if file.stat().st_size != entry['size'] or digest.hexdigest() != record['sha256']:
            raise ValueError('Extracted file mismatch: ' + path)
        regions.append((entry['offset'], entry['size'], 'disc-original/' + path))
regions.sort()
# DVD transfers are commonly aligned and can extend beyond the end of an FST
# file. Preserve small gaps and both ends of larger gaps as actual disc bytes.
# The large unrepresented middle is deliberately left unsupported, not zeroed.
gaps = []
end = 0
for offset, size, _ in regions + [(info['image_bytes'], 0, '')]:
    if offset > end:
        gap_size = offset - end
        if gap_size <= 0x10000:
            gaps.append((end, gap_size))
        else:
            gaps.extend([(end, 0x8000), (offset - 0x8000, 0x8000)])
    end = offset + size
with disc.open('rb') as source:
    for i, (offset, size) in enumerate(gaps):
        name = f'gap-{i:03}.bin'
        source.seek(offset)
        data = source.read(size)
        if len(data) != size:
            raise ValueError('Truncated disc gap')
        (original / 'sys' / name).write_bytes(data)
        regions.append((offset, size, 'disc-original/sys/' + name))
regions.sort()
end = 0
out = bytearray(struct.pack('<4sIII', b'MK3D', 1, info['image_bytes'], len(regions)))
for offset, size, path in regions:
    encoded = path.encode('ascii')
    if offset < end or not size or offset + size > info['image_bytes'] or len(encoded) > 240:
        raise ValueError('Invalid or overlapping disc region: ' + path)
    out.extend(struct.pack('<IIHH', offset, size, len(encoded), 0))
    out.extend(encoded)
    end = offset + size
index = original / 'sys/disc-layout.mk3d'
temporary = index.with_suffix('.tmp')
temporary.write_bytes(out)
temporary.replace(index)
print(f'Indexed {len(regions)} verified disc regions: {index}')
