"""Rounded masonry, relief, lettering and fixtures shared by both banks."""
from atelier import *
from math import sqrt, atan2, hypot, radians

ink,trees,marine=map(finish.get,['ink','flora','boat'])
rise,deck,lip=solid['storey'],solid['towerDeck'],solid['kerb']
j=solid['joint']
rail=solid['rise']
half=solid['promenade']/2
floor=solid['ground']
seam,terrace,light,final,last=finish['sections']
schemes=[('mint','peacock','mango','shell'),('blush','punch','lagoon','seafoam'),
         ('shell','surf','lemon','sky'),('sunset','coral','mint','snow')]
def c(name,s=1):
    return tuple(x*s for x in ink[name])

def drop(form,key,position,turn=0):
    return place(form.make(key),key,position,turn)

def line(a,b,n):
    return [a+(b-a)*i/n for i in range(n+1)]

from typecase import letters

class Deco(Form):
    def slab(self,material,corner,span,radius,t=1,n=None):
        """Glazed, stepped or stucco ledges viewed from below."""
        x,y,z=corner
        w,d,h=span
        radius=min(w/2-j,d/2-j,radius)
        assert radius>0
        rim=[]
        for i,(a,b) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
            for u in line(i*pi/2,(i+1)*pi/2,n or solid['shaftSides']//2):
                rim.append((x+a*(w/2-radius)+radius*cos(u),y+b*(d/2-radius)+radius*sin(u)))
        self.loft([[(p,q,z+s*h/2) for p,q in rim] for s in (-1,1)],material,t)

    def sign(self,text,at,h,tone,vertical=False,material='Lamp'):
        """Front points toward -Y in local coordinates."""
        x,y,z=at
        u=h/6
        for i,name in enumerate(text):
            if name==' ': continue
            m=i-(len(text)-1)/2
            start=x-2*u+(0 if vertical else 6*u*m)
            sill=z-3*u-(8*u*m if vertical else 0)
            for path in letters[name].split():
                pts=[(start+int(a)*u,y,sill+int(b)*u) for a,b in zip(path[::2],path[1::2])]
                self.pipe(material,pts,u*.42,c(tone),n=5)

    def dial(self,x,y,z,r,rim,glass='denim',spokes=False):
        self.bar('Glass',(x,y,z),(x,y-3*j,z),r,c(glass),sides=solid['shaftSides']*2)
        self.arch('Enamel',(x,y-3*j,z),r*1.14,r*.95,8*j,steps=24,tint=c(rim))
        self.arch('Metal',(x,y-7*j,z),r*.96,r*.9,2*j,steps=24,tint=c('trim'))
        if spokes:
            for u in line(0,pi,6)[:-1]:
                self.bar('Enamel',(x-r*cos(u),y-6*j,z-r*sin(u)),
                         (x+r*cos(u),y-6*j,z+r*sin(u)),j,c(rim),sides=4)

    def rail(self,length,h,paint):
        # Return hand rail, intermediate stanchions and tension wires.
        n=max(1,round(length/rise*2))
        for x in line(-length/2,length/2,n):
            self.bar('Enamel',(x,0,0),(x,0,h),3*j,c(paint),sides=6)
        for z in (h/3,h*2/3,h):
            self.bar('Metal' if z==h else 'Enamel',(-length/2,0,z),(length/2,0,z),
                     3*j if z==h else j,c('trim' if z==h else paint),sides=6)
