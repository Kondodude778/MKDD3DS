"""Check the fixed Luigi 50cc replay and independent PAL object probe."""
import ast
from pathlib import Path
import re
import sys
from verify_kart_cues import verify

def counters(log, label):
    value = re.search(r'^'+label+r' Counter\((\{.*?\})\)',log,re.M)
    assert value,label
    return ast.literal_eval(value[1])

def audit(course,probe):
    verify(course)
    log=course.read_text()
    assert 'PASS ARM original GP layout' in log
    assert 'PASS ARM signal, acceleration' in log
    assert 'PASS ARM seven nearby item effects' in probe.read_text()
    uploads=updates=0
    counts=counters(log,'opponent updates')
    for channel in range(26,29):
        loads=counts[channel,True]
        changes=counts[channel,False]
        assert changes>10*loads>0
        uploads+=loads
        updates+=changes
    assert int(re.search(r'stereo positions (\d+)',log)[1])>30
    sounds=counters(log,'object audio')
    # Natural course events only. The isolated probe calls all seven.
    assert {0x4002c,0x4005f}<=sounds.keys()
    assert all(n>0 for n in sounds.values())
    print('PASS three opponent channels, submissions, updates',uploads,updates)
    print('PASS natural nearby object effects',{hex(i):n for i,n in sounds.items()})

if __name__=='__main__':
    audit(Path(sys.argv[1]),Path(sys.argv[2]))
