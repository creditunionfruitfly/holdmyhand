"""Original copper guardians for Palace Pier. The second arm rotates at the elbow."""
from workshop import *

p=finish['sculpt']
head=Vector(p['origin'])
yaw=radians(p['angle'])
rad=lion['ball']
paw=lion['paw']
mat='Copper'
green=c('white')
dark=c('rail')
joint=lion['voxel']
elbow=Vector(p['elbow'])
crown=lion['plinth']+lion['stand']


def cast(q):
    # Form a continuous skin. Do the merge before cutting the jaw,
    # detailing the locks and laying out the UVs for the patina.
    mesh=bpy.data.meshes.new('Sculpt')
    mesh.from_pydata(q.verts,[],q.sides)
    mesh.update()
    obj=bpy.data.objects.new('Wax',mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    obj.data.remesh_voxel_size=joint
    obj.data.use_remesh_preserve_volume=True
    bpy.ops.object.voxel_remesh()
    polish=obj.modifiers.new('Polish','SMOOTH')
    polish.iterations=p['smooth']
    polish.factor=.67
    bpy.ops.object.modifier_apply(modifier=polish.name)
    dec=obj.modifiers.new('Retain silhouette','DECIMATE')
    dec.ratio=min(1,p['target']/len(obj.data.loop_triangles))
    dec.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=dec.name)
    # Return to the same mesh builder as the face and mane.
    result=Kit()
    result.poly([v.co.copy() for v in obj.data.vertices],
                [tuple(f.vertices) for f in obj.data.polygons],mat,green,True)
    bpy.data.objects.remove(obj,do_unlink=True)
    return result


