"""Small offline stereo console and acoustic spaces. All time values are seconds."""
from pathlib import Path
from math import pi
import os
import numpy as np
from scipy import signal, ndimage
from scipy.io.wavfile import write

SR = 48000
END = 53*SR
SIZE = 60*SR
TAU = 2*pi
rng = np.random.default_rng(2249753)
sin,cos,exp = np.sin,np.cos,np.exp
BUS = {name:np.zeros((SIZE,2), dtype=np.float32)
       for name in ("root","harmony","voice","glass","body","detail","air","early","late")}

def time(length):
    return np.arange(round(length*SR),dtype=float)/SR

def pitch(n):
    return 440 * 2**((n-69)/12)

def smooth(a,b,x):
    v=np.clip((x-a)/(b-a),0,1)
    return v*v*(3-2*v)

def curve(x,*keys):
    points,values=zip(*keys)
    return np.interp(x,points,values)

def ads(t,attack,release):
    return smooth(0,attack,t)*smooth(t[-1],t[-1]-release,t)

def rms(x):
    return np.sqrt(np.mean(x*x)+1e-17)

def unit(x):
    return x/(np.abs(x).max()+1e-9)

def filt(x,f,kind="low",order=2):
    return signal.sosfilt(signal.butter(order,f,btype=kind,fs=SR,output="sos"),x,axis=0)

def band(t,low,high):
    a=filt(rng.normal(size=len(t)),[low,high],"band")
    return a/rms(a)*.395

def place(x,p):
    """Equal power panning. Small mineral sounds also use interaural delays."""
    p=np.clip(p,-1,1)
    if x.ndim==2:
        return x*np.sqrt(np.stack((1-p,1+p),axis=-1))
    out=np.column_stack((x*np.sqrt(.5-.5*p),x*np.sqrt(.5+.5*p)))
    if np.ndim(p)==0 and abs(p)>.08:
        delay=round(abs(p)*19)
        channel=int(p<0)
        if delay and delay<len(out):
            out[delay:,channel]=out[:-delay,channel]
            out[:delay,channel]=0
    return out

def add(at,sound,amp=1,pan=0,bus="detail",early=.08,late=.11):
    """Send one sound to its dry bus and to the two shared acoustic spaces."""
    start=round(at*SR)
    if start>=END:return
    out=place(sound,pan)*amp
    stop=min(start+len(out),SIZE)
    if stop<=0:return
    out=out[max(0,-start):stop-start].astype('f')
    sl=slice(max(0,start),stop)
    BUS[bus][sl]+=out
    if early: BUS["early"][sl]+=early*out
    if late: BUS["late"][sl]+=late*out

def chamber(wet,rt,delay,spread,cutoff):
    """Sparse early reflections plus a frequency-dependent diffuse tail."""
    t=time(rt)
    out=np.zeros_like(wet)
    for c in range(2):
        seed=40+int(rt*500)+c
        r=np.random.default_rng(seed)
        ir=np.zeros_like(t)
        t0=delay+.0028*c
        for i in range(26):
            p=round((t0+(.0029+.00017*c)*(i**1.05)+r.uniform(0,.0016))*SR)
            ir[p]+=r.choice((-1,1))*.38*np.exp(-i*.102)
        hit=r.random(len(t)) < np.minimum(.867,.006+12*t**1.86)
        buf=r.normal(size=len(t))*hit
        env=smooth(t0,t0+.063,t)
        for j,(l,h,k) in enumerate([(131,680,1),(640,2950,.87),(2780,cutoff,.57)]):
            a=filt(buf,[l,h],"band",2)*env*exp(-6.91*t/(rt*k))
            ir+=a*((.89 if j==0 else .971)/(np.linalg.norm(a)+1e-9))
        ir=filt(ir,[105,cutoff],"band")
        ir=(ir/(np.linalg.norm(ir)+1e-7)).astype("f")
        x=wet[:,c]*(1-spread)+wet[:,1-c]*spread
        out[:,c]=signal.oaconvolve(x,ir)[:SIZE]
    return out

def save(name,x):
    path=Path("build")/(name+".wav")
    write(path,SR,x.astype("f"))

def bus_master(stems=False):
    """A light touch on the mix bus. Keep stereo action off the sub channel."""
    mix=np.zeros((SIZE,2))
    levels=dict(root=1.,harmony=1.,voice=1.,glass=1.,body=1.,detail=1.,air=1.)
    levels.update({k:float(os.environ.get("MIX_"+k.upper(),v)) for k,v in levels.items()})
    for key,gain in levels.items():
        x=BUS[key]*gain
        if stems:save("stem-"+key,x)
        mix+=x
    a=chamber(BUS["early"],.655,.008,.182,13900)
    b=chamber(BUS["late"],4.23,.037,.316,9980)
    reflections=(a*.456+b*.408)*float(os.environ.get('MIX_SPACE',1))
    if stems:save("stem-space",reflections)
    mix+=reflections
    mix=filt(mix,24,"high",3)
    mid=(mix[:,0]+mix[:,1])*.5
    side=filt((mix[:,0]-mix[:,1])*.5,115,"high")
    mix=np.column_stack((mid+side,mid-side))
    # Gentle tilt and ultrasonic rolloff.
    mix=filt(mix,19800,"low",3)
    mix-=filt(mix,[236,414],"band",2)*.062
    # Slow shared gain riding, no independent L/R dynamics.
    scalar=np.sqrt(np.maximum(1e-16,ndimage.uniform_filter1d(np.mean(mix**2,axis=1),int(.14*SR))))
    curve_gain=1/np.sqrt(1+.606*(scalar/.237)**1.67)
    mix*=curve_gain[:,None]
    # Catch only transient peaks here. The delivery stage sets loudness
    # in a separate pass after listening and checking intersample peaks.
    gain=float(os.environ.get("MIX_TRIM","1.42"))
    mix*=gain
    peaks=np.max(np.abs(mix),axis=1)
    env=ndimage.maximum_filter1d(peaks,int(.043*SR),origin=-int(.009*SR))
    reduction=np.maximum(1,env/.80)
    reduction=ndimage.uniform_filter1d(reduction,int(.017*SR))
    result=mix/reduction[:,None]
    result=np.tanh(result*.98)/.98
    # The last sounding frame is 1589. No ambience survives the cut.
    result[END-960:END]*=smooth(0,1,np.arange(960)[::-1]/959)[:,None]
    result[END:]=0
    save("print",result)
    db=lambda x:20*np.log10(np.abs(x)+1e-10)
    print(f"Peak {db(abs(result).max()):.2f} dBFS, {db(rms(result[:END])):.2f} dB RMS")
    for start,end in [(0,5.733),(5.733,8),(8,13.5),(13.5,18),(18,21.5),(21.5,24),(24,27.5),
                      (27.5,30.5),(30.5,34),(34,37),(37,42),(42,46),(46,49.6),(49.6,53)]:
        a=slice(round(start*SR),round(end*SR))
        x=result[a]
        levels=' '.join(f"{db(rms(BUS[k][a])):4.0f}" for k in BUS)
        print(f"{start:5.2f} {db(rms(x)):6.1f} rms {db(x.max()):5.1f} peak    {levels}")

