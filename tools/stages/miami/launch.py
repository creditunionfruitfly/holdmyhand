"""Deep-V sport launches with two enclosed cockpits and twin outboards."""
from deco import *

L=marine['length']
B=marine['beam']/2
H=marine['freeboard']
D=marine['draft']


def sheets(m,points,material,tone,reverse=False,smooth=True):
    n=len(points[0])
    faces=[(a+i,a+n+i,a+n+i+1,a+i+1) for a in range(0,(len(points)-1)*n,n)
           for i in range(n-1)]
    m.poly([p for row in points for p in row],[f[::-1] for f in faces] if reverse else faces,
           material,c(tone),smooth)


def hull(m,paint,belt):
    stations=line(0,1,marine['stations'])
    profiles=[]
    def rail_at(u):
        # Fine entry at the stem and full beam until the transom.
        w=B*(1-.95*(1-u)**5-.12*u**3)
        y=L*(u-.5)
        sheer=H*(.84+.36*(1-u)**4+.06*u*u)
        keel=-D+(D+H*.65)*(1-u)**8
        return w,y,sheer,keel
    for u in stations:
        w,y,h,d=rail_at(u)
        profiles.append([(w*x,y,d+f*(h-d)) for x,f in
            ((0,0),(.65,.18),(.74,.18),(.79,.245),(.92,.34),(.9,.36),
             (.97,.47),(1,.76),(1,.82),(1,.955),(.98,1))])
    # Break the vertex normals at every chine and the two rubbing strips.
    for k,tone in enumerate(('indigo','peacock','trim','peacock','shell',paint,paint,belt,'snow','indigo')):
        for hand in [-1,1]:
            rows=[[(x*hand,y,z) for x,y,z in profile[k:k+2]] for profile in profiles]
            sheets(m,rows,'Metal' if k==2 else 'Enamel',tone,hand<0)
    for sign,section in [(-1,profiles[0]),(1,profiles[-1])]:
        row=section+[(-x,y,z) for x,y,z in section[:0:-1]]
        m.poly(row,[range(len(row)) if sign<0 else range(len(row)-1,-1,-1)],'Enamel',c(paint))
    for hand in [-1,1]:
        roof=[]
        edge=[]
        for u in stations:
            w,y,h,d=rail_at(u)
            roof.append([(0,y,h+lip),(w*hand*.98,y,h)])
            edge.append((w*hand*.96,y,h+2*j))
        sheets(m,roof,'Enamel','shell',hand>0)
        m.pipe('Metal',edge,j*1.5,c('trim'),n=5)
        # A fine swept graphic across both sides, kept on the outer skin.
        ribbon=[]
        for u in line(.14,.96,marine['stations']):
            w,y,h,d=rail_at(u)
            v=.62+.063*cos((u-.14)*tau)
            ribbon.append([((w*(.97+.03*(p-.47)/.29)+j)*hand,y,d+p*(h-d)) for p in
                           (v-.088*(1-u),v+j)])
        sheets(m,ribbon,'Enamel',belt,hand<0)
        # Bowsprit safety rails have individual posts and a curved top tube.
        points=[]
        for u in line(.06,.4,8):
            w,y,h,d=rail_at(u)
            x=hand*w*.85
            points.append((x,y,h+lip*3))
            m.bar('Metal',(x,y,h),(x,y,h+lip*3),j*1.5,c('trim'),sides=6)
        m.pipe('Metal',points,j*1.75,c('trim'),n=6)
    for u in (.12,.19,.26):
        w,y,h,d=rail_at(u)
        m.box('Enamel',(0,y,h+lip),(.88*w,lip*2,j*5),2*j,c(paint))
    m.bar('Metal',(0,-L/2,H),(0,-L/2,H*1.36),j*2,c('trim'))
    m.oval('Lamp',(0,-L/2,H*1.36),(lip*.7,)*3,c('shell'))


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
    randomizer=random.Random(seed)
    for hand in [-1,1]:
        # Curl two sheets off each chine. Leave a broken edge against the sea.
        for row in range(3):
            strips=[]
            for u in line(0,1,marine['stations']):
                w=B*(.74+u*(.6+.5*row))
                y=L*(u*1.15-.19+.035*row)
                h=H*sin(u*pi)**2*randomizer.uniform(.35,.83)
                strips.append([(hand*w,y,-lip),(hand*(w+lip*3),y,h),
                               (hand*(w+lip*6),y+lip*5,h*.74)])
            sheets(m,strips,'Foam','snow' if row%2 else 'seafoam')
        for _ in range(marine['stations']*3):
            m.oval('Foam',(hand*B*randomizer.uniform(1.12,2.4),L*randomizer.uniform(.22,.83),
                            H*randomizer.uniform(.13,1.14)),(j*2,j*5,j*2),c('seafoam'),n=4,m=3)
    return m.make('Planing')


def fleet():
    trail=foam()
    for i,(y,paint,belt) in enumerate(zip((z for kind,z,x in course if kind=='breaker'),
                                          ('coral','surf'),('lemon','mango'),strict=True)):
        craft=Deco()
        hull(craft,paint,belt)
        cabin(craft,i,paint,belt)
        for side in (-1,1):
            with craft.at((side*B*.41,L/2+lip*3,0)):
                engine(craft,paint)
        p=(marine['abscissa'],y-marine['runup'],-lip*1.5)
        drop(craft,'Boat-'+str(i),p)
        place(trail,'Spray-'+str(i),p)
