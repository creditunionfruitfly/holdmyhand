"""A long skyline, public beach entrance and return edge into the channel."""
from deco import *


def skyline():
    m=Deco()
    rand=random.Random(seed)
    start=solid['skyline']
    # Shade the roof gaps from behind the row. The last hotels turn gently
    # seaward. At the end of the view their podiums step into the channel.
    west=solid['front']+chunk
    m.box('Lime',(-west-chunk,0,-lip),(chunk*2,solid['reach']-floor,lip*2),tint=c('smoke'))
    drop(m,'WestBank',(0,(solid['reach']+floor)/2,0))
    for i,y in enumerate(range(floor+int(bay),solid['reach'],chunk)):
        m=Deco()
        h=rand.choice([4,5,6,8,12,15])
        width=rand.uniform(.6,.93)*chunk
        base=rand.choice(['shell','mint','seafoam','sky','blush'])
        m.box('Lime',(0,0,h*rise/2),(width,width,h*rise),tint=c(base))
        for k in range(h):
            z=rise*(k+.64)
            for x in (0,-1):
                with m.at((0,0,z),-x*pi/2):
                    m.quad('Glass',(0,-width/2-j,0),width-lip*3,rise*.55,
                           c('denim' if k%4 else 'smoke'))
            if k%2 or h<8:
                m.box('Enamel',(0,0,z+rise*.29),(width+lip*6,width+lip*6,lip*3),tint=c('shell'))
        for q in [-1,0,1]:
            m.box('Lime',(q*width/4,-width/2,h*rise/2),(lip*3,lip*4,h*rise),tint=c(base))
        m.box('Enamel',(0,0,h*rise),(width*.6,width*.8,rise*.64),tint=c(base))
        x=-3*chunk if y<start else -chunk
        here=y if y<=start else y+bay*(i%2)
        if any(abs(here-py)<r+bay and abs(x-px)<r+bay for px,py,_,r in finish['pier']['stacks']):
            continue
        drop(m,'Horizon-'+str(i),(x,min(here,solid['reach']),0))
    # The skyline stays on the mainland. Leave sky around the final sun.
    for k in range(4):
        m=Deco()
        size=chunk*(1.5+k%2)
        h=rise*(7+k)
        m.slab('Lime',(0,0,h/2),(size,chunk,h),rail,c('seafoam' if k%2 else 'shell'))
        for i in range(k+7):
            m.quad('Glass',(0,-bay-lip,(i+.5)*rise),size-rail,rise*.65,c('denim'))
            m.slab('Lime',(0,0,(i+1)*rise),(size+lip*6,chunk+lip*6,lip*4),rail,c('shell'))
        m.slab('Enamel',(0,0,h),(size*.72,bay,rise),rail,c('sky'))
        for q in [-1,1]:
            m.box('Lime',(q*size/4,-bay,h/2),(lip*4,rail,h),tint=c('mint'))
        drop(m,'Point-'+str(k),(-chunk*(2.5+k),solid['reach']-chunk*(k%2+1),0))


def finale():
    m=Deco()
    z=bay
    r=solid['reef']+lip*3
    for hand in [-1,1]:
        for i,tone in enumerate(('punch','lemon','lagoon')):
            w=r+i*lip*2
            x=w*hand
            m.bar('Enamel',(x,0,-rail),(x,0,z),lip,c(tone))
            m.bar('Metal',(x,0,0),(x,0,rail),lip*1.25,c('smoke'))
        m.oval('Lamp',(hand*r,0,z),(lip*3,)*3,c('shell'))
    for i,tone in enumerate(('punch','lemon','lagoon')):
        w=r+i*lip*2
        m.arch('Enamel',(0,0,z),w+lip,w-lip,lip*3,0,pi,tint=c(tone))
    m.slab('Enamel',(0,0,z+rail/2),(r*2,rail/2,rail*1.22),rail/4,c('peacock'))
    m.sign('MIAMI BEACH',(0,-rail/3,z+rail/2),rise/7,'snow')
    m.bar('Enamel',(0,0,z+rail),(0,0,z+rail*1.25),lip,c('trim'))
    m.bar('Lamp',(0,0,z+rail*2),(0,-lip,z+rail*2),rail*.75,c('mango'),sides=32)
    for u in line(0,pi,12):
        a,b=cos(u),sin(u)
        m.bar('Enamel',(a*rail*.77,0,z+rail*(2+.77*b)),
              (a*rail*1.45,0,z+rail*(2+1.45*b)),lip*.66,c('lemon'),j*2,5)
    drop(m,'SunGate',(0,solid['arch'],0))


def inlets():
    # Long sloping sweeps soften the rectangular end of the beach.
    m=Deco()
    x=solid['reef']
    edge=solid['ocean']
    n=marine['stations']
    strip=[]
    for u in line(0,1,n):
        y=bay*(1-u**.5)+j
        strip.append([(x+(edge-x)*u,0,0),(x+(edge-x)*u,y,-lip),
                      (x+(edge-x)*u,y+bay/3,-lip*4)])
    m.poly([p for row in strip for p in row],
           [(i,i+3,i+4,i+1) for i in range(n*3) if i%3!=2],'Sand')
    drop(m,'Spit',(0,solid['channel'],0))
    # Protect the flooded edge between the wake landings. Keep the moving
    # crests free to sweep over the stones in the breaks.
    water=[y for kind,y,_ in course if kind=='breaker']
    for i,y in enumerate(range(solid['channel'],solid['reach']-int(bay),int(bay))):
        landing=finish['pier']['approach']
        if landing<=y<landing+finish['pier']['bays']*bay:
            continue
        if min(abs(z-(y+bay/2)) for z in water)<bay:
            continue
        m=Deco()
        for sign in (-1,1):
            m.bar('Timber',(0,sign*bay/4,-rail),(0,sign*bay/4,rail/2),
                      lip*1.42,c('bark'),sides=8)
            m.bar('Metal',(0,sign*bay/4,rail/2-lip),(0,sign*bay/4,rail/2),
                      lip*1.48,c('peacock'),sides=8)
        pts=[(0,t,rail*.35-rail*.13*cos(t*pi/(bay/2))) for t in line(-bay/4,bay/4,8)]
        m.pipe('Timber',pts,2*j,c('shell'),n=5)
        if all(abs(y+bay/2-p[1])>bay for p in solid['towers']):
            drop(m,'LinePost-'+str(i),(x,y+bay/2,0))
