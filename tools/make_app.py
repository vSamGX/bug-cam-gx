"""make_app.py   builds dist/Bug Cam GX.exe (run tools/build.py first). It holds our own program only, no game files."""
import os,re,struct,subprocess,math
P=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));os.chdir(P)
import sys;sys.path.insert(0,'tools');import build
ZIG=build.ZIG
rel=open('build/fz.testmode.rel','rb').read();k,o=next((int(l.split()[1]),int(l.split()[2],16)) for l in open('build/fz.testmode.sym') if l.startswith('EXTRA '))
L=[l.split() for l in open('build/fz.testmode.sym')];kt,ot=next((int(l[1]),int(l[2],16)) for l in L if l[0]=='TAPE')
at=struct.unpack('>I',rel[0x4c+8*k:0x50+8*k])[0]+o;assert rel[at]==0xFF
N={int(a):b for a,b in re.findall(r'\{(\d+), "[^"]*", "([^"]*)"\}',open('src/debugcam.c').read())};assert len(N)==37
tat=struct.unpack('>I',rel[0x4c+8*kt:0x50+8*kt])[0]+ot;assert rel[tat]==0xFF
open('app/made.h','w').write('#define TAPE_AT %d\nstatic const int ORDER[100] = {%s};\n'%(tat,', '.join('[%d] = %d'%(a,i) for i,a in enumerate(N)))+'#define EXTRA_AT %d\nstatic const char *NAMES[100] = {%s};\n'%(at,', '.join('[%d] = "%s"'%x for x in sorted(N.items()))))
def icon(s):  # a film camera in the menu's colours
    px=bytearray()
    for y in range(s-1,-1,-1):
        for x in range(s):
            u,v=(x+.5)/s,(y+.5)/s;c=(int(4+10*v),int(14+40*v),int(40+70*v),255)
            if min(u,v,1-u,1-v)<.05:c=(90,220,255,255)
            body=.16<u<.62 and .42<v<.76;lens=.62<=u<.84 and abs(v-.59)<.05+.13*(u-.62)/.22;reel=any(math.hypot(u-a,v-.3)<.115 for a in(.27,.51))
            if body or lens or reel:c=(255,200,40,255)
            if any(math.hypot(u-a,v-.3)<.04 for a in(.27,.51)):c=(0,6,20,255)
            px+=bytes((c[2],c[1],c[0],c[3]))
    return struct.pack('<IiiHHIIiiII',40,s,2*s,1,32,0,0,0,0,0,0)+px+bytes(((s+31)//32*4)*s)
I=[(s,icon(s)) for s in(16,32,48,64)];off=6+16*len(I);h=struct.pack('<HHH',0,1,len(I));b=b''
for s,d in I:h+=struct.pack('<BBBBHHII',s,s,0,0,1,32,len(d),off+len(b));b+=d
open('build/app.ico','wb').write(h+b);open('build/app.rc','w').write('1 ICON "app.ico"\n')
os.makedirs('dist',exist_ok=True);e=dict(os.environ,ZIG_GLOBAL_CACHE_DIR=P+'/build/cache',ZIG_LOCAL_CACHE_DIR=P+'/build/cache')
r=subprocess.run([ZIG,'cc','-target','x86_64-windows-gnu','-std=c23','-O2','-s','-municode','-Wl,--subsystem,windows','app/app.c','build/app.rc','-o','dist/Bug Cam GX.exe','-lgdi32','-lcomdlg32','-lshell32','-lole32','-lmsimg32','-lwinhttp','-lbcrypt','-Wno-microsoft-cast'],env=e)
if r.returncode:raise SystemExit(1)
print('dist/Bug Cam GX.exe',os.path.getsize('dist/Bug Cam GX.exe'))
