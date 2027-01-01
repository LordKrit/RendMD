# the hall: where everything stands, and what is not a pod
from geo import *
K=24.                       # units per unit of the Blender file, for the shape of the hall
BZ=np.array([10,16,22,28,34,42,49,57,66,75,83,92,102,111,120,131.]); BR=np.array([40.6,45.9,51.3,56.9,62.8,68.8,75,82,88.4,96,104.5,112.4,121.5,129.4,138.8,148.5])
ROWS=28; N_=sum([[n]*4 for n in(20,26,34,40,44,46,46)],[])      # 1024 pods
t_=np.linspace(0,1,ROWS); ZR=250+t_*(131*K-250)*.98; RR=np.interp(ZR/K,BZ,BR)*K
def places():
    o=[]
    for i in range(ROWS):
        for k in range(N_[i]): o.append((i,k,(k+(.5 if i%2 else 0.))*360/N_[i],RR[i],ZR[i]))
    return o
def put_at(a,r,z): t=np.radians(a); return rot(a+180),(r*np.cos(t),r*np.sin(t),z)     # pods look to the middle
RW=lambda z:np.interp(z,ZR,RR)+136                  # the wall behind the pods
WARM=[1.,.70,.38]
def tiers():
    s=Mesh(); 
    for i in range(ROWS):
        z0=ZR[i]-ZR.__getitem__(1)*0+ -8; z1=(ZR[i+1] if i+1<ROWS else ZR[i]+110)-8; r0=RW(ZR[i]); r1=RW(ZR[i+1]) if i+1<ROWS else r0+125
        n=3; seg=int(round(2*np.pi*r0/60)); seg+=seg%2
        for k in range(n):        # a ledge: lying part, rounded lip, dark riser set back
            a,b=k/n,(k+1)/n; ra,rb=r0+(r1-r0)*a,r0+(r1-r0)*b; za,zb=z0+(z1-z0)*a,z0+(z1-z0)*b; h=zb-za
            pr=[(ra+13,za),(ra+12,zb-10),(ra+2,zb-10),(ra,zb-7),(ra,zb-3),(ra+3,zb),(rb+13,zb)]
            # seen from the middle: inside of a turned surface
            vv=np.array([.95,.55,.49,.47,.44,.40,.05]); 
            s.lathe('wall',pr,0,360,seg,lambda w,j,L:(w/360*round(2*np.pi*r0/256),np.full_like(w,vv[j]+.25*k)),hard=(1,2,5),flip=True)
    return s
