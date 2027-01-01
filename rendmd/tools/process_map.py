"""Everything a map needs for RendMD, in one go. See rendmd/docs/PROCESS_A_MAP.md

  python process_map.py <map> --game "D:/.../GameData"            unpack, first profile, quick draft of the light, RendMD_<map>.pk3
  python process_map.py <map> --game ... --final                  the same with the light in full quality
options
  --final         quality 1, light pictures 4 times the size of the old ones (minutes to an hour). Without it: a draft, 0.2 and 2
  --quality q     own quality, --scale s  own size (1, 2 or 4)
  --materials     normal and gloss pictures for the map's textures as well (needs scipy)
  --install       copy the finished pk3 to GameData/MD
  --profile f     use this profile and not work/<map>/profile.json
  --only step     one of: unpack profile prep bake stats scene materials pack
  --root dir      an unpacked game folder in place of --game
<map> is the name without maps/ and .bsp, for example duel_dotf or mp/ffa1
"""
import argparse,json,math,os,re,shutil,struct,subprocess,sys,zipfile,glob
HERE=os.path.dirname(os.path.abspath(__file__)); PY=sys.executable
def say(*a): print(*a,flush=True)
def run(*a):
    r=subprocess.run([str(x) for x in a]); 
    if r.returncode: sys.exit('stopped: %s gave an error'%os.path.basename(str(a[1] if a[0]==PY else a[0])))
class Game:
    """pk3 files and loose files in the order the game reads them: base, then MD, later ones win"""
    def __init__(s,game,mods=('base','MD')):
        s.at={}; s.zips={}
        for m in mods:
            d=next((os.path.join(game,x) for x in(m,m.lower(),m.upper()) if os.path.isdir(os.path.join(game,x))),None)
            if not d: continue
            for f in sorted((x for x in os.listdir(d) if x.lower().endswith('.pk3')),key=str.lower):
                try: z=zipfile.ZipFile(os.path.join(d,f))
                except Exception as e: say('  not readable:',f,e); continue
                for n in z.namelist(): s.at[n.lower().replace('\\','/')]=(z,n)
        if not s.at: sys.exit('no pk3 files under '+game)
    def read(s,n): z,q=s.at[n.lower()]; return z.read(q)
