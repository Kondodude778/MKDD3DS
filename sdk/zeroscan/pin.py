"""Expose the original SDK's constant-dirty flag READ-ONLY to our code. This changes ONE symbol's binding on a private copy; every initialized executable/data section and every BSS size must be byte-identical. Never modify libcitro3d.a. Unknown SDK => no optimization."""
from pathlib import Path
import subprocess as sp,hashlib
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
DK_C='3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a'
DK_CTR='5e72cd24512b57908545e928cf0a1c1affbb8535f97773d7007be8f10f0e02bc'
sha=lambda x:hashlib.sha256(x).hexdigest()
def expose(d,libdir):
 d=Path(d);libdir=Path(libdir);libs={k:sha((libdir/k).read_bytes())for k in ('libcitro3d.a','libctru.a')};assert libs=={'libcitro3d.a':DK_C,'libctru.a':DK_CTR},'Unknown SDK; retain official path'
 raw=sp.check_output(['arm-none-eabi-ar','p',libdir/'libcitro3d.a','uniforms.o']);orig=d/'private-input.o';new=d/'uniforms-visible.o';orig.write_bytes(raw)
 def info(p):
  with p.open('rb')as f:
   e=ELFFile(f);sym=e.get_section_by_name('.symtab').get_symbol_by_name('C3Di_ShaderFVecData');assert len(sym)==1 and sym[0]['st_size']==24
   code={s.name:(s['sh_size'],s['sh_addralign'],s['sh_flags'],None if s['sh_type']=='SHT_NOBITS'else sha(s.data()))for s in e.iter_sections()if s['sh_flags']&2}
   assert code['.bss.C3Di_ShaderFVecData'][0]==24 and code['.bss.C3D_FVUnifDirty'][0]==192 and code['.bss.C3D_IVUnifDirty'][0]==8 and code['.bss.C3D_BoolUnifsDirty'][0]==2
   reloc=[]
   for sec in e.iter_sections():
    if not isinstance(sec,RelocationSection):continue
    trg=e.get_section(sec['sh_info']);tab=e.get_section(sec['sh_link'])
    if not trg['sh_flags']&2:continue
    for fix in sec.iter_relocations():
     atom=tab.get_symbol(fix['r_info_sym']);idx=atom['st_shndx'];target=e.get_section(idx).name if isinstance(idx,int)else str(idx)
     reloc.append((trg.name,fix['r_offset'],fix['r_info_type'],atom.name,target,atom['st_value'],fix.entry.get('r_addend',None)))
   return sym[0]['st_info']['bind'],code,sorted(reloc)
 before,sec,rel=info(orig);assert before=='STB_LOCAL'
 sp.run(['arm-none-eabi-objcopy','--globalize-symbol=C3Di_ShaderFVecData',orig,new],check=True);after,sec2,rel2=info(new);assert after=='STB_GLOBAL'and sec==sec2 and rel==rel2
 return new,dict(original_archive_hashes=libs,actual_input_object=sha(raw),alloc_sections_identical=len(sec),alloc_section_relocation_targets_identical=len(rel),private_object_after_visibility_change=sha(new.read_bytes()),changed_binding='C3Di_ShaderFVecData LOCAL->GLOBAL (read-only reader; SDK remains sole writer)')
