# the pieces of the Senate as triangles. Units: 36 = 1 m. A piece is a dict material -> [P, N, UV, T]
import numpy as np
cat=np.concatenate
class Mesh:
    def __init__(s): s.m={}
    def add(s,mat,P,N,UV,T):
        s.m.setdefault(mat,[]).append((np.asarray(P,float).reshape(-1,3),np.asarray(N,float).reshape(-1,3),np.asarray(UV,float).reshape(-1,2),np.asarray(T,int).reshape(-1,3)))
    def done(s):
        o={}
        for k,l in s.m.items():
            n=np.cumsum([0]+[len(q[0]) for q in l]); o[k]=(cat([q[0] for q in l]),cat([q[1] for q in l]),cat([q[2] for q in l]),cat([q[3]+n[i] for i,q in enumerate(l)]))
        return o
    def sheet(s,mat,P,UV,hard=(),flip=False,wrap=False):
        """P rows x columns x 3. hard: rows with an edge. seen from the side where row x column points"""
        P=np.asarray(P,float); nr,na=P.shape[:2]; cut=[0]+sorted(h for h in hard if 0<h<nr-1)+[nr-1]
        for a,b in zip(cut,cut[1:]):
            Q=P[a:b+1]; W=UV[a:b+1]; r=b-a+1; e1=Q[1:,:-1]-Q[:-1,:-1]; e2=Q[:-1,1:]-Q[:-1,:-1]; d1=Q[1:,1:]-Q[:-1,1:]; d2=Q[1:,1:]-Q[1:,:-1]
            f=np.cross(e2,e1)+np.cross(d2,d1); f=-f if flip else f
            N=np.zeros_like(Q); N[:-1,:-1]+=f; N[1:,:-1]+=f; N[:-1,1:]+=f; N[1:,1:]+=f
            if wrap: t=N[:,0]+N[:,-1]; N[:,0]=t; N[:,-1]=t
            N/=np.maximum(np.linalg.norm(N,axis=2,keepdims=True),1e-9)
            i=(np.arange(r-1)[:,None]*na+np.arange(na-1)).ravel(); T=cat([np.stack([i,i+1,i+na+1],1),np.stack([i,i+na+1,i+na],1)]); 
            if flip: T=T[:,::-1]
            k=np.linalg.norm(np.cross(Q.reshape(-1,3)[T[:,1]]-Q.reshape(-1,3)[T[:,0]],Q.reshape(-1,3)[T[:,2]]-Q.reshape(-1,3)[T[:,0]]),axis=1)>1e-3
            s.add(mat,Q,N,W,T[k])
    def lathe(s,mat,prof,a0,a1,seg,uv,hard=(),o=(0,0,0),flip=False):
        """prof [(r,z)] or f(angle)->[(r,z)]; uv(angle array, row, arc length) -> u,v ; rows from bottom to top, seen from outside"""
        an=np.linspace(a0,a1,seg+1); t=np.radians(an); pr=np.stack([np.asarray(prof(a) if callable(prof) else prof,float) for a in an],1)   # row x col x 2
        P=np.stack([pr[...,0]*np.cos(t)+o[0],pr[...,0]*np.sin(t)+o[1],pr[...,1]+o[2]],2); L=cat([np.zeros((1,seg+1)),np.cumsum(np.hypot(*np.moveaxis(np.diff(pr,axis=0),2,0)),0)])
        UV=np.stack([np.stack(np.broadcast_arrays(*uv(an,i,L[i])),1) for i in range(len(P))]); s.sheet(mat,P,UV,hard,flip,wrap=abs(a1-a0-360)<1e-6)
    def poly(s,mat,pts,uv=None,n=None):
        """flat convex polygon, counter clockwise from where it is seen"""
        p=np.asarray(pts,float); q=np.cross(p[1]-p[0],p[2]-p[0]); q/=np.linalg.norm(q)
        if uv is not None and np.ptp(np.asarray(uv,float),axis=0).max()<1e-6:      # one spot of the picture: spread a little, a normal picture needs directions
            a=(p[1]-p[0])/np.linalg.norm(p[1]-p[0]); b_=np.cross(q,a); uv=np.asarray(uv,float)+np.stack([(p-p[0])@a,-(p-p[0])@b_],1)/2600.
        s.add(mat,p,np.repeat(q[None] if n is None else np.asarray(n,float)[None],len(p),0),uv if uv is not None else np.zeros((len(p),2)),[(0,i,i+1) for i in range(1,len(p)-1)])
    def box(s,mat,lo,hi,uv=lambda p,ax:None,faces='xXyYzZ',rot=0.,o=(0,0,0)):
        (x,y,z),(X,Y,Z)=lo,hi; F=dict(x=[(x,Y,z),(x,y,z),(x,y,Z),(x,Y,Z)],X=[(X,y,z),(X,Y,z),(X,Y,Z),(X,y,Z)],y=[(x,y,z),(X,y,z),(X,y,Z),(x,y,Z)],Y=[(X,Y,z),(x,Y,z),(x,Y,Z),(X,Y,Z)],z=[(x,Y,z),(X,Y,z),(X,y,z),(x,y,z)],Z=[(x,y,Z),(X,y,Z),(X,Y,Z),(x,Y,Z)])
        c,q=np.cos(np.radians(rot)),np.sin(np.radians(rot))
        for f in faces:
            p=np.array(F[f],float); w=uv(p,'xyz'.index(f.lower())); p=np.stack([p[:,0]*c-p[:,1]*q+o[0],p[:,0]*q+p[:,1]*c+o[1],p[:,2]+o[2]],1); s.poly(mat,p,w)
    def put(s,b,M=np.eye(3),o=(0,0,0),only=None):
        for k,(P,N,UV,T) in (b.done() if isinstance(b,Mesh) else b).items():
            if only is None or k in only: s.add(k,P@np.asarray(M).T+np.asarray(o,float),N@np.asarray(M).T,UV,T)
