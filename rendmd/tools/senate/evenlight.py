# evenlight.py in.rmd out.rmd : takes the grain out of the light in the corners. Corners close together that face the same way share their light
import sys,pickle,numpy as np; from scipy.spatial import cKDTree
surf=pickle.load(open('/tmp/sen/surf.pkl','rb')); b=bytearray(open(sys.argv[1],'rb').read()); h=np.frombuffer(b,'<i4',12); nv=h[5]; at=72+int(h[2])*(h[3]**2*4+h[4]**2*3)+nv*4; x=np.frombuffer(bytes(b[at:at+nv*4]),'<u4')
L=np.stack([x&511,(x>>9)&511,(x>>18)&511],1)*2.0**((x>>27).astype(int)-24)[:,None]; P=np.concatenate([s[1] for s in surf]); N=np.concatenate([s[2] for s in surf]); mat=np.repeat([s[0] for s in surf],[len(s[1]) for s in surf]); D=L.copy()
R=dict(dome=(13,.93),pod=(13,.9),floor=(34,.99),carpet=(40,.97),column=(16,.93),housing=(30,.97),panel=(10,.97),leather=(9,.97),trim=(8,.9),emblem=(5,.8),crowd=(9,.5),roof=(260,.9),wall=(26,.95),strip=(20,.5),door=(20,.97))
for m,(r,c) in R.items():
    i=np.flatnonzero(mat==m); 
    if not len(i): continue
    for a in range(2 if m in('dome','floor','column','pod') else 1):
        t=cKDTree(P[i]); k=min(24,len(i)); d,j=t.query(P[i],k=k,distance_upper_bound=r,workers=-1); ok=j<len(i); j=np.where(ok,j,0); w=np.where(ok,np.exp(-(np.where(ok,d,0)/r)**2*1.5),0)*(np.einsum('ijk,ik->ij',N[i][j],N[i])>c); q=D[i][j]; lum=q.sum(2); md=np.nanmedian(np.where(w>0,lum,np.nan),axis=1)[:,None]; w=w*(lum>.35*md)+1e-9*ok       # corners that lie hidden under another part are black: they do not count, and take the light of the others
        D[i]=(q*w[...,None]).sum(1)/np.maximum(w.sum(1),1e-12)[:,None]
D=np.maximum(D,0); e=np.clip(np.ceil(np.log2(np.maximum(D.max(1),1e-8)*(512/511.))),-15,16).astype(int); m=np.minimum(np.round(D/2.0**(e-9)[:,None]),511).astype(np.uint32); y=m[:,0]|m[:,1]<<9|m[:,2]<<18|(e+15).astype(np.uint32)<<27
b[at:at+nv*4]=y.astype('<u4').tobytes(); open(sys.argv[2],'wb').write(b); print('mean before %.4f after %.4f'%(L.mean(),D.mean()))
