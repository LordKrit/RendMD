import zipfile,glob,os,numpy as np; from xml.etree import ElementTree as ET
K='/tmp/sen/kit/files/'
def load(f):
    z=zipfile.ZipFile(f); n=[q for q in z.namelist() if q.endswith('.model')]; out=[]
    for q in n:
        r=ET.fromstring(z.read(q)); ns={'m':r.tag[1:].split('}')[0]}; ob={}
        for o in r.iter('{%s}object'%ns['m']):
            me=o.find('m:mesh',ns)
            if me is None: ob[o.get('id')]=[(c.get('objectid'),c.get('transform')) for c in o.iter('{%s}component'%ns['m'])]; continue
            V=np.array([[float(v.get(k)) for k in 'xyz'] for v in me.iter('{%s}vertex'%ns['m'])]); T=np.array([[int(t.get('v%d'%k)) for k in(1,2,3)] for t in me.iter('{%s}triangle'%ns['m'])]); ob[o.get('id')]=(V,T)
        def tf(V,t):
            if not t: return V
            a=np.array([float(x) for x in t.split()]).reshape(4,3); return V@a[:3]+a[3]
        def get(i):
            o=ob[i]
            if isinstance(o,tuple): return [o]
            return [(tf(V,t),T) for j,t in o for V,T in get(j)]
        for it in r.iter('{%s}item'%ns['m']):
            for V,T in get(it.get('objectid')): out.append((tf(V,it.get('transform')),T))
    return out
if __name__=='__main__':
    for f in sorted(glob.glob(K+'*/*.3mf')):
        for V,T in load(f): e=V[T]; vol=np.einsum('ij,ij->i',e[:,0],np.cross(e[:,1],e[:,2])).sum()/6; print(os.path.relpath(f,K),len(V),len(T),'lo',V.min(0).round(1),'hi',V.max(0).round(1),'vol',round(vol))