def rot(deg): c,q=np.cos(np.radians(deg)),np.sin(np.radians(deg)); return np.array([[c,-q,0],[q,c,0],[0,0,1]])
A=2048.
# ---- a senate pod. front = +x (towards the middle of the hall), strip of light at z 5..13
F=np.array([(103,1),(108,14),(105.5,24),(99,36),(89,47),(80,53),(71,57),(65,58),(62,56)],float); B=np.array([(103,1),(108,14),(106,26),(101,42),(93,58),(84,69),(74,76),(67,78),(63,76)],float); VR=[20,60,165,300,438,520,640,720,786]
R_IN=61.; FLOOR=20.
def prof(a): w=abs((a+180)%360-180); k=np.clip((w-97)/8,0,1); k=k*k*(3-2*k); return F*(1-k)+B*k
def half(a): return np.abs((a+180)%360-180)
WIDE=1.13
def widen(s):
    for l in s.m.values():
        for i,(P,N,UV,T) in enumerate(l): N=N*[1/WIDE,1/WIDE,1]; l[i]=(P*[WIDE,WIDE,1],N/np.linalg.norm(N,axis=1,keepdims=True),UV,T)
    return s
def pod(d):
    return widen(pod_(d))
def pod_(d):
    """d: 2 close, 1 for the far rows, 0 very far"""
    s=Mesh(); seg={2:120,1:40,0:24}[d]; rows={2:list(range(9)),1:[0,1,2,4,6,8],0:[0,1,4,6,8]}[d]
    an=lambda a:half(a)/180; 
    def shell(a0,a1,n): s.lathe('pod',lambda a:prof(a)[rows],a0,a1,n,lambda a,i,L:(an(a),np.full_like(a,VR[rows[i]]/A)),hard=())
    shell(0,180,seg//2); shell(180,360,seg//2)
    # the strip
    for a0,a1 in ((-106,106),(119,166),(194,241)): s.lathe('strip',[(107.6,4.5),(108.8,9),(108.2,13.4)] if d else [(107.6,4.5),(108.6,13.4)],a0,a1,max(3,round((a1-a0)/360*seg)),lambda a,i,L:(a*.02,np.full_like(a,[.1,.5,.9][i] if d else [.1,.9][i])))
    s.lathe('pod',[(97,-4),(103,1)],0,360,seg,lambda a,i,L:(a/360,np.full_like(a,[.17,.19][i])))
    # inside wall: low in front, high behind
    vi=lambda z:(1236-(z-FLOOR)*6.87)/A
    def inner(a): q=prof(a)[-1]; return [(R_IN,FLOOR),(q[0]-.8,q[1])]
    for a0,a1 in ((0,180),(180,360)): s.lathe('pod',inner,a0,a1,seg//2,lambda a,i,L:(an(a),vi(np.full_like(a,FLOOR) if i==0 else np.array([prof(q)[-1][1] for q in a]))),flip=True)
    def disc(z,r,cx,cy,up,n):
        t=np.linspace(0,2*np.pi,n+1)[:-1]; p=np.stack([r*np.cos(t),r*np.sin(t),np.full(n,z)],1); w=np.stack([(cx+318*np.cos(t))/A,(cy-318*np.sin(t))/A],1); p=cat([[(0,0,z if up else z-9)],p]); w=cat([[(cx/A,cy/A)],w]); T=[(0,i+1,(i+1)%n+1) for i in range(n)]
        nn=np.zeros_like(p); nn[:,2]=1 if up else -1; s.add('pod',p,nn,w,T if up else [q[::-1] for q in T])
    disc(FLOOR,R_IN,320,1610,True,seg//2); disc(-4,97,980,1610,False,seg//2)
    # engines
    for q in (-1,1):
        o=(117*np.cos(np.radians(111)),117*q*np.sin(np.radians(111)),0); pr=[(20,2),(21,15),(25,60),(24.8,65.5),(22,70),(13,73),(0,74)] if d==2 else [(20,3),(25,59),(23.5,67),(15,71.5),(0,73)] if d else [(20,3),(25,62),(0,74)]; h=[3,15,60]
        n={2:28,1:12,0:7}[d]; vv=lambda z:(1700+np.clip((z-3)/62,0,1.06)*255)/A
        s.lathe('pod',pr,0,360,n,lambda a,i,L:((1724+a/360*312)/A,np.full_like(a,vv(pr[i][1]))),hard=(1,) if d==2 else (),o=o); s.lathe('pod',[(0,2),(19.5,3)],0,360,n,lambda a,i,L:(a*0+.84,a*0+.835),o=o)
    # seats
    for q in (-1,1):
        pr=[(43,FLOOR),(43,33),(45,36.5),(57,36),(58.5,40),(59.5,70),(62,73)] if d==2 else [(43,FLOOR),(43,35),(58,36),(61,72)]; vs=[.0,.18,.26,.42,.47,.94,1.] if d==2 else [0,.22,.44,1.]
        a0,a1=(116,164) if q>0 else (-164,-116)
        if d: s.lathe('pod',pr,a0,a1,{2:12,1:3}[d],lambda a,i,L:((1322+np.abs((a-a0)/(a1-a0))*376)/A,np.full_like(a,(2028-vs[i]*306)/A)),hard=(2,3) if d==2 else (1,2),flip=False) if False else None
        if d:
            t=np.radians(np.linspace(a0,a1,{2:12,1:3}[d]+1)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,z)],1) for r,z in pr]); U=np.linspace(0,1,len(t)); UV=np.stack([np.stack([(1322+U*376)/A,np.full_like(U,(2028-v*306)/A)],1) for v in vs]); s.sheet('pod',P,UV,hard=(2,4) if d==2 else (1,2),flip=True)
            for a,sg in ((a0,-1),(a1,1)):
                t_=np.radians(a); c,k=np.cos(t_),np.sin(t_); p=[(r*c,r*k,z) for r,z in pr]+[(62*c,62*k,FLOOR)]; s.poly('pod',p if sg<0 else p[::-1],[(.66+r*.0006,.86+z*.0003) for r,z in pr]+[(.68,.87)])
    # console with the prow
    wf=lambda x:17.-np.clip((x-50)*.19,0,10.5); side=[(44,FLOOR),(97,FLOOR),(105.8,15),(103.5,34),(97,64),(90,90),(86,95),(80,96),(66,88),(50,68),(44,60)]; 
    uvs=lambda p:[(1330/A+(x-44)*9.2/A,(1680-(z-15)*4.7)/A) for x,_,z in p]
    for q in(-1,1):
        p=[(x,q*wf(x),z) for x,z in side]; p=p if q<0 else p[::-1]; s.poly('pod',p,uvs(p)) if False else None
        # not convex: a fan from a point inside
        c=(72,q*wf(72),50); pts=[c]+p; m=len(p); n=np.repeat([[.19,q,.03]],m+1,0); s.add('pod',pts,n/np.linalg.norm(n[0]),uvs(pts),[(0,i+1,(i+1)%m+1) for i in range(m)])
    def strip_(mat,a,b,ua,ub,wa=None,wb=None):
        (x,z),(X,Z)=a,b; ya,yb=wa or wf(x),wb or wf(X); s.poly(mat,[(x,-ya,z),(x,ya,z),(X,yb,Z),(X,-yb,Z)][::1],[ua[0],ua[1],ub[1],ub[0]])
    fl=lambda v0,v1:([(1800/A,v0/A),(1900/A,v0/A)],[(1800/A,v1/A),(1900/A,v1/A)])
    for i in range(2,8):    # front and top
        strip_('pod',side[i],side[i+1],*fl(1360+i*12,1372+i*12))
    for i in (8,9): strip_('console' if i==8 else 'pod',side[i],side[i+1],*(([(1,0),(0,0)],[(1,1),(0,1)]) if i==8 else fl(1500,1512)))
    strip_('pod',side[10],side[0],*fl(1520,1560))
    # the ridge down the prow, two white lamps beside it
    if d==2:
        for q in(-3.5,3.5): s.box('pod',(0,q-1,0),(1.6,q+1,76),lambda p,ax:np.full((4,2),.86)) if False else None
        rg=[(106.8,16),(104.6,35),(98,65),(91,91)]; 
        for (x,z),(X,Z) in zip(rg,rg[1:]):
            for y in(-3.6,2.): s.poly('pod',[(x+.9,y,z),(x+.9,y+1.6,z),(X+.9,y+1.6,Z),(X+.9,y,Z)],[(.91,.7)]*4); s.poly('pod',[(x-1,y,z),(x+.9,y,z),(X+.9,y,Z),(X-1,y,Z)],[(.91,.7)]*4); s.poly('pod',[(x+.9,y+1.6,z),(x-1,y+1.6,z),(X-1,y+1.6,Z),(X+.9,y+1.6,Z)],[(.91,.7)]*4)
    for q in(-1,1):
        t=np.radians(17.3*q); c,k=np.cos(t),np.sin(t); u=np.array([-k,c,0]); o=np.array([105.4*c,105.4*k,24]); up=np.array([99.4*c,99.4*k,35])-o; up/=np.linalg.norm(up); n=np.cross(u,up); a=o+n*1.0+up*1.5
        h=4.6; s.poly('lamp',[a-u*h,a+u*h,a+u*h+up*7,a-u*h+up*7],[(0,1),(1,1),(1,0),(0,0)])
        if d==2: b=o+n*.6; s.poly('pod',[b-u*6.2,b+u*6.2,b+u*6.2+up*10,b-u*6.2+up*10],[(.86,.67)]*4)
    if d==2:      # two chairs with open backs beside the console
        for q in(-1,1):
            u=lambda p,ax:np.full((4,2),.86)*[1,.78]
            s.box('pod',(18,q*31-8,FLOOR),(33,q*31+8,FLOOR+14),u)
            for y in(-7.5,5.7): s.box('pod',(15.5,q*31+y,FLOOR+10),(18,q*31+y+1.8,FLOOR+34),u)
            s.box('pod',(15.5,q*31-7.5,FLOOR+31),(18,q*31+7.5,FLOOR+35),u)
    # rail
    if d:
        for q in(-1,1):
            t=np.radians(np.linspace(13,101,{2:30,1:7}[d])*q); ring={2:7,1:3}[d]; rr={2:1.5,1:1.7}[d]
            e=np.linspace(0,2*np.pi,ring+1); P=np.stack([np.stack([(66+rr*np.cos(x))*np.cos(t),(66+rr*np.cos(x))*np.sin(t),np.full_like(t,75)+rr*np.sin(x)],1) for x in e]); UV=np.zeros((*P.shape[:2],2)); UV[...,0]=.45; UV[...,1]=.33; s.sheet('chrome',P,UV,flip=q<0)
            if d==2:
                for a0,a1 in((13,19),(52,62),(95,101)):
                    t=np.radians(np.linspace(a0,a1,5)*q); P=np.stack([np.stack([(66+2.2*np.cos(x))*np.cos(t),(66+2.2*np.cos(x))*np.sin(t),np.full_like(t,75)+2.2*np.sin(x)],1) for x in e]); UV=np.zeros((*P.shape[:2],2)); UV[...,0]=.70; UV[...,1]=.90; s.sheet('pod',P,UV,flip=q<0)
                for a in(38,76): t_=np.radians(a*q); s.lathe('chrome',[(1,57),(1,74)],0,360,6,lambda a,i,L:(a*0+.45,a*0+.33),o=(66*np.cos(t_),66*np.sin(t_),0))
    return s
