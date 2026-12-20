"""Bedded rock, roots, spillways and suspension arches."""
from atelier import *
from stone import side, cap, joint, level, rim, edge, worn, wall, roof, start, limit, row, rails
from random import uniform as rand
from gear import parts, shaft, n, bore, beam

g = finish['garden']
well, drop, diameter = g['well'],g['drop'],g['diameter']
split, notch, recess = (g[k] for k in ('split','notch','recess'))


def rock(m, foot, radius, height, steps, stone):
    x,y,z = foot
    sides = g['corners']
    d = height/steps
    rings = []
    phase = rand(0,tau)
    for i in range(steps+1):
        k = i/steps
        offset = phase + rand(0,notch)
        r = radius * (1-k*split)*rand(recess,1)
        path = []
        for j in range(sides):
            t = offset+tau*j/sides
            v = r*rand(recess,1)
            path.append((x+v*cos(t),y+v*sin(t),z+d*(i+rand(-split,split))))
        rings.append(path)
    m.loft(rings,stone,worn())
    # A damp projecting shelf, exposed only on the upper bed.
    if steps>1:
        ring = rings[-1]
        m.loft([[(a,b,c-edge) for a,b,c in ring],
                [(x+(a-x)*(1+kerb),y+(b-y)*(1+kerb),c+kerb) for a,b,c in ring],
                [(x+(a-x)*recess,y+(b-y)*recess,c+level) for a,b,c in ring]],'Moss')


def bank(key):
    m = Form()
    for i in range(g['spires']):
        r = rand(g['lip'],diameter)
        offset = i*bay/g['spires']
        high = rand(drop,roof-river+row)
        rock(m,(rand(-r,r),offset,river-level),r,high,g['shelves'],'Rift' if i%2 else 'Coffer')
        rock(m,(-diameter,offset,river-level),r,high*notch,g['banks'],'Rubble')
    m.make(key)


def waterfall(m,x,y,width,lip,tint,phase,reach):
    # A horizontal outfall in vacuum gives x = v t, h = g t^2 / 2.
    # Parameterise by fraction of flight time. The flight time and
    # horizontal speed cancel against the measured lip-to-pool reach.
    height = drop-river
    across, steps = g['sprayMesh']
    verts = []
    faces = []
    for k in range(steps+1):
        t = k/steps
        distance = t*t
        z = height*(1-distance)
        for j in range(across+1):
            v = j/across
            wave = phase+v*pi
            # Velocity varies along the opening. Laminar at the sill,
            # spread into a folded fan above the plunge pool.
            fold = sin(wave+tau*t)+cos(2*wave-t*pi)
            edge = (v-.5)*width*(1+notch*distance)
            spread = edge + t*min(lip,width)*split*sin(phase+distance*pi)
            rib = (1+notch*cos(wave))*reach + t*kerb*fold
            verts.append((x-rib*t,y+spread,z))
            if k and j:
                b = k*(across+1)+j
                faces.append((b-across-2,b-across-1,b,b-1))
    m.poly(verts,faces,'Spill',tint,True)


def falls():
    m = Form()
    height = drop-river
    cell = diameter/g['springs']
    # A separate sequence keeps the bank vegetation stable when we
    # change the number of fine filaments.
    plume = random.Random(seed)
    for i in range(g['springs']):
        x = rand(-joint,joint)
        y = (i+.5)*cell
        width = rand(notch,1)*cell
        lip = rand(shaft,level)
        phase = plume.uniform(0,tau)
        reach = g['lip']*(recess+width/cell*split)
        waterfall(m,x,y,cell*recess+width*notch,lip,worn(),phase,reach)
        for j in range(g['trickle']):
            drift = plume.uniform(-cell/2,cell/2)
            waterfall(m,x,y+drift,edge+kerb*plume.random(),lip,
                      plume.uniform(recess,1),phase+tau*j/g['trickle'],
                      reach+lip*(j+1))
            h = rand(kerb,level*2)
            m.bar('Foam',(x-reach,y,0),(x-reach-h,y+rand(-width,width),h),h,end=rim,sides=g['springs'])
    for s in [-1,1]:
        y=(s+1)*diameter/2
        m.box('Copper',(0,y,height),(row,level,level),edge)
        m.box('Bronze',(-level,y,height),(kerb,beam,beam*3),rim)
    m.box('Dolmen',(kerb,diameter/2,height-level),(level,diameter,level),edge)
    m.make('Weir')


