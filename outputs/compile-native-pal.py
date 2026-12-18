"""Rebuild the PAL translation units with ARM11 specializations into an isolated staging directory."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess,os,sys,time
from arm_lower import lower
root=Path(__file__).resolve().parents[1]
os.chdir(root)
pal=Path('work/pal-recomp')
src=pal/'generated'
out=pal/'arm-native'
out.mkdir(exist_ok=True)
gcc=Path('C:/devkitPro/devkitARM/bin/arm-none-eabi-gcc.exe')
flags=['-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-fwrapv',
    '-include','outputs/native/include/gcn_3ds_compat.h','-include','outputs/native/recomp/mkdd_arm_guest.h',
    '-Iwork/pal-recomp/3ds-include','-Ioutputs/native/recomp','-Iwork/upstream/gcn-recomp/runtime','-Iwork/pal-recomp/generated']
def compile_unit(i):
    stem=f'recomp_{i:03}'
    started=time.monotonic()
    # Inject native calls in staging only. Regenerating PAL sources is safe.
    source=src/(stem+'.c')
    hooks={
        0: ('mkdd_fill_arm.h',{'80003488':'mkdd_fast_fill(c)'}),
        18: ('mkdd_palette_arm.h',{'800774CC':'mkdd_palette_pair(c)'}),
        11: ('mkdd_packet_arm.h',{'80050078':'mkdd_material_draw(c)','800507A0':'mkdd_packet_draw(c)'}),
        13: ('mkdd_joint_arm.h',{'8005C63C':'mkdd_joint_walk(c)'}),
        5: ('mkdd_math34_guest.h','mkdd_ui_arm.h',{'80029BB0':'mkdd_pane_matrix(c)'}),
        26: ('mkdd_rotation_arm.h',{'800A9988':'mkdd_rotate_axis(c)'}),
        15: ('mkdd_shape_arm.h',{'80067A64':'mkdd_shape_xf(c,4,4)','80067AE8':'mkdd_shape_xf(c,3,4)','80067B58':'mkdd_shape_xf(c,3,3)'}),
        19: ('mkdd_shape_arm.h',{'80079290':'mkdd_clean_list(c)'}),
        28: ('mkdd_shape_arm.h',{'800BD280':'mkdd_shape_array(c)'}),
    }
    code,stats=lower(source.read_text())
    if i==0:
        code=code.replace('uint64_t now=g_vcount,limit=g_vlimit;', 'uint64_t now=mkdd_guest_edge_count(),limit=g_vlimit;')
        code=code.replace('g_vcount=now+n;', 'mkdd_guest_advance_edges(n);')
    if i==38:
        # Restore guest draws to their original display. Draw the independent
        # companion only at the established race HUD entry point.
        code=code.replace('    int map_bottom = mkdd_pica_begin_bottom_map();','    extern void mkdd_draw_companion(unsigned);\n    mkdd_race_hud(1);')
        code=code.replace('    if (map_bottom) mkdd_pica_end_bottom_ui();','    mkdd_race_hud(0);\n    mkdd_draw_companion(c->r[13]);')
    if i in (39,41):
        code=code.replace('    int bottom = mkdd_pica_begin_bottom_ui();','')
        code=code.replace('    if (bottom) mkdd_pica_end_bottom_ui();','')
    if i in (42,43):
        code=code.replace('    mkdd_pica_mirror_menu_background(1);','')
        code=code.replace('    mkdd_pica_mirror_menu_background(0);','')
    if i==43:
        # Course::drawBase finishes the model-view matrix at this exact PAL
        # instruction. Render from the global camera and bypass the translated
        # material traversal only after successful native submission.
        point='/* 8017AC88 386100A4 */'
        if code.count(point)!=1:raise ValueError('PAL course draw layout changed')
        code=code.replace('mkdd_native_course_scope=1;', 'mkdd_native_course_scope=0;')
        code=code.replace(point,'extern int mkdd_native_course_camera(const uint8_t *,unsigned);\n'
            '    if(mkdd_native_course_id==LD32(c->r[30]) && mkdd_recomp_mem1 && '
            'mkdd_native_course_camera(mkdd_recomp_mem1+0x3b6db0u,mkdd_native_course_id)) goto L_8017AFB4;\n    '+point)
    if i==46:
        # Cull entire off-screen kart/driver render subtrees before entering
        # the J3D material path. This never skips simulation or animations.
        point='    if (mkdd_profile_disable_mask & 2u) RET();'
        driver='    if (mkdd_profile_disable_mask & 128u) return;'
        if code.count(point)!=1 or code.count(driver)!=1:raise ValueError('PAL kart draw layout changed')
        code=code.replace(point,point+'\n    extern int mkdd_kart_draw_outside(unsigned,unsigned,unsigned);\n    if(mkdd_kart_draw_outside(c->r[13],c->r[3],c->r[4])) RET();')
        code=code.replace(driver,driver+'\n    extern int mkdd_kart_draw_outside(unsigned,unsigned,unsigned);\n    if(mkdd_kart_draw_outside(c->r[13],c->r[3],c->r[4])) return;')
    if i==55:
        # Measure the original top-level logic and draw work separately.
        # Counters are accumulated once per call, without a file write.
        code='extern unsigned long long svcGetSystemTick(void);\nunsigned mkdd_app_ticks[2],mkdd_app_calls[2];\n'+code
        for index,addr in enumerate(('801D1AF4','801D1A9C')):
            point='void fn_'+addr+'(CPU* c) {'
            if code.count(point)!=1:raise ValueError('PAL application loop layout changed')
            name='mkdd_app_original_'+addr
            code=code.replace(point,'static void '+name+'(CPU*);\n'
                +point+'\n    unsigned long long tick=svcGetSystemTick();\n    '+name+'(c);\n'
                f'    __atomic_add_fetch(&mkdd_app_ticks[{index}],(uint32_t)(svcGetSystemTick()-tick),__ATOMIC_RELAXED);\n'
                f'    __atomic_add_fetch(&mkdd_app_calls[{index}],1,__ATOMIC_RELAXED);\n'
                '}\nstatic void '+name+'(CPU* c) {')
    if i in hooks:
        *headers,entry=hooks[i]
        for index,(addr,fast) in enumerate(entry.items()):
            start='void fn_'+addr+'(CPU* c) {'
            point='ENTER(0x'+addr+'u);'
            if code.count(start)!=1 or code.count(point)!=1:raise ValueError('PAL entry changed: '+addr)
            if index==0:code=code.replace(start,''.join('#include "'+h+'"\n' for h in headers)+start)
            code=code.replace(point,point+'\n    if('+fast+') RET();')
        if i==11:
            start='L_80051014:'
            finish='/* 800510E8 '
            if code.count(start)!=1 or code.count(finish)!=1:raise ValueError('PAL shape layout changed')
            code=code.replace(start,start+'\n    if(mkdd_setup_shape_arrays(c,c->r[31]))goto mkdd_shape_bound;')
            code=code.replace(finish,'mkdd_shape_bound: ;\n    '+finish)
    source=out/(stem+'.arm.c')
    source.write_text(code)
    with (out/(stem+'.log')).open('w') as log:
        run=subprocess.run([gcc,*flags,'-O2' if i in (5,15,18,19,46,11,12,13,26,28,29,35,38,39,42,43,69,85) else '-Os','-c',source,'-o',out/(stem+'.tmp')],stdout=log,stderr=log)
    if run.returncode:
        print(stem,'ERROR',flush=True)
        return False
    (out/(stem+'.tmp')).replace(out/(stem+'.o'))
    print(stem,round(time.monotonic()-started,1),dict(stats),flush=True)
    return True
if __name__=='__main__':
    units=list(map(int,sys.argv[1:])) or [int(f.stem[-3:]) for f in sorted(src.glob('recomp_[0-9][0-9][0-9].c'))]
    with ThreadPoolExecutor(max_workers=5) as pool:
        if not all(list(pool.map(compile_unit,units))):sys.exit(1)

