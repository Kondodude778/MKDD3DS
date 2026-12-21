"""Run the linked ARM11 init array and main through the PAL dialog, MovieApp and GP draw entry.
Device services run on the host. No scheduler or GPU timing assertions here.
"""
import os,bisect
from collections import Counter
from pathlib import Path
from elftools.elf.elffile import ELFFile
import unicorn as u
from unicorn import arm_const as a
out=Path(os.getenv('MKDD_WHOLE_BUILD',Path(__file__).resolve().parents[3]/'work/native-build'))
disc=Path(__file__).resolve().parents[3]/'outputs/sd-card/3ds/mkdd/assets/disc-original'
vm=u.Uc(u.UC_ARCH_ARM,u.UC_MODE_ARM)
vm.ctl_set_cpu_model(a.UC_CPU_ARM_11MPCORE)
vm.mem_map(0x100000,0x3f00000)
vm.reg_write(a.UC_ARM_REG_C1_C0_2,0xf00000)
vm.reg_write(a.UC_ARM_REG_FPEXC,0x40000000)
with (out/'whole.elf').open('rb') as fp:
    image=ELFFile(fp)
    for seg in image.iter_segments():
        if seg['p_type']=='PT_LOAD':vm.mem_write(seg['p_vaddr'],seg.data())
    pc={s.name:s['st_value'] for s in image.get_section_by_name('.symtab').iter_symbols() if s.name and not s.name.startswith('$') and s['st_value']}
names={addr:name for name,addr in pc.items()}
keys=sorted(names)
def describe(addr):
    x=keys[bisect.bisect_right(keys,addr)-1]
    return names[x]+'+'+hex(addr-x)
def word(p):return int.from_bytes(vm.mem_read(p,4),'little')
def string(p):return bytes(vm.mem_read(p,256)).split(b'\0')[0].decode(errors='replace')
def reg(i):return vm.reg_read(a.UC_ARM_REG_R0+i)
def ret(v=0):
    vm.reg_write(a.UC_ARM_REG_R0,v&0xffffffff)
    vm.reg_write(a.UC_ARM_REG_PC,vm.reg_read(a.UC_ARM_REG_LR))
def hook(name,f):
    if name in pc:vm.hook_add(u.UC_HOOK_CODE,lambda *args:f(),begin=pc[name],end=pc[name])
def asset():
    path=disc/string(reg(0))
    if not path.is_file():print('absent',path);return ret(-1)
    with path.open('rb') as fp:
        fp.seek(reg(2));data=fp.read(reg(3))
    vm.mem_write(reg(1),data);ret(len(data))
def fail(*args):
    print('bad access',*[hex(x) for x in args[1:4]])
    return False
vm.hook_add(u.UC_HOOK_MEM_INVALID,fail)
def abort():raise RuntimeError((hex(reg(0)),reg(1),string(reg(2)) if reg(2)>0x100000 else 'abort'))
def report():
    print('report',string(reg(0))[:80],hex(reg(1)));ret()
for name in 'abort OSPanic __cxa_pure_virtual'.split():hook(name,abort)
for name in 'OSGetLanguage ddSignalVI ddFence hidScanInput  irrstScanInput irrstExit __aeabi_atexit __cxa_atexit RecursiveLock_Lock RecursiveLock_Unlock'.split():hook(name,ret)
for name in 'ddStartGraphics ddStartVI ddStartAlarm threadCreate'.split():hook(name,lambda:ret(1))
heap=0x3300000
def alloc():
    global heap
    start=heap
    heap+=(reg(0)+31)&~31
    assert heap<0x3e00000
    ret(start)
hook('malloc',alloc)
hook('free',ret)
hook('__syscall_getreent',lambda:ret(0x3210000))
hook('getenv',ret)
hook('ddReadAsset',asset)
hook('OSReport',report)
hook('__aeabi_read_tp',lambda:ret(0x3200000))
hook('ddWaitVI',lambda:vm.reg_write(a.UC_ARM_REG_PC,pc['ddRetrace']))
def tick():
    global ticks
    ticks+=10000
    vm.reg_write(a.UC_ARM_REG_R1,0);ret(ticks)
ticks=0
# The hosted VI supplies one retrace per loop. Emulated CPU instruction
# time above is a separate device clock and cannot pace game simulation.
pace_now=None
def frame_time():
    t=events['loop']*675000 if pace_now is None else pace_now
    vm.reg_write(a.UC_ARM_REG_R1,t>>32)
    ret(t&0xffffffff)
hook('ddFrameTime',frame_time)
hook('svcGetSystemTick',tick)
hook('osGetTime',tick)
for name in pc:
    if any(x in name for x in ('6System4init','9JFWSystem4init','6ResMgr6create','7LogoApp6create','7FontMgr6create','11SequenceApp6create','6System3run','8MovieApp6create')):
        hook(name,lambda n=name:print('enter',n))
def invoke(addr,r0=0,r1=0,r2=0):
    vm.reg_write(a.UC_ARM_REG_SP,0x3fe0000 if addr==pc.get("main") else 0x3f00000)
    vm.reg_write(a.UC_ARM_REG_LR,0x3ff0000)
    vm.reg_write(a.UC_ARM_REG_R0,r0)
    vm.reg_write(a.UC_ARM_REG_R1,r1)
    vm.reg_write(a.UC_ARM_REG_R2,r2)
    try:
        vm.emu_start(addr,0x3ff0000,count=60000000)
        assert vm.reg_read(a.UC_ARM_REG_PC) in (0x3ff0000,pc['ddAppLoop'])
    except BaseException:
        print('failed',describe(addr),'pc',describe(vm.reg_read(a.UC_ARM_REG_PC)),'lr',describe(vm.reg_read(a.UC_ARM_REG_LR)))
        print('regs',*[hex(reg(i)) for i in range(12)])
        sp=vm.reg_read(a.UC_ARM_REG_SP)
        print('stack',*[describe(word(j)) for j in range(sp,sp+256,4) if 0x100000<=word(j)<0x240000])
        raise
for pos in range(pc['__init_array_start'],pc['__init_array_end'],4):
    fn=word(pos)
    if fn not in (0,0xffffffff):invoke(fn)
# The host has one execution thread. Waiting on the JUT frame queue
# advances the production VI callbacks without simulating lock contention.
events=Counter()
def frame():
    events['loop']+=1
    vm.emu_stop()
def display(name):
    if name=="ddStartFrame":events["dimensions"]=reg(2)
    events[name]+=1
    ret(1)
for name in ('ddStartFrame','ddFinishFrame'):
    hook(name,lambda n=name:display(n))
for name in ('_ZN7LogoApp4calcEv','_ZN7LogoApp4drawEv','ddDecodeMenuClip'):
    hook(name,lambda n=name:events.update([n]))