def frond():
    m = Form()
    for j in range(g['fronds']):
        t = j*tau/g['fronds']
        length = rand(notch,1)
        lift = rand(notch,1)
        along = Vector((cos(t),sin(t),0))
        across = Vector((-sin(t),cos(t),0))
        def tip(u):
            return along*length*u+Vector((0,0,lift*(u-u*u*recess)))
        count = g['leaves']
        for k in range(count):
            u = (k+1)/count
            p = tip(u)
            a = sin(pi*(u+1/count)/2)
            w = rand(beam,shaft)*(1-u/2)
            d = tip(u-1/count)
            m.poly([d+rim*across,d-rim*across,p-rim*across,p+rim*across],
                   [(0,1,2,3)],'Reed',worn())
            for s in [-1,1]:
                v = p+across*w*s+along*w*a
                v.z += w*(u-recess)
                m.poly([d,p,v,(d+p)/2+Vector((0,0,rim))],
                       [(0,3,2),(3,1,2)],'Reed',(worn(),worn(),worn()))
    m.make('Fern')


def ropes():
    m = Form()
    for i in range(g['roots']):
        y = bay*(i/g['roots']-.5)
        p = Vector((0,y,0))
        count = g['tail']
        length = rand(row,bay)
        delta = length/count
        for j in range(count):
            v=Vector((rand(-kerb,kerb),rand(-kerb,kerb),-delta))
            q=p+v
            r = bore*(1-j/count)+rim
            m.poly([p+Vector((0,r,0)),p-Vector((0,r,0)),
                    q-Vector((0,r,0)),q+Vector((0,r,0))],[(0,1,2,3)],'Reed',worn())
            for s in [-1,1]:
                b = Vector((0,s*kerb,-edge))
                m.poly([p,p+b+v/2,p+b+v,p+v/2],[(0,1,2,3)],'Reed',worn())
            p=q
    m.make('Roots')


def gallery():
    m = Form()
    for i in range(g['shelves']):
        z = (i+.5)*row
        m.box('Coffer',(0,0,z),(row,bay,row-joint),edge,worn())
        m.box('Ashlar',(0,0,z),(row+level,row,row-joint),edge,worn())
        m.box('Bronze',(0,0,z),(row+level+rim,level,row-joint),rim)
    m.box('Copper',(0,0,cap),(diameter,bay,level),edge)
    m.box('Bronze',(0,0,cap),(diameter+edge,bay,kerb),rim)
    m.make('Retaining')
    m = Form()
    for j in range(g['spires']):
        x = row*(j-(g['spires']-1)/2)
        m.box('Dolmen',(x,0,0),(row-joint,bay,row),edge,worn())
        m.box('Copper',(x,0,-row/2),(level,bay,level),edge)
    m.make('Canopy')
    for key,rad in [('Small',diameter/2),('Large',diameter)]:
        m = Form()
        rock(m,(0,0,0),rad,rad,g['trickle'],'Rift')
        m.make(key)


