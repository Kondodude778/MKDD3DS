"""Construct both 3DS pause layouts from the local PAL J2D template."""
import math
import struct


def member(data, target):
    if data[:4] != b'RARC' or len(data) < 64:
        raise ValueError('Bad RARC header')
    def u32(i):
        return struct.unpack_from('>I', data, i)[0]
    start = 32 + u32(12)
    strings = 32 + u32(52)
    count, directory = u32(40), 32 + u32(44)
    if directory + count * 20 > len(data):
        raise ValueError('Truncated RARC directory')
    for i in range(directory, directory + count * 20, 20):
        flags = u32(i + 4)
        if (flags >> 24) & 2:
            continue
        offset = strings + (flags & 65535)
        if data[offset:offset+len(target)+1].lower() == target + bytes(1):
            pos, size = start + u32(i+8), u32(i+12)
            if pos + size > len(data):
                raise ValueError('Invalid member bounds')
            return data[pos:pos+size]
    raise ValueError(f'Missing archive member {target!r}')


def chunks(b):
    i = 32
    while i + 8 <= len(b):
        size = int.from_bytes(b[i+4:i+8], 'big')
        if not size:
            break
        if not 8 <= size <= len(b) - i:
            raise ValueError('Invalid J2D chunk')
        yield b[i:i+size]
        if b[i:i+4] == b'EXT1':
            return
        i += size


def pack(c,off,fmt,*v):struct.pack_into('>'+fmt,c,off,*v)
def generate(blo, modern):
 cs=list(chunks(blo))[:165]
 assert cs[-1][:4]==b'EXT1' and cs[85][16:24]==b'\0NSingle'
 template={x[24:32].lstrip(b'\0').decode():x for x in cs if x[:4] in (b'PIC2',b'TBX2',b'WIN2')}


 # The original kr animation moves the entire group. All customised children
 # have static transforms so the original controller BCK cannot displace them.
 seq=cs[:9]+cs[85:87]
 def pane(name,mat,x,y,w,h,angle=0,anchor=4):
  c=bytearray(template[name])
  pack(c,18,'HBB',65535,1,anchor)
  c[24:32]=('ctl%05d'%len(seq)).encode()
  pack(c,40,'10f',w,h,1,1,0,0,angle,x,y,0)
  if mat is not None:pack(c,84,'H',mat)
  seq.append(c)
  return c
 def pic(m,x,y,w,h,an=0):return pane('PICT_037',m,x,y,w,h,an)
 deck=pic(66,304,167,216,164)
 deck[24:32]=b'PICT_037'
 lines=iter([*range(67,83),*range(2,17)])
 def route(*p):
  for (x,y),(u,v) in zip(p,p[1:]):
   dx,dy=u-x,v-y
   # white3_1 has opaque pixels in the upper half only.
   angle=math.atan2(dy,dx)
   pic(next(lines),(x+u)/2-1.6*math.sin(angle),(v+y)/2+1.6*math.cos(angle),math.hypot(dx,dy)+1.4,6.4,-math.degrees(angle))
 route((184,177),(198,177),(219,145))
 route((400,158),(416,158),(416,243),(431,258))
 route((388,172),(388,212),(350,250),(350,258))
 if modern:
  route((184,89),(198,89),(216,92))
  route((184,111),(199,111),(204,106),(365,106),(365,145),(376,158))
  route((276,77),(251,92))
  route((424,67),(410,67),(389,92))
  route((424,132),(402,132),(388,144))
  route((424,119),(409,119),(397,107),(372,107),(357,92))
 else:
  route((184,89),(201,89),(218,92))
  route((193,89),(193,70),(210,53),(370,53),(389,72),(389,91))
  route((424,78),(418,78),(397,99),(364,99),(357,92))
  route((424,138),(396,138),(388,144))
  route((396,138),(383,138),(376,146),(376,158))
  route((424,125),(411,125),(392,106),(265,106),(251,92))
 def caption(s,m,x,y,w,size=24,title=False):
  c=pane('TEXT_043' if title else 'TEXT_038',m,x,y,w,34)
  pack(c,90,'HH',size,size);n=len(s)
  c[112:]=s.encode()+bytes(8-n%8)
  pack(c,4,'I',len(c));pack(c,80,'H',32+n);pack(c,108,'HH',n+1,n)
 def card(i,x,y,w,s,m,keys,size=24):
  window=[83,85,87,89,91,93,26][i]
  c=pane('WIND_008',None,x,y,w,71,anchor=0)
  pack(c,96,'4H',*([window]*4));pack(c,110,'HH',w-16,55);pack(c,116,'H',window+1)
  pic(95+i if i<6 else 28,x+w/2,y+23,w-6,8)
  caption(s,m,x+w/2,y+46,w-8,size)
  for j,k in enumerate(keys):
   px=x+w/2+(j-(len(keys)-1)/2)*(53 if len(keys)==3 else 64)
   idx,ww,hh,rot={'L':(107,29,29,20),'R':(108,29,29,340),'Z':(109,46,42,0),'z':(31,46,42,0),'C':(110,29,29,0),'X':(111,22,33,0),'Y':(112,40,27,0),'A':(113,29,29,0),'B':(114,29,29,0)}[k]
   pic(idx,px,y+10,ww,hh,rot)
 if modern:
  card(0,11,66,174,'USE ITEMS',102,'LY')
  card(6,217,9,174,'SWITCH',103,'Z')
  card(1,423,29,174,'DRIFT',104,'R')
  card(2,423,115,174,'REAR VIEW',20,'Xz')
 else:
  card(0,11,66,174,'DRIFT',104,'LR')
  card(1,423,29,174,'SWITCH',103,'Z')
  card(2,423,115,174,'USE ITEMS',102,'XYz')
 card(3,11,152,174,'STEER',105,'C')
 card(4,377,258,199,'ACCELERATE',101,'A',23)
 card(5,97,258,269,'BRAKE / REVERSE',106,'B',23)
 caption('PAUSED',115,109,31,180,20,True)
 pic(116,67,45,84,4,180);pic(117,151,45,84,4)
 seq.extend(cs[135:])
 out=bytearray(blo[:32]+b''.join(seq));out+=bytes(-len(out)%32)
 pack(out,8,'II',len(out),len(seq))
 return out