RA=800.                     # radius of the floor
def floor():
    s=Mesh(); 
    def ring(mat,pr,a0=0,a1=360,seg=180,u=256.,v=256.,up=True,hard=()): s.lathe(mat,pr,a0,a1,seg,lambda w,j,L:(np.radians(w)*pr[0][0]/u,L/v),hard=hard,flip=not up)
    import math
    def flat(mat,r0,r1,z,n,seg=180,sc=512.,a0=0,a1=360):
        t=np.radians(np.linspace(a0,a1,seg+1)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,z)],1) for r in np.linspace(r1,r0,n+1)]); s.sheet(mat,P,P[...,:2]/sc,flip=False)
    flat('floor',90,190,10,4); ring('column',[(190,10),(194,8),(194,0)],hard=(1,),up=False)
    flat('floor',194,600,0,16); 
    # panels of red cloth between two rings, like spokes
    for k in range(20):
        a=k*18.; 
        if k%5 in(0,): continue
        t=np.radians(np.linspace(a+3,a+15,9)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,1.6)],1) for r in np.linspace(560,330,8)]); s.sheet('carpet',P,np.stack([(P[...,0]*np.cos(t.mean())+P[...,1]*np.sin(t.mean())),(-P[...,0]*np.sin(t.mean())+P[...,1]*np.cos(t.mean()))],2)/128)
        for r0,r1 in((556,566),(324,334)): P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,2.2)],1) for r in(r1,r0)]); s.sheet('column',P,P[...,:2]/128)
    ring('column',[(600,0),(600,5),(604,8)],hard=(1,),up=False); flat('floor',604,RA,8,8,sc=400.)
    # blue dots round the floor
    for r,n,off in((612,72,0),(206,28,0),(590,0,0),(300,0,0)):
        for k in range(n): a=np.radians((k+.5)*360/n); c,q=np.cos(a),np.sin(a); z=8.7 if r>604 else .7; h=2.4; s.poly('dot_blue',[(r*c-h,r*q-h,z),(r*c+h,r*q-h,z),(r*c+h,r*q+h,z),(r*c-h,r*q+h,z)],[(0,0),(1,0),(1,1),(0,1)])
    # golden arcs: a low bench of light on four sides; round pads left and right
    for c in(48,132,228,312):
        t0,t1=c-27,c+27; pr=[(668,8),(668,26),(671,29),(690,29),(694,26),(694,8)]
        s.lathe('column',pr,t0,t1,40,lambda w,j,L:(w*.3,L/90),hard=(1,2,3,4),flip=False) if False else None
        t=np.radians(np.linspace(t0,t1,41)); 
        for mat,(r0,z0),(r1,z1),fl in(('gold',(668,12),(668,26),True),('column',(668,8),(668,12),True),('column',(668,26),(671,30),True),('column',(671,30),(692,30),True),('column',(692,30),(694,8),True)):
            P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,z)],1) for r,z in((r0,z0),(r1,z1))]); UV=np.stack([np.stack([np.linspace(0,7,41),np.full(41,v)],1) for v in((1.,0.) if mat=='gold' else(.2,.5))]); s.sheet(mat,P,UV,flip=True)
        for q,sg in((t[0],1),(t[-1],-1)):
            p=[(r*np.cos(q),r*np.sin(q),z) for r,z in((668,8),(668,26),(671,30),(692,30),(694,8))]; s.poly('column',p if sg<0 else p[::-1])
    for a in(0,90,180,270):
        o=(706*np.cos(np.radians(a)),706*np.sin(np.radians(a)),8)
        if a in(90,270): s.lathe('column',[(58,0),(58,6),(54,9),(44,9),(42,7),(24,7),(22,9),(0,9)],0,360,40,lambda w,j,L:(w/120,L/90),hard=(1,2,3,4,5,6),o=o)
        if a==180:             # screens in the wall, three of them on a stand
            for k in(-1,0,1):
                b=rot(180+k*9); p=lambda x,y,z:tuple(b@np.array([x,y,z],float)); s.poly('screen',[p(722,46,62),p(722,-46,62),p(742,-46,122),p(742,46,122)][::1],[(0,1),(1,1),(1,0),(0,0)]); s.poly('screen',[p(716,24,22),p(716,-24,22),p(719,-24,48),p(719,24,48)],[(0,1),(.5,1),(.5,0),(0,0)])
                for y0,y1,z0,z1,x0,x1 in((-52,52,56,128,743,752),(-30,30,8,54,720,730)):
                    q=Mesh(); q.box('column',(x0,y0,z0),(x1,y1,z1)); s.put(q,b)
                q=Mesh(); q.box('column',(714,-52,8),(760,52,18)); s.put(q,b)
    # wall of the floor: step, slanting cloth wall with lamps from below, lip under the first pods
    z2,r2=ZR[0]-118,RW(ZR[0]-60)-70
    ring('column',[(RA,8),(RA,44),(RA+6,50),(RA+26,50)],up=False,hard=(1,2)); 
    sg=216; t=np.radians(np.linspace(0,360,sg+1)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,z)],1) for r,z in zip(np.linspace(RA+26,r2,7),np.linspace(50,z2,7))]); UV=np.stack([np.stack([np.linspace(0,26,sg+1),np.full(sg+1,1-v)],1) for v in np.linspace(0,1,7)]); s.sheet('carpet',P,UV*[1,1],flip=True)
    ring('column',[(r2,z2),(r2-6,z2+3),(r2-6,z2+14),(r2,z2+18),(RW(ZR[0])+10,z2+18)],up=False,hard=(1,2,3))
    ring('wall',[(RW(ZR[0])+10,z2+18),(RW(ZR[0])+10,ZR[0]-8)],up=False)
    for k in range(18):       # round lamps at the foot of the slanting wall
        a=k*20+10; b=rot(a); o=b@np.array([RA+15,0,50]); s.lathe('column',[(6,0),(8,9),(6.5,9)],0,360,12,lambda w,j,L:(w/120,L/90),hard=(1,),o=o); s.lathe('lamp_yellow',[(6.5,8),(0,8.5)],0,360,12,lambda w,j,L:(w*0+.5,w*0+.5),o=o)
    return s