def muscle():
    q=Kit()
    for x,y,z,a,b,d in p['body']:
        q.oval(mat,(x,y,z),(a,b,d),n=tube*2)
    for leg in p['legs']:
        q.taper(mat,leg,n=tube*2)
        top=leg[0]
        q.oval(mat,top[:3],(top[3],)*3,n=tube*2)
        for x,y,z,r in leg[1:]:
            q.oval(mat,(x,y,z),(r,r,r))
        x,y,z,r=leg[-1]
        q.oval(mat,(x-paw/2,y,paw/2),(paw*1.31,paw,.68*paw))
        for i in range(4):
            q.oval(mat,(x-paw*1.42,y+(i-1.5)*paw/2,paw*.399),(.614*paw,.311*paw,.483*paw))
    q.spline(mat,p['tip'],lion['tail'],1,n=tube,steps=rim//2)
    q.taper(mat,p['tuft'])
    with q.at(head,yaw):
        for x,y,z,a,b,d in p['head']:
            q.oval(mat,(x,y,z),(a,b,d),n=tube*2)
        for s in (-1,1):
            q.oval(mat,(.028,.187*s,.19),(.062,.085,.089))
            q.oval(mat,(-.13,.12*s,-.02),(.098,.075,.106))
            q.oval(mat,(-.25,.066*s,-.045),(.105,.073,.064))
    return cast(q)


def expression(q):
    with q.at(head,yaw):
        for s in (-1,1):
            # Inset eyes with a heavy, swept brow. Both ears open forwards.
            q.oval(mat,(-.209,.143*s,.054),(.039,.026,.032),c('ash'))
            q.oval('Metal',(-.229,.144*s,.054),(.017,.018,.011),c('rail'))
            q.oval('Metal',(-.245,.147*s,.054),(.006,.008,.007),c('black'))
            q.taper(mat,[(-.254,.054*s,.084,.004),(-.253,.093*s,.082,.019),
                         (-.233,.126*s,.093,.025),(-.19,.153*s,.104,.018),
                         (-.147,.181*s,.094,j),(-.113,.173*s,.068,.003)],c('sand'))
            q.taper(mat,[(-.252,.093*s,.059,.3*j),(-.245,.132*s,.038,j),
                         (-.202,.165*s,.041,.6*j)],green)
            q.oval(mat,(-.021,.2*s,.197),(.026,.053,.055),dark)
            q.oval(mat,(-.281,.072*s,-.051),(.086,.067,.06),green)
            q.bar('Copper',(-.307,.065*s,-.085),(-.311,.055*s,-.161),
                  .015,c('putty'),j/3)
            for k in range(3):
                q.oval(mat,(-.334+.023*k,(.115+.01*k)*s,-.055+j*(k%2)),(j/2,)*3,dark,n=8)
        q.oval('Metal',(-.364,0,-.011),(.038,.062,.034),c('rail'))
        for s in (-1,1):
            q.oval(mat,(-.393,.035*s,-.014),(.011,.013,.008),c('black'))
            q.spline(mat,[(-.319,0,.004),(-.3,.023*s,.107),
                          (-.191,.022*s,.087),(-.172,.032*s,.122)],.013,c('sand'),n=6)
            for i in range(3):
                q.spline(mat,[(-.284,.128*s,-.067+i*j),(-.251,.156*s,-.081+i*j),
                              (-.209,.169*s,-.12+i*j),(-.183,.162*s,-.134+i*j)],.004,
                         c('porcelain'),n=5,steps=7)
        q.oval('Copper',(-.229,0,-.133),(.086,.1,.074),c('black'))
        q.taper(mat,[(-.344,-.052,-.166,j),(-.362,0,-.169,j),
                     (-.345,.054,-.165,j)],c('cream'))


def mane(q):
    # Staggered waves grow back from the cheeks. Each rib sinks
    # into the previous one, forks over a ridge and turns at its end.
    for row,count in enumerate(lion['locks']):
        r=p['curl'][row]
        for k in range(count):
            t=tau*(k+.5*(row%2))/count
            y,z=sin(t),cos(t)
            # Arch over brow and down the cheek. Bring the roots forward
            # along the throat then curve the tips across the shoulder.
            first=row==0
            reach=p['spread'][row]*(1+.046*sin(k*13))
            x=head.x-.099+row*.145-y*.018+.03*sin(5*t)
            centre=(x,.208+reach*y,.852+z*reach*(1.24 if z<0 else .98))
            if first and z>.43 and abs(y)>.35:
                continue
            with q.at(centre,pitch=-t):
                dx=.225+.043*cos(3*t)
                lift=.018*sin(k*5)
                pieces=tube
                def knot(f,offset=0):
                    a=pi*(f*2+.17*row)
                    radius=r*(.85+.15*sin(pi*f))*(1-f**2)+.003
                    u=dx*f+.032*sin(a*.5)
                    v=.042*sin(a)+offset*radius
                    w=lift+.034*sin(pi*f)-.108*(1-f)**5-.055*f**4
                    return u,v,w,radius
                path=[knot(f) for f in samples(0,1,pieces)]
                q.taper(mat,path,c('white',.78+.18*cos(3*t)),n=tube-3)
                for sign in (-1,0,1):
                    rib=[(u,v,w+h*.91,h/7) for u,v,w,h in (knot(f,sign*.48)
                         for f in samples(.08,.92,pieces-4))]
                    q.taper(mat,rib,c('white'),n=5)
    # A lower ruff at the throat, visible in the player's low angle.
    for i in range(9):
        t=i*pi/8
        x=.398-.24*sin(t)
        y=.195+.24*cos(t)
        with q.at((x,y,.676),yaw=pi/2-t):
            swing=.024*cos(3*t)
            q.taper(mat,[(0,0,.157,.069),(-.067,swing,.05,.081),
                         (-.083,.02,-.017,.087),(-.066,.026,-.099,.071),
                         (-.029,-.003,-.178,.049),(.027,-.037,-.204,.009)],
                    c('white',.83+.13*sin(4*t)))
            for a in (-1,0,1):
                off=a*.029
                q.spline(mat,[(-.085,off,.106),(-.242,off+swing,-.016),
                              (-.139,off+.034,-.115),(-.012,off,-.179)],
                         .009,c('porcelain'),n=5,steps=7)


def arm():
    q=Kit()
    with q.at(-elbow):
        q.oval(mat,elbow,(.151,.13,.139))
        q.taper(mat,p['wrist'],n=tube*2)
        q.oval(mat,(.019,0,.421),(.138,.114,.077),n=tube*2)
        for i in range(4):
            y=(i-1.5)*.049
            q.oval(mat,(-.078,y,.402-abs(y)*.24),(.069,.033,.06))
            q.oval(mat,(-.127,y,.371),(.017,.016,.013),c('cream'))
    q.make('Paw')


def pedestal():
    q=Kit()
    w=lion['length']
    d=lion['width']
    h=lion['plinth']
    iron=lion['stand']
    foot=lion['mark']
    # A broad course and a slim turned cornice. Scrolls face both flanks.
    q.box('Rose',(0,0,h/2-j),(w+6*foot,d+2*foot,h-2*j),2*j)
    q.box('Rose',(0,0,h-2*j),(w+6*foot+2*j,d+2*foot+2*j,4*j),j,c('white'))
    q.box('Enamel',(0,0,h+foot),(w+6*foot,d,2*foot),j,c('white'))
    q.box('Enamel',(0,0,h+iron/2+foot),(w,d,iron-2*foot),j,c('porcelain'))
    q.box('Copper',(0,0,crown-foot/2),(w+foot,d+2*j,foot),j)
    for s in (-1,1):
        x=s*(w/2+.029)
        for v in (-1,1):
            centre=(x,v*d/2,h+3*foot)
            q.arch(mat,centre,foot,foot*.75,4*j,steps=rim//2)
            for a in samples(0,2*pi,tube)[:-1]:
                q.oval(mat,(x+foot*.58*cos(a),v*d/2,h+foot*(3+.58*sin(a))),
                       (.027,.017,.027),n=6)
            q.spline(mat,[(x-foot*s,v*d/2,h+4*foot),(x+foot*s,v*d/2,h+6*foot),
                          (x+foot*s,v*d/2,h+2*foot),(x+s*foot*2.9,v*d/2,h+2.6*foot)],j*2,green)
    q.make('Plinth')


def build():
    q=muscle()
    expression(q)
    mane(q)
    z=max(v.z for v in q.verts)
    low=min(v.z for v in q.verts)
    for v in q.verts:
        v.z=(v.z-low)*lion['figure']/(z-low)
        v.z-=j*(1-v.z/lion['figure'])
    q.make('Lion')
    arm()
    pedestal()
    q=Kit()
    q.oval('Copper',(0,0,0),(rad,)*3,c('cream'),n=lion['runs'])
    q.make('Orb')
    gate=next(i for i,g in enumerate(course) if g[0]=='ball')
    for i,at in enumerate(lion['at']):
        pt=station(at,lion['seat'],crown)
        place('Lion','Guardian-'+str(i),pt)
        place('Plinth','Plinth-'+str(i),pt+Vector((lion['length']/2,.21,-crown)))
        place('Paw','Paw-'+str(i),pt+elbow)
        place('Orb','Gate-'+str(gate) if i else 'Orb-0',pt+Vector((0,0,rad)))
