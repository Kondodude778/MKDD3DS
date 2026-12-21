# Executed by test_boot after normal loading, before any unit tests mutate
# the live grid. Only the traffic light is bypassed. No position edits.
def probe_grid(ticks):
    import math,struct
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    bodies=[word(ctrl+0xa0+4*i) for i in range(8)]
    def vec(ptr):return struct.unpack('<3f',vm.mem_read(ptr,12))
    origins=[vec(b+0x23c) for b in bodies]
    heads=[vec(b+0x308) for b in bodies]
    for k,b in enumerate(bodies):
        vm.mem_write(word(b+0xc4),bytes([3]))
        if k and vm.mem_read(b+0x5c2,1)[0]==2:
            vm.mem_write(b+0x590,bytes([1]))
    invoke(pc['_ZN8KartCtrl12GetDriveContEi'],ctrl,0)
    pad=reg(0)
    contacts=[0]*8
    gaps=[[] for _ in bodies]
    def scalar(addr):return struct.unpack('<f',vm.mem_read(addr,4))[0]
    for i in range(ticks):
        vm.mem_write(pad+24,struct.pack('<II',256 if i>=21 else 0,0))
        previous=[(scalar(b+0x15c),scalar(b+0x1bc)) for b in bodies]
        invoke(pc[physics],ctrl)
        invoke(pc['_ZN8KartCtrl14DynamicsStage2Ev'],ctrl)
        for k,b in enumerate(bodies):
            p=vec(b+0x23c)
            up=vec(b+0x2fc)[1]
            h=vec(b+0x308)
            assert all(map(math.isfinite,(*p,*h,up))), (i,k,p,h,up)
            # Same points as KartGame::DoAirCheck. The road query is cached,
            # so this measures the game's own clearance, not rendered tires.
            gap=scalar(b+0x15c)-scalar(b+0x2c+0x58)
            assert math.isfinite(gap)
            if gap<0:
                ground=scalar(b+0x84)
                print('below cached road',k,i,'current, prior, query matrix prior/current, contacts',
                      round(gap,2),*(round(y-ground,2) for y in (*previous[k],scalar(b+0x1bc))),word(b+0x5a4))
            gaps[k].append(gap)
            contacts[k]+=int(word(b+0x5a4)>0)
            if i<420:assert up>0,(i,k,up)
            if i==119:
                assert sum((x-y)*z for x,y,z in zip(p,origins[k],heads[k]))>0,(k,p)
                assert not (word(b+0x570)&0x800) and contacts[k]>0,(k,contacts)
            if i in [0,1,30,ticks-1] or i%30==29:
                d=[a-z for a,z in zip(p,origins[k])]
                f=heads[k]
                dot=lambda v:sum(x*y for x,y in zip(f,v))
                print('grid',i,k,round(dot(d)),round(d[1]),round(d[0]*f[2]-d[2]*f[0]),round(dot(h),3),round(up,3),word(b+0x5a4),hex(word(b+0x578)),hex(word(b+0x570)))
    for k,g in enumerate(gaps):
        print('clearance',k,'first',round(g[0],2),'min',round(min(g),2),'at',g.index(min(g)),'max',round(max(g),2),'negative ticks',sum(v<0 for v in g))
    print('PASS ARM grid dynamics ticks and contact counts',ticks,contacts)
probe_grid(int(os.environ['DD_GRID_TICKS']))