DECK=2110.
# ---- the egg on top: two shells, a slot between them one stands in, open to both sides
EZ=np.array([2178,2180,2186,2196,2208,2222,2238,2254,2270,2286,2300,2312,2321,2328,2332.5,2334.]); ER=np.array([44,58,80,96,106,111,112.5,110,104,95,83,69,54,38,20,0.]); XF,XB=30.,-36.
def egg(z):
    from scipy.interpolate import PchipInterpolator as Pi; return float(Pi(EZ,ER)(z))
STEPS=[(0,25,2291.),(25,56,2276.),(56,80,2252.),(80,112,2226.)]       # |y| from, to, height
def shell(s,mat,x0,sg,rows,cols):
    """one half: what lies beyond the plane x = x0. u of the picture = angle from the front"""
    zt=EZ[-1]; 
    from scipy.optimize import brentq
    zmax=brentq(lambda z:egg(z)-abs(x0)-.02,2260,2333.9); zs=np.r_[np.linspace(2178.5,2200,5),zmax-(zmax-2208)*(1-np.linspace(0,1,rows))**1.9]; P=[];UV=[]
    for z in zs:
        r=egg(z); c=np.arccos(np.clip(abs(x0)/r,-1,1)) if r>abs(x0) else 0; w=np.linspace(-c,c,cols); q=(np.pi if sg<0 else 0)+w; P.append(np.stack([r*np.cos(q),r*np.sin(q),np.full(cols,z)],1)); UV.append(np.stack([np.abs(w)/np.pi,np.full(cols,1-(z-2178)/157)],1))
    P,UV=np.array(P),np.array(UV); 
    # narrow bottom: the circle there is smaller than the slot, so close it by the neck below
    s.sheet(mat,P,UV); return P