def restyle(b):
 parts=[];i=32
 while i<len(b):
  size=int.from_bytes(b[i+4:i+8],'big');assert 8<=size<=len(b)-i
  p=bytearray(b[i:i+size]);i+=size
  if p[:4]==b'PIC2':
   m=int.from_bytes(p[84:86],'big')
   if 67<=m<=82 or 2<=m<=16:continue
   if m in (116,117):
    p[112:128]=bytes.fromhex('ffffffff ffffff00 ffffffff ffffff00')
   if m==66:
    parts.append(p)
    p=bytearray(p);p[24:32]=b'LINES291'
    struct.pack_into('>H',p,84,1)
    struct.pack_into('>ff',p,40,176*608/400,120*448/240)
    struct.pack_into('>ff',p,68,304,84*448/240)
  parts.append(p)
  if p[:4]==b'EXT1':break
 result=bytearray(b[:32]+b''.join(parts));result+=bytes(-len(result)%32)
 struct.pack_into('>II',result,8,len(result),len(parts))
 return result


def pause_layout(locale):
    blo = member(locale, b'pause2.blo')
    def array(label, modern):
        data = restyle(generate(blo, modern))
        rows = [','.join(map(str, data[i:i+64])) + ',' for i in range(0, len(data), 64)]
        return '\n'.join(['alignas(32) static const unsigned char ddSolo' + label + '289[]={',
                           *rows, '};', ''])
    return array('Modern', True) + '\n' + array('Classic', False)