def sundial():
    m = Form()
    m.transform = Matrix.Rotation(pi/2,4,'X')
    outer = diameter*recess
    m.arch('Copper',(0,rim,0),outer,outer-shaft,rim)
    m.arch('Bronze',(0,rim,0),outer+edge,outer,rim)
    m.arch('Bronze',(0,rim,0),outer-shaft,outer-shaft-edge,rim)
    for i in range(parts['teeth']):
        t=i*tau/parts['teeth']
        angle=pi/solid['divisions']
        r=outer-shaft-edge
        m.arch('Bronze',(0,rim,0),r,r-(level if i%g['banks']==0 else kerb),
               rim,t-angle,t+angle,1)
    m.make('Scale')
    m=Form()
    # A high raceway catches the water just below the sill.
    floor = -level
    m.poly([(-shaft,-bay/2,floor),(diameter,-bay/2,floor),
            (diameter,bay/2,floor),(-shaft,bay/2,floor)],[(0,1,2,3)],'Canal')
    m.box('Coffer',(diameter,0,floor-level),(kerb,bay,level*2))
    m.make('Vein')


def build():
    for i in range(g['banks']):
        bank('Bed-'+str(i))
    falls()
    frond()
    ropes()
    gallery()
    sundial()
    for c in world["chambers"][:-1]:
        place("Scale","Etching-%d"%c,(0,c*chunk+row*2,0))
    _,top,clear,end=world['chambers']
    lintel = Form()
    lintel.box('Coffer',(0,0,0),(level,bay,level),edge)
    lintel.make('Bridge')
    for i in range(round((limit-start)/bay)):
        d = start+i*bay
        storm = top*chunk<=d<clear*chunk
        if storm and i%solid['suspended']!=0:
            place('Canopy','Canopy-%d'%i,(0,d+bay/2,cap+row))
        for s in [-1,1]:
            twist = 0 if s>0 else pi
            mid = d+bay/2
            key = 'Bed-'+str(random.randrange(g['banks']))
            if not storm and (i+(s+1)//2)%g['banks']==0:
                place('Weir','Fall-%d-%d'%(i,s),(s*(well-diameter),mid-s*diameter/2,river),twist)
            else:
                place(key,'Bank-%d-%d'%(i,s),(s*wall,mid-s*bay/2,river*split),twist,(recess,1,rand(recess,1)))
            if storm:
                place('Retaining','Enclosure-%d-%d'%(i,s),(s*bay,d,0),twist)
            x = rand(bay,well)
            place('Large','Shore-%d-%d'%(i,s),(s*x,mid,river-edge),rand(0,tau))
            if not storm:
                # A second, higher trough runs out of the wheel chamber.
                place('Vein','Race-%d-%d'%(i,s),(s*(side+kerb),d+bay/2,0),twist)
                if i%2:
                    place('Fern','Splash-%d-%d'%(i,s),(s*x,mid,river+diameter/2),rand(0,tau),(diameter,)*3)
            if i%2==0 and d<world['finish']*chunk:
                place("Bridge","Hanger-%d-%d"%(s,i),(s*(side-level),d,cap))
                place('Roots','Vine-%d-%d'%(i,s),(s*(side-level),d,cap+level),twist)
            if i%2 or storm:
                scale = rand(recess,1+notch)
                place('Fern','Palm-%d-%d'%(i,s),
                      (s*(width/2+kerb),mid,rails[2]),rand(0,tau),(scale,scale,scale*2))
            if not storm and i%2==0 and d<world['finish']*chunk:
                place('Small','Lintel-%d-%d'%(i,s),(s*side,d,cap-level),rand(0,tau))
                place('Fern','Crown-%d-%d'%(i,s),(s*side,d,cap+kerb),rand(0,tau),(diameter,)*3)
    # A last wall behind the disc catches the backwash and closes the
    # view. Preserve sky openings above the shoulders of the regulator.
    for s in (-1,1):
        for j in range(g['banks']):
            place('Weir','Behind-%d-%d'%(s,j),(s*(row+j*diameter),end*chunk+diameter,river),pi/2,
                  (1,1,1+split))
    for j in range(-g['banks'],g['banks']+1):
        place('Bed-'+str(abs(j)%g['banks']),'End-%d'%j,(j*bay,end*chunk+drop,0),pi/2)