# ---- what stands behind and under a docked pod: housing with a slanting front, door, lamps
def dock(d):
    s=Mesh(); top,bot=-6.,-112.; f=lambda z:58-(top-z)*.62     # front x at height z
    y0,y1=102.,92.; back=-190.
    uv=lambda p,ax:None
    p=[(f(bot),-y1,bot),(f(bot),y1,bot),(f(top),y0,top),(f(top),-y0,top)]; s.poly('housing',p,[(0,1),(1,1),(1,0),(0,0)])
    for q in(-1,1):
        p=[(back,q*y1,bot),(f(bot),q*y1,bot),(f(top),q*y0,top),(back,q*y0,top)]; s.poly('housing',p if q<0 else p[::-1],[(0,1),(.95,1),(1,.5),(0,.5)] if q<0 else [(0,1),(.95,1),(1,.5),(0,.5)][::-1])
    s.poly('housing',[(back,-y0,top),(f(top),-y0,top),(f(top),y0,top),(back,y0,top)],[(0,0),(1,0),(1,.45),(0,.45)])
    s.poly('housing',[(back,y1,bot),(f(bot),y1,bot),(f(bot),-y1,bot),(back,-y1,bot)],[(0,0),(1,0),(1,.45),(0,.45)])
    # door behind the seats
    s.box('door',(-150,-30,top),(-112,30,100),lambda p,ax:np.stack([(p[:,1]+30)/60 if ax==0 else (p[:,0]+150)/60,(100-p[:,2])/106],1) if ax<2 else np.stack([(p[:,0]+150)/60,(p[:,1]+30)/60],1),'XyYZ')
    s.box('lamp_orange',(-116,-3,100),(-109,3,106),lambda p,ax:[(0,0),(1,0),(1,1),(0,1)],'XyYZ')
    for q in(-1,1):
        s.box('housing',(-64,q*103-5,top),(-52,q*103+5,26),lambda p,ax:[(.1,.6),(.2,.6),(.2,.3),(.1,.3)],'xXyYZ'); s.box('lamp_yellow',(-61,q*103-3,26),(-54,q*103+3,31),lambda p,ax:[(0,0),(1,0),(1,1),(0,1)],'xXyYZ')
    return s
dock_=dock
def dock(d): return widen(dock_(d))
def count(m): return {k:(len(v[0]),len(v[3])) for k,v in m.done().items()}
if __name__=='__main__':
    for d in(2,1,0): c=count(pod(d)); print(d,c,sum(v[1] for v in c.values()),sum(v[0] for v in c.values()))
    print(count(dock(1)))
