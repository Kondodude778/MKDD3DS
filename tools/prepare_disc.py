"""Prepare a local GM4P01 disc tree for the ARM11 target."""
import argparse
import hashlib
from pathlib import Path
import runpy
import struct

OUTPUTS = Path(__file__).resolve().parent
DISC = OUTPUTS.parent / 'work/sd-card/3ds/mkdd/assets/disc-original'


FILES_SHA = '27cb68ddeb2a4e95fc2329d5c73919920ccb6d5af709544b8ecf62598acb3a1b'


def verify_files(files):
    listing = ''.join(sorted(f"{row['sha256']}  {row['path']}\n" for row in files))
    if hashlib.sha256(listing.encode()).hexdigest() != FILES_SHA:
        raise ValueError('The game files differ from the supported PAL GM4P01 dump.')


def prepare(image, disc=DISC):
    if disc.exists() and any(disc.iterdir()):
        raise SystemExit(f'{disc} already contains files. Use the existing tree or move it before extracting.')
    exe = runpy.run_path(str(OUTPUTS / 'extract-pal-executable.py'))
    assets = runpy.run_path(str(OUTPUTS / 'extract-disc-assets.py'))
    with image.open('rb') as f:
        assets['read_fst'](f)
        f.seek(0)
        boot = f.read(0x440)
        offset, size = struct.unpack_from('>II', boot, 0x424)
        f.seek(offset)
        fst = f.read(size)
    system = disc / 'sys'
    exe['extract'](image, system / 'main.dol')
    receipt = assets['extract'](image, disc)
    verify_files(receipt['files'])
    (system / 'boot.bin').write_bytes(boot)
    (system / 'fst.bin').write_bytes(fst)
    print(f'Prepared {disc}')
    return receipt['files']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, help='Raw PAL GM4P01 ISO or GCM')
    prepare(parser.parse_args().image)
