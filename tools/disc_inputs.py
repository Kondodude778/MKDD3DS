"""Derive ARM data and J2D layout includes from a verified local PAL extraction."""
import hashlib
import kart_data
import pal_cues
import race_bank
import pause_layout

PATHS = ('sys/main.dol', 'AudioRes/GCKart.baa', 'MRAM_Locale/English/MRAMLoc.arc')


def generate(disc):
    if not __debug__:
        raise RuntimeError('Enable Python assertions for disc checks.')
    for name in PATHS:
        if not (disc / name).is_file():
            raise SystemExit(f'Missing {name}. Run tools/prepare_disc.py first.')
    dol = (disc / PATHS[0]).read_bytes()
    if hashlib.sha256(dol).hexdigest() != kart_data.PAL_SHA256:
        raise ValueError('Unexpected GM4P01 executable')
    # Release_eu JUTResFONT_Ascfont_fix12 at 0x8032db80.
    font = dol[0x32ab80:0x32ab80+16736]
    if font[:8] != b'FONTbfn1' or int.from_bytes(font[8:12], 'big') != len(font):
        raise ValueError('Unexpected JUT font')
    font_source = ('const unsigned char JUTResFONT_Ascfont_fix12[] __attribute__((aligned(32)))={'
                   + ','.join(map(str, font)) + '};\n')
    baa = (disc / PATHS[1]).read_bytes()
    return {
        'native/kart_data.cpp': kart_data.generate(dol),
        'native/debug_font.c': font_source,
        'native/cue_notes.inc': pal_cues.generate(baa),
        'native/race_samples.inc': race_bank.metadata(baa),
        'src/Kameda/pause_help.inc': pause_layout.pause_layout((disc / PATHS[2]).read_bytes()),
    }
