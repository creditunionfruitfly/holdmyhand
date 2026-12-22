"""Service runs, stamped Bell covers and the lights at the two crossings."""
from shop import *
hardware=finish['utilities']
radius=hardware['lid']/2
pins=hardware['pins']
face=hardware['lane']
rotor=hardware['rise']
duct=hardware['air']
staff=hardware['pole']
neck=solid['post']
pitch=cup/2
lip=joint/2
trim=tint('glass',.68)
galv=tint('white',.65)
core=tint('night',.58)


def cover_plate(m):
    r=radius
    m.button((0,0,0),r+joint,core,'Cabinet',lip,2*pins)
    m.arch('Metal',(0,-lip,0),r,r-joint,joint,steps=2*pins,tint=galv)
    m.arch('Metal',(0,-lip,0),r-pitch,r-pitch-joint,lip,steps=2*pins,tint=trim)
    for j in range(pins):
        a=j*tau/pins
        m.button(((r-post)*cos(a),-lip,(r-post)*sin(a)),joint,trim,'Metal',lip,6)
    # The asymmetric Bell crest is inset into each drain cover.
    m.button((0,-lip,0),cup,trim,'Cabinet',lip,2*radial)
    m.button((pitch,-joint,post),post,'gold','Cabinet',lip,8)
    m.button((pitch,-joint-lip,post),joint,core,'Cabinet',lip,6)
    m.poly([(-pitch,-joint,0),(-cup-pitch,-joint,cup),(-cup-pitch,-joint,-cup)],
           [(0,1,2)],'Jacket',galv)
    for s in (-1,1):
        m.arch('Metal',(cup,-joint,s*pitch),pitch,pitch-lip,lip,-pi/2,pi/3,8,galv)
        m.arch('Metal',(0,-joint,0),cup+post,cup+joint,lip,s*pi/2-pi/5,s*pi/2+pi/5,9,galv)
        m.arch('Metal',(0,-joint,0),cup+post*2,cup+joint*3,lip,s*pi/2-pi/5,s*pi/2+pi/5,9,galv)


def fan(m):
    # Slotted intake, blade hub, guard, wall returns and insulated hose.
    w=duct
    m.box('Cabinet',(0,0,0),(w,shelf,unit),post,galv)
    with m.at((-w/6,-shelf/2,0)):
        m.button((0,0,0),rotor+joint,'night','Glass',lip,radial*2)
        m.arch('Metal',(0,-joint,0),rotor+joint,rotor,joint,steps=2*radial,tint=trim)
        for i in range(3):
            with m.at((0,-joint,0),roll=i*tau/3):
                m.poly([(0,0,0),(rotor/2,0,-joint),(rotor,0,-pitch),
                        (rotor*.7,0,gutter),(pitch,0,gutter)],[(0,1,2,3,4)],'Jacket',trim)
        m.button((0,-joint,0),pitch,galv,'Metal',joint,8)
        for i in range(-5,6):
            x=i*rotor/6
            length=sqrt(rotor**2-x**2)
            m.quad('Cabinet',(x,-post,0),lip,length*2,galv)
    for j in range(-5,6):
        m.quad('Cabinet',(w/4,-shelf/2-lip,post*j),w/3,joint,trim)
    m.led((w/4,-shelf/2-lip,rotor),gutter,'jade')
    for s in (-1,1):
        x=s*w/3
        m.pipe('Metal',[(x,shelf,unit/2),(x,shelf,-unit/2),(x,-shelf/2,-unit/2)],post,trim,6)
    m.pipe('Cabinet',[(w/2,0,0),(w/2+gutter,0,0),(w/2+gutter,0,unit),
                      (w/2+gutter,shelf,unit)],post,core,6)


def cables(m):
    # Lower return and upper pair. The quadratic sag shared at each mast
    # makes a continuous run across the frontage. Anchor to the light pole.
    bend=hardware['bend']
    m.bar('Metal',(-shelf,0,neck),(shelf,0,neck),post,trim,sides=6)
    for i in range(hardware['loom']):
        x=(i-1)*cup*2
        z=neck-(i%2)*cup
        m.revolve((x,0,z),[(post,-cup),(post,cup)],'Cabinet',galv,6)
        m.revolve((x,0,z),[(pitch,0),(pitch,post)],'Metal',trim,6)
        pts=[]
        for k in range(radial+1):
            u=k/radial
            pts.append((x,u*chunk,z-4*bend*u*(1-u)+pitch))
        m.pipe('Jacket',pts,joint if i==1 else lip,core,4)
    m.box('Cabinet',(0,-pitch,neck-shelf),(unit,shelf,shelf),post,trim)
    m.quad('Glass',(0,-pitch-shelf/2-lip,neck-shelf),unit-cup,gutter)
    for i in (-1,0,1):
        m.led((i*cup,-pitch-shelf/2-joint,neck-shelf),pitch,'jade' if i else 'gold')
    for i in (-1,1):
        m.pipe('Jacket',[(i*cup*2,0,neck),(i*cup*2,0,neck-shelf),
                         (0,0,neck-shelf*2),(0,0,neck)],joint,core,5)


