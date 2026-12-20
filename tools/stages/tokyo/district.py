"""Shared Blender forms in metres. The viewer runs north along +Y."""
from atelier import *
from contextlib import contextmanager
from math import sqrt,atan2

ink = finish['ink']
rail = finish['rail']
fish = finish['fish']
step = solid['storey']
joint = solid['joint']
front,walk = solid['front'],solid['walk']
start,viaduct,cross,ring,end = finish['sections']
gutter = solid['curb']
spark = ['petal','blue','aqua','melon','lilac','jade','gold','ruby']


def tint(name,strength=1):
    return tuple(strength*v for v in ink[name])


def drop(form,key,where):
    return place(form.make(key),key,where)


class Kit(Form):
    def __init__(self):
        super().__init__()
        self.images={}

    @contextmanager
    def at(self,where,yaw=0,pitch=0,roll=0):
        save=self.transform
        self.transform=(save@Matrix.Translation(where)@Matrix.Rotation(yaw,4,'Z')
                        @Matrix.Rotation(pitch,4,'X')@Matrix.Rotation(roll,4,'Y'))
        try:
            yield
        finally:
            self.transform=save

    def quad(self,material,centre,w,h,t=1):
        x,y,z=centre
        self.poly([(x+a*w/2,y,z+b*h/2) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],
                  [[0,1,2,3]],material,t)

    def ad(self,index,position,w,h=None):
        self.images[len(self.sides)]=index
        self.quad('Screen',position,w,h or w)

    def make(self,name):
        key=super().make(name)
        if self.images:
            mesh=meshes[key]
            uv=mesh.uv_layers.active.data
            count=finish['recipe']['cells']
            # Pad the graphics behind the trim. Blender flips V into glTF.
            pad=1/finish['recipe']['letters']/2
            for f,id in self.images.items():
                i,j=id%count,id//count
                assert 0<=j<count
                for corner,(a,b) in zip(mesh.polygons[f].loop_indices,[(0,1),(1,1),(1,0),(0,0)],strict=True):
                    uv[corner].uv=((i+pad+a*(1-2*pad))/count,1-(j+pad+b*(1-2*pad))/count)
        return key

    def oval(self,material,centre,size,t=1,n=None,m=None):
        n=n or solid['shaftSides']
        m=m or n//2
        x,y,z=centre
        a,b,c=size
        rings=[]
        # Two short cap fans avoid the duplicated vertices of a UV sphere.
        for j in range(1,m):
            lat=(j/m-.5)*pi
            rings.append([(x+a*cos(lat)*cos(i*tau/n),y+b*cos(lat)*sin(i*tau/n),z+c*sin(lat)) for i in range(n)])
        self.loft(rings,material,t,cap=False,smooth=True)
        for sign,base in [(-1,rings[0][::-1]),(1,rings[-1])]:
            self.poly([*base,(x,y,z+sign*c)],[(i,(i+1)%n,n) for i in range(n)],material,t,True)

    def pipe(self,mat,points,r,t=1,n=None):
        for a,b in zip(points,points[1:]):
            self.bar(mat,a,b,r,t,sides=n)
