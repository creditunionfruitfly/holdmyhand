"""Survey coordinates. X right, Y metres from Paris, Z up. Roots stay on the survey."""
from atelier import *
from math import sqrt,exp,floor,radians,hypot,atan2,copysign

j=solid['joint']
half=solid['road']/2
rim=solid['divisions']
tube=solid['shaftSides']
edge=solid['edge']
water=solid['water']
drop=solid['drop']
start=solid['ground']
end=solid['reach']
ink,apron=map(finish.get,['ink','apron'])
enter,entry,deep,climb,mouth,release,impact,exit_at=finish['sections']
link=read('tether')['link_m']


def rgb(key,f=1):
    return tuple(f*x for x in ink[key])


def mix(a,b,t):
    return tuple(x+(y-x)*t for x,y in zip(a,b,strict=True))


def ramp(a,b,v):
    u=min(1,max(0,(v-a)/(b-a)))
    return u*u*(3-2*u)


def floor_at(s):
    return drop*(ramp(entry,deep,s)-ramp(climb,mouth,s))


def station(s,x=0,h=0):
    return Vector((x,s,h+floor_at(s)))


def samples(a,b,n):
    return [a+(b-a)*i/n for i in range(n+1)]


def install(form,key,at,angle=0,scale=(1,1,1)):
    return place(form.make(key),key,at,angle,scale)


class Ice(Form):
    def patch(self,mat,rows,tint=1,inverse=False,smooth=True,holes=()):
        n=len(rows[0])
        assert all(len(v)==n for v in rows)
        faces=[]
        for y in range(len(rows)-1):
            for x in range(n-1):
                if (x,y) in holes:
                    continue
                k=y*n+x
                quad=(k,k+1,k+n+1,k+n)
                faces.append(quad[::-1] if inverse else quad)
        self.poly([v for row in rows for v in row],faces,mat,tint,smooth)

    def spike(self,mat,centre,size,tint=1,drift=(0,0),seed=0,n=tube,smooth=False):
        # Split arris and scalloped, slumping top. All rings share one
        # jagged footprint. The underside of each foot sits inside the bed.
        rng=random.Random(seed)
        dx,dy,dz=size
        irregular=[rng.uniform(.73,1) for _ in range(n)]
        crown=[rng.uniform(.85,1) for _ in range(n)]
        vertices=[]
        for u,r in ((0,.88),(.18,1),(.75,.91),(.96,.79),(1,.66)):
            ring=[]
            for i in range(n):
                a=tau*i/n
                k=r*irregular[i]
                x=dx*k*cos(a)+drift[0]*u
                y=dy*k*sin(a)+drift[1]*u
                ring.append(Vector(centre)+Vector((x,y,dz*u*crown[i])))
            vertices.append(ring)
        self.loft(vertices,mat,tint,smooth=smooth)

    def taper(self,mat,path,tint=1,n=tube,cap=True):
        knots=[Vector(v[:3]) for v in path]
        rings=[]
        for k,p in enumerate(knots):
            axis=(knots[min(k+1,len(path)-1)]-knots[max(0,k-1)]).normalized()
            v=axis.orthogonal().normalized() if not k else (v-axis*axis.dot(v)).normalized()
            w=axis.cross(v)
            r=path[k][3]
            b=r if len(path[k])==4 else path[k][4]
            rings.append([p+r*cos(tau*i/n)*v+b*sin(tau*i/n)*w for i in range(n)])
        self.loft(rings,mat,tint,cap=cap,smooth=True)
