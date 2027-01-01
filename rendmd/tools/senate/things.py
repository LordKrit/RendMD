# models, everything that moves, entities, shaders, scene for the baker.   things.py [nobsp]
from build import *; from people import smd3
import pickle
RM=OUT+'rendmd/'+MAP+'/'; os.makedirs(RM,exist_ok=True); os.makedirs(OUT+'shaders',exist_ok=True)
# ---- models. The body and its lights in one md3; passengers stand in it
def md3(name,mesh): smd3(OUT+'models/senate/%s.md3'%name,[('models/senate/'+m,T_,UV,[P],[N]) for m,(P,N,UV,T_) in mesh.done().items()],name)
md3('pod',pod(2)); md3('camdroid',droid())
LIVEF=dict(stand1=2,stand5=2,gest=2.5,sit4=2.5,sit5=2.5)
# ---- a way with soft starts and stops
def ease(d,v,a):
    """seconds and function t -> length done, for a way of length d at speed v with a seconds to get going"""
    a=min(a,d/v); T_=d/v+a; 
    def f(t):
        t=np.clip(t,0,T_)
        if t<a: return v*(t*t/(2*a))
        if t>T_-a: return d-v*((T_-t)**2/(2*a))
        return v*(t-a/2)
    return T_,f
class Way:
    def __init__(s,p): s.p=np.array(p,float); s.L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(s.p,axis=0),axis=1))]; s.len=s.L[-1]
    def at(s,l): return np.array([np.interp(l,s.L,s.p[:,k]) for k in range(3)])
def spline(pts,n=160):
    from scipy.interpolate import CubicSpline; p=np.array(pts,float); u=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1)**.5)]; c=CubicSpline(u,p,bc_type='clamped' if len(p)>2 else 'natural'); return Way(c(np.linspace(0,u[-1],n)))
cyl=lambda r,a,z:(r*np.cos(np.radians(a)),r*np.sin(np.radians(a)),z)
# ---- pods that only fly (no collision): dock, glide to the podium, hover, turn a little, go home
rides=[]; ROUND=[]
def ride(name,model,keys,round_,ahead,size=1.,seen=12000,noise=None,loop=None):
    o=['ride %s models/senate/%s.md3 %g %g %g %g'%(name,model,size,seen,round_,ahead)]
    if noise: o.append('  noise %s %g %g %g 0 1'%noise)
    for k in keys: o.append('  k %.2f %.1f %.1f %.1f %.1f %.1f %.1f %.3f 1'%tuple(k))
    rides.append('\n'.join(o))
