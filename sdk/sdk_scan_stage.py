"""Build a checked, isolated SDK object for this one 3DSX. If anything is unfamiliar leave original link untouched."""
from pathlib import Path as P
import hashlib,json,struct,subprocess,tempfile
from elftools.elf.elffile import ELFFile
D=P(__file__).resolve().parent
def sha(b):return hashlib.sha256(b).hexdigest()
def check(ok,msg):
 if not ok:raise ValueError(msg)
def patch(src,out):
 check(src.resolve()!=out.resolve(),'refuse to edit input object');rev=json.loads((D/'scan_review.json').read_text());original=src.read_bytes();check(sha(original)==rev['sdk_object'] and sha((D/'scan_rows.S').read_bytes())==rev['patch_assembly'],'unpinned SDK/assembly')
 sec='.text.C3D_UpdateUniforms'
 with src.open('rb')as fd:
  e=ELFFile(fd);check(e.elfclass==32 and e.little_endian and e['e_type']=='ET_REL'and e['e_machine']=='EM_ARM'and e['e_phnum']==0 and e['e_shentsize']==40,'unsupported object format')
  text=e.get_section_by_name(sec);tab=e.get_section_by_name('.symtab');dirty=e.get_section_by_name('.bss.C3D_FVUnifDirty');ever=e.get_section_by_name('.bss.C3Di_FVUnifEverDirty');check(all(x and x['sh_addralign']>=4 and x['sh_size']==192 for x in (dirty,ever)),'flag array layout')
  start=text['sh_offset'];size=text['sh_size'];end=start+size;so=e['e_shoff'];raw=text.data()
  check(size==0x290 and end<so and sha(raw)==rev['source_before'] and struct.unpack_from('<4I',raw,0x74)==(0xe7d62005,0xe3520000,0x02855001,0x0afffff9) and struct.unpack_from('<I',raw,0x100)[0]==0xe1a00003,'source opcodes')
  rels=[];rr=e.get_section_by_name('.rel'+sec)
  for x in rr.iter_relocations():
   sym=tab.get_symbol(x['r_info_sym']);name=sym.name or e.get_section(sym['st_shndx']).name;rels.append([x['r_offset'],x['r_info_type'],name])
  check(rels==rev['relocations'] and not any(pos in (0x80,0x100)for pos,_,_ in rels),'unexpected relocation')
  align=max(x['sh_addralign']or 1 for x in e.iter_sections());check(align in (4,8,16,32,64),'section alignment')
  loc=[(x.name,x['sh_offset'])for x in e.iter_sections()];idx=e.get_section_index(sec);target=[j for j,q in enumerate(tab.iter_symbols())if q.name=='C3D_UpdateUniforms'];check(len(target)==1 and tab.get_symbol(target[0])['st_size']==size,'function extent')
  sympos=tab['sh_offset']+target[0]*tab['sh_entsize']+8
 with tempfile.TemporaryDirectory(dir=out.parent)as tmp:
  t=P(tmp);obj=t/'scan.o';blob=t/'scan.bin';subprocess.run(['arm-none-eabi-as','-mcpu=mpcore',str(D/'scan_rows.S'),'-o',obj],check=True)
  subprocess.run(['arm-none-eabi-objcopy','--dump-section','.text.dd_local_scan='+str(blob),obj],check=True);b=blob.read_bytes()
  with obj.open('rb')as f:
   oe=ELFFile(f);check(not any(x['sh_type']in ('SHT_REL','SHT_RELA')and x['sh_size']for x in oe.iter_sections()),'unexpected external reference in private helper')
  check(len(b)>size and struct.unpack_from('<I',b,0x80)[0]>>24==0x0a and struct.unpack_from('<I',b,0x100)[0]>>24==0xea,'new branch guard')
  data=raw[:0x80]+b[0x80:0x84]+raw[0x84:0x100]+b[0x100:0x104]+raw[0x104:]+b[size:]
  inc=(len(data)-size+align-1)&~(align-1);new=bytearray(original[:start]+data+b'\0'*(inc+size-len(data))+original[end:]);struct.pack_into('<I',new,32,so+inc)
  for j,(n,oldoff)in enumerate(loc):
   off=so+inc+40*j
   if oldoff>=end:struct.pack_into('<I',new,off+16,oldoff+inc)
   if j==idx:struct.pack_into('<I',new,off+20,len(data))
  struct.pack_into('<I',new,sympos+(inc if sympos>=end else 0),len(data))
  check(sha(new)==rev['post_object'],'unexpected exact postimage');out.write_bytes(new)
 return out
def prepare(out,inputs):
 args=list(inputs);objs=[(i,P(x))for i,x in enumerate(args)if P(x).name=='uniforms-visible.o'];guards=[P(x)for x in args if P(x).name=='guard.o']
 if len(objs)!=1 or len(guards)!=1 or '-Wl,--wrap=C3D_UpdateUniforms'not in args or '-Wl,--wrap=GPUCMD_Add'not in args:
  print('SDKSCAN97 kept original: unmatched established guarded SDK inputs');return args
 try:
  rev=json.loads((D/'scan_review.json').read_text());check(sha(guards[0].read_bytes())==rev['guard_object'],'wrapper changed');i,orig=objs[0];directory=P(tempfile.mkdtemp(dir=P(out),prefix='sdk-scan97-'));dest=directory/'uniforms-scan97.o';patch(orig,dest);args[i]=dest
 except (OSError,ValueError,KeyError,struct.error,subprocess.SubprocessError) as exc:
  print('SDKSCAN97 kept original:',exc);return list(inputs)
 print('SDKSCAN97 applied: pinned private SDK flag scanning/bookkeeping only; original GPUCMD calls and dirty order retained, sha256',rev['post_object']);return args
