"""One five-metre shop seen from the road. All units face local -Y."""
from district import *
from posters import letters

fit=finish['late']
clearance=fit['hatch']
depth=fit['inside']
ledge=fit['counter']
seat=fit['seat']
cup=fit['pan']
shelf=fit['shelf']
reach=fit['projection']
unit=fit['service']
radial=solid['shaftSides']
wall=bay/2-gutter
high=solid['awning']
ground=solid['ground']
post=2*joint
textgrid=finish['recipe']['letters']

# Hand-drawn additions to the original stencil grid for the shop fascias.
strokes=dict(letters,**{
    'ニ':'3393 29A9',
    'ュ':'458589 3999',
    'ロ':'222AAAA222',
    'ス':'239367492A 6799AA',
    'ッ':'3446 5567 A5987A5B',
    'メ':'92582B 3476A9',
    '花':'13B3 4144 8184 5519 374B 656A7BABB8 A577',
    'レ':'323A68A5',
    'コ':'23939929',
    'ド':'323B 356699 7182 91A2',
    'プ':'238476594A 8191A2A39281',
    'セ':'159487 42495A9A',
    'ル':'433829 626A89A7',
    '傘':'6114 61B4 3426 3455 8475 84A6 3728 3758 8778 87A8 19B9 636B'
})


def cover(value,gain=1):
    return tint(value,gain) if isinstance(value,str) else tuple(t*gain for t in value)


