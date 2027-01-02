"""Compile the staged ARM objects and optionally link a 3DSX."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import subprocess
import sys

from check_toolchain import check_toolchain
from stage import ROOT, SOURCES, UNITS

CPU = ['-mcpu=mpcore', '-mfloat-abi=hard', '-mtp=soft']
OPT = ['-O2', '-ffunction-sections', '-fdata-sections',
       '-fno-strict-aliasing', '-fno-math-errno']
REGION = ['-DVERSION_Release_eu', '-DBUILD_VERSION=1', '-DVIDEO_PAL=1', '-DREGION_EU=1']
CPP = ['-std=gnu++17', '-fpermissive', '-fno-rtti', '-fno-exceptions',
       '-fcheck-new', '-fno-sized-deallocation']
CTRU = {'native/' + name + '.c' for name in (
    'blo capture copy_format mesh3ds tex3ds pica sync timer platform '
    'dsp_output frame3ds input3ds puddle_faceatlas puddle_owner puddle_sample puddle_sites').split()}
# These units include generated data from the PAL game.
USES_DISC = {'src/Kameda/PauseManager.cpp', 'native/waves.cpp'}


def command(name, stage, obj, sdk):
    cpp = name.endswith(('.cpp', 'THPPlayer.c'))
    compiler = 'arm-none-eabi-g++' if cpp else 'arm-none-eabi-gcc'
    # Keep the original enum ABI for game structures. The SDK has short enums.
    game = ['-Iinclude', '-Ilibs/PowerPC_EABI_Support/include']
    bridge = ['-D__3DS__', '-I' + str(sdk / 'include'), '-Iinclude']
    config = '-I' + str(ROOT / 'platform')
    if name == 'native/drivers.cpp' or name.startswith('native/dd_ik_'):
        flags = (['-fno-short-enums', *CPP, '-D__memcpy=__builtin_memcpy', game[1]]
                 if cpp else ['-std=gnu11'])
        flags += ['-O2', '-ffp-contract=off', *CPU, *OPT[1:], bridge[0],
                  *REGION, *bridge[1:], '-Inative', f'-fmacro-prefix-map={stage}/=']
    else:
        includes = {
            'native/disc_io.c': [config],
            'native/card.c': ['-Iinclude'],
            'native/course_render_trace.c': ['-idirafter', 'include'],
        }.get(name, bridge if name in CTRU else game)
        flags = [] if name in CTRU or name == 'native/disc_io.c' else ['-fno-short-enums']
        flags += ['-x', 'c++', *CPP] if cpp else ['-std=gnu11']
        flags += [*CPU, *OPT, *includes, *REGION, '-D__memcpy=__builtin_memcpy',
                  '-fmax-errors=12', '-fdiagnostics-color=never']
        if name == 'native/dsp_output.c':
            flags.append(config)
    return [compiler, *flags, '-c', name, '-o', obj]


def link(out, sdk, objects):
    sys.path.insert(0, str(ROOT / 'sdk'))
    import cmd89_link
    import sdk_scan_stage
    import uniforms_link
    import upload137
    from pipe154 import stage_pipe154

    partial = out / 'whole.partial.o'
    subprocess.run(['arm-none-eabi-ld', '-r', '-o', partial, *objects], check=True)
    inputs = uniforms_link.prepare(out) + cmd89_link.prepare(out)
    inputs = sdk_scan_stage.prepare(out, inputs)
    inputs = upload137.prepare(out, inputs)
    inputs = stage_pipe154.prepare(out, inputs)
    elf = out / 'mkdd.elf'
    subprocess.run(['arm-none-eabi-g++', *CPU, '-specs=3dsx.specs',
                    '-Wl,--gc-sections,-u,tolower', '-Wl,-Map=' + str(out / 'mkdd.map'),
                    partial, *inputs, '-L' + str(sdk / 'lib'), '-lcitro3d', '-lctru',
                    '-lm', '-o', elf], check=True)
    subprocess.run(['3dsxtool', elf, out / 'mkdd.3dsx'], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=ROOT / 'work/build')
    parser.add_argument('-j', '--jobs', type=int, default=4)
    parser.add_argument('--link', action='store_true', help='requires the PAL disc stage')
    args = parser.parse_args()
    out = args.out.resolve()
    stage = out / 'source'
    if not stage.is_dir() or not os.environ.get('DEVKITPRO'):
        parser.error('Run stage.py first and set DEVKITPRO.')
    if not __debug__ or args.jobs < 1:
        parser.error('Use a positive job count and leave Python assertions enabled.')
    sdk = Path(os.environ['DEVKITPRO']).resolve() / 'libctru'
    missing = {k for k in SOURCES if not (stage / k).is_file()}
    complete = not missing
    if missing and missing != {k for k, v in SOURCES.items() if v[0] == 'disc'}:
        parser.error('Partial or broken source stage. Start with a fresh staging directory.')
    if args.link and not complete:
        parser.error('Incomplete stage. Stage with a verified PAL disc before linking.')
    if args.link:
        check_toolchain()
    names = [n for n in UNITS if complete or
             (SOURCES[n][0] != 'disc' and n not in USES_DISC)]
    print(f'Compiling {len(names)}/{len(UNITS)} ARM units', flush=True)

    def compile_one(name):
        obj = out / 'obj' / (name + '.o')
        obj.parent.mkdir(parents=True, exist_ok=True)
        log = obj.with_suffix('.log')
        with log.open('wb') as stream:
            result = subprocess.run(command(name, stage, obj, sdk), cwd=stage,
                                    stdout=stream, stderr=subprocess.STDOUT)
        if result.returncode:
            details = log.read_bytes()[-8192:].decode('utf-8', 'replace')
            raise SystemExit(f'Compilation failed for {name}\n{details}')
        return obj

    with ThreadPoolExecutor(args.jobs) as pool:
        objects = list(pool.map(compile_one, names))
    if args.link:
        link(out, sdk, objects)
        print(out / 'mkdd.3dsx')
    else:
        print(f'Object check passed for {len(names)} units. No link requested.')


if __name__ == '__main__':
    main()