hook('ddAppLoop',frame)

hook('LightLock_Lock',ret)
hook('LightLock_Unlock',ret)
hook('irrstInit',lambda:ret(-1))
def neutral():
    vm.mem_write(reg(0),bytes(4))
    ret()
hook('hidCircleRead',neutral)
hook('irrstCstickRead',neutral)
def voice():
    assert (reg(1),reg(2))==(0x15524,32000)
    assert any(vm.mem_read(reg(0),2*reg(1)))
    events['voice']+=1
    ret()
hook('ddPlayLogo',voice)
cue_frames=[]
def played_cue():
    buf,n,hz=reg(0),reg(1),reg(2)
    assert hz==32000 and 0<n<=56000 and any(vm.mem_read(buf,n*2))
    cue_frames.append(n)
    ret()
hook('ddPlayCue',played_cue)
if os.getenv('DD_AUDIT_SOUNDS'):
    requests=Counter()
    def audit(kind,idx,kart):
        sound=reg(idx)
        k=vm.mem_read(reg(0)+0x61,1)[0] if kart else -1
        key=(kind,k,hex(sound))
        if not requests[key]:print('requested',*key)
        requests[key]+=1
    for fn,idx,kart in [('4Main13startSystemSeEm',1,0),('4Main17startKartSystemSeEhm',2,0),
        ('12KartSoundMgr5setSeEm',1,1),('12KartSoundMgr22startSoundHandleNumberEhmm',2,1),
        ('8SoundMgrINS_12KartSoundMgrEE16startSoundCustomEmm',1,1),
        ('8SoundMgrINS_14ObjectSoundMgrEE16startSoundCustomEmm',1,0),
        ('14ObjectSoundMgr5setSeEm',1,0)]:
        hook('_ZN9GameAudio'+fn,lambda fn=fn,idx=idx,kart=kart:audit(fn,idx,kart))
object_audio=Counter()
def object_pcm():
    sound,buf,n,gain=map(reg,range(4))
    pan=word(vm.reg_read(a.UC_ARM_REG_SP))
    assert 0<n<=56000 and gain>0 and 15<=pan<=241 and any(vm.mem_read(buf,n*2)),(sound,n,gain,pan)
    if not object_audio[sound]:print('object sound',hex(sound),n,gain,pan)
    object_audio[sound]+=1
    ret()
hook('ddObjectPCM',object_pcm)
moving_audio=Counter()
moving_live={}
def moving_pcm():
    slot,sound,buf,n=map(reg,range(4))
    assert slot<2
    if not sound:
        assert moving_live.pop(slot)
        moving_audio['stop']+=1
        return ret(1)
    sp=vm.reg_read(a.UC_ARM_REG_SP)
    loop,gain,pan=map(word,[sp,sp+4,sp+8])
    assert gain and 15<=pan<=241
    if n:
        assert 0<loop<=n<=56000 and any(vm.mem_read(buf,n*2))
        assert (loop<n)==(sound in (0x4008b,0x20066))
        moving_audio[sound]+=1
    else:
        assert moving_live[slot][0]==sound
        moving_audio['update']+=1
    moving_live[slot]=(sound,pan)
    ret(1)
hook('ddMovingPCM',moving_pcm)
event_audio=Counter()
def event_pcm():
    sound,buf,n,gain=map(reg,range(4))
    assert 0<n<=204000 and gain>0 and any(vm.mem_read(buf,n*2)),(sound,n,gain)
    print('event sound',hex(sound),n,gain)
    event_audio[sound]+=1
    ret()
hook('ddEventPCM',event_pcm)
race_audio=Counter()
motor_rates=set()
rival_pans=set()
rival_updates=Counter()
def race_wave():
    flags,id,buf,n=map(reg,range(4))
    if id==0xffffffff or (flags in (23,26,27,28) and not id):return ret(1)
    sp=vm.reg_read(a.UC_ARM_REG_SP)
    loop,hz,gain=map(word,[sp,sp+4,sp+8])
    ch=flags&255
    assert 1000<=hz<=96000 and loop<=n and gain>0,(flags,id,loop,hz,gain)
    if n:assert any(vm.mem_read(buf,n*(1 if flags&256 else 2)))
    if 26<=ch<=28:
        assert 20<=id<36 and 16<=flags>>16<=240
        rival_pans.add(flags>>16)
        rival_updates[ch,bool(n)]+=1
    if not ch:motor_rates.add(hz)
    if not race_audio[ch,id]:print('race wave',ch,hex(id),n,loop,hz,gain)
    race_audio[ch,id]+=1
    ret(1)
hook('ddRaceWave',race_wave)
kart_voices=[]
def played_kart_voice():
    k,buf,n,loop=map(reg,range(4))
    assert k<6 and loop<=n<=137000
    if n:
        assert any(vm.mem_read(buf,n*2))
        assert loop==(9000 if k<2 else 0)
    kart_voices.append((k,n,loop))
    ret()
hook('ddSubmitKartVoice',played_kart_voice)
def debug(*args):
    sp=vm.reg_read(a.UC_ARM_REG_SP)
    print('pc',describe(vm.reg_read(a.UC_ARM_REG_PC)),describe(vm.reg_read(a.UC_ARM_REG_LR)),events)
    print('stack',*[describe(word(j)) for j in range(sp,sp+240,4) if 0x100000<=word(j)<0x240000])
    return False
vm.hook_add(u.UC_HOOK_MEM_INVALID,debug)
working=False
def wait():
    if working:vm.emu_stop()
    else:vm.reg_write(a.UC_ARM_REG_PC,pc['ddRetrace'])
hook('CondVar_Wait',wait)
hook('mkdir',ret)
hook('OSCancelThread',ret)
for name in ['_ZN11SequenceApp4drawEv','_ZN12_GLOBAL__N_15Title4drawEv','_ZN12_GLOBAL__N_111DriverCount4drawEv','THPPlayerPlay','_ZN15MovieJugemActor4calcEv']:
    hook(name,lambda n=name:events.update([n]))
hook('ddDacOpen',ret)
hook('ddDacPush',ret)
for name in ['THPVideoDecode','THPAudioDecode','_ZN8MovieApp4drawEv']:
    hook(name,lambda n=name:events.update([n]))
def cardopen():
    if string(reg(1)).startswith('r'):
        vm.mem_write(0x3210000,b'\x02\0\0\0')
        ret()
    else:ret(0x3240000)
hook('fopen',cardopen)
hook('fclose',ret)
hook('fwrite',lambda:ret(reg(2)))

pending=[]
def request():
    if reg(0) not in pending:pending.append(reg(0))
    events[describe(reg(1))]+=1
