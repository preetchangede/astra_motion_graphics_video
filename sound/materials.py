"""Tactile layers and twelve image-controlled partials."""
from instruments import *

def friction(at,duration,n,amp=.042,pan=0,edge=1,cycles=4.13):
    """A ceramic bearing dragged across a rough, grooved surface."""
    t=time(duration)
    x=t/duration
    f=pitch(n)
    bow=band(t,187,870)
    grains=band(t,1100,5500)
    v=exp(-1.23*x)*(.583+.417*sin(TAU*(cycles*x+.33*sin(1.43*t)))**4)
    p=TAU*t*f+.09*sin(11.3*t)+.033*bow
    q=sin(1.0017*p+.217*sin(p*2.66))+.52*sin(p*2.008+bow*.31)
    q+=.36*sin(p*4.31+grains*.165)+.25*sin(p*7.1)
    voice=(.44*q+.53*bow+edge*.297*grains)*v*ads(t,.041,.137)
    add(at,voice,amp,pan,"air",.171,.36)

def striate(at,duration,n,amp,pan,delta,ramps=(.21,.38)):
    """A spinning series of parallel striations, a physical comb filter."""
    t=time(duration)
    x=t/duration
    f=pitch(n)
    u=x+np.sin(x*TAU)*.027
    vibrato=.132*sin(17*x)+.085*sin(TAU*.31*t)
    carrier=TAU*t*f+vibrato
    a=np.zeros_like(t)
    for i in range(1,18):
        lobe=exp(-((u-(i*.059))/.133)**2)
        a+=sin(carrier*i*(1+.000344*i)+i*.97)*lobe/np.sqrt(i)
    a+=.23*sin(2*carrier+.238*sin(3*carrier))
    a+=.12*sin(carrier)
    env=ads(t,min(duration*.34,ramps[0]),min(duration*.41,ramps[1]))
    add(at,a*env,amp,pan+delta*smooth(.0,1.,x),"voice",.19,.429)

def liquid(at,amp=.051,pan=.0,heat=.0):
    t=time(rng.uniform(.049,.224))
    f=rng.uniform(247,849)
    # Changing pressure alters the modes of a small trapped bubble.
    p=TAU*f*(t-.0038*(1-exp(-83*t)))
    x=sin(p+.13*sin(p*5.39))+.318*sin(p*2.43)
    x+=band(t,257,2047)*.38
    env=ads(t,.0018,.006)*exp(-t*(77+heat*23))
    add(at,x*env,amp,pan,"detail",.251,.359)

def impact_cloud(at=172/30):
    """Airborne time dilates. The body of the strike is exactly on the fracture."""
    crack(at,.282,.04,1)
    crystal(at+.039,78,.153,2.766,.34,.44)
    crystal(at+.028,73,.137,2.1,-.56,.33)
    crystal(at+.066,61,.141,3.13,.07,.381)
    crystal(at+.141,85,.079,2.977,-.16,.37)
    spray(at+.004,1.46,1041,.063,-2.51)
    spray(at+.947,1.6,322,.034,-.91)
    duration=2.887
    t=time(duration)
    for p in (-1,1):
        grit=band(t,1284,6991)
        rumble=band(t,94,457)
        air=band(t,537,719)
        ripple=.35+.65*sin(51*t**.69+.4*p)**4
        x=(rumble*.62+air*.38*exp(-t*.74)+.31*grit*exp(-2.16*t))*ripple
        x*=ads(t,.018,.579)*exp(-1.58*t)
        add(at+.026,x,.133,p*.74,"air",.71,.39)
    # Isolated larger pieces glide past at different depths.
    for frame,n,p in [(181,83,.61),(189,78,-.53),(202,92,.72),(216,85,-.27),(231,87,-.73)]:
        t=time(.336)
        distance=.27+.253*abs(p)
        q=TAU*pitch(n)*(t+.0011*np.log(np.cosh((t-.156)*29)))
        grain=sin(q+.35*sin(q*2.78))+band(t,1870,8622)*.621
        add(frame/30-.156,grain*exp(-((t-.156)/.079)**2)*ads(t,.031,.032),.023,
            -p+(p*2)*smooth(.01,.32,t),"detail",.098,.26)

def melt():
    for sign in [-1,1]:
        t=time(5.13)
        foam=band(t,130,523)
        sand=band(t,1121,2676)
        high=band(t,4161,11214)
        undulate=(.47+.47*sin(4.37*t+.52*sin(t*2.136)+sign*1.14)**2)
        flux=.123+.877*smooth(.01,1.96,t)
        a=foam*.91+.494*sand+.141*high*exp(-t*.917)
        add(7.676,a*ads(t,1.913,2.362)*undulate*flux,.076,
            sign*.46+.263*sin(3.16*t),"air",.16,.138)
    for j in range(182):
        u=rng.random()
        amp=.016+.046*rng.random()**3
        liquid(8.17+3.88*u,amp*(.19+.81*sin(pi*u)),.76*sin(u*13.2)+rng.uniform(-.22,.22),u)
    spray(8.04,1.42,600,.027,1.51,kind=1)
    mechanism(10.465,.046,.04,.56,.32,False)
    striate(10.358,3.156,49,.072,.216,-.62,(.94,.61))
    friction(10.409,2.948,42,.075,.27,.31,11.4)

