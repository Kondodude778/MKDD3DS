"""Private terminal J153 stage. Apply install(src_arm) after original stages. AFTER upload137.prepare and every legacy SDK substage, pass prepare(out,uniform_inputs) into the original link."""
from pathlib import Path
import hashlib,json,os,shutil,subprocess as sp,tempfile
D=Path(__file__).resolve().parent
def h(b):return hashlib.sha256(b).hexdigest()
def sh(p):return h(Path(p).read_bytes())
def ck(ok,why):
 if not ok:raise ValueError(why)
def install(stage):
 s=Path(stage);data=json.loads((D/'patch.json').read_text());inputs={f:(s/f).read_bytes()for f in data}
 if all(h(inputs[f])==c['output']for f,c in data.items()):return
 outs={}
 for f,c in data.items():
  ck(h(inputs[f])==c['input'],'pipe154: exact J153 (both srcs) required: '+f)
  lines=inputs[f].decode('latin1').splitlines(True);output=[];prev=0
  for _,a,b,before,after in c['script']:
   ck(prev<=a<=b and lines[a:b]==before,'pipe154: hunk '+f)
   output.extend(lines[prev:a]);output.extend(after);prev=b
  output.extend(lines[prev:]);outs[f]=''.join(output).encode('latin1');ck(h(outs[f])==c['output'],'pipe154: output '+f)
 for f,b in outs.items():(s/f).write_bytes(b)
def prepare(out,inputs):
 vals=list(inputs);o=Path(out);q=o/'pipe154-sdk';q.mkdir(exist_ok=True);tag='-Wl,--wrap=C3D_UpdateUniforms'
 ck(vals.count(tag)==1,'pipe154: requires original wrapper exactly once')
 legacyhash='4d96839577e73269f5f2724d08ac6421097a807f2ba0c8969de66596873d1b29';fasthash='a7b3bce72fb8d04f49036ec838b1941880f688af62d50fc0338a3af5570b4139'
 seeds=[i for i,x in enumerate(vals)if Path(x).name=='submit.o'];old=[i for i,x in enumerate(vals)if Path(x).name=='sparse153-legacy.o'];fast=[i for i,x in enumerate(vals)if Path(x).name=='sparse153-fast.o']
 if not seeds:
  ck(len(old)==1 and len(fast)==1 and sh(vals[old[0]])==legacyhash and sh(vals[fast[0]])==fasthash,'pipe154: absent, partial or wrong SDK override');return vals
 ck(len(seeds)==1 and not old and not fast and sh(vals[seeds[0]])=='a42924106733be6452910453c939ba8852bfd1c195544be91fa9f74b00178f28','pipe154: pinned original upload137 submit.o')
 inc=Path(os.environ['DEVKITPRO'])/'libctru';ck(sh(inc/'lib/libctru.a')=='5e72cd24512b57908545e928cf0a1c1affbb8535f97773d7007be8f10f0e02bc' and sh(inc/'lib/libcitro3d.a')=='3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a','pipe154: pinned SDK required')
 ck(sh(D/'sparse153.c')=='93ac0085ae00124e5b3f483153aea9fe35acb3359de76089cb528038bd2c1b7b','pipe154 source guard')
 with tempfile.TemporaryDirectory(dir=q)as tn:
  t=Path(tn);x=t/'sparse153-legacy.o';y=t/'sparse153-fast.o'
  sp.run(['arm-none-eabi-objcopy','--redefine-sym','__wrap_C3D_UpdateUniforms=ddLegacyUniform153',vals[seeds[0]],x],check=True)
  sp.run(['arm-none-eabi-gcc','-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-O3','-fno-tree-loop-distribute-patterns','-D__3DS__','-I'+str(inc/'include'),'-c',D/'sparse153.c','-o',y],check=True)
  ck(sh(x)==legacyhash and sh(y)==fasthash,'pipe154: SDK object byte mismatch');os.replace(x,q/x.name);os.replace(y,q/y.name)
 vals[seeds[0]]=str(q/'sparse153-legacy.o');vals.append(str(q/'sparse153-fast.o'));return vals
