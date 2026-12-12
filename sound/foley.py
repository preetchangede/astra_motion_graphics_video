"""Close, middle and room microphones, modelled individually on the score clock."""
from studio import *
import sys
r=Reel('objects','current','air','field')
def grit(at,d,amp,low,hi,pan=0,att=.08,rel=.25,mod=None,bus='air'):
    t=time(d)
    x=filt(noise(len(t)),[low,hi],"bandpass",3)
    x/=rms(x)+1e-7
    y=x*env(t,att,rel)
    if mod is not None:y*=mod(t)
    r.add(bus,at,y,amp,pan)
def latch(at,hz,amt,d=.185,pan=0,metal=.5):
    u=time(d)
    attack=env(u,.00029,.0102)
    x=zeros(len(u))
    for i,k in enumerate([.51,1,1.483,2.68,3.91,5.12,7.3,9.8]):
        freq=k*hz*rand.uniform(.993,1.007)
        if freq>16000: continue
        sig=np.sin(tau*freq*u+rand.random()*.8)
        sig*=np.exp(-u*(5+.41*i)*rand.uniform(.73,1.54)/d)
        x+=sig*(metal**(.56*i))*rand.uniform(.53,1.24)
    x+=filt(noise(len(u)),[1580,12730],"bandpass")*np.exp(-u*435)*2
    x+=noise(len(u))*.7*np.exp(-u*112)
    x=normalize(x*attack)
    r.add('objects',at,x,amt,pan)
def metal(at,f,amp,pan=0,thud=.4):
    for offset,mul,d,gain in [(0,1,.096,1),(.012,1.95,.061,.51),(.034,.785,.35,.65),(.071,1.63,.157,.338)]:
        latch(at+offset*rand.uniform(.94,1.07),f*mul,amp*gain,d,pan,.86)
    impulse(r,'objects',at+.002,33,amp*thud,.34,pan*.49)
def shaft(at,d,n0,n1,amp,pan,blade=7,a=.28,e=.42,shut=False):
    t=time(d)
    z=np.clip((t/d-.06)*1.14,0,1)
    z=z*z*(3-2*z)
    fr=n0+(n1-n0)*z
    fr*=1+smooth_ctrl(t,.194)*.0061
    ph=phase(fr)
    bladephase=ph*blade
    y=np.sin(ph)*.33+.54*np.sin(ph*2)+.28*np.sin(ph*4+.22)
    for k in (1,2,3,4,6,9):
        y+=(.42/(k**1.22))*np.sin(k*bladephase+np.sin(ph)*k*.126+.22*k)
    gain=env(t,a,e)
    if shut:gain*=np.clip((d-.042-t)*21,0,1)
    air=filt(noise(len(t)),[207,2311],'bandpass')
    air+=filt(noise(len(t)),[92,521],'bandpass')*2.1
    y+=air*(1.31+.27*np.sin(bladephase*.99)+.2*np.cos(ph*.51)+.22*smooth_ctrl(t,.16))
    r.add('air',at,gain*y,amp,pan)
def brush(at,d,base,harm,a,pan=0,reverse=False,tilt=1):
    t=time(d)
    m=env(t,min(.21*d,.047),d*.61)
    freq=base*(1+tilt*.15*np.sin(t*pi/d)+.032*smooth_ctrl(t,.047))
    ph=phase(freq)
    k=np.sin(ph+(.69+.22*np.sin(27*t))*np.sin(ph*harm)+.24*np.sin(ph*4.7))
    k+=.19*np.sin(ph*2.02)+.13*np.sin(ph*5.02)
    k*=m*(.76+.24*np.sin(ph*.092))
    if reverse:k=k[::-1]
    r.add('current',at,k,a,pan)
