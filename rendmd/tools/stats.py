"""mean light per room of a bake. usage: stats.py scene.bin light.rmd profile.json"""
import sys,struct,json,numpy as np
s=open(sys.argv[1],'rb').read(); r=open(sys.argv[2],'rb').read(); C=json.load(open(sys.argv[3]))
_,nm,ng,nt,nv,pg=struct.unpack_from('<6i',s); o=24+nm*44+ng*128*128*12
T=np.frombuffer(s,'<f4',nt*30,o).reshape(nt,3,10); I=np.frombuffer(s,'<i4',nt*4,o+nt*120).reshape(nt,4)
h=struct.unpack_from('<12i',r); P,S,D=h[2],h[3],h[4]
v=np.frombuffer(r,'<u4',P*S*S,72).reshape(P,S,S); d=np.exp2((v>>27).astype(int)-24.0); L=np.stack([(v&511)*d,(v>>9&511)*d,(v>>18&511)*d],-1)
ok=I[:,2]>=0; c=T[ok].mean(1); u=np.clip((c[:,5:7]*S).astype(int),0,S-1); val=L[I[ok,2],u[:,1],u[:,0]]; A=np.linalg.norm(np.cross(T[ok,1,:3]-T[ok,0,:3],T[ok,2,:3]-T[ok,0,:3]),axis=1)/2
lo,hi=C.get('stats_z',[-1e9,1e9]); play=(c[:,2]>lo)&(c[:,2]<hi)   # heights that count, where people play
for z in C['zones']:
    m=play&(c[:,:3]>=z['min']).all(1)&(c[:,:3]<z['max']).all(1)
    for n,q in(('floor',c[:,9]>.8),('wall',abs(c[:,9])<.4),('ceil',c[:,9]<-.8)):
        k=m&q
        if k.sum(): print(z['name'],n,np.average(val[k],axis=0,weights=A[k]).round(3),'p10/90',np.percentile(val[k]@[.21,.72,.07],[10,50,90]).round(3))
