#!/usr/bin/env python3
"""Copy selected generated functions unchanged for a host integration test."""
import re
from pathlib import Path
root=Path(__file__).resolve().parent.parent
src=(root/'work/pal-recomp/generated/recomp_000.c').read_text()
functions=[]
for name in ('fn_80003140','fn_8000314C','fn_800032B0'):
    match=re.search(r'void '+name+r'\(CPU\* c\) \{\n.*?\n\}',src,re.S)
    if not match:raise ValueError('Translated function missing: '+name)
    functions.append(match.group())
out=root/'work/pal-recomp/translated-function-test.c'
out.write_text('#include "recomp.h"\n'+ '\n'.join(functions)+'\n',encoding='utf-8')
print('Prepared unchanged translated functions for a host integration test')
