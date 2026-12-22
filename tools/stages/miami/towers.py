"""Three rescue station silhouettes. The paint and emblems are our own."""
from deco import *
import market

signal=finish['station']

H=solid['hut']
post=H/2
plank=H/finish['recipe']['boards']
schemes=[('coral','lemon','surf','lagoon'),('lagoon','punch','shell','lemon'),
         ('mango','mint','peacock','coral')]


def lifering(m,position,r,colour):
    # Revolve a padded cross-section, changing the four bands to white.
    with m.at(position):
        for k in range(8):
            rings=[]
            for t in line(k*pi/4,(k+1)*pi/4,4):
                row=[]
                for i in range(8):
                    u=tau*i/8
                    rho=r*(1+.222*cos(u))
                    row.append((rho*cos(t),r*.222*sin(u),rho*sin(t)))
                rings.append(row)
            m.loft(rings,'Enamel',c('snow' if k%2 else colour),cap=False,smooth=True)
        m.arch('Timber',(0,0,0),r*1.36,r*1.29,2*j,tint=c('shell'))
        for hand in [-1,1]:
            m.bar('Timber',(hand*r*.45,0,r),(hand*r*.5,lip,rail*.54),j*1.4,c('shell'),sides=5)


def basement(m,k):
    body,cap,railway,trim=schemes[k]
    for hand in (-1,1):
        x=hand*post*.8
        # Slide skids and inclined struts. Offset the two diagonals in depth.
        m.box('Timber',(x,0,0),(plank*2,bay,lip*3),lip/2,c(railway))
        for end in (-1,1):
            foot=(x,end*post,lip)
            summit=(x*.7,end*post*.66,deck)
            m.bar('Timber',foot,summit,lip*1.65,c(body),sides=4)
            y=end*post
            a=(-x,y-.15*hand,lip*2)
            b=(x*.7,y*.66-.15*hand,deck-lip)
            m.bar('Metal',a,b,lip*.57,c('trim'),sides=5)
            m.bar('Metal',(x,y-lip,lip*3),(x,y+lip,lip*3),lip*.82,c('trim'),sides=8)
    for hand in (-1,1):
        x=hand*rail
        m.box('Timber',(x,-post,deck/2),(lip*2,post*.4,plank),tint=c('rust'))
        for end in [-1,1]:
            xx=hand*(rise/2-lip*1.5)
            z=deck/2+lip*end
            m.bar('Metal',(xx,-post*1.15,z),(xx,-post*1.15-lip-j,z),j*2,c('trim'))
    m.box('Timber',(0,-post*1.15,deck/2),(rise,lip*2,deck/4),lip/2,c(trim))
    m.sign('MIAMI BEACH',(0,-post*1.15-lip-3*j,deck/2),H/11,
           'peacock' if k==1 else 'snow',material='Enamel')
    m.slab('Timber',(0,0,deck-lip*1.5),(rise+4*lip,bay-lip*4,lip*3),lip*2,c(cap))
    for x in [-post,post]:
        m.box('Timber',(x,0,deck-lip*4),(lip*3,bay-lip,lip*2),tint=c(railway))
    for hand in (-1,1):
        with m.at((rise*hand/2,0,deck),pi/2):
            m.rail(bay-rail/2,rail,cap)
        with m.at((0,hand*(bay-rail/2)/2,deck)):
            m.rail(rise,rail,cap)
    # Emergency call box and hinged shutter to the right of the life ring.
    m.box('Enamel',(rail,-bay*.45,deck+rail*.52),(rail*.55,plank,rail*.7),j*2,c('snow'))
    m.box('Enamel',(rail,-bay*.45-lip,deck+rail*.52),(rail*.4,2*j,rail*.49),tint=c('peacock'))
    for w,h in ((lip*2.5,lip*.8),(lip*.8,lip*2.5)):
        m.quad('Inlay',(rail,-bay*.45-lip*1.25-w*j,deck+rail*.52),w,h,c('lemon'))
    lifering(m,(-rail,-bay*.46,deck+rail*.46),rail*.36,'coral')
    # Low ladder at the sheltered rear of the hut.
    for x in (-H/6,H/6):
        m.bar('Timber',(x,rise,0),(x,bay*.45,deck),lip*.72,c(trim),sides=4)
    for i in range(1,8):
        m.box('Timber',(0,rise+(bay*.45-rise)*i/8,deck*i/8),(H/3,plank,lip),tint=c('shell'))


