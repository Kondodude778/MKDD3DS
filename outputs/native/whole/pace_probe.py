# After a normal ARM boot exercise System::run, PadMgr, AppMgr and RaceApp.
# Only presentation is stubbed. Never bypass the gameplay or update call.
from collections import Counter
stats=Counter()
buttons=[]
def present():
    stats['present']+=1
    ret()
def record_logic():
    stats['logic']+=1
    stats['intermediate']+=vm.mem_read(pc['ddIntermediateStep'],1)[0]
    buttons.append((word(pc['gGamePad1P']+24),word(pc['gGamePad1P']+28)))
hook('_ZN7RaceMgr8drawRaceEv',present)
hook('_ZN7RaceMgr8calcRaceEv',record_logic)
hook('_ZN6PadMgr9frameworkEv',lambda:stats.update(['poll']))
vm.ctl_remove_cache(pc['_ZN6PadMgr9frameworkEv'],pc['_ZN6PadMgr9frameworkEv']+4)
for i in range(frames,1300):
    advance(i)
    if stats['present']>=4:break
assert stats['present']>=4 and stats['logic']>=4,stats
pace_now=(events['loop']-1)*675000
def simulate(delta):
    global pace_now,i
    pace_now+=delta
    i+=1
    advance(i)
    assert not vm.mem_read(pc['ddIntermediateStep'],1)[0]
manager=word(pc['_ZN7RaceMgr12sRaceManagerE'])
checker=word(manager+0x48)
def elapsed():return word(checker+0x84)
for fps in [30,20,45,24,60,15,37,50,90,120,12,9,7,5,3,1,30,30,30,20,45,7,90,60]:
    ms=elapsed()
    stats.clear()
    buttons.clear()
    if fps==30:presses=(events['loop'],)
    else:presses=()
    for j in range(fps):
        simulate((j+1)*40500000//fps-j*40500000//fps)
    print('clock',fps,stats,ms,elapsed())
    if 0<ms<600000:assert elapsed()-ms==1000,(fps,ms,elapsed())
    assert stats==Counter(present=fps,logic=60,intermediate=max(0,60-fps),poll=60),(fps,stats)
    if fps==30:
        assert buttons[0][1] and buttons[1][0] and not buttons[1][1],buttons[:4]
        assert sum(bool(trigger) for _,trigger in buttons)==1
assert 5000<elapsed()<600000,elapsed()
# Mix fast and slow presentations inside a second after the start signal.
ms=elapsed()
stats.clear()
spent=0
for delay_ms in [5,11,7,17,30,90,140,700]*3:
    spent+=delay_ms*40500
    simulate(delay_ms*40500)
    assert stats['logic']==spent//675000,(spent,stats)
assert elapsed()-ms==3000,(ms,elapsed())
print('PASS ARM uneven frame intervals 5-700 ms, 180 ticks and 3000 ms on the race timer')
stats.clear()
# Fractional ticks, a 200 ms delay and debt repayment without lost time.
for delta,want in [(337500,0),(337500,1),(8100000,13),(675000,14),(675000,15)]:
    simulate(delta)
    assert stats['logic']==want,(delta,want,stats)
assert stats['logic']==15 and stats['poll']==15,stats
ctx=vm.context_save()
invoke(pc['ddResetClock'])
vm.context_restore(ctx)
stats.clear()
simulate(40500000*45)
assert stats['logic']==1,stats
print('PASS ARM clock reset excludes 45 seconds suspended')
print('PASS ARM fixed 60 Hz gameplay across changing render rates, single input edge and hitch recovery')