hook('_ZN7JKRTask7requestEPFvPvES0_S0_',request)
presses=(300,785,957,1000,1040,1070,1100,1130,1160,1190,1220)
hook('hidKeysHeld',lambda:ret(int(events['loop'] in presses or events['loop']-1 in presses)))
hook('hidKeysDown',lambda:ret(int(events['loop'] in presses)))
stages=set()
# Capture the PAL character pairs after binding, before GPU submission.
pair_screens=set()
def pair_screen():
    screen=reg(0)
    if 1100<=events['loop']<1190 and word(screen+0x100)>>16==12:
        pair_screens.add(screen)
if os.getenv('DD_PAIR_COLORS'):
    hook('_ZN9J2DScreen11getMaterialEt',pair_screen)
def stage():
    n=word(reg(0)+12)
    if n not in stages:print('selection',events['loop'],n)
    stages.add(n)
hook('_ZN12_GLOBAL__N_111DriverCount4calcEv',stage)
hook('linearAlloc',alloc)
hook('linearFree',ret)
hook('GSPGPU_FlushDataCache',ret)
# Record native geometry emitted by the actual J2D pane draw calls.
# GPU submission is outside this probe. The sink owns no game pointers.
sink=0x32f0000
vm.mem_write(sink,bytes.fromhex("1eff2fe1"))
batches=Counter()
def capture(*args):
    if events['_ZN12_GLOBAL__N_111DriverCount4drawEv']:scene='players'
    elif events['_ZN12_GLOBAL__N_15Title4drawEv']:scene='title'
    else:return
    assert 0<reg(2)<=4096
    if word(pc['ddTextures']):batches[scene]+=reg(2)
vm.hook_add(u.UC_HOOK_CODE,capture,None,sink,sink)
invoke(pc['ddBind'],sink,0x32a0000,4096)
invoke(pc['main'])
audio=word(pc['_ZN9GameAudio4Main7msBasicE'])
assert audio
def ready(bank):
    invoke(pc['_ZN9GameAudio4Main12isWaveLoadedENS0_5WS_IDE'],audio,bank)
    return reg(0)
def readiness():
    # Probe from a separate stack to preserve the active main call chain.
    ctx=vm.context_save()
    status=[ready(i) for i in range(4)]
    vm.context_restore(ctx)
    return status
assert readiness()==[0,0,0,0]
assert events['ddDecodeMenuClip']==9
states=set()
def advance(i,until=0x3ff0000):
    global working
    logo=word(pc['_ZN7LogoApp10mspLogoAppE'])
    if logo:states.add(word(logo+20))
    ctx=vm.context_save()
    working=True
    while pending:
        vm.reg_write(a.UC_ARM_REG_R0,pending.pop(0))
        vm.reg_write(a.UC_ARM_REG_SP,0x3e80000)
        vm.reg_write(a.UC_ARM_REG_LR,0x3ff0000)
        vm.emu_start(pc['_ZN7JKRTask3runEv'],0x3ff0000,count=50000000)
        # The first THP frame wakes PrepareReady. Advance the real worker
        # entry points until their pools block, then resume the DVD task.
        sp=vm.reg_read(a.UC_ARM_REG_SP)
        stack=[describe(word(j)) for j in range(sp,sp+64,4)]
        if any(n.startswith('THPPlayerPrepare+') for n in stack):
            caller=vm.context_save()
            for j,n in enumerate(['Reader','AudioDecoder','VideoDecoder']):
                vm.reg_write(a.UC_ARM_REG_SP,0x3e40000-j*0x40000)
                vm.reg_write(a.UC_ARM_REG_LR,0x3ff0000)
                vm.emu_start(pc[n],0x3ff0000,count=180000000)
                assert vm.reg_read(a.UC_ARM_REG_PC)==pc['CondVar_Wait'],n
            vm.context_restore(caller)
            ret()
            vm.emu_start(vm.reg_read(a.UC_ARM_REG_PC),0x3ff0000,count=80000000)
        assert vm.reg_read(a.UC_ARM_REG_PC)==pc['CondVar_Wait'],describe(vm.reg_read(a.UC_ARM_REG_PC))
    working=False
    vm.context_restore(ctx)
    if i==0:assert readiness()==[1,1,0,1]
    ret(1)
    if os.environ.get("DD_COURSE_TICKS"):
        vm.emu_start(vm.reg_read(a.UC_ARM_REG_PC),until,timeout=15000000)
    else:
        vm.emu_start(vm.reg_read(a.UC_ARM_REG_PC),until,count=300000000 if i>=1251 else 5000000)
    stop=vm.reg_read(a.UC_ARM_REG_PC)
    assert stop==pc['ddAppLoop'] or (until!=0x3ff0000 and stop==until),describe(stop)
frames=1235
for i in range(frames):
    advance(i)
    if os.getenv('DD_PAIR_COLORS') and i in (1120,1150,1180):
        def colors(*ids):
            return Counter(bytes(vm.mem_read(word(screen+0x104)+0x88*idx+0x14,4)).hex()
                           for screen in pair_screens for idx in ids)
        print('select colors',i,len(pair_screens),colors(9,3),colors(10,4),colors(8,2))
        assert len(pair_screens)==10
        taken=(i-1120)//30
        assert colors(9,3)==Counter({'ffffffff':20-taken,'5a5a5aff':taken})
        assert colors(10,4)['ff5a5aff']==min(taken+1,2)
        if i==1180:print('PASS ARM PAL character pair brightness and player badges')
assert vm.reg_read(a.UC_ARM_REG_PC)==pc['ddAppLoop']
assert events['ddStartFrame']==events['ddFinishFrame']==frames
assert events['voice']==1 and events['_ZN7LogoApp4drawEv']>0
assert {4,8,9,10,12}<=states,states
assert events['THPVideoDecode'] and events['THPAudioDecode']
assert events['_ZN8MovieApp4drawEv']>0
assert word(pc['_ZN6ResMgr10msLoadFlagE'])&0x100
print('PASS linked ARM System::init, PAL logo, blank card and 60 Hz dialog through MovieApp')
print('PASS ARM BAA wave readiness, 32000 Hz logo PCM, THP video and audio prebuffer')
print('textured vertices',batches,'rejected',word(pc['ddRejected']))
assert batches['title'] and batches['players']
assert word(pc["ddRejected"])==0
assert events['_ZN12_GLOBAL__N_15Title4drawEv']>0
assert events['_ZN12_GLOBAL__N_111DriverCount4drawEv']>0
print('PASS ARM opening movie exit, title input and driver count screen dispatch')

race=pc['gRaceInfo']
assert stages=={0,1,2,3,4,5,6,8},stages
for pair in ((22,0x20001),(8,0x20014),(9,0x20015),(8,0x2004e)):
    assert race_audio[pair]==1,(pair,race_audio)
