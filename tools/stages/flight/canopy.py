"""Ram-air cells, rigging, suspended boxes, flare lines and high silk."""
from math import cos, sin, pi, tau, radians
from mathutils import Vector
from craft import Workshop, course, place, formation, traps, ink, shade, k, s, j, e, pin, toe

load=formation["load"]
gate=formation["marker"]
warm=[ink[x] for x in ("scarlet","scarlet","snow","rose","copper","marigold")]
cool=[ink[x] for x in ("ocean","mint","snow","cyan","ocean","snow")]
charcoal=ink["carbon"]


def wing(b,hero):
    n=load["cells"]
    w,c=load["width"]/2,load["chord"]
    h,drop=load["height"],load["bow"]
    thickness=load["foil"]
    ures=k["brace"] if hero else k["brace"]//2
    vres=k["shaftSides"] if hero else k["brace"]
    colours=warm if hero else cool
    def sample(x,t,side,cell):
        u=x*2-1
        puff=sin(pi*cell)
        wingtip=1-u*u/2
        chord=(t-.5)*c*wingtip
        roll=sin(pi*t)
        rise=thickness*(1-t)*(1+roll+puff)/2
        skin=rise+j if side else -rise/2
        return Vector((w*u,chord+u*u*load["sweep"],
                       h-u*u*drop+skin+.5*thickness*(roll-t)))
    def point(i,a,t,side):
        return sample((i+a)/n,t,side,a)
    for i in range(n):
        col=colours[min(i,n-1-i)%len(colours)]
        for side in (0,1):
            # The bottom and upper skins meet along the trailing edge.
            b.grid("Sail",lambda a,t:point(i,a,t,side),ures,vres,
                   col if side else shade(col,load["chute"]),reverse=not side)
        # Recessed intake, routed seam along the upper corrugation,
        # and a thin rib on each open nose.
        def liner(a,v):
            return point(i,a,1/vres,0).lerp(point(i,a,1/vres,1),v)
        b.grid("Sail",liner,ures,1,shade(col,1/k["brace"]))
        def rib(t,v):
            return point(i,0,t,0).lerp(point(i,0,t,1),v)
        b.grid("Sail",rib,vres-1,1,shade(col,load["chute"]),smooth=False)
        if hero:
            for side in (0,1):
                b.pipe("Wire",[point(i,a/ures,0,side) for a in range(ures+1)],pin,ink["snow"],k["brace"])
            b.pipe("Webbing",[point(i,0,t/vres,0) for t in range(vres+1)],pin,ink["snow"],k["brace"])
    b.grid("Sail",lambda t,v:point(n-1,1,t,0).lerp(point(n-1,1,t,1),v),vres-1,1,colours[0])
    # Each fan lands at a covered ring on the two shoulder straps.
    for side in (-1,1):
        x=load["case"][0]/2-load["stay"]
        for fore in (-1,1):
            y=fore*load["case"][1]/2
            hook=Vector((side*x,y,load["case"][2]/2))
            saddle=hook+Vector((0,-y/2,load["saddle"]))
            if hero:
                b.oval("Alloy",saddle,(s,e,s))
                b.bar("Webbing",hook,saddle,e,ink["ocean"])
            for r in range(0,n//2+1,1 if hero else 2):
                q=(r/n if side<0 else 1-r/n)
                t=(1+fore/2)/2
                to=sample(q,t,0,0)
                b.cable(saddle if hero else hook,to,pin if hero else j,ink["grey"])
                if hero:
                    b.cable(to,to.lerp(saddle,e),pin*2,ink["marigold"])


def case(b):
    w,d,h=load["case"]
    b.box("Fairing",(0,0,0),(w,d,h),s,ink["copper"])
    for side in (-1,1):
        x=side*(w/2-load["stay"])
        b.box("Webbing",(x,0,0),(toe,d+e,h+e),e,charcoal)
        for i in (-1,1):
            y=i*(d/2+e)
            b.box("Webbing",(x,y,0),(e,j,h),j,ink["marigold"])
            for u in (-1,1):
                corner=(side*(w/2-e),i*(d/2-e),u*(h/2-e))
                b.box("Shield",corner,(toe*2,toe*2,toe*2),e)
                b.rivet((corner[0],corner[1]-toe+j,corner[2]))
                b.grip((x,y,u*h/4),(toe+e,e,s),ink["copper"])
        for i in range(1,load["mesh"]):
            z=h*(i/load["mesh"]-.5)
            b.box("Shield",(side*w/2,0,z),(e,d-toe,s),j)
        b.box("Shield",(0,0,side*(h/2-s)),(w+j,d+j,toe),j)
    y=-d/2
    b.box("Alloy",(0,y-e,0),(w/2,s,h-toe*3),e)
    b.box("Webbing",(0,y-s,0),(w/2-e,j,h-toe*3-e),j,ink["ocean"])
    for u in (-1,1):
        b.tape([(-w/4,y-s-j,u*h/4),(w/4,y-s-j,-u*h/4)],toe,ink["lemon"])
    b.box("Signal",(0,y-s-e,-h/4),(w/4,j/2,e),j/2)


def shuttle(primary):
    b=Workshop()
    if primary:
        case(b)
    else:
        b.box("Webbing",(0,0,0),load["case"],toe,ink["ocean"])
        w,d,h=load["case"]
        for i in (-1,1):
            b.box("Webbing",(w*i/4,0,0),(toe,d+e,h+e),e,ink["snow"])
    wing(b,primary)
    return b.make("Lifeline" if primary else "Shuttle")


def band(high):
    b=Workshop()
    n=gate["stripes"]
    w=gate["span"]
    flex=gate["warp"]
    reach=gate["highDepth"] if high else gate["lowDepth"]
    ledge=traps["underside"] if high else k["low"]
    sign=1 if high else -1
    def position(a,t):
        sway=tau*(gate["waves"]*a-t/4)
        return Vector(((a-.5)*w,flex*sin(sway),sign*(t*reach+flex*(1+cos(sway))/2)))
    def swatch(i):
        if i in (n//2-1,n//2):
            return ink["marigold"]
        return ink["scarlet"] if i%2 else ink["snow"]
    for i in range(n):
        b.grid("Sail",lambda a,t:position((i+a)/n,t),k["brace"],k["rails"],swatch(i),reverse=not high)
        if not high:
            for end in (0,1):
                hem=Vector((0,0,2*j))
                b.cable(position(i/n,end)-hem,position((i+1)/n,end)-hem,j*2,charcoal)
        at=position(i/n,1)
        if i%2==0:
            b.tape([at,at+Vector((0,j,sign*gate["pennant"]))],s,ink["marigold"])
    for side in (-1,1):
        x=side*w/2
        d=gate["diameter"]
        r=d/2
        anchor=Vector((x,0,sign*reach/2))
        b.oval("Shield",anchor,(r,d,r),1,k["profile"])
        b.bar("Fairing",anchor+(Vector((0,-d+e,0))),anchor+Vector((0,d-e,0)),r,ink["copper"])
        b.oval("Fairing",anchor-Vector((0,d-e,0)),(r,r,r),ink["copper"])
        b.rivet((x,-d-r+e,anchor.z),s,r/2,"Pearl")
        b.box("Sail",(x,0,sign*(d+reach/2)),(s,d,d+e),s,ink["scarlet"])
        for i in range(gate["knots"]):
            t=i/(gate["knots"]-1)
            b.cable(anchor,position(.5+side*(.5-1/n),t),e/2,charcoal)
    return b.make("Diving silk" if high else "Tow line"),ledge


def build():
    box=shuttle(True)
    side=shuttle(False)
    strips={"tow":band(False),"silk":band(True)}
    for i,(kind,m,x) in enumerate(course):
        if kind=="drop":
            place(box,"Lift-"+str(i),(x,m,load["level"]))
        if kind in strips:
            key,z=strips[kind]
            place(key,"Lift-"+str(i),(0,m,z))
    for i,(x,m,h,deg,size) in enumerate(formation["outbound"]["chutes"]+formation["encore"]["chutes"]):
        ob=place(side,"Shuttle-"+str(i),(x,m,h),scale=(size,)*3)
        ob.rotation_euler[1]=radians(deg)
