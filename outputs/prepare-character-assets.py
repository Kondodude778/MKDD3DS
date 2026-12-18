#!/usr/bin/env python3
"""Extract original driver, kart and animation files from the user's disc data.

These are source assets, not converted 3DS meshes or animations.
"""
import hashlib
import importlib.util
import json
from pathlib import Path

root = Path(__file__).resolve().parent
assets = root / 'sd-card' / '3ds' / 'mkdd' / 'assets'
spec = importlib.util.spec_from_file_location('mkdd_rarc', root / 'extract-rarc.py')
rarc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rarc)

jobs = [
    ('MRAM.arc', 'characters/source', 'driver/'),
    ('MRAM.arc', 'karts/source', 'kart/'),
    ('ARAM.arc', 'animations/source', 'driveranm/'),
]
archive_cache = {}
summary = []
sources = []
for archive, output, prefix in jobs:
    source = assets / 'disc-original' / archive
    if archive not in archive_cache:
        archive_cache[archive] = source.read_bytes()
    data = archive_cache[archive]
    dest = assets / output
    files = rarc.extract(data, dest, include=lambda path: path.startswith(prefix))
    if not files:
        raise ValueError(f'No {prefix} entries found in {source}')
    receipt = {'source_archive': archive, 'archive_sha256': hashlib.sha256(data).hexdigest(),
               'source_prefix': prefix, 'format': 'original GameCube data; not converted',
               'files': files}
    (dest / 'archive-manifest.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    sources.append({'path': output, 'archive': archive, 'files': len(files),
                    'manifest': output + '/archive-manifest.json', 'converted': False})
    summary.append(f'{output}: {len(files)} files')
manifest_path = assets / 'manifest.json'
if manifest_path.exists():
    manifest = json.loads(manifest_path.read_text(encoding='utf-8-sig'))
    manifest['characterSources'] = sources
    manifest_path.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
print('\n'.join(summary))
