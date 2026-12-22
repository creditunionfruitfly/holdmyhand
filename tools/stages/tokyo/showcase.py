"""Records, flowers and a dry place to part with a broken umbrella."""
from shop import *

lp=fit['deck']
single=fit['spindle']
metal=tint('glass',.76)
leaf=tint('jade',.37)
copper=tint('gold',.65)
pitch=cup/2
lip=joint/2
room=wall-shelf


def disc(m,r,accent,centre=False):
    m.button((0,0,0),r,'night','Glass',joint,24)
    m.arch('Metal',(0,-joint,0),r*.92,r*.77,lip,pi/4,pi/2,6,metal)
    m.arch('Metal',(0,-joint,0),r*.95,r*.85,lip,pi*1.25,pi*1.5,6,metal)
    m.button((0,-joint,0),r*.36,accent,'Cabinet',lip)
    if centre:
        m.button((0,-post,0),joint,'white','Metal',post)


def platter(m):
    w=lp*1.5
    m.box('Metal',(0,0,0),(w,lp+pitch,cup),joint,metal)
    m.led((0,-(lp+pitch)/2-lip,0),w-pitch,'aqua',lip)
    x=w/2-pitch
    with m.at((-post,0,pitch),pitch=-pi/2):
        disc(m,lp/2,m.stripe,True)
    m.revolve((x,cup,pitch),[(post,0),(post,pitch)],'Metal',metal,8)
    m.pipe('Metal',[(x,cup,cup),(x,0,cup),(x-pitch,-pitch,cup-post),
                    (x-gutter,-pitch,cup-post)],lip,m.lamp,6)
    m.box('Cabinet',(x-gutter,-pitch,cup-post),(post,joint,post),tint=m.stripe)
    for i in (-1,1):
        m.revolve((i*x,-cup,pitch),[(post,0),(post,joint)],'Ray',m.key,8)


def speaker(m):
    h=unit*3
    m.box('Cabinet',(0,0,h/2),(unit,shelf,h),post,m.frame)
    for j in range(3):
        r=unit*.4 if j<2 else lp/2
        point=(0,-shelf/2,(j+.5)*unit)
        with m.at(point):
            m.arch('Metal',(0,-joint,0),r,r-joint,post,steps=24,tint=metal)
            m.arch('Ray',(0,-post,0),r-post,r-post-lip,joint,steps=24,tint=m.stripe)
            with m.at((0,0,0),pitch=pi/2):
                m.revolve((0,0,0),[(r*.36,lip),(r-post,post),(r-joint,post)],
                          'Glass',m.dark,16)
                m.oval('Metal',(0,0,lip),(r/3,r/3,r/4),metal,12,6)
        for sx in (-1,1):
            for sz in (-1,1):
                m.button((point[0]+r*sx,point[1],point[2]+r*sz),lip,'white','Metal',lip,6)


def records(m):
    m.box('Cabinet',(0,0,ledge/2),(6*unit,shelf*2,ledge),post,m.frame)
    m.slats(-shelf,ledge/2,unit*6,ledge-cup,radial*2,metal)
    m.led((0,-shelf-post,ledge-post),unit*6,'aqua',post)
    m.tag('音',(0,-shelf-post,ledge/2),unit,'petal')
    for i in range(-2,3):
        with m.at((i*unit,0,ledge+pitch)):
            if i%2:
                platter(m)
                continue
            # Loose black records peek out from inclined sleeves.
            m.box('Cabinet',(0,0,0),(lp+pitch,shelf+cup,cup),tint=m.dark)
            for j in range(6):
                with m.at((0,(j-3)*pitch,0),pitch=-(j+1)*pi/48):
                    m.box('Jacket',(0,0,lp/2),(lp,lip,lp),tint=tint(spark[(i+j)%8]))
                    if j==0: m.ad((i+4)%16,(0,-lip,lp/2),lp-post)
            with m.at((0,0,lp*.7)):
                disc(m,lp/2,'ruby')
    for i in (-1,1):
        with m.at((i*room,cup,gutter),yaw=-i*pi/20):
            speaker(m)
    for k in range(3):
        for i in range(-3,4):
            x,z=unit*i,ledge+lp+k*unit
            with m.at((x,depth/2,z)):
                if (k+i)%2==0:
                    m.lightbox((0,0,0),lp+pitch,lp+pitch,(i+7+k)%16)
                else:
                    disc(m,single,spark[i+k])
        m.box('Metal',(0,depth/2,z-lp/2-pitch),(room*2,shelf,post),tint=metal)
        m.led((0,depth/2-shelf/2-lip,z-lp/2-pitch),room*2,m.stripe,post)
    # A listening pair hangs from the lip.
    with m.at((unit,-shelf-post,ledge-single)):
        m.arch('Metal',(0,0,0),single,single-joint,joint,0,pi,12,metal)
        for i in (-1,1):
            m.button((i*single,0,0),pitch,m.dark,'Cabinet',pitch)
            m.button((i*single,-pitch,0),post,m.stripe,'Office',lip)


