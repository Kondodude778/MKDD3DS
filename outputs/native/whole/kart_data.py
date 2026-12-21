"""Materialize missing PAL vehicle tables as writable ARM data at build time.

Addresses follow Release_eu/symbols.yml. CubeParamsData is unnamed there.
It follows BodyOpData and 13 CubeParam blocks, as in MarioClub_us. Check
all 21 pointers and the exact set of record addresses before emitting it.
No executable code or PPC pointers are copied into the target.
"""
import hashlib
import os
from pathlib import Path
import struct

PAL_SHA256 = "10a3290b191d7672972785045989fefd3ae415101eb19d044abab4001e15ee9c"
# Name, PAL address, 32-bit words.
VALUES = [
    ("tireOffsetPos", 0x8036DCF4, 21),
    ("BodyFullHeightData", 0x8036B98C, 21),
    ("BodyFullBumpData", 0x8036B9E0, 21),
    ("ThunderOffet", 0x8036BA88, 42),
    ("SusDushDive", 0x8036BB30, 21),
    ("SetEngineClassData", 0x8036BB84, 3),
]
# Name, table, first unique record, record count, record type, elements, bytes.
TABLES = [
    ("ddSusSettings", 0x8036BB90, 0x8036B5E8, 10, "float", 16, 64),
    ("TireParamsData", 0x8036BBE4, 0x8036B868, 1, "TireParamData", 1, 40),
    ("BodyParamsData", 0x8036BC38, 0x8036B188, 7, "BodyParamData", 1, 160),
    ("TireOpData", 0x8036CB50, 0x8036BFF0, 14, "TireOp", 4, 208),
    ("ArmOpData", 0x8036CF24, 0x8036CBA4, 14, "ArmOp", 4, 64),
    ("DumpOpData", 0x8036D388, 0x8036CF78, 13, "DumpOp", 4, 80),
    ("BodyOpData", 0x8036D514, 0x8036D3DC, 13, "BodyOp", 1, 24),
    ("CubeParamsData", 0x8036DA48, 0x8036D568, 13, "CubeParam", 1, 96),
]


def generate(root):
    default = root / "outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol"
    dol = Path(os.getenv("MKDD_PAL_DOL", default)).read_bytes()
    if hashlib.sha256(dol).hexdigest() != PAL_SHA256:
        raise ValueError("MKDD_PAL_DOL must be the original GM4P01 main.dol")
    sections = list(zip(*(struct.unpack_from(">18I", dol, i*72) for i in range(3))))

    def words(addr, count):
        for offset, start, size in sections[7:]:
            if start <= addr and addr + 4*count <= start + size:
                return struct.unpack_from(f">{count}I", dol, offset + addr - start)
        raise ValueError(f"Not a DOL data address: {addr:#x}")

    checks = ['#include "Yamamoto/kartParams.h"', "extern float *ddSusSettings[21];"]
    asm = []

    def emit(name, items):
        checks.append(f"static_assert(sizeof({name}) == {len(items)*4});")
        asm.extend([f'.pushsection .data.{name},"aw",%progbits', '.balign 4',
                    f'.global {name}', f'.type {name}, %object', f'{name}:',
                    '.word ' + ','.join(items), f'.size {name}, .-{name}'])

    def raw(addr, count):
        return [f'0x{x:08x}' for x in words(addr, count)]

    for name, addr, count in VALUES:
        emit(name, raw(addr, count))
        asm.append('.popsection')
    for name, table, base, count, kind, elements, stride in TABLES:
        checks.append(f"static_assert(sizeof({kind}) * {elements} == {stride});")
        slots = words(table, 21)
        records = range(base, base + count*stride, stride)
        if set(slots) != set(records):
            raise ValueError(f"Unexpected PAL {name} layout")
        # Duplicate slots alias a single mutable record. Use relocations even
        # for the first slot so no original GameCube addresses remain.
        emit(name, [f".Lkart_{p:x}" for p in slots])
        for p in records:
            asm.extend([f'.Lkart_{p:x}:', '.word ' + ','.join(raw(p, stride//4))])
        asm.append('.popsection')
    return '\n'.join(checks + ['asm(R"PAL('] + asm + [')PAL");', ''])


if __name__ == "__main__":
    print(generate(Path(__file__).resolve().parents[3]))
