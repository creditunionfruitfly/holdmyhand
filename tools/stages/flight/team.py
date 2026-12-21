"""A closed-helmet five-way team and a bank of independently posed soloists."""
from math import sin,cos,pi,tau,radians
from mathutils import Vector
from craft import Workshop, ink, k, s, j, e, toe, pin, course, place, formation, shade

fit=formation["suit"]
white=ink["snow"]
dark=ink["carbon"]
strap=ink["ocean"]
A=fit["harness"]
R=fit["calf"]
W=fit["thigh"]
M=fit["cuff"]
O=Vector((0,0,0))


def offset(key,side=1):
    x,y,z=fit[key]
    return Vector((x*side,y,z))


def face(b,cloth,detail):
    rx,ry,rz=fit["helmet"]
    b.oval("Fairing",O,(rx,ry,rz),cloth,k["profile"] if detail else k["shaftSides"])
    b.oval("Shield",(0,-ry/2,0),fit["mask"])
    b.oval("Visor",(0,-ry/2-j,0),fit["mask"],1,k["profile"] if detail else k["shaftSides"])
    b.bar("Webbing",(0,0,-rz-s),(0,0,-rz/2),R,strap,end=W)
    if not detail:
        return
    for side in (-1,1):
        b.bar("Alloy",(rx*side/2,0,0),((rx+j)*side,0,0),A)
        b.bar("Shield",(rx*side,0,0),((rx+e)*side,0,0),M)
        b.rivet((side*W,-ry/2,-M),e,j*2,"Pilot")
        b.rivet((side*R,-ry+j,-R),e,e,"Shield")
        b.tape([(0,-ry+j,-R),(side*R,-ry+j,-R)],s,dark)
    b.box("Alloy",(0,0,rz),(s,A,e),j)
    b.box("Shield",(0,0,rz+e),(toe,e*2,A),j)
    b.rivet((e,-e,rz+e),j,e,"Visor")
    for i in (-1,0,1):
        b.box("Webbing",(i*e,-ry/2,-rz+e),(j,e,e),j,strap)


def torso(b,cloth,detail):
    c=offset("chest")
    w,d,h=fit["jacket"]
    b.limb("Sail",O,c,[(0,W),(1/4,W+A/2),(1/2,W+A),(1,W+A)],cloth)
    b.oval("Sail",c,fit["jacket"],cloth,k["profile"])
    b.oval("Webbing",O,(w*3/4,W,W),strap)
    b.box("Webbing",(0,0,c.z),fit["bag"],s,strap)
    b.box("Sail",(0,-W-e,c.z),(w,s,h),e,ink["marigold"])
    b.bar("Webbing",(0,0,-s),(0,0,s),w*3/4,strap)
    b.grip((0,-w*3/4,0),(toe,e,s),dark)
    for side in (-1,1):
        shoulder=offset("shoulder",side)
        zone=Vector((side*W,-W,0))
        b.oval("Webbing",offset("hip",side),(R,R,R),dark)
        high=shoulder+Vector((-side*s,-R,s))
        mid=Vector((side*R,-W-d,c.z))
        b.tape([high,mid,zone],A,strap)
        b.cable(high,mid,pin,white)
        if detail:
            b.grip(mid,(A+e,e,toe),cloth)
            b.tape([mid,Vector((0,-W-d-j,c.z))],s,dark)
            b.cable(high,zone,s/8,ink["marigold"])
            b.box("Shield",(side*W,0,c.z),(A,d,h),e)
    if detail:
        b.rivet((0,-W-d-e,c.z),e,e,"Pilot")
        for side in (-1,1):
            for i in range(3):
                z=W+e*i
                b.tape([(0,-W-d+s,z),(A*side,-W-d+s,z+e)],e/2,white)
            for t in (0,1):
                y=-W-d+e/2
                b.box("Webbing",(side*(R+A/2),y,c.z+A*t),(A/2,e,A),j,strap)
            b.oval("Webbing",(side*R,-W,W/2),(A,M,A),dark)
            b.rivet((side*R,-W-M,W/2),j,e,"Alloy")
        b.tape([(0,-W-s,W),(W,-W-s,W)],e,ink["lemon"])


def hand(b,side,colour):
    b.oval("Webbing",O,(M,M,fit["glove"]),colour)
    tip=fit["finger"]
    for finger in range(4):
        x=(finger-1.5)*tip*2
        start=Vector((x,0,M))
        end=Vector((x+side*j,-tip,fit["glove"]+M-j*abs(finger-1)))
        b.bar("Webbing",start,end,tip,colour,end=tip-j/2,sides=k["rails"])
        b.oval("Webbing",end,(tip-j/2,)*3,colour,k["rails"])
    b.bar("Webbing",O,(-side*A,-M,M),tip+j,colour,end=tip)


