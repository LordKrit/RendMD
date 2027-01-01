# sounds made from noise and tones: the hum of a pod, the whirr of a camera droid, the air of the hall with a far murmur of people
import numpy as np,subprocess,os; from scipy.signal import butter,sosfiltfilt,fftconvolve; from scipy.io import wavfile
O='/tmp/sen/out/sound/senate/'; os.makedirs(O,exist_ok=True); R=np.random.default_rng(5); SR=44100
bp=lambda x,a,b,sr=SR:sosfiltfilt(butter(3,[a,b],'band',fs=sr,output='sos'),x)
def loop(x,n,f): w=np.linspace(0,1,f); y=x[:n].copy(); y[:f]=x[:f]*np.sqrt(w)+x[n:n+f]*np.sqrt(1-w); return y
def put(name,x,wav=False,rate='96k'):
    x=x/abs(x).max()*.8; wavfile.write('/tmp/sen/t.wav',SR,(x*32767).astype(np.int16)); subprocess.run(['ffmpeg','-y','-v','error','-i','/tmp/sen/t.wav','-ac','1','-b:a',rate,O+name+'.mp3'],check=True)
    if wav: subprocess.run(['ffmpeg','-y','-v','error','-i','/tmp/sen/t.wav','-ac','1','-ar','22050','-acodec','pcm_s16le','-bitexact',O+name+'.wav'],check=True)
n=SR*8; f=SR; t=np.arange(n+f)/SR
hum=sum(a*np.sin(2*np.pi*q*t+p) for q,a,p in((52,.9,0),(78,.55,1),(104,.5,2),(156,.22,.5),(208,.12,1.7)))*(1+.10*np.sin(2*np.pi*.25*t)); put('pod',loop(hum+bp(R.standard_normal(n+f),90,420)*1.1+bp(R.standard_normal(n+f),700,1600)*.16,n,f),wav=True)
n=SR*6; t=np.arange(n+f)/SR; c=sum(a*np.sin(2*np.pi*q*t*(1)+.9*np.sin(2*np.pi*3*t)) for q,a in((310,.5),(465,.3),(620,.22),(930,.1)))*(1+.25*np.sin(2*np.pi*.5*t)); put('cam',loop(c+bp(R.standard_normal(n+f),1200,3000)*.25,n,f))
# murmur: several hundred voices, each a train of pulses through two moving resonances, then a long echo
n=SR*48; f=SR*3; m=np.zeros(n+f); T=np.arange(n+f)
for v in range(70):
    p=R.uniform(85,210); s=int(R.integers(0,n)); 
    while s<n+f-SR:
        L=int(SR*R.uniform(.09,.26)); k=np.arange(L); ph=np.cumsum(p*(1+.06*np.sin(k/L*3+R.uniform(0,6))))/SR if 0 else p*k/SR; src=(2*(ph%1)-1)+.3*R.standard_normal(L); a,b=R.uniform(300,750),R.uniform(900,2100); y=bp(np.pad(src,200),a*.8,a*1.25)[200:-200]+.5*bp(np.pad(src,200),b*.88,b*1.12)[200:-200]; e=min(L,len(m)-s); m[s:s+e]+=(y*np.hanning(L))[:e]*R.uniform(.3,1); s+=L+int(SR*(R.uniform(.02,.12) if R.random()<.8 else R.uniform(.6,4)))
ir=R.standard_normal(SR*3)*np.exp(-np.arange(SR*3)/SR*2.1); ir=bp(ir,120,2600); w=fftconvolve(m,ir)[:len(m)]; w/=w.std(); air=bp(R.standard_normal(n+f),35,190); air/=air.std(); x=w*.62+.10*m/m.std()+air*.8; x*=1+.18*np.sin(2*np.pi*np.arange(len(x))/SR/16.); put('hall',loop(x,n,f),rate='112k'); print(os.listdir(O),[os.path.getsize(O+q)//1024 for q in os.listdir(O)])
