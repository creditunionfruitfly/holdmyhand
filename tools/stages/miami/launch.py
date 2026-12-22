"""Deep-V sport launches with two enclosed cockpits and twin outboards."""
from deco import *

L=marine['length']
B=marine['beam']/2
H=marine['freeboard']
D=marine['draft']
detail=finish['craft']


def sheets(m,points,material,tone,reverse=False,smooth=True):
    n=len(points[0])
    faces=[(a+i,a+n+i,a+n+i+1,a+i+1) for a in range(0,(len(points)-1)*n,n)
           for i in range(n-1)]
    m.poly([p for row in points for p in row],[f[::-1] for f in faces] if reverse else faces,
           material,c(tone),smooth)


def section(u):
    # Fine entry at the stem and full beam until the transom.
    w=B*(1-.95*(1-u)**5-.12*u**3)
    y=L*(u-.5)
    sheer=H*(.84+.36*(1-u)**4+.06*u*u)
    keel=-D+(D+H*.65)*(1-u)**8
    return w,y,sheer,keel


def hull(m,paint,belt):
    stations=line(0,1,marine['stations'])
    profiles=[]
    for u in stations:
        w,y,h,d=section(u)
        profiles.append([(w*x,y,d+f*(h-d)) for x,f in
            ((0,0),(.65,.18),(.74,.18),(.79,.245),(.92,.34),(.9,.36),
             (.97,.47),(1,.76),(1,.82),(1,.955),(.98,1))])
    # Break the vertex normals at every chine and the two rubbing strips.
    for k,tone in enumerate(('indigo','peacock','trim','peacock','shell',paint,paint,belt,'snow','indigo')):
        for hand in [-1,1]:
            rows=[[(x*hand,y,z) for x,y,z in profile[k:k+2]] for profile in profiles]
            sheets(m,rows,'Metal' if k==2 else 'Enamel',tone,hand<0)
    for sign,profile in [(-1,profiles[0]),(1,profiles[-1])]:
        row=profile+[(-x,y,z) for x,y,z in profile[:0:-1]]
        m.poly(row,[range(len(row)) if sign<0 else range(len(row)-1,-1,-1)],'Enamel',c(paint))
    for hand in [-1,1]:
        roof=[]
        edge=[]
        for u in stations:
            w,y,h,d=section(u)
            roof.append([(0,y,h+lip),(w*hand*.98,y,h)])
            edge.append((w*hand*.96,y,h+2*j))
        sheets(m,roof,'Enamel','shell',hand>0)
        m.pipe('Metal',edge,j*1.5,c('trim'),n=5)
        # A fine swept graphic across both sides, kept on the outer skin.
        ribbon=[]
        for u in line(.14,.96,marine['stations']):
            w,y,h,d=section(u)
            v=.62+.063*cos((u-.14)*tau)
            ribbon.append([((w*(.97+.03*(p-.47)/.29)+j)*hand,y,d+p*(h-d)) for p in
                           (v-.088*(1-u),v+j)])
        sheets(m,ribbon,'Enamel',belt,hand<0)
        # Bowsprit safety rails have individual posts and a curved top tube.
        points=[]
        for u in line(.06,.4,8):
            w,y,h,d=section(u)
            x=hand*w*.85
            points.append((x,y,h+lip*3))
            m.bar('Metal',(x,y,h),(x,y,h+lip*3),j*1.5,c('trim'),sides=6)
        m.pipe('Metal',points,j*1.75,c('trim'),n=6)
    for u in (.12,.19,.26):
        w,y,h,d=section(u)
        m.box('Enamel',(0,y,h+lip),(.88*w,lip*2,j*5),2*j,c(paint))
    m.bar('Metal',(0,-L/2,H),(0,-L/2,H*1.36),j*2,c('trim'))
    m.oval('Lamp',(0,-L/2,H*1.36),(lip*.7,)*3,c('shell'))


