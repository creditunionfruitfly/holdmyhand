"""Cut leaflets, a wind-swept crown, growth rings and low shelter planting."""
from deco import *


def circles(m,key,rows,paint):
    n=solid['shaftSides']
    m.loft([[(x+r*cos(tau*i/n),y+r*sin(tau*i/n),z) for i in range(n)]
            for x,y,z,r in rows],key,c(paint),smooth=True)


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
    return m.make('Trunk'+str(n)),stem(1)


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


def understory(k):
    m=Deco()
    rand=random.Random(seed+k)
    for i in range(trees['shrubs']):
        t=i*pi*(3-sqrt(5))
        r=rand.uniform(.45,1)*rail
        with m.at((0,0,0),t):
            # A folded leaf keeps a highlight where the sides meet.
            w=r*rand.uniform(.064,.22)
            h=r*(1.15-i/trees['shrubs'])
            m.poly([(0,0,0),(.42*r,-w,h*.83),(.75*r,-w*.77,h),
                    (r,0,h*.8),(.75*r,w*.77,h),(.42*r,w,h*.83),
                    (.48*r,0,h)],[(0,1,6),(1,2,3,6),(6,3,4,5),(6,5,0)],
                   'Palm',c(('lime','leaf','mint')[k],rand.uniform(.68,1.2)))
            if k and i%4==0:
                m.bar('Enamel',(0,0,0),(r*.5,0,r),j,c('fern'),sides=4)
                for t in line(0,tau,5)[:-1]:
                    m.oval('Enamel',(r*.5+4*j*cos(t),4*j*sin(t),r),
                           (5*j,5*j,3*j),c('punch' if k==1 else 'mango'),n=5,m=3)
                m.bar('Enamel',(r*.5,0,r),(r*.5,0,r+lip),2*j,c('lemon'),sides=4)
    return m.make('Bed'+str(k))
