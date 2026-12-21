"""Prepare a local GM4P01 disc tree for the ARM11 target."""
import argparse
from pathlib import Path
import runpy
import struct

OUTPUTS = Path(__file__).resolve().parents[2]
DISC = OUTPUTS / 'sd-card/3ds/mkdd/assets/disc-original'


def prepare(image):
    if DISC.exists() and any(DISC.iterdir()):
        raise SystemExit(f'{DISC} already contains files. Use the existing tree or move it before extracting.')
    exe = runpy.run_path(str(OUTPUTS / 'extract-pal-executable.py'))
    assets = runpy.run_path(str(OUTPUTS / 'extract-disc-assets.py'))
    with image.open('rb') as f:
        assets['read_fst'](f)
        f.seek(0)
        boot = f.read(0x440)
        offset, size = struct.unpack_from('>II', boot, 0x424)
        f.seek(offset)
        fst = f.read(size)
    system = DISC / 'sys'
    exe['extract'](image, system / 'main.dol')
    assets['extract'](image, DISC)
    (system / 'boot.bin').write_bytes(boot)
    (system / 'fst.bin').write_bytes(fst)
    print(f'Prepared {DISC}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, help='Raw PAL GM4P01 ISO or GCM')
    prepare(parser.parse_args().image)