STOPS=[(620,2170),(560,2262),(700,2230),(640,2120),(760,2290),(600,2200),(680,2150)]
def flyers():
    for j,q in enumerate(RIDES):
        a,r,z=AT_[q]; rr,zz=STOPS[j]; side=(-1)**j; hold=[26,34,22,40,30,24,36][j]; sweep=side*[18,0,40,12,55,25,8][j]
        W1=spline([cyl(r,a,z),cyl(r-190,a,z+6),cyl((r+rr)/2,a+sweep*.25,(z+zz)/2+30),cyl(rr,a+sweep,zz)]); W2=Way(W1.p[::-1]); T1,f1=ease(W1.len,[150,170,135,160,145,175,140][j],6.); rest=[34,58,47,72,40,66,52][j]; T0=T1*2+hold+rest; keys=[]
        def pos(t):
            b=min(1,max(0,(t-T1)/4))*min(1,max(0,(T1+hold-t)/4)) if T1<t<T1+hold else 0
            p=W1.at(f1(t)) if t<T1 else W2.at(f1(t-T1-hold)) if t>T1+hold else W1.at(W1.len); p=p+[0,0,5*b*np.sin((t-T1)*.55)]; return p
        ts=sorted({*np.arange(0,T1*2+hold+.01,1.5).round(2),round(T1*2+hold,2),round(T0,2)})
        yaw=lambda p:np.degrees(np.arctan2(p[1],p[0]))+180
        P_=[(t,pos(t) if t<T1*2+hold else pos(0)) for t in ts]; ahead=j*61.%T0; PITCH=[]
        for i,(t,p) in enumerate(P_):
            v=lambda s:np.hypot(*(pos(s+.5)-pos(s-.5))[:2]) if 1<s<T0-1 else 0; acc=(v(t+1)-v(t-1))/2; sgn=1 if t<T1+hold/2 else -1; PITCH.append(float(np.clip(acc*sgn*.07,-2,2)))
        ride('pod%d'%j,'pod',[(t,*p,yaw(p),PITCH[i],0,0) for i,(t,p) in enumerate(P_)],T0,ahead,noise=('sound/senate/pod.mp3',.5,150,900))
        # who sits in it
        rng2=np.random.default_rng(100+j); K_=int(LIVEKIND[j%len(LIVEKIND)]); who=[(K_,'gest' if j%2 else 'stand5',16,0,0)]+[(K_ if rng2.random()<.5 else int(rng2.choice(LIVEKIND)),'sit4' if s<.5 else 'sit5',*[50*WIDE*f(np.radians(ang)) for f in(np.cos,np.sin)],ang+180) for s,ang in zip(rng2.random(2),rng2.choice([128,146,-128,-146],2,replace=False))]
        for n,(kind,pose,x,y,t_) in enumerate(who):
            fr=dict(stand5=7.5,gest=8.4,sit4=3.2,sit5=3.2)[pose]; ks=[]; tt=sorted({*ts,*np.arange(0,T0,1.6).round(2)})
            for t in tt:
                p=pos(t) if t<T1*2+hold else pos(0); w=yaw(p); o=rot(w)@np.array([x,y,FLOOR]); ph=(t/fr)%2; ks.append((t,*(p+o),w+t_,0,0,ph if ph<1 else 2-ph))
            ride('pod%d_%d'%(j,n),'who%d_%s'%(kind,pose),ks,T0,ahead,seen=6000)
# ---- camera droids. They look at whoever stands on top of the podium; the third at the player's pod stop
def droids():
    D_=[('cam1',0.,[(300,-38,2300,7),(215,-10,2322,9),(330,22,2285,8),(520,48,2340,7),(240,30,2310,10),(420,-60,2268,8)],(-20,0,2296)),
        ('cam2',0.,[(520,150,2420,8),(640,95,2330,7),(460,40,2380,9),(700,-30,2450,8),(560,-110,2310,9),(480,-160,2360,7)],(-10,0,2290)),
        ('cam3',0.,[(330,18,2290,9),(700,-14,2310,8),(760,12,2250,9),(380,-24,2330,8)],(560,0,2292)),
        ('cam4',0.,[(380,-30,90,8),(520,70,140,9),(300,150,70,8),(560,230,180,9)],(0,0,60))]
    for name,ah,st,look in D_:
        st=[(r,a,z,w) for r,a,z,w in st]; keys=[]; t=0.; n=len(st); look=np.array(look,float)
        for i in range(n):
            r,a,z,w=st[i]; R_,A_,Z_,_=st[(i+1)%n]; da=(A_-a+180)%360-180; W=spline([cyl(r,a,z),cyl((r+R_)/2+25,a+da/2,(z+Z_)/2+14),cyl(R_,a+da,Z_)],60); T_,f=ease(W.len,58,2.2)
            p0=np.array(cyl(r,a,z))
            for s in np.arange(0,w,1.): keys.append((t+s,p0+[2.2*np.sin(s*.9),2.2*np.sin(s*.7+1),2.6*np.sin(s*1.1+i)]*np.array([min(1,s/2,(w-s)/2)]*3)))
            t+=w
            for s in np.arange(0,T_,.8): keys.append((t+s,W.at(f(s))))
            t+=T_
        keys.append((t,keys[0][1])); out=[]
        for i,(s,p) in enumerate(keys):
            d=look-p; v=(keys[min(i+1,len(keys)-1)][1]-keys[max(i-1,0)][1]); yw=np.degrees(np.arctan2(d[1],d[0])); side=v@[np.sin(np.radians(yw)),-np.cos(np.radians(yw)),0]; out.append((s,*p,yw,-np.degrees(np.arctan2(d[2],np.hypot(*d[:2]))),float(np.clip(side*.12,-9,9)),0))
        ride(name,'camdroid',out,t,0,size=1.25,seen=5000,noise=('sound/senate/cam.mp3',.35,60,420))