def blades():
    # These are the exact equations of the 26 individual cutting planes.
    for i in range(26):
        at=13.58+.031*i+.0009*(25-i)**2*.61-.341+.46*smooth(0,26,i)
        pan=.631-1.268*i/25
        vel=.65+.31*cos(i*TAU/7)
        freq=[78,80,85,87,92,90,85,78][i%8]
        tick(at,.105*vel,pan,rng.uniform(.018,.074),rng.uniform(3761,7363))
        crystal(at+.0015,freq,.031*vel,.131+i*.002,pan,.02,.48,.38)
        if i in (0,4,7,13,19,24):mechanism(at,.071,pan,1+i*.025,.94,False)
    striate(13.524,1.214,66,.058,.79,-1.44)
    striate(14.013,2.417,54,.087,-.778,1.461)
    spray(14.227,1.755,239,.021,0,1)
    # Nodal motion of the individual wafers, suspended together.
    for j in range(19):
        t=time(.451)
        f=pitch([78,85,92,90,87][j%5])*(1+.003*rng.normal())
        e=sin(pi*t/t[-1])**2
        x=sin(TAU*t*f+.533*sin(t*TAU*f*2.019))
        add(14.57+j*.091,e*x,.021,rng.uniform(-.92,.92),"glass",.06,.464)

def induction(at,dur,amp=.07,pan=0,teeth=17,speed=29,slope=.331):
    """Magnetic rotor. Blade-passing and bearing frequencies are related."""
    t=time(dur)
    spin=TAU*(speed*t*(.41+.61*slope*t/dur)+.035*sin(4.4*t))
    field=teeth*spin
    hum=sin(field+.116*sin(spin*3.13))+.46*sin(field*2.03+.16*sin(field))
    bearing=band(t,93,710)
    hiss=band(t,1408,5216)
    tangential=(.24+.76*((.5+.5*sin(field))**3))*(.71+.29*sin(spin+.8))
    env=ads(t,min(.24,dur*.19),min(.313,dur*.29))
    sound=(.47*hum+(.74*bearing+.41*hiss)*tangential)*env
    add(at,sound,amp,pan,"air",.122,.096)

def pulsewire(at,duration,n,amp,pan):
    t=time(duration)
    f=pitch(n)
    p=TAU*t*f+.37*sin(TAU*t*5.314)
    x=sin(p+1.14*exp(-t*11)*sin(2.002*p))
    x+=.36*sin(2*p+sin(p*1.007))+band(t,261,2316)*.156
    a=smooth(0,duration*.86,t)
    add(at,x*ads(t,.013,.137),amp,pan*(1-2*a),"voice",.044,.169)

def photoscore():
    """An optical instrument reads the light of 12 vertical film strips.

    Brightness excites a short bank of resonators. Amber columns and
    cyan columns play related but different sets of partials.
    """
    data=np.loadtxt("art/light.csv",delimiter=",")/1000
    index=np.arange(len(data))/30
    # frame interval, sensor, fundamentals, level, transient component
    for start,end,channel,notes,amp,diff in [
        (.42,5.747,1,[54,61,68,73,78,85],.022,.31),
        (5.73,9.892,0,[50,54,61,66,73,80],.023,.81),
        (10.2,13.42,1,[47,54,59,66,73,78],.021,.16),
        (14.21,17.82,2,[54,61,66,68,73,76],.025,.31),
        (17.916,21.65,0,[61,68,73,80,82,85],.051,.56),
        (21.47,23.44,1,[35,42,47,54,61,66],.031,.89),
        (27.21,30.16,2,[42,49,56,61,64,73],.033,.43),
        (30.07,34.84,2,[49,56,61,66,68,78],.023,.63),
        (37.497,42.51,2,[35,42,49,54,61,68],.049,.54),
        (42.176,46.86,0,[54,61,68,69,73,80],.031,.77),
        (47.166,50.83,2,[49,54,61,69,73,76],.031,.67),
        (49.963,52.998,1,[42,49,54,61,66,70],.046,.44)]:
        t=time(end-start)
        env=ads(t,.124,.121)
        channels=data[:,channel*12:channel*12+12].copy()
        shift=np.abs(np.diff(channels,axis=0,prepend=channels[:1]))
        channels=(1-diff)*channels+diff*shift*2.73
        lim=max(.001,np.percentile(channels[(index>=start)&(index<=end)],96))
        for i,light in enumerate(channels.T):
            n=notes[i%len(notes)]+(12 if i>=6 else 0)
            f=pitch(n)*(1+(.00113 if i%2 else -.00104))
            field=np.interp(t+start,index,np.minimum(light/lim,1.81))
            p=TAU*t*f+.171*sin(TAU*t*.619+i)
            x=sin(p+.35*field*sin(3*p))+.26*sin(p*2.006)
            add(start,x*env*field,amp*.696,(i-5.5)/6.31,"glass",.052,.302)

