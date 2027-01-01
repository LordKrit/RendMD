# the egg on the podium, from the printing kit the user sent (3mf, parts in their place). Cleaned, smoothed, sorted into materials, cut fine enough for light in its corners
import sys; sys.path.insert(0,'/tmp/sen/b')
from kit import load,K; import numpy as np
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components as CC
def weld(V,T):
    k=np.round(V*200).astype(np.int64); _,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); T=inv.reshape(-1)[T]; T=T[(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2])]; return V[i],T
def fn(V,T): n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); a=np.linalg.norm(n,axis=1); return n/np.maximum(a,1e-12)[:,None],a/2
def edges(T): e=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),axis=1); f=np.tile(np.arange(len(T)),3); o=np.lexsort((e[:,1],e[:,0])); e,f=e[o],f[o]; s=(e[1:]==e[:-1]).all(1); return f[:-1][s],f[1:][s]
def regions(V,T,deg):
    n,a=fn(V,T); i,j=edges(T); k=(n[i]*n[j]).sum(1)>np.cos(np.radians(deg)); g=coo_matrix((np.ones(k.sum()),(i[k],j[k])),shape=(len(T),)*2); return CC(g,directed=False)[1],n,a
def fine(V,T,L,tag):
    """long edges are halved until none is longer than L. Neighbours halve the same edge, so nothing tears"""
    for _ in range(12):
        E=np.stack([T,np.roll(T,-1,1)],2); l=np.linalg.norm(V[E[...,0]]-V[E[...,1]],axis=2); big=l>L
        if not big.any(): break
        key=np.sort(E,axis=2).reshape(-1,2); u,inv=np.unique(key[big.ravel()],axis=0,return_inverse=True); mid=np.full(len(key),-1); mid[big.ravel()]=len(V)+inv.reshape(-1); mid=mid.reshape(-1,3); V=np.concatenate([V,(V[u[:,0]]+V[u[:,1]])/2]); O=[];G=[]
        for t,m,g,ln in zip(T.tolist(),mid.tolist(),tag.tolist(),l.tolist()):
            c=sum(x>=0 for x in m)
            if c==0: O.append(t);G.append(g)
            elif c==3: a,b,d=m; O+=[(t[0],a,d),(a,t[1],b),(d,b,t[2]),(a,b,d)];G+=[g]*4
            elif c==1: r=next(i for i in range(3) if m[i]>=0); q=t[r:]+t[:r]; O+=[(q[0],m[r],q[2]),(m[r],q[1],q[2])];G+=[g]*2
            else: r=next(i for i in range(3) if m[i]<0); q=t[r:]+t[:r]; a,b=m[(r+1)%3],m[(r+2)%3]; O+=[(q[0],q[1],a),(a,q[2],b),(q[0],a,b)];G+=[g]*3
        T=np.array(O);tag=np.array(G)
    return V,T,tag
def smooth(V,T,deg):
    """corners split where an edge is sharper than deg"""
    n,a=fn(V,T); w=np.zeros((len(T),3))
    for k in range(3): p,q,r=V[T[:,k]],V[T[:,(k+1)%3]],V[T[:,(k+2)%3]]; x,y=q-p,r-p; w[:,k]=np.arccos(np.clip((x*y).sum(1)/np.maximum(np.linalg.norm(x,axis=1)*np.linalg.norm(y,axis=1),1e-12),-1,1))
    from collections import defaultdict; at=defaultdict(list)
    for f,t in enumerate(T.tolist()):
        for k in range(3): at[t[k]].append((f,k))
    cs=np.cos(np.radians(deg)); P=[];N=[];C=np.zeros_like(T); 
    for v,l in at.items():
        F=np.array([f for f,_ in l]); ang=w[F,[k for _,k in l]]; m=n[F]@n[F].T>cs; G={}
        for i,(f,k) in enumerate(l):
            z=(n[F]*(ang*m[i])[:,None]).sum(0); z/=max(np.linalg.norm(z),1e-9); key=tuple(z.round(2)); 
            if key not in G: G[key]=len(P); P.append(V[v]); N.append(z)
            C[f,k]=G[key]
    return np.array(P),np.array(N),C
