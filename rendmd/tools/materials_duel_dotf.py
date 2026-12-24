"""PBR maps for duel_dotf, made from the map's own textures: rendmd/duel_dotf/<texture>_n.jpg and _rmo.jpg (R rough, G metal, B cavity).
usage: dotf_materials.py <texture root> <out root>"""
import sys,os
import numpy as np
from PIL import Image
from scipy import ndimage as nd
SRC,OUT=sys.argv[1:3]
rng=np.random.default_rng(7)
def blur(a,s): return nd.gaussian_filter(a,s,mode='wrap') if s>0 else a
def tile_noise(h,w,scale,seed):
    r=np.random.default_rng(seed); n=blur(r.standard_normal((h,w)),scale); return n/(n.std()+1e-9)
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
# name: rough (dark, light parts), metal (dark, light), bump, groove depth, wear (smudges in the gloss), detail texture strength
#   dark / light: polished black insets and lighter frames often are different materials in these textures
M={
 # hangar: polished stone floor, plaster and sandstone walls
 'what/hfloor':((.20,.40),(0,0),.9,1.6,.11,.5),'what/hfloor3':((.20,.38),(0,0),.9,1.6,.10,.5),'hanger/hanger_floor3a':((.19,.36),(0,0),.8,1.6,.10,.5),
 'hanger/hanger_floor6':((.20,.32),(0,0),.7,1.0,.10,.5),'what/lighterfloor':((.34,.30),(0,0),.8,1.6,.10,.4),
 'naboo/hangar_brick_new':((.80,.72),(0,0),1.5,2.4,.05,1),'naboo/hangar_stone_new':((.82,.72),(0,0),1.5,1.0,.05,1),
 'plasma_theed/nab2_bldg_brick06':((.85,.75),(0,0),1.8,2.4,.05,1),'plasma_theed/nab2_bldg_brick03':((.85,.75),(0,0),1.8,2.4,.05,1),'theed/nab2_bldg_brick08_dxt1':((.85,.75),(0,0),1.8,2.4,.05,1),
 'naboo/naboo_stone2':((.62,.50),(0,0),1.2,1.0,.08,.8),'cot1/nab2_bldg_detail03':((.8,.7),(0,0),1.6,2,.05,1),'amace_dotf/weatheredcopper':((.55,.72),(.55,.12),1.3,1.0,.08,.8),
 'amace_dotf/marbletile3':((.30,.16),(0,0),.35,1.8,.06,.1),'naboo/wood_rustic':((.7,.55),(0,0),1.4,1.5,.06,.8),'hanger/grass1':((1,.95),(0,0),2,1,.02,1),
 'naboo/glass_slats':((.35,.12),(0,0),.4,1,.03,0),
 # generator: black glass-like walkways, dark painted steel shafts
 'amace_dotf/genwalkway':((.13,.30),(.15,.1),.45,1.6,.09,.35),'amace_dotf/genwalkway2':((.13,.30),(.15,.1),.45,1.6,.09,.35),'amace_dotf/genwalkway3':((.13,.30),(.15,.1),.45,1.6,.09,.35),
 'amace_dotf/genwalkway4':((.13,.28),(.15,.1),.45,1.6,.09,.35),'amace_dotf/genconsolefloor':((.13,.30),(.15,.1),.45,1.6,.09,.35),'amace_dotf/genbase':((.15,.26),(.2,.2),.5,1,.10,.4),
 'amace_dotf/gentrim':((.3,.3),(.4,.4),.6,1.2,.08,.4),'hanger/corewall':((.42,.34),(.35,.45),1.0,2.2,.08,.5),'hanger/corewallb':((.42,.34),(.35,.45),1.0,2.2,.08,.5),
 'hanger/corewallc':((.40,.32),(.35,.45),1.0,2.2,.08,.5),'hanger/corewall_1':((.40,.32),(.4,.5),1.0,2.2,.08,.5),'hanger/corewall_2':((.40,.32),(.4,.5),1.0,2.4,.08,.5),
 'hanger/corewall_3':((.36,.30),(.4,.5),1.0,2.2,.08,.5),'hanger/corewall_4':((.50,.42),(.35,.45),1.2,2.2,.08,.6),'hanger/corewall_5':((.42,.34),(.4,.4),.9,1,.09,.6),
 'kejim/wallpanel07':((.42,.28),(.7,.8),1.3,2.4,.07,.4),'amace_dotf/tunwall':((.36,.26),(.8,.85),1.5,2.6,.08,.4),'kejim/pipewall':((.40,.26),(.8,.9),1.7,2.6,.08,.3),
 'naboo/platformbottom':((.40,.34),(.5,.5),.8,1.5,.08,.5),'amace_dotf/platformbottom':((.40,.32),(.5,.6),1.2,2.4,.08,.5),'hanger/platform_edges':((.42,.32),(.5,.6),1.3,2.4,.08,.5),
 'hanger/pitbackwall':((.4,.3),(.4,.4),1,2,.08,.5),'hanger/pipe1':((.34,.26),(.8,.9),1.2,2,.07,.4),'hanger/pipe_hanger':((.36,.28),(.7,.8),1.2,2,.07,.4),
 # corridor and pit room: polished dark floors, satin panels
 'naboo/t_floor_sides':((.14,.22),(.05,.05),.4,1.5,.09,.35),'naboo/t_floor_hallway':((.14,.24),(.05,.12),.5,2.2,.09,.35),'naboo/t_floor_corner':((.14,.24),(.05,.12),.5,2.2,.09,.35),
 'naboo/t_floor_cir':((.14,.24),(.05,.12),.5,2.2,.09,.35),'hanger/pitroomwall':((.34,.30),(.2,.15),.8,2.2,.07,.3),'naboo/t_wall_secondlevel':((.36,.28),(.35,.35),.8,1.8,.08,.35),
 'naboo/t_wall_corner1':((.36,.28),(.35,.35),.8,2.2,.08,.35),'what/corewall3':((.38,.30),(.4,.4),1,2.2,.08,.4),'imp_mine/basefloor':((.24,.34),(.3,.3),.7,1,.10,.5),
 'hanger/grey1':((.36,.30),(.5,.5),.7,1,.10,.5),'hanger/hanger_grey':((.38,.32),(.5,.5),.7,1,.09,.5),'hanger/bluewall2':((.40,.34),(.3,.3),.8,2,.08,.5),
 'what/hangd':((.42,.34),(.6,.6),.8,1,.08,.4),'what/hangdleft':((.42,.32),(.6,.7),1.3,2.4,.08,.4),'what/hangdpanelleft':((.4,.3),(.5,.6),1.2,2.2,.07,.3),'what/hangdpaneltop':((.4,.3),(.5,.6),1.2,2.2,.07,.3),
 'amace_dotf/hangardoor':((.40,.32),(.3,.3),.9,2.4,.08,.5),'amace_dotf/thronedoor':((.36,.28),(.5,.55),1.3,2.6,.07,.4),'doomgiver/centerpipes':((.38,.28),(.8,.9),1.5,2.4,.07,.3),
 'hanger/pitroom_light1':((.36,.30),(.3,.3),.9,2,.07,.3),'hanger/floor_corelight3':((.2,.3),(.1,.1),.5,1.6,.09,.3),'hanger/doorswitch':((.4,.3),(.4,.4),1,2,.06,.2),
 'what/corelight2':((.3,.3),(.3,.3),.6,1.4,.05,.2),'what/pitlight':((.3,.3),(.3,.3),.6,1.4,.05,.2),'what/floorlight8':((.25,.3),(.1,.1),.5,1.4,.06,.2),
 'amace_dotf/light_hanger':((.25,.25),(0,0),.2,0,.03,0),'amace_dotf/light_hanger2':((.25,.25),(0,0),.2,0,.03,0),'hanger/red_light':((.3,.25),(0,0),.8,1.5,.04,.2),
 'impgarrison/comp_panel_up':((.35,.25),(.3,.3),1,2,.05,.2),
 '@models/map_objects/dotf/marblestatue_2':((.50,.34),(0,0),.9,1.2,.07,.4),'@models/map_objects/dotf/hangarwalldetail':((.42,.32),(.4,.5),1.3,2.4,.07,.4),
 '@models/map_objects/dotf/starfighterstairs':((.42,.32),(.5,.6),1.2,2.2,.08,.4),'@models/map_objects/cairn/barrels':((.45,.34),(.5,.6),1.2,2,.08,.4),'@models/map_objects/cairn/bcpanel':((.42,.32),(.5,.5),1.2,2,.07,.3),
}
SATIN=('hanger/hanger_grey','hanger/pitroomwall','naboo/t_wall_corner1','naboo/t_wall_secondlevel','hanger/grey1','hanger/pitbackwall','hanger/pitroom_light1')
WALL=tuple(k for k in M if any(q in k for q in('corewall','tunwall','bluewall','wallpanel','platformbottom','platform_edges','gentrim','what/hangd','hangardoor','thronedoor')))
tot=0
for i,(k,(ro,me,bump,groove,wear,detail)) in enumerate(M.items()):
    rel=k[1:] if k[0]=='@' else 'textures/'+k
    f=[SRC+'/'+rel+e for e in('.jpg','.tga','.png') if os.path.exists(SRC+'/'+rel+e)]
    if not f: print('skip',rel); continue
    im=Image.open(f[0]).convert('RGB'); w,h=im.size
    up=max(1,min(4,512//max(1,min(w,h)))) if min(w,h)<512 else 1
    W,H=min(w*up,1024),min(h*up,1024)
    im=im.resize((W,H),Image.LANCZOS); a=np.asarray(im,np.float32)/255; L=a@np.array([.2126,.7152,.0722],np.float32)
    g=[SRC+'/'+rel+'_glow'+e for e in('.jpg','.tga','.png') if os.path.exists(SRC+'/'+rel+'_glow'+e)]
    glow=np.zeros((H,W),np.float32)
    if g: glow=np.asarray(Image.open(g[0]).convert('RGB').resize((W,H),Image.LANCZOS),np.float32).max(2)/255
    lit=smooth(.12,.5,blur(glow,1.0))
    polished=any(q in k for q in('floor','walkway','genbase','marble')) and 'grass' not in k
    if polished: bump*=.08; groove*=.10; detail=0; wear*=.5; me=(0,0); ro=tuple(x*.78 for x in ro)
    if 'naboo/t_floor' in k: bump=0; groove=.25; wear=.018; ro=(.13,.17)   # the film: a black mirror with satin panels in it
    if k in WALL: bump*=.22; groove*=.75; detail*=.15; wear*=.4; me=tuple(x*.18 for x in me); ro=tuple(min(1,x+.24) for x in ro)   # the shafts: painted panels, not hammered metal
    if 'brick' in k or 'stone' in k: bump*=.45; detail*=.25; ro=(.90,.84)
    if polished and k.startswith('what/') or 'hanger_floor' in k: ro=(.36,.44); wear*=.5   # polished stone, not wet stone
    if 'genwalkway' in k or 'genbase' in k or 'genconsolefloor' in k: ro=(.27,.33); wear=.012
    if k in SATIN: bump*=.15; groove*=.3; detail=.04; wear=.035; me=(.08,.08); ro=(.44,.40)   # painted steel walls, smooth
    # printed light strips are flat: take them out of the picture before reading height from it
    base=np.where(lit>.05,blur(L*(1-lit),6)/np.maximum(blur(1-lit,6),.05),L)
    s=min(W,H)/1024
    med=blur(base,24*s); lo,hi=np.percentile(blur(base,3*s),[8,92]); t=smooth(lo,hi,blur(base,2.0*s)) if hi-lo>.035 else np.full_like(L,.5)
    sd=(blur((base-med)**2,24*s)**.5)+.02
    fine=(base-blur(base,2.2*s))/sd; mid=(blur(base,1.2*s)-blur(base,9*s))/sd
    # grooves: thin parts darker than both sides
    clo=nd.grey_closing(blur(base,.7),size=(max(3,int(13*s)|1),)*2,mode='wrap'); dark=np.clip((clo-blur(base,.7))/(sd*1.6+.02),0,1.5)
    grain=tile_noise(H,W,.8,i*3+1)*.5+tile_noise(H,W,2.2,i*3+2)*.5
    hgt=bump*(np.clip(fine,-2,2)*.10+np.clip(mid,-2,2)*.32)-groove*dark*.95+detail*grain*.05
    hgt*=(1-lit); px=1/s
    gy=(np.roll(hgt,-1,0)-np.roll(hgt,1,0))*.5; gx=(np.roll(hgt,-1,1)-np.roll(hgt,1,1))*.5
    k_=.62
    n=np.dstack([-gx*k_,gy*k_*1.0,np.ones_like(gx)]); n/=np.linalg.norm(n,axis=2,keepdims=True)
    # gloss: broad polish, smears along one axis, fine scratches; grooves collect dirt
    sm=tile_noise(H,W,26*s+2,i*3+11)*.6+nd.gaussian_filter(np.random.default_rng(i*3+12).standard_normal((H,W)),(3*s+.6,44*s+4),mode='wrap'); sm/=sm.std()
    smudge=tile_noise(H,W,7*s+1,i*3+13)
    r=ro[0]+(ro[1]-ro[0])*t+wear*(.55*np.clip(sm,-2,2)+.30*np.clip(smudge,-2,2))+np.clip(-fine,0,2)*.03+dark*.28
    r=np.clip(r,.045,1); r=r*(1-lit)+.28*lit
    m=np.clip(me[0]+(me[1]-me[0])*t-dark*.3,0,1)*(1-lit)
    ao=np.clip(1-dark*.55-np.clip(blur(hgt,5*s)-hgt,0,1)*.30,.25,1); ao=ao*(1-lit)+lit
    o=f'{OUT}/rendmd/duel_dotf/{rel}'; os.makedirs(os.path.dirname(o),exist_ok=True)
    Image.fromarray(((n*.5+.5)*255+.5).clip(0,255).astype('uint8')).save(o+'_n.jpg',quality=91,subsampling=0)
    Image.fromarray((np.dstack([r,m,ao])*255+.5).clip(0,255).astype('uint8')).save(o+'_rmo.jpg',quality=84,subsampling=0)
    tot+=os.path.getsize(o+'_n.jpg')+os.path.getsize(o+'_rmo.jpg')
print('MB',tot/1e6)
