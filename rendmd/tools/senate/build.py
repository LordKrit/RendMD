# Senate: bsp, collision, things that move, scene for the baker
import struct,sys,os,pickle,json; from hall import *; from scipy.spatial import ConvexHull
from PIL import Image
MAP='senate_ep1'; OUT='/tmp/sen/out/'; T='textures/senate/'; rng=np.random.default_rng(38)
PEOPLE=pickle.load(open('/tmp/sen/people.pkl','rb')); LIVEKIND=sorted({int(f[3:f.index('_')]) for f in os.listdir(OUT+'models/senate') if f.startswith('who')}); NK=18
# ---------------------------------------------------------------- who stands where
STAND=[(22,0,0),(2,-30,8),(2,30,-8),(-14,-14,4),(-16,15,-5)]; SEAT=[(a,50.*WIDE) for a in(124,140,156,-124,-140,-156)]
def crew(live):
    o=[]; 
    if rng.random()<.09: return o
    kind=int(rng.choice(LIVEKIND if live else NK)); n=int(rng.choice([1,2,3,4],p=[.10,.32,.40,.18])); st=list(rng.permutation(len(STAND))[:n]); se=list(rng.permutation(6))
    for j in range(n):
        k=kind if rng.random()<.55 or j==0 else int(rng.choice(LIVEKIND if live else NK))
        if rng.random()<(.42 if j==0 else .5) :
            x,y,a=STAND[st[j]] if j else STAND[0]; o.append((k,str(rng.choice(['stand1','stand5','gest','stand5'])),x+rng.uniform(-3,3),y+rng.uniform(-3,3),a+rng.uniform(-14,14)))
        else:
            a,r=SEAT[se[j]]; t=np.radians(a); o.append((k,str(rng.choice(['sit4','sit5','sit1'] if not live else ['sit4','sit5'])),r*np.cos(t),r*np.sin(t),a+180+rng.uniform(-8,8)))
    return o
# ---------------------------------------------------------------- collision
class Solid:
    def __init__(s): s.b=[]; s.tf=None
    def hull(s,pts):
        p=np.asarray(pts,float); p=p if s.tf is None else p@s.tf[0].T+s.tf[1]; h=ConvexHull(p,qhull_options='QJ' if len(p)>40 else 'Qt'); e=h.equations; lo,hi=p.min(0),p.max(0); pl=[((-1,0,0),-lo[0]),((1,0,0),hi[0]),((0,-1,0),-lo[1]),((0,1,0),hi[1]),((0,0,-1),-lo[2]),((0,0,1),hi[2])]; seen=[]
        for q in e:
            n=q[:3]; 
            if np.abs(n).max()>.9999: continue
            if any(n@m>.9999 and abs(q[3]-d)<.05 for m,d in seen): continue
            seen.append((n,q[3])); pl.append((tuple(n),float((p@n).max())))
        s.b.append((lo,hi,pl))
    def seg(s,cs,a0,a1,n,o=(0,0,0),yaw=0.):
        """a turned body with cross section [(r,z)..] cut into n pieces"""
        for k in range(n):
            t=np.radians(yaw+np.array([a0+(a1-a0)*k/n,a0+(a1-a0)*(k+1)/n])); f=1/np.cos((t[1]-t[0])/2)**.5; s.hull([(r*f*np.cos(x)+o[0],r*f*np.sin(x)+o[1],z+o[2]) for x in t for r,z in cs])
    def prism(s,r0,r1,z0,z1,n,o=(0,0,0),yaw=0.): t=np.radians(yaw+np.arange(n)*360/n); s.hull([(r*np.cos(x)+o[0],r*np.sin(x)+o[1],z+o[2]) for x in t for r,z in((r0,z0),(r1,z1))])
