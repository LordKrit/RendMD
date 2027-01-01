"""Real stone for walls whose picture shows cut blocks or old plaster: <out>/<texture>_n.jpg and _rmo.jpg at twice the size of the picture.
The colour picture stays as it is. Its joints are found, each block gets its own height, tilt and gloss, its edges are worn round, and the
surface gets the relief of its material: chisel marks and chips on blocks, trowel waves, pits and fine cracks on plaster.
usage: stonework.py <root> <out folder> <texture>=<blocks|plaster>[:joint depth[:relief]] ..."""
import sys,os,glob
import numpy as np
from PIL import Image
from scipy import ndimage as nd
B=lambda a,s:nd.gaussian_filter(a,s,mode='wrap')
def rnd(h,w,s,seed,sy=None): n=B(np.random.default_rng(seed).standard_normal((h,w)).astype(np.float32),(sy or s,s));return n/(n.std()+1e-9)
def sm(a,b,x): t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def find(root,rel):
    d=os.path.join(root,os.path.dirname(rel));b=os.path.basename(rel).lower()
    return next((os.path.join(d,f) for f in sorted(os.listdir(d)) if os.path.splitext(f)[0].lower()==b and f.lower().endswith(('.jpg','.png','.tga'))),None)
def joints(L,s):
    """courses first: rows that are dark all the way across. Then the upright joints of each course"""
    H,W=L.shape;d=nd.grey_closing(L,size=(int(17*s)|1,)*2,mode='wrap')-L;o=np.zeros(L.shape,bool)
    def lines(v,gap,k):
        b=v-nd.median_filter(v,size=int(gap)|1,mode='wrap');t=max(k*(np.median(np.abs(b))*1.48+1e-6),.28*np.percentile(b,99.6));pk=np.flatnonzero((b>=nd.maximum_filter1d(b,int(gap*.55)|1,mode='wrap'))&(b>t));return pk
    rows=lines(d.mean(1),70*s,5)
    if not len(rows): return o
    put=max(1,int(1.3*s))
    for a,y in enumerate(rows):
        y2=rows[(a+1)%len(rows)];span=(y2-y)%H or H;q=(np.arange(int(span*.12),int(span*.88))+y)%H
        for c in(np.arange(-put,put+1)+y): o[c%H]=True
        for x in lines(np.minimum(d[q].mean(0),np.quantile(d[q],.35,axis=0)*3+.004),90*s,5):
            z=(np.arange(span)+y)%H
            for c in(np.arange(-put,put+1)+x): o[z,c%W]=True
    return o
def make(root,rel,out,mode,depth,relief,seed):
    im=Image.open(find(root,rel)).convert('RGB');W,H=[min(2048,2*x if x<=1024 else x) for x in im.size];im=im.resize((W,H),Image.LANCZOS);A=np.asarray(im,np.float32)/255;L=A@np.array([.2126,.7152,.0722],np.float32);s=min(W,H)/1024
    sd=B((L-B(L,20*s))**2,20*s)**.5+.02;band=lambda a,b:np.clip((B(L,a*s)-B(L,b*s))/sd,-2,2)
    h=np.zeros((H,W),np.float32);r=np.full((H,W),.84,np.float32);ao=np.ones((H,W),np.float32);nb=0
    if mode=='blocks':
        j=joints(L,s);lab,nb=nd.label(~j)
        # the picture repeats: what touches over the border is one block
        par=np.arange(nb+1)
        def top(a):
            while par[a]!=a:a=par[a]
            return a
        for a,b in list(zip(lab[0],lab[-1]))+list(zip(lab[:,0],lab[:,-1])):
            if a and b: par[top(a)]=top(b)
        lab=np.array([top(a) for a in range(nb+1)])[lab];q=np.tile(~j,(3,3));d=nd.distance_transform_edt(q)[H:2*H,W:2*W].astype(np.float32)
        R=np.random.default_rng(seed);hb=R.uniform(-1,1,nb+1)[lab];rb=R.uniform(-1,1,nb+1)[lab];yy,xx=np.mgrid[:H,:W].astype(np.float32)
        sl=nd.find_objects(lab);ty=np.zeros_like(h)
        for k,o in enumerate(sl):
            if o is None: continue
            m=lab[o]==k+1;a=R.uniform(-1,1,2);Y,X=np.mgrid[:m.shape[0],:m.shape[1]];ty[o][m]=(a[0]*(X/m.shape[1]-.5)+a[1]*(Y/m.shape[0]-.5))[m]
        wid=(5.5+2.2*rnd(H,W,9*s,seed+1))*s;wid=np.clip(wid,2.2*s,None);e=np.clip(d/wid,0,1);edge=1-(1-e)**2.2;chip=sm(1.05,2.0,rnd(H,W,7*s,seed+2))*np.exp(-(d/(13*s))**2)
        h+=depth*(edge-1)*5*s-chip*depth*3.2*s+hb*1.5*s*depth+ty*2.4*s*depth;r+=rb*.05+(1-edge)*.10;ao*=1-.62*(1-edge)*np.exp(-d/(3*s))-.18*(1-np.clip(d/(16*s),0,1));inner=edge
        h+=relief*(.55*s*rnd(H,W,26*s,seed+3)+.34*s*rnd(H,W,2.6*s,seed+4,7*s)*inner)
    else:
        h+=relief*(1.9*s*rnd(H,W,44*s,seed+3)+.9*s*rnd(H,W,13*s,seed+5,20*s))          # trowel waves
        pit=sm(1.55,2.5,rnd(H,W,2.3*s,seed+6));h-=relief*pit*1.5*s;ao*=1-.35*pit
        w=rnd(H,W,30*s,seed+7);w2=rnd(H,W,9*s,seed+8);c=np.exp(-(np.abs(w+.22*w2)/.018)**1.2)*sm(.2,1.1,rnd(H,W,70*s,seed+9));h-=relief*c*1.5*s;ao*=1-.45*c;r+=c*.08      # fine cracks
    # relief of the picture itself: light grain stands out, stains lie deeper
    h+=relief*(.50*s*band(.7,3)+.95*s*band(2.2,11)+.32*s*rnd(H,W,.8,seed+10));dirt=np.clip(-band(2,30),0,2);ao*=1-.10*dirt;r+=.05*dirt-.05*np.clip(band(1,12),0,2)+.025*np.clip(rnd(H,W,34*s,seed+11),-2,2)
    gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.5;gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.5;n=np.dstack([-gx,gy,np.ones_like(gx)]);n/=np.linalg.norm(n,axis=2,keepdims=True)
    ao*=np.clip(1-np.clip(B(h,4*s)-h,0,4*s)/(4*s)*.35,.5,1);r=np.clip(r,.62,.97);o=f'{out}/{rel}';os.makedirs(os.path.dirname(o),exist_ok=True)
    Image.fromarray(((n*.5+.5)*255+.5).clip(0,255).astype('uint8')).save(o+'_n.jpg',quality=92,subsampling=0);Image.fromarray((np.dstack([r,np.zeros_like(r),np.clip(ao,.25,1)])*255+.5).clip(0,255).astype('uint8')).save(o+'_rmo.jpg',quality=86,subsampling=0)
    print('  %-8s %4d blocks  %dx%d  %s'%(mode,nb,W,H,rel))
if __name__=='__main__':
    for i,a in enumerate(sys.argv[3:]):
        t,m=a.split('=');m=(m.split(':')+['1','1'])[:3] if m.count(':')<2 else m.split(':');make(sys.argv[1],t,sys.argv[2],m[0],float(m[1]),float(m[2]),100+i*20)
