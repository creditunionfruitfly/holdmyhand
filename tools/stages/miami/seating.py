"""Open air cafés on the sheltered edge of the promenade."""
from deco import *
from launch import sheets


def chair(m,tone):
    w=rail*.24
    height=rail*.45
    for hand in (-1,1):
        for x in (-w,w):
            m.bar('Metal',(x,hand*w,0),(x*.85,hand*w*.82,height),j*1.55,c('smoke'),sides=5)
        m.pipe('Metal',[(hand*w*.9,w*.78,height),(hand*w*.96,w,rail*.91),
                        (hand*w*.86,w,rail)],2*j,c('smoke'),n=5)
    m.slab('Leather',(0,0,height),(2*w,w*1.8,lip*.74),lip,c(tone),3)
    for q in range(4):
        m.box('Enamel',(0,w,height+lip*(2+q)),(w*1.95,lip/2,lip*.78),tint=c(tone))
    m.bar('Metal',(-.9*w,w,rail),(.9*w,w,rail),j*2,c('trim'),sides=6)


def table(m,k,tone):
    r=rail*.46
    top=rail*.74
    m.bar('Metal',(0,0,0),(0,0,lip/2),r*.64,c('peacock'))
    m.bar('Metal',(0,0,0),(0,0,top),lip*.64,c('trim'))
    m.bar('Lime',(0,0,top-lip),(0,0,top),r,c('snow'),sides=24)
    for hand in (-1,1):
        x,y=hand*r*.15,hand*r*.62
        m.bar('Enamel',(x,y,top),(x,y,top+j),lip*1.36,c('shell'),sides=12)
        m.bar('Enamel',(x,y,top+j),(x,y,top+2*j),lip,c('snow'),sides=12)
        m.bar('Glass',(hand*r*.54,y/2,top),(hand*r*.56,y/2,top+lip*1.7),
              3*j,c('mango' if hand==1 else 'coral'),j*4,8)
        m.bar('Enamel',(hand*r*.56,y/2,top+lip),(hand*r*.74,y/2,top+lip*2.4),
              j*.39,c('snow'),sides=4)
        for side in (-1,1):
            m.box('Metal',(x+side*r*.36,y,top+j),(j,j*12,j),tint=c('trim'))
        with m.at((0,hand*r*1.72,0),0 if hand>0 else pi):
            chair(m,tone)
    if not k:
        m.slab('Enamel',(0,0,top+lip),(lip*1.5,lip*1.5,lip*2),lip/3,c('lagoon'),2)
        for q in range(4):
            m.oval('Canvas',(j*4*cos(q),j*4*sin(q),top+lip*2.3),
                   (lip*.52,lip*.52,lip*.67),c('coral'),n=5,m=3)
        return
    z=solid['canopy']*.74
    m.bar('Metal',(0,0,0),(0,0,z+lip),j*2,c('trim'))
    m.oval('Enamel',(0,0,z+lip),(4*j,)*3,c('shell'),n=6,m=4)
    n=marine['split']
    for i in range(n):
        angle=i*tau/n
        u=Vector((cos(angle),sin(angle),0))
        v=Vector((cos(angle+tau/n),sin(angle+tau/n),0))
        start=Vector((0,0,z))
        points=[]
        for q in line(0,1,4):
            vec=u.lerp(v,q)
            drop=lip*(.5+sin(q*pi)*.5)
            p=start+vec*rail-Vector((0,0,r))
            points.append([start+vec*j,p,p-Vector((0,0,drop))])
        sheets(m,points,'Canvas',tone if i%2 else 'shell',True,False)
        m.bar('Metal',(0,0,z-r),points[0][1],j,c('smoke'),sides=4)


def service():
    types=[]
    for i,tone in enumerate(['punch','mint','mango','sky']):
        m=Deco()
        table(m,i,tone)
        types.append(m.make('Service'+str(i)))
    for i,(k,back) in enumerate(zip(solid['hotels'],solid['setback'],strict=True)):
        y=floor+chunk*(2*i+1)
        for n in [-2,-1,1,2]:
            # Pull the outer sets closer to the glazing. The arms of the
            # café chairs stay behind the line of palm planters.
            x=-(solid['front']+back)+rail*(1.38 if abs(n)==2 else 1.58)
            place(types[(k+int(n>0))%4],'Cafe-'+str(i)+'-'+str(n),(x,y+rise*n,lip),0)


def lamp():
    m=Deco()
    top=rise-rail*.5
    m.bar('Metal',(0,0,0),(0,0,top),lip*1.12,c('peacock'),lip*.55,8)
    for z in [0,lip,rail*.6,top-lip*3,top]:
        m.bar('Metal',(0,0,z),(0,0,z+lip),lip*(1.2 if z>0 else 1.95),
              c('lemon' if z==top else 'peacock'))
    m.oval('Lamp',(0,0,top+lip*3),(lip*2.3,)*3,c('shell'))
    m.bar('Enamel',(0,0,top+lip*5),(0,0,top+lip*6),lip*2,c('peacock'),lip*.54)
    for x in [-1,1]:
        m.pipe('Enamel',[(0,0,top-lip),(x*lip*3,0,top+lip*3),
                         (x*lip,0,top+lip*5)],j,c('peacock'),n=5)
    return m.make('Globe')


def lamps():
    model=lamp()
    positions=[p for _,p in trees['trees']]
    for i,y in enumerate(range(floor+chunk,solid['reach'],chunk)):
        if min(abs(p-y) for p in positions)<rail*2:
            y+=bay/2
        place(model,'Globe-'+str(i),(-solid['reef']-lip*3,y,lip))
