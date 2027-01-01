# facekey.py in.rmd.vol out.rmd.vol [k]: a soft key light from the front for whoever stands at the Chancellor's place (only people see it: it is added to the first further light volume)
import sys,struct,numpy as np
b=bytearray(open(sys.argv[1],'rb').read()); k=float(sys.argv[3]) if len(sys.argv)>3 else 1.
org=np.array(struct.unpack_from('<3f',b,8)); st=np.array(struct.unpack_from('<3f',b,20)); n=struct.unpack_from('<3i',b,32); N=n[0]*n[1]*n[2]
w=np.frombuffer(bytes(b[44:44+N*32]),'<u4').reshape(N,8).copy(); i=np.arange(N); P=org+np.stack([i%n[0],i//n[0]%n[1],i//n[0]//n[1]],1)*st
def dec(x): return np.stack([x&511,(x>>9)&511,(x>>18)&511],-1)*2.0**((x>>27).astype(int)-24)[...,None]
def enc(D):
    D=np.maximum(D,0); e=np.clip(np.ceil(np.log2(np.maximum(D.max(-1),1e-8)*(512/511.))),-15,16).astype(int); m=np.minimum(np.round(D/2.0**(e-9)[...,None]),511).astype(np.uint32); return m[...,0]|m[...,1]<<9|m[...,2]<<18|(e+15).astype(np.uint32)<<27
L=dec(w[:,:7]); c=np.argmin(((P-[6,0,2312])**2).sum(1)); print('before',P[c],L[c].round(3).tolist(),(w[c,7]>>np.array([0,8,16])&255).astype(int)-128,w[c,7]>>24)
d=np.sqrt(((P-[6,0,2318])*[1,1,.8])**2@np.ones(3)); a=np.clip((105-d)/60,0,1); a=a*a*(3-2*a)
key=np.array([1.,.97,.92])
for f,g in ((0,1.),(2,.42),(3,.34),(4,.25),(5,.2)): L[:,f]+=a[:,None]*key*g*k
print('after ',L[c].round(3).tolist()); w[:,:6]=enc(L[:,:6]); b[44:44+N*32]=w.astype('<u4').tobytes(); open(sys.argv[2],'wb').write(b)
