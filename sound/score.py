"""A ROOM WITH A VIEW · chamber and electronic score, composed on a 24 Hz picture clock."""
from studio import *
r=Reel('chamber','felt','glass','body','motor','strings')
def bow(t,d,ch,a=.09,att=1,rel=1):
    for i,n in enumerate(ch):
        if not n:continue
        pan=(-.27,.22,-.49,.46,-.22,.37)[i%6]
        name=('cello' if n<52 else 'alto' if n<63 else 'violin')
        note(r,'chamber',name,t+rand.uniform(-.036,.053),n,d+rand.uniform(-.08,.08),a*(.97-.08*i),pan,att*(1+.24*rand.random()),rel,rand.uniform(-.04,.04),.24)
def horn(t,n,d,a):note(r,'chamber','horn',t,n,d,a,.22,.62,1.21,0,.31)
def felt(t,n,a=.145,d=4.6,p=0):
    note(r,'felt','felt',t,n,d,a,p+(n-62)*.011,.006,.71)
def h(t,n,a=.08,d=1.86,p=0):
    note(r,'felt','harp',t,n,d,a,p,.003,.52)
def b(t,n,d,a=.13,i=.11,o=.54):bass(r,'body',t,n,d,a,i,o)
def bead(t,n,a=.08,d=2.4,p=0,col=.36):porcelain(r,'glass',t,n,d,a,p,col)
def pad(t,ns,d,a=.056,i=1.32,o=1.52):airpad(r,'strings',t,ns,d,a,i,o)
def th(t,n,a,d=.54):impulse(r,'motor',t,n,a,d)
def pin(t,n,a=.09,p=0,d=.57):note(r,'motor','spic',t,n,d,a,p,.008,.175)
def flight(t,notes,d=.3,amp=.105,pan=.5):
    for k,n in enumerate(notes):
        if n:h(t+d*k+rand.uniform(-.013,.013),n,amp*(1-.25*(k%3)),d*5.81,pan*np.sin(.74*k+.31))
def opening():
    # Reprise the quartz interval at the seam between the two films.
    for t,n,a in [(.31,78,.072),(.938,85,.031),(2.413,66,.083),(3.35,73,.043),(3.79,80,.038)]:
        bead(t,n,a,3.29,.33*np.cos(t*2))
    b(.74,30,4.45,.10,1.9,.79)
    pad(.78,[42,54,61,68],4.92,.039,1.74,1.25)
    felt(4.486,54,.17,5.28,-.04)
    th(4.5,30,.195,1.01)
    b(4.47,30,3.91,.143,.29,.83)
    bow(4.17,4.6,[42,49,56],.036,1.56,1.42)
    bead(5.24,73,.046,1.61,-.46)
    felt(6.77,61,.116,3.7,.14)
    h(7.812,68,.084,1.81,-.35)
    b(8.16,26,3.22,.12,.18,.67)
    pad(7.19,[38,45,54,61],4.12,.058,.86,.78)
    for j,n in enumerate([54,61,68,69,73,68,69,73,76,73,80,81,85]):
        x=8.405+.136*j
        bead(x,n,.069-.0021*j,.93,-.61+j*.096,.66)
    r.echo('glass',8.28,10.8,.277,.23,4)
    # Motor as a seven-pulse figure that loses one beat on the way out of the room.
    for i in range(3):
        at=11+i*1.25
        for k,n in enumerate([[42,0,49,0,54,42,0,56],[38,0,45,50,0,54,0,49],[40,47,52,0,56,47,52,56]][i]):
            if n:
                pin(at+k*.15625,n,.124*(1-.12*(k%3)),.35*np.sin(k*2.31))
                if k%2==0:bead(at+k*.15625,n+24,.027,.5,.46*np.cos(k))
        b(at,[30,26,28][i],1.57,.11,.16,.5)
        th(at,[30,26,28][i],.18,.5)
    bow(10.98,4.3,[49,54,61,68],.06,.84,1.34)
    for j,n in enumerate([59,61,64,68]):h(14.324+j*.131,n,.076+j*.015,2.24,-.32+.25*j)
    # The open fifth widens to a major ninth at the horizon.
    th(15.11,26,.17,1.25)
    b(15.11,26,5.22,.175,.36,1.55)
    bow(14.76,6.61,[38,45,54,61,64],.115,1.05,2.13)
    pad(14.53,[38,45,50,57,66,73],6.53,.086,.82,2.74)
    horn(15.18,45,4.63,.079)
    felt(15.34,66,.182,6)
    felt(17.81,69,.129,4.91)
    h(18.39,76,.13,3.81,.48);felt(19.35,73,.125,5.4)
    bead(19.41,88,.021,3.06,-.51)
    bow(19.04,5.73,[40,47,56,59,66],.091,1.45,1.6)
    b(19.92,28,3.51,.119,1.05,.92)
    pad(20.1,[47,54,59,64,68],4.92,.062,1.28,1.56)
    felt(22.57,71,.11,4.1)
    bow(22.26,4.21,[45,52,61,68,71],.13,.95,1.46)
    horn(22.25,52,4.01,.092)
    b(22.91,33,3.51,.174,.21,1.18)
    bead(22.938,80,.101,2.56,.344)
    h(23.178,76,.167,3.516,.28)
    h(23.804,73,.099,2.94,-.42)
    for i,n in enumerate([57,64,69,71,73,76,80,81,85,88]):
        h(24.24+.07*i,n,.086,.981,-.42+.1*i)
