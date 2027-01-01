"""Optional *candidate* local SDK link inputs only. Never updates SDK or release. Unknown layout returns an explicit no-optimization plan. Not a release authorization."""
import argparse,sys,json,hashlib,subprocess as sp,os
from pathlib import Path
from pin import expose,DK_C,DK_CTR
def main():
 q=argparse.ArgumentParser(description=__doc__);q.add_argument('--out',required=True,type=Path);q.add_argument('--sdk',type=Path,default=Path(os.environ['DEVKITPRO'])/'libctru');q.add_argument('--create-inputs',action='store_true');a=q.parse_args();src=Path(__file__).with_name('clean.inc');L=a.sdk/'lib';sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();base={'recommended_on_unrecognized_layout':'Leave default -lcitro3d -lctru and no --wrap, no private object and no new guard object.', 'mutates_sdk':False}
 if not all((L/n).is_file()and sha(L/n)==v for n,v in [('libcitro3d.a',DK_C),('libctru.a',DK_CTR)]): print(json.dumps(dict(**base,active=False,reason='unrecognized SDK; retain original program')));return
 if sha(src)!='18c5bc1f00739a58af966a4d627fa4878523a5346b88aa80061450841c65f546':sys.exit('Guard changed. Keep original SDK; explicit new numerical certification required.')
 d=a.out.resolve();plan={'before_sdk_archives':[str(d/'guard.o'),str(d/'uniforms-visible.o')],'link_add':'-Wl,--wrap=C3D_UpdateUniforms','keep_original_libs':['-lcitro3d','-lctru'],'expected_one_each':['__wrap_C3D_UpdateUniforms','C3D_UpdateUniforms','C3Di_ShaderFVecData']}
 if not a.create_inputs:print(json.dumps(dict(**base,active=False,dry=True,candidate_plan=plan)));return
 d.mkdir(parents=True,exist_ok=False);obj,e=expose(d,L);assert obj==d/'uniforms-visible.o'
 sp.run(['arm-none-eabi-gcc','-x','c','-O2','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-ffunction-sections','-fdata-sections','-D__3DS__','-DDD_DOCUMENTED_UNIFORM_LAYOUT=0x6201','-std=gnu11','-I'+str(a.sdk/'include'),'-c',src,'-o',d/'guard.o'],check=True);print(json.dumps(dict(**base,active=True,local_link_plan=plan,guard_object=sha(d/'guard.o'),sdk_equivalence=e),indent=1))
if __name__=='__main__':main()
