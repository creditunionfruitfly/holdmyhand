"""The load-bearing parts of the three halls and the continuous causeway."""
from atelier import *

joint, edge, rim = (solid[k] for k in ('joint','edge','rim'))
side = solid['pierX']
cap = solid['cap']
wall = solid['canalBank']
roof = solid['roof']
start = world['join'][0]*chunk - chunk
limit = world['chambers'][-1]*chunk + solid['reach']
row = bay/solid['rows']
rails = solid['rail']
level = solid['step']


def worn():
    return random.uniform(*solid['wear'])


def pavers(length):
    key = 'Pavement %.4f' % length
    if key in meshes:
        return key
    m = Form()
    # A continuous darker bed under the open joints also receives the
    # edge of the dissolve. The failing band has no bed beneath it.
    m.box('Dolmen',(0,0,-level),(width,length,level))
    n = max(1,round(length/row))
    for k in range(n):
        y = length*((k+.5)/n-.5)
        x = -width/2
        for i,w in enumerate(solid['paving']):
            m.box('Steps' if 0<i<len(solid['paving'])-1 else 'Ashlar',
                  (x+w/2,y,-level/2),(w-joint,length/n-joint,level),
                  joint,worn())
            x+=w
    band = solid['goldBand']
    for s in [-1,1]:
        x = s*(width/2-solid['paving'][0])
        m.box('Bronze',(x,0,0),(band,length-joint,rim),rim)
        # Sink the bevel below the paving so a grazing camera never
        # sees the water through the joint between rail and deck.
        m.box('Copper',(s*(width/2+rails[0]/2),0,(rails[2]-level/2)/2),
              (rails[0],length-joint,rails[2]+level/2),edge)
        m.box('Ashlar',(s*(width/2+rails[0]/2),0,rails[2]),
              (rails[0]+kerb,length-joint,rails[1]),edge)
    return m.make(key)


def walk():
    assert abs(sum(solid['paving'])-width)<joint
    gap = traps['breakDepth']
    holes = [d for k,d,_ in course if k=='floor']
    for i in range(round((limit-start)/bay)):
        a = start+i*bay
        end = a+bay
        cuts = [c for c in holes if a<=c<end]
        for j,b in enumerate(cuts+[end]):
            stop = b-gap/2 if b in holes else b
            place(pavers(stop-a),'Path-%d-%d'%(i,j),(0,(a+stop)/2,0))
            a = b+gap/2


def pillar():
    m = Form()
    for at,w,d,h,finish in solid['pilasters']:
        m.box(finish,(0,0,(at+h/2)*kerb),
              (w*kerb,d*kerb,h*kerb-joint),edge,worn())
    assert abs((at+h)*kerb-cap)<joint
    face = side-width/2
    for i in range(4):
        m.transform = Matrix.Rotation(i*pi/2,4,'Z')
        m.box('Dolmen',(0,-face+level,cap/2),(level,-joint+kerb,cap/2),edge)
        m.box('Bronze',(0,-face+level-kerb/2,cap/2),(kerb,rim,cap/2),rim)
        for s in [-1,1]:
            m.box('Coffer',(s*face/2,-face+level,cap/2),
                  (level,kerb,cap/2),edge)
    return m.make('Pilaster')


def arch():
    m = Form()
    spring,outer,depth,n = solid['gate']
    inner = side-kerb
    for i in range(n):
        a,b = pi*i/n+joint/outer,pi*(i+1)/n-joint/outer
        mid = i==n//2
        m.arch('Ashlar',(0,0,spring),outer+level*mid,inner,
               depth+level*mid,a,b,2,worn())
    m.arch('Copper',(0,0,spring),inner,inner-level,depth+kerb,0,pi,n*2)
    m.arch('Bronze',(0,0,spring),inner-level/2,inner-level,
           depth+2*kerb,0,pi,n*2)
    for s in [-1,1]:
        m.box('Coffer',(s*(side+depth),0,spring/2),(depth,depth,spring),edge)
        m.box('Bronze',(s*(side+depth),0,spring),(depth+kerb,depth+kerb,level),rim)
    return m.make('Wedge arch')


def walls():
    stone = pillar()
    archway = arch()
    cant = Form()
    back,header,rise,deep = solid['wall']
    for i in range(round((roof-river)/rise)):
        z = river+(i+.5)*rise
        cant.box('Rift',(0,0,z),(deep,bay,rise-joint),edge,worn())
        cant.box('Coffer',(back,(i%2-.5)*bay/2,z),
                 (deep,header,rise-joint),edge,worn())
    cant.make('Cliff')
    water = Form()
    water.poly([(-wall,0,0),(wall,0,0),(wall,chunk,0),(-wall,chunk,0)],[(0,1,2,3)],'Canal')
    water.make('Canal')
    for i in range(round((limit-start)/chunk)):
        place('Canal','Canal-%d'%i,(0,start+i*chunk,river))
    _,top,clear,_ = world['chambers']
    for i in range(round((limit-start)/bay)+1):
        at = start+i*bay
        enclosed = top*chunk<=at<clear*chunk
        for s in (-1,1):
            place('Cliff','Bluff-%d-%d'%(s,i),(s*wall,at,0),pi if s>0 else 0)
            if enclosed or i%2==0 and at<world['finish']*chunk:
                place(stone,'Pier-%d-%d'%(s,i),(s*side,at,0))
            if not enclosed and (i%2 or at>=world['finish']*chunk):
                place(stone,'Far-%d-%d'%(s,i),(s*(wall-bay/2),at,river),
                      scale=(1,1,2))
        if (enclosed and i%2==0) or at==clear*chunk or at==top*chunk-chunk*2:
            place(archway,'Arch-%d'%i,(0,at,0))


def build():
    walk()
    walls()
