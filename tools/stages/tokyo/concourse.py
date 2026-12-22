"""Sunken ticket windows, station kiosks and the two lines of gates."""
from shop import *

plan=finish['station']
stone=tint('glass',.65)
bright=tint('white',.83)
black=tint('night')
pitch=cup/2
lip=joint/2
radius=step/2
arch=step/8


def frame(m,window):
    w=step
    m.box('Cabinet',(0,shelf,clearance/2),(w,unit,clearance),post,m.frame)
    # A ribbed corner canopy. The outer amber glass follows the return.
    for x in (-radius,radius):
        m.box('Tile',(x,0,clearance/2),(cup,shelf,clearance),tint=bright)
        m.led((x,-shelf/2-joint,ledge),post,m.stripe,2*ledge)
        with m.at((x,-reach+shelf,clearance-unit/2),pi/2):
            m.box('Metal',(0,0,0),(unit,cup,unit),joint,stone)
            for s in (-1,1):
                with m.at((0,0,0),pi if s>0 else 0):
                    m.ad(m.icon,(0,-pitch-joint,0),unit-post)
    m.box('Metal',(0,-reach/4,clearance),(w+cup,reach+shelf,gutter),post,stone)
    m.box('Glass',(0,-reach+shelf/2,clearance),(w,cup,unit))
    m.led((0,-reach+shelf/2-pitch-joint,clearance+unit/2-post),w,m.key,post)
    # The station, newsstand and lockers keep separate wayfinding marks.
    legend={'Shelter':'月光駅','Vinyl':'ニュース','Roast':'ロッカー'}[m.id]
    m.tag(legend,(0,-reach+shelf/2-pitch-joint,clearance),arch,m.lamp)
    for i in (-1,1):
        m.box('Ray',(0,-reach/2+i*shelf,clearance-gutter),(w-cup,pitch,post),tint=m.lamp)
        m.ad((9 if m.id=='Shelter' else 6 if m.id=='Vinyl' else 8) if i<0 else m.icon,(i*(radius-arch),-reach+shelf/2-pitch-joint,clearance),unit+cup,arch)
    if not window: return
    m.box('Metal',(0,-shelf,ledge),(w,shelf*2,gutter),post,stone)
    m.box('Tile',(0,-shelf/2,ledge/2),(w,shelf,ledge),tint=m.stripe)
    m.led((0,-shelf-joint,ledge-gutter),w,m.key,post)


def ticket(m):
    # Fictional route made from straight runs with 45-degree interchanges.
    z0=ledge+unit+gutter
    m.quad('Office',(0,0,z0),step-cup,unit*2,bright)
    for j,c in enumerate(['blue','melon','jade']):
        z=z0+shelf*(j-1)
        p=[(-radius+cup,-post,z),(-unit+shelf*(j-1),-post,z),
           (shelf*(j-1),-post,z+cup),(radius-cup,-post,z+cup)]
        m.pipe('Cabinet',p,post,tint(c,.62),6)
        for i in range(-4,5):
            x=i*(shelf+gutter/2)
            f=max(0,min(1,(x-p[1][0])/unit))
            y=z+f*cup
            m.button((x,-pitch,y),pitch,black,'Cabinet',lip,8)
            m.button((x,-pitch-lip,y),pitch-joint,'white','Ray',lip,8)
            m.quad('Cabinet',(x,-pitch,y-gutter),cup,post,black)
    for j in range(-2,3):
        c=spark[(j+2)*3%len(spark)]
        with m.at((j*(unit+cup),-shelf,ledge/2)):
            m.box('Cabinet',(0,0,0),(unit,shelf,seat),post,m.frame)
            m.ad(9,(0,-shelf/2-joint,cup),unit-cup,cup*2)
            m.led((0,-shelf/2-joint,-pitch),unit-cup,c,post)
            m.quad('Glass',(0,-shelf/2-joint,-cup*1.5),shelf,gutter)
            for s in (-1,1):
                m.button((s*cup,-shelf/2-joint,0),post,'jade','Office',joint,6)


