"""The dense half of the score. Original oscillators, pulse gates and a grain bank."""
from instruments import *
from resonance import *
from materials import *

def electret(at,n,amp,dur,pan,brightness=.74,echo=.42):
    """Rubber-edged electronic pluck, lightly unstable pulse width oscillator."""
    f=pitch(n)
    t=time(dur)
    q=TAU*f*t+.088*sin(t*TAU*3.07)+.309*(1-exp(-193*t))
    width=.384+.279*exp(-t*19.43)+.057*sin(13*t)
    env=ads(t,.00121,.022)*exp(-3.187*t/dur)
    p0=np.zeros_like(t)
    for i in range(1,min(int(14400/f),18)):
        c=(.28+.72*brightness**.41)*(1.82/(i+.45))
        weight=c*np.sin(i*pi*width)
        shape=exp(-(i-1)*t*(1+9.6*(1-brightness))/dur)
        p0+=sin(i*q+(i%3)*.169)*weight*shape
    p0+=band(t,1749,7829)*exp(-t*134)*.191
    string=np.tanh(p0*1.4)*env
    add(at,string,amp,pan,"voice",.137,.251)
    if echo:
        add(at+.374,filt(string,2160),amp*.447*echo,-.51*pan+.24,"voice",.057,.458)
        add(at+.563,filt(string,1437),amp*.26*echo,-.73+pan*.11,"voice",.174,.343)

def contacts(at,vel,pan,tight):
    # The long and short plates are never a loop. Each strike has its
    # own superposition of two dispersed harmonic combs.
    tail=.041+.146*tight
    t=time(tail)
    y=np.zeros_like(t)
    for i,f in enumerate((1503,2161,3487,5733,6390,7530,9118,10371)):
        x=TAU*t*f*rng.uniform(.92,1.14)
        y+=sin(x+.74*sin(x*.76151)+.24*sin(x*1.61113))*rng.uniform(.14,.29)
    wear=band(t,3443,11901)
    raw=y*.26+wear*.71
    raw=filt(raw,2530,"high")
    shape=ads(t,.00026,.008)*exp(-t*(6.52-.86*tight)/tail)
    add(at,shape*raw,vel,pan,"detail",.124,.173)
    if tight>.68:
        tick(at+.013,vel*.235,-.341*pan,.044,4807)

def bridge_drum(at,vel,pan,dur=.194):
    t=time(dur)
    spark=band(t,497,3926)
    chap=band(t,1264,7866)
    breath=spark*exp(-t*26.1)*(.24+.76*sin(402*t)**4)
    breath+=chap*(.32*exp(-t*24.3)+.32*exp(-t*104.32))
    head=sin(TAU*191.3*t+.728*(1-exp(-t*187)))*exp(-t*31.4)
    body=np.tanh(breath*1.738+head*.593)
    add(at,ads(t,.00029,.023)*body,vel,pan,"body",.211,.117)
    strike(at+.009,vel*.674,-pan,.916,dur)

def cascade(at,duration,n,amp,reverse=False):
    """Subdivide and scatter a single struck sheet, then tune its partials.

    The source is physically short. A 60 ms Hann window is one grain.
    Earlier and later positions in the source have different spectra.
    """
    t=time(.712)
    ph=TAU*t*pitch(n)
    source=np.zeros_like(t)
    for i,r in enumerate((1,2.012,2.709,3.802,4.64,6.113,8.171,9.092,12.662)):
        source+=sin(r*ph+np.sin(1.62*ph)*exp(-t*13)*.87)*exp(-t*(1.942+i*1.27))/(1+i*.61)
    source+=band(t,1729,6239)*exp(-t*11.634)
    a=np.arange(len(t))
    points=round(duration*183)
    for i in range(points):
        u=(i+rng.random())/points
        size=rng.uniform(.013,.094)
        rate=rng.choice([.5,.75,1,1.5,2,3],p=[.06,.08,.32,.14,.33,.07])
        rate*=rng.uniform(.967,1.034)
        x=(1-u) if reverse else u
        offset=(x*.352+rng.random()*.11)*SR
        window=np.arange(round(size*SR))
        pos=window*rate+offset
        grain=np.interp(pos,a,source)*np.hanning(len(window))
        pan=.716*sin(TAU*u*1.78)+rng.uniform(-.314,.314)
        strength=sin(pi*u)**.59*rng.uniform(.33,1)
        add(at+duration*u,grain,amp*strength,pan,"glass",.071,.382)

