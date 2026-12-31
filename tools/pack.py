"""pack.py   build/ -> dist/Bug Cam GX: a Riivolution patch and a Dolphin starter that point at the user's own ISO"""
import os,sys,json,shutil,re,zipfile
H=os.path.dirname(os.path.abspath(__file__));P=os.path.dirname(H)
sys.path.insert(0,H);from disc import Disc
def label(s):return re.sub(r'[^ -Z]','',s.upper().replace('_',' '))[:29].strip() or 'MY TRACK'
def studio(src,name=None):
    """the tracks in a Studio export folder or mod zip: [(course, name, {file: bytes})]"""
    if os.path.isdir(src):F={os.path.relpath(os.path.join(r,f),src).replace('\\','/'):os.path.join(r,f) for r,_,fs in os.walk(src) for f in fs};rd=lambda k:open(F[k],'rb').read()
    else:
        z=zipfile.ZipFile(src);F={i.filename:i for i in z.infolist() if not i.is_dir() and i.file_size<40<<20};rd=lambda k:z.read(F[k])
    L={}
    for k in F:
        m=re.search(r'(?:^|/)(?:stage/)?(?:(st)|(COLI_COURSE))(\d\d)(\.(?:gma|tpl))?\.lz$',k)
        if m and (m[1] and m[4] or m[2] and not m[4]):L.setdefault(int(m[3]),{})[os.path.basename(k)]=k
        m=re.search(r'(?:^|/)t(\d\d)\.(gma|tpl)\.lz$',k)
        if m:L.setdefault(int(m[1]),{})['bg.%s.lz'%m[2]]=k
    return [(n,name,{a:rd(b) for a,b in f.items()}) for n,f in sorted(L.items()) if any(not a.startswith('bg.') for a in f)]
NAMES={int(a):b for a,b in re.findall(r'\{(\d+), "[^"]*", "([^"]*)"\}',open(P+'/src/debugcam.c').read())}
def build_files(iso,mods,replays=()):
    """all files of the mod: {path on the disc: bytes}. mods = [(folder or zip, name or None)]"""
    d=Disc(iso)
    if d.id!='GFZJ01':raise SystemExit('This is not the Japanese F-Zero GX (GFZJ01): '+iso)
    T=[]
    for s,n in mods:
        for c,_,f in studio(s):
            if c in NAMES:T.append((c,label((n+': ' if n else 'EDIT: ')+NAMES[c]),f))
    if len(T)>63:raise SystemExit('At most 63 Studio tracks fit in the list.')
    rel=bytearray(open(P+'/build/fz.testmode.rel','rb').read());out={'fz.title.rel':open(P+'/build/fz.title.rel','rb').read()}
    k,o=next((int(l.split()[1]),int(l.split()[2],16)) for l in open(P+'/build/fz.testmode.sym') if l.startswith('EXTRA '));at=int.from_bytes(rel[0x4c+8*k:0x50+8*k],'big')+o
    rel[at:at+64*32]=bytes(64*32)
    k,o=next((int(l.split()[1]),int(l.split()[2],16)) for l in open(P+'/build/fz.testmode.sym') if l.startswith('TAPE '));ta=int.from_bytes(rel[0x4c+8*k:0x50+8*k],'big')+o;rel[ta:ta+64*32]=bytes(64*32)
    if replays:
        from replay import tapes
        for i,(h,b) in enumerate(tapes(replays)[0]):rel[ta+32*i:ta+32*i+32]=h;out['gxr/%02d.bin'%(i+1)]=b
    for i,(c,n,f) in enumerate(T):
        back='bg.gma.lz' in f and 'bg.tpl.lz' in f;rel[at+32*i:at+32*i+32]=bytes((c,back))+n.encode()[:29].ljust(30,b'\0')
        for x in('st%02d.gma.lz'%c,'st%02d.tpl.lz'%c,'COLI_COURSE%02d.lz'%c):out['gxs%02d/%s'%(i+1,x)]=f.get(x) or d.read('stage/'+x)
        if back:
            for x in('bg.gma.lz','bg.tpl.lz'):out['gxs%02d/%s'%(i+1,x)]=f[x]
    out['fz.testmode.rel']=bytes(rel);return out,[n for _,n,_ in T]
def pack(out,iso,mods=(),replays=()):
    out=os.path.abspath(out);d=out+'/debugcamgx'
    F,names=build_files(iso,mods,replays);shutil.rmtree(d,ignore_errors=True);x=[]
    for n,b in sorted(F.items()):
        q=d+'/'+n;os.makedirs(os.path.dirname(q),exist_ok=True);open(q,'wb').write(b);x.append('    <file disc="/%s" external="%s" resize="true" create="true"/>'%(n,n))
    open(out+'/debugcamgx.xml','w').write('<wiidisc version="1">\n  <id game="GFZJ01"/>\n  <options>\n    <section name="Bug Cam GX">\n      <option name="Bug Cam GX" id="debugcamgx" default="1">\n        <choice name="On"><patch id="debugcamgx"/></choice>\n      </option>\n    </section>\n  </options>\n  <patch id="debugcamgx" root="/debugcamgx">\n%s\n  </patch>\n</wiidisc>\n'%'\n'.join(x))
    j=out+'/Bug Cam GX.json';json.dump({'type':'dolphin-game-mod-descriptor','version':1,'display-name':'Bug Cam GX','base-file':iso.replace('\\','/'),'riivolution':{'patches':[{'xml':(out+'/debugcamgx.xml').replace('\\','/'),'root':out.replace('\\','/'),'options':[{'section-name':'Bug Cam GX','option-id':'debugcamgx','choice':1}]}]}},open(j,'w'),indent=1)
    return j