S_=.95; Z0=2196.; W=lambda p:np.stack([-(p[...,1]-8)*S_,p[...,0]*S_,(p[...,2]+5)*S_+Z0],-1)
def build(s):
    """puts the egg into the mesh s (hall.py)"""
    def part(V,T,tag,L=14.,deg=32.,uv=None):
        V,T,tag=fine(V,T,L,tag); P,N,C=smooth(V,T,deg); Q=W(P); M=np.stack([-N[:,1],N[:,0],N[:,2]],1)
        for m in np.unique(tag):
            t=C[tag==m]; i,inv=np.unique(t,return_inverse=True); p=P[i]; n=np.abs(N[i]); u=p[:,[0,2]]/150. if m in('dome','emblem','trim') else np.where((n[:,2]>.7)[:,None],p[:,[0,1]],np.where((n[:,0]>.7)[:,None],p[:,[1,2]],p[:,[0,2]]))/(64. if m=='leather' else 128.); s.add(str(m),Q[i],M[i],u*[1,-1],inv.reshape(-1,3))
    V,T=weld(*load(K+'Main Body/Main Body Full.3mf')[0]); r,n,a=regions(V,T,24); A=np.bincount(r,a); c=V[T].mean(1); tag=np.empty(len(T),object)
    for k in range(len(A)):
        m=r==k; p=V[T[m]].reshape(-1,3); lo,hi=p.min(0),p.max(0); q=(n[m]*a[m][:,None]).sum(0)/max(A[k],1e-9); o=(lo+hi)/2
        if hi[2]<-4.5: t='-'
        elif abs(q[1])>.98 and(lo[1]>42 or -43<lo[1]): t='panel' if A[k]>1500 else 'inlay'
        elif q[2]>.98 and A[k]>5000: t='floor'
        elif 52<abs(o[0])<67 and 66<o[2]<97 and o[1]<-45: t='dome'
        elif A[k]>1200: t='dome'
        elif abs(o[0])<23 and o[2]>74 and hi[0]-lo[0]<46: t='emblem'
        else: t='trim'
        tag[m]=t
    k=tag!='-'; part(V,T[k],tag[k].astype(str),14,38)
    # belly: the outline of the bottom, drawn in to the neck in an even curve
    b=V[V[:,2]<-4.6][:,:2]-[0,8]; th=np.linspace(0,2*np.pi,97); from scipy.spatial import ConvexHull; h=ConvexHull(b); R_=np.array([min((-e[2]/(e[:2]@d)) for e in h.equations if e[:2]@d>1e-6) for d in np.stack([np.cos(th),np.sin(th)],1)])*S_
    G=[];UV=[]
    for w in np.linspace(0,np.pi/2,10): rr=45.5+(R_-45.5)*np.cos(w)**.85; G.append(np.stack([-rr*np.sin(th),rr*np.cos(th),np.full(97,Z0-27*np.sin(w))],1)); UV.append(np.stack([th/2/np.pi*4,np.full(97,w/2)],1))
    s.sheet('dome',np.array(G)[::-1],np.array(UV)[::-1],wrap=True)
    def box(lo,hi,mat,top,faces='xXyYZ'):
        from geo import Mesh
        for f in faces: x=Mesh(); x.box('q',lo,hi,lambda p,ax:None,f); P,N,UV_,T_=x.done()['q']; part(P,T_,np.full(len(T_),top if f=='Z' else mat),14)
    bk=load(K+'Back Parts/Back Rest Full.3mf')
    for i,(V,T) in enumerate(bk):
        V,T=weld(V,T)
        if i in(1,2): continue      # its two benches are lower than the raised places
        r,n,a=regions(V,T,20); A=np.bincount(r,a); q=np.array([(n[r==k]*a[r==k][:,None]).sum(0)/max(A[k],1e-9) for k in range(len(A))]); tag=np.where((q[r,1]<-.98)&(A[r]>300),'leather','panel') if i==0 else np.full(len(T),'floor'); part(V,T,tag,14)
    V,T=weld(*load(K+'Palpatine Seat/Main Seat.3mf')[0]); V=V+[0,0,24]; n,a=fn(V,T); c=V[T].mean(1); part(V,T,np.where((c[:,1]>17)&(c[:,2]>73),'leather',np.where(n[:,2]>.9,'floor','panel')),14)
    box((-34.9,-40,13),(34.9,42,71.8),'panel','floor'); 
    for q in(-1,1):
        x0,x1=sorted((q*35,q*80)); box((x0,-40,13),(x1,35,50),'panel','floor'); x0,x1=sorted((q*80,q*96.5)); box((x0,-40,13),(x1,35,31.5),'panel','floor')
        for y,z,x in((35,50,80),(35,31.5,96.5)):       # thin light in the edge of each step
            p=[(q*(x+.15),-38,z-3),(q*(x+.15),33,z-3),(q*(x+.15),33,z-1.8),(q*(x+.15),-38,z-1.8)]; w=[W(np.array(v,float)) for v in p]; s.poly('lamp',w if q>0 else w[::-1],[(0,1),(1,1),(1,0),(0,0)])
        p=[(q*35.05,-38,69),(q*35.05,40,69),(q*35.05,40,70.2),(q*35.05,-38,70.2)]; w=[W(np.array(v,float)) for v in p]; s.poly('lamp',w if q>0 else w[::-1],[(0,1),(1,1),(1,0),(0,0)])
    for f,dz,m in(('Palpatine Seat/Screen Base.3mf',0,'panel'),('Palpatine Seat/Screen (No Buttons).3mf',0,'dome'),('Side - Data Pads/Side 1.3mf',0,'panel'),('Side - Data Pads/Side 2.3mf',0,'panel'),('Side - Data Pads/Side Datapad 1.3mf',12,'dome'),('Side - Data Pads/Side Datapad 2.3mf',12,'dome'),('Side Chairs/Lower Chair 1.3mf',28,'leather'),('Side Chairs/Lower Chair 2.3mf',28,'leather')):
        for V,T in load(K+f): V,T=weld(V,T); part(V+[0,0,dz],T,np.full(len(T),m),14)
    # the pictures in the boards, and the buttons
    pl=lambda y,z0,y0:z0-(y-y0)*.47/.883
    def scr(x0,x1,y0,y1,f,u0,u1): p=[(x0,y0,f(y0)),(x1,y0,f(y0)),(x1,y1,f(y1)),(x0,y1,f(y1))]; w=[W(np.array(v,float)) for v in p]; n=np.cross(w[1]-w[0],w[2]-w[0]); uv=[(u0,0),(u1,0),(u1,1),(u0,1)]; s.poly('screen',w if n[2]>0 else w[::-1],uv if n[2]>0 else uv[::-1])
    scr(16.2,-16.2,-29.2,-19.6,lambda y:103.4-(y+29.5)*(103.4-98)/10.2+.35,0,.62)
    for q in(-1,1): scr(q*46.5+6.4,q*46.5-6.4,-24.4,-19.6,lambda y:79+12-(y+24.7)*(79-76.2)/5.4+.35,.25 if q<0 else .75,.5 if q<0 else 1.)
    for q in(-1,1):
        for j in range(3):
            for i in range(2): x,y=q*(20.5+i*2.6),-27+j*2.3; f=lambda y:104.3-(y+34.3)*(104.3-91.9)/23.3+.3; h=.5; p=[(x-h,y-h,f(y-h)),(x+h,y-h,f(y-h)),(x+h,y+h,f(y+h)),(x-h,y+h,f(y+h))]; w=[W(np.array(v,float)) for v in p]; n=np.cross(w[1]-w[0],w[2]-w[0]); s.poly('lamp_orange' if i else 'dot_blue',w if n[2]>0 else w[::-1],[(0,0),(1,0),(1,1),(0,1)])