# Separate transition fixture, not a lap counter test. Supply checker events
# explicitly after the driving sample so they cannot affect its trajectory.
def probe_finish():
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    manager=word(pc['_ZN7RaceMgr12sRaceManagerE'])
    check=word(manager+0x48)
    body=word(ctrl+0xa0)
    game=word(body+0xf0)
    scene=word(body+0xc4)
    assert word(check+12)==3 and vm.mem_read(scene,1)[0]==5
    import struct
    rank=pc['_ZN8KartGame12RankWatchManEv']
    vm.mem_write(game+0x12,bytes(2))
    vm.mem_write(body+0x59c,bytes(2))
    vm.mem_write(body+0x5c6,bytes([5]))
    vm.mem_write(check+0x88,struct.pack('<I',4))
    vm.mem_write(body+0x444,struct.pack('<f',40))
    vm.mem_write(body+0x570,struct.pack('<I',word(body+0x570)&~0x8000))
    vm.mem_write(body+0x578,struct.pack('<I',word(body+0x578)&~0x200))
    invoke(rank,game)
    assert half(body+0x59c)==119,half(body+0x59c)
    vm.mem_write(check+0x88,struct.pack('<I',5))
    invoke(rank,game)
    assert half(body+0x59c)==88
    print('PASS ARM overtake timer starts at 120 and cancels on losing rank')
    calls=[]
    cleanup=[]
    for sym in ('_ZN10ItemObjMgr16abortItemShuffleEi','_ZN10ItemObjMgr15deleteHeartItemEi'):
        hook(sym,lambda s=sym:cleanup.append((s,reg(1))))
    for name in ('DoLapSound','DoGoalSound','DoGoalVoice','DoDriverGoalVoice'):
        sym=f'_ZN9KartSound{len(name)}{name}Ev'
        assert sym in pc
        hook(sym,lambda n=name:calls.append((n,half(body+0x59a))))
    def chapter():invoke(pc['_ZN8KartGame14DoStartGoalCtlEv'],game)
    for lap in range(1,4):
        vm.mem_write(check+0x28,bytes([1,int(lap==3)]))
        vm.mem_write(check+0x2c,lap.to_bytes(4,'little'))
        chapter()
        if lap<=2:assert [n for n,t in calls]==['DoLapSound'],calls
    assert vm.mem_read(scene,1)[0]==6 and word(body+0x578)&0x2c==0x2c
    assert word(body+0x570)&0x80000000
    assert len(cleanup)==2 and all(k==0 for s,k in cleanup),cleanup
    print('PASS ARM goal aborts item roulette and clears heart stock once')
    # Current ARM Rig layout, clips at DriverModel+0x158.
    for kart in range(8):
        for role in (0x18,0x1c):
            d=word(word(ctrl+0xa0+4*kart)+role)
            missing=[clip for clip in range(23,32) if not word(d+0x158+4*clip) or not half(word(d+0x158+4*clip)+6)]
            assert not missing,(kart,role,missing)
    print('PASS ARM throw and finish motions loaded for all 16 drivers')
    anime=word(ctrl+0x80)
    def poses(b):return tuple(word(word(b+offset)+0xa8) for offset in (0x18,0x1c))
    for i in range(241):
        chapter()
        invoke(pc['_ZN9KartAnime7DoAnimeEi'],anime,0)
        if i in (117,118,240):print('finish pose',i+1,poses(body))
        if i==117:assert poses(body)!=(0x86,0x85)
        if i>=118:assert poses(body)==(0x86,0x85)
        if i==119:
            for offset,clip in ((0x18,31),(0x1c,30)):
                d=word(body+offset)
                assert word(d+0x1f8)==clip and word(d+0x1fc)==1
                assert word(d+0x158+4*clip)
    print('PASS ARM GP fifth place pair starts finish motion at tick 119')
    assert calls==[('DoLapSound',0),('DoGoalSound',0),('DoGoalVoice',60),('DoDriverGoalVoice',240)],calls
    print('PASS ARM injected GP checker events, COM handoff, lap and finish calls',calls)
    # Feed the chapter-six trigger to the other seven karts independently.
    for k,place in enumerate((1,2,3,4,6,7,8),1):
        b=word(ctrl+0xa0+4*k)
        c=word(manager+0x48+4*k)
        vm.mem_write(c+0x88,struct.pack('<I',place))
        vm.mem_write(b+0x59a,struct.pack('<H',118))
        vm.mem_write(word(b+0xc4),bytes([6]))
        invoke(pc['_ZN8KartGame14DoStartGoalCtlEv'],word(b+0xf0))
        invoke(pc['_ZN9KartAnime7DoAnimeEi'],word(ctrl+0x80+4*k),k)
        expected=(0x80 if place==1 else 0x84,0x82) if place<=3 else (0x86,0x85)
        assert poses(b)==expected,(k,place,poses(b))
    print('PASS ARM injected GP all eight ranks and both seat roles')
probe_finish()
