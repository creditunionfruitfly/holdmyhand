"""River gums. Irregular peeled stems and long hanging sprays of leaves."""
from country import *
from geology import grade

diameter=plants['trunk']
spread=plants['spread']
height=chunk
up=Vector((0,0,1))


def radial(angle):
    return Vector((cos(angle),sin(angle),0))


def blade(f,foot,axis,wide,curl,t,width=1):
    # A midrib fold catches the warm light along one edge. Tint the
    # underside of each spray without lighting the leaves like a sphere.
    p=foot+axis*.38
    q=foot+axis*.75+curl*.25
    r=foot+axis+curl
    w=wide*width
    bend=wide.cross(axis.normalized())*.42
    f.poly([foot,p-w,p+bend,p+w,q-w*.65,q+bend,q+w*.65,r],
           [(0,1,2),(0,2,3),(1,4,5,2),(2,5,6,3),(4,7,5),(5,7,6)],'Leaf',t,True)


def spray(f,root,rng,a,vigour):
    # Fans alternate at each node of a drooping raceme.
    arm=radial(a)*rng.uniform(.36,.68)*vigour
    cross=up.cross(arm).normalized()
    length=rng.uniform(.48,1.25)*vigour
    def centre(t):
        return root+arm*t-up*length*(t*t-.33*t)
    f.sweep('Timber',[(*centre(u),j*(1-u*.7)) for u in (0,.5,1)],.59,4,False)
    tone=rng.choice(('olive','moss','sage','leaf','verde'))
    for k in range(tube):
        t=(k+1)/tube
        side=1 if k%2 else -1
        phi=a+side*rng.uniform(.42,1.72)
        r=radial(phi)
        size=rng.uniform(.19,.4)*vigour
        stem=centre(t)
        axis=(r*rng.uniform(.52,1.2)-up*(.35+t/2))*size
        curl=(cross*side/3-up*.6)*size
        col=c(tone if k<tube-2 else 'sap',rng.uniform(.72,1.53))
        blade(f,stem,axis,up.cross(r)*size*.138,curl,col)


def bole(f,path,rng,steps=tube,detail=True):
    r=[rng.uniform(.87,1.13) for _ in range(steps)]
    f.sweep('Trunk',path,rng.uniform(.78,1.08),steps,True,
            lambda k,i:r[i]+.05*sin(k+i*tau/steps))
    if not detail:
        return
    a,b=map(lambda q:Vector(q[:3]),path[-2:])
    # Dark patches where strips of the old bark lift off.
    along=(b-a).normalized()
    across=along.orthogonal().normalized()
    edge=across.cross(along)
    for theta in line(rng.uniform(0,1),tau,3)[:-1]:
        n=across*cos(theta)+edge*sin(theta)
        v=n.cross(along)
        rad=path[-2][3]
        p=a+n*rad
        q=a.lerp(b,.61)+n*(.39*rad+path[-1][3]*.61)
        f.poly([p-v*rad*.33,p+v*rad*.25,q+v*rad*.2+n*j*3,q-v*rad*.11+n*rad*.56,
                q+n*rad*.48-along*rad*2],[(0,1,2,3),(3,2,4)],'Leaf',c('cedar'))


def tree(k):
    rng=random.Random(seed+k)
    f=Kit()
    d=diameter
    base=radial(k)*rng.uniform(.25,1)
    centre=base*.45+up*height*.23
    top=base+up*height*.395
    trunk=[(0,0,-d,1.75*d),(0,0,d*2,d*1.14),(*centre,d),(*top,d*.72)]
    bole(f,trunk,rng,tube*2)
    # Raised roots approach the stem tangentially and die below grade.
    for a in line(0,tau,tube//2)[:-1]:
        u=radial(a)
        end=diameter*rng.uniform(2.5,4)
        bole(f,[(*(up*d+u*d*.64),d*.57),(*(u*d*1.5+up*d/2),d*.4),
                (*(u*end-up*d/8),j)],rng,tube//2,False)
    sprays=Kit()
    branches=tube//2+k%3
    for i in range(branches):
        a=tau*(i+rng.uniform(-.33,.33))/branches
        size=rng.uniform(.77,1)
        start=centre.lerp(top,(i+1)/branches)
        elbow=start+radial(a)*(size*spread*.42)+up*rng.uniform(.42,1.7)
        shoulder=elbow+radial(a+.45)*(spread*.21)+up*rng.uniform(.43,1)
        fork=shoulder+radial(a-.28)*spread*.19+up*rng.uniform(.5,1.6)
        bole(f,[(*start,d*.55),(*elbow,d*.42),(*shoulder,d*.32),(*fork,d*.21)],rng)
        for side in (-1,1,0):
            jct=shoulder if side<0 else fork
            tip=a+side*rng.uniform(.5,1.32)
            sign=1 if i%2 else -1
            mid=jct+radial(tip)*(spread*.25)+up*rng.uniform(.23,.92)
            leaf=mid+radial(tip+sign*.42)*rng.uniform(.45,.94)+up*rng.uniform(.26,1)
            bole(f,[(*jct,d*.19),(*mid,d*.11),(*leaf,j*1.5)],rng,tube//2,False)
            if side==1 and i%3==k%3:
                continue
            for q in (-1,0,1):
                twig=tip+q*pi/2
                node=mid if q<0 else leaf
                p=node+radial(twig)*spread/5+up*rng.uniform(-.23,.75)
                f.bar('Trunk',node,p,2*j,.74,j,4)
                for r in (-1,0,1):
                    spray(sprays,p,rng,twig+r*1.52,rng.uniform(.92,1.54))
                # Fine crowns behind the hanging outer sprays. Fork at
                # different heights so one branch never reads as a palm.
                mist=random.Random(seed+len(f.verts))
                for r in (-1,1):
                    q0=node.lerp(p,mist.uniform(.32,.83))
                    direction=radial(twig+r*mist.uniform(.52,1.5))
                    q1=q0+up*mist.uniform(.1,.86)+direction*mist.uniform(.35,.82)
                    sprays.bar('Trunk',q0,q1,j*.82,.8,j/2,4)
                    for m in range(tube):
                        sprig=direction+up.cross(direction)*mist.uniform(-1,1)
                        u=q0.lerp(q1,mist.uniform(.07,1))
                        b=sprig*mist.uniform(-.23,.41)-up*mist.uniform(.12,.36)
                        w=up.cross(sprig)*mist.uniform(j*1.25,j*4)
                        sprays.poly([u,u+w+b*.45,u+b,u-w+b*.45],[(0,1,2,3)],
                                    'Leaf',c(mist.choice(('sage','verde','olive','leaf')),1.25))
        # Weather broken spur and dark heartwood at its snapped end.
        direction=radial(a-.72)+up*rng.uniform(-.5,.9)
        bud=elbow+direction*d*2
        f.bar('Trunk',elbow,bud,d*.24,end=d*.16,sides=tube//2)
        f.bar('Timber',bud,bud+direction*j,d*.12,sides=tube//2)
    return f.make('Stem-'+str(k)),sprays.make('Foliage-'+str(k))


def build():
    shapes=[tree(k) for k in range(plants['stands'])]
    for i,(x,y,h) in enumerate(plants['trees']):
        stem,leaves=shapes[i%len(shapes)]
        a=(i*spread)%tau
        root=(x,y,grade(x,y))
        scale=(h/height,)*3
        place(stem,'Gum-'+str(i),root,a,scale)
        place(leaves,'Crown-'+str(i),root,a,scale)
