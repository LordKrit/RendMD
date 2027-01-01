"""the lamps of a map for the film mode (rmd_film): rendmd/<map>/lamps.cfg, from the scene.bin its light was baked with (prep.py)
usage: lamps.py scene.bin lamps.cfg [at most, 900] [profile.json]
"windows" in the profile: [x,y,z, nx,ny,nz, size, (r,g,b)], an opening the sky shines through. The baker sees the sky by itself, people
need it as a lamp: a soft bright side towards the opening
Lamps of the profile stay as they are. Glowing surfaces are gathered: what hangs together and faces the same way is one lamp.
lamp x y z  nx ny nz  size  r g b  [1] : a square of that edge length, brightness as in the baker, it shines along n. 1: there is no lamp to
see at this place (it comes from the profile), so the air in front of it does not glow
sun yaw pitch  r g b  soft"""
import struct,sys,math,json
import numpy as np
b=open(sys.argv[1],'rb').read(); most=int(sys.argv[3]) if len(sys.argv)>3 else 900; at=0
def rd(f):
    global at
    v=struct.unpack_from('<'+f,b,at); at+=struct.calcsize('<'+f); return v
def arr(n,t,w):
    global at
    a=np.frombuffer(b,t,n*w,at).reshape(n,w); at+=a.nbytes; return a
_,nm,ng,nt,nv,pages=rd('6i'); M=[rd('3f4i3ff') for _ in range(nm)]; G=[arr(128*128,'<f4',3).mean(0) for _ in range(ng)]; T=arr(nt,'<f4',30).reshape(nt,3,10); I=arr(nt,'<i4',4); arr(nv,'<i4',1); arr(nv,'<f4',6)
Z=[rd('13f') for _ in range(rd('i')[0])]; lampR,*sky=rd('4f'); sun=rd('7f'); A=[rd('10f') for _ in range(rd('i')[0])]
out=[]      # flux, place, normal, area, light
UP=[a['grid_min'][2] for a in json.load(open(sys.argv[4])).get('area_lights',[]) if a.get('up')] if len(sys.argv)>4 else []     # light thrown back by the floor: nobody is lit by it from below
for x,y,z,nx,ny,nz,area,r,g,b_ in A:
  if not(nz>.99 and any(abs(z-u)<.1 for u in UP)): out.append((np.array([x,y,z]),np.array([nx,ny,nz]),area,np.array([r,g,b_]),1))
W=json.load(open(sys.argv[4])).get('windows',[]) if len(sys.argv)>4 else []
for w in W: q=np.array(w[3:6],float); out.append((np.array(w[:3],float),q/np.linalg.norm(q),w[6]**2,np.array(w[7:10] if len(w)>9 else sky,float),1))
p=T[:,:,:3]; c=p.mean(1); cr=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]); ar=np.linalg.norm(cr,axis=1)/2; n=cr/np.maximum(ar*2,1e-9)[:,None]; L=np.zeros((nt,3))
for i,m in enumerate(M):
    k=I[:,0]==i
    if not k.any() or m[4] or m[5]: continue      # painted over, or sky
    e=np.array(m[7:10])
    if m[3]>=0:
        g=G[m[3]]*lampR
        for t in np.flatnonzero(k):
            z=next((z for z in Z if all(z[j]<=c[t,j]<=z[3+j] for j in range(3))),Z[-1]); L[t]=g*np.array(z[6:9])
    L[k]+=e*(c[k,2]>m[10])[:,None]
hot=np.flatnonzero((L.max(1)>.01)&(ar>.05)); cell=80.; box={}
for t in hot:
    q=n[t]; ax=int(np.argmax(abs(q))); key=(*np.floor(c[t]/cell).astype(int).tolist(),ax,bool(q[ax]>0)); box.setdefault(key,[]).append(t)
for t in box.values():
    t=np.array(t); a=ar[t]; s=a.sum(); w=a*L[t].sum(1); f=(L[t]*a[:,None]).sum(0); q=(n[t]*w[:,None]).sum(0); q/=max(np.linalg.norm(q),1e-6); pl=(c[t]*w[:,None]).sum(0)/w.sum(); out.append((pl+q*1.5,q,s,f/s,0))
# small ones next to each other are one
out.sort(key=lambda o:-o[2]*o[3].max()); done=[]
for o in out:
    for d in done:
        if d[4]==o[4] and np.dot(d[1],o[1])>.85 and np.linalg.norm(d[0]-o[0])<max(24,min(90,.6*math.sqrt(d[2]))) and o[2]*o[3].max()<d[2]*d[3].max()*.7:
            s=d[2]+o[2]; f=d[3]*d[2]+o[3]*o[2]; d[2]=s; d[3]=f/s; break
    else: done.append(list(o))
done=[d for d in done if d[2]*d[3].max()>8][:most]
with open(sys.argv[2],'w') as f:
    f.write('// lamps of the map for the film mode, made by lamps.py\n')
    if max(sun[3:6])>.004: f.write('sun %.2f %.2f %.4g %.4g %.4g %.2f\n'%(math.degrees(math.atan2(sun[1],sun[0])),math.degrees(math.asin(max(-1,min(1,sun[2])))),*sun[3:6],math.degrees(sun[6])))
    for q,k,s,l,h in done: f.write('lamp %.1f %.1f %.1f %.3f %.3f %.3f %.1f %.4g %.4g %.4g%s\n'%(*q,*k,math.sqrt(s),*l,' 1' if h else ''))
print('%d lamps, %d of them from glowing surfaces, sun %s'%(len(done),len(box),'yes' if max(sun[3:6])>.004 else 'no'))
