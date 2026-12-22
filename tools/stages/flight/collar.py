"""Five circular silhouettes from the inflation cell to the final pressure window."""
from math import cos, sin, pi, tau, radians
from mathutils import Vector
from craft import Workshop, k, ink, ring, shade, toe, e, j, s, read, place

shape=read("orrery")["collar"]
o=shape["open"]
h=o+shape["shell"]
w=shape["wall"]
d=shape["length"]/2
lip=shape["lip"]
warm=ink["copper"]
dark=ink["carbon"]
white=ink["snow"]
gold=ink["marigold"]
count=shape["count"]
pitch=tau/count
segments=k["divisions"]//count


def core():
    b=Workshop()
    # Recessed black lip, white inner sleeve and two separated rings
    # of radial cladding. Leave the expansion joints open.
    b.rim("Shield",0,h-s,h-o-e,2*d)
    b.rim("Fairing",0,o+e,e,2*d,ink["shell"])
    b.rim("Alloy",-d,o+w,w,lip)
    b.rim("Metal",d,o+w,w,lip)
    angle=shape["gap"]/h
    for n in range(count):
        start=n*pitch+angle/2
        end=(n+1)*pitch-angle/2
        col=white if n%3 else warm
        b.arch("Fairing",(0,0,0),h,h-toe,2*d,start,end,segments,col)
        b.arch("Fairing",(0,-d,0),h-s,o+w+s,w,start,end,segments,col)
        b.arch("Foil",(0,d,0),h,o+w+e,w,start,end,segments)
        for side in (-1,1):
            colour="Pilot" if n%3==0 else "Pearl"
            b.arch(colour,(0,side*(d+w/2),0),o+toe,o+s,e,start+angle,end-angle,segments)
        # Service boxes, screws and stripe in front of the insulation.
        mid=(start+end)/2
        with b.at(ring(0,-d-w/2,0,h-w,mid),roll=-mid):
            b.box("Shield",(0,0,0),(lip,w,pitch*h/2),e)
            b.box("Alloy",(0,-w/2,0),(lip-s,s,pitch*h/2-s),e,ink["grey"])
            for side in (-1,1):
                b.rivet((0,-w/2,side*pitch*h/5),s,e)
            b.box("Pilot" if n%3 else "Signal",(0,-w/2-e,0),(e,j*2,w))
            for side in (-1,1):
                b.box("Alloy",(-w,-e,side*pitch*h/3),(w*3/2,e*2,e),j)
        at=ring(0,0,0,o,start)
        b.bar("Alloy",at+Vector((0,-d,0)),at+Vector((0,d,0)),s,sides=k["rails"])
    return b.make("Pressure sleeve")


def lock():
    b=Workshop()
    front=-d-w
    b.rim("Shield",front,o+e,lip-e,toe)
    b.rim("Foil",front,o-lip+e,e,2*toe)
    b.rim("Metal",front+toe,o,lip,e)
    for i in range(shape["jaws"]):
        theta=tau*i/shape["jaws"]
        with b.at(ring(0,front-toe,0,o,theta),roll=-theta):
            b.box("Alloy",(0,0,0),(4*w,w,3*w),s)
            b.box("Shield",(-w,0,0),(4*w,w,2*w),s)
            b.box("Fairing",(-2*w,-toe,0),(lip*3,w,lip*2),e,gold)
            b.box("Signal",(-2*w,-w,0),(lip,e,lip),j)
            for side in (-1,1):
                z=side*w
                b.bar("Alloy",(-2*w,0,z),(w,0,z),s,sides=k["rails"])
                b.rivet((w,-w/2,z),s,s)
                b.rivet((-2*w,-w/2,z),s,e)
        # A toothed index visible between the more widely spaced latches.
        for k0 in range(1,segments):
            a=theta+tau*k0/(shape["jaws"]*segments)
            with b.at(ring(0,front,0,o-lip/2,a),roll=-a):
                b.box("Fairing",(0,-toe,0),(toe,s,e),j,white)
    return b.make("Iris bearing")


def crown():
    b=Workshop()
    outer=shape["outer"]
    offset=shape["offset"]
    b.rim("Foil",0,h+lip,lip,toe)
    for side in (-1,1):
        b.rim("Fairing",side*offset,outer,w,w,white)
        b.rim("Alloy",side*offset,outer-lip*2,toe,toe)
    for i in range(count):
        a=i*pitch
        def polar(x,r,y=0):
            return ring(0,y,0,r,a+x*pitch)
        def spoke(a,b0,t=s):
            b.bar("Alloy",a,b0,t,sides=k["rails"])
        spoke(polar(0,outer,-offset),polar(1,outer,offset))
        spoke(polar(1,outer,-offset),polar(0,outer,offset))
        spoke(polar(0,outer,-offset),polar(0,outer,offset),toe)
        for sign in (-1,1):
            if i%3!=1:
                spoke(polar(0,h),polar(0,outer,sign*offset),toe)
                spoke(polar(0,h),polar(.5,outer,sign*offset))
            if i%3==0:
                with b.at(polar(0,outer,sign*offset),roll=-a):
                    b.box("Fairing",(0,0,0),(w*3,w*3,w*4),toe,warm)
                    b.rivet((0,-w*3/2,0),s,lip,"Pearl")
                    b.box("Shield",(2*w,0,0),(w,w*2,w*2),e)
        if i%3==0:
            b.arch("Fairing",(0,0,0),outer-w*2,outer-w*4,offset,a,a+pitch/2,segments,warm)
    return b.make("Suspended orrery")


def petal():
    b=Workshop()
    n=shape["ribs"]
    start=shape["canvas"]
    outer=shape["span"]
    for i in range(n):
        colour=(ink["rose"],white,ink["scarlet"],gold)[i%4]
        def panel(u,v):
            t=tau*(i+u)/n
            bulge=sin(pi*u)*sin(pi*v)
            return ring(0,-v*outer-bulge*lip,0,start+outer*v+bulge*w,t)
        b.grid("Sail",panel,k["rails"],k["rails"],colour,reverse=True)
        b.pipe("Webbing",[panel(i/k["rails"],0) for i in range(k["rails"]+1)],e,white,k["brace"])
        b.cable(panel(0,0),panel(0,1),s/2,dark)
        for p in (0,1):
            b.cable(panel(0,1),ring(0,d,0,start+w,tau*(i+p)/n),e,dark)
    return b.make("Opening flower")


def build():
    centre=k["head"]
    parts=[(core(),"Collar"),(lock(),"Bearing"),(crown(),"Crown")]
    for i,(m,bank) in enumerate(zip(shape["centres"],shape["facing"],strict=True)):
        for mesh,title in parts:
            ob=place(mesh,title+"-"+str(i),(0,m,centre))
            ob.rotation_euler[1]=radians(bank)
    place(petal(),"Iris-0",(0,shape["opening"],centre))