flyers(); droids(); open(RM+'rides.cfg','w').write('// Senate: pods that leave their place, and the camera droids. Made by things.py\n'+'\n'.join(rides)+'\n')
# ---- pods one can stand on: func_train, collision as a brush model, picture as model2. Short pieces of even speed, each a whole number of game frames long
ents=[{'classname':'worldspawn','message':'Galactic Senate','ambient':'0'}]; models=[]
def corners(name,legs,DT=.3):
    """legs: [(Way, speed, seconds of starting, wait at its end or 0)] round and round"""
    L=[]
    for W,v,a,wait,*fine in legs:
        # a climb must gain speed in tiny steps (fine): more than about 2 units a second at once and the engine loses the feet of whoever rides
        T_,f=ease(W.len,v,a); dt_=fine[0] if fine else DT; tol=.03 if fine else .35; n=max(2,int(np.ceil(T_/dt_))); ts=np.linspace(0,T_,n+1); pts=[W.at(f(t)) for t in ts]; keep=[0]
        for i in range(1,n):       # even speed on a straight piece needs no corner
            k=keep[-1]; m=(pts[i+1]-pts[k])/(i+1-k); 
            if any(np.linalg.norm(pts[k]+m*(q-k)-pts[q])>tol for q in range(k+1,i+1)) and (not fine or ts[i]<a or ts[i]-ts[keep[-1]]>=.29): keep.append(i)
        for k,e in zip(keep,keep[1:]+[n]): d=np.linalg.norm(pts[e]-pts[k]); ms=round((ts[e]-ts[k])*20)*50; L.append([pts[k],d*1000/(ms-1) if d>.01 else 10.,0])
        if wait: L.append([pts[n]+np.array([0,0,.5]),10.,wait])      # he stands here; the next corner is half a unit lower, so nobody's feet get caught
    for i,(p,v,w) in enumerate(L):
        e={'classname':'path_corner','targetname':'%s_%d'%(name,i),'target':'%s_%d'%(name,(i+1)%len(L)),'origin':'%.2f %.2f %.2f'%tuple(p),'speed':'%.3f'%v}
        if w: e['wait']='%g'%w
        ents.append(e)
    return len(L)
def train(name,q,legs,called):
    a,r,z=AT_[q]; S=Solid(); podsolid(S,np.zeros(3),a+180,rest=False); models.append(S); n=corners(name,legs); o=legs[0][0].p[0]
    e={'classname':'func_train','model':'*%d'%len(models),'model2':'models/senate/pod.md3','modelAngles':'0 %.2f 0'%((a+180)%360),'origin':'%.2f %.2f %.2f'%tuple(o),'target':name+'_0','speed':'100','spawnflags':'4','linear':'1','noise':'sound/senate/pod.wav'}
    if called: e['targetname']=name; e['target']='%s_%d'%(name,n-1); e['spawnflags']='5'     # begins at its waiting stop: a train that has not moved yet is not solid where it stands
    ents.append(e); print(name,n,'corners')
STAY=86400.
a,r,z=AT_[MINE]; A=(r,0,z); Bp=(570,0,2258); C=(0,268,2176); D=(-450,0,16)
arc=lambda R_,a0,a1,z0,z1,n=7:[cyl(R_,a0+(a1-a0)*k/(n-1),z0+(z1-z0)*k/(n-1)) for k in range(n)]
legs=[(spline([A,(r-220,0,z+8),(1500,0,2170),Bp]),190,6.,STAY),
      (spline([Bp,(640,110,2250),(600,330,2222),(390,520,2205),(120,560,2196),(0,470,2180),C]),150,5.,STAY),
      (spline([C,(0,420,2178),(-40,500,2150),(-250,470,1900),(-420,200,1300),(-450,0,700),D]),190,6.,STAY),
      (spline([D,(-450,0,300),(-470,0,1000),(-520,90,1700),*arc(660,150,30,1960,2000,5),(900,60,2000),(1700,0,1960),A]),150,9.,STAY,.1)]
