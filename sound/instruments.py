"""Quartz modes, glass reeds, tensioned metal, granular and electromagnetic voices."""
from console import *

def crystal(at,n,amp=.15,decay=1.4,pan=0,soft=.18,order=0,room=.38):
    f=pitch(n)
    t=time(decay*1.88+.013)
    # Uncut quartz is inharmonic. The same ratios approach whole
    # numbers over the course of the film.
    modes=np.array([1,2.004,2.768,4.101,5.418,7.81,10.981,14.02,17.67])
    modes+=(np.round(modes)-modes)*order
    raw=np.zeros_like(t)
    for i,ratio in enumerate(modes):
        if f*ratio>15900:break
        dur=decay/(1+.237*i)
        weight=[.729,.481,.285,.238,.219,.142,.12,.072,.048][i]
        drift=.013*sin(TAU*t*(2.741+.28*i))+.00084*sin(TAU*t*11)
        fm=(.121+.092*i)*exp(-t*32)*sin(TAU*f*t*(1.429+i*.041))
        off=1+rng.uniform(-.00056,.00054)*(1-order*.72)
        phase=TAU*ratio*f*off*t+drift+fm
        raw+=weight*exp(-t*(3.72/dur))*sin(phase)*exp(-i*soft*.37)
    raw*=ads(t,.00064+soft*.024,min(.082,decay*.24))
    add(at,raw,amp,pan,"glass",.31,room*1.341)

def reed(at,n,amp=.105,duration=1.,pan=0,tone=.7,echo=.4):
    # Tuned phase modulation. An increasingly soft hammer becomes a
    # smooth electronic carrier. Dotted after-images are band-limited.
    f=pitch(n)
    t=time(duration)
    env=exp(-t*3.37/duration)*ads(t,.0023,.041)
    mod=exp(-t*9.3/duration)*(2.39*tone+.074)
    wave=TAU*t*f+.032*sin(TAU*t*(3.1+f*.0028))
    raw=sin(wave+mod*sin(2.005*wave+.32))
    raw+=.225*sin(2.0037*wave+.74*mod*sin(1.5*wave)+.97)
    raw+=.103*sin(3.014*wave+.12)*exp(-t*7.4/duration)
    raw*=env
    add(at,raw,amp,pan,"voice",.076,.389)
    if echo:
        cloud=filt(raw,2950,"low")
        add(at+.375,cloud,amp*.453*echo,-.62*pan-.21,"voice",0,.251)
        add(at+.626,cloud,amp*.247*echo,.7*pan+.13,"voice",.19,.34)

def veil(at,dur,notes,amp=.097,attack=.587,release=.691,brightness=.58,drift=0):
    # Two small detuned bowed ensembles. Vibrato, formant and sweep are
    # independent for every voice. No sampled instrumental material.
    t=time(dur)
    for i,n in enumerate(notes):
        f=pitch(n)
        target=drift if np.isscalar(drift) else drift[i]
        rate=rng.uniform(.19,.45)
        phi=rng.uniform(-pi,pi)
        a=amp*(1-.043*i)/len(notes)**.446
        for sign in (-1,1):
            warp=1.04*rng.uniform(.6,1.41)
            attack_i=attack*rng.uniform(.73,1.33)
            env=ads(t,attack_i,release*warp)
            env*=.84+.16*sin(TAU*rate*t+phi+.47*sign)
            phase=TAU*t*f*(1+sign*.00179*warp)
            phase+=.276*sin(TAU*(rate*1.29)*t+phi)+.057*sin(TAU*t*4.26+sign*phi)
            if target:
                bend=smooth(.41,.93,t/dur)
                phase+=TAU*np.cumsum(bend*(pitch(n+target)-f))/SR
            pressure=.61+.28*sin(TAU*.214*t+phi)+.15*sin(3.41*t+phi)
            wave=sin(phase+.078*pressure*sin(phase*3.001))
            wave+=brightness*(.542*sin(phase*2+.38)+.22*sin(phase*3+.21)*pressure)
            wave+=brightness**2*(.22*sin(4.003*phase+1.2)+.123*sin(5.003*phase-.32))*pressure
            wave+=brightness**3*(.106*sin(7.001*phase-.68)+.079*sin(9.0013*phase+.62))*pressure
            add(at,wave*env,a*.619,.36*sign+.258*sin(i*4.83),"harmony",.06,.324)

def root(at,n,dur,amp=.22,attack=.047,release=.27,edge=.31,bend=None,pulse=.0):
    t=time(dur)
    f=pitch(n)
    hz=f
    if bend is not None:hz=f+(pitch(bend)-f)*smooth(.54,.965,t/dur)
    phase=TAU*(np.cumsum(hz)/SR if np.ndim(hz) else hz*t)
    phase+=.07*sin(t*3.1)+.31*(1-exp(-t*41))
    pressure=.31+.69*exp(-t*6.11/dur)
    carrier=sin(phase)+edge*(sin(phase*2-.14)*.76+.24*sin(phase*3.002+.54))
    carrier+=edge*pressure*(.241*sin(5*phase+.74)+.122*sin(7*phase-.8)+.078*sin(9*phase))
    x=np.tanh(carrier*(1+edge*.74))
    x*=ads(t,attack,min(release,dur*.5))
    if pulse:x*=1-pulse*(.5+.5*cos(TAU*(t*2+.031*sin(7*t))))**5
    add(at,x,amp,0,"root",0,0)

