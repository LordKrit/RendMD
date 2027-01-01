import sys,os,glob,zipfile,re; sys.path[:0]=['/tmp/k2','/tmp/k2/an','/tmp/w','/tmp/j9','/tmp/gl/jka']
import numpy as np,cv2; import g as G; from ras import draw,yawpitch; from ps import Fast
nrm=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
PK=sorted([p for p in glob.glob('/tmp/an9/gd/MD/*.pk3') if os.path.exists(p)]+glob.glob('/mnt/user-data/uploads/GameData/MD/*.pk3'),key=lambda p:os.path.basename(p).upper()); S7=('zzzzzzGalacticSenators','ev_orn','ev_san','Sim_Aloo','sio_bibble','ev_alien'); PK=[p for p in PK if not os.path.basename(p).startswith(S7)]+[p for p in PK if os.path.basename(p).startswith(S7)]; FI={}
for p in PK:
    for n in zipfile.ZipFile(p).namelist(): FI[n.lower()]=(p,n)
rd=lambda n:zipfile.ZipFile(FI[n.lower()][0]).read(FI[n.lower()][1])
SH={}
for n in FI:
    if n.startswith('shaders/') and n.endswith('.shader'):
        t=re.sub(r'//[^\n]*','',rd(n).decode('latin1')); 
        for m in re.finditer(r'(?m)^\s*([\w/\.\-]+)\s*\n?\s*\{',t):
            e=t[m.end():m.end()+900]; q=re.search(r'(?i)\bmap\s+(?!\$)([\w/\.\-]+)',e)
            if q: SH.setdefault(m[1].lower().rsplit('.',1)[0] if m[1][-4:-3]=='.' else m[1].lower(),q[1])
def tex(n):
    for k in(n,SH.get(re.sub(r'\.(tga|jpg|png)$','',n.lower()),'')):
        k=re.sub(r'\.(tga|jpg|png)$','',k.lower())
        for e in('.jpg','.png','.tga'):
            if k+e in FI:
                b=np.frombuffer(rd(k+e),np.uint8); im=cv2.imdecode(b,1)
                if im is None: from PIL import Image; import io; im=np.array(Image.open(io.BytesIO(rd(k+e))).convert('RGB'))[...,::-1].copy()
                s=512/max(im.shape[:2]); return cv2.resize(im,None,fx=s,fy=s,interpolation=cv2.INTER_AREA) if s<1 else im
    return np.full((8,8,3),110,np.uint8)
def model(folder,skin='default'):
    f='models/players/%s/'%folder; open('/tmp/sen/m.glm','wb').write(rd(f+'model.glm')); m=G.read('/tmp/sen/m.glm'); K={}
    for l in rd(f+'model_%s.skin'%skin).decode('latin1').replace('\r','').split('\n'):
        if ',' in l: a,b=l.split(',',1); K[a.strip().lower()]=b.strip()
    D=[]
    for s in m.lods[0]:
        t=K.get(s.name.lower(),'*off')
        if t.lower() in('*off','') or not len(s.T): continue
        D.append(dict(name=s.name,P=s.P.astype(float),N=s.N.astype(float),T=s.T,uv=s.uv,W=s.W[:,:m.nb],im=tex(t)))
    return D,m
GD='/tmp/k2/an/out/models/players/_humanoid/'; _F={}
def fast(n):
    if n not in _F: _F[n]=Fast(GD+n+'.gla')
    return _F[n]
def skins(n,fr): F=fast(n); S=F.skins(np.asarray(fr)); return np.stack([S[b] for b in range(F.g.numBones)],1)
CL=dict(drink=(195022,41),swirl=(195104,36),toast=(196678,144),seat=(196822,128)); 
_h=open('/mnt/user-data/uploads/GameData/LastNightData/hands.bin','rb').read(); HD=np.frombuffer(_h,'<f4',197046*3).reshape(-1,3)
def pose(D,S):
    o=[]
    for d in D: M=np.einsum('vb,bij->vij',d['W'],S[:d['W'].shape[1]]); o.append((np.einsum('vij,vj->vi',M[:,:,:3],d['P'])+M[:,:,3],nrm(np.einsum('vij,vj->vi',M[:,:,:3],d['N'])),d['T'],d['uv'],d['im']))
    return o