def power():
    th(25,30,.223,1.04)
    b(24.941,30,5.11,.145,.19,1.52)
    bow(24.76,4.31,[42,49,57,64,68],.092,.72,1.34)
    pad(24.85,[42,49,54,61,69,73],6.11,.062,.83,1.42)
    for i,n in enumerate([54,61,68,69,61,68,69,73,71,69,68,61]):
        h(25.17+.267*i,n,.113*(.88+.27*np.cos(i)),1.78,.377*np.sin(2*i))
    horn(27.67,49,3.09,.075)
    felt(28.44,64,.086,2.92);felt(29.56,61,.17,3.18)
    bow(27.83,3.99,[38,45,52,57,66],.103,.85,1.15)
    b(28.58,26,3.49,.169,.32,.72)
    flight(29.72,[54,61,64,69,73,76,78],.226,.125)
    for j in range(11):
        bead(31.055+j*.058,[90,85,78,76,73,69,64,61,57,54,50][j],.053,.52,.77-j*.145,.64)
    # Escapement. The dry articulation chases the release of a hinge.
    for j,harmony in enumerate(((42,49,54,61,68),(40,47,52,59,66),(38,45,54,57,64),(35,42,50,57,61),(37,44,52,56,64))):
        at=32.25+j*1.96
        lo=harmony[0]
        th(at,lo-12,.158,.697)
        th(at+1.218,lo,.07,.271)
        b(at,lo-12 if lo>36 else lo,2.195,.102,.04,.583)
        for k,pos in enumerate([0,3,5,7,10,12,13,15]):
            n=harmony[[0,2,1,0,2,1,3,2][k]]
            pin(at+pos*.1225,n,[.144,.102,.091,.123,.072,.085,.072,.071][k],(-1)**k*.24)
        for k,pos in enumerate([0,2,3,6,7,10,12,14]):
            n=harmony[[2,4,3,4,1,3,4,3][k]]
            h(at+pos*.1225,n+(12 if j>1 and k in (3,7) else 0),.075,.81,.49*np.sin(k*1.36))
            if k%2==1:bead(at+pos*.1225,n+12,.047,.74,.41*np.cos(k*.75))
    bow(34.07,4.61,[40,47,56,61,68],.06,1.61,1.33)
    pad(35.31,[45,49,52,57,61],3.45,.042,.51,1.08)
    bow(38.04,4.34,[47,54,61,64],.071,1.12,1.62)
    horn(39.42,44,3.66,.071)
    felt(41.92,66,.151,4.82)
    h(42.27,73,.12,3.81,.54)
    h(42.63,80,.085,2.82,-.28)
    bow(41.47,5.61,[42,49,57,61,68],.086,1.09,2.52)
    b(42.02,30,4.93,.135,.174,1.01)
    pad(42.45,[49,54,57,61,64],4.33,.079,1.39,.886)
    for i in range(14):
        n=[78,80,85,88,93,90,85][i%7]
        bead(43.43+i*.218,n,.063*(1-i/17),1.145,.65*np.cos(i*.314),.52)
    # Quiet umbra. The physical clock in mission.py defines entry and exit times.
    felt(46.71,47,.138,4.57)
    b(46.69,35,4.83,.099,.91,.62)
    bow(46.42,5.17,[47,54,61],.042,1.49,.98)
    for t,n in [(47.76,66),(48.29,62),(49.87,61),(50.65,59)]:
        h(t,n,.083,1.94,.42*np.sin(t))
    bead(51.36,78,.091,1.42,.39)
def thermal():
    pass
def machine():
    pass
def answer():
    pass
if __name__=='__main__':
    opening();power();thermal();machine();answer();r.save()
