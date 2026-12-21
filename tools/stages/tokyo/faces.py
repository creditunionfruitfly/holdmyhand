"""Original commuter profiles, with coloured lid margins and swept rain silhouettes."""
from rainwear import *
from math import exp,acos

breadth,depth,high=spec['face']
w=breadth/2
d=depth/2


def skull(m):
    # Ring sections from chin to crown. Keep enough radial resolution
    # at the front for orbital recesses and a continuous nose bridge.
    n=m.n*3 if m.near else m.n*2
    strong=m.actor.cut in ('crop','cap')
    jaw=1.06 if strong else .91
    angle=.015*(m.actor.skin-2)
    profile=[(0,.21,-.604,.14),(.035,.47*jaw,-.425,.39),(.082,.66*jaw,-.32,.53),
             (.155,.8*jaw,-.19,.67),(.22,.85,-.12,.71),(.294,.91,-.062,.76),
             (.332,.93,-.02,.805),(.36,.95,-.01,.826),(.43,1,0,.845),
             (.495,.985,.015,.85),(.535,.976,.021,.878),
             (.59,.98,.042,.929),(.655,.975,.045,.96),(.75,.95,.058,.954),
             (.842,.851,.072,.858),(.905,.67,.102,.69),(.966,.448,.137,.43),
             (.994,.185,.15,.19)]
    rings=[]
    for z,r,centre,ry in profile:
        points=[]
        for i in range(n):
            a=tau*i/n
            x=r*sin(a)
            front=max(0,cos(a))
            y=centre-ry*cos(a)
            nose=(.192+angle)*exp(-(x/.215)**2-((z-.343)/.072)**2)
            ridge=.116*exp(-(x/.147)**2-((z-.434)/.121)**2)
            orbit=exp(-((abs(x)-.411)/.29)**2-((z-.468)/.058)**2)
            y-=front*(nose+ridge-.068*orbit)
            # A slightly flatter frontal arc than the back of the head.
            y-=.121*sin(a)**2*front
            # Taper the skull inside the coiffure. The crown of the
            # hair has its own silhouette and should not share the skin.
            scalp=ease((z-.605)/.175)
            points.append((w*x*(1-.17*scalp),d*y*(1-.18*scalp),chin+z*high))
        rings.append(points)
    def blush(i):
        a,z=tau*(i%n)/n,profile[i//n][0]
        if z>.78: return m.hair
        light=.85+.15*cos(a)
        cheek=exp(-((z-.36)/.098)**2-((abs(sin(a))-.59)/.29)**2)*max(0,cos(a))
        return tuple(v*light*(1+cheek*(.09 if k==0 else -.112)) for k,v in enumerate(m.skin))
    m.loft(rings,'Face',blush,smooth=True)
    for s,t in sides:
        m.oval('Face',(s*w*.102,-d*.948,chin+high*.311),
               (w*.07,w*.109,w*.036),shade(m.skin,.45),6,4)
        if m.actor.cut=='bob' or m.actor.roof=='hood': continue
        ear=(s*w,d*.08,chin+high*.415)
        m.oval('Face',ear,(w*.177,w*.193,high*.143),shade(m.skin,.85),8,5)
        if m.near:
            m.oval('Face',(s*w*1.122,0,ear[2]),(w*.06,w*.124,high*.082),shade(m.skin,.43),6,4)
            m.oval('Nickel',(s*w*1.116,d*.05,chin+high*.306),(J*.38,)*3,m.trim,6,4)


def eyes(m):
    dark=shade(m.hair,.29)
    eyeColour=shade(m.hair,1.5)
    for sign,_ in sides:
        # The skin surface is curved. Lay out the lash, sclera and iris
        # in one tangent frame just in front of the orbital rim.
        q=(sign*w*.409,-d*.74,chin+high*.47)
        a=sign*pi*.082
        r=high*.071
        with m.at(q,a,roll=-sign*pi*.024):
            m.oval('Face',(0,r*.33,0),(r*1.18,r*.59,r*.692),shade(m.skin,.84),10,6)
            m.oval('Wet',(0,0,0),(r*1.02,r*.39,r*.39),shade('cream',.85),10,6)
            m.oval('Wet',(0,-r*.32,0),(r*.35,r*.127,r*.358),eyeColour,8,5)
            m.oval('Wet',(0,-r*.41,0),(r*.205,r*.08,r*.255),dark,8,5)
            if m.near:
                m.oval('Tape',(r*.11,-r*.52,r*.148),(r*.093,)*3,shade('white'),5,3)
            m.pipe('Face',[(-r,-r*.17,0),(-r*.38,-r*.34,r*.28),
                    (r*.14,-r*.31,r*.309),(r*.72,-r*.26,r*.18),(r*1.04,-r*.12,0)],
                    r*.078,dark,n=4)
            m.pipe('Face',[(-r*.84,-r*.19,-r*.15),(0,-r*.29,-r*.29),
                    (r*.89,-r*.17,-r*.102)],r*.045,shade(m.skin,.52),n=4)
        # Follow the curvature of the brow bone in front of the eyelids.
        curve=[(.181,.816,.818),(.31,.805,.949),(.458,.758,1.069),
               (.599,.691,1),(.67,.625,.847)]
        m.pipe('Weave',[(x*sign*w,-y*d,q[2]+z*r) for x,y,z in curve],
                r*(.16 if m.actor.cut=='crop' else .141),dark,n=5)


def lips(m):
    colour=tuple(v*k for v,k in zip(m.skin,(.85,.4,.47)))
    n=m.n
    def point(t,b):
        u=abs(t)
        z=(.155+.023*t*t+b*(1-u*u))*high
        return (t*w*.316,-d*(.819+.058*(1-u*u)),chin+z)
    upper,lower,crease=[],[],[]
    for j in range(n+1):
        t=2*j/n-1
        upper.append(point(t,.027-.009*exp(-(t/.17)**2)))
        lower.append(point(t,-.033))
        crease.append(point(t,0))
    for row,pigment in [(upper,colour),(lower,shade(colour,1.23))]:
        m.poly([*row,*crease],[(i,i+1,i+n+2,i+n+1) for i in range(n)],'Face',pigment,True)
    m.pipe('Face',crease[1::2],J/13,shade(colour,.38),n=4)


def glasses(m):
    if m.actor.name not in ('press','keyline','plaza','mono'):
        return
    z=chin+high*.475
    y=-d*.918
    for s,_ in sides:
        with m.at((s*w*.438,y,z),s*pi/22):
            m.arch('Nickel',(0,0,0),w*.337,w*.296,J*.33,steps=m.n*2,tint=shade('steel',.4))
        m.pipe('Nickel',[(s*w*.756,y+J/2,z),(s*w,0,z),
               (s*w,d*.25,z-J)],J*.129,shade('steel'),n=4)
    m.bar('Nickel',(-w*.135,y-J*.33,z),(w*.135,y-J*.33,z),J*.147,m.trim,sides=5)


def style(m):
    key=m.actor.cut
    n=m.n*2
    crown=height+J
    # At the temples an exposed hairline slopes into longer back layers.
    def point(a,t,delta):
        side=sin(a)
        front=cos(a)
        # Use the height of the hairline on the head, not a fractional
        # rotation of a hemisphere. Dip in front of the ears.
        hem=.485+.235*max(front,0)-.233*max(-front,0)
        hem-=.115*abs(side)**8+.032*sin(a*3+1)
        end=acos(max(-1,min(1,(hem-.49)/.565)))
        b=t*end
        x=(w*1.115+delta)*sin(b)*side
        y=d*.064-(d*1.125+delta)*sin(b)*front
        z=crown-(high*.565+delta)*(1-cos(b))
        return Vector((x,y,z))
    def strand(a,t):
        return point(a,t,J*.18*sin(11*a+5*t))
    rows=[[strand(tau*j/n,t) for j in range(n)] for t in (.02,.25,.45,.595,.75,.88,.97,1.015)]
    m.loft(rows[::-1],'Weave',lambda i:shade(m.hair,.84+.16*cos(6*tau*i/n)),cap=True,smooth=True)
    m.oval('Weave',(0,d*.14,chin+high*.78),(w*.94,d*.908,high*.256),m.hair,m.n,7)
    if m.near:
        for i in range(-9,10):
            a=pi*i/10
            ribbon=[]
            for t in (.13,.51,.825,1.01,1.077):
                k=a+.57*(1-t)
                side=.067*sin(pi*(t-.11))+.009
                ribbon.extend([point(k-side,t,J*.12),point(k,t,J*.36),point(k+side,t,J*.12)])
            m.poly(ribbon,[(i,i+1,i+4,i+3) for i in range(12) if i%3!=2],
                   'Weave',shade(m.hair,1+(i%5)*.205),True)
    if key=='knot':
        m.oval('Weave',(0,d*.98,height-J),(w*.82,w*.82,w*.81),m.hair,m.n,7)
        m.oval('Wet',(0,d*.81,height-palm*.46),(w*.84,w*.72,w*.49),m.trim,m.n,6)
    if key=='cap':
        m.oval('Weave',(0,0,height-J),(w*1.19,d*1.13,high*.245),m.dark,m.n,6)
        m.oval('Wet',(0,-d*.919,height-J*2),(w,d*.68,J*.65),m.coat,m.n,5)
        m.box('Tape',(0,-d*1.08,height),(J*2,J/2,J),J/6,m.trim)
    if m.actor.roof=='hood':
        # An open shell wraps the head, joined to the cord at the rim.
        def hood(y,widen,lift):
            return [(w*widen*cos(t),d*y,chin+high*(.51+lift*sin(t)))
                    for t in [-pi/2+tau*j/n for j in range(n)]]
        rings=[hood(*v) for v in [(-.67,1.14,.59),(-.49,1.38,.666),
            (.17,1.51,.716),(.79,1.35,.603),(1.2,1.12,.453),(1.46,.61,.25),(1.5,.21,.091)]]
        m.loft(rings,'Wet',m.coat,cap=False,smooth=True,inverse=True)
        m.poly(rings[-1],[range(n)],'Wet',m.coat)
        loop=hood(-.694,1.14,.59)
        m.pipe('Weave',loop+[loop[0]],J*.55,m.trim,6)
        return
    if key=='tail':
        m.oval('Wet',(0,d,chin+high*.72),(.46*w,)*3,m.trim,m.n,5)
        with m.bind('Locks'):
            m.cloth([(0,d*1.47,top,w*.265,J),(0,d*1.36,chin,w*.45,w*.33),
                     (0,d*1.42,chin+high*.61,w*.48,w*.56),
                     (0,d,chin+high*.744,w*.37,w*.41)],m.hair,.28)
    if key=='bob':
        # The bob falls as one continuous sheet around the nape.
        with m.bind(lambda p:blend('Locks','Face',(p.z-chin)/palm)):
            rows=[]
            for z,rx,ry,crop in [(-.08,1.16,1.18,.81),(-.025,1.24,1.19,.765),
                                  (.29,1.21,1.23,.76),(.53,1.135,1.153,.742),
                                  (.68,1.055,1.065,.721),(.8,.922,.97,.625)]:
                points=[]
                for j in range(n+1):
                    t=pi+crop*pi*(2*j/n-1)
                    points.append((rx*w*sin(t),d*(.092-ry*cos(t)),
                                   chin+z*high+J*cos(4*t)*max(0,.58-z)))
                rows.append(points)
            m.poly([p for row in rows for p in row],
                   [(a,a+1,a+n+2,a+n+1) for i in range(len(rows)-1)
                     for j in range(n) for a in [i*(n+1)+j]],
                   'Weave',lambda i:shade(m.hair,1+.21*cos(i%(n+1))),True)
    if key in ('tail','bob','knot'):
        for s,_ in sides:
            rows=[]
            for x,y,z,r in [(.91,-.41,.22,.03),(1,-.48,.45,.05),(.94,-.61,.633,.117),
                            (.72,-.8,.755,.18),(.48,-.807,.815,.218),(.147,-.698,.905,.087)]:
                rows.append([(w*(s*x+r*cos(tau*i/6)),d*(y+r*sin(tau*i/6)),chin+high*z)
                            for i in range(6)])
            m.loft(rows,'Weave',shade(m.hair,1.25),smooth=True)


def face(m):
    with m.bind('Neck'):
        m.bar('Face',(0,0,top),(0,0,chin+palm),palm*.61,shade(m.skin,.71),palm*.57,m.n)
    with m.bind('Face'):
        skull(m)
        eyes(m)
        lips(m)
        glasses(m)
        style(m)