def shot(L,yaw,pitch,W,H,c,sc):
    o=np.cumsum([0]+[len(l[0]) for l in L]); T=np.concatenate([l[2]+k for l,k in zip(L,o)]); P=np.concatenate([l[0] for l in L]); N=np.concatenate([l[1] for l in L])[T]; U=np.concatenate([l[3] for l in L])[T]; I=np.concatenate([np.full(len(l[2]),i) for i,l in enumerate(L)]); return draw(P,T,U,N,I,[l[4] for l in L],yawpitch(yaw,pitch),W,H,np.asarray(c,float),sc)
# ---- the cup of the game's code: position from the table, turned to the model's axes (x ahead -> -y)
def oldaxis(f):
    if 195022<=f<195063 or 195063<=f<195104:
        u=np.clip((f-195022)/40,0,1); u=.5-.5*np.cos(np.pi*u); a=1.08*u*u; return np.array([-np.sin(a),0,np.cos(a)])
    if 195104<=f<195140: ph=(f-195104)/35*2*np.pi; w=.5-.5*np.cos(ph); return nrm(np.array([.13*np.cos(ph)*w,.15*np.sin(ph)*w,1]))
    return np.array([0,0,1.])
ent=lambda v:np.array([v[1],-v[0],v[2]])   # entity space (x ahead, y left) -> model space (x his left, -y ahead)
def tube(a,b,r,q,col,n=16):
    ax=nrm(b-a); s=nrm(np.cross(ax,[0,0,1.] if abs(ax[2])<.93 else [1.,0,0])); o=np.cross(ax,s); t=np.linspace(0,2*np.pi,n+1); d=np.cos(t)[:,None]*s+np.sin(t)[:,None]*o; P=np.r_[a+d*r,b+d*q]; T=np.array([(i,i+1,n+1+i) for i in range(n)]+[(i+1,n+2+i,n+1+i) for i in range(n)]); return P,np.r_[d,d],np.r_[T,T[:,::-1]],np.zeros((len(P),2)),np.full((4,4,3),col[::-1],np.uint8)
def oldcup(f):
    p=ent(HD[f]); ax=ent(oldaxis(f)); at=lambda t:p+ax*(t-2.64); g,c,w=(217,155,85),(250,240,223),(190,36,45)
    return [tube(at(-3.5),at(-3.25),1.65,1.52,g),tube(at(-3.5),at(-3.48),.01,1.65,g),tube(at(-3.25),at(.65),.17,.2,c),tube(at(.65),at(1.45),.4,1.66,g),tube(at(1.45),at(3.1),1.66,1.8,w),tube(at(3.15),at(4.55),1.8,2,c),tube(at(4.55),at(4.73),2,2,g)]
# the senators as they came, not the renewed ones of other packs
for p in S7:
    for q in glob.glob('/mnt/user-data/uploads/GameData/MD/%s*.pk3'%p):
        for n in zipfile.ZipFile(q).namelist(): FI[n.lower()]=(q,n)
        for n in [n for n in FI if FI[n][0]==q and n.endswith('.shader')]:
            t=re.sub(r'//[^\n]*','',rd(n).decode('latin1'))
            for m in re.finditer(r'(?m)^\s*([\w/\.\-]+)\s*\n?\s*\{',t):
                e=t[m.end():m.end()+900]; z=re.search(r'(?i)\bmap\s+(?!\$)([\w/\.\-]+)',e)
                if z: SH[m[1].lower()]=z[1]; SH[re.sub(r'\.(tga|jpg|png)$','',m[1].lower())]=z[1]
