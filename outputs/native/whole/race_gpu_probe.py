"""Device boundary for the linked ARM race. Loaded by test_boot.py."""
import struct,math
vm.mem_map(0x14000000,0x4000000)
gpuHeap=0x14400000
calls=Counter()
def gpu(name):
    global gpuHeap,vertex_base
    x,y,z,w=map(reg,range(4))
    result=0
    if name=='calloc':
        result=gpuHeap
        gpuHeap+=(x*y+31)&~31
    elif name=='C3D_TexInitWithParams':
        width,height=z&65535,z>>16
        assert 8<=width<=1024 and 8<=height<=1024
        vm.mem_write(x,struct.pack('<IIHH',gpuHeap,0,height,width))
        gpuHeap+=4*width*height
        result=1
    elif name=='C3D_GetAttrInfo':result=0x14001000
    elif name=='C3D_GetBufInfo':result=0x14002000
    elif name=='C3D_GetTexEnv':result=0x14003000+64*x
    elif name=='BufInfo_Add':
        vertex_base=y
        assert w=={24:3,36:3,40:4,52:5}[z] and y
    elif name=='C3D_DrawElements':
        assert y>0 and w
        if word(pc['ddParticleDraws'])>calls['checked batches']:
            verify_batch(y,w)
        calls['indexed']+=1
        calls['indices']+=y
    elif name=='C3D_DrawArrays':calls['direct']+=1
    assert gpuHeap<0x18000000
    ret(result)
for name in ('calloc C3D_GetAttrInfo C3D_GetBufInfo C3D_GetTexEnv BufInfo_Init BufInfo_Add C3D_DrawArrays '
             'C3D_DrawElements C3D_BindProgram C3D_SetViewport C3D_SetScissor C3D_DepthMap C3D_DepthTest '
             'C3D_AlphaTest C3D_CullFace C3D_TexBind C3D_TexInitWithParams C3D_TexFlush C3D_TexDelete '
             'C3D_SetTexEnv C3D_AlphaBlend C3D_StencilTest C3D_StencilOp C3D_ColorLogicOp').split():
    hook(name,lambda n=name:gpu(n))
def callgpu(key,*args):
    invoke(pc[key],*args)
    return reg(0)
program=0x14000000
ctx=vm.context_save()
binary=callgpu('DVLB_ParseFile',pc['directShader'],(out/'direct.shbin').stat().st_size)
assert binary and word(binary)==1
assert callgpu('shaderProgramInit',program)==0
assert callgpu('shaderProgramSetVsh',program,word(binary+20))==0
vm.context_restore(ctx)
def begin_frame():
    ctx=vm.context_save()
    callgpu('ddPicaSize',events['dimensions'])
    assert callgpu('ddPicaBegin',program,0x14100000,32768)
    vm.context_restore(ctx)
    calls.clear()
    for name in ('ddParticleQuads','ddParticleDraws'):
        if name in pc:vm.mem_write(pc[name],bytes(4))

# Keep a per-frame rejection breakdown without altering rendering code.
def trace_result(name):
    returns=set()
    def enter():
        addr=vm.reg_read(a.UC_ARM_REG_LR)
        if addr not in returns:
            returns.add(addr)
            vm.hook_add(u.UC_HOOK_CODE,lambda *args: calls.update([name+' failed']) if not reg(0) else None,begin=addr,end=addr)
    hook(name,enter)
for symbol in ['ddTextureApply','ddBindState','ddClusterArena']:
    trace_result(symbol)
def primitive():
    if os.environ.get('DD_TRACE_BATCHES'):calls[describe(vm.reg_read(a.UC_ARM_REG_LR))]+=1
    calls['GX vertices']+=reg(2)
    calls['GX batches']+=1
    if reg(0)==0x80:
        calls['quads']+=reg(2)//4
        calls['quad batches']+=1
hook('GXBegin',primitive)

bodies=[]
contacts=[]
def grid_pose():
    points=[struct.unpack('<3f',vm.mem_read(word(reg(0)+i*4+4)+0xc0,12)) for i in range(4)]
    center=tuple(sum(axis)*0.25 for axis in zip(*points))
    bodies.append(reg(0))
    contacts.append(center)
    print('grid center',len(contacts),center)
hook('_ZN8KartBody27SetUpRigidBodyStartGridPoseEv',grid_pose)
hook('_ZN9GameAudio12KartSoundMgr10setCrushSeEmf',lambda:calls.update(['crush']))

