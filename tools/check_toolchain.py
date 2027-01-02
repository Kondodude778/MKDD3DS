"""Check the release toolchain without a disc, build directory or SD card."""
import gzip
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import zlib

ROOT = Path(__file__).resolve().parents[1]
SDK = json.loads((ROOT / 'sdk/reviewed89.json').read_text())
PICASSO = '2.7.2'
TOOLS = '1.3.1-3'
# 3dsxtool has no version flag. This exact reference file also works in
# relocated SDKs that no longer have a local pacman database.
REFERENCE_3DSXTOOL = 'aa6e131971b843369978d9cc3b84bc89e7b274223ee8ccad0438c1131c3f8bb2'


def executable(name):
    path = shutil.which(name)
    if not path:
        raise ValueError(f'{name} missing from PATH')
    return Path(path).resolve()


def version(name, pattern):
    path = executable(name)
    result = subprocess.run([str(path), '--version'], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, encoding='utf-8', errors='replace',
                            timeout=10, check=True)
    match = re.search(pattern, result.stdout)
    if not match:
        raise ValueError(f'unrecognized output from {path}: {result.stdout[:120].strip()}')
    return match[1]


def package_version(tool, databases):
    # Match the file on PATH, even when several devkitPro installs coexist.
    digest = sha256(tool.read_bytes()).hexdigest()
    if digest == REFERENCE_3DSXTOOL:
        return TOOLS
    seen = []
    for db in databases:
        for folder in db.glob('3dstools-*'):
            if not folder.is_dir():
                continue
            desc = (folder / 'desc').read_text(encoding='utf-8')
            record = re.search(r'^%VERSION%\n(\S+)', desc, re.MULTILINE)
            if not record:
                continue
            release = record[1]
            seen.append(release)
            with gzip.open(folder / 'mtree', 'rt', encoding='utf-8') as entries:
                for line in entries:
                    fields = line.split()
                    if (fields and fields[0].rsplit('/', 1)[-1] in ('3dsxtool', '3dsxtool.exe')
                            and 'sha256digest=' + digest in fields):
                        return release
    detail = 'no 3dstools package record' if not seen else 'file differs from installed package ' + ', '.join(seen)
    raise ValueError(f'{tool}: {detail}. Check PATH and the devkitPro installation.')


def check_toolchain():
    if not os.environ.get('DEVKITPRO'):
        raise SystemExit('Set DEVKITPRO to your devkitPro directory. See docs/BUILD.md.')
    root = Path(os.environ['DEVKITPRO'])
    databases = [prefix / 'var/lib/pacman/local' for prefix in
                 (root / 'pacman', root / 'msys2', root, Path('/'))]
    errors = []

    def check(name, expected, read):
        try:
            found = read()
            if found != expected:
                errors.append(f'{name}: expected {expected}, found {found}')
        except (OSError, EOFError, zlib.error, ValueError, subprocess.SubprocessError) as exc:
            errors.append(f'{name}: expected {expected}, could not verify ({exc})')

    for name in ('arm-none-eabi-gcc', 'arm-none-eabi-g++'):
        check(name, SDK['compiler'], lambda name=name: version(name, r'\(devkitARM\)\s+(\S+)'))
    check('picasso', PICASSO, lambda: version('picasso', r'^picasso\s+(\S+)'))
    check('3dsxtool (3dstools)', TOOLS, lambda: package_version(executable('3dsxtool'), databases))
    for label, key, file in (
        ('libctru 2.7.0-1', 'libctru', 'lib/libctru.a'),
        ('libctru GPU header', 'gpu_header', 'include/3ds/gpu/gpu.h'),
        ('libctru OS header', 'os_header', 'include/3ds/os.h'),
        ('Citro3D 1.7.1-2', 'libcitro3d', 'lib/libcitro3d.a'),
    ):
        path = root / 'libctru' / file
        check(label + ' SHA-256', SDK[key], lambda path=path: sha256(path.read_bytes()).hexdigest())
    if errors:
        raise SystemExit('Toolchain verification failed. Check DEVKITPRO and PATH (docs/BUILD.md).\n'
                         + '\n'.join(errors))


if __name__ == '__main__':
    check_toolchain()
    print('Release toolchain verified.')