def solid(S):
    """collision"""
    V,T=load(K+'Main Body/Main Body Full.3mf')[0]
    for m,zs in((V[:,1]<-40,(0,12,30,50,70,86,98,107,115)),(V[:,1]>44.5,(0,12,30,50,70,90,105,117,127))):
        Q=V[m]; pts=[]; sg=-1 if Q[:,1].mean()<0 else 1; y0=-40 if sg<0 else 44.5
        for z in zs:
            q=Q[np.abs(Q[:,2]-z)<3.5]; 
            if not len(q): continue
            for w in np.linspace(0,np.pi,9): d=np.array([np.cos(w),sg*np.sin(w)]); k=q[np.argmax((q[:,:2]-[0,y0])@d)]; pts.append((k[0],k[1],z))
            pts+=[(q[:,0].min(),y0,z),(q[:,0].max(),y0,z)]
        S.hull(W(np.array(pts,float)))
    b=lambda lo,hi:S.hull(W(np.array([(x,y,z) for x in(lo[0],hi[0]) for y in(lo[1],hi[1]) for z in(lo[2],hi[2])],float)))
    b((-35,-40,0),(35,45,72)); b((-31,20,72),(31,45,99)); b((-29.5,-40,72),(29.5,-36,104)); S.hull(W(np.array([(x,y,z) for x in(-29.5,29.5) for y,z in((-40,90),(-40,104.5),(-35,104.5),(-11,91.5),(-13,90))],float)))
    for q in(-1,1): b((q*35,-40,0),(q*80,45,50)); b((q*80,-40,0),(q*96.5,45,31.5)); b((q*96.5,-40,-5),(q*107,45,13)); b((q*38,16,50),(q*63,45,76)); b((q*30,-40,50),(q*88,-30,90))
    S.prism(46,70,2169,2178,16,(0,0,0)); S.hull([(r*np.cos(t)*1.,r*np.sin(t),z) for t in np.linspace(0,2*np.pi,17)[:-1] for r,z in((70,2178),(97,2190),(98,2197))])
if __name__=='__main__':
    V,T=weld(*load(K+'Main Body/Main Body Full.3mf')[0]); r,n,a=regions(V,T,24); A=np.bincount(r,a); print(len(V),len(T),'regions',len(A)); c=V[T].mean(1)
    for k in np.argsort(-A)[:34]: m=r==k; p=V[T[m]].reshape(-1,3); print(k,'area',round(A[k]),'tris',m.sum(),'lo',p.min(0).round(),'hi',p.max(0).round(),'n',(n[m]*a[m][:,None]).sum(0).round(-1))
