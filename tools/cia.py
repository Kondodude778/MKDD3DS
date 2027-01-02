"""Package an ARM ELF for the New 3DS HOME Menu and verify its contents."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
BUNDLED_HOME = ROOT / 'resources/home'
HOME_SHA = {
    'icon.icn': '07ffd443a5c3bb6725a93322a9021ff4c797560ea5612466fab30159b70a0e3f',
    'banner.bnr': '6eeca6aa6491b97001a00e9923944796806404daac43b4b478b96c24d0683e83',
}
TITLE = 0x000400000F4B7000
VERSION = 4102
FILENAME = 'MKDD-J316.cia'


def check_cia(path):
    data = path.read_bytes()
    def read(fmt, at):
        return struct.unpack_from(fmt, data, at)[0]

    def align(size):
        return (size + 63) & ~63

    hdr, _, _, cert, ticket, tmd, meta_size, size = struct.unpack_from('<IHHIIIIQ', data)
    title = align(hdr) + align(cert) + align(ticket)
    ncch = title + align(tmd)
    if (read('>Q', title + 0x18c) != TITLE or read('>H', title + 0x1dc) != VERSION
            or ncch + size > len(data) or data[ncch+256:ncch+260] != b'NCCH'
            or read('<Q', ncch + 0x118) != TITLE
            or data[ncch+0x150:ncch+0x160].rstrip(b'\0') != b'CTR-P-MKDD'):
        raise ValueError('Wrong title, version or incomplete CIA')
    base = ncch + read('<I', ncch + 0x1a0) * 512
    entries = {}
    for i in range(10):
        name, off, length = struct.unpack_from('<8sII', data, base + 16*i)
        name = name.rstrip(b'\0').decode('ascii')
        if not name:
            continue
        start = base + 512 + off
        blob = data[start:start+length]
        digest = sha256(blob).digest()
        end = base + 512 - i*32
        if (not length or len(blob) != length or name in entries or start + length > ncch + size
                or data[end-32:end] != digest):
            raise ValueError('Bad ExeFS entry ' + name)
        entries[name] = digest.hex()
    if not {'.code', 'icon', 'banner'} <= entries.keys():
        raise ValueError('Incomplete ExeFS')
    if entries['icon'] != HOME_SHA['icon.icn'] or entries['banner'] != HOME_SHA['banner.bnr']:
        raise ValueError('Unexpected HOME Menu icon or banner in ExeFS')
    # CIA metadata carries a second SMDH after its 0x400-byte header.
    meta = align(ncch + size)
    if (meta_size != 0x400 + 0x36c0 or meta + meta_size > len(data) or
            sha256(data[meta + 0x400:meta + meta_size]).hexdigest() != HOME_SHA['icon.icn']):
        raise ValueError('Missing or mismatched CIA metadata icon')
    return entries


def verify_home():
    """Require the release artwork before compiling or packaging a CIA."""
    for name, expected in HOME_SHA.items():
        path = BUNDLED_HOME / name
        if not path.is_file():
            raise ValueError(f'Missing HOME Menu asset: {path}')
        if sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f'Damaged bundled HOME Menu asset: {path}')
    return BUNDLED_HOME


def package(elf, output):
    home = verify_home()
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as tmp:
        tmp = Path(tmp)
        cia = tmp / FILENAME
        subprocess.run(['makerom', '-f', 'cia', '-target', 't', '-exefslogo',
                        '-elf', elf, '-rsf', ROOT / 'config/MKDD.rsf', '-icon', home / 'icon.icn',
                        '-banner', home / 'banner.bnr', '-ver', str(VERSION), '-o', cia], check=True)
        entries = check_cia(cia)
        print(f'Verified {TITLE:016X} v{VERSION}', entries, flush=True)
        os.replace(cia, output)
    print(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--elf', type=Path, default=ROOT / 'work/build/mkdd.elf')
    parser.add_argument('--out', type=Path, default=ROOT / 'work/sd-card/cias' / FILENAME)
    opts = parser.parse_args()
    package(opts.elf, opts.out)
