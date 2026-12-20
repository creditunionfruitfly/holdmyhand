"""Solar clock faces and their apertures."""
from atelier import *
from stone import side, cap, joint, level, rim, edge, worn, wall, roof, start, limit
from gear import parts, shaft, n, bore, beam


def dial():
    wheel = Form()
    r = bay
    # Concentric bands and one open minute track. The changing width
    # of the teeth marks each hour even through the spray.
    wheel.arch('Dolmen',(0,0,0),r+level,r-shaft,level*2)
    wheel.arch('Copper',(0,0,0),r+shaft,r-level,level*2+kerb)
    wheel.arch('Bronze',(0,0,0),r+level,r+shaft,level*3)
    wheel.arch('Bronze',(0,0,0),r-shaft,r-level,level*3)
    for i in range(parts['teeth']):
        t = i*tau/parts['teeth']
        delta = tau/parts['teeth']/4
        wheel.arch('Coffer',(0,0,0),r+level*3,r+kerb,level*2,t-delta,t+delta,2,worn())
    for i in range(solid['divisions']):
        t = i*tau/solid['divisions']
        long = (i*n)%solid['divisions']==0
        u = r-(shaft if long else kerb)
        x,z = cos(t),sin(t)
        if long:
            wheel.bar('Copper',(x*r,0,z*r),(x*level,0,z*level),shaft,end=kerb)
        wheel.bar('Pilot' if long else 'Bronze',(x*u,-level*1.5,z*u),
                  (x*(r+kerb),-level*1.5,z*(r+kerb)),bore)
    wheel.make('Escapement')
    middle = Form()
    middle.arch('Bronze',(0,0,0),r, r-shaft, shaft*2)
    middle.arch('Copper',(0,0,0),r-shaft,r-level*2,shaft)
    middle.arch('Pilot',(0,0,0),r+edge,r-edge,beam)
    for j in range(n):
        t = j*tau/n
        x,z = cos(t),sin(t)
        middle.bar('Bronze',(x*r,0,z*r),(x*(r+level),0,z*(r+level)),shaft,end=edge)
    middle.make('Orbit')
    core = Form()
    core.bar('Lens',(0,-shaft,0),(0,level,0),r/2,sides=solid['divisions'])
    core.bar('Copper',(0,-level,0),(0,-shaft,0),r/2-level,sides=solid['divisions'])
    core.arch('Bronze',(0,-level,0),r/2-level*2,r/2-level*3,kerb)
    core.bar('Pilot',(0,-level*2,0),(0,0,0),level*3,sides=solid['divisions'])
    core.make('Heart')


def mount():
    dial()
    for i,boundary in enumerate(world['chambers'][1:]):
        # The first two clocks are suspended above an open arch. The
        # final disc blocks the horizon and is visible through the gate.
        end = i==len(world['chambers'])-2
        scale = 1 if end else parts['smallRing']
        z = parts['gearY'] if end else parts['gearY']+bay/2
        at = chunk*boundary
        for key,name,y in [('Escapement','Regulator',0),('Heart','Heart',-bay/2)]:
            place(key,name+'-'+str(i),(0,at+y,z),scale=(scale,)*3)
        for j,s in enumerate([-1,1]):
            u = scale*parts['smallRing']
            place('Orbit','Orbit-%d-%d'%(i,j),(s*bay*u/4,at-bay/2,z),
                  s*parts['tilt']*pi/180,(u,)*3)


def lanterns():
    m = Form()
    r,h = parts['lampRadius'],parts['lampRise']
    m.bar('Copper',(0,0,-r),(0,side-width/2,-h),kerb)
    m.bar('Pilot',(0,0,-h),(0,0,h),r)
    for s in [-1,1]:
        z=s*h
        m.bar('Bronze',(0,0,z),(0,0,z+s*kerb),r*2,end=r)
        m.bar('Copper',(0,0,z+s*kerb),(0,0,z+s*level),r,end=bore)
    for i in range(n//2):
        t=i*tau/(n//2)
        x,y=(r+rim)*cos(t),(r+rim)*sin(t)
        m.bar('Dolmen',(x,y,-h),(x,y,h),rim*2,sides=4)
    m.make('Gauge')
    for j in range(round((limit-start)/chunk)):
        if start+j*chunk>=world['finish']*chunk:
            continue
        for s in [-1,1]:
            place('Gauge','Light-%d-%d'%(j,s),
                  (s*side,start+j*chunk-(side-width/2),parts['lamp']))


def build():
    mount()
    lanterns()