def verify_grid():
    for name in ('ddParticleQuads','ddParticleDraws'):
        if name in pc:calls[name]=word(pc[name])
    assert calls['checked batches']==calls['ddParticleDraws']
    assert calls['checked quads']==calls['ddParticleQuads']
    assert len(contacts)==len(set(bodies))==8
    poses=[struct.unpack('<3f',vm.mem_read(b+0x23c,12)) for b in bodies]
    assert all(math.isfinite(v) for pt in poses for v in pt)
    def gap(points):
        return min(math.hypot(x-a,z-c) for i,(x,y,z) in enumerate(points) for a,b,c in points[:i])
    assert gap(contacts)>300 and gap(poses)>300,(contacts,poses)
    print('body gap',round(gap(poses),2),'first body',poses[0])

# Compare queued positions, UVs, color, triangle order and every palette
# row against the actual inputs to the ARM emitter before batching.
from collections import deque
particles=deque()
def save_particle():
    if not word(pc['ddParticleActive']) or reg(2)!=4:return
    tex=pc['ddTextures']
    tint=bytes(vm.mem_read(tex+416,12))==bytes.fromhex('0f0f0f020704010700000000')
    particles.append((bytes(vm.mem_read(reg(0),48)),bytes(vm.mem_read(reg(1),144)),
                      bytes(vm.mem_read(tex+612,4)) if tint else None))
