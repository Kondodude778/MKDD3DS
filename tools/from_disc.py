"""Prepare a fresh SD tree and build J316 from a local PAL dump."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

from cia import FILENAME, package
from prepare_disc import prepare
from stage import ROOT, REVISION

BUNDLED_PACK = ROOT / 'resources/textures.pak'
PACK_SHA = '42192cb5a34d993e2fcf7bef91224691ec432647d80a5301b4b5709946e2e059'
REFERENCE = 'bb3b0ea912d714d473f853bd5e7e022a10472fc7e16bae4da20e682b34bcf092'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build_options(parser):
    parser.add_argument('--upstream', type=Path, default=ROOT / 'work/mkdd')
    packs = parser.add_mutually_exclusive_group()
    packs.add_argument('--pack', type=Path, default=BUNDLED_PACK,
                       help='use a matching textures.pak from a different path')
    packs.add_argument('--no-pack', dest='pack', action='store_const', const=None,
                       help='skip the bundled texture pack and leave any SD copy untouched')
    parser.add_argument('--home', type=Path, help='use existing banner.bnr and icon.icn instead of disc art')
    parser.add_argument('-j', '--jobs', type=int, default=4)


def build(parser, args, workspace):
    if args.home:
        args.cia = True
        if not all((args.home / f).is_file() for f in ('icon.icn', 'banner.bnr')):
            parser.error('Missing HOME artwork')
    if args.cia:
        for tool in (['makerom'] if args.home else ['makerom', 'bannertool']):
            if not shutil.which(tool):
                parser.error('Missing ' + tool + ' in PATH')
    if not __debug__ or args.jobs < 1:
        parser.error('Use a positive job count and leave Python assertions enabled.')
    if not args.image.is_file():
        parser.error('Provide your own GM4P01 disc image.')
    if not args.upstream.is_dir():
        parser.error('Supply a doldecomp/mkdd checkout at ' + REVISION)
    if not os.environ.get('DEVKITPRO'):
        parser.error('Set DEVKITPRO first.')
    for name in ['git', 'picasso', 'arm-none-eabi-gcc', 'arm-none-eabi-g++',
                 'arm-none-eabi-ld', 'arm-none-eabi-objcopy', '3dsxtool']:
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
    program = app / 'mkdd.3dsx'
    shutil.copyfile(out / 'mkdd.3dsx', program)
    if args.pack:
        shutil.copyfile(args.pack, disc.parent / 'textures.pak')
    else:
        print('Skipping texture pack installation.')
    if args.cia:
        package(out / 'mkdd.elf', workspace / 'sd-card/cias' / FILENAME, disc, args.home)
    sha = digest(program)
    print(program, sha)
    if sha != REFERENCE:
        print('Build differs from the J316 reference. Check your SDK and compiler versions.')

    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, help='uncompressed GM4P01 ISO or GCM')
    parser.add_argument('--cia', action='store_true', help='also build a verified HOME package')
    build_options(parser)
    build(parser, parser.parse_args(), ROOT / 'work')


if __name__ == '__main__':
    main()