def tick(at,amp=.04,pan=0,dur=.028,f=5127,wood=.25,bus="detail"):
    t=time(dur)
    freq=TAU*f*t
    raw=.49*sin(freq+1.77*(1-exp(-t*800)))+.39*sin(freq*1.419+.7)
    raw+=wood*sin(freq*.371+.53)*exp(-t*67)
    raw+=band(t,2260,min(17200,1.55*f+3100))*.92
    add(at,raw*exp(-t*6.9/dur)*ads(t,.000168,min(dur*.29,.0041)),amp,pan,bus,.262,.129)

def pressure(at,n=30,amp=.25,tail=.66,edge=.36,pan=0):
    # A damped membrane with an independent industrial contact.
    t=time(tail)
    f=pitch(n)
    p=TAU*f*(t+(.0182+.006*edge)*(1-exp(-121*t))+.012*(1-exp(-21*t)))
    body=sin(p)+.16*sin(2.011*p-.17)+edge*.29*sin(3.063*p+.49)*exp(-t*29)
    body=np.tanh(1.3*body)
    body*=ads(t,.00137,.041)*exp(-5.51*t/tail)
    add(at,body,amp,0,"body",0,.012)
    strike=band(t,183,1301+3200*edge)
    transient=exp(-151*t)*strike+sin(4741*t**.91)*exp(-253*t)*.35
    add(at,transient*ads(t,.00034,.012),amp*edge,pan,"body",.22,.07)

def mechanism(at,amp=.18,pan=0,pitchscale=1,dry=.34,clamp=True):
    # Tool stroke, four near-simultaneous mode groups, then a different
    # response of the mounting plate as the mechanism seats.
    t=time(.266/pitchscale)
    s=t*pitchscale
    noise=band(t,380*pitchscale,6400)
    raw=np.zeros_like(t)
    for f,w,tau in [(237,.342,.026),(587,.247,.019),(779,.165,.031),(1471,.257,.041),
                    (2287,.175,.019),(3266,.224,.033),(5260,.128,.014)]:
        ang=TAU*f*s*rng.uniform(.947,1.046)
        raw+=w*sin(ang+.13*noise)*exp(-s/tau*(1+.6*dry))
    raw+=1.083*noise*exp(-s*137)
    add(at,raw*ads(t,.00047,.014),amp,pan,"body",.188,.104)
    if clamp:
        gap=rng.uniform(.0073,.0191)/pitchscale
        spring=sin(7830*s+1.17*noise)*exp(-s*114)+.62*noise*exp(-s*174)
        add(at+gap,spring*ads(t,.00019,.004),amp*.51,pan-.083,"detail",.199,.072)
        tick(at-.0088,amp*.226,pan+.141,rng.uniform(.011,.028),rng.uniform(3900,7080))

def crack(at,amp=.19,pan=.0,big=0):
    # Cascading short shear events. A new crack uses a different family
    # of bands so the onset has shape even on small loudspeakers.
    for i in range(7+int(26*big)):
        p=rng.random()
        dt=rng.exponential(.019+.013*big) if i else 0
        dur=rng.uniform(.0037,.038)*(.63+1.23*big)
        t=time(dur)
        freq=rng.uniform(1640,7640)
        out=band(t,freq*.55,min(16800,freq*2.15))
        out+=.53*sin(TAU*t*freq+2.16*sin(TAU*t*freq*.312))
        env=ads(t,.000093,.001)*exp(-t*6.21/dur)
        add(at+dt,out*env,amp*(.86 if i==0 else .147+.41*p),pan+rng.normal()*.24,"detail",.427,.291)
    if big:
        t=time(.59)
        x=band(t,89,973)
        g=band(t,2440,7860)
        raw=(x*exp(-t*17.32)+g*exp(-t*56.34))*ads(t,.00041,.05)
        add(at,raw,amp*1.51,0,"body",.224,.12)
        pressure(at,30,.441,.934,.76)

def spray(at,dur,count,amp=.032,flow=0,kind=0,pan=0,width=.99):
    # A cloud of grains read from a struck glass tone and a noisy
    # contact microphone. Count, travel direction and pitch are separate.
    for _ in range(count):
        u=rng.random()
        if flow<0:u=u**(1+abs(flow))
        if flow>0:u=1-(1-u)**(1+flow)
        pos=rng.uniform(-1,1)
        size=rng.uniform(.0028,.061)
        t=time(size)
        scale=rng.uniform(.68,1.24)
        f=(rng.choice([932,1141,1476,2317,3215,5543,6982])*scale if kind==0
           else pitch(rng.choice([66,73,80,85,90,97,102]))*rng.uniform(.993,1.007))
        ph=TAU*f*t
        grain=sin(ph+1.691*sin(ph*1.657)*exp(-81*t))
        grain+=.61*sin(ph*1.812)+.369*rng.normal(size=len(t))
        env=exp(-t*5.83/size)*ads(t,.00066 if kind==0 else size*.1,size*.12)
        level=(.34+.66*sin(pi*u)**.47)*scale*(.18+1.01*rng.random()**3)
        add(at+dur*u,grain*env,amp*level,pan+width*pos,"detail",.155,.174)