hook('submit',save_particle)
def verify_batch(count,address):
    assert count%6==0 and 6<=count<=60
    palette=pc['C3D_FVUnif']+16*word(pc['palette'])
    for i in range(count//6):
        matrix,raw,color=particles.popleft()
        assert struct.unpack('<6H',vm.mem_read(address+12*i,12))==tuple(4*i+k for k in (0,1,2,0,2,3))
        for j in range(3):
            row=matrix[16*j:16*j+16]
            assert vm.mem_read(palette+i*48+j*16,16)==b''.join(row[k:k+4] for k in (12,8,4,0))
        for j in range(4):
            v=vm.mem_read(vertex_base+52*(4*i+j),52)
            src=raw[j*36:j*36+36]
            assert v[:12]==src[:12] and v[12:16]==struct.pack('<f',3*i)
            assert v[16:20]==(color or src[12:16]) and v[20:28]==src[16:24]
    calls['checked batches']+=1
    calls['checked quads']+=count//6

# Inspect the real camera before every advance, including the initial
# view. After the requested GPU frames only the camera runs to completion.
opening=[]
camera_step='_ZN11KartDemoCam13StartDemoViewEv'
def record_opening():
    demo=reg(0)
    cam=word(demo)
    sid=word(demo+0x44)
    tick=int.from_bytes(vm.mem_read(demo+0x3c,2),'little')
    def floats(offset,n):
        return struct.unpack('<%df'%n,vm.mem_read(cam+offset,n*4))
    opening.append((demo,sid,tick,floats(0x148,1)[0],floats(0x1e8,6),floats(0x80,12)))
hook(camera_step,record_opening)

def verify_opening():
    # Read the PAL archive independently of the game's endian conversion.
    arc=(disc/'Course/Luigi.arc').read_bytes()
    h,m=struct.unpack_from('>2I',arc,8)
    n,fd=struct.unpack_from('>2I',arc,h+8)
    for i in range(n):
        flags,start,size=struct.unpack_from('>III',arc,h+fd+20*i+4)
        if flags&0x02000000:continue
        bol=arc[h+m+start:h+m+start+size]
        if bol[:4]==b'0015':break
    else:raise AssertionError('Luigi BOL missing')
    off=struct.unpack_from('>11I',bol,68)
    cameras=[struct.unpack_from('>3f6h6f10h4s',bol,off[7]+72*i)
             for i in range(struct.unpack_from('>H',bol,34)[0])]
    sid=next(i for i,c in enumerate(cameras) if c[18])
    assert opening
    demo=opening[0][0]
    while word(demo+0x44)!=0xffffffff and len(opening)<601:
        invoke(pc[camera_step],demo)
    assert word(demo+0x44)==0xffffffff and word(demo+0x38)&4
    index=0
    shots=[]
    while sid>=0:
        shots.append(sid)
        c=cameras[sid]
        count,start=struct.unpack_from('>HH',bol,off[2]+16*c[21])
        assert count==2 and c[15] in (1,5)
        a,b=[struct.unpack_from('>3f',bol,off[3]+32*(start+j)) for j in range(2)]
        for t in range(c[17]):
            owner,actual,tick,f,pose,view=opening[index]
            assert (owner,actual,tick)==(demo,sid,t)
            assert abs(f-(c[23]+(c[16]-c[23])*.99**t))<.0001
            eye=[y+(x-y)*(1-c[22]*.0005)**t for x,y in zip(a,b)]
            if c[15]==1:look=[x+y*.001 for x,y in zip(eye,c[3:6])]
            else:look=[x+(y-x)*.99**t for x,y in zip(c[9:12],c[12:15])]
            assert max(abs(x-y) for x,y in zip(eye+look,pose))<.04,(sid,t,pose,eye,look)
            for j in range(3):
                row=view[4*j:4*j+4]
                assert abs(math.hypot(*row[:3])-1)<.0001
                assert abs(sum(x*y for x,y in zip(row[:3],pose))+row[3])<.01
                direction=sum(row[k]*(pose[k+3]-pose[k]) for k in range(3))
                assert abs(direction)<.01 if j<2 else direction<0
            index+=1
        sid=c[24]
    assert shots==[5,6,7] and index==600
    print('PASS ARM Luigi camera position, target, FOV, view and shot transitions',shots,index)

directors=[]
hook('_ZN12RaceDirectorC1EbP14DemoTimeKeeperi',lambda:directors.append(reg(0)))
def verify_pre_race():
    assert len(directors)==1,directors
    mgr=word(pc['_ZN10J2DManager5mThisE'])
    pre=word(mgr+0x28)
    assert pre and word(pre+0x28)==180 and word(pre+0x2c)==0
    for status in (1,2):
        invoke(pc['_ZN9PreRace2D4calcEv'],pre)
        assert word(pre+0x24)==status
        invoke(pc['_ZN12RaceDirector9doCrsDemoEv'],directors[0])
        invoke(pc['_ZN7RaceMgr12getRacePhaseEv'],word(pc['_ZN7RaceMgr12sRaceManagerE']))
        assert reg(0)==(1 if status==1 else 3),reg(0)
    # Exercise the two wipe modes separately, then restore the exact
    # phase-3 state before the race manager resets the grid.
    saved_clock=bytes(vm.mem_read(pre,0xe0))
    saved_duration=bytes(vm.mem_read(mgr+0x20,4))
    for frame in range(182,251):
        invoke(pc['_ZN9PreRace2D4calcEv'],pre)
        assert word(pre+0x24)==(3 if frame<250 else 4)
    assert word(pre+0x2c)==1
    invoke(pc['_ZN9PreRace2D5startEv'],pre)
    for tick in range(1,31):
        invoke(pc['_ZN9PreRace2D4calcEv'],pre)
        assert word(mgr+0x20)==30-tick
    assert word(pre+0x24)==4
    vm.mem_write(pre,saved_clock)
    vm.mem_write(mgr+0x20,saved_duration)
    print('PASS ARM camera end to pre-race status, RaceDirector phase 3 and wipe clock')
    manager=word(pc['_ZN7RaceMgr12sRaceManagerE'])
    invoke(pc['_ZN7RaceMgr9resetRaceEv'],manager)
    assert len(bodies)==16 and bodies[:8]==bodies[8:]
    assert contacts[:8]==contacts[8:]
    invoke(pc['_ZN7RaceMgr8calcRaceEv'],manager)
    invoke(pc['_ZN7RaceMgr12getRacePhaseEv'],manager)
    assert reg(0)==17
    print('PASS ARM race reset, eight grid poses and PHASE_RUNNING')

def verify_grid_camera():
    demo=opening[0][0]
    cam=word(demo)
    body=word(cam)
    manager=word(pc['_ZN7RaceMgr12sRaceManagerE'])
    geo=word(pc['_ZN19GeographyObjManager4gMgrE'])
    def floats(at,n):return struct.unpack('<%df'%n,vm.mem_read(at,4*n))
    def byte(at):return vm.mem_read(at,1)[0]
    def kart_chapters():
        return tuple(byte(word(b+0xc4)) for b in bodies[:8])
    for b in bodies[:8]:
        ptr=word(b+0xfc+4*byte(b+0x5b2))
        values=struct.unpack('>58f',vm.mem_read(ptr,232))
        for offset,index in ((0x4e4,0),(0x4e8,1),(0x354,2),(0x4ec,9),(0x4f0,10),
                             (0x3d0,24),(0x3d4,25),(0x3d8,27),(0x3dc,28),(0x48c,57)):
            assert floats(b+offset,1)[0]==values[index],(hex(b),hex(offset),values[index])
        assert 100<values[0]<1500
    print('PASS ARM eight kart camera and chassis settings from big-endian MRAM')
    assert floats(cam+0x148,1)==(80.,)
    points=[floats(cam+0x224+12*i,3) for i in range(4)]
    assert math.dist(points[0],points[3])>300
    def check_view():
        eye=floats(cam+0x1e8,3)
        look=floats(cam+0x1f4,3)
        assert math.dist(eye,look)>10
        for axis in range(3):
            row=floats(cam+0x80+16*axis,4)
            assert abs(math.hypot(*row[:3])-1)<.0001
            assert abs(sum(x*y for x,y in zip(row,eye))+row[3])<.01
        return eye
    trace=[]
    chapters=[]
    go=None
    for tick in range(650):
        phase=byte(demo+58)
        t=floats(cam+0x1b0,1)[0]
        if not trace or phase!=trace[-1]:trace.append(phase)
        # Advance the real starting signal's animation controller. Full
        # submission and all other draw buffers are outside this probe.
        invoke(pc['_ZN19GeographyObjManager17update_foregroundEv'],geo)
        invoke(pc['_ZN7RaceMgr8calcRaceEv'],manager)
        eye=check_view()
        if phase==4:
            expected=[sum(x*y for x,y in zip(coords,((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3)))
                      for coords in zip(*points)]
            assert math.dist(eye,expected)<.012,(tick,eye,expected)
        invoke(pc['_ZNK7RaceMgr11isAbleStartEv'],manager)
        if reg(0) and go is None:go=tick
        stages=kart_chapters()
        if go is None:assert max(stages)<=2 and not word(body+0x578)&4
        if not chapters or stages[0]!=chapters[-1]:chapters.append(stages[0])
        if byte(cam+225)==0:break
    assert trace==[1,2,4,5] and chapters==[1,2,3,4,5],(trace,chapters,go)
    assert go is not None and go<tick<649 and kart_chapters()==(5,)*8
    assert byte(cam+225)==0
    print('PASS ARM starting signal, cubic path and eight karts, release and follow ticks',go,tick)

def verify_moving_camera():
    cam=word(opening[0][0])
    body=word(cam)
    def floats(at,n):return struct.unpack('<%df'%n,vm.mem_read(at,4*n))
    def step():
        invoke(pc['_ZN7KartCam12DoCameraModeEv'],cam)
        invoke(pc['_ZN7KartCam12GetCameraPosEv'],cam)
        assert reg(0)==cam+0x1e8
        eye=floats(reg(0),3)
        look=floats(cam+0x1f4,3)
        assert abs(math.dist(eye,look)-floats(cam+0x18c,1)[0])<.01
        return eye,look
    # Isolated input fixture after the real signal. Change position and
    # forward axis independently and leave the actual physics pose intact.
    saved=[(p,bytes(vm.mem_read(p,n))) for p,n in
           ((body+0x140,48),(body+0x308,12),(cam,0x294))]
    try:
        eye,look=step()
        x,y,z=floats(body+0x14c,1)[0],floats(body+0x15c,1)[0],floats(body+0x16c,1)[0]
        for offset,value in ((0x14c,x+180),(0x15c,y+10),(0x16c,z-55)):
            vm.mem_write(body+offset,struct.pack('<f',value))
        vm.mem_write(body+0x308,struct.pack('<3f',1,0,0))
        first,target=step()
        assert abs(target[0]-look[0]-180)<.01 and abs(target[2]-look[2]+55)<.01
        assert abs(target[1]-look[1]-8.9)<.02
        for i in range(120):last,end=step()
        assert math.dist(first,last)>100 and end[0]-last[0]>300,(first,last,end)
        assert abs(end[1]-look[1]-10)<.01
    finally:
        for address,data in saved:vm.mem_write(address,data)
    print('PASS ARM isolated follow camera translation, elevation and turn')

def verify_grid_inputs():
    cam=word(opening[0][0])
    ctrl=word(cam+4)
    b=word(cam)
    game=word(b+0xf0)
    scene=word(b+0xc4)
    assert word(game)==b
    invoke(pc['_ZN8KartCtrl12GetDriveContEi'],ctrl,vm.mem_read(b+0x5b3,1)[0])
    pad=reg(0)
    assert pad
    def call():
        invoke(pc['_ZN8KartGame14DoStartGoalCtlEv'],game)
        return vm.mem_read(scene,1)[0]
    def setup(phase,held,edge):
        vm.mem_write(scene,bytes([phase]))
        vm.mem_write(b+0x590,bytes(8))
        vm.mem_write(b+0x570,bytes(8))
        vm.mem_write(pad+24,struct.pack('<II',held,edge))
    setup(3,256,0)
    vm.mem_write(b+0x592,struct.pack('<H',9))
    assert call()==7
    for i in range(29):assert call()==7
    assert call()==4 and call()==5
    setup(3,256,256)
    assert call()==4 and vm.mem_read(b+0x590,1)[0]==2
    assert call()==5 and word(b+0x570)&0x18000==0x18000
    assert int.from_bytes(vm.mem_read(b+0x596,2),'little')==45
    setup(3,256,0)
    vm.mem_write(b+0x590,b'\1')
    assert call()==4 and call()==5 and word(b+0x584)==8
    print('PASS ARM launch input fixtures for delayed push, start dash and wheelspin')
