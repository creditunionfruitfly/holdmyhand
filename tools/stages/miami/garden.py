"""Cut leaflets, a wind-swept crown, growth rings and low shelter planting."""
from deco import *

bed=finish['border']


def circles(m,key,rows,paint):
    n=solid['shaftSides']
    def fibre(v):
        ring,i=divmod(v,n)
        ratio=bed['stripe'][(ring//3)%len(bed['stripe'])]
        ratio+=bed['fold']*(cos(tau*i/n+ring//3)+sin(3*tau*i/n))/2
        ratio=min(1,ratio)
        return tuple(a*ratio+b*(1-ratio) for a,b in zip(c(paint),c('sunset')))
    rings=[]
    for band,(x,y,z,r) in enumerate(rows):
        values=[]
        for i in range(n):
            a=tau*i/n
            wobble=sin(a*3+band//3)+cos(a*2-band//3)
            reach=r+j*wobble/2
            values.append((x+reach*cos(a),y+reach*sin(a),z+j*wobble))
        rings.append(values)
    m.loft(rings,key,fibre,cap=False,smooth=True)
    for ring in (rings[0][::-1],rings[-1]):
        m.poly(ring,[range(n)],key,c(paint))


def trunk(n):
    h,r=trees['shaft'],trees['bark']
    m=Deco()
    # Each shed frond leaves a narrow rough lip. Vary the taper at
    # the foot, at the bend and at the crown shaft.
    def stem(t):
        return Vector((-h*(.17*t*t+.055*sin(t*tau)*(n-.25)), .095*h*sin(t*pi)*(1-2*n), h*t))
    sections=solid['divisions']
    rows=[]
    for i in range(sections):
        t=i/sections
        w=r*(.77+.53*(1-t)**8+.15*t**9+.05*sin(t*tau*2))
        for delta,scale in [(0,1),(.74,.98),(.88,1.06)]:
            rows.append((*stem(t+delta/sections),w*scale))
    circles(m,'Timber',rows,'bark')
    for i in range(trees['ribs']//2):
        t=i*tau/(trees['ribs']//2)
        base=stem(1)
        mid=base+Vector((cos(t)*r,sin(t)*r,-r))
        point=base+Vector((cos(t)*r*1.8,sin(t)*r*1.8,r*.4))
        m.bar('Timber',base-Vector((0,0,r*3)),mid,r*.34,c('rust'),r*.58,6)
        m.bar('Timber',mid,point,r*.58,c('bark'),j*2,6)
        if i%3:
            m.oval('Enamel',mid+Vector((r*cos(t),r*sin(t),-r)),(r*.55,r*.55,r*.72),
                   c('lime' if i%2 else 'rust',.44),n=8,m=4)
    name=m.make('Trunk'+str(n))
    mesh=meshes[name]
    # Run the long wood grain along the trunk. Use one board per
    # quadrant and keep the painted gaps away from the curved bark.
    count=solid['shaftSides']
    cut=count//4
    pitch=finish['squares']['Timber'][1]
    for face in mesh.polygons[:count*(len(rows)-1)]:
        a=face.index%count
        for loop in face.loop_indices:
            i=mesh.loops[loop].vertex_index
            u=((a%cut)+(i%count!=a))/cut
            v=(a//cut+bed['sweep']*(2*u-1))/finish['recipe']['boards']
            mesh.uv_layers.active.data[loop].uv=(m.verts[i].z/pitch,v)
    return name,stem(1)


def palm(n,coarse=False):
    m=Deco()
    rand=random.Random(seed+n)
    tx=trees['fronds']
    # The standing spears progressively relax into drooping older leaves.
    for i in range(tx):
        t=i*2*pi*(3-sqrt(5))/2+n*pi/5
        age=i/(tx-1)
        length=trees['crown']*(.86+.28*sin(age*pi))*rand.uniform(.92,1.07)
        along=Vector((cos(t),sin(t),0))
        side=Vector((-sin(t),cos(t),0))
        up=Vector((0,0,1))
        wind=Vector((*finish['recipe']['wind'],0))
        shoot=1-age
        def spine(u):
            bend=sin(u*pi/2)
            drift=length*(.22*u*u+.14*age*u)
            height=u*(shoot*.78+1.1)-u*u*(.9+1.1*age)
            return (along*length*(.36*shoot+.79*bend)*u+up*height*length+
                    wind*drift+side*length*.035*sin(u*pi*2))
        # A continuous triangular midrib. Lighten the fresh rachis.
        steps=trees['ribs']//(2 if coarse else 1)
        bands=[]
        for u in line(0,1,steps//2):
            p=spine(u)
            w=j*(1-u)*3+j/2
            bands.append([p-side*w,p+side*w,p+up*w])
        m.loft(bands,'Palm',c('lemon' if age>.83 else 'mint',.82),cap=False)
        for idx in range(1,steps):
            for hand in (-1,1):
                u=(idx+hand*.15+rand.uniform(-.22,.22))/steps
                start=spine(u)
                root=spine(min(1,u+.05))-start
                normal=side*hand
                wide=root.normalized()*length/steps*(.43+rand.random()*.31)
                span=length*sin(pi*u)**.6*rand.uniform(.175,.29)
                # Tilt one row into the storm. Twist the opposite row,
                # splitting a few ends to break the silhouette.
                lean=rand.uniform(.26,.9)
                flow=normal*span+along*span*lean+wind*.23*span
                fall=span*rand.uniform(.55,1.22)
                mid=start+flow*.52+up*(sin(u*pi*3)*.085*span-.17*fall)
                tip=start+flow*.94-up*fall
                scale=rand.uniform(.7,1.18)
                colour='lemon' if age>.89 and idx%5 else ('lime' if n%2 else 'mint')
                if coarse:
                    verts=[start-wide,start+wide,tip]
                    faces=[[0,1,2]]
                else:
                    verts=[start-wide*.8,start+wide*.8,mid+wide,mid-wide,
                           tip+up*j,tip-wide*.32]
                    faces=[[0,1,2,3],[3,2,4,5]]
                m.poly(verts,faces,'Palm',lambda v:c(colour,scale*(.62+.12*v)),smooth=True)
    return m.make(('Top' if not coarse else 'Horizon')+str(n))


def garden():
    palms=[(trunk(k),palm(k)) for k in range(2)]
    shrubs=[understory(k) for k in range(3)]
    rand=random.Random(seed)
    for i,(bank,y) in enumerate(trees['trees']):
        (stem,offset),top=palms[(i+i//2)%len(palms)]
        hand=1 if bank else -1
        x=hand*(solid['reef']+.65*rail+rand.uniform(0,rail/2))
        height=rand.uniform(.77,1.24)
        z=0 if bank else lip
        origin=Vector((x,y,z))
        yaw=rand.uniform(-pi/6,pi/6)
        pivot=origin+Matrix.Rotation(yaw,3,'Z')@offset*height
        place(stem,'Bark-'+str(i),origin,yaw,(height,)*3)
        place(top,'Crown-'+str(i),pivot,rand.uniform(-pi/9,pi/9),(height,)*3)
        for k in range(3):
            p=x+hand*rand.uniform(-lip*2,lip*2),y+(k-1)*rail,z
            scale=rand.uniform(.55,1.1)
            place(shrubs[(i+k)%3],'Garden-'+str(i)+'-'+str(k),p,rand.uniform(0,tau),(scale,)*3)
    horizon=palm(0,True)
    for i in range(len(trees['trees'])):
        west=i%2 or i*chunk+floor>=solid['channel']
        pos=Vector((-solid['front']-chunk*1.5 if west else solid['ocean']-rail,
                    floor+bay+i*chunk,lip if west else 0))
        (stem,offset),_=palms[0]
        scale=rand.uniform(1.35,2.14) if west else rand.uniform(.65,1.08)
        place(stem,'BarkFar-'+str(i),pos,0,(scale,)*3)
        place(horizon,'FanFar-'+str(i),pos+offset*scale,0,(scale,)*3)


def flower(m,tone):
    # Overlap the outer lobes of the trumpet. Colour comes up from a
    # shaded throat, with a crease along the middle of each lobe.
    r,h=bed['corolla'],bed['bud']
    count=bed['petals']
    arc=pi/count
    steps=bed['fan']
    for finger in range(count):
        angle=finger*tau/count
        verts=[]
        for t in line(-1,1,steps):
            a=angle+t*arc*(1+bed['sweep'])
            v=(1-t*t)
            for u in line(0,1,3):
                radius=j+u*r*(1-bed['sweep']*(1-v))
                z=h*(u+u*u*(t*bed['sweep']+bed['fold']*cos(t*tau)))
                verts.append((cos(a)*radius,sin(a)*radius,z))
        m.poly(verts,[(i,i+1,i+5,i+4) for i in range(steps*4) if i%4!=3],
               'Ribbon',lambda i:c(tone,(1+i%4)/4),True)
    m.bar('Enamel',(0,0,0),(j,0,h*2),j/2,c('lemon'),sides=count)
    m.oval('Enamel',(j,0,h*2),(j,j,j),c('mango'),n=count,m=3)


def blade(m,i,length,width,height,colour,rand):
    n=bed['blades']
    w=bed['fold']
    rows=[]
    roll=rand.uniform(-bed['sweep'],bed['sweep'])
    for u in line(0,1,n):
        arc=sin(u*pi)
        span=j/2+width*arc**.65
        curve=length*u*u*bed['sweep']
        mid=Vector((length*u,roll*u*u*length,height*(arc/2+u/2)))
        wind=Vector((*finish['recipe']['wind'],0))*curve
        # The pose follows a different radial shoot at each node, so
        # bring the world-space gust back to this leaf's local frame.
        mid+=m.transform.to_3x3().transposed()@wind
        for side in (-1,0,1):
            notch=side==1 and i%bed['split']==0 and u==(n-1)/n
            edge=span*side*(w if notch else 1)
            rows.append(mid+Vector((-abs(edge)*w,edge,span*w*(1-2*abs(side))+roll*edge*u)))
    scale=rand.uniform(1-bed['sweep'],1)
    def paint(v):
        return c(colour[int(v%3==1)],scale*(1+(v//3/n-1)/2))
    m.poly(rows,[(a,a+3,a+4,a+1) for a in range(n*3) if a%3!=2],'Palm',paint,True)


def understory(k):
    m=Deco()
    rand=random.Random(seed+k)
    tones=bed['tones'][k]
    for i in range(trees['shrubs']):
        t=i*pi*(3-sqrt(5))
        r=rand.uniform(rail/2,rail)
        height=(1+lip-i/trees['shrubs'])*r
        with m.at((0,0,0),t):
            blade(m,i,r,rand.uniform(lip/2,lip*2)*r,height,tones,rand)
            if i%bed['fan']==k:
                tip=Vector((r/2,0,r))
                tip+=m.transform.to_3x3().transposed()@Vector((*finish['recipe']['wind'],0))*r*bed['sweep']
                bend=Vector((0,j,tip.z/2))
                m.pipe('Enamel',[(0,0,0),bend,tip],j/2,c('fern'),n=bed['petals'])
                with m.at(tip,pitch=rand.uniform(0,pi/2),roll=pi/4):
                    flower(m,tones[2])
    return m.make('Bed'+str(k))
