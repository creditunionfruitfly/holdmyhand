"""Ribbed sun canopies, sling chairs, towels and the grass verge."""
from deco import *

row=finish['cabana']
length=row['length']
width=row['width']
dip=row['sag']
hem=row['hem']


def canopy(m,k,bright,trim):
    top=row['rise']
    radius=row['radius']
    parts=solid['shaftSides']
    spokes=range(parts)
    with m.at((0,0,0),k*tau/parts,pitch=-pi/(parts*2)):
        m.bar('Timber',(0,0,-lip),(0,0,top+lip),j*3,c('shell'),sides=8)
        for z in (lip,rail,top-dip*8,top):
            m.bar('Enamel',(0,0,z),(0,0,z+dip),j*4,c(trim),4*j,8)
        m.oval('Metal',(0,0,top+lip),(dip,)*3,c('trim'),n=8,m=5)
        for i in spokes:
            u,v=(Vector((cos(q*tau/parts),sin(q*tau/parts),0)) for q in [i,i+1])
            shade=bright if (i+k)%2 else 'snow'
            net=[]
            for a in line(0,1,5):
                warp=u.lerp(v,a)
                chain=[]
                for t in line(0,1,5):
                    z=top-(dip*t+hem*t*t)*(1+sin(a*pi)/4)
                    chain.append(warp*(4*j+(radius-4*j)*t)+Vector((0,0,z)))
                chain.append(chain[-1]+Vector((0,0,-hem*(.83+.16*sin(a*pi)))))
                net.append(chain)
            n=len(net[0])
            vert=[p for line_ in net for p in line_]
            faces=[(a,a+1,a+1+n,a+n) for a in range(len(vert)-n) if a%n!=n-1]
            m.poly(vert,faces,'Canvas',c(shade),True)
            rib=net[0]
            m.pipe('Timber',rib[:-1],j,c('trim'),n=5)
            m.pipe('Enamel',[(0,0,top-dip*8),rib[3]],j,c('trim'),n=5)
            m.oval('Metal',rib[-2],(j*2,)*3,c('lemon'),n=6,m=3)
            m.pipe('Canvas',[band[-1] for band in net],j,c(trim),n=4)


def sling(m,n,cloth,towel):
    z=width/2
    w=width/2
    head=length/8
    # Continuously changing tangent near the hinge. The cloth sinks
    # towards the centre between two tubular side members.
    stations=[(-length/2,z),(-length/4,z-j),(head,z),(head+hem,z+dip),
              (length*.4,z+width*(.58 if n==0 else .86))]
    def path(x,lift=0):
        r=dip*(1-(x/w)**2)
        return [(x,y,h+lift-r*(.34 if i==len(stations)-1 else 1))
                for i,(y,h) in enumerate(stations)]
    for hand in [-1,1]:
        x=w*hand
        m.pipe('Metal',path(x),2*j,c('shell'),n=6)
        m.pipe('Metal',[(x,head,z),(x,head+hem,0),(x,head+width*.74,0),path(x)[-1]],2*j,c('smoke'),n=6)
        m.pipe('Metal',[(x,-length*.41,z),(x,-length*.41,0),(x,-length/4,0),(x,-length/6,z)],2*j,c('shell'),n=6)
        m.bar('Metal',(x,head,z),(x+hand*3*j,head,z),4*j,c('lemon'),sides=8)
        m.bar('Metal',(x,head+hem,0),(x,head+width/2,dip),j*2,c('smoke'),sides=6)
        m.bar('Metal',(x,head+width/2,dip),(x,head+width*.74,0),j*2,c('smoke'),sides=6)
        m.bar('Enamel',(x,head+width/2,dip),(x-hand*dip,head+width/2,dip),dip,c('indigo'))
    for y,h in stations:
        m.pipe('Metal',[(-w,y,h),(-w,y,h-dip-j),(w,y,h-dip-j),(w,y,h)],j,c('trim'),n=5)
    edges=line(-w,w,7)
    for i,(a,b) in enumerate(zip(edges,edges[1:])):
        m.poly(path(a)+path(b),[(q,q+5,q+6,q+1) for q in range(4)],'Canvas',c(cloth if i%2 else 'snow'),True)
    # A rolled towel on one chair, a striped hanging towel on the other.
    if n:
        m.bar('Canvas',(-w*.75,-hem,z),(w*.75,-hem,z),dip,c(towel))
        for x in [-.48,.42]:
            m.bar('Canvas',(x*w,-hem,z),(x*w+2*j,-hem,z),dip+j/2,c('shell'))
        return
    for i,(a,b) in enumerate(zip(edges[1:],edges[2:-1])):
        def face(x):
            p=path(x,2*j)
            return p[1:]+[(x,p[-1][1]+dip,p[-1][2]),(x,p[-1][1]+dip,2*dip)]
        m.poly(face(a)+face(b),[(q,q+6,q+7,q+1) for q in range(5)],'Canvas',c('shell' if i==1 else towel),True)


def pair(k):
    bright,towel,trim=row['canvas'][k]
    m=Deco()
    canopy(m,k,bright,trim)
    for n,hand in enumerate([-1,1]):
        with m.at((hand*width,-width/2,0),hand*pi/(2*solid['shaftSides'])):
            sling(m,n,bright,towel)
    m.bar('Enamel',(0,-width,0),(0,-width,width*.59),lip/2,c(trim))
    m.bar('Enamel',(0,-width,width*.58),(0,-width,width*.67),width*.38,c('shell'))
    m.bar('Glass',(0,-width,width*.67),(0,-width,width*.94),lip/2,c('mango'),dip,8)
    return m.make('Shaded'+str(k))


def grass():
    m=Deco()
    rng=random.Random(seed)
    # Seed heads lean away from the ocean. Longitudinal slits in the
    # fans keep sunlight on the sand visible from the runner's height.
    for i in range(row['tufts']):
        base=Vector((rng.uniform(-width/2,width/2),rng.uniform(-width,width),0))
        for j0 in range(solid['shaftSides']):
            d=rng.uniform(0,tau)
            size=rng.uniform(dip,width)
            vec=Vector((cos(d),sin(d),0))
            blade=Vector((-vec.y,vec.x,0))*j
            root=base+vec*hem
            knee=root+Vector((0,0,size*.6))+vec*size*.22
            tip=root+vec*(size*.77)+Vector((-hem,0,size*.93))
            m.poly([root-blade,root+blade,knee+blade,knee-blade,tip],
                   [(0,1,2,3),(3,2,4)],'Palm',lambda q:c('leaf' if q<3 else 'lime',.8))
            if not j0:
                head=tip+Vector((-hem/2,0,dip))
                m.bar('Palm',tip,head,j,c('sunset'),j/3,4)
    return m.make('Oats')


def beach():
    models=[pair(k) for k in range(len(row['canvas']))]
    for i,(x,y,kind,turn) in enumerate(row['stations']):
        assert y+length<solid['channel'] and x-row['radius']>solid['reef']
        place(models[kind],'Cabana-'+str(i),(x,y,0),radians(turn))
    verge=grass()
    rand=random.Random(seed)
    for i in range((solid['channel']-floor)//2):
        y=floor+2*i+rail
        s=rand.uniform(.54,1.22)
        x=solid['reef']+rand.uniform(width,rail)
        if any(abs(y-b)<rail*2 and a-x<rail*2 for a,b,_,_ in row['stations']):
            continue
        place(verge,'Oats-'+str(i),(x,y,0),rand.uniform(-pi/8,pi/8),(s,)*3)