print("PASS ARM title, front and rear driver selection, kart confirmation voice IDs")
assert [word(race+off) for off in (8,12,16,28,32)]==[2,0,0,0x10008,0x10001]
assert word(pc['_ZN6ResMgr10msCourseIDE'])==0x24
assert word(pc['_ZN6ResMgr10msLoadFlagE'])&8
assert word(pc['_ZN6ResMgr10mspaLoaderE']+12)
half=lambda p:int.from_bytes(vm.mem_read(p,2),'little')
drivers=[]
for i in range(8):
    k=race+48+24*i
    kart,front,rear=(word(k+j) for j in (0,8,16))
    assert kart and front and rear
    assert word(k+4)==(word(pc['gpaKartPad']) if i==0 else 0)
    assert not word(k+12)
    assert word(kart+4)==max(half(front+4),half(rear+4))
    drivers.extend((half(front),half(rear)))
    if not i:assert drivers==[7,8] and word(kart)==0,(drivers,word(kart))
assert len(set(drivers))==16 and min(drivers)>0,drivers
assert [half(race+0xf0+2*i) for i in range(8)]==[7,0,1,2,3,4,5,6]
print('PASS ARM 50cc Mushroom GP Luigi archive, 8 karts, 16 distinct drivers and starting positions')

# Do not inject race state. Follow the original fade and scene switch.
# Observe the first physics stage, then stop at the first race draw call.
loader='_ZN10KartLoaderC1EiPK8KartInfotbb'
light='_ZN7RaceMgr11createLightEv'
hud='_ZN10J2DManager4calcEv'
physics='_ZN8KartCtrl14DynamicsStage1Ev'
draw=pc['_ZN7RaceMgr8drawRaceEv']
for key in (loader,light,hud,physics):
    hook(key,lambda name=key:events.update([name]))
if os.getenv('DD_PACE_TEST'):
    exec(Path(__file__).with_name("pace_probe.py").read_text())
    raise SystemExit(0)
race_frames=int(os.environ.get("DD_RACE_FRAMES","0"))
if race_frames:
    exec(Path(__file__).with_name('race_gpu_probe.py').read_text())
    hook('_ZN7RaceMgr8drawRaceEv',lambda:events.update(['race_draw']))
    for i in range(frames,1260+race_frames):
        begin_frame()
        before=[word(pc[k]) for k in ('ddShapeRejected','ddPicaRejected')]
        advance(i)
        if events['race_draw']:
            rejected=[word(pc[k])-n for k,n in zip(('ddShapeRejected','ddPicaRejected'),before)]
            verify_grid()
            print('cache uploads/hits',word(pc['ddTextureUploads']),word(pc['ddTextureHits']),'remaining',word(pc['remaining']))
            print('race draw',events['race_draw'],calls,'shape/PICA rejects',rejected)
            if events['race_draw']>=race_frames:break
    assert events['race_draw']==race_frames and calls['indexed']
else:
    for i in range(frames,1260):
        advance(i,draw)
        if vm.reg_read(a.UC_ARM_REG_PC)==draw:break
    assert vm.reg_read(a.UC_ARM_REG_PC)==draw
assert events[physics]>=1
assert events[loader]==8 and events[light]==1 and events[hud]>=1
assert word(pc['_ZN12PauseManager5mThisE'])
assert word(pc['_ZN6ResMgr15msMountCourseIDE'])==0x24
assert all(word(audio+offset) for offset in (0,4,0x44,0x64))
print('PASS ARM RaceApp, eight KartLoaders, light creation, HUD and first physics tick and draw entry',events['loop'])

if os.getenv("DD_RESULT_GPU"):
    exec(Path(__file__).with_name("result_probe.py").read_text())
    raise SystemExit(0)
if int(os.environ.get("DD_COURSE_TICKS","0")):
    exec(Path(__file__).with_name("course_probe.py").read_text())
    raise SystemExit(0)

if os.environ.get("DD_ITEM_PROBE"):
    exec(Path(__file__).with_name("item_probe.py").read_text())
    raise SystemExit(0)

if int(os.environ.get("DD_GRID_TICKS","0")):
    exec(Path(__file__).with_name("grid_probe.py").read_text())
    raise SystemExit(0)

# After releasing the DVD task's BAA and switching heaps, exercise the
# production lookup functions using the by-reference ARM JAISoundID ABI.
def verify_sound_table():
    baa=(disc/'AudioRes/GCKart.baa').read_bytes()
    assert baa[4:8]==b'bst '
    data=baa[int.from_bytes(baa[8:12],'big'):int.from_bytes(baa[12:16],'big')]
    be=lambda p:int.from_bytes(data[p:p+4],'big')
    table=word(pc['_ZN17JASGlobalInstanceI13JAUSoundTableE9sInstanceE'])
    info=word(audio+12)
    assert info and table
    scratch=0x32e0000
    def lookup(name,ptr,sid):
        vm.mem_write(scratch,sid.to_bytes(4,'little'))
        invoke(pc[name+'E10JAISoundID'],ptr,scratch)
        return reg(0)
    get='_ZNK13JAUSoundTable7getData'
    prefix='_ZNK9GameAudio16CustomSoundTable'
    totals=[0,0,0]
    for s in range(3):
        section=be(be(12)+4+4*s)
        for g in range(be(section)):
            group=be(section+4+4*g)
            for i in range(be(group)):
                sid=(s<<24)|(g<<16)|i
                entry=be(group+8+4*i)
                off=entry&0xffffff
                item=lookup(get,table,sid)
                assert item==word(table)+off and word(item+4)==be(off+4),hex(sid)
                if s<2:
                    assert lookup(prefix+'8getSwBit',info,sid)==be(off+4),hex(sid)
                if s==1:
                    assert lookup(prefix+'9getPTrack',info,sid)==data[off+9]
                if s==0:
                    flags=be(off+4)
                    mask=(int.from_bytes(data[off+16:off+18],'big')&0xc1)|((flags>>8&3)<<14)
                    mask|=(0 if flags&1 else 2048)|(0 if flags&2 else 1024)|(256 if flags&32 else 0)
                    assert lookup(prefix+'12getAudibleSw',info,sid)==mask,hex(sid)
                totals[s]+=1
    assert totals==[1319,12,50],totals
    for sid in (0xffffffff,0x3000000,0x50000,0xffff):
        assert not lookup(get,table,sid)
    print('PASS resident ARM BST lookups, SE flags, sequence tracks and stream records',totals)
verify_sound_table()
if race_frames:verify_opening()
if race_frames:verify_pre_race()
if race_frames and os.environ.get("DD_START_GRID")=="1":
    verify_grid_camera()
    verify_moving_camera()
    # Last, because this deliberately changes the pad and kart state.
    verify_grid_inputs()

