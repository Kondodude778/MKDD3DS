# Isolated fixture after normal boot. Place kart zero at a live course
# box and let the game perform collision, shuffle and equipment.
def probe_items():
    import struct
    ctrl=word(pc['_ZN8KartCtrl5mCtrlE'])
    manager=word(pc['_ZN7RaceMgr12sRaceManagerE'])
    body=word(ctrl+0xa0)
    items=word(pc['_ZN10ItemObjMgr8gItemMgrE'])
    geo=word(pc['_ZN19GeographyObjManager4gMgrE'])
    boxes=set()
    rolls=[]
    def put(p,fmt,*args):vm.mem_write(p,struct.pack('<'+fmt,*args))
    def pos(p):return struct.unpack('<fff',vm.mem_read(p,12))
    def scenery():invoke(pc['_ZN19GeographyObjManager4calcEv'],geo)
    def tick():invoke(pc['_ZN10ItemObjMgr4calcEv'],items)
    def equipped():
        result=[]
        for seat in (0,1):
            invoke(pc['_ZN10ItemObjMgr16getKartEquipItemEih'],items,0,seat)
            result.append(reg(0))
        return result
    # Release the intro hold when measuring the live kart, as at GO.
    invoke(pc["_ZN9GameAudio10Parameters11setDemoModeEh"],0)
    put(body+0x578,'I',word(body+0x578)&~0x200)
    sounds=Counter()
    def heard():
        key=(hex(reg(1)),*vm.mem_read(reg(0)+0x48,1),*vm.mem_read(reg(0)+0x66,1))
        if not sounds[key]:print('kart sound, kill, class',key)
        sounds[key]+=1
    hook('_ZN9GameAudio12KartSoundMgr5setSeEm',heard)
    hook('ddKartCue',lambda:sounds.update([reg(0)]))
    if os.environ['DD_ITEM_PROBE']=='board':
        vm.ctl_flush_tb()
        game=word(body+0xf0)
        layout=pc['_ZN12_GLOBAL__N_1L10raceLayoutE']
        hud=word(word(pc['_ZN10J2DManager5mThisE'])+0x34)
        hook('_ZN10J2DManager12isStartGo321Ev',lambda:ret(1))
        for metric,expect in ((0,54),(1,37)):
            put(pc['_ZN10KartLocale11msSpeedUnitE'],'I',metric)
            put(body+0x444,'f',50.)
            invoke(pc['_ZN6Race2D4calcEv'],hud)
            for j,n in enumerate((expect%10,expect//10)):
                assert word(layout+180+j*8)==word(layout+272+4*n),(metric,j,n)
        print('PASS ARM PAL metric and UK gauges, raw 108 gives 54 and 37')
        for attr,contacts,timer,flag in [(7,0,0,0),(1,4,0,0),(7,4,20,0x20000000),(8,4,60,0x20000)]:
            put(body+0x570,'Q',0)
            put(body+0x596,'H',0)
            put(body+0x50,'I',0)
            put(body+0x78,'I',attr)
            put(body+0x5a4,'I',contacts)
            prev=len(kart_voices)
            invoke(pc['_ZN8KartGame11DoActionMgrEv'],game)
            print('panel',attr,contacts,half(body+0x596),hex(word(body+0x570)),kart_voices[prev:])
            assert half(body+0x596)==timer
            if timer:
                assert word(body+0x570)&(flag|0x8000)==flag|0x8000
                assert len(kart_voices)==prev+1 and kart_voices[-1][0]==4
                put(body+0x596,'H',1)
                invoke(pc['_ZN8KartGame11DoActionMgrEv'],game)
                assert half(body+0x596)==timer and len(kart_voices)==prev+1
                put(body+0x78,'I',0)
                for _ in range(timer):invoke(pc['_ZN9KartStrat6DoDashEv'],word(body+0xec))
                assert not half(body+0x596) and not word(body+0x570)&(flag|0x8000)
            else:assert len(kart_voices)==prev
        anime=word(ctrl+0x80)
        rear=word(body+0x18)
        for flag,state,clip in ((16,0x8e,34),(32,0x8c,32),(0x2000000,0x6c,38),(0x4000000,0x6d,39)):
            put(anime+16,'Q',flag)
            for t in range(2):
                invoke(pc['_ZN9KartAnime7DoAnimeEi'],anime,0)
                actual=(word(rear+0xa8),word(rear+0x154),word(rear+0x144))
                print('impact request',hex(flag),actual)
                assert actual==(state,clip,t*0x3f800000)
                assert not word(anime+16)&flag
        print('PASS ARM left/right attack and danger, consumed once and advanced')
        print('PASS ARM grounded boost strips, timer refresh and expiry, single PCM cue')
        return
    for k in range(8):put(word(manager+0x48+4*k)+0x88,'I',8 if k==0 else k)
    hook('_ZN10GeoItemBox4calcEv',lambda:boxes.add(reg(0)))
    for sym in ('_ZN10ItemObjMgr22startItemShuffleSingleEib','_ZN10ItemObjMgr22startItemShuffleDoubleEi'):
        hook(sym,lambda s=sym:rolls.append((s,reg(1))))
    # The fast timeout-based Unicorn runner already translated the box at boot.
    vm.ctl_flush_tb()
    scenery()
    print('boxes',len(boxes),[(hex(o),pos(o+4),word(o+0x17c),word(o+0x10c),hex(word(o+0xf0))) for o in sorted(boxes)[:3]])
    assert boxes and equipped()==[0,0]
    for _ in range(24):scenery()
    if os.environ['DD_ITEM_PROBE']=='boxes':
        models={word(word(o+0x68)) for o in boxes}
        print('box model count',len(models),'null',0 in models)
        assert len(models)==len(boxes) and 0 not in models
        submitted=set()
        hook('_ZN8J3DModel5entryEv',lambda:submitted.add(reg(0)))
        # The boot fixture stops before drawing the first already locked
        # scene. Begin an independent scene pass with a fresh buffer.
        buf=word(word(manager+0x1c)+12)
        calculated=set()
        hook('_ZN8J3DModel4calcEv',lambda:calculated.add(reg(0)))
        invoke(pc['_ZN10DrawBuffer5resetEv'],buf)
        invoke(pc['_ZN13GeoDrawBuffer6updateEv'],buf)
        print('calculated boxes',len(models & calculated),'all entries',len(submitted))
        assert models<=calculated
        print('submitted boxes',len(models & submitted),'of',len(models))
        assert models<=submitted
        print('PASS ARM normal and double box instances reach J3D model entry')
        return
    box=next(o for o in sorted(boxes) if word(o+0x17c)==2 and word(o+0x10c)==1)
    x,y,z=pos(box+4)
    put(body+0x23c,'fff',x,y-75,z)
    put(body+0x578,'I',word(body+0x578)|4)
    scenery()
    print('pickup',hex(box),rolls,word(box+0x17c))
    assert rolls and rolls[0][1]==0
    assert kart_voices[-1][:2]==(5,16666)
    # Only enable the normal HUD gate. Observe game-selected pane and
    # texture references, without rasterization or texture injection.
    hook('_ZN10J2DManager12isStartGo321Ev',lambda:ret(1))
    layout=pc['_ZN12_GLOBAL__N_1L10raceLayoutE']
    hud=word(word(pc['_ZN10J2DManager5mThisE'])+0x34)
    import struct
    def pose(path,f):
        return struct.unpack('<fff',vm.mem_read(layout+484+(path*39+f)*12,12))
    print("slot transforms",[(pose(j,0),pose(j,38)) for j in range(2)])
    for j in range(2):
        for f in (0,38):
            expected=(228,48.5,.659) if j ^ (f==38) else (164,53.5,1)
            assert all(abs(x-y)<.01 for x,y in zip(pose(j,f),expected))
    preview=[]
    for i in range(160):
        invoke(pc['_ZN6Race2D4calcEv'],hud)
        interval=5 if i<80 else 10 if i<120 else 15
        assert (word(layout+468),word(layout+472))==(interval,i%interval)
        preview.append(word(layout+40))
        tick()
        held=equipped()
        if any(held):break
    print('held',i,[(hex(o),word(o+0x7c),word(o+0x118)) if o else None for o in held])
    assert sum(bool(o) for o in held)==1 and i==130
    print('PASS ARM single course box, collision through 131 roulette ticks to held item')
    changes=[t for t,image in enumerate(preview) if not t or image!=preview[t-1]]
    print('roulette',changes,[hex(v) for v in preview[:6]])
    # PAL compares the new choice to the outgoing icon, so adjacent
    # previews can repeat. Validate the timer independently of the texture.
    refresh=list(range(0,80,5))+[80,90,100,110,120]
    assert all(preview) and set(changes)<=set(refresh) and len(changes)>=10
    print('slot PCM',kart_voices,sounds)
    assert sum(k==0 and n>0 for k,n,_ in kart_voices)==1
    assert all(tex in {word(layout+52+4*k) for k in (0,2,15,3,5,18,6,10,13,21,26)} for tex in preview)
    print('PASS ARM HUD previews GP items every 5/10/15 ticks before equipment')
    def icon(n,seat=0):
        invoke(pc['_ZN6Race2D4calcEv'],hud)
        pane=word(layout+36+8*seat)
        used=word(layout+40+8*seat)
        expected=word(layout+52+4*n)
        print('hud',seat,n,hex(pane),hex(used),hex(expected))
        assert pane and used and used==expected
    icon(18)
    print('decision PCM',kart_voices)
    assert kart_voices[-2][0:2]==(0,0) and kart_voices[-1][0]==2
    group=held[1]
    assert group and word(group+0x7c)==18
    invoke(pc['_ZN8KartCtrl14GetCoDriveContEi'],ctrl,0)
    pad=reg(0)
    game=word(body+0xf0)
    put(word(body+0xc4),'B',5)
    def use(trigger):
        put(pad+24,'II',trigger,trigger)
        invoke(pc['_ZN8KartGame8DoStatusEv'],game)
        invoke(pc['_ZN8KartCtrl11DoContPasteEi'],ctrl,0)
        tick()
    if os.environ['DD_ITEM_PROBE']=='drop':
        kart_item=word(body+0xf4)
        for _ in range(25):tick()
        invoke(pc['_ZN8KartItem8FallItemEv'],kart_item)
        assert equipped()==[0,group]
        invoke(pc['_ZN7ItemObj20getSuccessionItemNumEv'],group)
        assert reg(0)==1,reg(0)
        tick()
        icon(29)
        print('PASS ARM light hit leaves one mushroom of three')
        invoke(pc['_ZN8KartItem11FallAllItemEv'],kart_item)
        assert equipped()==[0,0]
        tick()
        print('PASS ARM full drop releases last mushroom and frees passenger slot')
        box=next(o for o in sorted(boxes) if word(o+0x17c)==2 and word(o+0x10c)==12)
        x,y,z=pos(box+4)
        put(body+0x23c,'fff',x,y-75,z)
        put(word(manager+0x48)+0x88,'I',1)
        scenery()
        for _ in range(156):tick()
        pair=equipped()
        assert all(pair),pair
        print('double after fall',[word(o+0x7c) for o in pair])
        invoke(pc['_ZN8KartItem8FallItemEv'],kart_item)
        assert equipped()==pair
        put(word(body+0xcc)+4,'H',8)
        invoke(pc['_ZN8KartItem8FallItemEv'],kart_item)
        assert equipped()==[0,0]
        assert all(word(o+0x118)==4 for o in pair)
        tick()
        print('PASS ARM light hit preserves singles and heavy damage drops both seats')
        return
    def passenger_state():return word(word(body+0x18)+0xa8)
    for left in [2,1,0]:
        use(0x400)
        print('boost animation',passenger_state())
        assert passenger_state()==15
        for _ in range(4):use(0)
        assert equipped()[1]==group
        use(0)
        print('mushroom',left,hex(word(body+0x570)),half(body+0x596),equipped())
        assert half(body+0x596)==80 and word(body+0x570)&0xc000==0xc000
        if left:
            assert equipped()[1]==group
            invoke(pc['_ZN7ItemObj20getSuccessionItemNumEv'],group)
            assert reg(0)==left,reg(0)
            icon(24 if left==2 else 29)
        else:assert equipped()==[0,0]
    print('PASS ARM three X presses, three mushroom boosts and empty passenger slot')
    box=next(o for o in sorted(boxes) if word(o+0x17c)==2 and word(o+0x10c)==12)
    x,y,z=pos(box+4)
    put(body+0x23c,'fff',x,y-75,z)
    put(word(manager+0x48)+0x88,'I',1)
    scenery()
    print('double',hex(box),rolls)
    assert 'Double' in rolls[-1][0]
    assert kart_voices[-1][:2]==(5,23333)
    for i in range(131):tick()
    pair=equipped()
    assert all(pair) and pair[0]!=pair[1],pair
    print('PASS ARM double box, both seats equipped',[(word(o+0x7c),word(o+0x118)) for o in pair])
    if os.environ['DD_ITEM_PROBE']=='steal':
        for _ in range(25):tick()
        # Supply a qualifying body contact as produced by CheckBodyHit.
        # No forced inventory edits. Attacker 1 starts empty.
        attacker=word(ctrl+0xa4)
        def contact():
            put(attacker+0x5b8,'B',1)
            invoke(pc['_ZN8KartItem12CheckHitItemEv'],word(attacker+0xf4))
            put(attacker+0x5b8,'B',0)
        def taken():
            invoke(pc['_ZN10ItemObjMgr16getKartEquipItemEi'],items,1)
            return reg(0)
        assert not taken()
        contact()
        assert equipped()==[pair[0],0] and taken()==pair[1]
        assert word(pair[1]+0x120)==1 and word(pair[1]+0x118)==5
        for step in range(121):
            tick()
            if word(pair[1]+0x118)==1:break
        assert word(pair[1]+0x118)==1 and taken()==pair[1]
        print('PASS ARM body contact transfers rear item to attacker',step)
        contact()
        assert taken()==pair[1] and equipped()==[0,0]
        assert word(pair[0]+0x118)==4
        print('PASS ARM occupied attacker keeps own item and dislodges front item')
        return
    icon(3,0)
    icon(3,1)
    print('PASS ARM original HUD texture selection for 3/2/1 mushrooms and both banana slots')
    assert word(pair[1]+0x7c)==3
    # Verify model selection for each light pass. Capture calls before
    # they emit rendering commands. No GPU or framebuffer required.
    selected=[]
    def model():
        selected.append(reg(0))
        ret()
    hook('_ZN10ItemBanana6updateEv',model)
    def model_pass(mode,kart):
        selected.clear()
        invoke(pc['_ZN10ItemObjMgr6updateENS_23eDrawSimplModelItemTypeEi'],items,mode,kart)
        return sorted(selected)
    assert not model_pass(1,1) and not model_pass(2,0xffffffff)
    assert model_pass(1,0)==sorted(pair)
    print('PASS ARM held banana models selected only in owner light pass')
    for _ in range(25):tick()
    use(0x400)
    assert passenger_state()==19,passenger_state()
    rear=word(body+0x18)
    def pose(model):
        return word(model+0x154),struct.unpack('<f',vm.mem_read(model+0x144,4))[0]
    for t in range(6):
        if t:use(0)
        assert pose(rear)==(26,t),(t,pose(rear))
        if t<5:assert equipped()==pair
    print('PASS ARM rear throw BCA 25, frames 0 through 5 before release')
    print('drop',equipped(),word(pair[1]+0x118),pos(pair[1]+4),pos(pair[1]+0x70))
    assert equipped()==[pair[0],0]
    assert model_pass(1,0)==[pair[0]] and model_pass(2,0xffffffff)==[pair[1]]
    print('PASS ARM released banana moves to shared model pass')
    victim=word(ctrl+0xa4)
    x,y,z=pos(pair[1]+0x1c)
    put(victim+0x23c,'fff',x,y-75,z)
    scenery()
    tick()
    print('collision',hex(word(items+0x2c+0x44)),hex(pair[1]))
    assert word(items+0x2c+0x44)==pair[1]
    invoke(pc['_ZN8KartGame11DoActionMgrEv'],word(victim+0xf0))
    assert word(victim+0x584)==7
    print('PASS ARM dropped banana hit another kart through collision manager')
    # The checker reads the previous contact list. Advance the item
    # manager once after the victim has reacted.
    tick()
    def driver():return vm.mem_read(body+0x5b2,1)[0]
    def verify_role(n):
        assert driver()==n,(driver(),hex(word(body+0x570)),hex(word(body+0x574)))
        assert word(body+0x1c)==word(body+0x20+4*n)
        assert word(body+0x18)==word(body+0x20+4*(1-n))
        assert equipped()==[pair[0],0]
    def settle():
        expected=driver()
        weight=word(word(word(word(body)+4))+4)
        assert weight<3,weight
        actors=[word(body+0x18+4*seat) for seat in range(2)]
        lengths=[half(word(m+0x158+4*(5+i))+6) for i,m in enumerate(actors)]
        for step in range(120):
            verify_role(expected)
            for i,m in enumerate(actors):
                if step<lengths[i]:
                    assert word(m+0xa8)==0x62+2*weight+i,(step,i,weight,word(m+0xa8))
                    assert pose(m)==(5+i,step),(i,step,pose(m))
                else:
                    assert word(m+0x13c)==0 and pose(m)[0] not in (5,6)
            use(0)
            if not word(body+0x570)&0x80:
                assert step==max(lengths),(step,lengths)
                return step
        raise AssertionError('exchange did not finish')
    verify_role(0)
    assert passenger_state()==19
    for wait in range(90):
        use(0)
        if driver()==1:break
        verify_role(0)
    assert 0<wait<89
    print('PASS ARM rear banana throw blocks exchange until motion ends',wait)
    verify_role(1)
    assert word(body+0x570)&0x80
    icon(3,0)
    duration=settle()
    verify_role(1)
    print('PASS ARM automatic exchange after rear use, same owner, no draw ticks',duration)
    use(0x10)
    verify_role(0)
    assert settle()==duration
    verify_role(0)
    print('PASS ARM manual Z exchanges both role pointers and leaves inventory on its owner')
    # Move a CPU racer into a second single box. No input injection:
    # it must generate and consume its own button before DoContPaste.
    cpu=2
    rival=word(ctrl+0xa0+cpu*4)
    assert word(rival+0x578)&8
    put(rival+0x578,'I',word(rival+0x578)|4)
    put(word(rival+0xc4),'B',5)
    second=next(o for o in sorted(boxes) if word(o+0x17c)==2 and word(o+0x10c)==1)
    x,y,z=pos(second+4)
    put(rival+0x23c,'fff',x,y-75,z)
    scenery()
    print('computer pickup',rolls[-1])
    assert rolls[-1][1]==cpu
    used=[]
    hook('_ZN10ItemObjMgr17setItemUseTriggerEih',lambda:used.append((reg(1),reg(2))))
    observed=None
    for step in range(420):
        invoke(pc['_ZN8KartGame8DoStatusEv'],word(rival+0xf0))
        invoke(pc['_ZN8KartCtrl11DoContPasteEi'],ctrl,cpu)
        tick()
        invoke(pc['_ZN10ItemObjMgr16getKartEquipItemEi'],items,cpu)
        if reg(0) and observed is None:
            observed=word(reg(0)+0x7c)
            print('computer held',step,observed)
        if used:break
    assert observed is not None and used and used[0][0]==cpu,(step,observed,used)
    print('PASS ARM computer kart picks up and uses item before pad restore',step,observed,used)
    # Isolate invincibility using a synthetic contact on kart zero.
    hit=items+0x2c
    put(hit,'I',pair[1])
    put(body+0x570,'I',0x40000)
    invoke(pc['_ZN8KartGame11DoActionMgrEv'],game)
    assert word(body+0x584)==0
    put(body+0x570,'I',0)
    invoke(pc['_ZN8KartGame11DoActionMgrEv'],game)
    assert word(body+0x584)==7,word(body+0x584)
    print('PASS ARM injected reaction 0, invincibility blocks hit and normal kart half-spins')
probe_items()