train('my_pod',MINE,legs,True)
for j,q in enumerate(TRAINS):
    a,r,z=AT_[q]; e=[(650,2150),(600,2240)][j]; p,g=np.array([r*np.cos(np.radians(a)),r*np.sin(np.radians(a)),z]),np.array(cyl(e[0],a,e[1])); m=p+(np.array(cyl(r-260,a,z))-p); W=Way([p,m,g]); train('pod_%s'%'ab'[j],q,[(W,[150,130][j],4.5,[20,26][j]),(Way(W.p[::-1]),[150,130][j],4.5,[30,24][j])],False)
trig=[]
for k,(p,w) in enumerate(((A,0),(Bp,0),(C,0),(D,0))):
    S=Solid(); x,y,zz=p; S.hull([(x+u,y+v,zz+h) for u in(-58,58) for v in(-58,58) for h in(21,92)]); models.append(S); ents.append({'classname':'trigger_multiple','model':'*%d'%len(models),'spawnflags':'5','target':'my_pod','wait':'3'})
ents+=[{'classname':'info_player_start','origin':'%d 0 %d'%(r_:=AT_[MINE][1]-4,AT_[MINE][2]+FLOOR+26+96),'angle':'180'}]
for x,y,z_,q in((0,0,2400,500),(330,0,2280,700),(-330,0,2280,700),(450,0,90,900),(-450,0,90,900),(0,450,90,900),(0,-450,90,900),(1400,0,1900,3000),(-1400,0,1900,3000)): ents.append({'classname':'misc_cubemap','origin':'%d %d %d'%(x,y,z_),'radius':str(q)})
# ---- live ones in the pods close by
def actors(act):
    o=['// Senate: people in the pods near the floor and near the arrival. Made by things.py']; used=sorted({(k,p) for k,p,_,_ in act})
    for k,p in used: o.append('model w%d_%s models/senate/who%d_%s.md3 %g 1 5200'%(k,p,k,p,LIVEF[p]))
    for k,p,at,y in act: o.append('actor w%d_%s %.1f %.1f %.1f %.1f %.2f %.3f'%(k,p,*at,y%360,rng.random(),rng.uniform(.96,1.04)))
    open(RM+'actors.cfg','w').write('\n'.join(o)+'\n'); print('people who move',len(act))
# ---- shaders
GLOW=['pod','strip','lamp','lamp_yellow','lamp_orange','dot_blue','window','gold','screen','console','housing']
def shaders():
    o=['// Galactic Senate, for RendMD']; two=('crowd',)
    for m in ('pod','wall','housing','door','floor','carpet','column','dome','relief','emblem','trim','inlay','panel','leather','roof','crowd',*[g for g in GLOW if g not in('pod','housing')]):
        for pre,gen in(('textures/senate/','exactVertex'),('models/senate/','lightingDiffuse')):
            if pre[0]=='m' and m in('wall','housing','door','floor','carpet','column','dome','relief','emblem','trim','inlay','panel','leather','roof','window','gold','screen','lamp_yellow','lamp_orange','dot_blue'): continue
            if pre[0]=='m' and m=='crowd': continue
            o.append('%s%s\n{\n%s\t{\n\t\tmap textures/senate/%s\n\t\trgbGen %s\n\t}%s\n}'%(pre,m,'\tcull twosided\n' if m in two else '',m,gen,'\n\t{\n\t\tmap textures/senate/%s_glow\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen identity\n\t}'%m if m in GLOW else ''))
    o.append('textures/senate/sun\n{\n\tsurfaceparm nomarks\n\t{\n\t\tmap $whiteimage\n\t\trgbGen const ( 0.55 0.72 1 )\n\t\tglow\n\t}\n}')
    for pre in('textures/senate/','models/senate/'): 
        gen='exactVertex' if pre[0]=='t' else 'lightingDiffuse'; o.append('%schrome\n{\n\t{\n\t\tmap textures/senate/chrome\n\t\trgbGen %s\n\t}\n}'%(pre,gen))
    for n in('gold_metal','dark','lens'): o.append('models/senate/%s\n{\n\t{\n\t\tmap textures/senate/%s\n\t\trgbGen lightingDiffuse\n\t}\n}'%(n,n))
    for n,c in(('lamp_red','1 0.12 0.08'),('lamp_blue','0.35 0.6 1')): o.append('models/senate/%s\n{\n\t{\n\t\tmap $whiteimage\n\t\trgbGen const ( %s )\n\t\tglow\n\t}\n}'%(n,c))
    open(OUT+'shaders/senate_ep1.shader','w').write('\n'.join(o)+'\n')
    from tex import save
    f=lambda c,n=64:np.ones((n,n,3))*np.array(c,float); R_=np.random.default_rng(3); nz=R_.normal(0,1,(64,64))
    save('chrome',f([168,170,176.]),nz*.01,.22,1.,px=.4); save('gold_metal',f([196,158,66.]),nz*.02,.30,1.,px=.4); save('dark',f([20,20,22.]),nz*.02,.4,0.,px=.4)
    yy,xx=(np.mgrid[0:128,0:128]-63.5)/64; q=np.hypot(xx,yy); c=np.zeros((128,128,3))+[8,9,14]; c[(q>.52)&(q<.6)]=[60,44,90]; c+=np.exp(-((xx+.3)**2+(yy+.35)**2)*60)[...,None]*np.array([150,170,210]); save('lens',c,np.zeros((128,128)),.08,0.,px=.4)
