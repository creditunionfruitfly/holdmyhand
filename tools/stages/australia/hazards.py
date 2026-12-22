"""Ten readable contact poses at the measured gameplay stations."""
from country import *
from geology import grade
from gums import blade,radial,up

items=read('hazards')
motion=finish['motion']
band=traps['bandDepth']
reach=yard['wire']
dark=c('char')
tip=c('heat')
heart=c('heart')


def stone(f,rng):
    # A rounded block with broken planes. Keep the six extrema of the
    # measured rolling diameter even where the softer beds have worn away.
    n=rim
    R=traps['stoneRadius']
    rings=[]
    tints=[]
    phase=rng.uniform(-pi,pi)
    for angle in line(-pi/2,pi/2,n//2)[1:-1]:
        ring=[]
        for a in line(0,tau,n)[:-1]:
            unit=Vector((cos(angle)*cos(a),cos(angle)*sin(a),sin(angle)))
            e=max(map(abs,unit))
            wear=cos(a*5+phase+angle)*sin(angle*7)+cos(a*6+phase)+cos(angle*13)
            r=R*(1-(1-e)*(.16+.052*wear+rng.uniform(-.07,.09)))
            ring.append(unit*r)
            value=.86+wear*.11+rng.uniform(-.06,.06)
            tints.append((value*.94,value*.82,value*.88))
        rings.append(ring)
    f.loft(rings,'Gibber',lambda i:tints[i],cap=False,smooth=True)
    for sign,row in ((-1,rings[0][::-1]),(1,rings[-1])):
        f.poly([*row,(0,0,sign*R)],[(i,(i+1)%n,n) for i in range(n)],'Gibber',.8,True)


def log(f,rng):
    # A sunburnt log has to fit under the same peak as the small barrel.
    limit=items['barrel']['small'][1]
    r=limit/2-j
    knots=[]
    for i,x in enumerate(line(-edge,edge,tube)):
        v=sin(pi*i/tube)
        knots.append((x,j*sin(i),r+v*j,r*(.86+.08*sin(i*2))))
    f.sweep('Trunk',knots,.93,n=tube*2,grain=lambda k,i:1+j*sin(k+i))
    for sign in (-1,1):
        z=knots[-1 if sign>0 else 0][2]
        x=sign*(edge-j)
        for k in range(5):
            f.bar('Timber',(x,0,z),(x+sign*j*2,0,z),r*(.85-k*.14),1.28-k*.18,sides=tube*2)
            x+=sign*j*2
    # Raised bark, broken spurs and bands around the split ends.
    for i in range(rim):
        x=rng.uniform(-half,half)
        v=rng.uniform(-.94,.92)
        a=rng.uniform(.27,.41)
        b=rng.uniform(.43,.75)
        z=r+v*r*.71
        y=-r*sqrt(1-v*v*.5)
        f.poly([(x,y+j,z-2*j),(x+a,y-j,z-2*j),(x+b,y+j,z+j),
                (x+a,y-j,z+2*j)],[(0,1,3),(1,2,3)],'Leaf',c('umber' if i%4==0 else 'cedar'))
    for x in (-half*.9,half*.47,half*.83):
        f.bar('Timber',(x,-j,r),(x+r,-r,r*1.74),j*5,.7,j*3,tube//2)
    f.bar('Trunk',(-half*1.17,-r*.42,j*6),(half*1.17,-r*.82,j*5),j*5,.64,j*4,tube)


def bough(f,rng):
    # A single low branch reaches away from the trunk. Extra shoots
    # lie above the clearance inside the footprint or beyond the verge.
    radius=items['girder']['width']/2
    path=[]
    for k,x in enumerate(line(-reach,reach,tube)):
        span=abs(x)/reach
        h=radius+(span**4)*rail*.85
        path.append((x,0,h,radius*(1-k/(tube*4))))
    f.sweep('Trunk',path,n=tube*2)
    for i in range(tube):
        x=reach*(2*i/tube-1)
        h=radius+(x/reach)**4*rail*.85
        z=rng.uniform(.26,.71)
        f.sweep('Trunk',[(x,0,h,3*j),(x-.12,0,h+z*.36,2*j),(x+.09,0,h+z,j)],n=6)
        for k in range(5):
            p=Vector((x+.09,0,h+z-k*j))
            u=Vector((rng.uniform(-.38,.38),0,rng.uniform(-.21,.16)))
            blade(f,p,u,Vector((0,j*2,j)),Vector((j*2,0,-j*2)),c(rng.choice(('sage','sap','olive'))))
    for side in (-1,1):
        # A twist of pale splintered bark picks up the silhouette in shade.
        for k in range(4):
            x=(k+1)*rail*.63*side
            z=radius+(x/reach)**4*rail*.85
            f.bar('Trunk',(x,0,z),(x-.27,0,z+.18),3*j,1.19,j*2,tube//2)


def mob(f,rng):
    # The animal itself is a skinned draw in the two players. Its mark is
    # a pair of long prints and the end of a tail drag on the correct side.
    for side in (-1,1):
        y=side*traps['mobDepth']/4
        f.oval('Coat',(0,y,j/4),(rail/5,4*j,j),c('cedar'),n=tube,m=4)
        for k in range(3):
            f.oval('Coat',(-rail/5,y+2*j*(k-1),j/3),(j*3,j,j),c('umber'),n=6,m=3)
    f.sweep('Coat',[(0,0,0,j),(rail/4,0,0,2*j),(rail/2,j,0,j)],c('cedar'),4)


def fire(f,rng,width,high,near):
    # Twisted flame sheets grow from separate knots of charcoal. The
    # surface program animates breakup while the hot cores stay bright.
    n=motion['plumes']
    if not near:
        n*=2
    spacing=width/n
    for i in range(n):
        x=spacing*(i+.5)-width/2
        f.bar('Timber',(x-spacing*.23,-band/4,band/9),
              (x+spacing*.23,band/4,band/11),band/11,dark,sides=5)
        for k in range(4):
            # Correlate adjacent plumes, then divide into a low yellow
            # foot, a curling sheet and two red streamers behind it.
            swell=.63+.22*cos((i+.5)/n*tau*2)+.15*sin((i+.5)/n*tau*3)
            h=high*min(1,swell*rng.uniform(.58,1.39))*(.37 if k==0 else 1)
            y=band*(k-1.5)/5
            wind=min(width/2-x-spacing/3,rng.uniform(.095,.34)*h)
            r=min(spacing*.53,width/2-abs(x))
            points=[]
            tint=[]
            phase=rng.uniform(0,tau)
            for row,t in enumerate(line(0,1,tube)):
                b=wind*t*t
                cx=x+b+r*1.15*sin(t*tau*(1+k/4)+phase)*sin(pi*t)
                cy=y+j*2*cos(t*tau+phase)
                radius=r*((1-t)**.69+j)*(.82+.22*cos(t*tau*2+phase)) if t else r
                for hand in (-1,0,1):
                    px=max(-width/2,min(width/2,cx+radius*hand))
                    points.append((px,cy-j*3*(1-abs(hand)),t*h))
                    weight=min(1,(t+.12*abs(hand))*(1.71 if k else .83))
                    tint.append((1-weight**4*.76,heart[1]*(1-weight)**3+tip[1]*weight*.075,
                                 heart[2]*(1-weight)**6+tip[2]*weight*.024))
            # Clip the inner edge by translating complete rows to avoid
            # zero-area triangles at a hard clamp.
            for first in range(0,len(points),3):
                u,v,w=points[first:first+3]
                if w[0]-u[0]<j:
                    x0=max(-width/2,min(width/2-j,u[0]))
                    for m in range(3):
                        _,b,z=points[first+m]
                        points[first+m]=(x0+m*j/2,b,z)
            faces=[(k,k+1,k+4,k+3) for k in range(len(points)-3) if k%3!=2]
            f.poly(points,faces,'Wick',lambda k:tint[k],True)
        # Thin, cracked black stems against the light.
        for k in (-1,1):
            f.bar('Timber',(x,-band*.35,band/16),
                  (x+k*spacing/3,-band*.39,h*rng.uniform(.11,.34)),j*2,dark,j/2,4)


def build():
    for i,(kind,y,x) in enumerate(course):
        f=Kit()
        rng=random.Random(seed+i)
        z=0
        if kind=='fire':
            h=motion['flameHeight']
            width=traps['flameSpan']
            outer=motion['fireline']
            fire(f,rng,width,h,True)
            # Stationary outer flames clear the marked break whichever
            # way the seeded run mirrors the moving inner band.
            for side in (-1,1):
                group=Kit()
                span=outer-width
                fire(group,rng,span,h*(1 if i==len(course)-1 else .77),False)
                install(group,f'Fire-{i}-{side}',(side*(width+span/2),y,0))
        elif kind=='bough':
            bough(f,rng)
            z=traps['underside']
        elif kind=='stone':
            stone(f,rng)
            z=traps['stoneRadius']
        elif kind=='log':
            log(f,rng)
        else:
            assert kind=='mob'
            mob(f,rng)
        if kind in ('log','bough'):
            bottom=min(point.z for point in f.verts)
            for point in f.verts:
                point.z-=bottom
        install(f,'Gate-'+str(i),(x,y,z),pi if kind=='mob' and x<0 else 0)