def spring(at,d,f,amp,pan=0):
    # Rubbing a comb with a flexible pick. Pulse spacing follows slide velocity.
    u=time(d)
    k=u/d
    stroke=.47-.47*np.cos(pi*2*k)
    ph=phase((16+stroke*147)*f/209)
    pick=np.exp(-8.83*(1-np.cos(ph)))
    tonal=zeros(len(u))
    for j,m in enumerate((.49,1.36,2.12,2.7,6.13,8.57)):
        z=signal.iirpeak(f*m,24+j*6,fs=SR)
        v=signal.lfilter(*z,pick+.14*noise(len(u)))
        tonal+=normalize(v)*(.82**j)
    r.add('objects',at,tonal*env(u,.056,d*.24)*(.37+.63*stroke),amp,pan)
def contact():
    for i,on in enumerate((23,26,28,30,32,35,41,45,48,50,52,56,60)):
        t=on/24
        latch(t,1227+rand.uniform(-320,810),.051+rand.random()*.074,.022+rand.random()*.024,-.23+.034*i,.54)
        if i in (0,3,7,12):latch(t+.021,531,.077,.031,.035*i-.26,.29)
    for at in (.18,.776,2.72,3.042):
        latch(at,5484,.057,.017,.1)
        brush(at,.039,1450,2,.016,.03)
    shaft(.01,4.61,27.41,45.9,.011,.03,5,1.48,.15)
    brush(3.252,1.244,185,1.87,.023,-.032,True,-2.56)
    metal(4.49,1068,.114,-.051,1.11)
    shaft(4.48,6.943,32,41.38,.021,-.42,11,.64,.77)
    shaft(4.47,7.55,41.4,30.1,.023,.53,9,1.04,.81)
    grit(4.46,10.63,.0063,1211,7700,.17,1.33,1.08)
    for i in range(7):
        v=4.836+.463*i
        latch(v,rand.uniform(552,4560),.031,.047,-.37+.107*i)
    brush(7.142,1.695,261.63,2.7,.013,.43,True)
    for i in range(13):
        at=8.41+.136*i
        pan=.55-.083*i
        u=time(.565)
        brush(at,.565,(277.18,369.99,415.3,554.36)[i%4],.513,.015+.006*(i%2),pan-.14*u)
        latch(at,2161+.12*i,.065,.040,pan)
    # The room takes the hum of one fan into a massed chord of rotating blades.
    for i,f in enumerate((23.12,27.5,34.65,46.3)):
        shaft(10.79+.036*i,4.616,f,f-.66,.018,(i-1.5)*.451,(8,6,5,4)[i],.23,.35)
    metal(11,194,.235,.02,.64)
    for z in range(19):
        at=11.438+.082*z
        latch(at,740+z*105,.060,.084,-.71+z*.075,.86)
        latch(at+.021,930+z*116,.043,.068,.67-z*.072,.65)
    spring(13.42,1.45,106,.064,-.47); spring(13.62,1.53,264,.054,.45)
    metal(14.526,498,.297,.19,.66)
    metal(14.663,270,.193,-.54,.86)
    # Little fragments of the server room separate into the corners of the stereo field.
    for j in range(67):
        u=rand.random()**.74
        latch(14.532+u*1.42,rand.uniform(610,5120),.092*(1-u*.8),.137,(-1)**j*(.18+.78*u),.68)
    grit(14.58,1.2,.018,55,280,0,.48,.52)
    for q in (-.83,.78):
        grit(14.79,3.61,.0052,2930,11300,q,.52,2.57,lambda t:1+.69*smooth_ctrl(t,.19))
