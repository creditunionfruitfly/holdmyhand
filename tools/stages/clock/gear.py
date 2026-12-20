"""Mechanical joints use one origin per moving part, in walking coordinates."""
from atelier import *
from stone import side, cap, joint, level, rim, edge, worn, rails

parts = finish['mechanism']
bore,shaft = parts['dartRadius'],parts['shaftWidth']
n = parts['spokes']
r = traps['stoneRadius']
beam = read('hazards')['girder']['width']
track = stage['blockout']['trackWidth']
link = read('tether')['link_m']


def roller():
    m = Form()
    cuts = parts['cuts']
    def ring(k):
        t = pi*(k/cuts-.5)
        band = k%4==0
        w = r*cos(t)-(rim if band else 0)
        return [(r*sin(t),w*cos(j*tau/(cuts*2)),w*sin(j*tau/(cuts*2))) for j in range(cuts*2)]
    for k in range(cuts):
        if k==0 or k==cuts-1:
            continue
        block = k%4 in (0,3)
        m.loft([ring(k),ring(k+1)],'Coffer' if block else 'Rift',worn(),False,True)
    # The polar caps sit on the axle, outside the rolling contact.
    for s in [-1,1]:
        m.bar('Bronze',(s*(r-beam),0,0),(s*r,0,0),shaft,end=kerb,sides=cuts)
        m.bar('Lacquer',(s*(r-rim),0,0),(s*(r+rim),0,0),kerb)
    # Bands around the equator and two abrasive meridians.
    for i in (-1,1):
        m.transform = Matrix.Rotation(i*pi/4,4,'Z')
        m.arch('Lacquer',(0,0,0),r+rim,r-bore,beam,steps=cuts*2)
        m.arch('Bronze',(0,0,0),r+rim*2,r-rim,bore,steps=cuts*2)
    m.transform = Matrix.Rotation(pi/2,4,'Z')
    m.arch('Bronze',(0,0,0),r+joint,r-edge,beam)
    for j in range(n):
        t = j*tau/n
        m.bar('Guide',(0,0,0),((r+beam/4)*cos(t),0,(r+beam/4)*sin(t)),bore)
    m.make('Lock stone')


def blade():
    m = Form()
    length = traps['swingTop']-traps['bladeLow']
    # Paired arms terminate at the blade's broad edge. All dimensions
    # are relative to the overhead axle, including the moving boss.
    for s in [-1,1]:
        x = s*link/2
        m.bar('Copper',(0,0,0),(x,0,-length+shaft),shaft/2)
        m.bar('Bronze',(0,0,0),(x,0,-length+shaft),bore)
        m.box('Lacquer',(x,0,-length+level),(beam,beam,level),rim)
    m.bar('Bronze',(-shaft,0,0),(shaft,0,0),beam)
    m.box('Lacquer',(0,0,-length+level),(link*2,beam,level),edge)
    # A forged edge with outward swept ends, kept flat through the
    # complete lateral reach of the leading shoulders.
    for s in [-1,1]:
        m.bar('Guide',(0,-beam/2,-length+level),
              (s*link,-beam/2,-length+level),rim*2)
        x=s*(link+level)
        m.bar('Bronze',(s*(link-edge),0,-length+level),(x,0,-length+level*2),beam,end=rim)
    section = [(-link,-level,beam/2),(link,-level,beam/2),
               (link+kerb,0,rim),(-link-kerb,0,rim)]
    m.loft([[(x,-s*d,-length-z) for x,z,d in section] for s in [1,-1]],'Bronze')
    m.make('Sweep')
    f = Form()
    f.box('Dolmen',(0,0,0),(2*side,shaft,level),edge)
    f.box('Bronze',(0,0,0),(2*side,level,bore),rim)
    for s in (-1,1):
        x = s*(side-kerb)
        f.box('Copper',(x,0,-traps['swingTop']/2),(level,shaft,traps['swingTop']),rim)
        f.box('Ashlar',(x,0,0),(level*2,level*2,level*2),edge)
    f.make('Axle')


def volley():
    m = Form()
    end = parts['dartLength']/2
    m.bar('Bronze',(-end,0,0),(end/2,0,0),bore/2)
    m.bar('Lacquer',(end/2,0,0),(end,0,0),bore,end=rim)
    m.bar('Guide',(-end,0,0),(-end/2,0,0),bore,end=rim)
    m.make('Bolt')
    for launch in (-1,1):
        sockets(launch)


def sockets(launch):
    # Both columns receive five bolts. The far mouths are lower by the
    # vertical drop during flight, and the lowest shot crosses at volleyY.
    t = link/read('performance')['course']['takeSpeed']
    gravity = read('gait')['gravity_mps2']
    fall = gravity*t*t/2
    m = Form()
    for s in [-1,1]:
        x = s*width/2
        m.box('Copper',(x,0,0),(rails[0],level*2,2*traps['volleyY']),edge)
        offset = fall/4-(fall if s!=launch else 0)
        for k in range(parts['flights']):
            z = offset+beam*k
            m.bar('Lacquer',(x-s*edge,0,z),(x-s*level,0,z),beam/2)
            m.bar('Bronze',(x-s*level,0,z),(x-s*(level+edge),0,z),beam/2)
            m.bar('Dolmen',(x-s*level,0,z),(x-s*(level+kerb),0,z),bore)
            m.box('Guide',(x,-level,z),(kerb,rim,rim*2))
        # Burnished cap on the bank and two descending brass lines.
        height = beam*parts['flights']
        m.box('Bronze',(x,-level,offset+height),(rails[0],edge,edge),rim)
        for line in range(2):
            z=offset-(line+1)*level
            for tip in (-1,1):
                a=(x+tip*kerb,-level,z)
                b=(x,-level,z-kerb)
                m.bar('Lacquer',a,b,edge)
                m.bar('Guide',(a[0],a[1]-edge,a[2]),(x,-level-edge,z-kerb),joint)
    m.make('Sockets '+str(launch))


def breakaway():
    m = Form()
    size = traps['breakDepth']
    count = parts['slats']
    w = width/count
    for i in range(count):
        x = (i-(count-1)/2)*w
        m.box('Coffer',(x,0,-level/2),(w-joint,size-joint,level),edge,worn())
        for s in [-1,1]:
            m.box('Lacquer',(x,s*size/4,0),(w-joint,beam,rim),rim)
            m.box('Guide',(x,s*size/4,rim),(w-kerb,bore,rim),rim)
        m.bar('Bronze',(x,0,-level),(x,0,rim),bore)
    m.make('Break')


def build():
    roller()
    blade()
    volley()
    breakaway()
    for i,(trap,z,x) in enumerate(course):
        tag = 'Gate-'+str(i)
        if trap=='boulder':
            place('Lock stone',tag,(x,z,r))
        elif trap=='blade':
            for key,name in [('Sweep',tag),('Axle','Axle-'+str(i))]:
                place(key,name,(0,z,traps['swingTop']))
        elif trap=='floor':
            place('Break',tag,(0,z,0))
        elif trap=='darts':
            launch=1 if i%2 else -1
            place('Sockets '+str(launch),'Sockets-'+str(i),(0,z,traps['volleyY']))
            for k in range(parts['flights']):
                place('Bolt',tag+'-'+str(k),(0,z,traps['volleyY']))
        else:
            raise ValueError(trap)
