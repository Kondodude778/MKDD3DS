#!/usr/bin/env python3
"""Correct the one verified PC-relative branch misdecoded in the PAL DOL."""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
source = root / 'work/pal-recomp/generated/recomp_031.c'
text = source.read_text(encoding='utf-8')
old = 'call_indirect(c, 0x00000060u);'
new = 'call_indirect(c, 0x800E622Cu);'
expected_context = '/* 800E61CC 48000063 */ c->lr = 0x800E61D0u; '
if text.count(expected_context + old) == 1 and text.count(old) == 1:
    source.write_text(text.replace(expected_context + old, expected_context + new), encoding='utf-8')
    print('Corrected PAL PC-relative branch: 0x800E61CC -> 0x800E622C')
elif text.count(expected_context + new) == 1:
    print('PAL PC-relative branch already corrected: 0x800E61CC -> 0x800E622C')
else:
    raise SystemExit('Expected PAL branch at 0x800E61CC was not found exactly once')