def pole(m,row):
    # Square service cut-out, band, wayfinder blade and rain hood.
    m.revolve((0,0,gutter),[(rotor,0),(rotor,pitch),(cup,gutter)],'Metal',trim,8)
    m.box('Cabinet',(0,-cup,unit),(cup,post,shelf),joint,core)
    for z in (-cup,cup):
        m.button((0,-cup-post,unit+z),joint,galv,'Metal',lip,6)
    for h in (seat+cup,ledge+pitch,ledge+unit,clearance):
        m.revolve((0,0,h),[(cup,0),(cup,post)],'Metal',galv,8)
    with m.at((0,-cup,ledge+unit)):
        m.box('Metal',(0,0,0),(shelf+post,gutter,shelf+post),joint,trim)
        m.ad(9 if row else 3,(0,-pitch,0),shelf)
        m.box('Metal',(0,-pitch,rotor),(shelf+post,cup,joint),tint=galv)
    # One printed strip under a hood, viewed down the street.
    x=(1 if row else -1)*cup
    with m.at((x,0,clearance)):
        m.box('Cabinet',(0,0,0),(unit,cup,unit*2),joint,core)
        m.ad(9 if row else 6,(0,-pitch-joint,unit/2),unit-post)
        m.tag('駅' if row else '月',(0,-pitch-joint,-unit/2),unit-post,'cream','Ray')
        m.box('Metal',(0,-cup,unit),(unit+pitch,cup*3,post),tint=trim)


def button(m):
    with m.at((0,-cup,ledge)):
        m.box('Cabinet',(0,0,0),(face,cup,face*2),post,tint('gold'))
        m.button((0,-pitch,0),pitch,core,'Cabinet',joint)
        m.button((0,-pitch-joint,0),pitch-joint,'ruby','Ray',post)
        m.led((0,-pitch-joint,cup),gutter,'white')
    with m.at((0,-cup,clearance)):
        m.box('Cabinet',(0,0,0),(unit,cup,2*unit),post,core)
        for i in (-1,1):
            z=i*unit/2
            m.quad('Glass',(0,-pitch-lip,z),shelf+cup,shelf+cup)
            m.box('Metal',(0,-cup,z+shelf-post*3),(unit,cup*2,post),tint=trim)
            mat='Ray' if i<0 else 'Cabinet'
            glow=cover('jade') if i<0 else cover('rust',.23)
            a=pitch if i<0 else lip
            m.button((0,-pitch-joint,z+cup),post*2,glow,mat,lip,8)
            p=(0,-pitch-joint,z+pitch)
            hip=(0,-pitch-joint,z-pitch)
            m.bar(mat,p,hip,post,glow,sides=6)
            for s in (-1,1):
                m.bar(mat,p,(s*(pitch+a),-pitch-joint,z-post),joint,glow,sides=4)
                m.bar(mat,hip,(s*(post+a),-pitch-joint,z-face),joint,glow,sides=4)


def beacon(m,x):
    with m.at((x,0,0)):
        button(m)
    with m.at((x/2,-gutter*2,neck)):
        for j in (-1,0,1):
            p=j*5*gutter
            m.arch('Metal',(p,-gutter,0),face+pitch,face,cup,steps=16,tint=core)
            m.arch('Cabinet',(p,-gutter-pitch,0),face+pitch,face+pitch-joint,
                   shelf,pi/10,pi*.9,10,trim)
            for side in (-1,1):
                m.button((p+side*face,-gutter-pitch,face+pitch),joint,galv,'Metal',lip,6)
        for side in (-1,1):
            m.box('Metal',(side*(unit+cup),cup,gutter*3),(gutter,cup*2,unit),post,trim)
    for side in (-1,1):
        m.box('Metal',(x+side*cup,0,neck-gutter),(post,gutter*3,unit),tint=trim)


def services():
    for name,shape in [('Cover',cover_plate),('Condenser',fan),('Loom',cables)]:
        m=Bay(0)
        shape(m)
        m.make(name)
    for s in (-1,1):
        row=int(s>0)
        for j,station in enumerate(range(solid['ground'],cross,chunk)):
            point=(s*hardware['line'],station+bay,0)
            cover=place('Cover','Iron-'+str(s)+'-'+str(j),point,j*pi/3)
            cover.rotation_euler.x=-pi/2
            inner=hardware['line']-radius-joint
            assert inner>width/2
            place('Loom','Wire-'+str(s)+'-'+str(j),(s*staff,station,0))
            m=Bay(row)
            pole(m,row)
            drop(m,'Guide-'+str(s)+'-'+str(j),(s*staff,station,0))
            # White box under the window on the side without a giant sign.
            far=front if s<0 or station<viaduct-chunk else solid['far']
            xi=s*(far-shelf-gutter)
            for i in range(2):
                bay_id=j*2+i+row
                if bay_id%3: continue
                y=station+i*bay+bay/2-s*(bay/4)
                z=step+unit+gutter
                place('Condenser','Cooler-'+str(s)+'-'+str(bay_id),(xi,y,z),-s*pi/2)
        for i,y in enumerate([cross,ring]):
            m=Bay(row)
            beacon(m,s*front)
            if i==0:
                m.bar('Metal',(s*staff,0,neck),(s*front,0,neck),post,trim,sides=6)
            drop(m,'Pedestal-'+str(s)+'-'+str(i),(0,y,0))
