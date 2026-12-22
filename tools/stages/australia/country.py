"""The Ember Creek workshop. The length unit is one metre. Down course is +Y."""
from atelier import *
from math import atan2, sqrt, hypot, radians, floor

j=solid['joint']
half=solid['road']/2
edge=solid['shoulder']
apron=solid['flat']
rail=solid['rail']
rim=solid['divisions']
tube=solid['shaftSides']
start=solid['ground']
end=solid['reach']
ink,land,yard,plants=map(finish.get,['ink','strata','station','flora'])


def c(name,amount=1):
    return tuple(amount*x for x in ink[name])


def line(a,b,count):
    return [a+(b-a)*i/count for i in range(count+1)]


def install(form,key,at,angle=0,scale=(1,1,1)):
    return place(form.make(key),key,at,angle,scale)


class Kit(Form):
    def sweep(self,mat,path,paint=1,n=tube,cap=True,grain=None,smooth=True):
        """Transport a taper along a sequence of x, y, z, radius knots.
        Project the previous normal into the new ring to avoid abrupt twists.
        """
        points=[Vector(p[:3]) for p in path]
        rings=[]
        for k,p in enumerate(points):
            direction=(points[min(len(path)-1,k+1)]-points[max(k-1,0)]).normalized()
            if k==0:
                normal=direction.orthogonal().normalized()
            else:
                normal=(normal-direction*direction.dot(normal)).normalized()
            tangent=direction.cross(normal)
            assert tangent.length>1-j
            def point(i):
                radius=path[k][3]*(grain(k,i) if grain else 1)
                t=i*tau/n
                return p+(normal*cos(t)+tangent*sin(t))*radius
            rings.append([point(i) for i in range(n)])
        self.loft(rings,mat,paint,cap=cap,smooth=smooth)

    def ring(self,mat,centre,r,width,paint,steps=rim):
        self.arch(mat,centre,r,r-width,width,steps=steps,tint=paint)

    def rivet(self,p,r=j,paint=c('glint')):
        x,y,z=p
        self.bar('Metal',p,(x,y-r,z),r,paint,sides=tube//2,smooth=False)
