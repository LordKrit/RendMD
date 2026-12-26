"""The Jedi Temple maps: surfaces and profiles.   jedi_temple.py materials <root> <pk3 folder>   |   jedi_temple.py profile <root> <map> <profile.json>
root = unpacked game folder with the maps (process_map.py --only unpack makes it). The maps keep their own pictures (user's rule);
they only get _n and _rmo: carpets as cloth, walls smooth, floors polished, metal as metal."""
import sys,os,re,json,struct,glob,zlib; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,os.path.dirname(HERE))
import numpy as np,process_map as PM
MAPS='md_jt md_jt2 md_jt_intro md_jt_prologue duel_jeditemple duel_jt_library duel_jt_outside duel_jt_tfu duel_jt_training md_ladder_jt'.split()
def find(root,n):
    for e in('.jpg','.tga','.png'):
        if os.path.exists(f'{root}/{n.lower()}{e}'): return f'{root}/{n.lower()}{e}'
class Map:
    def __init__(s,root,M):
        b=s.b=open(f'{root}/maps/{M}.bsp','rb').read(); L=s.L=[struct.unpack_from('<ii',b,8+8*i) for i in range(18)]; s.SH=[x[0] for x in PM.shader_names(b)]
        s.V=np.frombuffer(b,np.dtype([('p','<f4',3),('x','u1',68)]),L[10][1]//80,L[10][0])['p']; s.S=[struct.unpack_from('<7i',b,L[13][0]+148*i) for i in range(L[13][1]//148)]
    def boxes(s,pat):
        return [(v.min(0),v.max(0)) for f in s.S if f[4] and re.search(pat,s.SH[f[0]],re.I) for v in[s.V[f[3]:f[3]+f[4]]]]
    def lamps(s,pat,gap=14):
        """glow pictures standing next to each other are one lamp"""
        B=s.boxes(pat); out=[]
        for lo,hi in B:
            hit=[o for o in out if (lo<=o[1]+gap).all() and (hi>=o[0]-gap).all()]
            for o in hit: lo=np.minimum(lo,o[0]); hi=np.maximum(hi,o[1]); out=[q for q in out if q is not o]
            out.append((lo,hi))
        return [((lo+hi)/2,hi-lo) for lo,hi in out]
# what each picture is made of, first match wins (kinds: ../materials.py)
SMOOTH=dict(kind='panel',rough=[.60,.54],metal=[0,0],bump=.05,groove=.9,wear=.02,detail=0)      # painted or plastered wall: smooth, only its drawn joints are cut in
PILLAR=dict(kind='marble',rough=[.42,.36],bump=.03,groove=.7,wear=.025); FLOOR=dict(kind='polished',rough=[.34,.40],bump=.03,groove=.3,wear=.03)
BRONZE=dict(kind='metal',rough=[.40,.30],metal=[.75,.85],bump=.12,groove=1.0,wear=.05,detail=.05)
OWN=[('carpet|coush|chair|stol\\d|seats|red$|curtain','cloth'),('statue_guard|u_metalorange|bronze|bromze|goldmain|/gold$|pillarbase$',BRONZE),('stonehead|statue\\d',dict(BRONZE,rough=[.48,.38])),
 ('labfloor|hangarfloor','satin'),('floor|walkway|marble|step|stair',FLOOR),('pillar|pelare|column',PILLAR),('lab/|metal|imp_mine|vjun|console|screen|switch|hangar',dict(kind='satin',bump=.08)),('glass|win\\d|window',dict(kind='satin',rough=[.3,.25],bump=.05)),('table|wood','satin'),('',SMOOTH)]
def materials(root,out):
    import materials as MT; from glob import glob as G; T=PM.scripts(open(f,encoding='latin1').read() for f in sorted(G(root+'/shaders/*.shader'))); P=set()
    for M in MAPS:
        for n in Map(root,M).SH:
            n=n.lower(); s=T.get(n)
            if not n.startswith(('textures/','models/map_objects/')) or s and re.search('skyparms|portal',s,re.I): continue
            P|={n} if s is None else {os.path.splitext(x)[0].lower() for x in re.findall(r'(?:map|clampmap)\s+([^\s$*{}]+)',s,re.I) if not re.search('env|_glow|_glw|blend|gradient',x,re.I)}
    tot=0
    for i,n in enumerate(sorted(P)):
        k=next(k for pat,k in OWN if re.search(pat,n)); v=dict(MT.KINDS[k]) if isinstance(k,str) else {**MT.KINDS[k['kind']],**{a:b for a,b in k.items() if a!='kind'}}
        if find(root,n): tot+=MT.make(root,n,out+'/rendmd/jedi_temple',v,i)
    print('surfaces for %d pictures, %.1f MB'%(len(P),tot/1e6))
def lamp(p,L,size=8,up=.6,down=.35):
    """a small lamp that shines all round"""
    x,y,z=[round(float(v),1) for v in p]; d=[(1,0,0,1),(-1,0,0,1),(0,1,0,1),(0,-1,0,1),(0,0,1,up),(0,0,-1,down)]; return [[x+a*2,y+b*2,z+c*2,a,b,c,size,*[round(v*k,1) for v in L]] for a,b,c,k in d]
def spot(p,to,size,L): return [*p,*[to[i]-p[i] for i in range(3)],size,*L]
def profile(root,M,path):
    m=Map(root,M); C=dict(comment='Jedi Temple, '+M,movers_open=[],skip_shaders=['system/','common/','fogs/','force_field','flare','gradient','dust','lolol'],lamp_radiance=7.0,emit={},area_lights=[],spots=[],materials_from='jedi_temple')
    C['drop']=['env_shiny','environ11','env_pad','env_glass','ep3_jeditemple/blend','md_po/blend']; C['retex']=[]
    globals()['p_'+M](m,C);  json.dump(C,open(path,'w'),indent=1); print(M,len(C['spots']),'lamps',len(C['retex']),'textures')
WARM=(1.0,.60,.26); AMBER=(1.0,.50,.16); CANDLE=(1.0,.68,.36); COLD=(.42,.62,1.0)
def k(c,s): return [v*s for v in c]
def Z(name,lo,hi,lamp,fill,dist=260,dim=1): return dict(name=name,min=list(lo),max=list(hi),lamp=list(lamp),fill=list(fill),fill_dist=dist,dim=dim)
def hall_lamps(P,dx,dy,dz):
    """great hall: warm light from the floor behind the columns of both vestibules and under the gallery, statues from below"""
    first=len(P)
    for x in(-4640,-4400,-4160,-3930,-140,-380,-620,-850):
        for y,s in((-4478,-1),(-2910,1)): P.append([x,y,706,0,s*.25,1,26,*k(AMBER,70)])
    for x,d in((-4740,-1),(170,1)):
        for y in(-4180,-3960,-3750,-3560,-3350,-3140): P.append([x,y,728,d*.2,0,1,20,*k(AMBER,40)])
    for x in range(-3200,-1290,212):
        for y in(-2420,-4985): P.append([x,y,722,0,(1 if y>-3000 else -1)*.35,1,24,*k(WARM,48)])
    for x,y in((-3223,-2867),(-1379,-4534),(-3224,-4530),(-1396,-2870)):
        cx,cy=-2300-x,-3700-y; n=(cx*cx+cy*cy)**.5; cx/=n; cy/=n
        for t in(-1,1): P.append(spot([x+cx*105-cy*62*t,y+cy*105+cx*62*t,584],(x,y,745),18,k((1,.76,.48),130)))
    for q in P[first:]: q[0]+=dx; q[1]+=dy; q[2]+=dz
def p_md_jt(m,C):
    C['zones']=[Z('hall',(-4800,-5130,500),(250,-2240,1300),(1,.62,.28),(.034,.039,.052)),
     Z('archive',(-5330,-2780,660),(-3620,165,1500),(.62,.95,1.0),(.016,.025,.032)),
     Z('council tower',(-1300,-2000,2700),(900,200,3700),(1,.84,.62),(.036,.040,.052)),
     Z('ep3 council',(0,-6700,2100),(1700,-5600,2900),(1,.80,.55),(.026,.028,.036)),
     Z('window corridor',(1100,-7600,560),(2100,-4000,1400),(1,.70,.40),(.045,.056,.085)),
     Z('entry',(230,-4210,560),(2100,-3300,1400),(1,.70,.40),(.055,.062,.082)),
     Z('brown corridor',(-1100,-8400,560),(1100,-4480,1300),(1,.74,.44),(.018,.015,.011)),
     Z('lab',(-6000,-160,560),(-5290,860,1000),(.30,.34,.36),(.020,.023,.026)),
     Z('beacon',(-6100,860,560),(-4200,2700,1300),(.62,1,.86),(.014,.024,.021)),
     Z('school',(-3560,-900,480),(-2640,-40,960),(1,.80,.55),(.030,.034,.042)),
     Z('meditation',(-3780,150,480),(-2500,1260,1100),(.70,.92,1),(.016,.024,.030)),
     Z('rest',[-99999]*3,[99999]*3,(1,.74,.44),(.018,.017,.016))]
    C['sky']=dict(shader='sky',radiance=[.15,.21,.36]); C['sun']=dict(yaw=24,pitch=52,color=[.055,.085,.17],soft=2.6)
    C['emit']={'building_ext2test':[.12,.31,.46],'beaconstack':[.35,1.15,.85],'whitelampglow':[2.6,2.2,1.7]}
    C['volume']=dict(min=[-6080,-8380,490],max=[2120,2680,1130],step=[80,80,80]); C['volumes']=[dict(min=[-1000,-1560,3000],max=[660,-120,3480],step=[64,64,64]),dict(min=[130,-6540,2170],max=[1480,-5740,2680],step=[64,64,64])]
    P=C['spots']
    hall=lambda p:-4800<p[0]<250 and -5130<p[1]<-2240; arch=lambda p:-5330<p[0]<-3620 and -2780<p[1]<165 and p[2]>660
    for p,s in m.lamps(r'/lolol$'):
        P+=lamp(p,k(CANDLE,70 if arch(p) else 105 if hall(p) else 120))
    for p,s in m.lamps(r'/lolol2$'): P+=lamp(p,k((.45,.80,1.0),110))
    hall_lamps(P,0,0,0)
    # window corridor: moonlight and the glow of the city through every window, warm tubes at the foot of the columns
    for lo,hi in m.boxes(r'ep3_jeditemple/win1$'):
        c=(lo+hi)/2; d=hi-lo
        if c[2]<1400 and c[0]>200 and d[2]>60 and max(d[0],d[1])>40:
            n=(-1,0) if d[0]<d[1] else (0,1 if c[1]<-3800 else -1); P.append([float(c[0]+n[0]*6),float(c[1]+n[1]*6),float(c[2]+20),n[0],n[1],-.45,round(float(min(d[2],max(d[0],d[1]))*.8)),*k(COLD,3.2)])
    for y in range(-6650,-4500,300):
        for x,s in((1196,1),(1812,-1)): P.append([x,y,700,s,0,.35,12,*k(CANDLE,150)])
    # window corridor: statues at its end, council rooms: soft light from the ceiling ring
    for x in(1232,1775): P.append(spot([x,-6850,632],(x,-6975,860),16,k((1,.68,.34),110)))
    C['area_lights']=[dict(ring=[-180,-925],radius=150,z=3425,count=10,size=34,yaw0=0,down=.98,radiance=[9,8.2,7.2]),dict(ring=[1034,-6130],radius=60,z=2580,count=6,size=30,yaw0=0,down=.98,radiance=[8,6.8,5.4])]
    C['retex']=[['textures/common/dark_dust','none']]     # hard white sheets that stood for light shafts
def archive_lamps(P):
    for y in(300,740,1180):
        for x,d in((-250,-1),(125,1)): P.append([x,y,14,d*.35,0,1,14,*k(CANDLE,60)])                                                                             # archive: small warm lamps at the busts
def corridor_lamps(P):
    for y in range(1830,4620,150):                                                                                                                                 # corridor: the rows of small lamps in the ceiling
        for x in(-190,-64,62): P.append([x,y,264 if y<3500 else 200 if y<4000 else 136,0,0,-1,16,*k((1,.80,.55),34)])
def training_lamps(P,C,dx,dy,dz,q=1):
    """training hall: warm light from the floor along the wall, a ring of soft light under the dome"""
    for x,y in((-480,5000),(380,5000),(-480,5940),(380,5940),(-60,4860),(-60,6110)): P.append([x+dx,y+dy,-128+dz,(-60-x)*-.0012,(5488-y)*-.0012,1,24,*k(WARM,40*q)])
    C['area_lights']+=[dict(ring=[-60+dx,5488+dy],radius=60,z=835+dz,count=8,size=40,yaw0=0,down=.98,radiance=k((16,13.5,10),q))]
def p_md_jt2(m,C):
    C['zones']=[Z('archive',(-960,-560,-60),(840,1665,900),(.62,.95,1.0),(.020,.030,.038)),
     Z('corridor',(-420,1665,-200),(300,4660,320),(1,.74,.46),(.030,.028,.030)),
     Z('training',(-960,4660,-300),(840,6560,1400),(1,.76,.46),(.026,.026,.028)),
     Z('computer hall',(-2160,5080,120),(-880,7000,460),(.86,.94,1),(.030,.034,.042)),
     Z('beacon',(-4000,5200,120),(-2160,7400,900),(.55,1,.82),(.012,.024,.021)),
     Z('rest',[-99999]*3,[99999]*3,(.9,.95,1),(.02,.022,.026))]
    C['sky']=dict(shader='sky',radiance=[.11,.16,.29]); C['sun']=dict(yaw=60,pitch=38,color=[.08,.12,.24],soft=2.2)
    C['emit']={'book_new1':[.12,.31,.46],'book_broken1':[.05,.13,.19],'/code':[.10,.34,.24],'code_blue':[.12,.25,.6]}
    C['volume']=dict(min=[-960,-560,-150],max=[830,6480,650],step=[72,72,72]); C['volumes']=[dict(min=[-3860,5090,130],max=[-880,7260,520],step=[72,72,72])]
    C['retex']=[['textures/common/dark_dust','none'],['textures/ep3_jeditemple/blue_dust','none']]
    P=C['spots']
    training_lamps(P,C,0,0,0)
    archive_lamps(P); corridor_lamps(P)
    for x in range(-2560,-900,150): P.append([x,5488,346,0,0,-1,26,*k((.78,.90,1),24)])                                                                              # computer hall: strip in the ceiling
    for y in range(5160,6800,150): P.append([-1808,y,346,0,0,-1,26,*k((.78,.90,1),24)])
def p_md_jt_prologue(m,C):
    C['zones']=[Z('office',(-16800,-2900,700),(-15075,-300,1700),(1,.86,.66),(.034,.026,.028)),
     Z('hall',(-15075,-1700,700),(-13560,-300,1700),(1,.86,.66),(.024,.022,.024)),
     Z('holo room',(-13560,-1700,700),(-12300,-300,1700),(.92,.95,1),(.028,.030,.036)),
     Z('rest',[-99999]*3,[99999]*3,(1,.9,.75),(.02,.02,.024))]
    C['sky']=dict(shader='sky',radiance=[.24,.31,.42]); C['skip_shaders']+=['traffica','window_view']; C['emit']={'mid_light':[7,6,4.8],'window_lights':[5,4.2,3.2]}
    C['volume']=dict(min=[-16640,-2320,800],max=[-12380,-480,1280],step=[72,72,72]); C['retex']=[['textures/common/dark_dust','none']]
    P=C['spots']
    for x,y in((-16660,-1190),): P.append([-16480,y,1060,1,0,-.4,60,*k(WARM,8)])
    for y in(-1440,-930): P.append([-14230,y,1000,0,0,1,20,*k(CANDLE,24)])                 # hall: the niches
    P+=[spot([-15900,-1650,1330],(-15900,-1200,850),70,k((1,.93,.82),9)),spot([-12900,-1184,1300],(-12900,-1184,830),70,k((.8,.9,1),6))]
def p_md_jt_intro(m,C):
    C['zones']=[Z('front',(-1650,-1200,-100),(4300,10600,13000),(1,.66,.34),(.006,.009,.016),3000),Z('walls',[-99999]*3,[99999]*3,(1,.66,.34),(.005,.008,.015),4000)]
    C['sky']=dict(shader='sky',radiance=[.022,.036,.070]); C['sun']=dict(yaw=-118,pitch=34,color=[.055,.092,.18],soft=1.6); C['haze']=[1.2e-05,.030,.045,.080]
    C['volume']=dict(min=[-1100,-1300,-40],max=[3750,10450,1240],step=[160,160,128])
    P=C['spots']; GOLD=(1.0,.66,.30)
    for p,s in m.lamps(r'statue_guard',60):                                                   # the four statues, lit from their feet
        z=float(p[2]-s[2]/2)
        for t in(-150,150): P.append(spot([float(p[0])+t,float(p[1])-330,z+10],[float(p[0]),float(p[1]),float(p[2])+40],40,k(GOLD,420)))
    for x in(95,1312,2528):                                                                   # between the great pillars, and along both sides
        for y in(4860,5950,7170,8330,9300): P.append([x,y,742,0,.12,1,70,*k(GOLD,190)])
    for x in(-1160,3784):
        for y in(5400,6900,8000): P.append([x,y,742,0,.1,1,60,*k(GOLD,130)])
    for i in range(4):                                                                        # lamps at the feet of the great buttresses in the outer walls
        for x in(8320+3968*i,-5696-3968*i): P+=[[x,6790,770,0,.30,1,60,*k(GOLD,170)],[x-560,7060,770,.2,.35,1,46,*k(GOLD,110)],[x+560,7060,770,-.2,.35,1,46,*k(GOLD,110)]]
def p_duel_jt_outside(m,C):
    p_md_jt_intro(m,C)
    for i in range(4,7):
        for x in(8320+3968*i,-5696-3968*i):
            if -28000<x<32000: C['spots']+=[[x,6790,770,0,.30,1,60,*k((1.0,.66,.30),170)]]
def p_duel_jt_library(m,C):
    C['exposure']=.45; C['zones']=[Z('archive',[-99999]*3,[99999]*3,(.62,.95,1.0),(.034,.050,.062))]; C['sky']=dict(shader='sky',radiance=[0,0,0]); C['emit']={'book_new1':[.12,.31,.46],'book_broken1':[.055,.145,.21]}
    C['volume']=dict(min=[-910,-550,10],max=[780,1660,800],step=[64,64,64]); C['retex']=[['textures/common/dark_dust','none']]; archive_lamps(C['spots'])
    for x,y in((-64,1100),(-64,-330)): C['spots'].append([x,y,540 if y>0 else 262,0,0,-1,60,*k((.80,.92,1),15)])
def training(m,C,day):
    C['zones']=[Z('training',[-99999]*3,[99999]*3,(1,.76,.46) if not day else (1,.86,.66),(.026,.026,.028) if not day else (.125,.120,.115))]
    C['sky']=dict(shader='sky',radiance=[2.6,2.8,3.1] if day else [.11,.16,.29]); C['sun']=dict(yaw=60,pitch=38,color=[6.5,5.6,4.2] if day else [.08,.12,.24],soft=1.2 if day else 2.2)
    C['volume']=dict(min=[-950,-980,0],max=[850,720,900],step=[64,64,64]); training_lamps(C['spots'],C,60,-5612,288,1 if not day else 1.9)
    if day: C['haze']=[1.6e-05,.10,.095,.085]; C['exposure']=1.1; C['sky_tint']=[.62,.62,.62]              # the bright sky would close the eye
def p_duel_jt_training(m,C): training(m,C,True)
def p_md_ladder_jt(m,C): training(m,C,False)
def p_duel_jt_tfu(m,C):
    """the temple in ruins, years later: grey daylight through the broken roofs, hardly any lamp still burns"""
    C['zones']=[Z('ruined hall',(-2900,-4700,-200),(900,-2280,900),(1,.80,.55),(.12,.13,.15),500),
     Z('passage',(-560,-2280,-200),(420,-320,900),(1,.78,.5),(.085,.088,.095),400),
     Z('archive',(-960,-320,-60),(840,1665,900),(.62,.95,1.0),(.034,.048,.058)),
     Z('corridor',(-420,1665,-300),(300,4760,420),(1,.76,.5),(.085,.085,.090),400),
     Z('computer hall',(-2800,4100,-300),(-420,7000,560),(.86,.94,1),(.055,.062,.072)),
     Z('beacon',(-4000,5200,120),(-2200,7400,900),(.55,1,.82),(.014,.026,.022)),
     Z('rest',[-99999]*3,[99999]*3,(.9,.95,1),(.03,.032,.036))]
    C['sky']=dict(shader='sky',radiance=[1.8,1.95,2.2]); C['sun']=dict(yaw=35,pitch=48,color=[4.0,3.6,2.9],soft=1.2); C['haze']=[2.6e-05,.075,.078,.080]
    C['emit']={'book_new1':[.10,.26,.38],'book_broken1':[.035,.09,.13],'/code':[.10,.34,.24]}
    C['volume']=dict(min=[-2750,-4600,-110],max=[780,1660,690],step=[80,80,80]); C['volumes']=[dict(min=[-430,1600,-150],max=[310,4750,330],step=[72,72,72]),dict(min=[-3860,4180,-120],max=[-430,7260,520],step=[80,80,72])]
    C['exposure']=.4; C['retex']=[['textures/common/dark_dust','none'],['textures/ep3_jeditemple/blue_dust','none']]; P=C['spots']; archive_lamps(P)
    for q in('lamp4','lamp2','lamp_gul'):                                                                               # the few wall lamps that still burn
        for p,sz in m.lamps(q):
            if p[1]<-300 and max(sz)<60: P+=lamp(p,k(CANDLE,280))
    for x in range(-2560,-900,150): P.append([x,5488,346,0,0,-1,26,*k((.78,.90,1),16)])
    for y in range(4260,6800,150): P.append([-1808,y,346,0,0,-1,26,*k((.78,.90,1),16)])
def p_duel_jeditemple(m,C):
    """rooms of md_jt in other places, with a hangar, gardens and the reactor below"""
    C['zones']=[Z('hall',(-2400,-4330,380),(2880,-1470,1200),(1,.62,.28),(.034,.039,.052)),
     Z('archive',(-2660,470,440),(-1210,2560,1300),(.62,.95,1.0),(.016,.025,.032)),
     Z('hangar',(-1800,3080,200),(1600,6000,1700),(.95,.97,1),(.085,.080,.076),700),
     Z('council tower',(1900,150,2700),(4000,2100,3700),(1,.84,.62),(.036,.040,.052)),
     Z('lab',(-1100,740,400),(-440,1660,900),(.30,.34,.36),(.020,.023,.026)),
     Z('school',(380,520,380),(1120,1340,1000),(1,.80,.55),(.030,.034,.042)),
     Z('reactor',(-1200,-5000,-700),(1000,-3400,-60),(.62,1,.86),(.030,.048,.042)),
     Z('below',(-3000,-5000,-1400),(3200,3000,250),(1,.74,.44),(.050,.052,.060)),
     Z('rest',[-99999]*3,[99999]*3,(1,.74,.44),(.022,.021,.021))]
    C['sky']=dict(shader='skies/',radiance=[.15,.21,.36]); C['sun']=dict(yaw=24,pitch=52,color=[.055,.085,.17],soft=2.6)
    C['emit']={'building_ext2test':[.12,.31,.46],'beaconstack':[.35,1.15,.85],'whitelampglow':[2.6,2.2,1.7]}
    C['volume']=dict(min=[-2650,-4900,330],max=[3080,5900,1050],step=[96,96,96]); C['volumes']=[dict(min=[2560,560,3000],max=[3340,1500,3460],step=[64,64,64]),dict(min=[-2650,-4900,-1300],max=[3080,2950,250],step=[128,128,128])]
    C['retex']=[['textures/jeditemple/dark_dust','none']]; P=C['spots']
    inside=lambda p,z:all(z['min'][i]<=p[i]<z['max'][i] for i in range(3)); hall,arch=C['zones'][0],C['zones'][1]
    for p,s in m.lamps('dark_yellow_dust'): P+=lamp(p,k(CANDLE,70 if inside(p,arch) else 105 if inside(p,hall) else 120))
    for p,s in m.lamps('neonblue_gradient'):
        if 15<s[2]<60 and max(s[0],s[1])<40: P+=lamp(p,k((.45,.70,1.0),90))
    hall_lamps(P,2552,768,-186)
    for i in range(12):                                                                                                 # hangar: amber light up the walls, as in the film
        a=np.radians(15+30*i); x,y=-163+1130*np.cos(a),4310+1060*np.sin(a); P.append([round(float(x)),round(float(y)),524,round(float(np.cos(a)*.3),2),round(float(np.sin(a)*.3),2),1,44,*k((1,.55,.22),130)])
    C['area_lights']=[dict(ring=[2938,1106],radius=150,z=3412,count=10,size=34,yaw0=0,down=.98,radiance=[9,8.2,7.2]),dict(ring=[-163,4310],radius=480,z=1076,count=10,size=72,yaw0=18,down=.98,radiance=[15,15.4,16]),dict(ring=[-163,4310],radius=860,z=840,count=12,size=60,yaw0=0,down=.98,radiance=[10,10.4,11])]
if __name__=='__main__':
    if sys.argv[1]=='materials': materials(*sys.argv[2:4])
    else: profile(*sys.argv[2:5])