def daisy(m,c):
    # One fluted strip per petal, tangent edges meeting in a warm centre.
    n=fit['petals']
    for i in range(n):
        with m.at((0,0,0),i*tau/n):
            pts=[(0,0,0),(-post,pitch/2,lip),(-joint,pitch,post),
                 (0,pitch+lip,post),(joint,pitch,post),(post,pitch/2,lip)]
            m.poly(pts,[(0,1,2,3,4,5)],'Jacket',lambda j:cover(c,.66 if j==0 else 1),True)
    m.oval('Jacket',(0,0,joint),(post,post,joint),m.lamp,6,4)


def bunch(m,c,count):
    m.revolve((0,0,0),[(cup,0),(single,shelf),(single+joint,shelf+joint),
              (single-lip,shelf+joint),(single-post,shelf-post)],
              'Metal',metal,10)
    m.revolve((0,0,shelf/2),[(cup+post+lip,0),(cup+post+joint,pitch)],'Jacket',m.stripe,10,False)
    for j in range(count):
        a=tau*j/count
        x=(pitch if j%2 else cup)*cos(a)
        y=(pitch if j%2 else cup)*sin(a)
        p=(x,y,unit+m.rng.uniform(0,pitch*3))
        m.bar('Cabinet',(0,0,shelf-post),p,lip,leaf,sides=4)
        m.poly([(0,0,shelf),(x+post,y+post,ledge/2),
                (2*x,2*y,p[2]-post),(x-post,y-post,ledge/2)],[(0,1,2,3)],'Jacket',leaf)
        with m.at(p,a/6,pi/3+m.rng.random()*.47,m.rng.uniform(-.65,.65)):
            daisy(m,c if j%4 else m.stripe)


def garden(m):
    # Split the stand down the middle. A staggered aisle makes the
    # different heights readable from the side and leaves an entry.
    for side in (-1,1):
        for row in range(3):
            with m.at((side*unit*2,(row-1)*unit,gutter+row*shelf)):
                if row:
                    m.box('Cabinet',(0,0,-row*shelf/2),(unit*3,unit,row*shelf),post,m.frame)
                m.led((0,-unit/2,0),unit*3,m.lamp,post)
                for i in range(3):
                    colour=['petal','gold','lilac','white','melon','ruby'][(row*2+i+side)%6]
                    with m.at(((i-1)*unit,0,0)):
                        bunch(m,colour,6)
        m.lightbox((side*unit*3,0,clearance-shelf),unit,unit,7)
    for j in range(-2,3):
        x=unit*j
        m.pipe('Metal',[(x-shelf/3,0,clearance),(x,0,clearance-shelf),
                        (x+shelf/3,0,clearance)],lip,m.dark,4)
        m.revolve((x,0,clearance-shelf),[(cup,-cup),(single,post)],'Jacket',copper,8)
        for i in range(6):
            with m.at((x,0,clearance-shelf),i*pi/3):
                m.oval('Jacket',(0,cup,0),(pitch,cup,post),leaf,6,4)
                with m.at((0,single,0),pitch=pi/3):
                    daisy(m,'petal' if i%2 else 'gold')
    m.slats(depth-gutter,ledge,wall*2,ledge*2,radial*2,m.lamp,'Cedar')
    m.box('Cabinet',(0,depth-gutter-cup,ledge+unit),(unit+cup,cup,unit+cup),post,m.frame)
    m.tag('花',(0,depth-gutter-cup*2,ledge+unit),unit,'petal')
    for s in (-1,1):
        m.box('Ray',(0,-shelf*2,clearance+s*post),(wall*2-cup,post,post),tint=m.lamp)