def verify_pal_bindings():
    layout=pc['_ZN12_GLOBAL__N_1L10raceLayoutE']
    panels=[0,*range(4,36,4),36,44,*range(176,272,8),*range(272,312,4)]
    missing=[i for i in panels if not word(layout+i)]
    print('HUD unbound offsets',missing,'item textures',sum(bool(word(layout+52+4*i)) for i in range(31)))
    rigs=pc['_ZN12_GLOBAL__N_1L7driversE']
    actors=[word(rigs+4*i) for i in range(16)]
    assert all(actors)
    clips=[sum(bool(word(d+0x128+48+i*4)) for d in actors) for i in range(23)]
    print('driver clip counts',clips)
    assert not missing and min(clips)==16 and all(word(layout+52+4*i) for i in range(31))
    print('PASS PAL HUD live pane bindings and 16 ARM driver steering/tandem clip sets')
verify_pal_bindings()

def verify_motion_math():
    # Independent scratch body. Never substitute state in the GP above.
    import struct
    anime=0x32d0800
    vm.mem_write(anime,bytes([0xff])*0x48)
    invoke(pc['_ZN9KartAnime4InitEv'],anime)
    assert word(anime+16)==0x104 and not word(anime+20) and not word(anime+48)
    assert word(anime+40)==100 and word(anime+8)==0x3f800000
    for base in (0x2000e,0x20048):
        for index in range(20):
            pair=(2+index,base+index)
            before=race_audio[pair]
            invoke(pc['_ZN9GameAudio4Main13startSystemSeEm'],audio,pair[1])
            assert race_audio[pair]==before+1,pair
    print('PASS ARM 20 select and 20 GO voice samples to PCM')
    strat,body=0x32d0000,0x32d0100
    vm.mem_write(strat,struct.pack('<I',body))
    vm.mem_write(body,bytes(0x600))
    def put(off,fmt,*data):vm.mem_write(body+off,struct.pack('<'+fmt,*data))
    def value(off):return struct.unpack('<f',vm.mem_read(body+off,4))[0]
    def run(name):invoke(pc['_ZN9KartStrat%d%sEv'%(len(name),name)],strat)
    put(0x260,'3f',3,12,4)
    put(0x470,'f',.5)
    run('DoCalcSpeed')
    assert abs(value(0x444)-2.5)<.001 and abs(value(0x448)-6.5)<.001
    run('GetBodySpeed')
    assert abs(value(0x458)-14.04)<.005
    put(0x578,'I',0x200)
    run('GetBodySpeed')
    assert value(0x458)==0 and abs(value(0x454)-14.04)<.005
    put(0x110,'12f',0,0,1,0,0,1,0,0,-1,0,0,0)
    put(0x578,'I',8)
    run('DoCutSlide')
    assert value(0x260)==3 and value(0x264)==12 and abs(value(0x268)-3.96)<1e-5
    put(0x574,'I',1)
    run('DoCutSlide')
    assert abs(value(0x268)-3.96)<1e-5
    print('PASS ARM kart planar and 3D speed, hold flag, local slide and drift bypass')
verify_motion_math()

def verify_gp_init():
    # Reproduce a race heap whose previous occupants left the inhibition
    # flags set. The first use of the suspension must see neither bit.
    addr=0x32d0900
    for cls,offset in [('KartRescue',0x74),('KartCannon',8),('KartItem',8),('KartTumble',0)]:
        vm.mem_write(addr,b'\xff'*0x110)
        invoke(pc[f'_ZN{len(cls)}{cls}4InitEi'],addr,0)
        assert vm.mem_read(addr+offset,1)==b'\0',cls
    table=pc['_ZN12_GLOBAL__N_1L11finishTableE']
    assert all(word(table+i*4) for i in range(9))
    assert word(pc['_ZN12_GLOBAL__N_1L9goalPanelE'])
    import struct
    rows=struct.unpack('<8f',vm.mem_read(table+36,32))
    assert all(a<b for a,b in zip(rows,rows[1:])),rows
    print('PASS ARM dirty race heap, goal panel, eight GP rows',rows)
verify_gp_init()

def verify_cues_and_attitude():
    import struct
    assert len(cue_frames)>=7,cue_frames
    for i in [0,2,3,4,5,8,9,10,11,13,6,7,12]:
        before=len(cue_frames)
        name='17startRaceSystemSe' if i in (6,7) else '13startSystemSe'
        invoke(pc['_ZN9GameAudio4Main'+name+'Em'],audio,0x20000+i)
        assert len(cue_frames)==before+1,(i,cue_frames)
    assert cue_frames[-3:-1]==[31666,55000],cue_frames
    print('PASS ARM title and menu inputs, thirteen PAL system SE to PCM',cue_frames)
    for base in (0x2000e,0x20048):
        for index in range(20):
            pair=(2+index,base+index)
            before=race_audio[pair]
            invoke(pc['_ZN9GameAudio4Main13startSystemSeEm'],audio,pair[1])
            assert race_audio[pair]==before+1,pair
    print('PASS ARM 20 select and 20 GO voice samples to PCM')
    strat,body=0x32d0000,0x32d0100
    vm.mem_write(body,bytes(0x600))
    def put(off,fmt,*values):vm.mem_write(body+off,struct.pack('<'+fmt,*values))
    def get(off):return struct.unpack('<f',vm.mem_read(body+off,4))[0]
    def run(fn):invoke(pc['_ZN9KartStrat%d%sEv'%(len(fn),fn)],strat)
    put(0x2f0,'9f',1,0,0,0,.8,-.6,0,.6,.8)
    put(0x260,'3f',0,0,25)
    put(0x284,'9f',*([2]*9))
    run('GetBodyRoll')
    assert abs(get(0x464)-.6435011)<.001 and not any(vm.mem_read(body+0x284,36))
    put(0x32c,'3f',0,1,0)
    put(0x470,'f',1)
    put(0x458,'f',90)
    put(0x2e4,'3f',.33,.22,0)
    run('DoTestPitchCrl')
    assert abs(get(0x2e4)-.174444)<1e-5 and abs(get(0x2e8)-.000174444)<1e-6
    run('DoPitchLim')
    assert get(0x2e4)==0 and .8<get(0x300)<1
    put(0x458,'f',0)
    run('DoTestPitchCrl')
    assert get(0x2e8)==0
    print('PASS ARM local yaw, pitch and collision reset')
verify_cues_and_attitude()

