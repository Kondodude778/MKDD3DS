# Isolated GPU submission test with a synthetic final order. Full gameplay
# and point assignment are tested independently by course_probe.
exec(Path(__file__).with_name('race_gpu_probe.py').read_text())
mgr=word(pc['_ZN7RaceMgr12sRaceManagerE'])
vm.mem_write(word(mgr+0x18)+0x2a,b'\1')
for i in range(8):
    checker=word(mgr+0x48+4*i)
    vm.mem_write(checker+0x29,b'\1')
    vm.mem_write(checker+0x84,struct.pack('<II',120345+i*1312,i+1))
table=word(pc['_ZL9gpResults'])
invoke(pc['_ZN8Result2D4calcEP11KartGamePad'],table,0)
assert vm.mem_read(pc['_ZN8Result2D9mDrawFlagE'],1)[0]
begin_frame()
before=word(pc['ddPicaRejected'])
trace_result('lookup')
invoke(pc['_ZN8Result2D4drawEv'],table)
print('panel GPU calls',calls,'rejects',word(pc['ddPicaRejected'])-before)
assert calls['direct']>=150 and word(pc['ddPicaRejected'])==before
print('PASS ARM result GPU submission')