# ---- scene for the baker
E_=dict(pod=1.5,strip=4.2,lamp=5.,lamp_yellow=5.,lamp_orange=3.,dot_blue=2.5,window=2.6,gold=3.4,screen=1.1,console=1.6,housing=.8); SUN=np.array([.64,.79,1.])*40.
LK=json.load(open('light.json')) if os.path.exists('light.json') else {}; E_.update(LK.get('E',{})); SUN=SUN*LK.get('sun',1.); FLOORL=2.6
def scene(surf,path):
    names=sorted({s[0] for s in surf}); lin=lambda im:(np.asarray(im.convert('RGB'),np.float32)/255)**2.2; f=open(path,'wb'); mats=b''; gl=[]
    for n in names:
        p=OUT+T+n+'.jpg'; a=lin(Image.open(p)).mean((0,1)) if os.path.exists(p) else np.array([.5,.5,.5]); g=-1
        if n=='crowd': a=np.array([.11,.08,.07])
        if n in GLOW: g=len(gl); gl.append((lin(Image.open(OUT+T+n+'_glow.jpg').resize((128,128),Image.BOX))*E_[n]).astype('<f4').tobytes())
        mats+=struct.pack('<3f4i3ff',*a,g,0,0,int(n=='crowd'),*(SUN if n=='sun' else (0,0,0)),-1e9)
    nt=sum(len(s[4]) for s in surf); nv=sum(len(s[1]) for s in surf); f.write(struct.pack('<6i',0x31444D52,len(names),len(gl),nt,nv,0)+mats+b''.join(gl)); ti=[]; vr=[]
    for i,(m,P,N,UV,T_) in enumerate(surf):
        q=np.concatenate([P,UV,np.zeros((len(P),2)),N],1).astype('<f4'); f.write(q[T_].tobytes()); ti.append(np.tile(np.array([names.index(m),i,-1,0],'<i4'),(len(T_),1))); vr.append(np.concatenate([P,N],1).astype('<f4'))
    f.write(cat(ti).astype('<i4').tobytes()+np.arange(nv,dtype='<i4').tobytes()+cat(vr).astype('<f4').tobytes()); f.write(struct.pack('<i13f',1,-9999,-9999,-999,9999,9999,9999,1,1,1,0,0,0,400)); f.write(struct.pack('<4f',1.,0,0,0)+struct.pack('<7f',0,0,1,0,0,0,0))
    AL=list(LK.get('area',[])); 
    for k in range(18): a=np.radians(k*20+10); c,q=np.cos(a),np.sin(a); AL.append(((RA+14)*c,(RA+14)*q,68,.985*c,.985*q,.17,64.,*(np.array([1,.68,.36])*620)))     # the fans of light on the red wall
    for k in range(8): a=np.radians(k*45); AL.append((450*np.cos(a),450*np.sin(a),1000,0,0,-1,150.**2,*(np.array([.86,.94,1.1])*FLOORL)))     # the floor is a place to fight: soft light from above
    f.write(struct.pack('<i',len(AL))); [f.write(struct.pack('<10f',*x)) for x in AL]
    lo=np.array([-3800,-3800,-40.]); st=np.array([128.,128,128]); f.write(struct.pack('<6f3i',*lo,*st,60,60,34))
    XV=[((-330,-330,2060),(36,36,36),(19,19,10)),((-980,-980,8),(70,70,60),(29,29,6)),((300,-330,2180),(60,60,50),(9,12,5)),((2340,-250,2030),(50,50,40),(9,11,6))]; f.write(struct.pack('<i',0)); f.close()
    open(os.path.dirname(path)+'/sites.txt','w').write('1\n0 0 1500 12000\n%d\n'%len(XV)+''.join('%g %g %g %g %g %g %d %d %d\n'%(*a,*b,*c) for a,b,c in XV)); print('scene',nt,'triangles',nv,'corners')
