"""List empty method bodies in staged race sources and flag linked names.

Presence in the ELF is not evidence that a method ran. Overloads share a
name. Inlined methods, comment-only bodies, constructors and missing
translation units are outside this conservative inventory.
"""
import os
from pathlib import Path
import re
import subprocess
out=Path(os.environ.get('MKDD_WHOLE_BUILD',Path(__file__).resolve().parents[3]/'work/native-build'))
sources=out/'src-arm/src'
nm=subprocess.check_output(['arm-none-eabi-nm','-C','--defined-only',out/'whole.elf'],text=True)
linked=set()
for symbol in re.findall(r'^[0-9a-fA-F]+ [TtWw] ([^()]+)\(',nm,re.M):
    linked.add('::'.join(symbol.split('::')[-2:]))
body=re.compile(r'^[ \t]*([\w:*&]+(?:[ \t]+[\w:*&]+)*)[ \t]+(\w+::\w+)\([^;{}()]*\)\s*(?:const)?\s*\{\s*\}',re.M)
print('file\tline\tmethod\treturn_type\tlinked_name')
for path in sorted(sources.rglob('*.cpp')):
    if path.name.startswith('._') or path.parent.name not in {'Yamamoto','Kameda','Inagaki','Kawano','Kaneshige','Sato'}:continue
    src=path.read_text()
    for match in body.finditer(src):
        ty,name=match.groups()
        line=1+src.count(chr(10),0,match.start())
        print(path.relative_to(sources),line,name,ty,int(name in linked),sep='\t')
