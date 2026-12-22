"""Two snow runs. Keep the solid core inside the measured contact rectangle."""
from ice import *

fall=finish['fall']
a=traps['fanSpan']/2
b=traps['fanDepth']/2
high=fall['height']
radius=fall['fan']/2
width=fall['width']


def boil(q,centre,sizes,rng,tag='Spume',n=tube):
    # Wind and entrained ice tear the surface of the lobes.
    rings=[]
    x,y,z=centre
    w,d,h=sizes
    phase=rng.uniform(-pi,pi)
    for u in samples(-pi/2,pi/2,n//2)[1:-1]:
        ring=[]
        for t in samples(0,tau,n)[:-1]:
            k=1+.068*cos(t*4+u*3+phase)+.055*sin(t*3-2*u)+rng.uniform(-.029,.029)
            ring.append((x+w*k*cos(u)*cos(t),y+d*k*cos(u)*sin(t),z+h*sin(u)*k))
        rings.append(ring)
    q.loft(rings,tag,rgb('white'),smooth=True)


def fan(k,anchor,direction):
    q=Ice()
    rng=random.Random(seed+k)
    curves=[]
    for x in samples(0,width,rim):
        t=x/width
        row=[]
        for y in samples(-1,1,tube):
            shape=1+.14*sin(x*3+y)+.11*sin(x*7+5*y)
            low=(1-t)*.49+t
            z=high*(ramp(0,1,t)*1.4+low)*shape*(1-y*y)-kerb
            if x<=a:
                z=-kerb
            row.append((x,(b+3*t)*y,z))
        curves.append(row)
    q.patch('Firn',curves,inverse=True)
    for _ in range(rim):
        x=rng.uniform(a,fall['width'])
        y=rng.uniform(-1,1)
        r=min(rng.uniform(kerb,radius)*(.48+x/width),x-a/2)
        z=(x/width-.25)*high
        q.spike('Rime',(x,y*(b+x/width),z-r),(r,r,r*2),rgb('mint'),seed=rng.randrange(seed),n=tube//2)
    install(q,'Bank-'+str(k),anchor,direction)


def descent(i,s,x):
    rng=random.Random(seed+i)
    direction=pi if x<0 else 0
    anchor=station(s)
    q=Ice()
    q.spike('Rime',(0,0,-kerb),(a,b,high+kerb),rgb('mint'),seed=i,n=rim//2)
    for k in range(tube):
        t=tau*k/tube
        p=(cos(t)*a*.64,sin(t)*b*.62,-kerb)
        q.spike('Firn',p,(a/3,b/3,rng.uniform(kerb*3,high*.78)),seed=k,n=tube//2)
    install(q,'Gate-'+str(i),station(s,x),direction)
    fan(i,anchor,direction)
    for k in range(fall['plumes']):
        cloud=Ice()
        grit=Ice()
        size=radius*(1+.76*k/fall['plumes'])
        boil(cloud,(0,0,.27*size),(size,size,size*1.2),rng,n=rim//2)
        for lobe in range(tube):
            t=tau*lobe/tube
            r=rng.uniform(.32,.73)*size
            p=(cos(t)*size*.74,sin(t)*size*.81,rng.uniform(0,size))
            boil(cloud,p,(r,r,r*1.26),rng,n=tube+tube//2)
        for _ in range(fall['spray']):
            r=rng.uniform(j,kerb/2)
            p=tuple(size*rng.uniform(-1,1) for _ in range(3))
            grit.oval('Plume',p,(r*.72,r,r*1.31),rgb('white'),n=tube-2)
        label=str(i)+'-'+str(k)
        install(cloud,'Puff-'+label,anchor,direction)
        install(grit,'Snow-'+label,anchor,direction)
    for k in range(fall['rollers']):
        q=Ice()
        r=radius*rng.uniform(.19,.62)
        q.spike('Rime',(0,0,-r*.67),(r,r*.75,r*1.34),seed=k)
        install(q,'Tumble-'+str(i)+'-'+str(k),anchor,direction)


def build():
    for i,(key,s,x) in enumerate(course):
        if key=='powder':
            descent(i,s,x)