def verify_start_motion():
    import struct
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    actors=pc['_ZN12_GLOBAL__N_1L7driversE']
    def query(name,k):
        invoke(pc['_ZN9KartAnime%d%sEi'%(len(name),name)],word(ctrl+0x80+4*k),k)
        return reg(0)
    for k in range(8):
        anime=word(ctrl+0x80+4*k)
        saved=[(p,bytes(vm.mem_read(p,n))) for p,n in [(anime,0x48)]+[(word(actors+8*k+j),0x228) for j in (0,4)]]
        for cmd,state in [(0x4000,0x22),(0x8000,0x5e),(0x10000,0x5f)]:
            vm.mem_write(anime+16,struct.pack('<Q',0x104|cmd))
            query('DoAnime',k)
            assert word(anime+16)==0x104
            assert state in [word(word(actors+8*k+j)+0xa8) for j in (0,4)]
            assert query('IsRide',k) and query('IsRocket',k)==(cmd==0x8000)
            assert query('IsNormalStart',k)==(cmd==0x4000)
            for t in range(180):
                query('DoAnime',k)
                if not query('IsRide',k):break
            assert 0<t<179,(k,cmd,t)
        for p,buf in saved:vm.mem_write(p,buf)
    print('PASS ARM all eight karts consume and release normal, rocket and false starts')
verify_start_motion()

def verify_body_normal():
    import struct
    for base in (0x2000e,0x20048):
        for index in range(20):
            pair=(2+index,base+index)
            before=race_audio[pair]
            invoke(pc['_ZN9GameAudio4Main13startSystemSeEm'],audio,pair[1])
            assert race_audio[pair]==before+1,pair
    print('PASS ARM 20 select and 20 GO voice samples to PCM')
    strat,body=0x32d0000,0x32d0100
    vm.mem_write(strat,struct.pack('<I',body))
    for slope in (0,1,-1):
        for i,(x,y,z) in enumerate([(0,0,0),(1,slope,0),(1,slope,1)]):
            sus=0x32d2000+0x800*i
            vm.mem_write(body+4+4*i,struct.pack('<I',sus))
            vm.mem_write(sus+0x284,struct.pack('<3f',x,y,z))
        invoke(pc['_ZN9KartStrat11GetBodyNormEv'],strat)
        x,y,z=struct.unpack('<3f',vm.mem_read(body+0x368,12))
        assert abs(x-slope*y)<.001 and y>0 and abs(x*x+y*y-1)<.001 and abs(z)<.001,(x,y,z)
    print('PASS ARM PAL contact plane flat and both slopes')
verify_body_normal()

def verify_roll_control():
    import struct
    for base in (0x2000e,0x20048):
        for index in range(20):
            pair=(2+index,base+index)
            before=race_audio[pair]
            invoke(pc['_ZN9GameAudio4Main13startSystemSeEm'],audio,pair[1])
            assert race_audio[pair]==before+1,pair
    print('PASS ARM 20 select and 20 GO voice samples to PCM')
    strat,body=0x32d0000,0x32d0100
    vm.mem_write(strat,struct.pack('<I',body))
    def put(off,*v):vm.mem_write(body+off,struct.pack('<%df'%len(v),*v))
    def read(off):return struct.unpack('<f',vm.mem_read(body+off,4))[0]
    def tick():invoke(pc['_ZN9KartStrat11DoRollCrashEv'],strat)
    for sign in (1,-1):
        vm.mem_write(body,bytes(0x600))
        put(0x468,.2*sign)
        put(0x2ec,.02*sign)
        tick()
        assert abs(read(0x2ec)-.0117*sign)<.00001
        put(0x2ec,-.02*sign)
        tick()
        assert abs(read(0x2ec)+.02*sign)<.00001
        put(0x4d8,10*sign)
        tick()
        assert abs(read(0x2ec)-.043611*sign)<.00001
        put(0x110,.8,.6*sign,0,12,-.6*sign,.8,0,13,0,0,1,14)
        put(0x170,1,0,0,0,0,1,0,0,0,0,1,0)
        put(0x470,1)
        put(0x460,-.644*sign)
        tick()
        assert read(0x2ec)==0 and abs(read(0x2f4))<.6
        assert [read(o) for o in (0x11c,0x12c,0x13c)]==[12,13,14]
    print('PASS ARM PAL roll damping, rate limits, airborne correction and preserved translation')
verify_roll_control()

def verify_rival_starts():
    import struct
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    ranks=list(vm.mem_read(pc['_ZN12_GLOBAL__N_1L9startRankE'],8))
    flags=[word(word(ctrl+0xa0+4*k)+0x5c2)&255 for k in range(8)]
    print('GP rank slots and start flags',ranks,flags)
    assert sorted(ranks)==list(range(1,9)) and ranks[:3]==[8,1,2]
    assert flags==[2 if k and rank>=5 else 0 for k,rank in enumerate(ranks)]
    random=word(pc['_ZN8stRandom7sRndMgrE']+8)
    seed=word(random)
    saved=[]
    for k in range(1,8):
        rival=word(ctrl+0x180+k*4)
        assert word(rival+0x34)==k
        speed=word(rival+0x40)
        body=word(ctrl+0xa0+4*k)
        saved.append((speed,bytes(vm.mem_read(speed,0x48)),body,flags[k]))
    for level in range(4):
        vm.mem_write(race+16,struct.pack('<I',level))
        vm.mem_write(random,bytes(4))
        for k,(speed,_,body,_) in enumerate(saved,1):
            invoke(pc['_ZN14RivalSpeedCtrl13initStartDashEv'],speed)
            rank=ranks[k]
            expect=(2 if rank>=5 else 0) if level==0 else (1 if rank<=4 else 2 if rank>=7 else 0) if level==1 else int(rank<=6)
            assert (word(body+0x5c2)&255)==expect,(level,k,rank,expect)
    for speed,buf,body,flag in saved:
        vm.mem_write(speed,buf)
        vm.mem_write(body+0x5c2,bytes([flag]))
    vm.mem_write(race+16,bytes(4))
    vm.mem_write(random,struct.pack('<I',seed))
    print('PASS ARM GP seeded rivals, rank draw without replacement and starts in all four classes')
verify_rival_starts()

def verify_wheelspin():
    import struct
    for base in (0x2000e,0x20048):
        for index in range(20):
            pair=(2+index,base+index)
            before=race_audio[pair]
            invoke(pc['_ZN9GameAudio4Main13startSystemSeEm'],audio,pair[1])
            assert race_audio[pair]==before+1,pair
    print('PASS ARM 20 select and 20 GO voice samples to PCM')
    strat,body=0x32d0000,0x32d0100
    vm.mem_write(strat,struct.pack('<I',body))
    # Tick 101 re-enters normal speed control and reads the course and
    # thunder controller. Start with valid references from the loaded grid.
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    vm.mem_write(body,bytes(vm.mem_read(word(ctrl+0xa0),0x5c8)))
    vm.mem_write(body+0x588,bytes(4))
    vm.mem_write(body+0x594,bytes(2))
    wheels=[0x32d2000+0x800*i for i in range(4)]
    for i,sus in enumerate(wheels):
        vm.mem_write(body+4+4*i,struct.pack('<I',sus))
        vm.mem_write(sus+0x10c,struct.pack('<ff',0,1))
    vm.mem_write(body+0x584,struct.pack('<I',8))
    vm.mem_write(body+0x570,struct.pack('<QII',0x100000800,4,0))
    vm.mem_write(body+0x470,struct.pack('<f',1))
    for tick in range(1,102):
        invoke(pc['_ZN9KartStrat11DoStatusCrlEv'],strat)
        assert reg(0)==3
        assert word(body+0x588)==(0 if tick<60 or tick==101 else 1 if tick<100 else 2)
        assert word(body+0x584)==(8 if tick<=100 else 0)
    assert word(body+0x570)==0 and word(body+0x574)==1
    assert all(not word(s+0x10c) and not word(s+0x110) for s in wheels)
    print('PASS ARM PAL state 8 via real status dispatcher, timers 60+40, release tick 101')
