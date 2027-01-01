"""Assemble an isolated ARM source tree from the manifest. Never edit upstream."""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCES = json.loads((ROOT / 'project/sources.json').read_text())
UNITS = (ROOT / 'project/units.txt').read_text().splitlines()
REVISION = '0c3baef1ba96867f4ebbcdde02f7a43624224a85'


def shader(path, folder):
    name = path.name.split('_')[0]
    binary = folder / (name + '.shbin')
    subprocess.run(['picasso', '-o', binary, ROOT / 'port/native' / (name + '.v.pica')], check=True)
    data = binary.read_bytes()
    if name == 'puddle':
        header = 'static u32 ddPuddleShader'
        values = ','.join(hex(i) for i, in struct.iter_unpack('<I', data))
    else:
        header = 'static unsigned char ' + name + 'Shader'
        values = ','.join(map(str, data))
    result = header + '[] __attribute__((aligned(4)))={' + values + '};\n'
    if name == 'direct':
        result += 'const void *const ddDirectCode147=directShader+52;\n'
    path.write_text(result)


def case_aliases(stage):
    # Only the build tree receives aliases for mixed-case SDK include paths.
    includes = set()
    for name in SOURCES:
        file = stage / name
        if file.exists():
            includes.update(re.findall(rb'^\s*#\s*include\s*[<"]([^>"]+)[>"]',
                                       file.read_bytes(), re.M))
    for base in (stage / 'include', stage / 'libs/PowerPC_EABI_Support/include'):
        for inc in sorted(includes):
            rel = Path(os.fsdecode(inc))
            if rel.is_absolute() or '..' in rel.parts or (base / rel).exists():
                continue
            parent = base
            for part in rel.parts:
                if not parent.is_dir():
                    break
                dest = parent / part
                if not dest.exists():
                    hits = [p for p in parent.iterdir() if p.name.lower() == part.lower()]
                    if len(hits) != 1:
                        break
                    dest.symlink_to(hits[0].name, target_is_directory=hits[0].is_dir())
                parent = dest


def assemble(upstream, disc, out, editable=False):
    import disc_inputs
    inputs = disc_inputs.generate(disc) if disc else {}
    stage = out / 'source'
    stage.mkdir()
    for name, (origin, _) in SOURCES.items():
        dest = stage / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        if origin == 'picasso':
            shader(dest, out)
        elif origin == 'disc':
            if disc:
                dest.write_bytes(inputs[name].encode('utf-8'))
        else:
            base = {'port': ROOT / 'port', 'upstream': upstream,
                    'patch': upstream}[origin]
            shutil.copyfile(base / name, dest)
    for part in ('include', 'libs', 'src'):
        patch = ROOT / 'patches' / (part + '.patch')
        subprocess.run(['git', 'apply', '--whitespace=nowarn', '-p1', patch],
                       check=True, cwd=stage, env=dict(os.environ, GIT_CEILING_DIRECTORIES=str(out)))
    for name, (origin, digest) in SOURCES.items():
        if (origin == 'disc' and not disc) or (editable and origin in {'patch', 'port', 'picasso'}):
            continue
        if hashlib.sha256((stage / name).read_bytes()).hexdigest() != digest:
            raise SystemExit(f'Unexpected content for {name} ({origin})')
    case_aliases(stage)
    return stage


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upstream', type=Path, default=ROOT / 'work/mkdd')
    parser.add_argument('--disc', type=Path, default=ROOT / 'work/sd-card/3ds/mkdd/assets/disc-original',
                        help='extracted PAL disc directory')
    parser.add_argument('--without-disc', action='store_true', help='stage only code independent of game data')
    parser.add_argument('--out', type=Path, default=ROOT / 'work/build')
    parser.add_argument('--editable', action='store_true',
                        help='accept edits to patches, port sources and shaders')
    parser.add_argument('--list-disc', action='store_true')
    args = parser.parse_args()
    if args.list_disc:
        for name, (origin, digest) in SOURCES.items():
            if origin == 'disc':
                print(digest, name)
        return
    if not args.upstream.is_dir():
        parser.error('Supply a doldecomp/mkdd checkout at ' + REVISION)
    out = args.out.resolve()
    if out.exists():
        parser.error('Choose a fresh --out directory. Existing builds are never removed.')
    out.mkdir(parents=True, exist_ok=False)
    print(assemble(args.upstream, None if args.without_disc else args.disc, out, args.editable))


if __name__ == '__main__':
    main()
