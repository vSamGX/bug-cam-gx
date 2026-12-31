"""replay.py collect <folders or files...>   copies every F-Zero GX replay found (.gci, .raw memory cards; only read) to out/replays, once each
replay.py list                             what they hold and whether they add up
from replay import Replay;  r=Replay('out/replays/x.gci');  r.course, r.racers, r.events, r.inputs, r.frames(slot)"""
import sys,os,glob,struct,hashlib
KIND={0:'place',2:'near',3:'fall',5:'start',6:'finish',7:'lap'}
class Bits:
    def __init__(s,d):s.d=d;s.p=0
    def __call__(s,n):  # first bit is the highest one of the value; bits of a byte from the lowest
        v=0
        for _ in range(n):v=v<<1|(s.d[s.p>>3]>>(s.p&7)&1);s.p+=1
        return v
    def f(s):return struct.unpack('>f',struct.pack('>I',s(32)))[0]
class Replay:
    def __init__(s,path,g=None):
        g=g or open(path,'rb').read();s.path=path;s.game=g[:4].decode();s.name=g[8:40].split(b'\0')[0].decode();s.data=g[0x20A0:];s.info=g[0x44:0x84];b=Bits(s.data)
        b(8);s.version=b(7);s.course=b(6);s.seed=b(32);s.tick=b(32);s.count=b(5);s.laps=b(3);s.mode=b(2);s.flag=b(1);s.kind=b(7);s.racers=[]
        for i in range(s.count):
            r=dict(human=b(1),machine=b(6),unk4=b(5) if s.version>=3 else 0,level=b(7) if s.version>=2 else 0)
            if r['human']:
                r['colour']=b(2)
                if s.version<2:r['level']=b(7)
                r['custom']=b(1)
                if r['custom']:r['record']=bytes(b(8) for _ in range(0x81C0))
            s.racers.append(r)
        n=sum(r['human'] for r in s.racers);s.humans=n
        if s.version>=4:s.a=[b(1) for _ in range(n)]
        s.b=[b(2)+1 for _ in range(n)];s.missed=b(20) if s.version>=5 else 0;s.events=[]
        for _ in range(b(8)):
            e=dict(first=b(14),last=b(14),kind=b(4),index=b(5),value=b(5),count=b(5),result=b(5),stage=b(5));e['pos']=[([b.f() for _ in range(3)],[b.f() for _ in range(3)]) for _ in range(n)];e['cam']=([b.f() for _ in range(3)],[b.f() for _ in range(3)]);s.events.append(e)
        s.inputs=[];s.at=b.p;s.n=b(13 if s.game[3]=='J' else 14)+1
        for _ in range(s.n):q,br,pi,si,c,st,ac=b(8),b(8),b(7),b(7),b(8),b(8),b(8);s.inputs.append((q,st,ac,br,pi,si,c))
        s.end=b.p
    def japanese(s):  # the same replay in the Japanese layout: the number of button runs takes 13 bits there, 14 in the others
        if s.game[3]=='J':return s.data
        if s.n>8192:raise ValueError('too many button runs for the Japanese game')
        v=int.from_bytes(s.data,'little');low=v&((1<<s.at)-1);return (low|v>>(s.at+1)<<s.at).to_bytes(len(s.data),'little')
    def frames(s,slot=0):return sum(i[6]+1 for i in s.inputs if i[0]&7==slot|4)
def cards(d):  # every file on a raw memory card
    for i in range(127):
        e=d[0x2000+64*i:0x2040+64*i]
        if e[:3]!=b'GFZ':continue
        c,n=struct.unpack('>HH',e[0x36:0x3a]);o=b''
        for _ in range(n):
            o+=d[c*8192:c*8192+8192];c=struct.unpack('>H',d[0x6000+0xa+2*(c-5):0x6000+0xa+2*(c-5)+2])[0]
            if c in(0,0xffff):break
        yield e+o
MON='JAN FEB MAR APR MAY JUN JUL AUG SEP OCT NOV DEC'.split()
def tapes(paths):
    """the replays our program can play, from .gci files, .raw memory cards and folders: [(32 bytes for the list in the mod, file for the disc)], sorted by track, then by length; and how many were left out"""
    import re;P=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));T=[int(x) for x in re.findall(r'\{(\d+), "[^"]*", "[^"]*"\}',open(P+'/src/debugcam.c').read())];L={};out=0
    for a in paths:
        for p in([a] if os.path.isfile(a) else sorted(glob.glob(a+'/**/*',recursive=True))):
            x=p.lower().rsplit('.',1)[-1]
            if x not in('gci','raw') or not os.path.isfile(p):continue
            d=open(p,'rb').read()
            for g in(cards(d) if x=='raw' else [d]):
                if g[:3]!=b'GFZ' or g[8:11]!=b'fzr':continue
                try:
                    r=Replay(p,g)
                    if r.count!=1 or r.humans!=1 or r.course not in T or r.missed<60 or r.end>8*len(r.data):raise ValueError
                    b=r.japanese()[:(r.end+7)//8];b+=bytes(-len(b)%32)
                except (ValueError,IndexError):out+=1;continue
                w=re.match(r'(\d\d)/(\d\d)/(\d\d) (\d\d):(\d\d)',g[0x64:0x84].split(b'\0')[0].decode('latin1'));h=r.racers[0]
                when='%d %s 20%s  %s %s'%(int(w[3]),MON[int(w[2])-1],w[1],w[4],w[5]) if w and 0<int(w[2])<13 else ''
                L.setdefault(b,(T.index(r.course),r.missed,struct.pack('>4BI24s',r.course,h['machine'],h['colour'],h['custom']|(r.game[3]!='J')<<1,r.missed,when.encode()),b))
    S=sorted(L.values(),key=lambda x:(x[0],x[1],x[2],len(x[3]),x[3]));return [(x[2],x[3]) for x in S[:63]],out+max(0,len(S)-63)
if __name__=='__main__':
    O='out/replays/';os.makedirs(O,exist_ok=True)
    if sys.argv[1]=='collect':
        n=0
        for a in sys.argv[2:]:
            for p in([a] if os.path.isfile(a) else glob.glob(a+'/**/*',recursive=True)):
                x=p.lower().rsplit('.',1)[-1]
                if x not in('gci','raw') or not os.path.isfile(p):continue
                d=open(p,'rb').read()
                for g in(cards(d) if x=='raw' else [d]):
                    if g[:3]==b'GFZ' and g[8:11]==b'fzr':q=O+'%s_%s.gci'%(g[:4].decode(),hashlib.md5(g[0x40:]).hexdigest()[:8]);n+=not os.path.exists(q);open(q,'wb').write(g)
        print('new',n)
    for p in sorted(glob.glob(O+'*.gci')):
        try:
            r=Replay(p);h=[x for x in r.racers if x['human']];print(os.path.basename(p)[:-4],'v%d course %2d kind %3d racers %2d laps %d players %d machine %s%s level %s runs %d frames %d missed %d events %s size ok %s'%(r.version,r.course,r.kind,r.count,r.laps,r.humans,[x['machine'] for x in h],' custom' if any(x['custom'] for x in h) else '',[x['level'] for x in h],r.n,r.frames(),r.missed,[(KIND.get(e['kind'],e['kind']),e['first']) for e in r.events],r.end/8<=len(r.data)))
        except Exception as e:print(os.path.basename(p),'cannot be read:',repr(e))
