"""Check actual single and double pickups during the ARM Luigi GP replay."""
import ast
from pathlib import Path
import sys

def verify(path):
    text=path.read_text()
    assert 'PASS ARM three player laps' in text
    events={}
    for line in text.splitlines():
        if line.startswith('live kart PCM '):
            tick,data=line[14:].split(' ',1)
            events[int(tick)]=ast.literal_eval(data)
    boxes={1:0,2:0}
    active={}
    boards=0
    for t,voices in sorted(events.items()):
        for k,n,loop in voices:
            if k==5:
                seats={16666:1,23333:2}[n]
                boxes[seats]+=1
                for seat in range(seats):
                    assert (seat,40000,9000) in events[t+1],(t,seat)
            elif k<2:
                if n:
                    assert k not in active and (n,loop)==(40000,9000)
                    active[k]=t
                else:
                    elapsed=t-active.pop(k)
                    assert 50<=elapsed<=131,(k,t,elapsed)
                    assert any(ch in (2,3) and samples for ch,samples,_ in voices)
            elif k==4 and n==66666:
                boards+=1
    assert not active and boards and min(boxes.values())>0,(active,boards,boxes)
    print('PASS ARM GP pickup, roll and decision order. Single, double, boost cues',
          boxes[1],boxes[2],boards)

if __name__=='__main__':
    verify(Path(sys.argv[1]))