def lamps(path):
    """the lamps people are lit by in GI mode. Known from the building, so not gathered from two million triangles"""
    G=lambda n:(np.asarray(Image.open(OUT+T+n+'_glow.jpg').convert('RGB'),float)/255)**2.2; o=[]; L=lambda p,n,s,c,h='':o.append('lamp %.1f %.1f %.1f %.3f %.3f %.3f %.1f %.4g %.4g %.4g%s'%(*p,*n,s,*c,h))
    m={n:G(n).mean((0,1))*E_[n] for n in('strip','window','gold','lamp_yellow','screen')}
    _,Z_=roof(); L((0,0,Z_-8),(0,0,-1),np.sqrt(np.pi)*300,SUN)
    for k in range(4):
        for z in(200,500,900,1350,1700): a=np.radians(k*90); L((79*np.cos(a),79*np.sin(a),z),(np.cos(a),np.sin(a),0),np.sqrt(26*300),m['window'])
    for k in range(6): a=np.radians(k*60); L((70*np.cos(a),70*np.sin(a),1951),(np.cos(a),np.sin(a),0),np.sqrt(70*22),m['strip'])
    for c in(48,132,228,312):
        for d in(-18,0,18): a=np.radians(c+d); L((666*np.cos(a),666*np.sin(a),19),(-np.cos(a),-np.sin(a),0),np.sqrt(210*14),m['gold'])
    for c in(56,124,236,304): a=np.radians(c); L((188*np.cos(a),188*np.sin(a),2148),(-.5*np.cos(a),-.5*np.sin(a),.866),np.sqrt(120*50),m['screen'])
    for k in range(8): a=np.radians(k*45); L((450*np.cos(a),450*np.sin(a),1000),(0,0,-1),150.,np.array([.86,.94,1.1])*FLOORL,' 1')
    for k in range(18): a=np.radians(k*20+10); L(((RA+15)*np.cos(a),(RA+15)*np.sin(a),60),(.2*np.cos(a),.2*np.sin(a),.96),11.5,m['lamp_yellow']*1.)
    for i,k,a,r,z in PL:
        if i<4 or 13<=i<=22: t=np.radians(a); n=np.array([-np.cos(t),-np.sin(t),-.12]); n/=np.linalg.norm(n); L((r*np.cos(t)+n[0]*116,r*np.sin(t)+n[1]*116,z+9),n,np.sqrt(215*9),m['strip'])
    open(path,'w').write('// Senate: lamps for the GI mode, made by things.py\n'+'\n'.join(o)+'\n'); print(len(o),'lamps')
if __name__=='__main__':
    lamps('/tmp/sen/cfg/lamps.cfg')
    if 'lamps' in sys.argv: sys.exit()
    shaders(); surf,act=surfaces(); actors(act); S=solids(); write(OUT+'maps/%s.bsp'%MAP,surf,S,models,ents); scene(surf,'/tmp/sen/scene.bin'); pickle.dump(surf,open('/tmp/sen/surf.pkl','wb')); print('entities',len(ents))