def finish_hull(m,k,paint,belt):
    n=detail['number'][k]
    for side in [-1,1]:
        # Letter and seat the plate on the chine, following the curvature
        # of each flank. Turn both plates toward the water.
        station=.295
        x,y,h,d=section(station)
        slope=(section(station+j)[0]-section(station-j)[0])/(2*j*L)
        with m.at((side*(x+j),y,d+.854*(h-d)),side*(pi/2-atan2(slope,1))):
            m.box('Metal',(0,0,0),(lip*8,j*3,lip*2.76),j,c('trim'))
            m.quad('Enamel',(0,-j*2,0),lip*7.8,lip*2.36,c('indigo'))
            m.sign(n,(0,-j*4,0),lip*1.87,'shell',material='Enamel')
            for hand in [-1,1]:
                for z in (-lip,lip):
                    m.bar('Metal',(hand*lip*3.5,-j*2,z),(hand*lip*3.5,-j*3,z),j,c('trim'),sides=6)
        # Twin-cleat hawse fittings and lifeline rings.
        for f in (.31,.66,.88):
            w,y,h,d=section(f)
            x=side*w*.86
            m.box('Metal',(x,y,h+3*j),(lip,lip*3,4*j),j,c('smoke'))
            for b in [-1,1]:
                m.bar('Metal',(x,y+b*4*j,h),(x,y+b*4*j,h+lip),2*j,c('trim'),sides=6)
            m.pipe('Metal',[(x,y+j*v,h+lip+j*abs(v)/4) for v in [-13,-4,4,13]],j*2,c('trim'),n=6)
        for u in line(.61,.79,detail['ports']-1):
            w,y,h,d=section(u)
            # The lip around the glass is a half-round pressed-metal return.
            z=d+.889*(h-d)
            with m.at(((w+j)*side,y,z),side*pi/2):
                m.bar('Glass',(0,j*2,0),(0,-j,0),lip*.74,c('indigo'))
                m.arch('Metal',(0,-j,0),lip*.79,lip*.66,2*j,steps=16,tint=c('trim'))
                m.bar('Metal',(-lip,0,lip*.75),(lip,0,lip*.75),j,c('smoke'),sides=6)
        # Split louvre, hinge, seat rail and wiper on the curved screen.
        with m.at((side*B*.4,0,H*.96)):
            edge=[(side*w*B*.394,y*H,z*H) for y,w,z in
                  ((-1.63,.68,.155),(-1.44,.82,.32),(-.51,1,.79),(.52,1,.84),(1.06,.96,.67),(1.42,.8,.13))]
            # Follow the upper outer third of the elliptical bubble.
            m.pipe('Metal',[(x*.702,y,z*.732) for x,y,z in edge],j,c('smoke'),n=6)
            m.pipe('Metal',[(x*.735,y,z*.697) for x,y,z in edge],j,c('trim'),n=6)
            for y in (-.47,.82):
                m.box('Enamel',(side*B*.38,y,lip),(lip,lip*2,lip),2*j,c(belt))
                m.box('Metal',(side*B*.43,y,lip),(4*j,lip,j*3),tint=c('indigo'))
            m.pipe('Metal',[(0,-H*1.69,lip),(-side*lip*2,-H*1.37,H*.43),
                          (-side*lip,-H*.81,H*.736)],j*1.6,c('indigo'),n=5)
            m.bar('Metal',(-side*lip*2,-H*1.37,H*.43),(-side*lip,-H*.81,H*.74),2*j,c('smoke'),sides=6)
            for q in range(detail['bars']):
                m.box('Metal',(side*B*.32,(q-3)*lip-H*1.94,lip/2),
                      (lip*2,j*3,j*2),tint=c('smoke'))
        # Hoses between each outboard and the transom.
        for i in range(3):
            x=side*(B*.41+i*lip)
            m.pipe('Metal',[(x,L/2+lip*(8*t-3),(1-t*t)*H*.7+H*.46)
                            for t in line(0,1,7)],j*2,c('smoke'),n=5)
    # Vent slots and the low navigation radome distinguish both cabin profiles.
    r=detail['beacon']
    if k:
        m.bar('Metal',(0,lip,H*1.87),(0,lip,H*2.08),r*.72,c('smoke'))
        m.box('Enamel',(0,lip,H*2.1),(r*8,lip*2,lip),lip/2,c('snow'))
        m.oval('Enamel',(0,lip,H*2.21),(r,r,r*.72),c('shell'))
        for sign in [-1,1]:
            m.box('Enamel',(sign*r*3.5,lip,H*2.11),(lip,lip*2,lip),tint=c(paint))
    else:
        for sign in [-1,1]:
            x=sign*B*.45
            m.oval('Enamel',(x,lip*3,H*1.89),(r,r*1.72,r*.87),c('trim'))
            m.oval('Lamp',(x,0,H*1.89),(r*.76,j*3,r*.68),c('sunset'))
    # Knurled cap above the lockers and a hatch set into the foredeck.
    for side in [-1,1]:
        for y in [-H*2.09,H*2.36]:
            x=B*.41*side
            h=H+ (0 if y<0 else lip)
            m.bar('Metal',(x,y,h-lip),(x,y,h),r,c('smoke'))
            m.bar('Enamel',(x,y,h),(x,y,h+j),r*.8,c(belt))
            for a in line(0,tau,detail['bolts'])[:-1]:
                m.bar('Metal',(x+r*.86*cos(a),y+r*.86*sin(a),h-j),
                      (x+r*.86*cos(a),y+r*.86*sin(a),h+j),j,c('trim'),sides=5)


