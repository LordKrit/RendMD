"""Material pictures for a map, made from its own textures: <out>/<texture>_n.jpg (normal) and _rmo.jpg (R roughness, G metal, B cavity).
usage: materials.py <root> <list.json> <out folder> [profile.json]
  root      folder with textures/ and models/ (process_map.py makes it)
  list      the pictures the map shows (prep.py writes scene.bin.pictures.json)
  out       rendmd/<map>
  profile   its "materials" part names a kind, a material of the PBR catalogue (pbr/materialien.json), or own values, for textures:
            {"textures/hall/floor3": "lacquer", "gate": "durastahl", "wall_a": {"rough": [0.6,0.5]}}
The first key found in a texture's path wins; textures without a key get a kind and a catalogue material by the words in their name.
The rules of the PBR guide (pbr/KI-Auftrag.md) hold for every pass: metal is 0 or 1, never between; gloss comes from the catalogue and moves at
most 0.1 around it, 0.2 on weathered things; a surface painted darker than bare metal can be is paint or dirt, not metal; no light, no occlusion
in the colour. And the house rules: no floor looks wet, no wall mirrors, unless the profile says so by name."""
import sys,os,json
import numpy as np
from PIL import Image
from scipy import ndimage as nd
# rough and metal: (dark parts, light parts) of the picture. bump: relief. groove: depth of joints and cracks. wear: smudges in the gloss. detail: grain
KINDS={
 'polished':dict(rough=(.36,.44),metal=(0,0),bump=.07,groove=.16,wear=.05,detail=0),      # stone floor with polish on it, not water
 'lacquer': dict(rough=(.13,.17),metal=(0,0),bump=0,groove=.25,wear=.018,detail=0),       # black mirror floors
 'marble':  dict(rough=(.24,.14),metal=(0,0),bump=.03,groove=.18,wear=.03,detail=0),
 'brick':   dict(rough=(.90,.84),metal=(0,0),bump=.75,groove=2.4,wear=.05,detail=.25),
 'stone':   dict(rough=(.88,.80),metal=(0,0),bump=.60,groove=1.2,wear=.05,detail=.25),
 'ground':  dict(rough=(.97,.90),metal=(0,0),bump=1.4,groove=1.0,wear=.02,detail=1),      # sand, soil, grass, rock
 'plaster': dict(rough=(.85,.76),metal=(0,0),bump=.45,groove=1.0,wear=.04,detail=.4),
 'panel':   dict(rough=(.62,.55),metal=(0,0),bump=.22,groove=1.6,wear=.03,detail=.07), # painted panels, the usual wall
 'satin':   dict(rough=(.44,.40),metal=(0,0),bump=.14,groove=.6,wear=.035,detail=.04),
 'metal':   dict(rough=(.42,.32),metal=(1,1),bump=.5,groove=2.0,wear=.08,detail=.3),
 'pipe':    dict(rough=(.36,.28),metal=(1,1),bump=.8,groove=2.0,wear=.07,detail=.3),
 'wood':    dict(rough=(.70,.55),metal=(0,0),bump=.9,groove=1.5,wear=.06,detail=.6),
 'glass':   dict(rough=(.10,.10),metal=(0,0),bump=0,groove=0,wear=.02,detail=0),
 'cloth':   dict(rough=(.95,.90),metal=(0,0),bump=.5,groove=.6,wear=.02,detail=.6),
 'other':   dict(rough=(.64,.54),metal=(0,0),bump=.35,groove=1.2,wear=.05,detail=.2),
}
WORDS=[('glass window','glass'),('marble','marble'),('brick','brick'),('grass sand dirt soil mud rock cliff snow gravel terrain lava','ground'),
 ('wood plank','wood'),('carpet cloth curtain banner rug','cloth'),('pipe tube cable duct','pipe'),('floor walkway tile','polished'),
 ('grate metal steel iron rust hull beam girder vent basemetal','metal'),('plaster stucco concrete ceil','plaster'),('stone statue pillar column','stone'),('wall panel door trim console elev','panel')]
