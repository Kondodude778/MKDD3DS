"""Recover PAL GeographyObj factory slots from the local disc and symbol list."""
from collections import Counter
from pathlib import Path
import re, struct, sys

native_factories={'TTestString':'ddNewTestString','TMapObjPool':'ddNewPool','TLensFlare':'ddNewLensFlare','TMapObjSun':'ddNewSun','TMapObjSkyShip':'ddNewSkyShip',
                  'TMapObjHanabi':'ddNewHanabi','TSMAButterflyGen':'ddNewButterfly',
                  'TSMAButterfly':'ddNewButterflyChild'}

def pal_entries(root,disc):
    dol=(disc/'sys/main.dol').read_bytes()
    symbols=(root/'work/upstream/mariokartdd-recomp-main/analysis/symbols.txt').read_text()
    names={int(addr,16):(kind,cls) for kind,cls,addr in re.findall(
        r'^(NewS|New|ExNew)<\d+(\w+)>__\d+\w+ = \.text:0x([\da-fA-F]+);',symbols,re.M)}
    # Map only the two factory ranges from the pinned US symbols into PAL.
    names={addr-(0x30 if addr<=0x801f0564 else 0x1c):entry
           for addr,entry in names.items()
           if 0x801ed4a0<=addr<=0x801f0564 or 0x8021e654<=addr<=0x8021e834}
    if len(names)!=162:raise ValueError("Unexpected factory symbols. Check the pinned revision.")
    # 801f155c numbers the slots at runtime, ignoring the initial zeroes.
    base=0x8035d128
    for i in range(18):
        off,start,size=[struct.unpack_from('>I',dol,72*k+4*i)[0] for k in range(3)]
        if start<=base and base+160*12<=start+size:break
    else:raise ValueError('PAL geography table not in DOL')
    rows=[]
    for slot in range(160):
        obj,fn=struct.unpack_from('>HxxI',dol,off+base-start+12*slot)
        kind,cls=names[fn]
        rows.append((slot,obj,kind,cls,fn))
    if len({r[1] for r in rows})!=160:raise ValueError('duplicate PAL object IDs')
    return rows

def luigi(disc):
    arc=(disc/'Course/Luigi.arc').read_bytes()
    _,head,meta=struct.unpack_from('>III',arc,4)
    count,fd,_,st=struct.unpack_from('>4I',arc,head+8)
    for i in range(count):
        flags,off,size=struct.unpack_from('>III',arc,head+fd+i*20+4)
        if flags&0x02000000:continue
        label=arc[head+st+(flags&0xffffff):head+meta].split(b'\0')[0]
        if label.endswith(b'.bol'):
            bol=arc[head+meta+off:head+meta+off+size]
            if bol[:4]!=b'0015':raise ValueError(label)
            n=struct.unpack_from('>H',bol,30)[0]
            p=struct.unpack_from('>I',bol,84)[0]
            return Counter(struct.unpack_from('>H',bol,p+i*64+36)[0] for i in range(n))
    raise ValueError('missing Luigi course BOL')

def generate(root):
    disc=root/'outputs/sd-card/3ds/mkdd/assets/disc-original'
    rows=pal_entries(root,disc)
    counts=luigi(disc)
    if counts.keys()-{row[1] for row in rows}:raise ValueError('unmapped Luigi object')
    upstream=root/'work/upstream/mkdd-main'
    headers={}
    for path in sorted((upstream/'include').rglob('*.h')):
        for cls in re.findall(r'class\s+(\w+)\s*:',path.read_text(errors='ignore')):
            headers[cls]=path.relative_to(upstream/'include')
    ctors=set()
    for path in (upstream/'src').rglob('*.cpp'):
        for cls,args in re.findall(r'^\s*(\w+)::\1\(([^)]*)\)\s*(?::|\{)',path.read_text(errors='ignore'),re.M):
            if not args or 'CrsData::SObject' in args:ctors.add((cls,bool(args)))
    includes=set()
    report=['slot\tid\ttemplate\tclass\tPAL_PC\tconstructor\tLuigi_BOL']
    slots=[]
    new=[]
    sub=[]
    for slot,obj,kind,cls,fn in rows:
        ok=cls in native_factories or (cls in headers and (cls,kind!='NewS') in ctors)
        report.append(f'{slot}\t{obj:#06x}\t{kind}\t{cls}\t{fn:#010x}\t{int(ok)}\t{counts[obj]}')
        slots.append(f'    case {obj}:return {slot}; // {cls}')
        if not ok:continue
        if cls in native_factories:
            factory=native_factories[cls]
            params='' if kind=='NewS' else 'const CrsData::SObject &'
            args='' if kind=='NewS' else 'object'
            includes.add(f'GeographyObj *{factory}({params});')
            (sub if kind=='NewS' else new).append(f'    case {slot}:p={factory}({args});break;')
            continue
        includes.add(f'#include "{headers[cls]}"')
        # PAL NewS ignores r3 and invokes the default constructor.
        if kind=='NewS':sub.append(f'    case {slot}:p=new {cls}();break;')
        else:new.append(f'    case {slot}:p=new {cls}(object);break;')
    path=root/'work/reports/geo-factory.tsv'
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text('\n'.join(report)+'\n')
    return '\n'.join(['// Generated from the PAL object registry. Missing constructors stay unavailable.',
        '#include "Sato/GeographyObj.h"',*sorted(includes),
        'int ddGeoSlot(unsigned id){','    switch(id){',*slots,'    default:return -1;','    }','}',
        'GeographyObj *ddGeoCreateSub(unsigned id){','    GeographyObj *p;int slot=ddGeoSlot(id);',
        '    switch(slot){',*sub,'    default:return nullptr;','    }','    if(p)p->_110=slot;','    return p;','}',
        'GeographyObj *ddGeoCreate(unsigned id,const CrsData::SObject &object){',
        '    GeographyObj *p;int slot=ddGeoSlot(id);','    switch(slot){',*new,
        '    default:return ddGeoCreateSub(id);','    }','    if(p)p->_110=slot;','    return p;','}',''])

if __name__=='__main__':
    Path(sys.argv[1]).write_text(generate(Path(__file__).resolve().parents[3]))
