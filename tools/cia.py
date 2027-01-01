"""Package an ARM ELF for the New 3DS HOME Menu and verify its contents."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
import wave
import zlib

ROOT = Path(__file__).resolve().parents[1]
TITLE = 0x000400000F4B7000
VERSION = 4102
FILENAME = 'MKDD-J316.cia'


def check_cia(path, art=None):
    data = path.read_bytes()
    def read(fmt, at):
        return struct.unpack_from(fmt, data, at)[0]

    def align(size):
        return (size + 63) & ~63

    hdr, _, _, cert, ticket, tmd, _, size = struct.unpack_from('<IHHIIIIQ', data)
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
        if art and name in ('icon', 'banner'):
            original = art / ('icon.icn' if name == 'icon' else 'banner.bnr')
            if blob != original.read_bytes():
                raise ValueError('HOME artwork mismatch')
        entries[name] = digest.hex()
    if not {'.code', 'icon', 'banner'} <= entries.keys():
        raise ValueError('Incomplete ExeFS')
    return entries


def disc_art(disc, dest):
    # Convert the dump's 96 x 32 tiled RGB5A3 banner to bannertool's PNG inputs.
    raw = (disc / 'opening.bnr').read_bytes()
    if raw[:4] not in (b'BNR1', b'BNR2') or len(raw) < 6176:
        raise ValueError('Invalid opening.bnr')

    def pixel(x, y):
        n = ((y // 4) * 24 + x // 4) * 16 + (y % 4) * 4 + x % 4
        v = struct.unpack_from('>H', raw, 32 + 2*n)[0]
        bits = 5 if v & 0x8000 else 4
        mask = (1 << bits) - 1
        return bytes(((v >> (bits*i)) & mask) * 255 // mask for i in (2, 1, 0))

    def chunk(tag, body):
        return struct.pack('>I', len(body)) + tag + body + struct.pack('>I', zlib.crc32(tag + body))

    def png(name, width, height, span):
        rows = bytearray()
        for y in range(height):
            rows.append(0)
            for x in range(width):
                rows.extend(pixel((96-span)//2 + x*span//width, y*32//height))
        header = struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)
        path = dest / name
        path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header)
                         + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))
        return path

    with wave.open(str(dest / 'silence.wav'), 'wb') as wav:
        wav.setparams((1, 2, 32000, 0, 'NONE', ''))
        wav.writeframes(bytes(16000))
    subprocess.run(['bannertool', 'makesmdh', '-s', 'MKDD3DS', '-l', 'MKDD3DS J316',
                    '-p', 'MKDD3DS', '-i', png('icon.png', 48, 48, 32),
                    '-o', dest / 'icon.icn'], check=True)
    subprocess.run(['bannertool', 'makebanner', '-i', png('banner.png', 256, 128, 96),
                    '-a', dest / 'silence.wav', '-o', dest / 'banner.bnr'], check=True)


def package(elf, output, disc, home=None):
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as tmp:
        tmp = Path(tmp)
        if home is None:
            disc_art(disc, tmp)
            home = tmp
        cia = tmp / FILENAME
        subprocess.run(['makerom', '-f', 'cia', '-target', 't', '-exefslogo',
                        '-elf', elf, '-rsf', ROOT / 'config/MKDD.rsf', '-icon', home / 'icon.icn',
                        '-banner', home / 'banner.bnr', '-ver', str(VERSION), '-o', cia], check=True)
        entries = check_cia(cia, home)
        print(f'Verified {TITLE:016X} v{VERSION}', entries, flush=True)
        os.replace(cia, output)
    print(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--elf', type=Path, default=ROOT / 'work/build/mkdd.elf')
    parser.add_argument('--out', type=Path, default=ROOT / 'work/sd-card/cias' / FILENAME)
    parser.add_argument('--disc', type=Path, default=ROOT / 'work/sd-card/3ds/mkdd/assets/disc-original')
    parser.add_argument('--home', type=Path, help='directory containing banner.bnr and icon.icn')
    opts = parser.parse_args()
    package(opts.elf, opts.out, opts.disc, opts.home)