# words in a texture's name -> material of the catalogue. Star Wars things first
CATALOGUE=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'pbr','materialien.json'),encoding='utf-8'))['materialien']
NAMES=[('durasteel hull_blank','durastahl'),('hull rumpf','rumpf'),('imp_wall imperial_wall','imperium_wand'),('carbonite','karbonit'),('solar','solarpaneel'),('engine thruster','triebwerk'),('neon','neonroehre'),('adobe mudbrick tatooine','lehmputz'),
 ('basalt','basalt'),('obsidian','obsidian'),('lavarock lava_rock','lava_kruste'),('gold','gold'),('bronze','bronze'),('brass','messing'),('copper','kupfer'),('chrome','chrom'),('rust','rost'),('concrete','beton'),('stucco plaster','putz'),('granite','granit_poliert'),
 ('marble','marmor'),('sandstone','sandstein'),('brick','ziegel'),('tile ceramic','keramik'),('plank wood','holz_alt'),('bark','rinde'),('carpet rug','teppich'),('velvet','samt'),('silk','seide'),('curtain drape cloth banner','baumwolle'),('leather','leder_abgenutzt'),
 ('snow','schnee'),('_ice icewall iceberg','eis'),('mud','schlamm'),('gravel','kies'),('sand','sand'),('grass','gras'),('moss','moos'),('dirt soil ground','erde'),('cliff rock stone statue pillar column','fels'),('grate steel iron beam girder vent basemetal metal pipe tube duct','stahl_benutzt'),('cable','kabel'),('rubber','gummi'),('panel console trim door','pulverlack')]
WEATHERED={'lack_verwittert','rost','patina','holz_alt','holz_aussen','lehmputz','beton','putz','rumpf','fels','sandstein','ziegel'}
def catalogue(ident,k,named=False,floor=False,wall=False,bright=1.):
    m=CATALOGUE[ident]
    if m['metallic'] and bright<.59 and not named: ident='lack_verwittert'; m=CATALOGUE[ident]     # bare metal starts at 180 of 255, a worn one a little lower
    a=m['roughness']; reach=.2 if ident in WEATHERED else .1; s=a['start']; r=[min(a['max'],s+reach),max(a['min'],s-reach)]; r=[s+(r[0]-s)*.6,s+(r[1]-s)*.6]
    if not named and floor: r=[max(r[0],.40),max(r[1],.34)]
    if not named and wall: r=[max(r[0],.58),max(r[1],.50)]
    k=dict(k); k['rough']=tuple(r); k['metal']=(float(m['metallic']),)*2; return ident,k
def name_of(p):
    f=p.lower().split('/')[-1]
    for text in(f,p.lower()):
        for w,i in NAMES:
            if any(x in text for x in w.split()): return i
def kind(p,own):
    low=p.lower()
    for k,v in own.items():
        if k.lower() in low and isinstance(v,str) and v in CATALOGUE: return '='+v,kind(p,{})[1]
        if k.lower() in low: return (v,dict(KINDS[v])) if isinstance(v,str) else (v.get('kind','other'),{**KINDS[v.get('kind','other')],**{a:b for a,b in v.items() if a!='kind'}})
    f=low.split('/')[-1]
    for text in(f,low):
        for w,k in WORDS:
            if any(x in text for x in w.split()): return k,dict(KINDS[k])
    return 'other',dict(KINDS['other'])
def blur(a,s): return nd.gaussian_filter(a,s,mode='wrap') if s>0 else a
def noise(h,w,scale,seed): n=blur(np.random.default_rng(seed).standard_normal((h,w)),scale); return n/(n.std()+1e-9)
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
own_kinds=set(); said={}
def find(root,rel):
    for q in(rel,rel.lower()):
        for e in('.jpg','.tga','.png'):
            if os.path.exists(f'{root}/{q}{e}'): return f'{root}/{q}{e}'
