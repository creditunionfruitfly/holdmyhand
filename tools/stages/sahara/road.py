"""Low sails, ribbons, boulders and the three yielding strips."""
import bmesh
from atelier import *
from dunes import ground
cfg=finish['sail']
shaft=cfg['pole']
side=cfg['side']
length,breadth,flutter=cfg['fly']
n=solid['divisions']
low=traps['clothLow']
rand=random.uniform


def silk(name,signal,tail=False):
    m=Form()
    # Lay the binding, double line and field on the same tessellation.
    def point(t,v):
        if signal:
            x=side*(2*t-1)
            dip=max(0,abs(x)-length)
            y=flutter*sin(pi*t)*sin(t*tau*cfg['folds']+v)
            z=breadth*2*v+shaft*dip*dip
            return x,y,z
        fold=sin(t*tau+v/2)
        return length*t,flutter*fold*t,-breadth*v-flutter*t*(1-fold)
    edges=cfg['edges']
    for i,(a,b) in enumerate(zip(edges,edges[1:])):
        mat='Trim' if i in (1,len(edges)-2) else 'Fire' if signal or tail else 'Silk'
        for j in range(n):
            v=[point(s/n,t) for s,t in ((j,a),(j+1,a),(j+1,b),(j,b))]
            m.poly(v,[(0,1,2,3)],mat)
    if signal:
        # A descending ivory chevron at each end points underneath.
        for s in (-1,1):
            for d in (-1,1):
                x=s*width/4
                def bound(t,j):
                    u=(x+d*t*breadth)/side/2+.5
                    p=Vector(point(u,(t+1)/4+j))
                    p.y-=shaft
                    return p
                for i in range(cfg['folds']):
                    m.poly([bound((i+k)/cfg['folds'],j) for k,j in
                            [(0,0),(1,0),(1,kerb),(0,kerb)]],[(0,1,2,3)],'Signal')
    else:
        for j in range(cfg['folds']):
            t=j/cfg['folds']
            p=point(1,t)
            q=point(1,t+1/cfg['folds'])
            tip=Vector(p)+Vector((rand(shaft,breadth),0,-shaft))
            m.poly([p,q,tip],[(0,1,2)],'Fire' if tail else 'Silk')
    return m.make(name)


def pole(m,x,height,signal=False):
    y=0
    z=solid['bottom']
    m.bar('Cane',(x,y,z),(x,y,height),shaft+solid['joint'],end=shaft)
    for cap in (height-shaft,height-breadth-shaft*2,shaft):
        m.bar('Metal',(x,y,cap),(x,y,cap+shaft),shaft*1.5)
        m.bar('Fire' if signal else 'Silk',(x,y,cap-shaft),(x,y,cap),shaft*1.5)


def pennants():
    silk('Ribbon',False)
    for i,(z,s,h) in enumerate(cfg['trail']):
        x=s*side
        h+=max(0,ground(x,z))
        m=Form()
        pole(m,0,h)
        key='Staff-'+str(i)
        place(m.make(key),key,(x,z,0))
        place('Ribbon','Streamer-'+str(i),(x,z,h-shaft),pi+rand(-flutter,flutter))


def squall():
    m=Form()
    for s in (-1,1):
        pole(m,s*side,cfg['head'],True)
        for i in range(-1,2):
            m.bar('Trim',(s*side,0,low+i*shaft),(s*side,0,low+(i+1)*shaft),
                  shaft*(2+i/4))
        m.bar('Cane',(s*side,0,cfg['head']-shaft),(s*(side+length),length,solid['bottom']),solid['joint'])
    m.make('Rigging')
    silk('Streamer',False,True)
    return silk('Storm',True)


def roller():
    # Fracture the surface inside a circumscribed sphere. Keep the
    # largest points on the rolling great circle, directly under the axle.
    b=bmesh.new()
    r=traps['stoneRadius']
    bmesh.ops.create_icosphere(b,subdivisions=finish['stone']['strata'],radius=r)
    for v in b.verts:
        f=v.co/r
        h=abs(f.x)*sin(f.z*cfg['folds']+f.y)
        v.co*=1-finish['stone']['rim']*abs(h)
        if abs(f.z)>1-kerb:
            v.co.normalize()
            v.co*=r
    m=Form()
    for face in b.faces:
        p=face.calc_center_median()
        t=p.x+p.y/2-p.z/2
        mat='Ridge' if t>r/2 or t<-r/2 else 'Stone'
        if abs(t-r/2)<shaft:
            mat='Salt'
        m.poly([v.co for v in face.verts],[(0,1,2)],mat,rand(solid['summit'],1))
    b.free()
    return m.make('Tumble')


def silt():
    m=Form()
    depth=traps['wetDepth']
    rim=cfg['salt']
    for j in range(n):
        def lines(i):
            x=width*(i/n-.5)
            f=depth/2
            w=rim*(1+sin(x*cfg['folds'])/2)
            return [(x,-f,0),(x,-f+w,solid['joint']),
                    (x,0,0),(x,f-w,solid['joint']),(x,f,0)]
        a,b=lines(j),lines(j+1)
        for k in range(4):
            m.poly([a[k],b[k],b[k+1],a[k+1]],[(0,1,2,3)],
                   'Salt' if k in (0,3) else 'Mud')
    return m.make('Yield')


def bank():
    m=Form()
    for s in (-1,1):
        p=Vector((s*(width/2+shaft),0,0))
        m.bar('Cane',p+Vector((0,0,solid['bottom'])),p+Vector((0,0,length/2)),shaft)
        m.bar('Fire',p+Vector((0,0,breadth)),p+Vector((0,0,length/2)),shaft*1.5)
        a=p+Vector((0,-shaft*2,length/2))
        for k in (-1,1):
            b=p+Vector((k*breadth/2,-shaft*2,breadth))
            m.bar('Signal',a,b,shaft/2)
    return m.make('Foreshore')


def build():
    pennants()
    bank()
    models={'silt':(silt(),0),'tumble':(roller(),traps['stoneRadius']),
            'squall':(squall(),low)}
    for i,(kind,y,x) in enumerate(course):
        mesh,h=models[kind]
        place(mesh,'Gate-'+str(i),(x,y,h))
        if kind=='silt':
            place('Foreshore','Bank-'+str(i),(0,y,0))
        if kind=='squall':
            for s in (-1,1):
                place('Streamer',f'Streamer-{i}-{s}',(s*side,y,cfg['head']-shaft),
                      pi+flutter,(cfg['tension'],)*3)
            place('Rigging','Masts-'+str(i),(0,y,0))
