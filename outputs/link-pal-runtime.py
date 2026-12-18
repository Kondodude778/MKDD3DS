#!/usr/bin/env python3
"""Link translated PAL objects and experimental runtime into a partial ARM object.

The result is not an executable or a CIA. Its unresolved-symbol report is a
work list, and linking it does not imply that the game can run.
"""
import os
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parent.parent
port=root/'outputs/native/recomp'
generated=root/'work/pal-recomp/generated'
include=root/'work/pal-recomp/3ds-include'
jaudio=root/'work/pal-recomp/jaudio-3ds'
out=root/'work/pal-recomp/partial-link'
out.mkdir(parents=True,exist_ok=True)
tool=Path('C:/devkitPro/devkitARM/bin')
gcc=tool/'arm-none-eabi-gcc.exe';gpp=tool/'arm-none-eabi-g++.exe';nm=tool/'arm-none-eabi-nm.exe'
objdir=root/'work/pal-recomp'/('arm-native' if os.getenv('MKDD_ARM_NATIVE')=='1' else 'arm-objects')
translated=sorted(objdir.glob('recomp_[0-9][0-9][0-9].o'))
if len(translated)!=90:raise SystemExit('Compile all 90 translated function objects first')
subprocess.run(['python',str(root/'outputs/prepare-3ds-jaudio.py')],check=True)
c_sources=['gcn_movie_decode','gcn_memory_3ds','gcn_recomp_memory','gcn_dol_loader','gcn_boot_3ds','gcn_pal_video_3ds',
           'gcn_heap_config_3ds',
           'gcn_dispatch_3ds','gcn_psq_3ds','gcn_cpu_3ds','gcn_guest_clock','gcn_guest_os_3ds','gcn_context_3ds','gcn_context_bindings','gcn_host_thread_3ds','gcn_guest_scheduler_3ds',
           'gcn_disc_3ds','gcn_di_3ds','gcn_dtk_3ds','gcn_gx_fifo','gcn_vi_3ds','gcn_exi_3ds','gcn_si_3ds','gcn_pe_3ds','gcn_mmio_3ds',
           'gcn_mmu_3ds','gcn_mmu_hooks','gcn_dsp_3ds','gcn_ai_3ds','gcn_audio_dma',
           'gcn_audio_clock','gcn_pcm','gcn_audio_mixer','gcn_audio_3ds','gcn_native_mesh','gcn_native_gpu_mesh','gcn_native_animation','gcn_pica_frames','gcn_gx_texture','gcn_gx_pica_bridge','gcn_runtime_graphics_3ds','gcn_runtime_3ds','gcn_runtime_execution','gcn_boot_log','gcn_runtime_boot_services']
cpp_sources=[port/'gcn_jaudio_bridge.cpp',port/'gcn_runtime_audio_3ds.cpp',port/'pad_3ds.cpp',jaudio/'hw/jaudio.cpp']
common=['-O1','-mcpu=mpcore','-mfloat-abi=hard','-D__3DS__','-ffunction-sections','-fdata-sections',
        '-include',str(root/'outputs/native/include/gcn_3ds_compat.h'),
        '-I',str(include),'-I',str(port),'-I',str(root/'work/upstream/gcn-recomp/runtime'),
        '-I',str(generated),'-I',str(jaudio),'-I','C:/devkitPro/libctru/include']
objects=[]
for source in [port/(name+'.c') for name in c_sources]+[generated/'recomp_table.c']+cpp_sources:
    compiler=gpp if source.suffix=='.cpp' else gcc
    target=out/(source.stem+'.o')
    optimization=['-O3'] if source.stem in {
        'gcn_pica_frames','gcn_gx_texture','gcn_gx_pica_bridge','gcn_gx_fifo',
        'gcn_movie_decode','gcn_mmio_3ds','gcn_psq_3ds','gcn_guest_clock','gcn_dispatch_3ds','gcn_memory_3ds','gcn_recomp_memory','gcn_runtime_execution','gcn_native_animation','gcn_audio_mixer','gcn_pcm','gcn_cpu_3ds'
    } else []
    subprocess.run([str(compiler),'-std=gnu++17' if source.suffix=='.cpp' else '-std=gnu11',
                    *common,*optimization,'-c',str(source),'-o',str(target)],check=True)
    objects.append(target)
shader=out/'gcn_pica_clip.shbin'
subprocess.run([str(Path('C:/devkitPro/tools/bin/picasso.exe')),
                '-o',str(shader),str(port/'gcn_pica_clip.v.pica')],check=True)
shader_data=shader.read_bytes();shader_c=out/'gcn_pica_clip_data.c'
shader_c.write_text('__attribute__((aligned(4))) const unsigned char mkdd_clip_shader_data[] = {'+
                    ','.join(map(str,shader_data))+'};\nconst unsigned int mkdd_clip_shader_size = sizeof(mkdd_clip_shader_data);\n',encoding='ascii')
shader_obj=out/'gcn_pica_clip_data.o'
subprocess.run([str(gcc),'-std=gnu11',*common,'-c',str(shader_c),'-o',str(shader_obj)],check=True)
objects.append(shader_obj)
native_shader=out/'gcn_native_course.shbin'
subprocess.run([str(Path('C:/devkitPro/tools/bin/picasso.exe')),
                '-o',str(native_shader),str(port/'gcn_native_course.v.pica')],check=True)
native_data=native_shader.read_bytes()
native_c=out/'gcn_native_course_data.c'
native_c.write_text('__attribute__((aligned(4))) const unsigned char mkdd_native_shader_data[] = {'+
                    ','.join(map(str,native_data))+'};\nconst unsigned int mkdd_native_shader_size = sizeof(mkdd_native_shader_data);\n',encoding='ascii')
native_obj=out/'gcn_native_course_data.o'
subprocess.run([str(gcc),'-std=gnu11',*common,'-c',str(native_c),'-o',str(native_obj)],check=True)
objects.append(native_obj)
driver_shader=out/'gcn_native_driver.shbin'
subprocess.run([str(Path('C:/devkitPro/tools/bin/picasso.exe')),
                '-o',str(driver_shader),str(port/'gcn_native_driver.v.pica')],check=True)
driver_data=driver_shader.read_bytes()
driver_c=out/'gcn_native_driver_data.c'
driver_c.write_text('__attribute__((aligned(4))) const unsigned char mkdd_driver_shader_data[] = {'+
                    ','.join(map(str,driver_data))+'};\nconst unsigned int mkdd_driver_shader_size = sizeof(mkdd_driver_shader_data);\n',encoding='ascii')
driver_obj=out/'gcn_native_driver_data.o'
subprocess.run([str(gcc),'-std=gnu11',*common,'-c',str(driver_c),'-o',str(driver_obj)],check=True)
objects.append(driver_obj)
combined=out/'mkdd-partial.o'
subprocess.run([str(gpp),'-r','-nostdlib',*[str(p) for p in translated+objects],'-o',str(combined)],check=True)
result=subprocess.run([str(nm),'-uC',str(combined)],check=True,capture_output=True,text=True)
report=out/'unresolved.txt'
report.write_text(result.stdout,encoding='utf-8')
print(f'Linked {len(translated)} translated objects with {len(objects)} runtime objects into a relocatable ARM object.')
print(f'Unresolved symbols: {len(result.stdout.splitlines())}; report: {report}')
print('Not executable, not a CIA, and not a playable game.')