def podsolid(s,o,yaw,rest=True,body=True):
    s.tf=(rot(yaw)@np.diag([WIDE,WIDE,1.]),np.asarray(o,float)); w=lambda p:p
    if body:
        s.prism(97,97,-4,FLOOR,12); fr=[(61,2),(61,56),(66,58),(80,53),(89,47),(105.5,24),(107,3)]; bk=[(61,2),(61,76),(67,78),(84,69),(101,42),(107,24),(107,3)]
        s.seg(fr,12,102,4); s.seg(fr,-102,-12,4); s.seg(bk,102,258,7); s.hull([(44,y,FLOOR) for y in(-17,17)]+[(107,y,3) for y in(-22,22)]+[(103.5,y,34) for y in(-22,22)]+[(90,y,90) for y in(-9,9)]+[(80,y,96) for y in(-11,11)]+[(66,y,88) for y in(-14,14)]+[(44,y,60) for y in(-17,17)])
        for q in(-1,1):
            a0,a1=(116,164) if q>0 else (-164,-116); s.seg([(43,FLOOR),(43,36),(61,36),(61,FLOOR)],a0,a1,2); s.hull([(x,q*31+y,z) for x in(15.5,33) for y in(-8,8) for z in(FLOOR,FLOOR+14)])
            s.prism(21,24,2,70,8,np.array([117*np.cos(np.radians(111)),117*q*np.sin(np.radians(111)),0]))
    if rest:
        s.hull([(-190,y,z) for y in(-98,98) for z in(-112,-6)]+[(-6,y,-112) for y in(-92,92)]+[(58,y,-6) for y in(-102,102)]); s.hull([(x,y,z) for x in(-150,-112) for y in(-30,30) for z in(-6,100)])
        for q in(-1,1): s.hull([(x,q*103+y,z) for x in(-64,-52) for y in(-5,5) for z in(-6,31)])
    s.tf=None
# ---------------------------------------------------------------- who leaves his place: the pod of the player, two more one can stand on, and those that only fly
PL=places(); AT_={(i,k):(a,r,z) for i,k,a,r,z in PL}; near=lambda row,ang:min((k for k in range(N_[row])),key=lambda k:abs((AT_[row,k][0]-ang+180)%360-180))
MINE=(16,near(16,0)); TRAINS=[(11,near(11,128)),(13,near(13,236))]; RIDES=[(9,near(9,35)),(14,near(14,300)),(19,near(19,165)),(10,near(10,190)),(18,near(18,80)),(21,near(21,250)),(7,near(7,275))]
GONE={MINE,*TRAINS,*RIDES}
LIVE={(r,k) for r in(0,1,2) for k in range(N_[r])}|{(r,k) for r in(15,16,17,18,19) for k in range(N_[r]) if abs((AT_[r,k][0]+180)%360-180)<20}
def world():
    W=Mesh(); parts=[]; crowd=Mesh(); actors=[]
    for m in(floor(),podium(),roof()[0]): W.put(m)
    tr=tiers().done(); W.put(tr)
    P={2:pod(2).done(),1:pod(1).done(),0:pod(0).done()}; D=dock(1).done(); pods=[]
    for i,k,a,r,z in PL:
        M,o=put_at(a,r,z); m=Mesh(); d=2 if i==0 or (i,k) in LIVE and i>1 else 1 if i<21 else 0
        if (i,k) not in GONE:
            m.put(P[d],M,o); live=(i,k) in LIVE; yaw=a+180
            for kind,pose,x,y,t in crew(live):
                p=M@np.array([x,y,FLOOR])+np.array(o)
                if live: actors.append((kind,pose,p,yaw+t))
                else: q=PEOPLE[kind,pose,0 if i<16 else 1]; m.add('crowd',q[0]@rot(yaw+t).T+p,q[1]@rot(yaw+t).T,q[2],q[3])
        m.put(D,M,o); pods.append(((i,k),m.done()))
    return W.done(),pods,actors