def podium():
    s=Mesh(); uvc=lambda w,j,L:(w/360*3,1-L/170); R0=80.; ZW=1700.
    # foot, thick shaft with four bands of windows, round shoulder, ring of light, slim neck, cone, band of light under the saucer
    s.lathe('column',[(100,10),(100,22),(94,28),(84,30)],0,360,48,uvc,hard=(1,2))
    zs=np.linspace(30,ZW+50,21); cut=np.degrees(13/R0)
    for k in range(4):
        m=k*90; s.lathe('column',[(R0,z) for z in zs],m+cut,m+90-cut,12,lambda w,j,L:(w/90,1-L/170))
        t=np.radians([m-cut,m+cut]); zz=np.linspace(110,ZW,17); r=R0-5
        P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full(2,z)],1) for z in zz]); UV=np.stack([np.array([[0,-i*1.],[1,-i*1.]]) for i in range(17)]); s.sheet('window',P,UV)
        for za,zb in((30,110),(ZW,ZW+50)): P=np.stack([np.stack([R0*np.cos(t),R0*np.sin(t),np.full(2,z)],1) for z in(za,zb)]); s.sheet('column',P,np.array([[[0,.4],[.1,.4]],[[0,0],[.1,0]]]))
        for q,sg in((t[0],1),(t[1],-1)): P=np.stack([np.stack([np.array([R0,R0-5.])*np.cos(q),np.array([R0,R0-5.])*np.sin(q),np.full(2,z)],1) for z in zz]); s.sheet('column',P,np.full((17,2,2),.3),flip=sg<0)
        for z,up in((110,1),(ZW,-1)): p=[(R0*np.cos(t[0]),R0*np.sin(t[0]),z),(R0*np.cos(t[1]),R0*np.sin(t[1]),z),(r*np.cos(t[1]),r*np.sin(t[1]),z),(r*np.cos(t[0]),r*np.sin(t[0]),z)]; s.poly('column',p if up>0 else p[::-1])
    for k in range(4):
        for q in(-1,1):
            m=np.radians(k*90+q*(cut+1.6)); e=np.array([np.cos(m),np.sin(m),0]); u=np.array([-np.sin(m),np.cos(m),0]); 
            sec=[e*79+u*-1.6,e*82+u*-1.2,e*82+u*1.2,e*79+u*1.6]; G=np.stack([np.stack([p+[0,0,z] for z in(104,ZW+6)]) for p in sec]); s.sheet('column',G,np.stack([np.array([[v,0],[v,9.]]) for v in(0,.02,.04,.06)]),hard=(1,2),flip=True)
        for z0,z1 in((98,106),(ZW+4,ZW+12)): s.lathe('column',[(79,z0),(82,z0+1.5),(82,z1-1.5),(79,z1)],k*90-cut-3,k*90+cut+3,6,uvc,hard=(1,2))
    for z in(420,820,1220): 
        for k in range(4): s.lathe('column',[(79.5,z-5),(81.4,z-4),(81.4,z+4),(79.5,z+5)],k*90+cut+4,(k+1)*90-cut-4,12,uvc,hard=(1,2))
    for k in range(12):       # ribs of the neck
        m=np.radians(k*30+15); e=np.array([np.cos(m),np.sin(m),0]); u=np.array([-np.sin(m),np.cos(m),0]); G=np.stack([np.stack([e*(r_+d)+u*y+[0,0,z] for r_,z in((51,1806),(51,1888),(54,1913),(60,1935))]) for d,y in((-1,-2.4),(2.2,-1.7),(2.2,1.7),(-1,2.4))]); s.sheet('column',G,np.stack([np.array([[v,0],[v,.5],[v,.65],[v,.8]]) for v in(0,.03,.06,.09)]),hard=(1,2),flip=True)
    for k in range(24):       # small lamps under the rim of the saucer
        m=k*15+7.5; b=rot(m); c_=np.array([203,0,2068.]); n_=np.array([.47,0,-.88]); x_=np.array([.88,0,.47]); y_=np.array([0,1.,0]); 
        for mat,r_,d_ in(('column',4.6,1.1),('lamp',3.2,1.5)): ww=np.linspace(0,2*np.pi,13)[:-1]; p=[b@(c_+n_*d_+(x_*np.cos(t_)+y_*np.sin(t_))*r_) for t_ in ww]; nn=np.cross(p[1]-p[0],p[2]-p[0]); p=p if nn@(b@n_)>0 else p[::-1]; s.poly(mat,p,[(.5+.4*np.cos(t_),.5+.4*np.sin(t_)) for t_ in ww])
    for k in range(32):       # dots of blue along the ring of the deck
        m=np.radians(k*11.25); c_=np.array([118*np.cos(m),118*np.sin(m),DECK+1.7]); s.poly('dot_blue',[c_+[-1.1,-1.1,0],c_+[1.1,-1.1,0],c_+[1.1,1.1,0],c_+[-1.1,1.1,0]],[(0,0),(1,0),(1,1),(0,1)])
    s.lathe('column',[(80,1750),(78.5,1762),(74,1773),(67,1781),(58,1785),(54,1786)],0,360,64,uvc); s.lathe('strip',[(55,1786),(55,1796)],0,360,48,lambda w,j,L:(w/30,w*0+[.25,.75][j]))
    s.lathe('column',[(55,1796),(53,1799),(51,1804),(51,1890),(54,1915),(61,1938),(72,1958),(76,1963)],0,360,64,uvc,hard=(2,)); s.lathe('strip',[(74,1963),(74,1984)],0,360,64,lambda w,j,L:(w/30,w*0+[.25,.75][j]))
    s.lathe('dome',[(74,1984),(86,1988),(96,2004),(112,2022),(140,2040),(180,2058),(214,2076),(230,2092),(233,2101),(229,2107),(222,DECK)],0,360,96,lambda w,j,L:(.55+.4*((w/30)%1),.9-L/900),hard=(1,8,9))
    # deck, two rings let into it
    t=np.radians(np.linspace(0,360,97)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,DECK)],1) for r in(222,198,170,140,110,80,46)]); s.sheet('floor',P,P[...,:2]/256)
    s.lathe('column',[(122,DECK),(122,DECK+1.4),(114,DECK+1.4),(114,DECK)],0,360,72,uvc,hard=(1,2))
    # consoles: slanting screens towards the middle, a sloped slab outside, edges broken
    for c in(0,180):
        for a0,a1 in((c+20,c+82),(c+98,c+160)):
            n=18; t=np.radians(np.linspace(a0,a1,n+1)); rim=lambda r,z:np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,z)],1); u=np.linspace(0,1,n+1)
            sec=[(228,2105),(246,2122),(245,2130),(224,2156),(219,2158),(213,2158)]
            s.lathe('dome',sec,a0,a1,n,lambda q,j,L:(.55+.4*((q-a0)/(a1-a0)),.95-L/300),hard=(1,2,3))
            P=np.stack([rim(213,2158),rim(210,2155)]); s.sheet('column',P,np.stack([np.stack([u,u*0+v],1) for v in(.1,.13)]))
            P=np.stack([rim(210,2155),rim(168,2133)]); s.sheet('screen',P,np.stack([np.stack([u*1.25,u*0+v],1) for v in(0,1)]))
            P=np.stack([rim(168,2133),rim(163,2131),rim(163,2124),rim(170,2119),rim(171,DECK)]); s.sheet('dome',P,np.stack([np.stack([.55+.4*u,u*0+v],1) for v in(.5,.52,.56,.6,.68)]),hard=(1,2,3))
            for a,sg in((a0,1),(a1,-1)):
                q=np.radians(a); pr=[(171,DECK),(228,2105),(246,2122),(245,2130),(224,2156),(213,2158),(210,2155),(168,2133),(163,2131),(163,2124),(170,2119)]; p=[(200*np.cos(q),200*np.sin(q),2128)]+[(r*np.cos(q),r*np.sin(q),z) for r,z in pr]; m=len(pr); nn=np.cross([np.cos(q),np.sin(q),0],[0,0,1])*sg; s.add('dome',p,np.repeat(nn[None],m+1,0),[(.3+.001*i,.45) for i in range(m+1)],[(0,i+1,(i+1)%m+1)[::sg] for i in range(m)])
            # dividers between the screens
            for k in range(1,4):
                q=np.radians(a0+(a1-a0)*k/4); e=np.array([-np.sin(q),np.cos(q),0])*1.3; A_=np.array([210*np.cos(q),210*np.sin(q),2156.2]); B_=np.array([168*np.cos(q),168*np.sin(q),2134.2]); s.poly('column',[A_+e,A_-e,B_-e,B_+e],[(.2,.2)]*4)
    for q in(-1,1):       # beaks left and right, a hull of plates with a ridge
        T_=[(-58,214,2124),(-30,292,2150),(0,316,2158),(30,292,2150),(58,214,2124)]; R_=[(0,214,2138),(0,262,2153),(0,316,2158)]; U_=[(-52,218,2100),(-26,290,2142),(0,316,2158),(26,290,2142),(52,218,2100)]
        o=np.array([0,q*252,2128.]); f=lambda l:[(x,q*y,z) for x,y,z in l]
        for p in(f([T_[0],T_[1],R_[1],R_[0]]),f([T_[1],T_[2],R_[1]]),f([T_[3],T_[4],R_[0],R_[1]]),f([T_[2],T_[3],R_[1]]),f([T_[0],U_[0],U_[1],T_[1]]),f([T_[1],U_[1],U_[2]]),f([T_[4],T_[3],U_[3],U_[4]]),f([T_[3],U_[2],U_[3]]),f([U_[0],U_[4],U_[3],U_[1]]),f([U_[1],U_[3],U_[2]])):
            p=np.array(p,float); n=np.cross(p[1]-p[0],p[2]-p[0]); p=p if n@(p.mean(0)-o)>0 else p[::-1]; s.poly('dome',p,[(.62,.50),(.70,.50),(.70,.55),(.62,.55)][:len(p)])
    # neck of the egg with a ring of light that shines up its belly; the egg itself is the kit's
    s.lathe('column',[(50,DECK),(50,DECK+6),(46,DECK+9),(44,DECK+12),(44,2161)],0,360,48,uvc,hard=(1,3)); s.lathe('strip',[(45,2160),(45,2167)],0,360,48,lambda w,j,L:(w/30,w*0+[.25,.75][j])); s.lathe('dome',[(44,2167),(44,2169),(48,2169.5)],0,360,48,lambda w,j,L:(.7+w*0,w*0+.97))
    import egg; egg.build(s); return s