class Bay(Kit):
    def __init__(self,k):
        super().__init__()
        self.slot=k
        self.id,self.title,p,q,self.icon=fit['units'][k]
        self.key=tint(p)
        self.stripe=tint(q)
        self.cool=self.id in ('Play','Vinyl','Fizz','Shelter')
        self.lamp=tint('white' if self.cool else 'cream')
        self.frame=tint('steel',.7) if self.cool else tint('rust',.52)
        self.dark=tint('night')
        self.rng=random.Random(seed+k)

    def tag(self,word,point,em,colour,mat='Tube',vertical=False):
        # The same centreline pen as the printed posters. Two-sided
        # emissive strokes stay legible at an oblique approach.
        u=em/textgrid
        for i,ch in enumerate(word):
            advance=em*(i-(len(word)-1)/2)
            pos=Vector(point)+Vector((0,0,-advance) if vertical else (advance,0,0))
            for path in strokes[ch].split():
                assert len(path)%2==0,(ch,path)
                pts=[pos+Vector((int(a,16)-textgrid/2,0,textgrid/2-int(b,16)))*u
                     for a,b in zip(path[::2],path[1::2])]
                for a,b in zip(pts,pts[1:]):
                    d=(b-a).normalized()*(u/2)
                    t=Vector((-d.z,0,d.x))
                    self.poly([a-d-t,b+d-t,b+d+t,a-d+t],[(0,1,2,3)],mat,cover(colour))

    def revolve(self,point,profile,mat,colour,n=None,closed=True):
        # Radius and height per ring. Use negative
        # sections at the base and a return on top for hollow pieces.
        count=n or radial
        with self.at(point):
            rings=[[(cos(tau*i/count)*r,sin(tau*i/count)*r,z)
                    for i in range(count)] for r,z in profile]
            self.loft(rings,mat,cover(colour),cap=closed,smooth=True)

    def button(self,point,r,colour,mat='Ray',thickness=joint,n=None):
        p=Vector(point)
        self.bar(mat,p,p-Vector((0,thickness,0)),r,cover(colour),sides=n or radial)

    def led(self,point,w,pigment='cream',height=joint):
        self.quad('Ray',point,w,height,cover(pigment))

    def slats(self,y,z,w,h,n,colour,mat='Cabinet'):
        pitch=w/n
        for i in range(n):
            x=(i-(n-1)/2)*pitch
            self.box(mat,(x,y,z),(pitch-joint,post,h),
                     tint=cover(colour,self.rng.uniform(.65,1)))

    def lightbox(self,point,w,h,index):
        with self.at(point):
            self.box('Metal',(0,0,0),(w+2*post,2*post,h+2*post),joint,tint('steel'))
            self.ad(index,(0,-post-joint,0),w,h)
            self.led((0,-post-joint,h/2+joint),w,self.lamp)

    def soffit(self):
        # Splayed outer edge, service recess and separate back kitchen.
        half=bay/2-gutter/2
        self.box('Tile',(0,depth/2,(gutter+joint)/2),(half*2,depth,gutter+joint),tint=self.lamp)
        self.box('Cabinet',(0,depth/2,high),(half*2,depth,gutter),tint=self.frame)
        self.box('Cabinet',(0,depth,high/2),(half*2,gutter,high),tint=self.frame)
        for s in (-1,1):
            self.box('Tile',(s*wall,depth/2,high/2),(gutter,depth,high),tint=self.stripe)
            self.box('Metal',(s*wall,0,high/2),(gutter,gutter,high),joint,self.frame)
            self.led((s*wall,-gutter/2-joint,clearance/2+gutter),post,self.stripe,clearance)
            for j in range(2):
                self.box('Office',(s*bay/4,depth*(1+2*j)/4,high-gutter/2),
                         (bay/3,cup,post),tint=self.lamp)
        self.box('Cabinet',(0,0,(clearance+high)/2),(half*2,gutter,high-clearance),tint=self.frame)

    def canopy(self):
        if self.id in ('Play','Vinyl','Shelter','Fizz'):
            self.box('Metal',(0,-reach/2,high-gutter),(wall*2,reach,gutter*2),post,self.frame)
            for y in (cup,reach-cup):
                self.box('Office',(0,-y,high-2*gutter),(wall*2-gutter,post,post),tint=self.lamp)
            for s in (-1,1):
                self.box('Tube',(s*wall,-reach/2,high-gutter),(post,reach,post),tint=self.stripe)
            return
        # Roller, folding arms and a stitched, striped return. The cloth
        # ripples share both ends of every seam with the next section.
        w=bay-gutter*2
        for s in (-1,1):
            x=s*(wall-gutter)
            self.pipe('Metal',[(x,0,high),(x,0,clearance-shelf),(x,-reach,clearance+post),
                               (x,0,high)],post,self.frame,6)
        self.bar('Metal',(-w/2,-reach,clearance),(w/2,-reach,clearance),post,sides=8)
        n=fit['folds']
        for i in range(n):
            c=self.key if i%2 else self.stripe
            strip=[]
            for j in range(3):
                x=w*((i+j/2)/n-.5)
                strip.extend([(x,0,high+gutter),(x,-reach/2,(high+clearance)/2+gutter/2-j%2*post),
                              (x,-reach,clearance+post),(x,-reach,clearance-cup-j%2*post)])
            self.poly(strip,[(k,k+1,k+5,k+4) for k in (0,1,2,4,5,6)],'Fabric',c,True)
        self.box('Ray',(0,-reach/2,clearance),(wall,gutter,post),tint=self.lamp)

    def fascia(self):
        # Light cabinet with two rails and three bent-arm sign lamps.
        flat=self.id in ('Play','Vinyl','Shelter','Fizz')
        with self.at((0,-reach if flat else 0,high if flat else high+(step-high)/2+gutter)):
            self.cabinet()

    def cabinet(self):
        z=0
        w=bay-2*gutter
        h=step-high
        self.box('Metal',(0,-cup/2,z),(w,cup,h),post,self.frame)
        self.quad('Office',(0,-cup-joint,z),w-gutter,h-post,cover(self.key,.56))
        for s in (-1,1):
            self.led((0,-cup-post,z+s*(h/2-post)),w-post,self.stripe,post)
            self.lightbox((s*(w/2-h/2),-cup,z),h-gutter,h-gutter,self.icon)
        self.tag(self.title,(0,-cup-post,z),h-2*gutter,cover(self.lamp,.74))
        for j in (-1,0,1):
            p=(j*w/3,-shelf,z+h/2+post)
            self.pipe('Metal',[(p[0],0,p[2]),p],joint,self.dark,5)
            self.revolve(p,[(cup*.56,0),(post,cup)],'Metal',self.frame,8)
            self.revolve(p,[(cup*.51,-joint),(cup*.5,0)],'Ray',self.lamp,8)

    def complete(self):
        assert max(abs(x) for x,y,z in self.verts)<=bay/2
        assert min(y for x,y,z in self.verts)>-front+width/2
        assert min(z for x,y,z in self.verts)>=-joint
        return self.make('Unit-'+self.id)