def sunlight():
    # Upper partials gather at the limb before the first direct light.
    for j in range(67):
        u=rand.random()
        at=18.69+4.23*(u**.52)
        n=[69,73,76,80,81,85,88,92][j%8]
        porcelain(r,'current',at,n,rand.uniform(.33,1.63),.005*(.38+u),rand.uniform(-.89,.89),.71,rand.uniform(-8,8))
    brush(22.027,1.022,554.365,2,.027,.37,True)
    brush(22.91,1.155,1108.7,3,.028,.26)
    latch(22.964,3988,.079,.184,.146,.81)
    # The grain of the solar surface is a bank of driven resonant filters.
    for i in range(6):
        t=time(6.5)
        u=t/6.5
        f=[46.25,92.50,138.58,233,369,739][i]
        x=filt(noise(len(t)),[f*.648,f*1.441],'bandpass')
        x=x/(rms(x)+1e-7)
        gain=.22+.24*np.sin(2*pi*u+.76)**2+.32*abs(smooth_ctrl(t,.184+i*.031))
        y=np.tanh(x*(1.3+.48*np.sin(pi*u*3)))
        r.add('air',24.38,y*gain*env(t,.56,1.09),.057-.0057*i,(-1)**i*(.11+i*.129))
    for i in range(108):
        d=rand.uniform(.122,.76)
        q=rand.random()
        x=.32-.65*q
        y=time(d)
        v=50+q*1400
        ph=phase(v*(1+.77*np.sin(y/d*pi)+.061*np.cos(y*36)))
        mod=np.sin(ph+2.7*np.sin(ph*.307)+.92*np.sin(ph*2.19))
        w=mod*env(y,d*.24,d*.52)
        r.add('current',25.03+rand.uniform(0,5.19),w,.0062+rand.uniform(0,.006),x+.41*np.cos(y/d*pi))
    for j in range(11):
        time0=31.01+.062*j
        latch(time0,1777-74*j,.136,.078,-.71+.157*j,.89)
        brush(time0,.29,226+31*j,3,.023,-.72+.141*j)
    metal(31.946,326,.165,0,.63)
def solar():
    for side in (-1,1):
        spring(32.45+.191*side,3.644,179+side*58,.046,.65*side)
    shaft(32.48,3.7,30,13,.019,.28,12,.73,.48)
    shaft(34.99,2.62,23.123,36.61,.022,-.43,9,.51,.23)
    for j in range(10):
        q=j/9
        t=32.677+(np.arccos(1-2*q)/pi)*3.228
        a=.078+(.64-abs(q-.5))*.056
        metal(t,381+527*q,a,.62-q*1.24,.75)
        latch(t+.066,1971-741*q,a*.37,.040,.67-q*1.312)
    metal(36.156,405,.24,-.14,.65)
    for i in range(97):
        q=i/96
        u=rand.random()
        t=36.41+1.276*q
        latch(t,1100+u*5440,.057,.037,-.72+q*1.46,.73)
        if i%4==0:brush(t,.425,pitch((66,73,78,80,85,85)[(i//4)%6]),3.04,.005,-.71+q*1.53)
    metal(37.735,823,.21,-.24,.55)
    for i in range(3):
        brush(37.74+i*.28,1.554,pitch([56,63,68][i]),2,.029,.74-i*.7,tilt=-3)
    spring(38.71,2.47,349,.047,-.34)
    for j in range(43):
        u=(j/42)**.55
        latch(38.83+u*2.68,531+4510*u,.067,.101,.62*np.cos(3*u),.83)
    latch(41.38,1744,.103,.057,-.51)
    brush(42.351,1.785,415.3,2.35,.023,-.38)
    latch(43.73,3112,.085,.133,.33)
    for j in range(0,131):
        t=44.026+j*.0625
        theta=pi-1.15286+(t-46.68)*(2*1.15286/4.68)
        main=j%8==0
        latch(t,((2400 if main else 6718)*(.41 if t>46.68 else 1)),.071 if main else .022,.036 if main else .011,.39+.45*np.cos(theta),.23)
    for i,t in enumerate([44.27,46.684,48.73,51.36]):
        latch(t,3112,.092,.021,-.41)
        brush(t,.244,[1479,554,659,987][i],3,.018,.21)
    shaft(46.74,4.69,13.76,15.43,.016,-.46,7,.297,.39)
    brush(51.376,.612,277.18,5,.044,.11,True)
def mixer():
    for bus in ('objects','current','air','field'):
        r.lines[bus]=filt(r.lines[bus],30,'highpass')
    o,a,w,f=[r.lines[x] for x in ('objects','current','air','field')]
    reverb=room(o*.72+a*.42+w*.16+f*.095,2.32,.019,6730,415)
    r.lines['fx']=1.167*o+a+w+f+.264*reverb
if __name__=='__main__':
    contact();sunlight();solar();mixer();r.save()