def ratchet(at,dur,teeth,amp,pan=.0,skew=1):
    for i in range(teeth):
        u=i/teeth
        offset=dur*(u**skew)
        v=sin(pi*(u+.02))**.523*rng.uniform(.59,1.25)
        contacts(at+offset,amp*v,pan+.32*cos(pi*u),rng.uniform(.012,.265))
        if i%4==0:tick(at+offset+.003,amp*.62,pan,.016,rng.uniform(2112,5793))

def acceleration():
    # The first transfer at 29.8 seconds is made from the same bar as
    # the first stroke, now atomized, staggered and tuned.
    cascade(29.336,1.392,61,.033,True)
    induction_bass(29.746,30,.449,.196,.616)
    pressure(29.921,30,.28,.544,.36)
    strike(30.065,.106,-.341,.913,.182)
    root(29.766,30,2.409,.218,.153,.761,.718)
    friction(30.147,1.217,42,.097,.326,.948,16.6)
    pulsewire(30.533,.812,66,.081,-.82)
    pulsewire(30.79,.615,78,.058,.86)
    striate(30.421,.933,42,.071,-.68,1.34)
    # Suspended processor. A change in depth, then the pulse opens up.
    veil(29.96,3.719,[42,49,54,61,66],.106,1.56,.916,.46)
    cavity(30.354,3.196,[30,42,49,54,61,68],.059,.928,1.26,.593,.863,-.53,.41)
    strike(31.337,.199,-.184,.732,.346)
    pressure(31.367,30,.278,.644,.216)
    induction_bass(31.41,30,.489,.185,.21)
    crystal(31.476,78,.137,3.04,.429,.337,.751,.731)
    crystal(31.541,85,.093,1.39,-.618,.143,.782,.536)
    root(31.446,42,1.773,.116,.104,.73,.719)
    root(32.526,33,1.813,.164,.49,.549,.531)
    for i,n in enumerate([54,61,68,69,73]):
        at=[31.69,32.067,32.428,32.912,33.256][i]
        reed(at,n,.102,1.163,.54*sin(i*1.9),.39,.419)
    for i,at in enumerate([32.207,32.339,32.571,32.828,33.073,33.298,33.547]):
        pan=sin(i*2.59)*.71
        scrape(at-.08,.093,.039+(.042 if i%3==0 else .015),pan,1.41-.08*i)
        mechanism(at,.082,pan,.694+.13*i,.33)
    cavity(32.168,2.95,[45,52,57,61,68],.043,.996,.918,.61,.732,.42,1)
    # Asynchronous landings of ceramic, interposer, HBM and bezel.
    for i,(frame,tone,vel) in enumerate([(1017,1.07,.147),(1019,.81,.113),(1023,.94,.169),
                                      (1028,.82,.199),(1030,1.41,.125),(1034,.583,.29),
                                      (1037,1.16,.127),(1047,.67,.249),(1057,1.27,.157),
                                      (1062,.83,.164),(1069,.77,.218),(1072,1.4,.138),
                                      (1080,.911,.23),(1086,1.036,.183),(1090,.63,.331)]):
        at=frame/30
        p=.52*sin(i*2.613)
        strike(at,vel,p,tone,.162+.04*(i%4))
        mechanism(at+.004,vel*.74,p,tone,.41)
        if i in (1,3,6,9,13):
            scrape(at-.11,.114,vel*.711,-p,tone)
    # Copper pipes, banks of fins and two eleven-bladed air movers.
    ratchet(34.646,.692,27,.115,-.361,.834)
    ratchet(35.399,.514,43,.155,.326,1.32)
    induction(35.682,2.716,.069,-.68,11,16,1.81)
    induction(35.713,2.433,.058,.73,11,19,1.47)
    root(34.179,26,1.439,.184,.087,.316,.86)
    root(35.604,37,.646,.201,.073,.131,.68)
    for i,at in enumerate([33.912,34.476,34.966,35.641,36.321]):
        f=[33,26,38,37,30][i]
        pressure(at,f,.257+(.107 if i==4 else 0),.616,.51)
        induction_bass(at,f,.561,.164,.72)
    cavity(33.867,2.463,[38,45,54,57,61],.049,.611,.733,.773,.813,.13,-1,.331)
    electret(34.47,54,.144,.843,-.11,.31,.64)
    electret(34.829,61,.117,.467,.435,.46,.83)
    electret(35.211,69,.116,.543,-.391,.663,.184)
    electret(35.534,73,.117,.683,.591,.729,.47)
    striate(35.709,.716,54,.037,.393,-.836,(.11,.16))
    crystal(36.351,85,.143,1.615,-.128,.184,.836)
    cavity(36.211,2.682,[42,49,54,56,61],.047,.468,.586,.792,.837,1.211,1,.191)
    root(36.301,30,1.112,.203,.061,.328,.761,pulse=.124)
    cascade(36.945,1.729,66,.031)
    # Spatial repetition. Every notated pulse has a different shape.
    sync=[(37.32,42,.37),(37.734,30,.32),(38.113,37,.45),(38.673,42,.34),
          (38.993,35,.517),(39.468,47,.286),(39.809,35,.467),(40.444,38,.38),
          (40.814,26,.266),(41.137,33,.364),(41.689,37,.277)]
    for i,(at,n,d) in enumerate(sync):
        induction_bass(at,n,d,.234,.676+.17*cos(i))
        if i in (0,1,3,4,6,7,9):
            pressure(at,n if n<39 else n-12,.296,d+.123,.43)
        if i in (2,5,8):bridge_drum(at,.156,.31*sin(i*2))
    for i,n in enumerate([54,61,68,69,73,80,78,61,66,71,73,78,76,73,69]):
        at=[37.236,37.49,37.876,38.126,38.503,38.716,38.968,39.33,39.72,39.869,40.124,40.446,40.812,41.121,41.626][i]
        electret(at,n,.131 if i%4==0 else .094,.593,.692*sin(i*1.87),.661,.63)
        contacts(at+.001,.08,.62*cos(i*2.77),.378)
    veil(37.134,3.178,[35,42,54,59,61,66],.104,1.14,.633,.861)
    cavity(38.171,2.254,[35,47,54,61,66],.039,.888,.691,.887,.662,-1.219,2,.387)
    cavity(39.758,2.713,[38,45,52,57,61],.051,.646,.83,.681,.761,1.16,1,.114)
    ratchet(38.253,.589,16,.101,.352,.82)
    ratchet(39.399,.431,11,.113,-.633,.92)
    # Electrical strobes and chattering rails are calculated at the
    # actual separations of the front panels of the machine room.
    for i in range(18):
        at=39.882+1.871*((i/18)**.741)
        pan=.72*(-1)**i
        contacts(at,.114,pan,rng.uniform(.046,.49))
        tick(at+.012,.077,-pan,.026,5252+i*111)
        if i%3==0:mechanism(at,.078,pan,1.06+i*.074,.61,False)
    for i,at in enumerate((39.712,40.036,40.42,41.143,41.736)):
        pulsewire(at-.154,.417,(66,73,78,80,85)[i],.085,.952*(-1)**i)
        scrape(at-.114,.173,.126,.63*(-1)**i,1.347-.125*i)
    bridge_drum(40.453,.269,-.126,.317)
    bridge_drum(41.169,.219,.214,.271)
    induction(40.137,1.913,.081,-.279,16,24,1.376)
    spray(41.27,1.035,354,.049,1.074,1)
    cascade(41.158,1.172,78,.039,True)