def roof(m,k,z):
    body,cap,railway,trim=schemes[k]
    if k==0:
        # Fold the standing seams over a wing profile.
        for a,b in zip([-1,-.26,.55],[-.26,.55,1]):
            a*=rise*.54
            b*=rise*.54
            h=lambda x:z+abs(x)*.19
            for i in range(10):
                y=rise*(i-5)/10
                m.poly([(x,y+q*rise/10,h(x)) for x,q in ((a,0),(b,0),(b,1),(a,1))],
                       [(0,1,2,3)],'Ribbon',c(cap if i%3 else trim))
                m.bar('Enamel',(a,y,h(a)),(b,y,h(b)),2*j,c(cap),sides=5)
            m.bar('Enamel',(a,-rise/2,h(a)),(b,-rise/2,h(b)),lip,c(trim),sides=6)
    elif k==1:
        # Rounded stepped crown with a brass spike.
        for i in range(3):
            size=rise-i*rail
            m.slab('Enamel',(0,0,z+plank*i),(size,size,plank),size/3,c(trim if i==1 else body))
        m.bar('Metal',(0,0,z),(0,0,z+rail*2),lip,c('trim'),j)
        m.oval('Enamel',(0,0,z+rail),(lip*2,)*3,c(cap))
    else:
        # The tangerine hut has a ridged, folding gullwing.
        m.slab('Enamel',(0,0,z),(rise,rise,plank),lip*2,c(railway))
        for h in [-1,1]:
            with m.at((h*rail,0,z+rail/2),roll=-h*pi/7):
                m.box('Enamel',(0,0,0),(rail*2,rise,lip),j,c(cap))
                for y in line(-post,post,6):
                    m.box('Metal',(0,y,lip/2),(rail*2,lip,lip),tint=c(trim))
                m.box('Enamel',(0,-rise/2,0),(rail*2,lip,lip*3),tint=c(body))
    return z+rail*1.5


def badge(i,x,y,turn):
    # Each lookout gets a unique plate, held out on standoffs ahead of
    # the deck. A raised contrasting surround survives grazing daylight.
    m=Deco()
    w,h=H/2,plank*2
    colour=signal['emblem'][i]
    z=deck-lip
    f=-bay*.45-lip
    m.box('Enamel',(0,f,z),(w,lip*2,h+lip),2*j,c(colour))
    m.box('Enamel',(0,f-lip-j,z),(w-lip,3*j,h),j,c('indigo',.62))
    m.sign(f'{i+1:02d}',(0,f-lip*1.62,z),h*.74,'shell')
    for a in (-1,1):
        for b in [-1,1]:
            m.bar('Metal',(a*w*.39,f,z+b*h*.31),(a*w*.39,f-lip*1.62,z+b*h*.31),
                  j*1.5,c('trim'),sides=6)
        for t in range(3):
            m.quad('Enamel',(a*w*.29,f-lip*1.55,z+lip*(t-1)),lip*1.47,j*3,c('snow'))
    drop(m,'Post-'+str(i),(x,y,0),turn)


