"""Moving hangar fittings. Author at each swept cross section before animation."""
from math import tau, radians, pi
from craft import Workshop, ring, read, place, k, s, j, e, toe, pin, ink, formation, course, traps

art=read("orrery")["devices"]
span=formation["marker"]["span"]
r=art["hatch"]
hub=art["core"]
f=art["joint"]
cap=art["latch"]
port=art["throat"]
arm=ink["copper"]
dark=ink["carbon"]
white=ink["snow"]
gold=ink["marigold"]


def capsule():
    b=Workshop()
    w,d,h=art["crate"]
    b.box("Fairing",(0,0,0),(w,d,h),toe)
    for i in (-1,1):
        b.box("Shield",(0,0,i*h/3),(w+s,d+s,f*2),s)
        b.box("Foil",(0,0,i*h/3),(w+s+j,d+s+j,f),e)
        b.box("Fairing",(0,0,i*h/2),(w-toe,d-toe,f),s,arm)
        for n in (-1,1):
            x=(w/2-toe)*i
            y=n*(d/2-s)
            b.bar("Alloy",(x,y,-h/2),(x,y,h/2),s)
            b.bar("Shield",(x,y,-h/3),(x,y,h/3),s+j)
            b.oval("Alloy",(x,y,h/2),(toe,toe,toe))
            b.box("Shield",(x,y,-h/2),(toe*2,toe*2,f),e)
            b.rivet((x,-d/2,n*h/3),s,s,"Signal")
    b.rim("Alloy",-d/2,hub,toe,f)
    b.rivet((0,-d/2,0),toe,hub-toe,"Shield")
    b.rivet((0,-d/2-toe,0),s,port,"Foil")
    b.rivet((0,-d/2-toe-s,0),s,port-s,"Visor")
    for i in range(art["hinges"]):
        t=tau*i/art["hinges"]
        b.rivet(ring(0,-d/2-f/2,0,hub-s,t),s,e)
        b.arch("Signal",(0,-d/2-toe-s,0),port,port-e,s,t,t+pi/art["hinges"],k["brace"])
    b.box("Shield",(0,0,h/2+toe),(w/2,d/2,cap),s)
    return b.make("Field capsule")


