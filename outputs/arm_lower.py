"""Specialize translated PAL instructions in staging. Never modify game data."""
import re
from collections import Counter
# Match only complete register runs. Validate operands against the instruction
# word and verify the emitted scalar sequence, including addressing order.
BANK=re.compile(r'(/\* [\dA-F]{8} ([B][89A-F][\dA-F]{6}) \*/ \{ uint32_t ea = [^;\n]+; )([^}\n]+)(\})')
def lower(code):
    stats=Counter()
    def bank(m):
        op=int(m[2],16)
        first=(op>>21)&31
        write=op>>26==47
        if first>=31:return m[0]
        parts=[]
        for j in range(first,32):
            offset=(j-first)*4
            parts.append(f'ST32(ea + {offset}, c->r[{j}]);' if write else f'c->r[{j}] = LD32(ea + {offset});')
        if ' '.join(parts)!=m[3].strip():return m[0]
        stats['register_blocks']+=1
        stats['words']+=32-first
        return m[1]+f'arm_mem_bank(c,ea,{first},{int(write)}); '+m[4]
    code=BANK.sub(bank,code)
    stats['pairs']=code.count('LD64(')+code.count('ST64(')
    return code,stats