def hook(m,x,z):
    m.bar('Metal',(x,0,0),(x,0,z),joint,metal,sides=6)
    m.arch('Cabinet',(x+pitch,0,z),pitch+joint,pitch-joint,post,0,pi,8,copper)
    m.bar('Cabinet',(x+cup,0,z),(x+cup,0,z-post),joint,copper,sides=6)


def parasol(m,c,d):
    # Return a hem on each scallop. The ribs remain visible beneath
    # the overhang. Paint one stripe on each separate panel.
    def point(t,r,z):
        return (r*cos(t),r*sin(t),z)
    for j in range(radial):
        pts=[]
        for k in range(3):
            a=(j+k/2)*tau/radial
            pts.extend([point(a,joint,0),point(a,unit*.62,-pitch),
                        point(a,unit-post,-cup-post+k%2*joint),
                        point(a,unit-k%2*post,-cup*1.5+k%2*post)])
            if not k:
                m.pipe('Metal',[(x,y,z-joint) for x,y,z in pts],lip,metal,4)
        m.poly(pts,[(i,i+1,i+5,i+4) for i in (0,1,4,5)],'Jacket',
               lambda k:cover(c,.68 if j%2 else 1),True)
        with m.at(pts[5]):
            m.oval('Office',(0,0,0),(post,post,lip),cover(d,.45),6,4)
        m.poly(pts,[(2,3,7,6),(6,7,11,10)],'Office',cover(d,.56))
    m.bar('Metal',(0,0,-seat),(0,0,pitch),joint,copper,sides=6)
    m.oval('Metal',(0,0,pitch),(post,post,post),metal,6,4)


def umbrellas(m):
    for col in (-1,0,1):
        x=unit*2.5*col
        m.box('Metal',(x,-cup,seat/2),(unit*2,shelf,seat),post,m.frame)
        m.led((x,-cup-shelf/2-joint,seat-post),unit*2-cup,m.stripe,post)
        m.box('Ray',(x,-shelf,clearance+cup),(unit*2-cup,post,post),tint=m.lamp)
        m.ad(8 if col==0 else 15,(x,-cup-shelf/2-lip,seat/2),unit)
        for j in range(5):
            with m.at((x+(j-2)*2*gutter,-cup,seat-cup),roll=(j-2)*.08):
                hook(m,0,seat)
                c=spark[(col*3+j)%8]
                m.revolve((0,0,0),[(post,0),(pitch,shelf),(pitch-lip,shelf+post),
                          (pitch+lip,unit),(pitch,unit-lip)],'Fabric',c,8)
                m.revolve((0,0,shelf),[(pitch+lip,0),(pitch+lip,post)],'Office',m.lamp,8,False)
        with m.at((x,0,ledge*2),col*pi/10,pi*.43):
            parasol(m,spark[(col+1)*2],'white')
    for s in (-1,1):
        x=s*(wall-shelf/2)
        m.box('Metal',(x,cup,ledge),(cup,unit,2*ledge),post,m.frame)
        with m.at((x,-cup,ledge*2),-s*pi/6):
            m.box('Glass',(0,0,0),(shelf+post,cup,unit*1.5),joint)
            m.tag('雨傘',(0,-pitch-joint,0),shelf,m.lamp,vertical=True)


def furnish(m):
    m.soffit()
    m.canopy()
    m.fascia()
    {'Vinyl':records,'Bouquet':garden,'Shelter':umbrellas}[m.id](m)
