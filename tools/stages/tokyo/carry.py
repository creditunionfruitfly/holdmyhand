"""Close details on the umbrella grips and luggage at both crossings."""
from rainwear import *


def fingers(m,sign,tag,holding):
    actor=m.actor
    handAt=actor.root('Hand'+tag)
    x,y,z=handAt
    r=palm/10
    knuckle=palm
    with m.bind('Hand'+tag):
        # Radial and ulnar pads wrap around the grip, three open arcs
        # remain visible on the back of a swinging hand.
        m.cloth([(x+sign*r*2,0,z-knuckle,r*1.7,r*4.26),
                 (x+sign*r,0,z-knuckle*.55,r*2.13,r*4.97),
                 (x,0,z-J,r*2.4,r*3.74),(x,0,z+J,r*2.6,r*3.59)],
                 m.skin,0,'Face',n=8)
    for i in range(4):
        end=hand-knuckle
        length=end*[.938,1,.9,.762][i]
        v=(i-1.5)*r*2.016
        p=V((x+sign*2*r,v,z-knuckle+J*.32))
        if holding:
            a=V((sign*r*.06,0,-r*2.48))
            b=V((-sign*r*2.65,0,r*.11))
            c=V((-sign*r*.73,0,r*2.31))
        else:
            a=V((-sign*length*.08,v/13,-length*.43))
            b=V((-sign*length*.148,v/17,-length*.287))
            c=V((-sign*length*.174,0,-length*.191))
        q=p+a
        u=q+b
        tip=u+c
        with m.bind('Curl'+tag):
            m.pipe('Face',[p,q,u,tip],r,m.skin,6 if m.near else 4)
            for point in ((q,u,tip) if m.near else (tip,)):
                m.oval('Face',point,(r,)*3,m.skin,5,4)
            if m.near:
                nail=tip+V((r*sign*(-.79 if holding else .79),0,r*.42))
                m.oval('Face',nail,(r*.32,r*.604,r*.741),
                       tuple(x*.68+.28 for x in m.skin),6,4)
    with m.bind('Thumb'+tag):
        a=V((x,-r*3,z-palm*.54))
        b=a+V((-sign*r*1.42,-2*r,-r*1.61))
        c=b+V((-sign*2*r,(1.28 if holding else -.32)*r,-r*1.67))
        m.pipe('Face',[a,b,c],r*1.31,m.skin,7)
        for point in (b,c):
            m.oval('Face',point,(r*1.33,)*3,m.skin,6,4)


