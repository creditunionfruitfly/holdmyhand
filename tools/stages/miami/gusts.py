"""Beach props with pivots on the authored swept footprint."""
from deco import *
from launch import sheets


def parasol(m,k):
    # A broken ferrule points at the camera. The sand-side hook catches
    # the pole just long enough to leave a clear opening to one side.
    r=traps['parasolSpan']/2
    depth=traps['parasolDepth']
    hot,cold=[('punch','lemon'),('surf','mint'),('mango','coral')][k]
    n=marine['split']
    def point(t,u,pleat=0):
        bend=depth*(.36-.78*(1-u*u)**.7)
        extent=r*u*(.96-.058*pleat)
        return Vector((extent*cos(t),bend+depth*.011*pleat*u,r+extent*sin(t)))
    for i in range(n):
        field=[]
        colour=hot if i%2 else 'snow'
        for p in line(0,1,6):
            angle=(i+p)*tau/n
            row=[point(angle,u,sin(pi*p)) for u in line(.02,1,6)]
            edge=row[-1]
            row.append(edge+Vector((j*cos(angle),lip*(.44+.36*sin(pi*p)),j*sin(angle))))
            field.append(row)
        sheets(m,[v[:-2] for v in field],'Canvas',colour)
        sheets(m,[v[-3:] for v in field],'Canvas',cold if i%2 else 'snow')
        m.pipe('Metal',[p-Vector((0,j,0)) for p in field[0]],j*.64,c('shell'),n=5)
        m.bar('Metal',(0,0,r),field[0][3],j,c('trim'),sides=5)
    m.bar('Timber',(0,-depth*.46,r),(0,depth*.48,r),j*2,c('rust'))
    m.oval('Enamel',(0,-depth*.43,r),(j*5,j*3,j*5),c(cold))


def drift(m,k):
    length=solid['promenade']-2*lip
    d=traps['bandDepth']
    for i in range(3):
        # The boards overlap by the width of the longest chip.
        w=length/(i+1)
        for q in range(i+1):
            centre=(q-i/2)*w
            y=(i-1)*d/3
            z=lip*(i+.55)
            m.box('Timber',(centre,y,z),(w-j,d/3,lip),j,c(('punch','shell','lagoon')[i]))
            for sign in (-1,1):
                x=centre+(w/2-lip)*sign
                m.bar('Metal',(x,y,z),(x,y,z+lip*.6),j*1.6,c('rust'),sides=5)
                m.quad('Inlay',(x,y-d/6-j,z),lip*.64,lip,c('lemon'))
    for side in (-1,1):
        x=length*.39*side
        m.box('Timber',(x,0,lip*1.5),(lip*1.75,d*.92,lip*3),j,c('bark'))
    for i in range(-3,4):
        x=length*i/10
        y=-d/2
        # Broken chevrons face the approach at the lead edge.
        m.poly([(x+u*lip,y-j,v*lip) for u,v in
                [(-1,0),(-1,.55),(0,1),(1,.55),(1,0),(0,.45)]],
                [(0,1,2,3,4,5)],'Ribbon',c('lemon' if k else 'snow'))


def sail(m,k):
    h=rise/4
    width=solid['reef']
    colour='punch' if not k else 'lagoon'
    n=marine['stations']
    for i in range(n):
        l,r=width*(2*i/n-1),width*(2*(i+1)/n-1)
        def at(x,t):
            return (x,3*j*sin(x*pi+t)*t,h*t*(.86+.12*cos(x*pi)))
        m.poly([at(x,t) for t in line(0,1,4) for x in (l,r)],
               [(q,q+1,q+3,q+2) for q in range(0,8,2)],
               'Canvas',c(colour if i%6 else 'lemon'),smooth=True)
        m.bar('Timber',at(l,1),at(r,1),j*2,c('shell'),sides=5)
    m.bar('Metal',(-width,0,2*j),(width,0,2*j),2*j,c('trim'),sides=6)
    # A row of white down strokes remains legible at the low camera.
    for i in range(-4,5):
        for hand in (-1,1):
            a=bay*i/8
            m.bar('Enamel',(a,-4*j,h*.23),(a+hand*lip*2,-4*j,h*.47),
                  j*3,c('snow'),sides=5)


def chest(m):
    w,d=traps['chestSpan'],traps['chestDepth']
    m.slab('Enamel',(0,0,d/2),(w-2*lip,d-2*j,d),lip,c('coral'))
    m.slab('Leather',(0,0,d),(w-lip,d,lip),lip,c('indigo'))
    m.slab('Enamel',(0,0,d+lip),(w-lip,d,lip*1.5),lip,c('shell'))
    for hand in [-1,1]:
        x=hand*w*.29
        m.box('Enamel',(x,-d*.48,d),(lip,4*j,d*.35),2*j,c('peacock'))
        m.bar('Metal',(x,-d*.47,d),(x,-d*.5,d),j*2,c('trim'))
        x=hand*(w/2-2*j)
        pts=[(x,t*d/4,d*(.6+q*.2)) for t,q in ((-1,1),(-1,0),(1,0),(1,1))]
        m.pipe('Metal',pts,j*2,c('trim'),n=6)
        for y in (-d/4,d/4):
            m.bar('Metal',(x,y,d*.8),(x-hand*lip,y,d*.8),j*2,c('trim'))
        m.arch('Enamel',(hand*w*.25,-d/2+j,lip*2),lip,lip*.68,j,0,pi,12,c('shell'))
    m.sign('ICE',(0,-d*.5,d*.54),d/5,'snow',material='Enamel')


def wave(m,k):
    r=solid['reef']
    h=traps['bandDepth']/2
    rand=random.Random(seed+k)
    stations=marine['stations']*2
    crests=[]
    for i in range(stations+1):
        x=(i/stations*2-1)*r
        z=h*rand.uniform(.78,1.17)
        crests.append([(x,h*d,z*t) for t,d in
                       [(0,-1),(.47,-.32),(.75,-.31),(.78,-.56),(1,-.35),(.84,.15),(0,1)]])
    for start,end,colour in [(0,3,'lagoon'),(2,5,'snow'),(4,7,'seafoam')]:
        sheets(m,[v[start:end] for v in crests],'Foam',colour)
    for i in range(marine['crests']*3):
        x=rand.uniform(-r,r)
        m.oval('Foam',(x,-lip,h*rand.uniform(1,1.16)),(lip*.42,lip*.4,2*j),c('snow'),n=4,m=3)


def build():
    index={}
    for i,(kind,y,x) in enumerate(course):
        k=index.get(kind,0)
        index[kind]=k+1
        m=Deco()
        if kind=='parasol':
            parasol(m,k)
        elif kind=='boards':
            drift(m,k)
        elif kind=='banner':
            sail(m,k)
        elif kind=='breaker':
            wave(m,k)
        elif kind=='cooler':
            chest(m)
        else:
            raise ValueError(kind)
        z=traps['underside'] if kind=='banner' else 0
        mesh=m.make('Crossing'+str(i))
        place(mesh,'Gate-'+str(i),(x,y,z))
        bound=meshes[mesh].vertices
        assert min(v.co.z for v in bound)>=-j
        if x:
            assert max(abs(v.co.x) for v in bound)<=abs(x)+j
            d=traps['parasolDepth'] if kind=='parasol' else traps['chestDepth']
            assert max(abs(v.co.y) for v in bound)<=d/2+j
        elif not z:
            assert max(v.co.z for v in bound)<=traps['bandDepth']*2/3
