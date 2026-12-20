"""An original elevated six-car express with an enamel crest."""
from district import *

x=solid['viaduct']
deck=rail['deck']
w=rail['width']/2
h=rail['height']
pitch=rail['pitch']
rubber=rail['wheel']


def guideway():
    first=viaduct-solid['far']
    for i in range((solid['reach']-first)//rail['piers']):
        m=Kit()
        length=rail['piers']
        m.box('Tile',(0,0,deck-step/4),(bay,length,step/3),tint=tint('glass'))
        m.box('Tile',(0,0,deck/2-step/4),(w,length/8,deck-step/2),gutter,tint('glass'))
        for s in (-1,1):
            m.bar('Tile',(0,0,deck-step),(s*w,0,deck-step/2),rubber,tint('glass'),sides=8)
            m.box('Tile',(s*(bay/2-gutter),0,deck-gutter),(2*gutter,length,rubber*2))
            m.box('Tube',(s*bay/2,0,deck),(gutter,length,gutter),tint=tint('aqua',.5))
            m.box('Metal',(s*w/2,0,deck-step/24),(gutter,length,step/12))
            for z in (deck+bay,deck+bay+rubber):
                m.bar('Metal',(s*w, -length/2,z),(s*w,length/2,z),gutter/4,sides=4)
        m.bar('Metal',(bay/2,0,deck),(bay/2,0,deck+front),gutter)
        m.bar('Metal',(bay/2,0,deck+front),(-w,0,deck+bay),gutter/2)
        m.box('Office',(0,0,deck-step/2),(bay/2,gutter*2,gutter*2),tint=tint('cream'))
        drop(m,'Guideway-'+str(i),(x,first+(i+.5)*length,0))


def car(lead):
    m=Kit()
    n=solid['divisions']//2
    # Cross sections rise into a broad canopy behind the tip. Two
    # material seams wind round the flanks and join at the nose.
    nose=rail['nose']
    def profile(station):
        r=min(1,station/nose)
        spread=sqrt(r*(2-r))
        rise=r*r*(3-2*r)
        return w*spread,h*rise/3+gutter*2,h*(.23+.25*rise)+rubber
    def point(y,angle,extra=0):
        wide,shoulder,centre=profile(y if lead else nose)
        return ((wide+extra)*cos(angle),y,centre-(shoulder+extra)*sin(angle))
    stops=[gutter]+([nose*j/n for j in range(1,n+1)] if lead else [])+[pitch-gutter]
    rings=[[point(y,i*tau/n) for i in range(n)] for y in stops]
    m.loft(rings,'Cabinet',tint('white'),smooth=True)
    for index in [0,n//2]:
        sign=-1 if index else 1
        for j,key in enumerate(['jade','gold']):
            angle=index*tau/n+sign*(j+1)*pi/n
            delta=sign*pi/n
            for a,b in zip(stops,stops[1:]):
                m.poly([point(a,angle,joint),point(a,angle+delta,joint),
                        point(b,angle+delta,joint),point(b,angle,joint)],
                       [[0,1,2,3]],'Ray',tint(key,.7))
        for j in range(int((pitch-(nose if lead else 0))//rubber//4)):
            y=(nose if lead else 0)+(j+.5)*4*rubber
            with m.at((sign*w,y,h*2/3),sign*pi/2):
                m.box('Glass',(0,0,0),(3*rubber,gutter,2*rubber),gutter/2)
                m.quad('Office',(0,-gutter,0),2.5*rubber,1.5*rubber,tint('cream'))
        if lead:
            m.oval('Tube',(sign*w/3,nose/8,h/3),(rubber/2,rubber,rubber/4),tint('white'))
            m.oval('Glass',(sign*w/3,nose*.7,h*.66),(rubber*1.6,nose/5,rubber*1.4))
    for y in ((nose if lead else 0)+w,pitch-w):
        m.box('Metal',(0,y,rubber),(2*w-gutter,w,rubber),tint=tint('night'))
    return m.make('Pilot' if lead else 'Carriage')


def build():
    guideway()
    head,body=car(True),car(False)
    for i in range(rail['cars']):
        if i==rail['cars']-1:
            place(head,'Train-'+str(i),(x,rail['lead']+(i+1)*pitch,deck),pi)
        else:
            place(body if i else head,'Train-'+str(i),(x,rail['lead']+i*pitch,deck))
