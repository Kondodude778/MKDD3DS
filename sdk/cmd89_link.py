"""Optional pinned CPU-side PICA command encoder specialization. Original libctru stays present, public escaped/long/pressure cases return to it. Unknown environment uses stock SDK."""
from pathlib import Path as P
import os,hashlib,subprocess as sp,json,tempfile
D=P(__file__).resolve().parent;_sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def prepare(out):
 out=P(out);why=''
 try:
  t=P(os.environ['DEVKITPRO'])/'libctru';r=json.loads((D/'reviewed89.json').read_text());src=D/'cmd-fast89.c'
  for k,p in [('libctru',t/'lib/libctru.a'),('libcitro3d',t/'lib/libcitro3d.a'),('gpu_header',t/'include/3ds/gpu/gpu.h'),('os_header',t/'include/3ds/os.h'),('source',src)]:
   if _sha(p)!=r[k]:raise ValueError('unreviewed '+k)
  if sp.check_output(['arm-none-eabi-gcc','-dumpfullversion'],text=True).strip()!=r['compiler']:raise ValueError('changed compiler')
  symbols=sp.check_output(['arm-none-eabi-nm','-g','--defined-only',out/'whole.partial.o'],text=True)
  if any(l.split()[-1]in ('GPUCMD_Add','__wrap_GPUCMD_Add','__real_GPUCMD_Add')for l in symbols.splitlines()if l.split()):raise ValueError('caller already supplies SDK symbol')
  w=P(tempfile.mkdtemp(prefix='cmd89-',dir=out));obj=w/'cmd-fast89.o'
  sp.run(['arm-none-eabi-gcc','-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-O3','-D__3DS__','-I'+str(t/'include'),'-DDD_CMD89_MORE=2','-c',src,'-o',obj],check=True,stdout=sp.PIPE,stderr=sp.PIPE)
  if _sha(obj)!=r['object']:raise ValueError('unreviewed compiler output')
  receipt=dict(active=True,object=_sha(obj),stock_libctru=r['libctru'],source=r['source'],old_wrap_untouched='C3D_UpdateUniforms',new_wrap='GPUCMD_Add');(out/'cmd89-inputs.json').write_text(json.dumps(receipt,sort_keys=True))
 except (OSError,ValueError,KeyError,IndexError,sp.SubprocessError)as e:
  print('CMD89 kept unmodified SDK:',str(e));return []
 print('CMD89 applied: exact pinned single/short GPU queue encoder, same original GPU commands; installed in private link only.',json.dumps(receipt,sort_keys=True))
 return [obj,'-Wl,--wrap=GPUCMD_Add']
