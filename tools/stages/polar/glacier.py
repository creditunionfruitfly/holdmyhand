"""Tidewater ice with a broken waterline, full-height splits and corniced shoulders."""
from ice import *

plan=finish['tongues']
scallop=plan['scallop']
levels=plan['ell']


def serac(q,at,size,rng,lean=(0,0),smooth=False):
    """The same crack continues round the section as it rises."""
    a,b,h=size
    n=tube if smooth else rim//2
    lip=rng.uniform(-.106,.107)
    snow=rng.uniform(.43,.84)
    phase=rng.uniform(-pi,pi)
    noise=[rng.uniform(.91,1) for i in range(n)]
    profile=[]
    for i in range(n):
        u=tau*i/n
        def cross(t):
            return copysign(abs(t)**(.81 if smooth else .42),t)
        # Use an irregular rounded rectangle rather than a cylinder.
        profile.append((cross(cos(u)),cross(sin(u)),.023*sin(3*u+phase)+.018*sin(6*u-phase)+lip*cos(u)))
    rings=[]
    for level in levels:
        crown=ramp(.81,1,level)
        nose=ramp(.18,.33,level)
        below=1-ramp(0,.18,level)
        row=[]
        for i,(x,y,r) in enumerate(profile):
            u=tau*i/n
            split=sin(5*u+phase+level*2)
            roll=1-.13*below+.078*nose-.17*crown*crown
            scale=roll*(noise[i]+.027*split+.033*sin(5*level+u))
            z=h*level*(1+r)+scallop*.57*level*sin(13*u)
            row.append(Vector(at)+Vector((a*x*scale+level*lean[0],b*y*scale+level*lean[1],z)))
        rings.append(row)
    def colour(index):
        level=levels[index//n]
        v=index%n
        blue=.07+.14*sin(tau*v*3/n+phase)+.48*(1-ramp(.19,.67,level))
        blue+=.31*ramp(.98,.92,noise[v])
        return mix(rgb('white'),rgb('blue'),min(1,max(0,blue)))
    neck=2
    cap=min(len(levels)-3,next(i for i,v in enumerate(levels) if v>=snow))
    q.loft(rings[:neck+1],'Blue',colour,cap=False,smooth=True)
    q.loft(rings[neck:cap+1],'Rime',lambda i:colour(i+n*neck),cap=False,smooth=smooth)
    q.loft(rings[cap:],'Firn',lambda i:colour(i+n*cap),cap=False,smooth=True)
    # Use a fan. The crown and the underwater heel need not be planar.
    for row,material in [(rings[-1],'Firn'),(rings[0][::-1],'Blue')]:
        centre=sum(row,Vector())/n
        q.poly(row+[centre],[(i,(i+1)%n,n) for i in range(n)],material,1,True)


def front(index,spec):
    x,y,u,v,height,depth,cols=spec
    rng=random.Random(seed+index)
    tangent=Vector((u-x,v-y,0))
    along=tangent.length
    tangent.normalize()
    normal=Vector((-tangent.y,tangent.x,0))
    root=Vector((x,y,water))
    q=Ice()
    increments=[rng.uniform(.42,1.68) for _ in range(cols)]
    total=sum(increments)
    step=0
    measures=[]
    for k,inc in enumerate(increments):
        w=inc*along/total
        at=(step+w/2)*tangent
        shift=normal*(depth*rng.uniform(-.12,.27))
        high=height*(.75+.22*sin(k*1.44+index)+rng.uniform(-.28,.17))
        foot=-max(link,high*levels[2])
        a=rng.uniform(.91,1.54)
        topple=high*plan['turn']*rng.uniform(-.69,.94)
        lean=tangent*(w*rng.uniform(-.39,.39))+normal*topple
        with q.at(at+shift+normal*depth*.39+Vector((0,0,foot)),atan2(tangent.y,tangent.x)):
            serac(q,(0,0,0),(w/2*a,depth/2,high-foot),rng,
                  (lean.dot(tangent),lean.dot(normal)))
        measures.append((at,high))
        # A tilted, lower rib widens the base at a few much deeper splits.
        if k%3!=index%3:
            r=w*rng.uniform(.23,.56)
            tall=high*rng.uniform(.36,.82)
            loc=at-normal*rng.uniform(0,link)+tangent*rng.uniform(-w/3,w/3)
            with q.at(loc,atan2(tangent.y,tangent.x)+rng.uniform(-.39,.39)):
                serac(q,(0,0,foot),(r,r*1.23,tall-foot),rng,
                      (rng.uniform(-r*.69,r*.69),-r*.41),smooth=True)
        # Debris foot. Layer toppled plates and a few darker, old shards.
        for _ in range(plan['shards']):
            scale=link*rng.uniform(.18,1.03)
            p=at+tangent*w*rng.uniform(-.58,.58)-normal*link*rng.uniform(-.5,2.1)
            p.z=-scale/2
            size=(scale,scale*.84,scale*rng.uniform(1,2))
            drift=Vector((scale*rng.random(),scale*rng.random()))
            q.spike('Rime',p,size,mix(rgb('blue'),rgb('white'),rng.uniform(.2,.96)),
                    drift,rng.randrange(seed),n=tube//2)
        step+=w
    # Unbroken blue behind the cracks, set far enough back that light
    # can travel between the towers. Let the upper snowline undulate.
    for layer in (0,1):
        rows=[]
        for t in samples(0,1,tube//3):
            line=[]
            for k,(p,h) in enumerate(measures):
                pos=p+normal*depth*(.33 if layer==0 else .33+.76*t)
                pos.z=(.72*h+link*cos(k))*(t if layer==0 else 1+.32*sin(pi*t*.67))-(1-t)*link*(layer==0)
                line.append(pos)
            rows.append(line)
        q.patch('Blue' if not layer else 'Firn',rows)
    install(q,'Face-'+str(index),root)


def tongue(index,spec):
    side,a,b,span,high=spec
    q=Ice()
    root=Vector((0,(a+b)/2,water))
    rows=[]
    for s in samples(a,b,round((b-a)*tube/chunk)):
        row=[]
        for t in samples(0,1,rim//2):
            drift=.19*cos(s/chunk+4*t)+.11*sin(s*.82+t*3)+.028*cos(s*2-t*19)
            x=(edge*3+link*sin(s/chunk)+span*t)*side
            apron=ramp(a,a+chunk,s)*ramp(b,b-chunk,s)
            h=high*(ramp(0,.84,t)*(.77+drift)+.073*sin(t*12+s*.55))*apron
            h+=ramp(.54,0,t)*link*1.56*apron
            row.append(Vector((x,s,water+h))-root)
        rows.append(row)
    q.patch('Firn',rows,inverse=side<0)
    install(q,'Mantle-'+str(index),root)


def build():
    for k,face in enumerate(plan['fronts']):
        front(k,face)
    for k,spec in enumerate(plan['jacket']):
        tongue(k,spec)