def surfaces():
    """[(material, P,N,UV,T)], none with more than 980 corners"""
    W,pods,actors=world(); out=[]
    def cut(mat,P,N,UV,T_):
        c=P[T_].mean(1); 
        if len(P)>980:       # by sector and height, then by number
            key=np.lexsort((np.round(c[:,2]/220),np.round(np.arctan2(c[:,1],c[:,0])*6))); T_=T_[key]
        k=0
        while k<len(T_):
            m=min(len(T_),k+1900)
            while m-k>1 and len(np.unique(T_[k:m]))>980: m=k+max(1,(m-k)*7//8)
            u,inv=np.unique(T_[k:m],return_inverse=True); out.append((mat,P[u],N[u],UV[u],inv.reshape(-1,3))); k=m
    for mat,(P,N,UV,T_) in W.items(): cut(mat,P,N,UV,T_)
    buf={}
    def flush(mat):
        if mat in buf and buf[mat]: l=buf.pop(mat); n=np.cumsum([0]+[len(q[0]) for q in l]); cut(mat,cat([q[0] for q in l]),cat([q[1] for q in l]),cat([q[2] for q in l]),cat([q[3]+n[i] for i,q in enumerate(l)]))
    row=-1
    for (i,k),m in pods:
        if i!=row: [flush(x) for x in list(buf)]; row=i
        for mat,q in m.items():
            if sum(len(x[0]) for x in buf.get(mat,[]))+len(q[0])>980: flush(mat)
            buf.setdefault(mat,[]).append(q)
    [flush(x) for x in list(buf)]; return out,actors
def solids():
    S=Solid(); S.hull([(x,y,z) for x in(-1100,1100) for y in(-1100,1100) for z in(-96,0)]); S.seg([(600,0),(604,8),(RA+20,8),(RA+20,0)],0,360,36); S.prism(190,190,0,8,24); S.prism(190,190,8,10,24)
    z2,r2=ZR[0]-118,RW(ZR[0]-60)-70; S.seg([(RA,8),(RA,44),(RA+6,50),(RA+26,50),(r2,z2),(r2+30,z2),(r2+30,0),(RA+30,0)],0,360,36); S.seg([(r2-6,z2+3),(r2-6,z2+14),(r2,z2+18),(RW(ZR[0])+10,z2+18),(RW(ZR[0])+10,z2)],0,360,36); S.seg([(RW(ZR[0])+10,z2),(RW(ZR[0])+10,ZR[0]-8),(RW(ZR[0])+60,ZR[0]-8),(RW(ZR[0])+60,z2)],0,360,36)
    for c in(48,132,228,312): S.seg([(668,8),(668,26),(671,30),(692,30),(694,8)],c-27,c+27,5)
    for a in(90,270): S.prism(58,54,8,17,12,(706*np.cos(np.radians(a)),706*np.sin(np.radians(a)),0))
    for k in(-1,0,1): b=rot(180+k*9); S.hull([b@np.array([x,y,z],float) for x in(714,752) for y in(-52,52) for z in(8,18)]); S.hull([b@np.array([x,y,z],float) for x,y,z in [(x,y,z) for x in(722,752) for y in(-52,52) for z in(18,60)]+[(742,-52,126),(742,52,126),(752,-52,126),(752,52,126)]])
    for i in range(ROWS):
        z0=ZR[i]-8; z1=(ZR[i+1] if i+1<ROWS else ZR[i]+110)-8; r0=RW(ZR[i]); r1=RW(ZR[i+1]) if i+1<ROWS else r0+125
        for k in range(3): S.seg([(r0+(r1-r0)*k/3,z0+(z1-z0)*k/3),(r0+(r1-r0)*k/3,z0+(z1-z0)*(k+1)/3),(r1+60,z0+(z1-z0)*(k+1)/3),(r1+60,z0+(z1-z0)*k/3)],0,360,40)
    S.seg([(RTOP-20,ZT-20),(RTOP-20,ZT+1100),(RTOP+80,ZT+1100),(RTOP+80,ZT-20)],0,360,32); S.hull([(x,y,z) for x in(-4000,4000) for y in(-4000,4000) for z in(ZT+1060,ZT+1120)])
    # podium
    S.prism(100,100,10,28,16); S.prism(80,80,28,1752,16); S.prism(78,55,1752,1786,16); S.prism(55,55,1786,1900,12); S.prism(55,76,1900,1963,16); S.prism(74,74,1963,1984,16)
    for (r,z),(R,Z) in zip([(80,1984),(112,2022),(180,2058),(230,2092)],[(112,2022),(180,2058),(230,2092),(224,2110)]): S.prism(r,R,z,Z,20)
    for c in(0,180):
        for a0,a1 in((c+20,c+82),(c+98,c+160)): S.seg([(171,2110),(163,2124),(163,2131),(213,2158),(224,2156),(246,2126),(228,2105)],a0,a1,5)
    for q in(-1,1): S.hull([(x,q*214,z) for x in(-56,56) for z in(2100,2124)]+[(0,q*214,2138),(0,q*262,2153),(0,q*316,2158)]+[(x,q*291,z) for x in(-28,28) for z in(2142,2150)])
    S.prism(50,46,2110,2170,12); import egg; egg.solid(S)
    for i,k,a,r,z in PL: podsolid(S,put_at(a,r,z)[1],a+180,body=(i,k) not in GONE)
    return S
# ---------------------------------------------------------------- bsp
VT=np.dtype([('p','<f4',3),('st','<f4',2),('lm','<f4',8),('n','<f4',3),('c','u1',16)])
def write(path,surf,S,models,ents,ambient=(20,22,28)):
    names=sorted({s[0] for s in surf}); sh=b''.join(struct.pack('<64sii',(T+n).encode(),0,1) for n in names)+struct.pack('<64sii',b'textures/system/clip',0,1); clip=len(names)
    V=np.zeros(sum(len(s[1]) for s in surf),VT); I=[]; SF=[]; n=0; ni=0; LO,HI=[],[]
    for mat,P,N,UV,T_ in surf:
        m=len(P); v=V[n:n+m]; v['p']=P; v['n']=N; v['st']=UV; v['c'][:,:3]=90; v['c'][:,3::4]=255; I.append(T_[:,::-1].astype('<i4').ravel()); SF.append(struct.pack('<7i',names.index(mat),-1,3,n,m,ni,T_.size)+b'\0\xff\xff\xff'*2+struct.pack('<4i',-3,-3,-3,-3)+b'\0'*32+struct.pack('<2i3f9f2i',0,0,*([0.]*12),0,0)); n+=m; ni+=T_.size; LO.append(P.min(0)); HI.append(P.max(0))
    LO,HI=np.array(LO),np.array(HI); planes=[]; bs=[]; br=[]; ALL=S.b+[b for m in models for b in m.b]
    for lo,hi,pl in ALL:
        br.append(struct.pack('<iii',len(bs),len(pl),clip)); 
        for nrm_,d in pl: bs.append(struct.pack('<iii',len(planes),clip,-1)); planes.append(struct.pack('<4f',*nrm_,d))
    bl,bh=np.array([b[0] for b in S.b]),np.array([b[1] for b in S.b]); nodes=[]; leafs=[struct.pack('<ii3i3i4i',-1,-1,*([0]*10))]; lb=[]; ls=[]
    wlo,whi=np.floor(np.minimum(LO.min(0),bl.min(0)))-16,np.ceil(np.maximum(HI.max(0),bh.max(0)))+16
    def grow(lo,hi,b,f,dep):
        if (len(b)<=18 and len(f)<=40) or dep>15: 
            leafs.append(struct.pack('<ii3i3i4i',0,0,*[int(x) for x in lo],*[int(x) for x in hi],len(ls),len(f),len(lb),len(b))); ls.extend(f.tolist()); lb.extend(b.tolist()); return -len(leafs)
        ax=int(np.argmax((hi-lo)*[1,1,1.3])); c=float(np.round((lo[ax]+hi[ax])/2)); me=len(nodes); nodes.append(None); p=len(planes); nn=[0,0,0]; nn[ax]=1; planes.append(struct.pack('<4f',*nn,c)); e=.5
        h2=hi.copy(); h2[ax]=c; l2=lo.copy(); l2[ax]=c; A_=grow(l2,hi,b[bh[b,ax]>c-e],f[HI[f,ax]>c-e],dep+1); B_=grow(lo,h2,b[bl[b,ax]<c+e],f[LO[f,ax]<c+e],dep+1); nodes[me]=struct.pack('<iii3i3i',p,A_,B_,*[int(x) for x in lo],*[int(x) for x in hi]); return me
    grow(wlo,whi,np.arange(len(S.b)),np.arange(len(surf)),0)
    md=struct.pack('<3f3f4i',*wlo,*whi,0,len(surf),0,len(S.b)); k=len(S.b)
    for m in models: l=np.min([b[0] for b in m.b],0); h=np.max([b[1] for b in m.b],0); md+=struct.pack('<3f3f4i',*l,*h,len(surf),0,k,len(m.b)); k+=len(m.b)
    et=''.join('{\n'+''.join('"%s" "%s"\n'%q for q in e.items())+'}\n' for e in ents).encode()+b'\0'; g=np.array([256,256,256.]); gn=(np.floor(whi/g)-np.ceil(wlo/g)+1).astype(int); ents[0].setdefault('gridsize','256 256 256')
    et=''.join('{\n'+''.join('"%s" "%s"\n'%q for q in e.items())+'}\n' for e in ents).encode()+b'\0'
    grid=bytes(ambient)+b'\0'*9+bytes(ambient)+b'\0'*9+b'\0\xff\xff\xff'+bytes((0,0))
    L=[et,sh,b''.join(planes),b''.join(nodes),b''.join(leafs),np.array(ls,'<i4').tobytes(),np.array(lb,'<i4').tobytes(),md,b''.join(br),b''.join(bs),V.tobytes(),cat(I).astype('<i4').tobytes(),b'',b''.join(SF),b'',grid,b'',b'\0\0'*int(np.prod(gn))]
    o,h,d=8+18*8,b'RBSP'+struct.pack('<i',1),[]; 
    for x in L: h+=struct.pack('<ii',o,len(x)); x+=b'\0'*(-len(x)%4); d.append(x); o+=len(x)
    os.makedirs(os.path.dirname(path),exist_ok=True); open(path,'wb').write(h+b''.join(d)); print(path,o//1024,'KB, surfaces',len(surf),'corners',len(V),'triangles',ni//3,'brushes',len(ALL),'planes',len(planes),'nodes',len(nodes),'leafs',len(leafs),'leaf surfaces',len(ls),'leaf brushes',len(lb))
    return V,names
