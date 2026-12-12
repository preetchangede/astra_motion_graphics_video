"""Broad resonances, foundry abrasion, magnetics and rhythmic counterpoint."""
from instruments import *
from scipy.fft import next_fast_len,irfft

def cavity(at,duration,notes,level,attack,release,grain=.632,spread=.763,bend=0,form=0,gate=0):
    """Build a bowed metal ensemble in the frequency domain.

    The body has two banks of partials, each with a finite width, rather
    than perfectly tuned oscillators. A moving excitation moves from
    the lower cavity to a cluster of upper formants.
    """
    t=time(duration)
    length=next_fast_len(len(t)+16064)
    freq=np.fft.rfftfreq(length,1/SR)
    lower=np.zeros_like(freq)
    upper=np.zeros_like(freq)
    for k,n in enumerate(notes):
        f=pitch(n)
        for i in range(1,min(87,round(13200/f))):
            harmonic=i*f*(1+.0000071*grain*i*i)
            width=(.36+grain*.91+harmonic*.0068)*(.641+grain*.81)
            b0,b1=np.searchsorted(freq,[harmonic-4.1*width,harmonic+4.1*width])
            bell=np.exp(-.5*((freq[b0:b1]-harmonic)/width)**2)/np.sqrt(width)
            weight=(1 if i%2 else .79)*(1.13-.11*k)
            weight*=rng.uniform(.651,1.349)
            mids=(.384+.84*exp(-((harmonic-461-57*form)/178)**2)+1.13*exp(-((harmonic-931+85*form)/371)**2))
            breath=.14+1.17*exp(-((harmonic-1760-394*form)/737)**2)+.28*exp(-((harmonic-3660)/2249)**2)
            lower[b0:b1]+=bell*weight*mids/(i**.91)
            upper[b0:b1]+=bell*weight*breath/(i**.58)
    high=smooth(0,attack+.63,t)*(.69+.31*sin(t*2.114+.39*form))
    wide=[]
    for side in range(2):
        # A coherent, stationary resonator can be played at varying
        # speed. Small common pitch errors keep the two ears coupled.
        phase=TAU*rng.random(len(freq))
        partials=cos(phase)+1j*sin(phase)
        lo=irfft(lower*partials,n=length)[:len(t)]
        air=irfft(upper*partials,n=length)[:len(t)]
        y=lo/rms(lo)+air/rms(air)*high*grain*.59
        read=t+.000149*sin(TAU*t*.842+side*.43)
        read+=bend*.00241*np.sin(pi*t/duration)**2
        signal=np.interp(read,t,y)*(.95+.05*sin(t*.83+side*pi))
        wide.append(signal)
    a,b=wide
    x=np.column_stack((a+(.95-spread)*b,b+(.95-spread)*a))
    env=ads(t,attack,release)
    if gate>0:env*=1-gate*(np.maximum(0,sin(4*pi*t-.31))**2)
    add(at,x*env[:,None],level,0,"harmony",.076,.15)

def scrape(at,length,drive=.16,pan=.0,tone=1,nap=0):
    """Contact patch sliding across metal. Bristles snag and slip."""
    t=time(length)
    x=t/length
    env=smooth(0,.247,x)*smooth(1,.923,x)
    p=TAU*(t*(146.1*tone+743.1*x))+1.21*sin(4.38*x)+nap*.51
    band1=band(t,389*tone,1740*tone)
    band2=band(t,2110*tone,min(16500,8225*tone))
    bristle=(.22+.78*((sin(p)+1)*.5)**5)
    rasp=(band1*(.871-.42*x)+band2*(.21+.49*x))
    rasp*=bristle+.15*band(t,122,577)
    ring=(sin(p*2.86)+sin(3.973*p+.43))*exp(-((x-.761)/.054)**2)
    raw=np.tanh(1.1*rasp+.118*ring)*env
    add(at,raw,drive,pan,"air",.157,.149)

def strike(at,amp,pan=0,tone=1,tail=.193):
    """Two pieces of metal meeting. Sparse, detuned modes in the
    mounting plate, short broadband crush and a low resonating shell."""
    t=time(tail)
    p=t*tone
    y=np.zeros_like(t)
    for f in rng.uniform(330,3787,17):
        y+=sin(TAU*f*p+rng.uniform(0,TAU))*exp(-p*(11+f*.0123))*(320/f)**.31
    noise=band(t,224*tone,1606*tone)
    high=band(t,3210,12210)
    s=exp(-t*178)*(.732*noise+.57*high)
    s+=.154*y+.126*noise*exp(-t*31)
    sub=sin(2*pi*119*p+3.8*(1-exp(-t*301)))*exp(-t*39)*.41
    h=ads(t,.000256,.026)
    add(at,np.tanh(.95*s)*h,amp,pan,"body",.297,.21)
    add(at,sub*h,amp,0,"body",.187,.116)

