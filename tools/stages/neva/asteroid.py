"""One body with a broken crust and a tapering wake, over unoccupied water."""
from workshop import *
from math import exp

rock=finish['strike']
r=rock['radius']
position=Vector((rock['x'],rock['y'],water+r))
trail=Vector(rock['drift']).normalized()
n=rock['shell']


def unit(a,h):
    p=sqrt(max(0,1-h*h))
    return Vector((p*cos(a),p*sin(a),h))


def fracture():
    # Weighted cells cut grooves in a single continuous shell. Depress
    # their centres and raise the lips. Every shared edge is identical.
    rng=random.Random(seed+n)
    cells=[(unit(rng.uniform(0,tau),rng.uniform(-1,1)),rng.uniform(.07,.32),rng.uniform(.35,.94))
           for _ in range(rock['craters'])]
    def point(i,k):
        a=tau*(i%n+.21*sin(k*3))/n
        t=(k/n*2-.5)*pi
        v=unit(a,sin(t))
        x,y,z=v
        relief=.061*cos(6*x+z)*sin(4*y-z)+.041*cos(21*y-x+11*z)+.017*sin(45*z+x-22*y)
        ranked=sorted(((v-p).length-rad*.31,(v-p).length/rad,tint) for p,rad,tint in cells)
        (da,d,s),(db,*_)=ranked[:2]
        crack=exp(-((db-da)*11)**2)
        cavity=.089*exp(-(d*1.48)**2)
        lip=.077*exp(-((d-1)*5)**2)
        radius=r*(1+relief+lip-cavity-.074*crack)
        return Vector((x,y*.921,z*1.101))*radius,crack,s,relief+lip-cavity
    q=Kit()
    # Weld the triangles across every hot seam and interpolate the crust
    # colour at the vertices. No sawtooth boundary on a turning silhouette.
    rings=[]
    samples=[]
    for k in range(n//2+1):
        count=1 if k in (0,n//2) else n
        row=[]
        for i in range(count):
            row.append(len(samples))
            samples.append(point(i,k))
        rings.append(row if count==n else row*n)
    faces=[]
    for k,(lo,hi) in enumerate(zip(rings,rings[1:])):
        for i in range(n):
            if k>0:
                faces.append((lo[i-1],lo[i],hi[i]))
            if k<n//2-1:
                faces.append((lo[i-1],hi[i],hi[i-1]))
    def glaze(i):
        _,crack,tint,d=samples[i]
        fire=crack**3
        dust=max(.019,.049+d*.29)*tint
        return (dust+fire,dust*.65+fire**2*.74,dust*.63+fire**3*.49)
    q.poly([v[0] for v in samples],faces,'Core',glaze,True)
    install(q,'Asteroid-0',position)


def fire():
    q=Kit()
    rng=random.Random(seed+rock['wakes'])
    a=trail.orthogonal().normalized()
    b=trail.cross(a).normalized()
    for i in range(rock['wakes']):
        t=i*tau/rock['wakes']
        reach=rock['trail']*(1 if i==0 else rng.uniform(.24,.84))
        size=r*(.58 if i==0 else rng.uniform(.021,.147))
        shell=r*(0 if i==0 else rng.uniform(.34,.86))
        path=[]
        for f in samples(0,1,tube):
            h=t+f*.74+.12*sin(13*f)
            v=a*cos(h)+b*sin(h)
            out=shell*(1-.7*f+1.9*f*f)
            p=reach*f*trail+v*out
            path.append((*p,max(j,size*(1-.996*f)*(1+.16*cos(17*f+i)))))
        q.taper('Tail' if i%3 else 'Core',path,c('cream' if i%4 else 'coral',rng.uniform(.47,.96)),
                n=8)
    # Glow fans start on the back-facing shoulder of the rock.
    for i in range(12):
        t=tau*i/12
        v=cos(t)*a+sin(t)*b
        w=trail.cross(v)
        path=[]
        for f in samples(0,1,tube):
            p=trail*(r*.35+f*rock['trail']*(.46+.34*sin(i*19.5)))+v*r*(.969-.58*f+.051*sin(f*17+t))
            u=w*(.027+.31*(1-f))
            path.extend((p-u,p+u))
        q.poly(path,[(k,k+1,k+3,k+2) for k in range(0,len(path)-2,2)],
               'Tail',c('gold',.92))
    install(q,'Tail-0',position)


def build():
    fracture()
    fire()