def sleeve(b,side,colour,detail):
    elbow=offset("elbow",side)
    wrist=elbow+offset("wrist",side)
    b.oval("Sail",O,(R+s/2,R+s/2,R+s/2),colour)
    b.limb("Sail",O,elbow,[(0,R),(1/2,R+j),(1,R-j)],colour)
    b.bar("Sail",O.lerp(elbow,.5),O.lerp(elbow,.75),R+e,white)
    b.oval("Webbing",elbow,(R,R,R),strap)
    b.limb("Sail",elbow,wrist,[(0,R),(1/2,R-j),(1,M)],colour)
    b.bar("Webbing",elbow.lerp(wrist,.75),wrist,A,strap)
    if detail:
        band=elbow.lerp(wrist,.75)
        b.bar("Sail",elbow.lerp(wrist,.62),band,R+pin,white)
        b.rivet(band-Vector((0,A,0)),e,e,"Metal")
        b.bar("Webbing",O.lerp(elbow,.20),O.lerp(elbow,.32),R+e,strap)
        b.oval("Shield",elbow+Vector((0,0,-M)),(A+pin,A+e,M))
        b.box("Fairing",band+Vector((0,-M,0)),(toe,e,M),j,ink["marigold"])
        with b.at(wrist,roll=side*radians(fit["spread"])):
            hand(b,side,dark)
    else:
        b.oval("Webbing",wrist,(M,M,toe),dark)


def leg(b,side,colour,detail):
    knee=offset("knee",side)
    ankle=knee+offset("ankle",side)
    b.limb("Webbing",O,knee,[(0,W),(1/2,W-j),(1,R)],strap)
    b.bar("Sail",O.lerp(knee,.25),O.lerp(knee,.5),W+j,colour)
    b.oval("Shield",knee,(R+e,W,R+e))
    b.limb("Webbing",knee,ankle,[(0,R),(1/2,R+e/2),(1,A)],strap)
    b.bar("Sail",knee.lerp(ankle,.5),knee.lerp(ankle,.75),R+s/2,colour)
    b.oval("Webbing",ankle,fit["boot"],dark)
    if detail:
        b.box("Shield",ankle+Vector((0,0,s)),(M*2,W*2,e),j)
        b.rivet(knee+Vector((0,-R,0)),M,W-s,"Shield")
        b.rivet(knee+Vector((0,-R-M,0)),pin,M,"Webbing",strap)
        b.bar("Webbing",O.lerp(knee,.25),O.lerp(knee,.29),W+j*2,white)
        b.bar("Webbing",knee.lerp(ankle,.22),knee.lerp(ankle,.36),R+e,white)
        b.bar("Sail",knee.lerp(ankle,.5),knee.lerp(ankle,.5)+Vector((0,0,e)),R+j,white)


def solo():
    cloth=ink["scarlet"]
    body=Workshop()
    torso(body,cloth,True)
    mask=Workshop()
    face(mask,ink["lemon"],True)
    parts=[("Lift",body.make("Rigger"),O),("Mask",mask.make("Gold helmet"),offset("head"))]
    for side,letter in ((-1,"L"),(1,"R")):
        for build,label,socket in ((leg,"Boot","hip"),(sleeve,"Glove","shoulder")):
            limb=Workshop()
            build(limb,side,cloth,True)
            parts.append((label+letter,limb.make(label+letter),offset(socket,side)))
    for i,(kind,metres,x) in enumerate(course):
        if kind!="flyer":
            continue
        for prefix,mesh,origin in parts:
            root=Vector((x,metres,fit["belt"]))+origin
            place(mesh,prefix+"-"+str(i),root)


def star():
    team=Workshop()
    radius=fit["wingspan"]/2
    count=fit["people"]
    for i in range(count):
        angle=tau*i/count
        suit=ink["mint" if i%2 else "cyan"]
        location=(-radius*sin(angle),0,radius*cos(angle))
        with team.at(location,roll=pi-angle):
            torso(team,suit,False)
            with team.at(offset("head")):
                face(team,white,False)
            for side in (-1,1):
                with team.at(offset("shoulder",side),roll=radians(-side*fit["roll"])):
                    sleeve(team,side,suit,False)
                with team.at(offset("hip",side),roll=radians(side*fit["spread"])):
                    leg(team,side,suit,False)
    mesh=team.make("Compass five")
    groups=formation["outbound"]["groups"]+formation["encore"]["groups"]
    for i,(x,m,h,scale) in enumerate(groups):
        place(mesh,"Compass-"+str(i),(x,m,h),scale=(scale,)*3)


def build():
    solo()
    star()
