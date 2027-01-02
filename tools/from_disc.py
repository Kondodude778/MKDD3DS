"""Prepare a fresh SD tree and build J316 from a local PAL dump."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

from check_toolchain import check_toolchain
from cia import FILENAME, package, verify_home
from prepare_disc import prepare
from stage import ROOT, REVISION

BUNDLED_PACK = ROOT / 'resources/textures.pak'
PACK_SHA = '42192cb5a34d993e2fcf7bef91224691ec432647d80a5301b4b5709946e2e059'
ELF_SHA = 'b7386f5920904a5aea5632de693b2f1a335efb05ae4fb73f405a2c946d2cc488'
PROGRAM_SHA = '70282947bed45d91c15f2167e9a1addb582faad74abeaf9162960d3e9224e49c'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_build(out):
    """Validate the pair from this fresh build before publishing either file."""
    outputs = {out / 'mkdd.elf': ELF_SHA, out / 'mkdd.3dsx': PROGRAM_SHA}
    errors = []
    for path, expected in outputs.items():
        try:
            actual = digest(path)
        except OSError as exc:
            errors.append(f'{path.name}: {exc}')
            continue
        if actual != expected:
            errors.append(f'{path.name} SHA-256 mismatch\n  expected {expected}\n  actual   {actual}')
    if errors:
        for path in outputs:
            try:
                path.unlink(missing_ok=True)
            except OSError as exc:
                errors.append(f'Could not remove {path}: {exc}')
        raise SystemExit('Build verification failed. Packaging and installation stopped.\n'
                         + '\n'.join(errors)
                         + '\nCheck the compiler and SDK versions in docs/BUILD.md.')
    print('Verified mkdd.elf and mkdd.3dsx against the release SHA-256 hashes.', flush=True)


def build_options(parser):
    parser.add_argument('--upstream', type=Path, default=ROOT / 'work/mkdd')
    packs = parser.add_mutually_exclusive_group()
    packs.add_argument('--pack', type=Path, default=BUNDLED_PACK,
                       help='use a matching textures.pak from a different path')
    packs.add_argument('--no-pack', dest='pack', action='store_const', const=None,
                       help='skip the bundled texture pack and leave any SD copy untouched')
    parser.add_argument('-j', '--jobs', type=int, default=4)


def build(parser, args, workspace):
    if args.cia:
        try:
            verify_home()
        except ValueError as exc:
            parser.error(str(exc))
        if not shutil.which('makerom'):
            parser.error('Missing makerom in PATH')
    if not __debug__ or args.jobs < 1:
        parser.error('Use a positive job count and leave Python assertions enabled.')
    if not args.image.is_file():
        parser.error('Provide your own GM4P01 disc image.')
    if not args.upstream.is_dir():
        parser.error('Supply a doldecomp/mkdd checkout at ' + REVISION)
    check_toolchain()
    for name in ['git', 'arm-none-eabi-ld', 'arm-none-eabi-objcopy']:
        if not shutil.which(name):
            parser.error(f'Missing {name} in PATH')
    try:
        import elftools
    except ImportError:
        parser.error('Install requirements.txt first.')
    if args.pack and (not args.pack.is_file() or digest(args.pack) != PACK_SHA):
        parser.error(f'Missing or incompatible texture pack: {args.pack}. Restore the file or use --no-pack.')
    app = workspace / 'sd-card/3ds/mkdd'
    disc = app / 'assets/disc-original'
    out = workspace / 'build'
    if out.exists() or app.exists():
        parser.error('Existing build or SD tree. See docs/BUILD.md for separate rebuild steps.')

    def run(script, *options):
        subprocess.run([sys.executable, '-B', ROOT / 'tools' / script, *options], check=True)

    run('check.py')
    files = prepare(args.image, disc)
    run('stage.py', '--upstream', args.upstream.resolve(), '--disc', disc, '--out', out)
    run('build.py', '--out', out, '--link', '-j', str(args.jobs))
    verify_build(out)
    program = app / 'mkdd.3dsx'
    shutil.copyfile(out / 'mkdd.3dsx', program)
    if args.pack:
        shutil.copyfile(args.pack, disc.parent / 'textures.pak')
    else:
        print('Skipping texture pack installation.')
    if args.cia:
        package(out / 'mkdd.elf', workspace / 'sd-card/cias' / FILENAME)
    print(program, PROGRAM_SHA)
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, help='uncompressed GM4P01 ISO or GCM')
    parser.add_argument('--cia', action='store_true', help='also build a verified HOME package')
    build_options(parser)
    build(parser, parser.parse_args(), ROOT / 'work')


if __name__ == '__main__':
    main()
