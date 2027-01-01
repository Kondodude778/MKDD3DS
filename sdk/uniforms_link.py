"""V15 SDK inputs confined to this candidate build's private staging directory."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

def prepare(out):
    if not __debug__:
        raise RuntimeError('SDK object verification requires assertions')
    script = Path(__file__).with_name('zeroscan') / 'prepare_sdk.py'
    staging = Path(tempfile.mkdtemp(dir=out, prefix='i71-guard-')) / 'sdk-inputs'
    receipt = json.loads(subprocess.check_output(
        [sys.executable, '-B', script, '--out', staging, '--create-inputs'], text=True))
    if not receipt['active']:
        raise RuntimeError('Unrecognized SDK. Remove performance overlay to use stock SDK.')
    if (receipt['sdk_equivalence']['alloc_sections_identical'],
        receipt['sdk_equivalence']['alloc_section_relocation_targets_identical']) != (16,28):
        raise RuntimeError('Unverified uniforms.o layout')
    print('V15 private SDK inputs', json.dumps(receipt, sort_keys=True), flush=True)
    return [staging/'guard.o', staging/'uniforms-visible.o', '-Wl,--wrap=C3D_UpdateUniforms']
