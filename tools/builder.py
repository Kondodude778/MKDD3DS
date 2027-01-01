"""Compile from source and write the game and extracted data to a selected 3DS SD."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from from_disc import ROOT, build, build_options
from cia import FILENAME
from sd_install import card_root, install


def choose(folder):
    title = 'Select the root of the 3DS SD card' if folder else 'Select your PAL GM4P01 ISO or GCM'
    if sys.platform == 'darwin':
        kind = 'folder' if folder else 'file'
        result = subprocess.run(['osascript', '-e', f'POSIX path of (choose {kind} with prompt "{title}")'],
                                text=True, capture_output=True)
        if result.returncode:
            raise SystemExit(result.stderr.strip() or 'Cancelled.')
        name = result.stdout.rstrip('\n')
    else:
        try:
            import tkinter as tk
            from tkinter import filedialog
            try:
                root = tk.Tk()
            except tk.TclError as exc:
                raise RuntimeError('No display') from exc
            root.withdraw()
            dialog = filedialog.askdirectory if folder else filedialog.askopenfilename
            name = dialog(title=title)
            root.destroy()
        except (ImportError, RuntimeError):
            name = input(title + ' (path) ').strip()
    if not name:
        raise SystemExit('Cancelled.')
    return Path(name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', nargs='?', type=Path)
    parser.add_argument('--sd', type=Path, help='root of an initialized 3DS card')
    parser.add_argument('--yes', action='store_true', help='confirm an explicit --sd path')
    build_options(parser)
    local = ROOT / 'local'
    if (local / 'textures.pak').is_file():
        parser.set_defaults(pack=local / 'textures.pak')
    args = parser.parse_args()
    if args.yes and (not args.sd or not args.image):
        parser.error('--yes requires both an image and --sd')
    args.image = (args.image or choose(False)).resolve(strict=True)
    card = card_root(args.sd or choose(True))
    device = card.stat().st_dev
    if (ROOT / 'work').resolve().is_relative_to(card):
        parser.error('The work directory must stay outside the card.')
    if not args.image.is_file():
        parser.error('Select a raw PAL ISO or GCM.')
    args.cia = True
    if not args.home and (local / 'home').is_dir():
        args.home = local / 'home'
    print('Image:', args.image, '\nCard:', card, '\nTexture pack:', args.pack or 'none (keep existing)')
    print('Build both launch formats, extract PAL data and update this card. Saves are untouched.')
    if not args.yes and input('Continue [y/N]? ').strip().lower() not in ('y', 'yes'):
        raise SystemExit('Cancelled. Nothing written.')
    work = ROOT / 'work'
    work.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='compile-', dir=work) as tmp:
        tmp = Path(tmp)
        files = build(parser, args, tmp)
        tree = tmp / 'sd-card'
        output = Path(tempfile.mkdtemp(prefix='J316-', dir=work))
        for src in (tree / 'cias' / FILENAME, tree / '3ds/mkdd/mkdd.3dsx'):
            shutil.copyfile(src, output / src.name)
        print('New build:', output, flush=True)
        if card_root(card).stat().st_dev != device:
            raise RuntimeError('SD changed during compilation.')
        install(tree, files, card, output / 'backup')
    print('Done. Eject the card safely. Install cias/' + FILENAME + ' on the console to use HOME.')


if __name__ == '__main__':
    main()
