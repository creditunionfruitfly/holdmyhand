"""Date palm stands and reeds around the spring. No alpha-cut leaf cards."""
from math import radians, sqrt
from atelier import *
from dunes import ground,edge,pool,water
cfg=finish['grove']
h,r,drift,rings=cfg['shaft']
count,pairs,reach,spread=cfg['leaves']
thin=cfg['ring']
rand=random.uniform
up=Vector((0,0,1))


def radial(t):
    return Vector((cos(t),sin(t),0))


def stalk(t):
    return Vector((drift*t*t,-drift*t*(1-t),h*t))


def frond(m,az,lift,length,shade):
    u,v=radial(az),radial(az+pi/2)
    def base(t):
        return stalk(1)+length*(u*t+up*(lift*t+t*(1-t)))
    # Raised rib down the central rachis. Fold each half of the blade
    # separately to catch the low sun through its neighbour.
    rib=thin/2
    n=solid['shaftSides']//2
    for i in range(n):
        a,b=i/n,(i+1)/n
        m.poly([base(a)-v*rib,base(b)-v*rib/2,base(b)+v*rib/2,base(a)+v*rib],
               [(0,1,2,3)],'Date',shade)
    for i in range(pairs):
        t=(i+1+rand(-solid['shoulder'],solid['shoulder']))/(pairs+1)
        w=spread*sqrt(sin(t*pi))
        for sign in (-1,1):
            bend=sign*w*v*rand(solid['summit'],1)
            o=base(t)
            p=o+length*u/pairs*(1+rand(0,1))
            high=(p+o)/2+bend/2+up*thin
            tip=p+bend-up*w*rand(0,1)-u*rand(0,thin)
            back=base(t+1/pairs)
            c=rand(solid['summit'],1)
            m.poly([o,high,tip,back,high+u*thin],
                   [(0,1,4,3),(1,2,4)],'Date',tuple(c*s for s in shade))


def palm(key):
    m=Form()
    # Interleaved scars replace the stack of flat collars. Keep one
    # continuous fluted shaft through the changing diameter.
    sides=solid['shaftSides']
    courses=[]
    for j in range(rings):
        t=j/rings
        radius=r*(1-t/4)
        for k in (0,1):
            loop=[]
            for i in range(sides):
                az=tau*(i+j/2)/sides
                crest=(i+j)%2
                high=thin*(crest-.5)*.5
                s=(j+k*.5)/rings
                collar=(k+crest/2)*thin/4+solid['joint']*sin(az+j)
                loop.append(stalk(s)+radial(az)*(radius+collar)+up*high)
            courses.append(loop)
    courses.append([stalk(1)+radial(tau*i/sides+pi*rings/sides)*r for i in range(sides)])
    def tint(i):
        row,col=divmod(i,sides)
        grain=(cos(pi*row)+sin(tau*col/sides+row))/2
        shine=(1+grain/4)*(.5+solid['swell']*row/len(courses))
        return shine,shine*solid['summit'],shine*.5
    m.loft(courses,'Cane',tint,cap=False,smooth=True)
    for i in range(count):
        t=i/(count-1)
        az=i*pi*(3-sqrt(5))
        lift=cfg['lift'][0]+(cfg['lift'][1]-cfg['lift'][0])*t
        frond(m,az,lift,reach*rand(solid['summit'],1)*(1-t*t/2),
              (1-t/2,1,solid['summit']+t/4))
    return m.make(key)


def sedge():
    m=Form()
    blades,height,width,spread=cfg['reed']
    for i in range(blades):
        az=rand(0,tau)
        out=radial(az)
        across=radial(az+pi/2)
        root=out*rand(0,spread)
        tip=root+out*rand(0,spread)+up*height*rand(.5,1)
        a,b=width*across,(root+tip)/2+up*width
        m.poly([root-a,root+a,b+a,b-a,tip],[(0,1,2,3),(3,2,4)],
               'Date',(1,rand(.5,1),.5))
        if i%cfg['clump']==0:
            m.bar('Trim',tip,tip+up*height/4,width/2,end=width/4,sides=3)
    return m.make('Reeds')


def build():
    models=[palm('Crown-'+str(i)) for i in range(finish['stone']['strata'])]
    for i,(x,y,top,angle) in enumerate(cfg['crowns']):
        z=ground(x,y)-kerb
        if z<water:
            # Clumps rising from the margins stand on a low mineral
            # shelf. Bury its foot in the floor of the spring.
            m=Form()
            rad=min(abs(x)-edge,r*cfg['clump']*2)
            def shore(q,z):
                return [(q*rad*cos(t*tau/rings),q*rad*sin(t*tau/rings)*2,z)
                        for t in range(rings)]
            m.loft([shore(1,solid['bottom']-kerb),shore(1,water),shore(.5,kerb)],
                   'Salt',solid['summit'],smooth=True)
            key='Island-'+str(i)
            place(m.make(key),key,(x,y,0))
            z=0
        size=(top-z)/h
        assert size>0
        place(models[i%len(models)],'Palm-'+str(i),(x,y,z),radians(angle),(size,)*3)
    reeds=sedge()
    for s,(cx,cy,rx,ry) in pool.items():
        for i in range(cfg['coves']):
            for j in range(cfg['clump']):
                a=tau*(i+rand(0,.5))/cfg['coves']
                x=s*(cx+cos(a)*(rx+rand(-1,1)))
                y=cy+sin(a)*(ry+rand(-1,1))
                if abs(x)<edge+cfg['reed'][-1]:
                    continue
                z=ground(x,y)-kerb
                if z<water-cfg['reed'][1]/2 or z>cfg['reed'][1]:
                    continue
                scale=rand(.5,1)
                name=f'Rushes-{s}-{i}-{j}'
                place(reeds,name,(x,y,z),rand(0,tau),(scale,)*3)