def books(m):
    lp=fit['deck']
    for index in range(3):
        z=ledge+gutter+index*(lp+pitch)
        m.box('Metal',(0,-shelf/2,z),(step-cup,shelf,post),tint=stone)
        m.led((0,-shelf-joint,z),step-cup,m.lamp)
        for j in range(-5,6):
            indexArt=(j+5+index*7)%16
            x=(lp+lip)*j
            m.box('Jacket',(x,-cup,z+lp/2),(lp-post,cup,lp),tint=bright)
            m.ad(indexArt,(x,-cup-pitch-lip,z+lp/2),lp-post,lp)
            m.bar('Metal',(x-lp/2,-shelf/2,z+post),(x+lp/2,-shelf/2,z+post),
                  joint,stone,sides=4)
    for i in range(-3,4):
        with m.at((i*arch,-shelf,ledge+pitch),m.rng.uniform(-.15,.15)):
            m.box('Jacket',(0,-cup,pitch),(lp,lp,cup),joint,bright)
            m.quad('Cabinet',(0,-lp+post,pitch),lp,post,black)
            with m.at((0,-cup,cup+lip),pitch=-pi/2):
                m.ad((i+4)%16,(0,0,0),lp)


def lockers(m):
    w=unit
    for x in range(-2,3):
        for j in range(4):
            c=m.stripe if (x+j)%3 else m.key
            with m.at((x*(w+gutter),-shelf/2,gutter+arch*(j+.5))):
                m.box('Cabinet',(0,0,0),(w+pitch,shelf,arch),joint,cover(c,.41))
                m.quad('Metal',(0,-shelf/2-joint,0),w,arch-post,stone)
                for k in (-1,0,1):
                    m.quad('Cabinet',(-cup,-shelf/2-post,cup+k*post),cup,joint,black)
                m.box('Metal',(cup,-shelf/2-post,0),(pitch,post,cup),tint=bright)
                m.led((cup,-shelf/2-post*2,pitch),post,'jade' if j!=(x%4) else 'ruby',joint)
    # Add an overhead locking rail in place of the counter.
    m.box('Metal',(0,0,ledge*2+cup),(step,shelf,gutter),tint=stone)


def gates(m):
    for i in plan['steps']:
        x=i*solid['handrail']
        with m.at((x,0,gutter)):
            m.box('Metal',(0,0,ledge/2),(shelf,unit,ledge),pitch,stone)
            m.box('Cabinet',(0,0,ledge),(shelf,shelf*2,gutter),post,m.frame)
            m.quad('Glass',(0,-unit/2-lip,seat),shelf-post,shelf)
            m.button((0,-unit/2-joint,seat),cup,'jade','Ray')
            m.box('Office',(0,-cup,ledge+pitch),(gutter,cup,joint),tint=m.key)
            m.led((0,-shelf-lip,ledge),shelf-cup,m.lamp)
            m.revolve((0,0,ledge),[(post,0),(post,shelf)],'Metal',stone,8)
            m.box('Cabinet',(0,0,ledge+shelf),(cup,gutter,cup),joint,m.frame)
            if i!=plan['steps'][0]:
                m.box('Jacket',(-shelf,-pitch,seat),(shelf,gutter,unit),post,cover(m.key,.78))
                m.led((-shelf,-cup,seat+cup),shelf,bright,post)


def install():
    kinds=('Ticket','Books','Lockers')
    for index,fixture in enumerate([ticket,books,lockers,gates]):
        m=Bay([7,3,6,4][index])
        if fixture!=gates:
            frame(m,fixture!=lockers)
        fixture(m)
        m.make(kinds[index] if fixture!=gates else 'Turnstile')
        assert min(p.y for p in m.verts)>=-reach
    for i,(y,key) in enumerate(plan['run']):
        place(kinds[key],'Station-'+str(i),(plan['base'],y,gutter),-pi/2)
    for s,row in zip((-1,1),plan['platform'],strict=True):
        for i,(y,key) in enumerate(zip(plan['docks'],row,strict=True)):
            x=plan['arcade'] if y<ring else plan['outer']
            place(kinds[key],'Arcade-'+str(s)+'-'+str(i),(s*x,y,0 if y<ring else gutter),-s*pi/2)
        for i,y in enumerate(plan['hold']):
            place('Turnstile','Entry-'+str(s)+'-'+str(i),(s*(plan['arcade']-bay/4),y,0),-s*pi/2)
