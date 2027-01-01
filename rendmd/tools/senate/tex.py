# pictures of the Senate: colour, height (-> normal), roughness/metal/cavity. Everything drawn here, except what comes from the Blender file
import numpy as np, os
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter as G, distance_transform_edt as DT
O='/tmp/sen/out/textures/senate/'; M='/tmp/sen/out/rendmd/senate_ep1/textures/senate/'
os.makedirs(O,exist_ok=True); os.makedirs(M,exist_ok=True); R=np.random.default_rng(7)
def noise(h,w,s,wrap=True): a=G(R.standard_normal((h,w)),s,mode='wrap' if wrap else 'reflect'); return (a-a.mean())/a.std()
def maze(h,w,p):       # brain coral: noise of one wavelength, cut at its middle
    f=np.hypot(*np.meshgrid(np.fft.fftfreq(w),np.fft.fftfreq(h))); F=np.fft.fft2(R.standard_normal((h,w)))*np.exp(-((f-1/p)/(.11/p))**2); a=np.fft.ifft2(F).real; a/=a.std(); return 1/(1+np.exp(-a*3.2))
def save(name,col,hgt,rough,metal,px=1.,cav=None,glow=None,q=93):
    h,w=hgt.shape; col=np.clip(col,0,255).astype(np.uint8); Image.fromarray(col).save(O+name+'.jpg',quality=q)
    gy=(np.roll(hgt,-1,0)-np.roll(hgt,1,0))*.5*px; gx=(np.roll(hgt,-1,1)-np.roll(hgt,1,1))*.5*px; n=np.stack([-gx,gy,np.ones_like(hgt)],2); n/=np.linalg.norm(n,axis=2,keepdims=True)
    Image.fromarray((n*127.5+127.5).round().astype(np.uint8)).save(M+name+'_n.jpg',quality=95)
    if cav is None: d=hgt-G(hgt,6); cav=np.clip(1+d*.35,.35,1)
    b=np.broadcast_to; Image.fromarray((np.stack([b(rough,(h,w)),b(metal,(h,w)),cav],2)*255).clip(0,255).astype(np.uint8)).save(M+name+'_rmo.jpg',quality=92)
    if glow is not None: Image.fromarray(np.clip(glow,0,255).astype(np.uint8)).save(O+name+'_glow.jpg',quality=q)
def mask(w,h,draw,ss=2):
    m=Image.new('L',(w*ss,h*ss)); draw(ImageDraw.Draw(m),ss); return np.asarray(m.resize((w,h),Image.LANCZOS),float)/255
