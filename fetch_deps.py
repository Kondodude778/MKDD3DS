"""Check out the exact source and symbol revisions used by Drive71."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent / 'work/upstream'
DEPS = [
    ('mkdd-main', 'doldecomp/mkdd', '0c3baef1ba96867f4ebbcdde02f7a43624224a85'),
    ('mariokartdd-recomp-main', 'EthanNicholas/mariokartdd-recomp',
     'cf72dcc8e635fc4238a8d805989e1faa58a69433'),
]


def fetch(name, repo, revision):
    dest = ROOT / name
    if dest.exists():
        git = ['git', '-C', str(dest)]
        if not (dest / '.git').exists() or subprocess.check_output(
                git + ['rev-parse', 'HEAD'], text=True).strip() != revision:
            raise SystemExit(f'Expected {repo} at {revision}. Move {dest} aside first.')
        print(f'Keeping existing checkout of {repo} at {revision}')
        return
    with tempfile.TemporaryDirectory(dir=ROOT) as folder:
        checkout = Path(folder) / name
        subprocess.run(['git', 'init', '-q', str(checkout)], check=True)
        git = ['git', '-C', str(checkout)]
        subprocess.run(git + ['fetch', '--depth=1', f'https://github.com/{repo}.git',
                              revision], check=True)
        subprocess.run(git + ['checkout', '--detach', revision], check=True)
        checkout.rename(dest)


if __name__ == '__main__':
    ROOT.mkdir(parents=True, exist_ok=True)
    for dep in DEPS:
        fetch(*dep)
