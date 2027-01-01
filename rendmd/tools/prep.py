"""RendMD bake, step 1: BSP + shaders + textures -> scene.bin for bake.cpp.  usage: prep.py <map> <profile.json> <out>"""
import sys,json,struct,re,os,glob,math
import numpy as np
from PIL import Image
M,prof,out=sys.argv[1:4]; C=json.load(open(prof)); R=C['root']
d=open(f'{R}/maps/{M}.bsp','rb').read()
L=[struct.unpack_from('<ii',d,8+8*i) for i in range(18)]
SH=[(d[L[1][0]+72*i:L[1][0]+72*i+64].split(b'\0')[0].decode(),*struct.unpack_from('<ii',d,L[1][0]+72*i+64)) for i in range(L[1][1]//72)]
VT=np.dtype([('p','<f4',3),('st','<f4',2),('lm','<f4',(4,2)),('n','<f4',3),('c','u1',(4,4))])
V=np.frombuffer(d,VT,L[10][1]//80,L[10][0]); I=np.frombuffer(d,'<i4',L[11][1]//4,L[11][0])
# shader scripts
scripts={}
for f in sorted(glob.glob(R+'/shaders/*.shader')):
    t=re.sub(r'//[^\n]*','',open(f,encoding='latin1').read()); t=re.sub(r'/\*.*?\*/','',t,flags=re.S)
    tok=re.findall(r'"[^"]*"|[{}]|[^\s{}]+',t); i=0
    while i<len(tok):
        n=tok[i].strip('"').lower(); i+=1
        if i>=len(tok) or tok[i]!='{': continue
        dep=0; j=i
        while j<len(tok):
            dep+=tok[j]=='{'; dep-=tok[j]=='}'; j+=1
            if dep==0: break
        scripts.setdefault(n,(f,i)); 
        if isinstance(scripts[n],tuple): scripts[n]=' '.join(tok[i+1:j-1])
        i=j
def img(n):
    n=os.path.splitext(n)[0]
    for e in('.jpg','.tga','.png'):
        for q in(n,n.lower()):
            if os.path.exists(f'{R}/{q}{e}'): return Image.open(f'{R}/{q}{e}')
def lin(a): return (np.asarray(a.convert('RGB'),np.float32)/255)**2.2
# retex: [shader, new shader, units, box...]: other pictures for the map's surfaces, as in scene.cfg
RT=C.get('retex',[]); base_n=len(SH); RI={}
for q in RT:
    if q[1].lower()!='none' and q[1].lower() not in RI: RI[q[1].lower()]=len(SH); SH.append((q[1],0,0))
def retex(n,P):
    mid=P[:,:3].mean(0)
    for q in RT:
        b=q[3:9] if len(q)>8 else None
        if q[0].lower()==n.lower() and(b is None or all(b[k]<=mid[k]<b[3+k] for k in range(3))): return q
mats=[]; glows=[]; pics={}; leaf=[]     # leaves: lit in their corners, but the light passes (a card with a picture of leaves is no wall)
for n,sf,cf in SH:
    s=scripts.get(n.lower(),''); base=None; glow=None; first=None; trans=False; gb=None
    head=s.split('{')[0].lower(); stages=re.findall(r'\{([^{}]*)\}',s)
    for st in stages:
        m=re.search(r'(?:clampmap|map|animmap\s+\S+)\s+(\S+)',st,re.I); b=re.search(r'blendfunc\s+(\S+)(?:\s+(GL_\S+))?',st,re.I)
        if not m: continue
        tex=m.group(1)
        if re.search(r'\bglow\b',st,re.I) and not tex.startswith('$'): glow=glow or tex; gb=gb or (b.group(0).lower() if b else 'opaque'); continue
        if first is None: first=b.group(0).lower() if b else ''
        if not tex.startswith('$') and 'env' not in tex.lower() and not re.search('tcgen environment',st,re.I): base=base or tex
    if first and not re.search(r'gl_one gl_zero|gl_dst_color|filter',first): trans=True
    if re.search(r'surfaceparm\s+(trans|nonopaque)',head) and (first or not stages): trans=True
    if first is None and gb and re.search(r'gl_one gl_one$|\badd\b|gl_src_alpha gl_one$',gb): trans=True; print('  only a glow in the air:',n)
    a=img(base or n); pics[n]=os.path.splitext(base or n)[0] if a and not trans else None; alb=lin(a).mean((0,1)) if a else np.array([.25,.25,.25])
    g=img(glow) if glow else None; gi=-1
    if g is not None: gi=len(glows); glows.append(lin(g.resize((128,128),Image.BOX)))
    low=n.lower(); skip=any(k.lower() in low for k in C['skip_shaders']) or bool(sf&0x200000)
    sky=C.get('sky',{}).get('shader','\0') in low; two='cull none' in head.lower() or 'cull twosided' in head.lower() or 'cull disable' in head.lower()
    e=[0,0,0]; miny=-1e9
    for k,v in C['emit'].items():
        if k in low: e=v if isinstance(v,list) else v['rgb']; miny=-1e9 if isinstance(v,list) else v.get('min_y',-1e9)
    leaf.append(any(k.lower() in low for k in C.get('leaves',[]))); mats.append((alb,gi,int(skip or leaf[-1] or (trans and not any(e))),int(sky),int(two),e,miny)); 
# models: origins, movers
ent=d[L[0][0]:sum(L[0])].decode('latin1'); E=[dict(re.findall(r'"([^"]*)"\s+"([^"]*)"',e)) for e in re.findall(r'\{[^}]*\}',ent)]
off={};op=set()
for e in E:
    if e.get('model','').startswith('*'):
        k=int(e['model'][1:]); off[k]=[float(x) for x in e.get('origin','0 0 0').split()]
        if e.get('targetname') in C['movers_open']: op.add(k)
tri=[]; srf=[]   # tri: 3 verts of (p3 st2 lm2 n3), mat, surf, page
nm=L[7][1]//40
def patch(P,w,h):
    o=[]
    for r in range(0,h-2,2):
        for c in range(0,w-2,2):
            q=np.stack([np.stack([P[(r+a)*w+c+b] for b in range(3)]) for a in range(3)])
            size=max(np.ptp(q[...,:3].reshape(-1,3),0).max(),1); n=int(min(max(4,size/24),16)); t=np.linspace(0,1,n+1); B=np.stack([(1-t)**2,2*t*(1-t),t*t],1)
            g=np.einsum('ia,jb,abk->ijk',B,B,q); 
            nn=np.linalg.norm(g[...,7:10],axis=2,keepdims=True); g[...,7:10]/=np.maximum(nn,1e-6)
            for i in range(n):
                for j in range(n):
                    a,b,e,f=g[i,j],g[i,j+1],g[i+1,j+1],g[i+1,j]; o+= [(a,b,e),(a,e,f)]
    return o
nv=0; vrecv=[]
for m in range(nm):
    fs,ns=struct.unpack_from('<ii',d,L[7][0]+40*m+24); O=np.array(off.get(m,[0,0,0]),np.float32)
    for s in range(fs,fs+ns):
        o=L[13][0]+148*s; x=struct.unpack_from('<7i',d,o); page=struct.unpack_from('<i',d,o+36)[0]; w,h=struct.unpack_from('<2i',d,o+140)
        if x[2] not in(1,2,3): continue
        v=V[x[3]:x[3]+x[4]]; P=np.concatenate([v['p']+O,v['st'],v['lm'][:,0],v['n']],1)
        mi=x[0]; q=retex(SH[mi][0],P) if RT else None
        if q:
            if q[1].lower()=='none': continue
            mi=RI[q[1].lower()]
        if x[2]==2: T=patch(P,w,h)
        else: T=[(P[a],P[b],P[c]) for a,b,c in I[x[5]:x[5]+x[6]].reshape(-1,3)]
        fl=int(m in op)
        for a,b,c in T:
            # winding: make the geometric normal follow the vertex normals
            gn=np.cross(b[:3]-a[:3],c[:3]-a[:3])
            if gn@(a[7:10]+b[7:10]+c[7:10])<0: b,c=c,b
            tri.append((np.concatenate([a,b,c]),mi,s,page,fl))
        if page<0 and (not mats[mi][2] or leaf[mi]):
            for k in range(x[4]): vrecv.append((x[3]+k,*P[k,:3],*P[k,7:10]))
used={SH[t[1]][0] for t in tri}; json.dump(sorted({v for k,v in pics.items() if v and k in used}),open(out+'.pictures.json','w'),indent=0)
f=open(out,'wb'); pages=L[14][1]//49152
f.write(struct.pack('<6i',0x31444D52,len(mats),len(glows),len(tri),len(vrecv),pages))
for alb,gi,sk,sky,two,e,my in mats: f.write(struct.pack('<3f4i3ff',*alb,gi,sk,sky,two,*e,my))
for g in glows: f.write(g.astype('<f4').tobytes())
f.write(np.array([t[0] for t in tri],'<f4').tobytes()); f.write(np.array([t[1:] for t in tri],'<i4').tobytes())
f.write(np.array([v[0] for v in vrecv],'<i4').tobytes()); f.write(np.array([v[1:] for v in vrecv],'<f4').tobytes())
# profile, flat
Z=C['zones']; f.write(struct.pack('<i',len(Z)))
for z in Z: f.write(struct.pack('<13f',*z['min'],*z['max'],*z['lamp'],*z['fill'],z['fill_dist']))
f.write(struct.pack('<4f',C['lamp_radiance'],*C['sky']['radiance']))
s=C.get('sun'); 
if s:
    y,p=math.radians(s['yaw']),math.radians(s['pitch']); f.write(struct.pack('<7f',math.cos(p)*math.cos(y),math.cos(p)*math.sin(y),math.sin(p),*s['color'],math.radians(s['soft'])))
else: f.write(struct.pack('<7f',0,0,1,0,0,0,0))
A=[]
for a in C.get('area_lights',[]):
    if 'ring' in a:
        for k in range(a['count']):
            t=math.radians(a['yaw0']+360*k/a['count']); c,sn=math.cos(t),math.sin(t); h=math.sqrt(1-a['down']**2)
            A.append((a['ring'][0]+c*a['radius'],a['ring'][1]+sn*a['radius'],a['z'],c*h,sn*h,-a['down'],a['size']**2,*a['radiance']))
    else:
        for i in range(a['nx']):
            for j in range(a['ny']):
                A.append((a['grid_min'][0]+(a['grid_max'][0]-a['grid_min'][0])*(i+.5)/a['nx'],a['grid_min'][1]+(a['grid_max'][1]-a['grid_min'][1])*(j+.5)/a['ny'],a['grid_min'][2],0,0,1 if a.get('up') else -1,a['size']**2,*a['radiance']))
for x,y,z,nx,ny,nz,size,r,g,b in C.get('spots',[]):   # single lamps: place, direction they shine, edge length, light
    k=math.sqrt(nx*nx+ny*ny+nz*nz); A.append((x,y,z,nx/k,ny/k,nz/k,size**2,r,g,b))
f.write(struct.pack('<i',len(A))); 
for a in A: f.write(struct.pack('<10f',*a))
vo=C['volume']; n=[int((vo['max'][k]-vo['min'][k])/vo['step'][k])+1 for k in range(3)]; f.write(struct.pack('<6f3i',*vo['min'],*vo['step'],*n))
X=C.get('volumes',[]); f.write(struct.pack('<i',len(X)))      # further light volumes, rooms far apart
for v in X: f.write(struct.pack('<6f3i',*v['min'],*v['step'],*[int((v['max'][k]-v['min'][k])/v['step'][k])+1 for k in range(3)]))
print('tris',len(tri),'mats',len(mats),'glow',len(glows),'vertex lit',len(vrecv),'pages',pages,'volume',n,'area lights',len(A))
for (n,_,_),m in zip(SH,mats):
    if m[1]>=0 or m[3] or any(m[5]): print('  emits',n,'glow' if m[1]>=0 else '', 'sky' if m[3] else '',m[5] if any(m[5]) else '', 'SKIPPED' if m[2] else '')