STEEL=np.array([122,124,138.]); DARK=np.array([60,62,72.]); BLACK=np.array([25,25,29.])
if __name__=='__main__':
    # ---- pod atlas 2048 x 2048. rows of the shell: see podgeo.py (v in px)
    W=2048; px=6.87                                   # px per unit; u = angle 0..180 over the width (both sides alike)
    col=np.ones((W,W,3))*STEEL; hg=np.zeros((W,W)); ro=np.full((W,W),.42); me=np.zeros((W,W))
    A=lambda d:d/180*W                                # degrees to px
    # outer shell, 0..800: from under the strip (0) to the lip. band of maze between 172 and 430
    yb0,yb1=172,430
    def band(d,s):
        d.polygon([(A(a)*s,y*s) for a,y in [(21.5,yb0+8),(20,yb0+30),(22.5,yb1-34),(27,yb1),(96,yb1),(99,yb1-20),(99,yb0+88),(62,yb0+88),(56,yb0+80),(53,yb0+14),(51,yb0)]],fill=255)
        d.polygon([(A(a)*s,y*s) for a,y in [(124,yb0+20),(126,yb1),(172,yb1),(170,yb0+96),(150,yb0+96),(147,yb0+20)]],fill=255)
    m=mask(W,W,band); inn=DT(m>.5); dep=-np.clip(inn/5,0,1)*2.2; mz=maze(W,W,23)
    hg+=dep+m*np.clip((inn-9)/10,0,1)*mz*3.4; col=col*(1-m[...,None])+(BLACK*(.75+.55*mz[...,None]))*m[...,None]; ro=ro*(1-m)+m*.5
    def line(d,s,w=3,f=255):
        for a in (19,47,74,101,123,150): d.line([(A(a)*s,440*s),(A(a)*s,800*s)],fill=f,width=w*s)
        for a in (14.2,): d.line([(A(a)*s,40*s),(A(a)*s,800*s)],fill=f,width=w*s)
        d.line([(0,160*s),(A(54)*s,160*s),(A(57)*s,250*s),(W*s,250*s)],fill=0,width=w*s)
        d.line([(0,448*s),(W*s,448*s)],fill=f,width=w*s); d.line([(0,640*s),(W*s,640*s)],fill=f,width=w*s)
        d.line([(A(54)*s,62*s),(A(54)*s,158*s)],fill=f,width=w*s)
    l=mask(W,W,line); hg-=l*1.7; col*=(1-.45*l[...,None])
    # darker plates at the prow
    p=mask(W,W,lambda d,s:d.rectangle([0,40*s,A(14)*s,800*s],fill=255)); col=col*(1-p[...,None]*.33)
    # inside wall 800..1240 (62 units at 2048/194 px): slats in a frame, seats get their own piece
    y0,y1=806,1236; col[800:1240]=DARK*1.1
    def slat(d,s):
        for a0,a1 in ((24,62),(65,104),(167,180)):
            for k in range(9): d.rounded_rectangle([A(a0)*s,(840+k*40)*s,A(a1)*s,(840+k*40+21)*s],radius=9*s,fill=255)
    sl=mask(W,W,slat); hg+=sl*2.4; fr=mask(W,W,lambda d,s:[d.rectangle([A(a0-1)*s,826*s,A(a1+1)*s,1216*s],outline=255,width=4*s) for a0,a1 in((24,62),(65,104),(167,181))]); hg-=fr*2
    glow=np.zeros((W,W,3)); g=G(sl,1.5)*.85+G(sl,13)*.35; glow=g[...,None]*np.array([255,226,178.]); col=col*(1-sl[...,None])+sl[...,None]*np.array([190,180,160.])
    # floor 0..640 x 1290..1930, underside 660..1300, console side 1320..1920 x 1290..1690, leather 1320..1700 x 1720..2030, cylinder 1720..2040 x 1700..2040
    yy,xx=np.mgrid[0:640,0:640]; rr=np.hypot(xx-320,yy-320)/320; an=np.degrees(np.arctan2(yy-320,xx-320)); f=np.zeros((640,640)); c=np.ones((640,640,3))*DARK*.78
    for q,d_ in((.62,2.),(.9,2.)): f-=np.exp(-((rr-q)*320/2.2)**2)*d_
    f-=np.exp(-(((an%60)-30)*rr*320/57/1.6)**2)*(rr>.62)*(rr<.9)*1.5; c*=np.where(rr<.62,1.18,1)[...,None]; grid=((xx//8+yy//8)%2)*.25*(rr<.6); hg[1290:1930,:640]=f+grid; col[1290:1930,:640]=c; ro[1290:1930,:640]=.72
    f=np.zeros((640,640)); c=np.ones((640,640,3))*DARK*.62
    for q in(.3,.55,.8): f-=np.exp(-((rr-q)*320/2.5)**2)*2.5
    f-=np.exp(-(((an%45)-22.5)*rr*320/57/1.8)**2)*(rr>.3)*2; hg[1290:1930,660:1300]=f; col[1290:1930,660:1300]=c; ro[1290:1930,660:1300]=.6
    # console side: swept panel lines
    def cs(d,s):
        o=lambda x,y:((1320+x)*s,(1290+y)*s); d.line([o(0,300),o(200,250),o(330,120),o(420,0)],fill=255,width=4*s); d.line([o(470,0),o(480,400)],fill=255,width=4*s); d.line([o(520,0),o(530,400)],fill=255,width=4*s); d.arc([*o(40,60),*o(130,150)],0,360,fill=255,width=4*s)
    k=mask(W,W,cs); hg-=k*1.8; col*=(1-.4*k[...,None]); col[1290:1690,1320:1920]*=.82
    # leather, three cushions side by side
    lw,lh=380,310; n=noise(lh,lw,2.2)*.35+noise(lh,lw,5)*.3; x=np.arange(lw)/lw*3; seam=np.abs((x%1)-.5)*2; puff=-np.clip((seam-.86)/.14,0,1)**2*5; yq=np.arange(lh)/lh; py=-np.clip((np.abs(yq-.62)-.0)/-.03+1,0,1)*4
    hg[1720:2030,1320:1700]=n+puff[None]+py[:,None]; col[1720:2030,1320:1700]=np.array([30,30,34.])*(1+.10*n[...,None])*np.where(seam>.95,.5,1)[None,:,None]; ro[1720:2030,1320:1700]=.5
    # engine cylinder: side 1720..2040 x 1700..1960, black foot, top cap by plain steel
    b=np.zeros((260,320)); q=np.ones((260,320,3))*STEEL*.9; yc=np.arange(260); b-=np.exp(-((yc-52)/2.)**2)[:,None]*2.5; b-=np.exp(-((yc-214)/2.)**2)[:,None]*1.5; q[:50]=BLACK*1.1; hg[1700:1960,1720:2040]=b; col[1700:1960,1720:2040]=q
    dirt=noise(W,W,40)*.026+noise(W,W,7)*.016; col*=(1+dirt[...,None]); ro=np.clip(ro+noise(W,W,22)*.045+noise(W,W,3)*.012,.25,.9)
    save('pod',col,hg,ro,me,px=.62,glow=glow)
    small=Image.open(O+'pod.jpg')
    # ---- steel of the wall: long ledges with seams, tiles 512 = 256 units
    w=1024; c=np.ones((w,w,3))*np.array([74,80,94.]); h=np.zeros((w,w)); x=np.arange(w)
    for k in range(4): h-=np.exp(-((x-(k*256+40))/1.6)**2)[None]*2
    for y in(6,250,506,762): h-=np.exp(-((x-y)/2.)**2)[:,None]*1.5
    h+=mask(w,w,lambda d,s:[d.rounded_rectangle([(k*256+70)*s,(y+40)*s,(k*256+230)*s,(y+190)*s],radius=12*s,outline=255,width=5*s) for k in range(4) for y in(256,)])*1.3
    br=G(R.standard_normal((w,w)),(.6,22),mode='wrap'); br/=br.std(); c*=(1+br[...,None]*.03+noise(w,w,30)[...,None]*.05); save('wall',c,h+br*.05,np.clip(.5+noise(w,w,18)*.05,.3,.8),0.,px=.6)
    # housing under a pod: panels, two small red lamps
    c=np.ones((w,w,3))*np.array([46,49,58.]); h=np.zeros((w,w)); pa=mask(w,w,lambda d,s:[d.rounded_rectangle([x0*s,y0_*s,x1*s,y1_*s],radius=14*s,fill=255) for x0,y0_,x1,y1_ in((60,80,480,430),(544,80,964,430),(60,500,330,940),(390,500,634,940),(694,500,964,940))]); h+=np.clip(DT(pa>.5)/7,0,1)*2.5; c*=(1+.22*pa[...,None])
    red=mask(w,w,lambda d,s:[d.rounded_rectangle([x0*s,560*s,(x0+40)*s,590*s],radius=8*s,fill=255) for x0 in(240,744)]); c=c*(1-red[...,None])+red[...,None]*np.array([150,40,30]); c*=(1+noise(w,w,26)[...,None]*.06)
    save('housing',c,h,np.clip(.52+noise(w,w,18)*.05,.3,.8),0.,px=.6,glow=(red*.9+G(red,10)*.5)[...,None]*np.array([255,62,34.]))
    # door behind a pod: grey panel
    c=np.ones((512,512,3))*np.array([120,122,130.]); h=np.zeros((512,512)); pa=mask(512,512,lambda d,s:[d.rounded_rectangle([a*s,b_*s,e*s,f_*s],radius=10*s,fill=255) for a,b_,e,f_ in((36,60,240,490),(272,60,476,490))]); h+=np.clip(DT(pa>.5)/5,0,1)*2; c*=(1-.12*pa[...,None])*(1+noise(512,512,20)[...,None]*.04); save('door',c,h,.5,0.,px=.7)
    # floor: dark polished stone-steel, tile 512 units
    c=np.ones((w,w,3))*np.array([40,43,50.]); h=np.zeros((w,w)); c*=(1+noise(w,w,60)[...,None]*.07+noise(w,w,4)[...,None]*.03); save('floor',c,h+noise(w,w,3)*.03,np.clip(.54+noise(w,w,30)*.05,.42,.7),0.,px=.5)
    c=np.ones((512,512,3))*np.array([88,36,38.]); wv=(np.sin(np.arange(512)*np.pi/4)[None]*np.sin(np.arange(512)*np.pi/4)[:,None])*.4; c*=(1+noise(512,512,40)[...,None]*.06+wv[...,None]*.12); save('carpet',c,wv+noise(512,512,1.2)*.15,.93,0.,px=.8)
    c=np.ones((512,512,3))*np.array([58,61,72.]); h=np.zeros((512,512)); h-=np.exp(-((np.arange(512)-4)/1.8)**2)[:,None]*2; c*=(1+noise(512,512,40)[...,None]*.05); save('column',c,h,np.clip(.46+noise(512,512,20)*.05,.36,.6),0.,px=.6)
    # enamel of the egg and the saucer, its seams are real ones now
    c=np.ones((w,w,3))*np.array([128,126,140.]); c*=(1+noise(w,w,60)[...,None]*.018+noise(w,w,2.)[...,None]*.005); save('dome',c,np.zeros((w,w)),.29,0.,px=.3)
    c=np.ones((256,256,3)); save('emblem',c*[70,70,82],np.zeros((256,256)),.30,0.,px=.3); save('trim',c*[46,47,56],np.zeros((256,256)),.38,0.,px=.3); save('inlay',c*[30,31,37],noise(256,256,1.4)*.15,.5,0.,px=.4); save('panel',c*(np.array([66,68,80.])*(1+noise(256,256,14)[...,None]*.03)),noise(256,256,2)*.03,.48,0.,px=.3)
    n=noise(256,256,2.2)*.35+noise(256,256,5)*.3; save('leather',np.array([34,34,39.])*(1+.10*n[...,None]),n*1.2,.5,0.,px=.6)
    # relief on the dome: a round plate, rays and a tall blade in the middle. Of our own
    yy,xx=(np.mgrid[0:512,0:512]-255.5)/256; yy=yy-.10; r_=np.hypot(xx,yy); t=np.degrees(np.arctan2(xx,-yy)); h=np.zeros((512,512)); dk=np.zeros((512,512))
    def up(m,z,s_=1.3): global h_; return G(m.astype(float),s_)*z
    wheel=(r_<.50)&(r_>.25)&(np.abs(t)<128); teeth=(np.cos(np.radians(t*15))>-.1)&(r_<.58)&(r_>.45)&(np.abs(t)<128); w_=wheel|teeth; h+=up(w_,4); hub=r_<.20; h+=up(hub,5); h+=up(r_<.11,-3); h+=up(r_<.06,4)
    bl=(np.abs(xx)<.115*(1-np.clip((-yy-.05)/.93,0,1))**.8)&(yy<.05)&(yy>-.95); h+=up(bl,6); arm=(np.abs(yy-.16-.42*np.abs(xx)**2)<.085*(1.1-np.abs(xx)))&(np.abs(xx)<.82); h+=up(arm,5); leg=(np.abs(xx)<.10*(1-np.clip((yy-.1)/.55,0,1)))&(yy>.1)&(yy<.66); h+=up(leg,5)
    sym=w_|hub|bl|arm|leg; rim_=np.hypot(xx,yy+.10); h+=np.exp(-((rim_-.955)*34)**2)*3
    c=np.ones((512,512,3))*np.array([112,111,124.])*np.where(G(sym.astype(float),1.2)>.5,1.18,.74)[...,None]; save('relief',c,h,.34,0.,px=.9)
    # roof
    c=np.ones((w,w,3))*np.array([60,65,78.]); h=np.zeros((w,w)); 
    for k in range(0,w,128): h-=np.exp(-((x-k-8)/2.)**2)[None]*2; h-=np.exp(-((x-k-8)/2.)**2)[:,None]*2
    c*=(1+noise(w,w,30)[...,None]*.05); save('roof',c,h,.6,0.,px=.6)
    # lights
    def flat(n,c,g): Image.fromarray(np.full((32,32,3),c,np.uint8)).save(O+n+'.jpg',quality=95); Image.fromarray(np.clip(g,0,255).astype(np.uint8)).save(O+n+'_glow.jpg',quality=95)
    v=np.linspace(-1,1,64)[:,None]; s=np.exp(-(v*.9)**4); flat('strip',(210,214,225),np.repeat((s*np.array([232,238,255.]))[:,None],16,1)); flat('lamp',(225,225,220),np.full((16,16,3),(255,246,226))); flat('lamp_yellow',(210,180,110),np.full((16,16,3),(255,206,118))); flat('lamp_orange',(200,110,50),np.full((16,16,3),(255,128,44))); flat('dot_blue',(90,120,200),np.full((16,16,3),(96,140,255)))
    # warm windows of the column: panes one over the other. 64 x 256 = four panes
    pg=mask(64,256,lambda d,s:[d.rectangle([5*s,(k*64+4)*s,58*s,(k*64+59)*s],fill=255) for k in range(4)]); var=np.repeat(np.repeat(np.array([1,.86,.95,.78])[:,None],64,0),64,1); warm=pg*var*(1-.25*np.abs(np.linspace(-1,1,64))[None]); Image.fromarray((warm[...,None]*np.array([190,150,96])+14).astype(np.uint8)).save(O+'window.jpg',quality=94); Image.fromarray((warm[...,None]*np.array([255,186,104])).astype(np.uint8)).save(O+'window_glow.jpg',quality=94)
    gold=np.clip(mask(256,32,lambda d,s:[d.rectangle([(k*16+1)*s,4*s,(k*16+14)*s,27*s],fill=255) for k in range(16)]),0,1); Image.fromarray((gold[...,None]*np.array([190,150,90])+14).astype(np.uint8)).save(O+'gold.jpg',quality=94); Image.fromarray((gold[...,None]*np.array([255,190,96])).astype(np.uint8)).save(O+'gold_glow.jpg',quality=94)
    # screens: rows of made-up writing and graphs in blue
    im=Image.new('RGB',(512,256),(3,5,14)); d=ImageDraw.Draw(im)
    for k in range(4):
        x0=k*128+6; d.rectangle([x0,6,x0+116,250],outline=(50,80,190)); q=R.integers(0,3)
        for y in range(18,240,9):
            if R.random()<.8: d.rectangle([x0+8,y,x0+8+R.integers(12,58),y+4],fill=tuple(int(v*R.uniform(.5,1)) for v in(110,150,255)))
        if k%2: d.ellipse([x0+66,30,x0+110,74],outline=(150,190,255),width=3); d.ellipse([x0+78,42,x0+98,62],fill=(220,120,210)); [d.line([x0+68+i*6,200,x0+68+i*6,200-int(R.integers(10,80))],fill=(120,170,255),width=4) for i in range(7)]
        else: [d.rectangle([x0+70+(i%3)*14,90+(i//3)*14,x0+80+(i%3)*14,100+(i//3)*14],fill=[(90,130,255),(160,110,240),(70,200,230)][int(R.integers(0,3))]) for i in range(24)]
    im.save(O+'screen_glow.jpg',quality=94); Image.fromarray((np.asarray(im)*.35).astype(np.uint8)).save(O+'screen.jpg',quality=92)
    # console of a pod: the lit panel of the Blender file
    a_=Image.open('/tmp/sen/tex/DiffuseColor_Texture_3.png').convert('RGB'); a_.save(O+'console.jpg',quality=94); z=np.asarray(a_,float); lum=z.min(2); g=np.clip((lum-150)/80,0,1); Image.fromarray((g[...,None]*z*np.array([1,.93,.82])).clip(0,255).astype(np.uint8)).save(O+'console_glow.jpg',quality=94)
    print(sum(os.path.getsize(O+f) for f in os.listdir(O))//1024,'KB')