def lifesaving(m,k,lo,hi):
    body,cap,railway,trim=schemes[k]
    # The deck wraps around the observation room. The sleeve and rescue
    # board are strapped to separate rails behind the public walk.
    with m.at((-rise/2,0,deck),-pi/2):
        market.board(m,-rail,-lip,0,cap,trim,True)
        for h in [rail/3,rail*.83]:
            m.box('Canvas',(-rail-lip,-lip*2,h),(rail*.9,lip,lip),tint=c(trim))
        # Storage bin with six louvre blades, two cleats and a piano hinge.
        x=rail
        m.box('Enamel',(x,-lip,rail/2),(rail*.95,plank,rail*.85),lip,c(body))
        for i in range(signal['gill']):
            z=rail*.25+i*lip
            m.box('Metal',(x,-lip*2,z),(rail*.68,lip,3*j),tint=c('trim'))
        for hand in [-1,1]:
            m.box('Enamel',(x+hand*rail*.34,-lip*2,rail*.8),(lip,3*j,lip),tint=c('shell'))
        m.bar('Metal',(x-rail/2,-lip,rail),(x+rail/2,-lip,rail),j*2,c('smoke'))
    # Hanked throwing line and small hard-shell rescue float at the bow.
    r=signal['range']
    w=signal['strip']
    x=-post
    f=-bay*.45-2*lip
    for i in range(signal['turns']):
        radius=w*(.46-j*(i%3))
        with m.at((x+i*j*1.3,f-j*(i%2),deck+rail*.68),pitch=pi/24,roll=pi/12):
            m.arch('Canvas',(0,0,0),radius,radius-2*j,2*j,steps=14,tint=c('shell' if i%3 else 'lemon'))
    m.pipe('Timber',[(x,f,deck+rail*.84),(x,f,deck+rail+j),(x,f+lip*3,deck+rail+j)],2*j,c('rust'),n=6)
    with m.at((post,f,deck+rail/2)):
        m.oval('Enamel',(0,0,0),(lip,lip,r/2),c('coral'),n=10,m=8)
        for hand in (-1,1):
            m.pipe('Canvas',[(0,0,hand*w/2),(hand*lip*1.54,0,hand*w/2),(hand*lip*1.54,0,-hand*w/2),
                            (0,0,-hand*w/2)],2*j,c('lemon'),n=6)
            m.bar('Canvas',(0,0,hand*w/2),(0,0,hand*(w/2+lip/2)),lip,c('shell'),sides=12)
        m.pipe('Metal',[(0,0,-w/2),(0,lip*2,-w/2),(0,lip*2,w/2),(0,0,w/2)],j,c('trim'),n=4)
    # Eyebrows over the smoked glazing and a weatherproof horn.
    for t in range(4):
        with m.at((0,0,hi),yaw=t*pi/2):
            m.box('Enamel',(0,-post-lip*2,0),(rise,rail*.66,lip),2*j,c(cap))
            for hand in [-1,1]:
                m.bar('Metal',(post*hand,-post*1.06,-lip*4),
                      (post*hand,-post-lip*4,0),j*2,c('smoke'),sides=5)
            m.quad('Inlay',(0,-post-lip*1.17,-lip*1.7),H,lip,c(trim))
    with m.at((-post*.83,-post-lip*2,hi-lip*2),pitch=-pi/12):
        m.bar('Metal',(0,0,lip*2),(0,0,0),2*j,c('trim'))
        m.bar('Enamel',(0,0,0),(0,-w,0),lip,c('shell'),lip*1.93)
        m.bar('Metal',(0,-w,0),(0,-w-j,0),lip*1.75,c('smoke'))
        m.bar('Metal',(0,-w,0),(0,-w-4*j,0),lip*.66,c('shell'))


def rescue(k):
    body,cap,railway,trim=schemes[k]
    m=Deco()
    basement(m,k)
    base=deck+rail
    top=base+rail*1.25
    m.box('Timber',(0,0,deck+rail/2),(H,H,rail),lip/2,c(body))
    m.box('Enamel',(0,0,base),(H+plank,H+plank,plank),tint=c(cap))
    # Upper wrap of tilted blue panes. All four sides have a weather rail.
    for i in range(4):
        with m.at((0,0,0),i*pi/2):
            for x in [-post,0,post]:
                m.bar('Metal',(x,-post,base),(x*1.06,-post*1.06,top),4*j,c(trim),sides=6)
            m.poly([(-post,-post,base),(post,-post,base),(post*1.06,-post*1.06,top),
                    (-post*1.06,-post*1.06,top)],[(0,1,2,3)],'Glass',
                   lambda v:c('denim' if v<2 else 'sky'))
            for x in [-1,1]:
                m.bar('Enamel',(x*post,0,deck),(x*post,0,base),3*j,c(trim))
            m.box('Timber',(0,-post-lip,top),(H+rail/2,lip*3,plank),tint=c(body))
    with m.at((0,0,0),-pi/2):
        m.dial(0,-post,deck+rail/2,rail*.32,trim)
    lifesaving(m,k,base,top)
    height=roof(m,k,top)
    m.bar('Metal',(post,-post,deck),(post,-post,height+lip),3*j,c('trim'))
    m.oval('Enamel',(post,-post,height+lip),(lip,)*3,c('lemon'))
    return m.make('Station'+str(k)),height


def flag(k):
    m=Deco()
    for col in range(3):
        rings=[]
        for t in line(0,1,12):
            y=lip*(1+t)*sin(t*tau*1.35)
            rings.append([(-rise*.43*t,y,-rail*(u+col)/3+lip*t*cos(t*tau)) for u in (0,1)])
        m.poly([p for row in rings for p in row],
               [(a,a+2,a+3,a+1) for a in range(0,2*len(rings)-2,2)],
               'Ribbon',c('coral' if col!=1 else 'mango'),True)
    return m.make('Signal'+str(k))


def row():
    towers=[rescue(k) for k in range(len(schemes))]
    cloth=flag(0)
    for i,(x,y,k) in enumerate(solid['towers']):
        key,h=towers[k]
        # Keep braces and ladder behind the walk even at high tide.
        yaw=-pi/12 if x>=bay else 0
        place(key,'Rescue-'+str(i),(x,y,0),yaw)
        badge(i,x,y,yaw)
        point=Vector((x,y,h))+Matrix.Rotation(yaw,3,'Z')@Vector((post,-post,0))
        place(cloth,'Flag-'+str(i),point)
