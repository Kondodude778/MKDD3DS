"""Check the unpacked J316 sources without a disc, SDK or upstream checkout."""
from hashlib import sha256
from pathlib import Path
import re
from stage import ROOT, SOURCES, UNITS


def check():
    files = {file.relative_to(ROOT / 'port').as_posix(): file
             for file in (ROOT / 'port').rglob('*')
             if file.is_file() and not file.name.startswith('._')}
    expected = {name for name, (kind, _) in SOURCES.items() if kind == 'port'}
    problems = []
    origins = {origin for origin, digest in SOURCES.values()}
    if origins != {'upstream', 'port', 'disc', 'picasso', 'patch'}:
        problems.append('Unexpected source origin')
    for name, (origin, _) in SOURCES.items():
        path = Path(name)
        if path.is_absolute() or '..' in path.parts:
            problems.append(f'Invalid manifest path {name}')
    for name in sorted(expected ^ files.keys()):
        problems.append(f'Unmatched port path {name}')
    for name in sorted(expected & files.keys()):
        if sha256(files[name].read_bytes()).hexdigest() != SOURCES[name][1]:
            problems.append(f'Changed port file {name}')
    patches = set()
    for patch in (ROOT / 'patches').glob('*.patch'):
        if patch.name.startswith('._'):
            continue
        for line in patch.read_bytes().splitlines():
            if line.startswith(b'+++ after/'):
                patches.add(line[10:].decode())
    for name in sorted(patches ^ {k for k, v in SOURCES.items() if v[0] == 'patch'}):
        problems.append(f'Unmatched patch {name}')
    if len(UNITS) != 688 or len(set(UNITS)) != len(UNITS) or set(UNITS) - SOURCES.keys():
        problems.append('Unexpected compilation unit list')
    for doc in [ROOT / 'README.md', ROOT / 'NOTICE.md', *(ROOT / 'docs').glob('*.md')]:
        if doc.name.startswith('._'):
            continue
        for url in re.findall(r'\]\(([^)]+)\)', doc.read_text()):
            if not url.startswith('https://') and not (doc.parent / url).exists():
                problems.append(f'Broken link {doc.name} -> {url}')
    if problems:
        raise SystemExit('\n'.join(problems))
    print(f'{len(files)} port sources, {len(patches)} patched paths, {len(UNITS)} compilation units')


if __name__ == '__main__':
    check()
