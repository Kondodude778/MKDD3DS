# Loaded at the first race draw entry after normal boot. Keep all race
# checker, traffic light, COM, countdown and map positions game-owned.
def course_probe(ticks):
    import struct,math
    mgr=word(pc['_ZN7RaceMgr12sRaceManagerE'])
    app=word(pc['_ZN7RaceApp10mspRaceAppE'])
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    geo=word(pc["_ZN19GeographyObjManager4gMgrE"])
    items=word(pc['_ZN10ItemObjMgr8gItemMgrE'])
    bodies=[word(ctrl+0xa0+4*k) for k in range(8)]
    checks=[word(mgr+0x48+4*k) for k in range(8)]
    invoke(pc['_ZN8KartCtrl12GetDriveContEi'],ctrl,0)
    pad=reg(0)
    def chapter(b):return vm.mem_read(word(b+0xc4),1)[0]
    def progress(c):return round(struct.unpack('<f',vm.mem_read(c+0x54,4))[0],3)
    invoke(pc['_ZNK6Course15getFirstCLPointEi'],word(mgr+0x44),0)
    point=reg(0)
    assert point
    def vec(addr):return struct.unpack('<3f',vm.mem_read(addr,12))
    def scalar(addr):return struct.unpack('<f',vm.mem_read(addr,4))[0]
    speed_limit=float(os.getenv('DD_COURSE_SPEED','48'))
    use_items=os.getenv('DD_COURSE_ITEMS')=='1'
    pickups=[]
    uses=[]
    hook('_ZN10ItemObjMgr22startItemShuffleSingleEib',lambda:pickups.append((i,reg(1))))
    hook('_ZN10ItemObjMgr22startItemShuffleDoubleEi',lambda:pickups.append((i,reg(1))))
    hook('_ZN10ItemObjMgr17setItemUseTriggerEih',lambda:uses.append((i,reg(1))))
    # Observe real state transitions separately from pad and shuffle signals.
    # The ARM ItemObj layout is also exercised by test_item_state.py.
    events_by_item=Counter()
    def item_event(event,obj):
        if obj:
            events_by_item[event,word(obj+0x120),word(obj+0x7c)]+=1
    for sym,event in (('13setStateEquipEbb','equip'),('15setStateReleaseEb','release'),('12setStateFallEb','fall')):
        name='_ZN7ItemObj'+sym
        assert name in pc,name
        hook(name,lambda event=event:item_event(event,reg(0)))
    for sym in ('12MakeHalfSpin','13MakeBombCrash','13MakeKameCrash','8MakeBurn','8MakeSpin'):
        name='_ZN9KartCrash'+sym+'EP7ItemObj'
        assert name in pc,name
        hook(name,lambda sym=sym:item_event(sym,reg(1)))
    def guide(b):
        nonlocal point
        speed=scalar(b+0x444)
        px,_,pz=vec(b+0x23c)
        fx,_,fz=vec(b+0x308)
        for _ in range(8):
            x,_,z=vec(word(point+4))
            dx,dz=x-px,z-pz
            if dx*dx+dz*dz>(800+12*speed)**2 or not word(point+24):break
            point=word(point+24)
        err=math.atan2(dx*fz-dz*fx,dx*fx+dz*fz)
        stick=max(-1,min(1,(-240*err+1450*scalar(b+0x2e8))/145))
        return (256 if speed<30 or abs(err)<.45 and speed<speed_limit else 0),stick
    # CPU time limit per simulated game call. Counting each instruction
    # is particularly expensive in the long eight-kart dynamics run.
    def step(name,arg):
        vm.reg_write(a.UC_ARM_REG_SP,0x3f00000)
        vm.reg_write(a.UC_ARM_REG_LR,0x3ff0000)
        vm.reg_write(a.UC_ARM_REG_R0,arg)
        vm.emu_start(pc[name],0x3ff0000,timeout=5000000)
        assert vm.reg_read(a.UC_ARM_REG_PC)==0x3ff0000,(name,i)
    full=os.getenv('DD_COURSE_FULL','1')=='1'
    last=None
    crashes={}
    held=0
    lap_history=[]
    results=[]
    finish_views=Counter()
    effects=Counter()
    exhaust=[]
    def emitter():
        label=string(reg(1))
        if not effects[label]:print('race emitter',label)
        effects[label]+=1
    hook('_ZN11JPEffectMgr9createEmtEPKcRKN9JGeometry5TVec3IfEE',emitter)
    panels=Counter()
    voice_start=len(kart_voices)
    tracked=[]
    table=pc['_ZN12_GLOBAL__N_1L11finishTableE']
    def byte(p):return vm.mem_read(p,1)[0]
    def ranks():return [word(c+0x88) for c in checks]
    def points():return [word(pc['gSequenceInfo']+0x298+4*k) for k in range(8)]
    observe_rear=os.getenv('DD_TRACE_REAR')=='1'
    poses=Counter()
    damage_begin=None
    durations=[]
    if observe_rear:
        # Probe the real PAL dead zone, slew and saturation before racing.
        b=bodies[0]
        saved=[(addr,bytes(vm.mem_read(addr,n))) for addr,n in
               ((pad+0x48,4),(b+0x390,16),(b+0x570,4))]
        try:
            vm.mem_write(b+0x390,bytes(16))
            vm.mem_write(b+0x570,struct.pack('<I',word(b+0x570)&~3))
            for x,n,want in ((.199,1,0),(.2,1,-.05),(1,25,-1),(-.2,1,-.95),
                             (-1,42,1),(0,10,.5),(0,11,0)):
                vm.mem_write(pad+0x48,struct.pack('<f',x))
                for _ in range(n):
                    invoke(pc['_ZN8KartGame10DoRollAnimEv'],word(b+0xf0))
                for off in (0x390,0x398):
                    assert abs(scalar(b+off)-want)<.0001,(x,off,scalar(b+off),want)
            print('PASS ARM PAL tandem dead zone, reversal, saturation and return to centre')
        finally:
            for addr,value in saved:vm.mem_write(addr,value)
    initial=points()
    for i in range(ticks):
        press,stick=guide(bodies[0]) if chapter(bodies[0]) in (3,4,5) else (0,0)
        if use_items and chapter(bodies[0])==5 and i%45==0:press|=0x400
        vm.mem_write(pad+0x48,struct.pack('<f',stick))
        vm.mem_write(pad+24,struct.pack('<II',press,press&~held))
        held=press
        if full:
            step('_ZN7RaceApp4calcEv',app)
        else:
            step('_ZN7RaceMgr8calcRaceEv',mgr)
            step('_ZN19GeographyObjManager17update_foregroundEv',geo)
            step('_ZN10ItemObjMgr4calcEv',items)
            step('_ZN7RaceApp8ctrlRaceEv',app)
        step('_ZN7RaceMgr12getRacePhaseEv',mgr)
        state=(reg(0),chapter(bodies[0]))
        if full and state[1]==6 and half(bodies[0]+0x59a)>2:
            cam=word(ctrl+0x200)
            shot=word(cam+0x114)
            eye,look=vec(cam+0x1e8),vec(cam+0x1f4)
            dist=math.dist(look,vec(bodies[0]+0x23c))
            if not finish_views[shot] or i%120==0:
                print('finish camera',i,byte(cam+0xe1),shot,tuple(map(round,eye)),tuple(map(round,look)),round(dist))
            finish_views[shot]+=1
            assert byte(cam+0xe1)==2 and math.isfinite(dist) and math.dist(eye,look)>1
            # Confirm the view matrix actually centers the current target.
            for axis in (0,1):
                row=struct.unpack('<4f',vm.mem_read(cam+0x80+16*axis,16))
                assert abs(sum(x*y for x,y in zip(row,look+(1,))))<.1
            tracked.append(dist)
        if observe_rear and state[1]==5:
            damage=word(bodies[0]+0xcc)
            flags=half(damage+4)&0x170
            if flags:
                if damage_begin is None:damage_begin=i
                assert i-damage_begin<600,(i,flags,byte(damage+7),half(damage+8))
            elif damage_begin is not None:
                durations.append((damage_begin,i-damage_begin))
                damage_begin=None
        if observe_rear and state[1]==5 and (i%15==0 or 1150<=i<1250):
            for seat in range(2):
                model=word(pc['_ZN12_GLOBAL__N_1L7driversE']+4*seat)
                before_pose=(word(model+0x154),word(model+0x144))
                assert before_pose[0]<42,(i,seat,before_pose)
                invoke(pc['_ZN11DriverModel6updateEt'],model,0)
                assert before_pose==(word(model+0x154),word(model+0x144)),(i,seat,before_pose)
                assert word(model+0x138)==(seat^byte(bodies[0]+0x5b2)),(i,seat)
                motion=word(model+0x158+4*before_pose[0])
                assert motion and word(motion+8)==before_pose[1],(i,seat,motion,before_pose)
                if word(model+0x138)!=1:continue
                clip=word(model+0x154)
                poses[clip]+=1
                if clip in (2,8):
                    motion=word(model+0x158+4*clip)
                    length=half(motion+6)
                    sample=scalar(model+0x228+4*(clip==8))
                    phase=scalar(model+0x144)
                    if poses[clip]==1:print('rear pose',i,seat,clip,length,sample,phase)
                    assert length>0 and -1.001<=sample<=1.001
                    assert abs(phase-.5*length*(1+sample))<.001,(i,clip,length,phase,sample)
        if i%120==0 or state!=last:
            print('step',i,'phase/chapter',state,'rank lap sector progress',[(word(c+0x88),word(c+0x2c),word(c+0x3c),progress(c)) for c in checks])
            print('path',i,hex(point),round(stick,2),round(scalar(bodies[0]+0x444)),tuple(round(x) for x in vec(bodies[0]+0x23c)))
            last=state
        lap=word(checks[0]+0x2c)
        if lap<=3 and (not lap_history or lap_history[-1]!=lap):
            lap_history.append(lap)
            print('lap transition',i,lap,word(checks[0]+0x84))
        for k,b in enumerate(bodies):
            attr=word(b+0x78)
            if attr in (7,8):
                panels[k,attr,bool(half(b+0x596))]+=1
            crash=word(b+0x584)
            if k in crashes and crashes[k][0]!=crash:
                prev,t=crashes.pop(k)
                print('recovered',k,prev,i-t,i,crash)
            if crash in (1,7,15,18):
                crashes.setdefault(k,(crash,i))
                assert i-crashes[k][1]<600,(i,k,crash)
        if i%120==0 and os.getenv('DD_TRACE_CPU4'):
            b=bodies[4]
            print('cpu4',i,tuple(round(x) for x in vec(b+0x23c)),tuple(round(x,2) for x in vec(b+0x308)),round(scalar(b+0x444),2),round(scalar(b+0x380),2),word(b+0x5a4),hex(word(b+0x570)),hex(word(b+0x574)),hex(word(b+0x578)),word(b+0x584))
        if byte(pc['_ZN8Result2D9mDrawFlagE']):
            if not results:print('result',i,ranks(),points(),byte(table+100))
            results.append(points())
        if voice_start!=len(kart_voices):
            print('live kart PCM',i,kart_voices[voice_start:])
            voice_start=len(kart_voices)
        if full and i in (1200,1800,2400):
            for side in (0,1):
                scratch=0x3f10000
                invoke(pc['_Z15ddExhaustMatrixiiPA4_f'],0,side,scratch)
                if not reg(0):continue
                tip=tuple(scalar(scratch+12+16*row) for row in range(3))
                distance=math.dist(tip,vec(bodies[0]+0x23c))
                print('exhaust',i,side,tip,distance)
                assert math.isfinite(distance) and 1<distance<500
                exhaust.append(tip)
        if i==1500:assert chapter(bodies[0])>=5
        if state[1]==6 and half(bodies[0]+0x59a)>900:break
    if full:
        assert len(tracked)>300 and max(tracked)<500 and len(set(finish_views)-{0xffffffff})>=2,finish_views
        print('PASS ARM finish camera follows kart across course areas',finish_views,max(tracked))
    if observe_rear:
        print('rear motion samples',poses,'damage intervals',durations)
        assert poses[2]>0 and not any(poses[k] for k in (3,4,9,10))
    for event in sorted({e for e,_,_ in events_by_item}):
        rows=[(owner,kind,n) for (e,owner,kind),n in events_by_item.items() if event==e]
        print('item calls',event,'total',sum(n for _,_,n in rows),'player owned',[(kind,n) for owner,kind,n in rows if owner==0])
    print('particle requests',effects)
    print('event audio',event_audio)
    print('moving audio',moving_audio)
    print('object audio',object_audio)
    print('race audio',race_audio,'distinct motor rates',len(motor_rates))
    if full and use_items:
        print('opponent updates',rival_updates,'stereo positions',len(rival_pans))
        assert len(rival_pans)>30 and min(rival_pans)<100 and max(rival_pans)>156
        for channel in range(26,29):
            assert rival_updates[channel,False]>rival_updates[channel,True]>0
        assert len(set(exhaust))>=3 and effects['mk_kinokoDash_a']>0
        assert effects['mk_kinokoDash_a']==effects['mk_kinokoDash_b']
        assert any(ch==23 for ch,id in race_audio)
        assert len(motor_rates)>50 and sum(ch==0 for ch,id in race_audio)>=3
        assert any(ch==1 for ch,id in race_audio)
        assert len({ch for ch,id in race_audio if id>>16==3})>=2
        print('PASS ARM signal, acceleration, deceleration, impacts and both occupants')
    print('panel contacts by kart, attr and active timer',panels)
    print('boxes and uses',Counter(k for _,k in pickups),Counter(k for _,k in uses))
    if use_items:
        assert any(k==0 for _,k in pickups) and any(k==0 for _,k in uses)
    assert word(checks[0]+0x2c)==3 and vm.mem_read(checks[0]+0x29,1)[0]
    assert sorted(word(c+0x88) for c in checks)==list(range(1,9))
    times=[word(word(checks[0]+0x14)+4*j) for j in range(3)]
    print('finish',i,lap_history,times,word(checks[0]+0x84),ranks(),initial,points(),len(results),byte(table+100))
    assert lap_history==[0,1,2,3] and min(times)>0 and sum(times)==word(checks[0]+0x84)
    assert all(byte(c+0x29) for c in checks)
    assert len(results)>=60 and byte(table+100) and all(p==results[0] for p in results)
    assert points()==[v+[10,8,6,4,3,2,1,0][r-1] for v,r in zip(initial,ranks())]
    print('PASS ARM three player laps, eight GP ranks and stable result points',i,'full calc',full)
    # Exercise the real PauseManager -> Result2D path on the settled table.
    drawn=[]
    hook('_ZN9J2DScreen4drawEffPK14J2DGrafContext',lambda:drawn.append(reg(0)))
    before=sum(batches.values())
    step('_ZN12PauseManager4drawEv',word(pc['_ZN12PauseManager5mThisE']))
    panels=[word(table)]+[word(table+off+4*k) for off in (4,68) for k in range(8)]
    print('result draw',len(drawn),'panels',len(set(panels)),'vertices',sum(batches.values())-before)
    assert len(set(panels))==17 and 0 not in panels and set(panels)<=set(drawn)
    assert sum(batches.values())>before
    print('PASS ARM original GP layout, eight rows and eight point panels submitted')
course_probe(int(os.environ['DD_COURSE_TICKS']))