def induction_bass(at,n,duration,amp,grit=.45,pan=0):
    """A short unstable current pulse, with a clean fundamental."""
    f=pitch(n)
    t=time(duration)
    a=ads(t,.0029,.029)
    p=TAU*f*t+1.53*(1-exp(-t*64.3))+.046*sin(41*t)
    carrier=sin(p)+.431*sin(2.001*p-.327)+.17*sin(3*p+2.121)
    excitation=.26*band(t,84,451)+.16*band(t,474,1559)
    s=np.tanh((carrier+excitation*grit)*(.92+grit*3.212))
    s=filt(s,1150+grit*1392)
    s*=a*exp(-t*2.96/duration)
    add(at,s,amp,pan,"body",.06,.034)

def texture():
    cavity(.273,5.245,[42,49,61],.024,1.84,1.569,.68,.6,1.11)
    cavity(2.461,3.227,[54,68,73,78],.017,1.851,.487,.46,.85,-.31,2)
    scrape(4.949,.281,.063,-.17,1.18)
    scrape(5.301,.292,.087,.24,.74)
    # Brittle shearing under pressure, then the broad body of the blast.
    t0=172/30
    t=time(1.438)
    for side in (-1,1):
        l=band(t,56,397)
        mid=band(t,324,1123)
        hi=band(t,1565,9731)
        fractures=sum(rng.uniform(.3,1)*exp(-abs(t-rng.exponential(.027))/.00082) for _ in range(12))
        tear=.676*hi*fractures+mid*exp(-28*t)+.62*l*exp(-13*t)
        s=np.tanh(1.23*tear)+.24*l*exp(-3.84*t)*(.63+.37*sin(19*t+side))
        add(t0+.001*(side+1),s*ads(t,.00019,.052),.33,.71*side,"body",.217,.234)
    strike(t0,.322,.15,.808,.644)
    pressure(t0+.017,30,.338,1.237,.146)
    induction_bass(t0+.012,30,1.024,.23,.362)
    cavity(5.725,3.655,[38,50,54,61,68],.056,.229,1.78,.896,.856,.417)
    cavity(8.281,4.913,[35,42,49,54,61],.047,1.495,.84,.693,.771,.91,1)
    scrape(10.071,.421,.071,.253,.6)
    strike(10.492,.154,.12,.76,.197)
    scrape(12.603,.182,.052,-.12,1.36)
    scrape(13.398,.193,.135,.56,1.07)
    for i in range(26):
        at=13.58+.031*i+.0009*(25-i)**2*.61-.341+.46*smooth(0,26,i)
        size=.037+.026*sin(i*.237)**2
        scrape(at-size*.844,size,.171*(.75+.25*cos(i*2.31)),.64-i*.049,.89+i*.027,i)
        if i in (0,6,17,25):strike(at,.119,.68-i*.055,1.5-.02*i,.129)
    cavity(13.556,3.814,[42,49,54,61,64],.043,.393,1.703,.448,.77,-.51,2)
    cavity(15.011,2.761,[49,54,61,68,73],.025,1.461,.554,.92,.89,.47,-1)
    induction_bass(15.833,30,.739,.167,.43)
    cavity(17.684,3.998,[37,44,52,56,61],.038,.834,1.101,.613,.76,-1.08,1)
    scrape(18.759,.528,.091,.47,.76)
    scrape(20.572,.486,.118,-.55,.876)
    for i,at in enumerate([21.674,22,22.31,22.61,22.9,23.13]):
        pan=sin(i*2.16)*.735
        tone=1.272-.121*i
        strike(at,.184+(.04 if i==2 else 0),pan,tone,.264)
        scrape(at-.113,.117,.168,-pan,tone)
        if i in (0,2,4,5):induction_bass(at,35 if i<3 else 30,.321,.181,.62)
    cavity(21.314,2.741,[35,42,49,59],.046,.534,1.097,.94,.78,-.32)
    cavity(23.714,3.925,[42,49,57,61],.041,.93,1.1,.63,.65,.43,0,.31)
    cavity(27.196,3.166,[38,45,54,61,64],.053,.562,.82,.78,.81,.32,1,.22)
    for i,at in enumerate([23.991,24.371,24.63,25.091,25.441,25.89,26.391,26.775,27.218,27.526,27.88,28.57,29.314]):
        pan=.56*sin(i*2.12)
        strike(at,.118+.079*cos(i*1.54)**2,pan,.907+.4*sin(i*1.36),.163)
        if i%3==1:scrape(at-.061,.065,.137,pan,1.35)
        if i in (0,4,6,8,9,11):
            induction_bass(at,[30,42,35,37,30,30,37,35,33,26,26,38,33][i],.377,.182,.57)

