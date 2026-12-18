"""Build the USA-disc WiiDS companion assets locally for MKDD3DS."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('iso', type=Path, help='Your raw GM4E01 USA ISO')
    parser.add_argument('--wiids', type=Path, required=True, help='WiiDS checkout root')
    parser.add_argument('--output', type=Path, required=True, help='Folder to receive the 3ds directory')
    parser.add_argument('--tex3ds', type=Path, default=Path('C:/devkitPro/tools/bin/tex3ds.exe'))
    args = parser.parse_args()
    with args.iso.open('rb') as disc:
        if disc.read(6) != b'GM4E01':
            parser.error('Expected a USA GM4E01 ISO')
    stage = args.wiids / 'source/experiments/mkdd-thor/design/stage_art.py'
    if not stage.is_file():
        parser.error(f'WiiDS artwork extractor missing: {stage}')
    if not args.tex3ds.is_file():
        parser.error(f'tex3ds missing: {args.tex3ds}')
    output = args.output.resolve() / '3ds/mkdd/assets/ui/companion'
    with tempfile.TemporaryDirectory(prefix='mkdd-usa-') as temp:
        art = Path(temp) / 'art'
        subprocess.run([sys.executable, str(stage.resolve()), '--iso', str(args.iso.resolve()), '--output', str(art)], check=True)
        converted = Path(temp) / 'converted'
        for name in ('import-companion-art.py', 'convert-companion-lettering.py'):
            subprocess.run([sys.executable, str(ROOT/'outputs'/name), str(art), str(converted), '--tex3ds', str(args.tex3ds.resolve())], check=True)
        output.mkdir(parents=True, exist_ok=True)
        for file in converted.iterdir():
            (output / file.name).write_bytes(file.read_bytes())
    print(f'USA companion assets generated in {output}. Merge the 3ds directory with the existing local PAL runtime installation.')


if __name__ == '__main__':
    main()
