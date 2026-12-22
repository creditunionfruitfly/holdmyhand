"""The pier is drawn in metres, +Y upstream and +Z up. The runner faces +Y at entry."""
from atelier import *
from math import asin, atan2, hypot, sqrt, radians, floor

j=solid['joint']
half=solid['road']/2
rim=solid['divisions']
tube=solid['shaftSides']
rail=solid['rail']
edge=solid['edge']
water=solid['water']
drop=solid['landing']
start=solid['ground']
end=solid['reach']
ink,pier,bridge,lion=map(finish.get,['ink','pier','bridge','lion'])
enter,stairs,dock,straight,impact,exit=finish['sections']
angle=radians(solid['bend'])
radius=(straight-dock)/angle


def c(key,f=1):
    return tuple(f*x for x in ink[key])


def samples(a,b,n):
    return [a+(b-a)*i/n for i in range(n+1)]


def heading(s):
    return min(max(s-dock,0),straight-dock)/radius


def floor_at(s):
    u=min(1,max(0,(s-stairs)/(dock-stairs)))
    return drop*u*u*(3-2*u)


def station(s,u=0,h=0):
    if s<=dock:
        return Vector((u,s,floor_at(s)+h))
    a=heading(s)
    extra=max(0,s-straight)
    return Vector(((radius+u)*cos(a)-radius-extra*sin(a),
                   dock+(radius+u)*sin(a)+extra*cos(a),drop+h))


def launch(key,name,s,u=0,h=0,turn=0,scale=(1,1,1)):
    return place(key,name,station(s,u,h),heading(s)+turn,scale)


def install(form,key,at,angle=0,scale=(1,1,1)):
    return place(form.make(key),key,at,angle,scale)


class Kit(Form):
    def lathe(self,mat,centre,knots,tint=1,n=tube,cap=True):
        x,y,z=centre
        self.loft([[(x+r*cos(tau*i/n),y+r*sin(tau*i/n),z+h) for i in range(n)]
                   for h,r in knots],mat,tint,cap=cap,smooth=True)

    def taper(self,mat,path,tint=1,n=tube,cap=True):
        """Transport each ring. Radius and optional flattening follow the section."""
        p=[Vector(v[:3]) for v in path]
        rings=[]
        for k,pt in enumerate(p):
            axis=(p[min(k+1,len(p)-1)]-p[max(0,k-1)]).normalized()
            v=axis.orthogonal().normalized() if not k else (v-axis*axis.dot(v)).normalized()
            w=axis.cross(v)
            assert w.length>1-j
            a=path[k][3]
            b=a if len(path[k])==4 else path[k][4]
            rings.append([pt+a*cos(tau*i/n)*v+b*sin(tau*i/n)*w for i in range(n)])
        self.loft(rings,mat,tint,cap=cap,smooth=True)

    def beam(self,mat,a,b,width,depth,tint=1,bevel=0):
        a,b=Vector(a),Vector(b)
        keep=self.transform
        self.transform=keep@Matrix.Translation((a+b)/2)@(b-a).to_track_quat('Z','Y').to_matrix().to_4x4()
        self.box(mat,(0,0,0),(width,depth,(b-a).length),bevel,tint)
        self.transform=keep

    def bunting(self,mat,path,height,tint):
        self.poly([Vector(p)+Vector((0,0,d)) for p in path for d in (-height,0)],
                  [(k,k+2,k+3,k+1) for k in range(0,2*len(path)-2,2)],mat,tint)

    def spline(self,mat,path,r,tint,n=tube,steps=tube):
        # Bezier tube for conduits, ropes and curved handles.
        a,b,c,d=map(Vector,path)
        self.taper(mat,[(*(a*(1-u)**3+3*b*u*(1-u)**2+3*c*u*u*(1-u)+d*u**3),r)
                        for u in samples(0,1,steps)],tint,n)