def umbrella(m):
    actor=m.actor
    o=actor.root('Grip')
    k=actor.hand
    # Place the outer tips inside the declared gate at the plant frame.
    # Size the radial cut independently of the wearer's height.
    final=actor.pose(duration)['Grip']@o
    length=radius/actor.scale
    stand=V((-k*arm,-final.y,height+arm*2-final.z))
    # Leave the face clear from the runner’s eye on both lead canopies.
    if actor.k==0: stand.x-=palm*1.5
    centre=o+stand
    ribCount=spec['ribs']
    cap=actor.roof
    dark=shade('night')
    metallic=shade('glass')
    # Rubber handgrip, retaining ring, trigger and hooked return.
    with m.bind('Grip'):
        loop=[o+V((0,J*2.35*(1-cos(t)),-palm*.76-J*2.35*sin(t)))
              for t in [pi*i/8 for i in range(9)]]
        rings=[]
        for j,p in enumerate(loop):
            a=pi*j/(len(loop)-1)
            rings.append([p+V((cos(t),sin(t)*cos(a),sin(t)*sin(a)))*J
                          for t in [tau*i/6 for i in range(6)]])
        m.loft(rings,'Wet',m.dark,smooth=True,inverse=True)
        m.bar('Wet',loop[0],o+V((0,0,palm*.93)),J*1.27,dark,sides=m.n)
        m.oval('Wet',loop[-1],(J,)*3,m.trim,6,4)
        for j in (-1,1):
            z=j*palm*.67
            m.bar('Nickel',o+V((0,0,z)),o+V((0,0,z+J)),J*1.4,m.trim,sides=m.n)
        stem=o+V((0,0,palm*.89))
        ferrule=centre+V((0,0,J*3))
        m.bar('Nickel',stem,centre,J*.61,metallic,sides=m.n)
        m.bar('Wet',stem,stem.lerp(centre,.048),J,m.dark,J*.71,sides=m.n)
        m.bar('Wet',centre,ferrule,J*1.53,dark,sides=m.n)
        m.oval('Nickel',ferrule,(J*1.52,)*3,m.trim,8,4)
        hinge=stem.lerp(centre,.56)
        m.bar('Nickel',hinge,hinge+(centre-stem)*.053,J*1.25,dark,sides=m.n)
        count=m.n//2
        def pt(i,u):
            a=tau*i/ribCount
            t=sin(pi*(i%1))
            r=length*u*(1-.051*t*t)
            z=length*(.295 if cap=='stripe' else .432)*(u**(2 if cap=='dome' else 1.61))
            z+=t*t*J*u*1.92
            return centre+V((r*cos(a),r*sin(a),-z))
        for side in range(ribCount):
            # Radial darts, scallops, contrast tips, taped seam and an
            # independently braced stretcher under each gore.
            stations=[.001,.25,.5,.72,.78,.91,.963,1]
            for n,(a,b) in enumerate(zip(stations,stations[1:])):
                if cap=='stripe':
                    alt=side%4==1 or (side%4==2 and n in (4,5))
                elif cap=='dome':
                    alt=side%4==2 and n>=3
                else:
                    alt=n in (3,5) or side%4==2
                pigment=m.trim if alt else m.coat
                if n==6: pigment=m.coat if alt else m.trim
                if n==3 and cap=='stripe': pigment=dark
                low=[pt(side+i/count,a) for i in range(count+1)]
                high=[pt(side+i/count,b) for i in range(count+1)]
                m.poly(low+high,[(i,i+count+1,i+count+2,i+1) for i in range(count)],
                       'Wet',shade(pigment,.83+.12*cos(side)),True)
            spine=[pt(side,u) for u in stations]
            m.pipe('Weave',spine,J*.266,dark,n=4)
            m.bar('Nickel',hinge,spine[2],J*.29,metallic,sides=4)
            if m.near:
                m.oval('Nickel',spine[-1],(J*.57,)*3,m.trim,5,4)
                light=[pt(side+v/count,1) for v in range(count+1)]
                m.pipe('Tape',light,J*.24,shade('white',.85),4)
        if actor.k==0:
            rim=[pt(i/count,.72) for i in range(ribCount*count+1)]
            m.pipe('Tape',rim,J*.3,shade('white'),4)
        extent=actor.scale*length
        assert extent<span/2
        for f in range(travel,duration+1):
            q=actor.pose(f)['Grip']@centre
            assert abs(q.y)*actor.scale+extent<=span/2+J,(f,actor.name,q.y)


def shoulder(m,side):
    path=[(-side*arm*.64,-.076,top+J*2),
          (-side*arm*.61,-.126,top-palm*.91),(-side*arm*.35,-.156,top-palm*1.67),
          (0,-.159,top-palm*2.8),(side*arm*.69,-.132,hip+palm),
          (side*arm*.91,-.076,hip), (side*arm,.035,hip)]
    with m.bind(lambda p:blend('Hip','Chest',(p.z-hip)/palm)):
        m.ribbon(path,J*1.56,m.dark)
        m.ribbon([V(p)-V((0,J/2,0)) for p in path],J,m.trim)
        m.box('Nickel',path[1],(J*4,J,J*2),J/3,m.dark)
        m.thread([path[0],(-side*arm*.62,.051,top+J*2),
            (-side*arm*.43,.145,top-palm),(.018,.173,top-arm),
            (side*arm*.816,.139,hip+palm),path[-1]],J*1.54,m.dark)


def camera(m):
    s=m.actor.hand
    dark=shade('night',.58)
    # Hold the jacket grip in the hand. The hooded photographer carries
    # the same body as the subscriber with the two-tone umbrella.
    with m.bind('Grip' if m.actor.roof=='hood' else 'Chest'):
        origin=(m.actor.root('Grip')-V((s*palm*.84,0,0))
                if m.actor.roof=='hood' else (0,-.208,top-arm-.08))
        with m.at(origin,yaw=s*pi/16):
            m.box('Wet',(0,0,0),(palm*1.98,palm*.8,palm*1.16),J*.96,dark)
            m.box('Nickel',(0,0,palm*.58),(palm*2,palm*.8,J*1.51),J/2,shade('glass'))
            m.box('Wet',(0,0,palm*.7),(palm*.72,palm*.78,J*2),J/2,m.dark)
            m.bar('Nickel',(-palm*.71,0,palm*.63),(-palm*.71,0,palm*.91),J*1.84,dark)
            m.oval('Tape',(palm*.74,-palm*.43,palm*.36),(J*.55,)*3,m.trim,6,4)
            for y,r,c in [(.28,.56,dark),(.6,.58,m.dark),(.81,.54,dark),
                          (1.12,.52,m.dark),(1.28,.43,shade('blue',.13))]:
                m.bar('Wet',(0,-palm*y,0),(0,-palm*(y+.34),0),palm*r,c,sides=m.n)
            m.oval('Tape',(palm*.12,-palm*1.625,palm*.19),(J/2,)*3,shade('aqua'),6,4)
    if m.actor.roof!='hood':
        for side in (-1,1):
            with m.bind('Chest'):
                m.thread([(side*palm,-J,neck),(side*palm,-.148,top-palm),
                       (side*palm,-.212,top-arm-J)],J*.57,dark)


