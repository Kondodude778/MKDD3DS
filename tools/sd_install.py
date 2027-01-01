"""Write only verified J316 assets and executables. Keep backups off the SD."""
from hashlib import sha256
import os
from pathlib import Path
import shutil
import tempfile

from cia import FILENAME, check_cia
from from_disc import ROOT, PACK_SHA
from prepare_disc import verify_files


def digest(path):
    h = sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024*1024), b''):
            h.update(block)
    return h.hexdigest()


def card_root(path):
    root = path.resolve(strict=True)
    if (not root.is_dir() or root in (Path.home(), Path('/').resolve())
            or ROOT.is_relative_to(root) or root.is_relative_to(ROOT)
            or not ((root / 'Nintendo 3DS').is_dir() or (root / 'boot.firm').is_file())):
        raise ValueError('Choose the SD root containing Nintendo 3DS or boot.firm, outside the source tree.')
    return root


def safe_path(root, rel):
    if rel.is_absolute() or '..' in rel.parts:
        raise ValueError(f'Unsafe path {rel}')
    p = root
    for part in rel.parts:
        p = p / part
        if p.is_symlink() or (hasattr(p, 'is_junction') and p.is_junction()):
            raise ValueError(f'Refusing redirected SD path {p}')
    if p.exists() and not p.is_file():
        raise ValueError(f'Expected regular file at {p}')
    return p


def copy_verified(src, dst, expected):
    dst.parent.mkdir(parents=True, exist_ok=True)
    with src.open('rb') as inp, dst.open('xb') as out:
        shutil.copyfileobj(inp, out, 1024*1024)
        out.flush()
        os.fsync(out.fileno())
    if digest(dst) != expected:
        raise IOError(f'Copy verification failed for {dst}')


def plan(tree, files, card):
    verify_files(files)
    app = Path('3ds/mkdd')
    prefix = Path('3DS/mkdd') if (card / '3DS').exists() else app
    if (card / '3ds').exists() and not (card / '3ds').samefile(card / prefix.parts[0]):
        raise ValueError('Conflicting 3ds and 3DS folders')
    disc = Path('assets/disc-original')
    for row in files:
        rel = disc / row['path']
        yield tree / app / rel, prefix / rel, row['sha256']
    for name in ('boot.bin', 'fst.bin', 'main.dol'):
        rel = disc / 'sys' / name
        src = tree / app / rel
        yield src, prefix / rel, digest(src)
    pack = Path('assets/textures.pak')
    if (tree / app / pack).exists():
        yield tree / app / pack, prefix / pack, PACK_SHA
    cia = Path('cias') / FILENAME
    check_cia(tree / cia)
    yield tree / cia, cia, digest(tree / cia)
    program = tree / app / 'mkdd.3dsx'
    with program.open('rb') as stream:
        if stream.read(4) != b'3DSX':
            raise ValueError('Invalid 3DSX header')
    # Keep an existing launcher name. Update both if both already exist.
    names = [n for n in ('whole.3dsx', 'mkdd.3dsx') if (card / prefix / n).exists()]
    for name in names or ['whole.3dsx']:
        yield program, prefix / name, digest(program)


def install(tree, files, card, backup):
    card = card_root(card)
    changes = []
    kept = 0
    for src, rel, expected in plan(tree, files, card):
        dst = safe_path(card, rel)
        prior = digest(dst) if dst.exists() else None
        if prior == expected:
            kept += 1
        else:
            changes.append((src, rel, expected, prior))
    print(f'{len(changes)} files to write, {kept} unchanged', flush=True)
    if not changes:
        return
    needed = sum(src.stat().st_size for src, *_ in changes)
    if shutil.disk_usage(card).free < needed + 32*1024**2:
        raise OSError('Insufficient SD space for staging')
    if backup.resolve().is_relative_to(card):
        raise ValueError('Backups must be outside the card')
    backup.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory(prefix='.mkdd-', dir=card) as folder:
        tmp = Path(folder)
        for i, (src, rel, expected, prior) in enumerate(changes, 1):
            if prior is not None:
                copy_verified(card / rel, backup / rel, prior)
            copy_verified(src, tmp / rel, expected)
            if i % 25 == 0 or i == len(changes):
                print(f'Checked {i}/{len(changes)}', flush=True)
        done = []
        try:
            for src, rel, expected, prior in changes:
                dst = safe_path(card, rel)
                dst.parent.mkdir(parents=True, exist_ok=True)
                if (digest(dst) if dst.exists() else None) != prior:
                    raise IOError(f'Card changed while staging {rel}')
                os.replace(tmp / rel, dst)
                done.append((rel, prior))
        except BaseException:
            errors = []
            for rel, prior in reversed(done):
                try:
                    if prior is None:
                        (card / rel).unlink()
                    else:
                        copy_verified(backup / rel, tmp / rel, prior)
                        os.replace(tmp / rel, card / rel)
                except OSError:
                    errors.append(str(rel))
            if errors:
                raise IOError(f'Restore {errors} from {backup}')
            raise
    print('Previous versions of replaced files:', backup)