ZT=ZR[-1]+110; RTOP=RW(ZR[-1])+125
def roof():
    s=Mesh(); top=ZT+1050; 
    # a dome of flat ribs with a round opening of light in the middle
    pr=[(RTOP+10,ZT-10),(RTOP+10,ZT+60),(RTOP-60,ZT+80)]; s.lathe('roof',pr,0,360,144,lambda w,j,L:(w/360*60,L/256),hard=(1,),flip=True)
    a=np.linspace(0,1,13); pr=[((RTOP-60)*np.cos(x*np.pi/2*.86),ZT+80+(top-ZT-80)*np.sin(x*np.pi/2*.86)/np.sin(np.pi/2*.86)) for x in a]; s.lathe('roof',pr,0,360,144,lambda w,j,L:(w/360*72,L/256),flip=True)
    for k in range(36):
        b=rot(k*10+5); 
        for (r,z),(R,Z) in zip(pr,pr[1:]):
            for y0,y1,d0,d1 in((-16,16,40,40),(-22,-16,0,40),(16,22,40,0)): p=[b@np.array(v,float) for v in((r-d0*.7,y0,z-d0*.7),(R-d0*.7,y0,Z-d0*.7),(R-d1*.7,y1,Z-d1*.7),(r-d1*.7,y1,z-d1*.7))]; n=np.cross(p[1]-p[0],p[2]-p[0]); p=p if n@(-p[0]+np.array([0,0,1500]))>0 else p[::-1]; s.poly('wall',p,[(0,0),(0,.5),(.2,.5),(.2,0)])
    R_,Z_=pr[-1]; s.lathe('column',[(R_+30,Z_+20),(R_-10,Z_-30),(R_-50,Z_-30),(R_-60,Z_+10)],0,360,96,lambda w,j,L:(w/30,L/90),hard=(1,2),flip=True)
    t=np.radians(np.linspace(0,360,97)); P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,Z_)],1) for r in(R_-60,300)]); s.sheet('roof',P,P[...,:2]/256,flip=True)
    P=np.stack([np.stack([r*np.cos(t),r*np.sin(t),np.full_like(t,Z_-4)],1) for r in(300,1)]); s.sheet('sun',P,P[...,:2]/256,flip=True)
    return s,Z_