def luggage(m):
    who=m.actor
    sign=-who.hand
    if who.bag=='camera':
        camera(m)
        return
    if who.bag=='pack':
        with m.bind('Bag'):
            for z,y,x,h,c in [(-.075,.232,.32,.421,m.dark),(-.155,.302,.29,.193,m.coat),
                              (.111,.23,.306,.071,m.trim)]:
                m.box('Weave',(0,y,top-arm+z),(x,palm*1.81,h),J*2.94,c)
            for s in [-1,1]:
                x=s*arm*.42
                m.box('Wet',(x,.387,top-arm-.151),(J*1.83,J*1.46,arm*.913),J/2,m.dark)
                m.box('Nickel',(x,.396,top-arm-.139),(J*3,J,J*3),J/3,m.trim)
            m.box('Tape',(0,.386,top-arm-.177),(arm*.45,J,J),J/4,m.trim)
        for s in (-1,1):
            # A single woven loop, with two welted edges that bend at
            # the same rate as the loaded pack.
            x=arm*.68*s
            path=[(x,.212,top-arm),(x,.081,top+J),(x,0,top+J*2),
                  (x,-.064,top+J*2),(x,-.124,top-palm),(s*arm*.61,-.133,top-arm),
                  (s*arm*.72,-.114,top-arm-palm),(s*arm,-.031,hip+palm),
                  (s*arm,.094,hip+palm),(s*arm*.65,.228,hip+palm)]
            with m.bind(lambda p:blend('Chest','Bag',(p.y-.081)/palm)):
                m.ribbon(path,J*1.85,m.dark)
                for side in (-1,1):
                    welt=[(a+side*J*1.7,b,z) for a,b,z in path]
                    m.thread(welt,J/3,shade(m.trim,.82),n=4)
                m.box('Nickel',path[5],(4*J,J,J*3),J/3,shade('steel',.7))
                m.box('Tape',(path[5][0],-.141,top-arm),(3*J,J/3,J),J/6,m.trim)
        return
    shoulder(m,sign)
    # Blend the adjustable strap between the torso and the bag so
    # neither end comes loose when the hips counter-rotate.
    with m.bind(lambda p:blend('Hip','Chest',(p.z-hip)/palm)):
        m.pipe('Wet',[(sign*arm*1.17,.041,hip),(sign*arm,.035,hip),
                      (sign*arm*.69,-.132,hip+palm)],J*1.26,m.dark,n=5)
    with m.bind('Hip'),m.at((sign*arm*1.17,.041,hip)):
        tote=who.bag=='tote'
        height=palm*(3.42 if tote else 2.14)
        m.box('Weave',(0,0,-height*.36),(palm*1.29,palm*2.88,height),2*J,m.dark if not tote else m.trim)
        m.box('Wet',(sign*palm*.57,0,0),(J*2,palm*2.87,height*.43),J*.77,m.coat)
        m.box('Nickel',(sign*palm*.76,0,-J),(J*2,J*3,J*2),J*.4,shade('cream'))
        for s in (-1,1):
            m.box('Tape',(sign*palm*.71,s*palm*.837,-height*.364),
                  (J,J*1.2,height*.872),J/4,shade(m.coat,.42))
        if tote:
            for s in [-1,1]:
                m.pipe('Weave',[(J*s,-palm,0),(J*s,-palm*.8,palm),
                    (J*s,palm*.6,palm*1.12),(J*s,palm,J)],J*.55,m.trim,n=6)


def finish(m):
    canopy=m.actor.roof!='hood'
    for sign,tag in sides:
        fingers(m,sign,tag,sign==m.actor.hand and (canopy or m.actor.bag=='camera'))
    if canopy: umbrella(m)
    luggage(m)
