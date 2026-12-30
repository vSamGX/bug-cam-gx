"""build.py   compiles src/ and makes build/fz.testmode.rel and build/fz.title.rel (Japanese version)
Needs zig (a C compiler): the ZIG variable, or the copy found below."""
import os,sys,struct,subprocess,glob
H=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,H);from rel import syms
P=os.path.dirname(H);B=P+'/build';os.makedirs(B,exist_ok=True)
ZIG=os.environ.get('ZIG') or next(iter(glob.glob(os.path.expanduser('~/Downloads/*/*/toolchain/zig-*/zig.exe'))),'zig')
C=P+'/reference/fzero-gx-decomp/config/GFZJ01/'
def cc(src,o):
    env=dict(os.environ,ZIG_GLOBAL_CACHE_DIR=B+'/cache',ZIG_LOCAL_CACHE_DIR=B+'/cache')
    subprocess.run([ZIG,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-O2','-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-pic','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-fno-sanitize=all','-g0','-fno-jump-tables','-Wall','-c',src,'-o',o],check=True,env=env)
def link(obj,out,modid):
    d=open(obj,'rb').read();so=struct.unpack('>I',d[32:36])[0];n,si=struct.unpack('>HH',d[48:52]);S=[list(struct.unpack('>10I',d[so+40*i:so+40*i+40])) for i in range(n)]
    st=S[si][4];nm=lambda b,o:d[b+o:d.index(b'\0',b+o)].decode()
    kind=lambda s:None if not s[2]&2 else 6 if s[1]==8 else 1 if s[2]&4 else 5 if s[2]&1 else 4
    body={1:bytearray(),4:bytearray(),5:bytearray()};bss=0;at={}
    for i,s in enumerate(S):
        k=kind(s)
        if not k or s[1] not in(1,8) or not s[5]:continue
        al=max(s[8],4)
        if k==6:bss=-(-bss//al)*al;at[i]=(6,bss);bss+=s[5]
        else:
            b=body[k];b+=b'\0'*(-len(b)%al);at[i]=(k,len(b));b+=d[s[4]:s[4]+s[5]]
    main={nn:({'.text':1,'.rodata':4,'.data':5,'.bss':6}.get(k),a) for k,v in syms(C+'main_rel/symbols.txt').items() for a,nn in v};dol={nn:a for k,v in syms(C+'symbols.txt').items() for a,nn in v}
    sy=next(s for s in S if s[1]==2);strs=S[sy[6]][4];Y=[struct.unpack('>IIIBBH',d[sy[4]+16*i:sy[4]+16*i+16]) for i in range(sy[5]//16)];own={}
    def where(i):
        o,v,_,info,_,sec=Y[i];name=nm(strs,o)
        if sec and sec<0xff00:k,b=at[sec];return modid,k,b+v
        if name in main and main[name][0]:return (1,)+main[name]
        if name in dol:return 0,0,dol[name]
        raise SystemExit('not found in the game: '+name)
    for i,(o,v,_,info,_,sec) in enumerate(Y):
        if info>>4==1 and sec and sec<0xff00:own[nm(strs,o)]=where(i)
    open(out[:-4]+'.sym','w').write(''.join('%s %d %X\n'%((nm(strs,y[0]),)+where(i)[1:]) for i,y in enumerate(Y) if y[5] and y[5]<0xff00 and y[5] in at and nm(strs,y[0])))
    R={1:[],modid:[],0:[]}
    for s in S:
        if s[1]!=4 or s[7] not in at:continue
        k,b=at[s[7]]
        for j in range(s[5]//12):
            o,inf,ad=struct.unpack('>IIi',d[s[4]+12*j:s[4]+12*j+12]);t=inf&255
            if t not in(1,4,5,6,10):raise SystemExit('link type %d'%t)
            m,ts,a=where(inf>>8);R[m].append((k,b+o,t,ts,a+ad))
    f=bytearray(0x4c+7*8);sec=[(0,0)]*7
    for k in(1,2,3,4,5):
        x=body.get(k,b'\0\0\0\0') or b'\0\0\0\0';f+=b'\0'*(-len(f)%32);sec[k]=(len(f)|(k==1),len(x));f+=x
    sec[6]=(0,bss);f+=b'\0'*(-len(f)%8);imp=len(f);f+=bytes(24);tab=[]
    for m in(1,modid,0):
        if m==modid:fix=len(f)
        tab.append((m,len(f)));cur=None
        for k,o,t,ts,a in sorted(R[m]):
            if k!=cur:f+=struct.pack('>HBBI',0,202,k,0);cur=k;p=0
            while o-p>0xffff:f+=struct.pack('>HBBI',0xffff,201,0,0);p+=0xffff
            f+=struct.pack('>HBBI',o-p,t,ts,a&0xffffffff);p=o
        f+=struct.pack('>HBBI',0,203,0,0)
    for i,x in enumerate(tab):struct.pack_into('>II',f,imp+8*i,*x)
    e=[own[x][2] for x in('_prolog','_epilog','_unresolved')]
    struct.pack_into('>12I',f,0,modid,0,0,7,0x4c,0,0,3,bss,tab[0][1],imp,24);f[0x30:0x34]=bytes((1,1,1,0));struct.pack_into('>5I',f,0x34,*e,32,32);struct.pack_into('>I',f,0x48,fix)
    for i,x in enumerate(sec):struct.pack_into('>II',f,0x4c+8*i,*x)
    open(out,'wb').write(f);print(os.path.basename(out),len(f),'bytes, working memory',bss)
if __name__=='__main__':
    cc(P+'/src/debugcam.c',B+'/debugcam.o');link(B+'/debugcam.o',B+'/fz.testmode.rel',12)
    t=bytearray(open(P+'/game/GFZJ01/fz.title.rel','rb').read());o=struct.unpack('>I',t[0x4c+8:0x4c+12])[0]&~1
    for a in(0x918,0xa74):  # "go to scene 1" becomes "go to scene 11"
        w=struct.unpack('>I',t[o+a:o+a+4])[0]
        if w!=0x38000001:raise SystemExit('fz.title.rel is not the one expected at %X: %08X'%(a,w))
        t[o+a+3]=11
    open(B+'/fz.title.rel','wb').write(t)