def droid():
    """the camera droid: a golden bowl, a dark gap, a lid with a mast, lens to +x. Middle at 0, 17 units wide = half a metre"""
    s=Mesh(); g=lambda w,j,L:(w/360*2,L/40); r=10.5
    s.lathe('gold_metal',[(0,-8.2),(3.5,-8),(6.8,-6.4),(9.2,-3.6),(10.3,-.6),(10.5,1.2),(10.1,2)],0,360,40,g,hard=()); s.lathe('dark',[(10.1,2),(9.2,2.1),(9.2,3.3),(9.9,3.4)],0,360,40,g,hard=(1,2)); s.lathe('gold_metal',[(9.9,3.4),(10,4.1),(8.6,5.4),(5.6,6.6),(3.2,7.0)],0,360,40,g,hard=(1,)); s.lathe('chrome',[(3.2,7),(3,7.6),(1.6,8.3),(0,8.5)],0,360,24,g)
    s.lathe('chrome',[(.45,8),(.3,15),(.15,19),(0,19)],0,360,6,g,o=(-1.5,0,0)); s.lathe('lamp_red',[(.0,18.4),(.45,19),(0,19.6)],0,360,6,g,o=(-1.5,0,0))
    q=Mesh(); q.lathe('dark',[(3.1,0),(3.1,5.5),(2.6,6.2),(2.3,6.2)],0,360,20,g,hard=(1,2)); q.lathe('chrome',[(2.4,6),(2.4,7.2),(2.0,7.4)],0,360,20,g,hard=(1,)); q.lathe('lens',[(2.1,6.9),(1.2,7.3),(0,7.45)],0,360,20,lambda w,j,L:(.5+.5*np.cos(np.radians(w))*(1-L/2.4),.5+.5*np.sin(np.radians(w))*(1-L/2.4)))
    for a,x in((20,1.),(-20,1.)):
        q.lathe('chrome',[(.9,0),(.9,8.5),(.5,9)],0,360,8,g,o=(3.9*np.cos(np.radians(90+a)),3.9*np.sin(np.radians(90+a)),-1.))
    M=np.array([[0,0,1],[0,1,0],[-1,0,0]],float); s.put(q,M,(6.4,0,-1.6))
    for a in(75,105,-75,-105): t=np.radians(a); s.lathe('lamp_blue',[(.7,0),(0,-.5)],0,360,8,g,o=(7.6*np.cos(t),7.6*np.sin(t),-6.1))
    return s
if __name__=='__main__':
    print('rows',[(int(r),int(z),n,round(2*np.pi*r/n)) for r,z,n in zip(RR,ZR,N_)]); 
    for n,m in(('tiers',tiers()),('floor',floor()),('podium',podium()),('roof',roof()[0]),('droid',droid())): c=count(m); print(n,sum(v[1] for v in c.values()),sum(v[0] for v in c.values()))
