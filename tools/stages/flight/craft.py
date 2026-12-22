"""Continuous metric panels and fittings for the flight pack."""
from math import cos, sin, pi, tau
from mathutils import Matrix, Vector
from atelier import Form, read, place, finish, solid, course, traps

ink=finish["ink"]
formation=read("formation")
k=solid
s=k["strap"]
e=k["seam"]
j=k["joint"]
pin=k["cord"]
toe=k["tip"]


def shade(colour,weight):
    return tuple(c*weight for c in colour)


def ring(x,y,z,r,t):
    return Vector((x+r*cos(t),y,z+r*sin(t)))


class Workshop(Form):
    def grid(self,mat,point,w,h,tint=1,smooth=True,reverse=False):
        verts=[point(x/w,y/h) for y in range(h+1) for x in range(w+1)]
        faces=[(p,p+1,p+w+2,p+w+1) for y in range(h) for p in range(y*(w+1),y*(w+1)+w)]
        if reverse:
            faces=[f[::-1] for f in faces]
        self.poly(verts,faces,mat,tint,smooth)

    def cable(self,a,b,r=pin,tint=1):
        self.bar("Wire",a,b,r,tint,sides=k["brace"])

    def rivet(self,p,w=j,r=e,mat="Metal",colour=1):
        x,y,z=p
        self.bar(mat,(x,y,z),(x,y-w,z),r,colour,sides=k["rails"])

    def rim(self,mat,y,r,w,d,col=1,n=None):
        self.arch(mat,(0,y,0),r,r-w,d,steps=n,tint=col)

    def grip(self,p,size,hue):
        w,d,h=size
        self.box("Metal",p,size,j)
        self.box("Webbing",(p[0],p[1]-d/2,p[2]),(w/2,d/2,h+e),j,hue)

    def limb(self,mat,a,b,profile,col,n=None):
        """A tapered sleeve between two local sockets. Keep one tangent frame."""
        direction=Vector(b)-Vector(a)
        basis=direction.to_track_quat("Z","Y").to_matrix()
        n=n or k["shaftSides"]
        def circle(t,r):
            p=Vector(a)+direction*t
            return [p+basis@Vector((r*cos(i*tau/n),r*sin(i*tau/n),0)) for i in range(n)]
        self.loft([circle(t,r) for t,r in profile],mat,col,smooth=True)

    def tape(self,points,w,colour,mat="Webbing"):
        # The narrow face of a web strap follows its centreline.
        verts=[]
        for a,b in zip(points,points[1:]):
            a,b=Vector(a),Vector(b)
            q=(b-a).normalized().cross(Vector((0,1,0)))
            q=q.normalized()*w/2
            verts.extend([a-q,a+q,b+q,b-q])
        self.poly(verts,[(i,i+1,i+2,i+3) for i in range(0,len(verts),4)],mat,colour)