def thought():
    # The signal crosses the camera plane. A narrow, isolated event is
    # followed by the renewal of the five-note motif at double density.
    root(41.709,37,.584,.149,.067,.185,.481)
    pressure(42.061,37,.24,.577,.134)
    crystal(42.288,97,.083,1.312,.342,.196,.91)
    ratchet(42.185,.306,17,.099,-.229,1.34)
    tick(42.437,.151,.088,.026,7328)
    cavity(42.378,2.361,[42,49,54,61,69],.057,.274,.729,.461,.779,-.81,2,.466)
    cavity(44.227,2.472,[38,45,54,57,64],.069,.444,.747,.667,.707,.32,-1,.41)
    cavity(46.118,2.286,[35,42,52,59,66],.052,.481,.562,.841,.72,.228,1,.37)
    # Two voices in contrary motion. A cycle lasts 3, 3, 2 eighths.
    # The second occurrence skips attacks to expose the network sound.
    line1=[
        (54,61,68,69,73,68,66,61),
        (50,57,64,66,69,73,76,69),
        (47,54,61,64,66,68,73,76),
        (49,56,61,65,68,73,76,80)]
    line2=[
        (90,85,81,80,78),(85,81,78,76,73),(83,78,76,73,71),(80,77,73,68,65)]
    for bar,start in enumerate((42.501,44.501,46.501,48.501)):
        for i,(f,n) in enumerate(zip((0,3,5,6,9,11,14,15),line1[bar])):
            at=start+f*.125
            if bar==2 and i in (4,6,7):continue
            if bar==3 and i in (1,5):continue
            p=.54*sin(bar*4.11+i*2.66)
            importance=1.16 if i in (0,3,6) else .747
            electret(at,n,.139*importance,.447 if i%3==1 else .581,p,.57+.13*bar,.422)
            if (i+bar)%3!=1:contacts(at,.113*importance,-p,.283+.2*sin(i))
        for i,n in enumerate(line2[bar]):
            at=start+(.251,.622,.997,1.496,1.753)[i]
            if bar==2 and i>=2:continue
            reed(at,n,.079 if i%2 else .071,.747,-.64*cos(i*1.32+bar*2.12),.291,.48)
        if bar<3:
            for k in range(14):
                if k in (1,6,10) or (bar==2 and k>6):continue
                p=.63*sin(k+4*bar)
                vel=(.027+.053*(.5+.5*cos(k*4.15))**1.9)
                contacts(start+.126*k+.056+rng.uniform(-.006,.006),vel,p,rng.uniform(.01,.32))
    # Low rhythmic counterpoint. Leave space between membranes.
    pattern=[(42.495,30,.409),(42.882,42,.209),(43.246,37,.471),(43.865,30,.305),
             (44.111,37,.317),(44.494,26,.724),(45.249,38,.461),(45.753,33,.346),
             (46.007,33,.206),(46.491,35,.567),(47.115,42,.417),(47.638,35,.31),
             (48.491,37,.474),(49.118,32,.388),(49.496,37,.363),(49.757,37,.36)]
    for i,(at,n,dur) in enumerate(pattern):
        if i not in (1,4,8,10,14):
            pressure(at,n if n<38 else 30,.319,dur+.153,.348+.127*cos(i*.59))
        induction_bass(at,n,dur,.219,.672+.317*cos(i*2.71))
    for i,at in enumerate((43.496,45.473,46.366,47.231,48.879,49.503)):
        bridge_drum(at,.219 if i%2==0 else .164,-.33*cos(1.241*i),.177+.077*sin(i)**2)
    root(42.55,30,1.732,.121,.105,.339,.531,pulse=.34)
    root(44.501,26,1.886,.157,.097,.262,.627,pulse=.38)
    root(46.433,35,1.286,.152,.131,.331,.34,pulse=.19)
    root(48.311,37,1.859,.174,.214,.236,.557,pulse=.276)
    striate(43.15,1.654,66,.042,-.833,1.653)
    cascade(43.57,1.448,78,.041)
    pulsewire(44.302,.801,78,.062,-.93)
    induction(44.816,1.371,.036,-.46,18,36,.724)
    spray(45.419,1.442,507,.024,-.834,1)
    # The knot and the two circles move in counter-rotation.
    cascade(45.462,1.453,69,.032,True)
    crystal(46.192,90,.098,1.829,.242,.218,.914,.478)
    veil(45.839,2.478,[47,54,61,64,71,76],.12,.816,.922,.738)
    # Break the bar but keep each pulse on the two rings of activations.
    spray(46.809,.749,482,.031,1.653)
    crack(47.197,.153,.317,.23)
    scrape(47.128,.119,.136,-.24,1.32)
    for i in range(8):
        at=47.04+(.5+i*.5)/1.69
        p=(-1)**(i+1)*.467
        if i%2==0:crystal(at,[73,76,78,80][i//2],.104,.84,p,.075,.913,.456)
        pulsewire(at-.017,.298,61+(12 if i%2 else 0),.084,p)
        tick(at,.112,-p,.027,rng.uniform(5378,8674))
    cavity(47.661,2.239,[37,44,53,56,61],.054,.738,.731,.77,.928,.487,-1,.12)
    ratchet(48.011,.343,11,.094,.617,1.64)
    ratchet(48.811,.674,20,.103,-.571,.92)
    # A major third resolves the small semitone friction of the first
    # figure. The bowed modes approach integer ratios over three voices.
    veil(49.011,3.937,[37,49,54,61,66,68,73],.147,.928,.37,.693,
         [0,0,0,0,0,2,0])
    cavity(49.36,3.643,[30,42,49,61,66,70],.071,1.23,.329,.87,.796,.228,1)
    cavity(50.572,2.477,[54,61,66,70,73,80],.047,1.12,.403,.776,.855,-.306,2)
    root(50.103,30,2.986,.241,.256,.163,.803)
    pressure(50.179,30,.359,.952,.37)
    induction_bass(50.181,30,.98,.243,.34)
    crystal(50.173,78,.179,2.986,-.377,.374,.978,.604)
    crystal(50.326,85,.112,2.798,.579,.301,.995,.712)
    for i,(at,n) in enumerate([(50.541,54),(50.881,61),(51.291,68),(51.578,70),(52.069,73)]):
        reed(at,n,.136,1.438,.481*cos(i*2.13),.44,.49)
    # The return of the actual grain, and its original crack.
    for at in (50.743,51.573,52.227):
        pressure(at,30,.259,.59,.344)
        strike(at,.139,.152,.694,.361)
    spray(49.811,1.603,763,.029,-.711,1)
    striate(50.277,1.56,54,.073,-.729,1.403)
    cascade(50.47,1.756,78,.051,True)
    friction(50.989,1.187,66,.087,.145,1.177,5.012)
    crack(51.857,.14,-.243,.163)
    crack(52.16,.21,.176,.219)
    ratchet(52.121,.593,21,.168,-.408,.704)
    # At grazing incidence, collapse wide resonances into a single line.
    t=time(.924)
    f=pitch(54)
    p=TAU*t*f
    zone=smooth(.18,.749,t)
    noise=band(t,442,4615)*.421
    resonator=sin(p+(.453*noise)*(1-zone))+.36*sin(2*p+.433)
    exhale=np.tanh((noise*1.63+sin(3*p)*.218)*1.266)
    env=smooth(0,.344,t)
    y=env*((1-zone)*exhale+zone*resonator)
    add(52.107,y,.236,0,"voice",.036,.068)
    crystal(52.392,90,.168,.91,-.17,.327,1,.407)
    tick(52.824,.177,0,.042,7769)
    induction_bass(52.56,30,.536,.214,.501)
    pressure(52.782,42,.227,.458,.342)