def hatch():
    b=Workshop()
    b.bar("Shield",(0,-f,0),(0,f,0),r,sides=k["divisions"]//2)
    b.rim("Fairing",0,r,f,port*2)
    b.rim("Alloy",-port,r-s,s,f)
    b.rim("Foil",-f,r-f,toe,f)
    b.rim("Metal",-f,hub,f,f)
    b.rivet((0,-f,0),f,port,"Visor")
    n=art["hinges"]
    for i in range(n):
        t=tau*i/n
        with b.at(ring(0,-port,0,r-f,t),roll=-t):
            b.box("Shield",(0,0,0),(f*2,cap,f),e)
            b.rivet((0,-cap/2,0),e,s)
            b.box("Signal",(-f,-e,0),(f,toe,s),j)
        b.arch("Fairing",(0,-port-s,0),r-s,r-f,s,t+toe,t+tau/n-toe,k["rails"],arm)
    b.bar("Alloy",(0,0,0),(0,0,r+f),s)
    b.box("Fairing",(0,0,r+f),(port*2,port,f),e,gold)
    return b.make("Pressure hatch")


def beam(low):
    b=Workshop()
    sign=-1 if low else 1
    n=art["rods"]
    depth=traps["bandDepth"] if low else toe
    a=span/n
    y=-depth/2
    for i in range(n):
        x=-span/2+a*(i+.5)
        z=sign*(f*2+(i%2)*s)
        b.box("Shield",(x,0,z),(a,depth-e,f*2),e)
        for side in (-1,1):
            b.bar("Alloy",(x-a/2,0,z+side*f),(x+a/2,0,z+side*f),s)
            b.box("Fairing",(x,y,z+side*f/2),(a-port,e,f-s),j,arm if i%2 else white)
            b.box("Signal",(x,y-e,z+side*f/2),(a-port*2,j,e),j)
        for count in (-1,0,1):
            u=x+count*port
            b.tape([(u-toe,y-s,z-sign*s),(u,y-s,z+sign*s),(u+toe,y-s,z-sign*s)],e,gold)
    for i in range(n+1):
        x=-span/2+a*i
        z=sign*(f*2+e)
        b.rivet((x,-y, z),depth,port,"Fairing",gold)
        b.rivet((x,y,z),s,port-e,"Alloy")
        b.rivet((x,y-s,z),e,cap,"Shield")
        if i%2==0:
            b.rivet((x,y-s-e,z),j,s,"Signal")
        if i in (0,n):
            side=1 if i else -1
            target=(x+side*hub,0,z+sign*hub)
            b.bar("Alloy",(x,0,z),target,f)
            b.box("Shield",target,(port,depth,hub),s)
            if low:
                b.box("Foil",(target[0],0,target[2]-hub),(hub,hub,hub),e)
    return b.make("Manipulator" if low else "Raised spar")


def vent():
    b=Workshop()
    w,d,h=art["crate"]
    b.box("Shield",(0,0,0),(w,d,h),toe)
    b.box("Foil",(0,0,0),(w+e,d+e,h-toe),s)
    b.box("Shield",(0,-d/2,0),(w-toe,toe,h-f),s)
    for side in (-1,1):
        b.box("Fairing",(side*(w/2-s),0,0),(f,d+toe,h+f),s,arm)
        b.box("Alloy",(0,0,side*h/2),(w+toe,d,f),s)
        b.box("Signal",(0,-d/2,side*h/2),(w-hub,e,s),j)
    teeth=art["vents"]
    for i in range(teeth):
        z=(h-f*2)*((i+.5)/teeth-.5)
        with b.at((0,-d/2-s,z),pitch=radians(-art["slope"])):
            b.box("Fairing",(0,0,0),(w-2*f,toe*2,s),j,white)
            b.box("Alloy",(0,-toe,0),(w-2*f,e,e),j)
    return b.make("Relief valve")


def tears():
    b=Workshop()
    w,d,h=art["plate"]
    n=art["debris"]
    with b.at((0,0,0),yaw=radians(art["slope"])):
        b.box("Shield",(0,0,0),(w,d,h),e)
        b.quad("Cell",(0,-d/2-j,0),w,h)
        b.quad("Amber",(0,d/2+j,0),w,h)
        for side in (-1,1):
            b.box("Fairing",(0,0,h/2*side),(w+toe,d*2,toe),j,arm)
            b.box("Metal",(w/2*side,0,0),(s,d+toe,h),e)
            b.box("Signal",(0,-d,h/2*side),(w-hub,e,s),j)
        for i in range(n):
            x=w*((i+.5)/n-.5)
            with b.at((x,-d,h/4),roll=(i-n/2)*radians(art["slope"])):
                b.box("Foil",(0,0,-i*e),(w/n,d,w/n),e)
    return b.make("Torn blanket")


def scraps():
    b=Workshop()
    for i in range(art["debris"]):
        t=tau*i/art["debris"]
        p=ring(0,-f*(i%3),0,hub+f*(i%3),t)
        with b.at(p,roll=i*t/2):
            b.box("Foil" if i%2 else "Alloy",(0,0,0),(toe,e,cap),j)
    return b.make("Loose tabs")


def build():
    height=k["head"]
    pieces={"boom":(beam(True),k["low"]),"spar":(beam(False),traps["underside"]),
            "pod":(capsule(),height),"hatch":(hatch(),height),
            "panel":(tears(),height),"vent":(vent(),height)}
    panels=scraps()
    for i,(kind,m,x) in enumerate(course):
        if kind not in pieces:
            continue
        piece,z=pieces[kind]
        place(piece,"Lift-"+str(i),(x,m,z))
        if kind in ("vent","panel"):
            place(panels,"Flake-"+str(i),(x,m,z))