def make(root,rel,out,k,seed,name=''):
    n='rendmd/'+out.replace('\\','/').split('/rendmd/')[-1]+'/'+rel+'_rmo'
    if len(n)>63: print('  the game cuts names at 63 letters, it will not find this one (use a shorter folder name):',n)
    f=find(root,rel)
    if not f: return 0
    im=Image.open(f).convert('RGB'); w,h=im.size
    if min(w,h)<16: return 0
    up=max(1,min(4,512//min(w,h))) if min(w,h)<512 else 1; W,H=min(w*up,1024),min(h*up,1024)
    im=im.resize((W,H),Image.LANCZOS); L=(np.asarray(im,np.float32)/255)@np.array([.2126,.7152,.0722],np.float32)
    floor=any(x in rel.lower() for x in('floor','walkway','tile')); wall=not floor and any(x in rel.lower() for x in('wall','ceil','panel','column','pillar')); bright=float(np.median(np.asarray(im,np.float32).max(2)))/255; ident=name
    if name.startswith('='): ident,k=catalogue(name[1:],k,True)
    elif name in KINDS and name_of(rel) and name not in own_kinds: ident,k=catalogue(name_of(rel),k,False,floor,wall,bright)
    elif k['metal'][0]>.5 and bright<.59: ident,k=catalogue('stahl_benutzt',k,False,floor,wall,bright)
    said[rel]=ident
    glow=np.zeros((H,W),np.float32); g=find(root,rel+'_glow')
    if g: glow=np.asarray(Image.open(g).convert('RGB').resize((W,H),Image.LANCZOS),np.float32).max(2)/255
    lit=smooth(.12,.5,blur(glow,1.0)); ro,me=k['rough'],k['metal']
    # light strips painted on a texture are flat: out of the picture before height is read from it
    base=np.where(lit>.05,blur(L*(1-lit),6)/np.maximum(blur(1-lit,6),.05),L)
    s=min(W,H)/1024
    if k.get('smooth'): base=blur(base,k['smooth']*s)      # painted grain is colour, no relief: a flat sheet stays flat, its joints stay
    med=blur(base,24*s); lo,hi=np.percentile(blur(base,3*s),[8,92]); t=smooth(lo,hi,blur(base,2.0*s)) if hi-lo>.035 else np.full_like(L,.5)
    sd=(blur((base-med)**2,24*s)**.5)+.02; fine=(base-blur(base,2.2*s))/sd; mid=(blur(base,1.2*s)-blur(base,9*s))/sd
    clo=nd.grey_closing(blur(base,.7),size=(max(3,int(13*s)|1),)*2,mode='wrap'); dark=np.clip((clo-blur(base,.7))/(sd*1.6+.02),0,1.5)  # thin and darker than both sides: a joint
    grain=noise(H,W,.8,seed*3+1)*.5+noise(H,W,2.2,seed*3+2)*.5
    hgt=(k['bump']*(np.clip(fine,-2,2)*.10+np.clip(mid,-2,2)*.32)-k['groove']*dark*.95+k['detail']*grain*.05)*(1-lit)
    gy=(np.roll(hgt,-1,0)-np.roll(hgt,1,0))*.5; gx=(np.roll(hgt,-1,1)-np.roll(hgt,1,1))*.5; n=np.dstack([-gx*.62,gy*.62,np.ones_like(gx)]); n/=np.linalg.norm(n,axis=2,keepdims=True)
    sm=noise(H,W,26*s+2,seed*3+11)*.6+nd.gaussian_filter(np.random.default_rng(seed*3+12).standard_normal((H,W)),(3*s+.6,44*s+4),mode='wrap'); sm/=sm.std(); smudge=noise(H,W,7*s+1,seed*3+13)
    r=ro[0]+(ro[1]-ro[0])*t+k['wear']*(.55*np.clip(sm,-2,2)+.30*np.clip(smudge,-2,2))+np.clip(-fine,0,2)*.03+dark*.28; r=np.clip(r,.045,1)*(1-lit)+.28*lit
    m=np.where((me[0]+me[1])*.5>.5,1.,0.)*(1-lit)*(dark<.6); ao=np.clip(1-dark*.55-np.clip(blur(hgt,5*s)-hgt,0,1)*.30,.25,1)*(1-lit)+lit
    o=f'{out}/{rel}'; os.makedirs(os.path.dirname(o),exist_ok=True)
    Image.fromarray(((n*.5+.5)*255+.5).clip(0,255).astype('uint8')).save(o+'_n.jpg',quality=91,subsampling=0)
    Image.fromarray((np.dstack([r,m,ao])*255+.5).clip(0,255).astype('uint8')).save(o+'_rmo.jpg',quality=84,subsampling=0)
    return os.path.getsize(o+'_n.jpg')+os.path.getsize(o+'_rmo.jpg')
if __name__=='__main__':
    root,lst,out=sys.argv[1:4]; own=json.load(open(sys.argv[4])).get('materials',{}) if len(sys.argv)>4 else {}; tot=n=0
    own_kinds|={v if isinstance(v,str) else v.get('kind','other') for v in own.values()}
    for i,rel in enumerate(json.load(open(lst))):
        if not rel.lower().startswith(('textures/','models/map_objects/')): continue
        name,k=kind(rel,own); b=make(root,rel,out,k,i,name); tot+=b; n+=b>0
        print('  %-9s %-16s %s%s'%(name.lstrip('='),said.get(rel,''),rel,'' if b else '   (no picture, or too small)'))
    print('materials for %d textures, %.1f MB'%(n,tot/1e6))