def shader_names(bsp):
    o,l=struct.unpack_from('<ii',bsp,8+8); return [(bsp[o+72*i:o+72*i+64].split(b'\0')[0].decode('latin1'),*struct.unpack_from('<ii',bsp,o+72*i+64)) for i in range(l//72)]
def scripts(texts):
    out={}
    for t in texts:
        t=re.sub(r'//[^\n]*','',t); t=re.sub(r'/\*.*?\*/','',t,flags=re.S); tok=re.findall(r'"[^"]*"|[{}]|[^\s{}]+',t); i=0
        while i<len(tok):
            n=tok[i].strip('"').lower(); i+=1
            if i>=len(tok) or tok[i]!='{': continue
            d=0; j=i
            while j<len(tok):
                d+=tok[j]=='{'; d-=tok[j]=='}'; j+=1
                if d==0: break
            out[n]=' '.join(tok[i+1:j-1]); i=j
    return out
def unpack(game,M,root):
    g=Game(game); b='maps/%s.bsp'%M
    if b.lower() not in g.at: sys.exit('there is no %s in base or MD. Maps with that word: %s'%(b,', '.join(sorted(x[5:-4] for x in g.at if x.startswith('maps/') and x.endswith('.bsp') and M.split('/')[-1][:5].lower() in x)[:12])))
    def put(n,d): p=os.path.join(root,*n.split('/')); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(d)
    bsp=g.read(b); put(b,bsp); T=[]
    for n in sorted(g.at):
        if n.startswith('shaders/') and n.endswith('.shader'): d=g.read(n); put(n,d); T.append(d.decode('latin1'))
    S=scripts(T); want=set()
    for n,_,_ in shader_names(bsp):
        want.add(n.lower())
        for x in re.findall(r'(?:map|clampmap|animmap\s+\S+)\s+([^\s$*][^\s]*)',S.get(n.lower(),''),re.I): want.add(os.path.splitext(x.strip('"'))[0].lower())
    k=0
    for w in sorted(want):
        for s in('','_glow'):
            for e in('.jpg','.tga','.png'):
                if w+s+e in g.at: put(w+s+e,g.read(w+s+e)); k+=1; break
    say('  %s: %d shaders, %d pictures'%(b,len(shader_names(bsp)),k))
def first_profile(root,M):
    """a start that is right for most maps: one room colour, sky and sun from the map's own sky shader"""
    bsp=open(os.path.join(root,'maps',*(M+'.bsp').split('/')),'rb').read(); SH=shader_names(bsp); L=[struct.unpack_from('<ii',bsp,8+8*i) for i in range(18)]
    S=scripts(open(f,encoding='latin1').read() for f in sorted(glob.glob(os.path.join(root,'shaders','*.shader'))))
    import numpy as np
    V=np.frombuffer(bsp,np.dtype([('p','<f4',3),('x','u1',68)]),L[10][1]//80,L[10][0])['p']; lo=np.full(3,1e9); hi=-lo; sky=set()
    skip=['system/','common/','fogs/','force_field','blueshield','heat_shield','holo']
    for i in range(L[13][1]//148):
        sh,_,ty,fv,nv=struct.unpack_from('<5i',bsp,L[13][0]+148*i); n,sf,_=SH[sh]
        if 'skyparms' in S.get(n.lower(),'').lower() or sf&0x2000: sky.add(n); continue
        if ty in(1,2,3) and nv and not any(k in n.lower() for k in skip) and not sf&0x200000: lo=np.minimum(lo,V[fv:fv+nv].min(0)); hi=np.maximum(hi,V[fv:fv+nv].max(0))
    C={'comment':M,'movers_open':[],'skip_shaders':skip,'zones':[{'name':'all','min':[-99999]*3,'max':[99999]*3,'lamp':[1,.95,.88],'fill':[.05,.05,.055],'fill_dist':300}],
       'lamp_radiance':7.0,'sky':{'shader':sorted(sky)[0].lower() if sky else 'no sky','radiance':[1.0,1.15,1.4] if sky else [0,0,0]},'emit':{},'area_lights':[]}
    for n in sorted(sky):
        m=re.search(r'(?:q3map_sun(?:ext)?|\bsun)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)',S.get(n.lower(),''),re.I)
        if m:
            r=[float(x) for x in m.groups()]; t=max(r[:3]) or 1; e=min(6,max(1,r[3]/45)); C['sun']={'yaw':r[4],'pitch':r[5],'color':[round(x/t*e,2) for x in r[:3]],'soft':1.5}; C['sky']['shader']=n.lower(); break
    if any('lava' in n.lower() for n,_,_ in SH): C['emit']['lava']=[4.6,1.25,.16]; C['haze']=[3.2e-05,.1,.045,.028]
    if sky and 'haze' not in C: C['haze']=[2e-05,.06,.065,.075]   # open air: thin
    size=hi-lo; step=64.0
    while np.prod(np.floor(size/step)+1)>250000: step*=1.25
    C['volume']={'min':[int(x) for x in np.floor(lo)],'max':[int(x) for x in np.ceil(hi)],'step':[round(step)]*3}
    say('  sky:',', '.join(sorted(sky)) or 'none','  sun:',C.get('sun','none in the sky shader'),'  size:',size.round().tolist()); return C
def baker():
    for n in('bake.exe','bake') if os.name=='nt' else('bake',):
        if os.path.exists(os.path.join(HERE,n)): return os.path.join(HERE,n)
    o=os.path.join(HERE,'bake.exe' if os.name=='nt' else 'bake'); say('  building the baker (g++)'); c=shutil.which('g++')
    if not c: sys.exit('bake is not built and there is no g++. See docs/BUILD_AND_INSTALL.md')
    run(c,'-O3','-march=native','-ffast-math','-std=c++17','-w','-o',o,os.path.join(HERE,'bake.cpp'),'-lpthread'); return o
if __name__=='__main__':
    a=argparse.ArgumentParser(usage=__doc__); a.add_argument('map'); a.add_argument('--game'); a.add_argument('--root'); a.add_argument('--work',default='work'); a.add_argument('--profile'); a.add_argument('--final',action='store_true'); a.add_argument('--quality',type=float); a.add_argument('--scale',type=int); a.add_argument('--materials',action='store_true'); a.add_argument('--install',action='store_true'); a.add_argument('--only'); a=a.parse_args()
    M=re.sub(r'^maps/|\.bsp$','',a.map.replace('\\','/')); N=M.split('/')[-1].lower(); W=os.path.abspath(os.path.join(a.work,N)); os.makedirs(W,exist_ok=True); root=os.path.abspath(a.root) if a.root else os.path.join(W,'root')
    P=os.path.abspath(a.profile) if a.profile else os.path.join(W,'profile.json'); sc=os.path.join(W,'scene.bin'); out=os.path.join(W,'pk3','rendmd',N); os.makedirs(out,exist_ok=True); li=os.path.join(out,'light.rmd'); do=lambda s:a.only in(None,s)
    if do('unpack') and not a.root and (a.only or not os.path.exists(os.path.join(root,'maps',*(M+'.bsp').split('/')))):
        if not a.game: sys.exit('--game is missing: the GameData folder')
        say('1 unpack'); unpack(a.game,M,root)
    if do('profile') and not os.path.exists(P): say('2 first profile'); json.dump(first_profile(root,M),open(P,'w'),indent=1); say('  written:',P)
    C=json.load(open(P)); C['root']=root; U=os.path.join(W,'profile_used.json'); json.dump(C,open(U,'w'),indent=1)
    if do('prep'): say('3 prep'); run(PY,os.path.join(HERE,'prep.py'),M,U,sc)
    if do('prep') or a.only=='lamps': say('3 lamps for the GI mode'); run(PY,os.path.join(HERE,'lamps.py'),sc,os.path.join(out,'lamps.cfg'),900,U)
    if do('bake'): q=a.quality or(1 if a.final else .2); s=a.scale or(4 if a.final else 2); say('4 light, quality %g, size %d'%(q,s)); run(baker(),sc,li,q,s); v=li+'.vol'; w=os.path.join(out,'light_vol.rmd'); os.path.exists(w) and os.remove(w); os.path.exists(v) and os.replace(v,w)
    if do('stats'): say('5 mean light'); run(PY,os.path.join(HERE,'stats.py'),sc,li,U)
    if do('scene'): say('6 scene.cfg'); run(PY,os.path.join(HERE,'scene.py'),U,os.path.join(out,'scene.cfg'))
    if a.only=='materials' or(a.materials and not a.only): say('7 materials'); run(PY,os.path.join(HERE,'materials.py'),root,sc+'.pictures.json',out,U)
    if do('pack'):
        k=os.path.join(W,'RendMD_%s.pk3'%N); base=os.path.join(W,'pk3'); z=zipfile.ZipFile(k,'w',zipfile.ZIP_DEFLATED,compresslevel=6)
        for d,_,fs in os.walk(base):
            for f in sorted(fs): p=os.path.join(d,f); z.write(p,os.path.relpath(p,base).replace('\\','/'))
        z.close(); say('8 pack',k,'%.1f MB'%(os.path.getsize(k)/1e6))
        if a.install:
            if not a.game: sys.exit('--install needs --game')
            shutil.copy(k,os.path.join(a.game,'MD')); say('  copied to',os.path.join(a.game,'MD'))