verify_wheelspin()

def verify_start_resets():
    # Last test deliberately dirties one live body and its auxiliaries.
    import struct
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    body=word(ctrl+0xa0)
    game=word(body+0xf0)
    anime=word(ctrl+0x80)
    assert word(game)==body
    def put(addr,fmt,*args):vm.mem_write(addr,struct.pack('<'+fmt,*args))
    put(body+0x570,'Q',0xffffffffffffffff)
    put(anime+16,'Q',0x100201104)
    put(body+0x596,'H',90)
    put(body+0x59e,'H',45)
    put(body+0x5c7,'B',3)
    put(word(body+0xcc)+4,'H',0x1ff)
    put(word(body+0xbc)+0x1c,'f',.3)
    put(game+11,'B',1)
    offsets=[0x390,0x398,0x4c0,0x4c4,0x4d4,0x4d8,0x35c,0x360,0x364,
             0x52c,0x4a4,0x564,0x518,0x314,0x318,0x31c]
    for off in offsets:put(body+off,'f',10)
    invoke(pc['_ZN8KartGame13MakeWheelSpinEv'],game)
    assert word(body+0x584)==8 and word(body+0x588)==0
    assert all(not word(body+off) for off in offsets)
    assert word(body+0x570)==(0xffffffff&~(3|0x300|0x2003c000|0x8000000c))
    assert word(body+0x574)==(0xffffffff&~(0x18000|0x400|0x282))
    assert word(anime+16)==0x104 and word(anime+20)==1
    assert not half(body+0x596) and not half(body+0x59e) and vm.mem_read(body+0x5c7,1)==bytes(1)
    assert vm.mem_read(body+0x5b5,1)==bytes([15]) and vm.mem_read(game+11,1)==bytes(1)
    assert not half(word(body+0xcc)+4) and word(word(body+0xbc)+0x1c)==0x3f800000
    print('PASS ARM live false-start entry clears drift, damage, boost, flatten and lift state')

def verify_chassis():
    import struct,math
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    k=1
    b=word(ctrl+0xa0+4*k)
    strat=word(b+0xec)
    assert word(strat)==b
    rival=word(ctrl+0x180+4*k)
    speed=word(rival+0x40)
    saved=[(p,bytes(vm.mem_read(p,n))) for p,n in [(b,0x5c8),(speed,0x48)]]
    def run(name):invoke(pc['_ZN9KartStrat%d%sEv'%(len(name),name)],strat)
    def put(o,fmt,*vals):vm.mem_write(b+o,struct.pack('<'+fmt,*vals))
    def floats(o,*vals):put(o,'f'*len(vals),*vals)
    def get(o,n=1):return struct.unpack('<'+'f'*n,vm.mem_read(b+o,4*n))
    def approx(o,*values):
        a=get(o,len(values))
        assert all(abs(x-y)<.0005 for x,y in zip(a,values)),(hex(o),a,values)
    def basis(c,s):
        floats(0x110,c,-s,0,11,s,c,0,33,0,0,1,55)
    put(0x570,'QII',0,12,0)
    put(0x584,'III',0,0,0)
    put(0x5a4,'i',4)
    floats(0x470,.313)
    floats(0x32c,0,1,0)
    floats(0x308,0,0,1)
    floats(0x4c0,0)
    basis(.8,.6)
    floats(0x2e4,.5,.3,-.3)
    run('DoPoseCrl')
    approx(0x124,.8)
    approx(0x2e4,.5,.3,-.3)
    put(0x5a4,'i',0)
    run('DoPoseCrl')
    assert .8<get(0x124)[0]<.81
    approx(0x2e4,0,.3,0)
    approx(0x12c,33)
    put(0x5a4,'i',4)
    basis(-.6,.8)
    run('DoPoseCrl')
    assert -.6<get(0x124)[0]<0
    basis(1,0)
    print('PASS ARM integrated pose, ordinary bank retained, airborne and inverted correction')
    floats(0x470,.5)
    floats(0x3ec,108,108)
    floats(0x260,2,4,6)
    floats(0x284,2,0,0)
    floats(0x29c,0,2,0)
    floats(0x2a8,0,0,3)
    floats(0x314,0,0,0)
    floats(0x2b4,0,0,0)
    run('DoAdjustment')
    approx(0x26c,3,4,6)
    run('DoAdjustment')
    approx(0x26c,1,2,3)
    floats(0x260,10,0,0)
    floats(0x2a8,-2,0,0)
    run('DoAdjustment')
    approx(0x26c,-2,0,0)
    floats(0x260,60,80,0)
    floats(0x3ec,21.6,21.6)
    run('DoAdjustment')
    approx(0x26c,6,8,0)
    print('PASS ARM collision offsets applied once, opposed wall displacement and 3D cap')
    floats(0x60,4,1,-2)
    put(0x78,'I',16)
    floats(0x260,0,0,0)
    run('ShakeGround')
    approx(0x260,2,.5,-1)
    put(0x5a4,'i',0)
    run('ShakeGround')
    approx(0x260,2,.5,-1)
    print('PASS ARM moving surface transfers velocity only while grounded')
    put(0x5a4,'i',4)
    floats(0x60,0,0,0)
    put(0x78,'I',1)
    floats(0x3ec,0,100)
    floats(0x3cc,0)
    floats(0x444,0)
    floats(0x260,0,0,0)
    vm.mem_write(speed+0x34,struct.pack('<3f',50,0,0))
    run('DoSpeedCrl')
    approx(0x3ec,5)
    approx(0x260,0,0,1)
    floats(0x260,0,0,-5)
    run('DoSpeedCrl')
    approx(0x3ec,8.5)
    assert get(0x268)[0]>1
    vm.mem_write(speed+0x34,bytes(4))
    floats(0x260,10,2,2)
    run('DoSpeedCrl')
    approx(0x260,0,0,0)
    print('PASS ARM live COM target speed, reverse correction and stop')
    game=word(b+0xf0)
    anime=word(ctrl+0x80+4*k)
    saved.extend([(game,bytes(vm.mem_read(game,0x44))),(anime,bytes(vm.mem_read(anime,0x48)))])
    def gamefn(name):invoke(pc['_ZN8KartGame%d%sEv'%(len(name),name)],game)
    floats(0x3f0,100)
    floats(0x3d0,8)
    for length,mode in ((45,2),(90,0x40)):
        put(0x570,'Q',0)
        put(0x590,'H',mode)
        floats(0x260,0,0,0)
        gamefn('MakeStartDash')
        assert half(b+0x596)==length
        for t in range(1,length+1):
            run('DoDash')
            assert half(b+0x596)==length-t
            if t<=10:approx(0x260,0,1.999,20)
            if t==10:floats(0x260,0,0,2)
            if t==11:approx(0x260,0,0,2)
            if t<length:approx(0x470,.4)
        approx(0x470,.313)
        assert not word(b+0x570)&0x18000 and vm.mem_read(b+0x5b5,1)==bytes([15])
    print('PASS ARM 45 and 90 tick launches, ten impulses and restored time scale')
    put(0x570,'Q',0)
    put(0x5a4,'i',0)
    floats(0x84,0)
    floats(0x264,10)
    vm.mem_write(game+8,bytes(1))
    for height,jump,high in [(150,0,0),(151,1,0),(300,1,0),(301,1,1)]:
        floats(0x15c,height)
        gamefn('DoAirCheck')
        assert (vm.mem_read(game+8,1)[0]&1)==jump,(height,vm.mem_read(game+8,1))
        assert bool(word(b+0x570)&0x40)==bool(high)
    floats(0x560,.02)
    floats(0x464,.4)
    floats(0x264,-10)
    run('DoAirCrl')
    approx(0x264,-9.81)
    put(0x5a4,'i',1)
    run('DoAirCrl')
    assert not word(b+0x570)&0x40 and not vm.mem_read(game+8,1)[0]&1
    approx(0x560,.019)
    run('DoAirCrl')
    approx(0x560,.02)
    print('PASS ARM jump and landing thresholds, airborne descent and landing latch')
    put(0x5a4,'i',4)
    put(0x5c3,'B',0)
    floats(0x444,20)
    floats(0x484,2)
    for sign in (-1,1):
        floats(0x380,sign)
        floats(0x490,-sign,0)
        floats(0x510,0)
        run('DoLiftYawCrl')
        approx(0x494,sign*.15)
        approx(0x2e8,sign*.15*(.08722222+.1))
        floats(0x510,3)
        run('DoLiftYawCrl')
        approx(0x2e8,-sign*.3*(.08722222+.1))
        floats(0x390,0)
        floats(0x488,0)
        put(0x570,'Q',2 if sign>0 else 1)
        run('DoLiftYawCrl')
        assert get(0x2e8)[0]*sign>0
        put(0x570,'Q',0)
    print('PASS ARM both steer directions, reverse yaw and both lift states')
    for p,buf in saved:vm.mem_write(p,buf)
