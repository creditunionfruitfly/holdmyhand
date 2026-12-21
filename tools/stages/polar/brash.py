"""Brash and ice rafts in the calm water off both sides of the shelf."""
from ice import *
from glacier import serac,plan

floes=plan['drift']
free=plan['free']
module=plan['scallop']


def berg(k,x,s,a,b,h):
    q=Ice()
    rng=random.Random(seed+s)
    # Sink the shoulder under the waterline. Roll the crown differently
    # on the low pans and the still-upright broken fingers.
    heel=max(free*2,h*.46)
    serac(q,(0,0,-heel),(a,b,h+heel),rng,(a*.17,-b*.08),smooth=k%2==0)
    for u in samples(-1,1,tube):
        r=rng.uniform(free/2,free*2)
        y=b*u
        x0=a*sqrt(max(0,1-u*u))
        q.spike('Rime',(x0,y,-free*2),(r*2,r,free*2+r),rgb('mint'),seed=rng.randrange(seed),n=tube//2)
    install(q,'Berg-'+str(k),(x,s,water))


def scatter(k,at,count,a,b):
    q=Ice()
    rng=random.Random(seed+k)
    for i in range(count):
        # Break the edge of the larger rafts and line the shore in
        # narrow streams. Smaller pieces collect on the lee side.
        u=rng.uniform(-1,1)
        x=a*(rng.uniform(-.5,.5)+.4*cos(u*3))
        y=u*b
        size=rng.uniform(.53,1.98)*free
        height=rng.uniform(.8,2.15)*free
        q.spike('Glaze' if i%3 else 'Firn',(x,y,-free),(size,size*.76,height+free*.62),
                rgb('white'),(size*.45,0),i,n=tube//2)
    install(q,'Drift-'+str(k),at)


def drifts():
    # The skin of each drift grows up through the snow beyond the pole
    # line. Carry its irregular lip all the way below the water.
    i=0
    for low,high in [(start,entry),(mouth,end)]:
        a=low
        while a<high:
            b=min(a+chunk*2,high)
            q=Ice()
            anchor=station((a+b)/2)
            for side in (-1,1):
                rows=[]
                for s in samples(a,b,apron['rows']*2):
                    rise=.42+.16*sin(s*2+side)+.11*sin(s+side)+.06*cos(s*2.1)
                    length=(1+.49*sin(s/chunk*3+side)+.39*sin(s*.51-side))
                    width=link*length+module
                    if any(abs(s-p[1])<module for p in course if p[0] in ('slot','fracture')):
                        rise=0
                    row=[]
                    for t,h in plan['flow']:
                        x=half*side+side*(t+1)*(width/2)
                        z=rise*length-h*(apron['depth']+rise)-j
                        row.append(station(s,x,z)-anchor)
                    rows.append(row)
                q.patch('Firn',rows,lambda i:mix(rgb('white'),rgb('blue'),.7*abs(plan['flow'][i%len(plan['flow'])][0])**3),
                        inverse=side<0)
            install(q,'Flute-'+str(i),anchor)
            i+=1
            a=b


def build():
    for i,args in enumerate(floes):
        berg(i,*args)
    # Allocate brash evenly between the two mouths. The mounts are
    # independent of the gameplay colliders and can move in the swell.
    count=plan['pieces']
    groups=2*((entry-start+end-mouth)//chunk)
    for i,s in enumerate([*range(start,entry,chunk),*range(mouth,end-chunk+1,chunk)]):
        for side in (-1,1):
            k=2*i+int(side>0)
            p=(side*(half+link*4),s+chunk/2,water)
            scatter(k,p,count//groups+int(k<count%groups),link*4,chunk/2)
    drifts()