def cabin(m,k,paint,belt):
    # Low through-glass fastback inset into the belt. Each bay has
    # weather seals, a separate bolster and a flush inspection hatch.
    h=H*.96
    steps=marine['stations']//2
    for i in [-1,1]:
        with m.at((i*B*.4,0,h)):
            rings=[]
            for y,w,z in [(-1.63,.68,.16),(-1.44,.82,.33),(-.51,1,.82),
                          (.52,1,.87),(1.06,.96,.68),(1.42,.8,.14)]:
                rings.append([(B*.39*w*cos(t),H*y,H*z*sin(t)) for t in line(0,pi,steps)])
            m.loft(rings,'Glass',c('denim',.28),smooth=True,inverse=True)
            for index in (0,2,4,5):
                m.pipe('Enamel',rings[index],2*j,c('indigo' if index%2 else belt),n=6)
            for q in (0,steps//2,steps):
                m.pipe('Metal',[p[q] for p in rings],2*j,c('trim'),n=6)
            m.slab('Enamel',(0,0,0),(.8*B,H*3.32,lip*2),lip*2,c(paint))
            m.box('Leather',(0,H*1.87,lip),(B*.65,H*.52,lip*2),4*j,c('smoke'))
            for x in line(-B*.26,B*.26,5):
                m.box('Metal',(x,H*1.87,lip*2),(j*2,H*.4,j*3),tint=c('trim'))
    m.slab('Enamel',(0,.18*H,h+.88*H),(B*1.48,H*.83,lip),lip*2,c(paint))
    for hand in [-1,1]:
        m.box('Enamel',(hand*B*.53,L*.364,h),(B*.68,B,lip*3),lip*.55,c(belt))
        for q in range(6):
            m.box('Enamel',(hand*B*.53,L*.345+q*lip,h+lip*1.65),
                  (B*.54,4*j,4*j),tint=c('indigo'))
        m.oval('Lamp',(hand*B*.82,0,H*1.14),(lip,lip*1.55,lip*.58),c('mint' if hand>0 else 'coral'))
    m.bar('Metal',(0,H*.46,h+H*.86),(0,H*.86,h+H*1.65),j*2,c('trim'),j)
    m.oval('Lamp',(0,H*.86,h+H*1.65),(lip*.54,)*3,c('lemon'))


def engine(m,paint):
    m.box('Metal',(0,0,H/2),(B*.39,B*.6,H*.82),lip,c('indigo'))
    m.slab('Enamel',(0,lip,H),(B*.62,B*.75,H*.62),lip*2,c(paint))
    m.slab('Enamel',(0,lip,H*1.3),(B*.65,B*.78,H*.26),lip*2,c('indigo'))
    for u in range(4):
        m.box('Metal',(0,B*.47,H-u*lip/2),(B*.46,j*4,j*2),tint=c('smoke'))
    m.bar('Metal',(0,lip,-D),(0,lip,H*.34),lip,c('indigo'),lip*1.6)
    m.bar('Enamel',(0,-lip,-D),(0,lip*4,-D),lip,c('smoke'))
    for i in range(3):
        with m.at((0,lip*4,-D),roll=i*tau/3):
            m.oval('Metal',(lip*1.42,0,0),(lip,lip*.34,lip*.85),c('trim'),n=8,m=4)


def foam():
    m=Deco()
    rng=random.Random(seed)
    # Keep the sheet under the spray. Overlapping curls share a smooth
    # knee, then narrow into streaks flying up and away from the chines.
    def wake(u,t):
        phase=pi*u
        y=L*(u*1.34+detail['chine']-.5)
        spread=sin(phase*.85)**.84
        w=B*(.59+u*.48+spread*(t*1.35+.13))
        z=H*(.39*t+.14)*sin(phase)**.75
        return Vector((hand*w,y,z))
    for hand in [-1,1]:
        for row in range(4):
            strips=[]
            for u in line(0,1,marine['stations']*3):
                p=wake(u,row/4)
                y=p.y
                a=sin(7*tau*u+row)*.21+sin(18*tau*u+2*row)*.105
                h=(1+a+rng.uniform(-.14,.14))*p.z
                strips.append([(p.x-hand*lip*2,y,-lip),
                      (p.x,y,h*.84),(p.x+hand*h*.48,y+h*.44,h),
                      (p.x+hand*h*1.15,y+h*.86,h*.78),(p.x+hand*h*2,y+h,-lip)])
            sheets(m,strips,'Foam','snow' if row%2 else 'seafoam')
        for _ in range(detail['mist']):
            u=rng.uniform(.019,.98)
            t=rng.uniform(0,1)
            root=wake(u,t)
            thick=j*rng.uniform(1,4)
            throw=root.z*rng.uniform(.64,1.75)
            path=[]
            for v in line(0,1,4):
                p=root+Vector((hand*throw*v,throw*v*1.5,throw*(v-v*v*.73)-thick))
                a=thick*(1-v*.94)
                path.append([p+Vector((hand*a,-a/2,-a)),p,p+Vector((-hand*a,a,0))])
            sheets(m,path,'Foam','snow')
            for q in range(4):
                p=root+Vector((hand*throw*rng.uniform(.31,1.2),throw*rng.uniform(.22,2),throw*rng.uniform(.21,1)))
                r=j*rng.uniform(.16,1.18)
                az=rng.uniform(0,pi/2)
                a=Vector((hand*r*cos(az),r*1.5,r*sin(az)))
                b=Vector((0,-r*sin(az),r*cos(az)))
                d=Vector((hand*r,0,-r/2))
                m.poly([p-a,p-b,p+a,p+b,p+d,p-d],
                       [(0,1,4),(1,2,4),(2,3,4),(3,0,4),(1,0,5),(2,1,5),(3,2,5),(0,3,5)],
                       'Foam',c('snow'),True)
    return m.make('Planing')


def fleet():
    trail=foam()
    for i,(y,paint,belt) in enumerate(zip((z for kind,z,x in course if kind=='breaker'),
                                          ('coral','surf'),('lemon','mango'),strict=True)):
        craft=Deco()
        hull(craft,paint,belt)
        cabin(craft,i,paint,belt)
        finish_hull(craft,i,paint,belt)
        for side in (-1,1):
            with craft.at((side*B*.41,L/2+lip*3,0)):
                engine(craft,paint)
        p=(marine['abscissa'],y-marine['runup'],-lip*1.5)
        drop(craft,'Boat-'+str(i),p)
        place(trail,'Spray-'+str(i),p)