verify_chassis()

def verify_grid_traction():
    # Run the individual production physics routines on the loaded
    # Luigi grid. No rendering, frame advancement, route or position edits.
    import struct,math
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    b=word(ctrl+0xa0)
    strat=word(b+0xec)
    wheels=[word(b+4+4*i) for i in range(4)]
    invoke(pc['_ZN8KartCtrl12GetDriveContEi'],ctrl,0)
    pad=reg(0)
    def call(cls,name,obj,*args):
        sig='Ei' if args else 'Ev'
        invoke(pc[f'_ZN{len(cls)}{cls}{len(name)}{name}{sig}'],obj,*args)
    def vec(off):return struct.unpack('<3f',vm.mem_read(b+off,12))
    before=vec(0x23c)
    forward=vec(0x308)
    vm.mem_write(pad+24,struct.pack('<II',0x100,0))
    vm.mem_write(b+0x578,struct.pack('<I',(word(b+0x578)|4)&~8))
    contact=0
    for frame in range(60):
        for name in ('GetBodyRoll','GetRoadBodyRoll','GetBodyNorm','GetBodySpeed'):
            call('KartStrat',name,strat)
        call('KartBody','DoGForce',b)
        call('KartStrat','DoSterr',strat)
        for i,s in enumerate(wheels):call('KartSus','DoSusAction',s,i)
        for s in wheels:call('KartSus','DoTireAction',s)
        call('KartBody','CheckVertexReflection',b)
        call('KartBody','DoPose',b)
        call('KartStrat','DoAccel',strat)
        pos=vec(0x23c)
        up=vec(0x2fc)[1]
        touch=word(b+0x5a4)
        if touch:contact+=1
        if frame in (0,9,29,59):print('grid sample',frame,pos,up,touch,vec(0x260),vec(0x3ec))
        assert all(math.isfinite(v) for v in pos) and up>0,(frame,pos,up)
    advance=sum((y-x)*z for x,y,z in zip(before,pos,forward))
    assert contact and advance>0 and abs(pos[1]-before[1])<150,(before,pos,advance,contact)
    print('PASS ARM loaded Luigi grid, 60 throttle ticks, forward distance and contact ticks',advance,contact)
verify_grid_traction()
verify_start_resets()

# ARM hard-float ABI. Run after the scene tests to keep injected cues
# separate from the events counted in a full GP.
def verify_object_cues():
    import struct
    def coords(*xyz):
        for i,value in enumerate(xyz):
            vm.reg_write(a.UC_ARM_REG_S0+i,int.from_bytes(struct.pack('<f',value),'little'))
    coords(0,0,0,1,0,0)
    invoke(pc['ddListener'])
    for sound in (0x40000,0x40021,0x4001f,0x4002b,0x4002c,0x4003f,0x4005f,0x40060,0x4008e):
        before=object_audio[sound]
        coords(-300,0,0)
        invoke(pc['ddObjectCue'],sound)
        assert reg(0) and object_audio[sound]==before+1,hex(sound)
        coords(5000,0,0)
        invoke(pc['ddObjectCue'],sound)
        assert reg(0) and object_audio[sound]==before+1,hex(sound)
    print('PASS ARM seven nearby item effects to PCM, distant sources culled plus chain and bark')
    def flush():
        coords(0,0,0,1,0,0)
        invoke(pc['ddListener'])
    flush()
    flush()
    for sound in (0x40001,0x40002,0x40003,0x40061,0x4008b):
        before=moving_audio[sound]
        for x in (-400,400):
            coords(x,0,0)
            invoke(pc['ddObjectCue'],sound,123)
            flush()
            assert len(moving_live)==1 and moving_audio[sound]==before+1
            assert (moving_live[0][1]-128)*x>0
        flush()
        assert not moving_live
    print('PASS ARM five moving item sounds, pan changes without reattack, expiry')
verify_object_cues()
