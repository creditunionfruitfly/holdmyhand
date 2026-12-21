"""A single, perforated running skin. Side walls go below the waterline."""
from ice import *

band=traps['bandDepth']/2
ribs=apron['slotRibs']
flank=apron['flank']
n=apron['columns']
poles=apron['poles']
gaps=[(i,s) for i,(tag,s,x) in enumerate(course) if tag in ('slot','fracture')]


def shoulder(s,side):
    q=s*tau/apron['stride']
    tongue=.5+.23*cos(q+side)+.19*sin(q*2)+.08*cos(q*4+2)
    return [(half,0),(edge-flank,flank*(.13+tongue*.29)),
            (edge,flank*(.2+tongue*.73)),(edge+flank*(.73+tongue),flank*tongue),
            (edge+flank*(1+tongue),-flank),
            (edge+.8*flank,-apron['depth'])]


def reach(s,x):
    # Blue slows to a pale, aerated surface within a few paces
    # of each mouth. The running surface stays on the survey plane.
    dark=ramp(entry,deep,s)*ramp(mouth,climb,s)
    scuff=.5+.29*cos(s+2*x)+.16*sin(x*3-s/2)+.05*cos(s*7)
    cool=ramp(half/2,half,abs(x))
    t=mix(rgb('white'),rgb('mint'),.11*scuff+.15*cool+.35*dark)
    return tuple(v*(1-.04*cool-.06*scuff) for v in t)


def lip(x,side,s):
    # Interpolate the same broken edge on both tessellations. Inset
    # the fracture into the swept safety band, never widen that band.
    u=(max(-half,min(half,x))+half)*n/(2*half)
    k=floor(u)
    def cut(i):
        return apron['scar']*(.45+.14*sin(i*7+s)+.21*cos(i*3+side)+.10*sin(i))
    return side*(band-((1+k-u)*cut(k)+(u-k)*cut(k+1)))


def strip(a,b):
    anchor=station((a+b)/2)
    along=samples(a,b,round(apron['rows']*(b-a)/chunk))
    across=samples(-half,half,n)
    m=Ice()
    # Ease the material join at either end of the slick with
    # two complementary tints. There is only one face at every point.
    inside=a>=deep and b<=climb
    def tint(k):
        s,x=along[k//len(across)],across[k%len(across)]
        cold=ramp(deep-link,deep,s)*ramp(climb+link,climb,s)
        return reach(s,x) if inside else mix(reach(s,x),rgb('blue'),cold)
    def sample(s,x,z=0):
        for _,gap in gaps:
            if abs(gap-s)<band+j:
                s=gap+lip(x,copysign(1,s-gap),gap)
        return station(s,x,z)-anchor
    m.patch('Glaze' if inside else 'Firn',[[sample(s,x) for x in across] for s in along],tint)
    for side in (-1,1):
        rows=[[sample(s,x*side,z) for x,z in shoulder(s,side)] for s in along]
        m.patch('Firn',[row[:4] for row in rows],inverse=side<0)
        m.patch('Rime',[row[3:] for row in rows],
                lambda k:mix(rgb('white'),rgb('teal'),(k%3)/2),inverse=side<0)
    install(m,'Sheet-'+str(round(a/kerb)),anchor)


def crevasse(i,s):
    p=station(s)
    q=Ice()
    # Real dark recess. Deep planes split and lean inward. The two upper
    # edges meet the preceding and following road meshes exactly.
    for side in (-1,1):
        at=s+side*band
        rim=shoulder(at,side)[:4]
        line=[(-x,z) for x,z in list(reversed(rim))[0:3]]+[(x,0) for x in sorted(set(samples(-half,half,ribs)+samples(-half,half,n)))]+rim[1:]
        rows=[]
        for z in (0,-3*j,-band,-link,-apron['depth']):
            u=min(1,-z/band)
            rows.append([station(s+lip(x,side,s),x,h+z)-p+Vector((0,-side*u*apron['scar']*(.22+.31*sin(6*x+z)
                         +.18*cos(3*x+side)+.13*cos(11*x-z)),0)) for x,h in line])
        q.patch('Blue',rows,lambda k:mix(rgb('mint'),rgb('indigo'),k//len(line)/(len(rows)-1)),inverse=side>0)
        # Flakes caught in the shadow, always below the sole.
        for k,x in enumerate(samples(-edge,edge,n)):
            h=-band/2-.05*sin(k*3)
            q.spike('Rime',(x,side*band,h-kerb),(kerb,kerb,kerb),rgb('blue'),
                    (-2*j,-3*j*side),k,n=tube//2)
    install(q,('Gate-' if i!=gaps[-1][0] else 'Vein-')+str(i),p)
    if i==gaps[-1][0]:
        # The plug falls away as the calving reaches the crossing.
        t=Ice()
        for side in (-1,1):
            face=[(x,lip(x,side,s),0) for x in samples(-half,half,n)]
            t.patch('Glaze',[[(x,0,0) for x,_,_ in face],face],inverse=side<0)
        install(t,'Gate-'+str(i),p)


def bamboos():
    tip,w=apron['tip'],apron['reed']
    span,drop=apron['cloth']
    a=Ice()
    a.bar('Metal',(0,0,-kerb),(0,0,kerb*2),3*w,rgb('steel'))
    a.bar('Bamboo',(0,0,kerb*2),(0,0,tip),w,rgb('honey'),w*.62)
    for z in (tip-drop,tip-2*j):
        a.bar('Duck',(0,0,z-j),(0,0,z+j),w,rgb('coal'))
    for z in (tip/2,tip/2+kerb):
        a.bar('Duck',(0,0,z),(0,0,z+kerb/2),w,rgb('red'))
    a.oval('Bamboo',(0,0,tip),(w,w,w),rgb('amber'))
    shaft=a.make('Staff')
    q=Ice()
    fly=samples(0,1,apron['whip'])
    for k,u in enumerate(samples(0,1,4)[:-1]):
        lo,hi=u,u+.25
        q.patch('Duck',[[(s*span,3*j*sin(s*tau-h)-j*s,h*drop*(1-.56*s)+.02*sin(tau*s))
                         for s in fly] for h in (lo-.5,hi-.5)],rgb('white' if k==2 else 'red'))
    flag=q.make('Cloth')
    for i,s in enumerate(poles):
        for side in (-1,1):
            code=str(i*2+int(side>0))
            at=station(s,side*(edge-flank))
            place(shaft,'Staff-'+code,at)
            place(flag,'Fly-'+code,at+Vector((0,0,tip-drop/2)),sin(i)*apron['flutter'])


def build():
    lo=start
    for a,b in [(s-band,s+band) for i,s in gaps]+[(end,end)]:
        pts=[lo,*[x for x in range(start,end,chunk) if lo<x<a],a]
        pts=sorted(set(pts+[x for x in (deep,climb) if lo<x<a]))
        for u,v in zip(pts,pts[1:]):
            strip(u,v)
        lo=b
    for i,s in gaps:
        crevasse(i,s)
    bamboos()
