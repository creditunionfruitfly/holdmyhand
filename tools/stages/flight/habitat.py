"""Insulated barrel labs, inset cupolas, service loops and dish antennae."""
from math import tau,pi,radians
from mathutils import Vector
from craft import Workshop, ink, k, ring, place, e, s, j, toe, pin, read

spec=read("orrery")
lab=spec["lab"]
spine=spec["skeleton"]
count=lab["panels"]
r=lab["diameter"]/2
L=lab["size"]/2
step=2*L/lab["tiers"]
f=lab["flange"]
strut=lab["rib"]
angle=tau/count
h=lab["hatch"]
shell=ink["shell"]
dark=ink["carbon"]
warm=ink["copper"]


def cupola(b):
    # A layered shadow gap inside the flange. The windows are smaller
    # sections of one all-around visor behind the raised mullions.
    y=-L-f
    b.rim("Alloy",y,h+f*2,f*2,2*f)
    b.rim("Shield",y-f,h+f,f,2*f)
    b.rim("Foil",y-2*f,h+f,f/2,toe)
    b.rim("Fairing",y-f,h,f/2,f*2,shell)
    b.bar("Shield",(0,y,0),(0,y-f,0),h-f/2,sides=k["profile"])
    b.oval("Visor",(0,y-f,0),(h-f,f*2,h-f),1,k["divisions"]//2,k["profile"])
    b.rim("Metal",y-f*3,h/2,toe,toe)
    for t in range(lab["bolts"]):
        turn=tau*t/lab["bolts"]
        pt=ring(0,y-2*f,0,h+f/4,turn)
        b.rivet(pt,s,s)
        if t%2:
            continue
        root=ring(0,y-f*2,0,h-f/2,turn)
        end=ring(0,y-f*3,0,h/2,turn)
        b.bar("Alloy",root,end,strut)
        with b.at(pt,roll=-turn):
            b.box("Fairing",(f/2,0,0),(f,f/2,toe),e,warm)
            b.rivet((f/2,-f/4,0),e,e,"Pearl")
    b.rim("Alloy",y-2*f,h-f/2,toe,toe)
    for i in range(count):
        a=angle*i
        with b.at(ring(0,-L-s,0,(h+r)/2+f,a),roll=-a):
            b.box("Fairing",(0,0,0),(f*2,f,step/3),s,shell if i%3 else warm)
            b.box("Shield",(0,-f/2,0),(f,e,step/3-s),j)
            for j0 in range(lab["grille"]):
                z=(j0-(lab["grille"]-1)/2)*f/2
                b.box("Metal",(0,-f/2-e,z),(f,e,s))


def hull():
    b=Workshop()
    b.bar("Shield",(0,-L,0),(0,L,0),r-toe,sides=k["divisions"]//2)
    for i in range(lab["tiers"]+1):
        u=step*i-L
        b.rim("Alloy",u,r+toe,f,toe)
        if i in (0,lab["tiers"]):
            b.rim("Fairing",u,r+f,f,2*f)
            b.rim("Foil",u,r+f+s,s,toe)
        if i==lab["tiers"]:
            continue
        for j0 in range(count):
            a=angle*j0
            gap=s/r
            mat="Foil" if (j0+i)%lab["tiers"]==0 else "Fairing"
            b.arch(mat,(0,u+step/2,0),r,r-f,step-toe-e,a+gap,a+angle-gap,k["divisions"]//count)
            # Alternate the exposed spines and utility boxes.
            point=ring(0,u+step/2,0,r,a+angle/2)
            if (j0+2*i)%3==0:
                with b.at(point,roll=pi/2-a-angle/2):
                    b.box("Shield",(0,0,s),(step/3,step/2,f),e)
                    b.box("Fairing",(0,0,f),(step/3-toe,step/2-toe,f),e,shell)
                    for side in (-1,1):
                        b.box("Alloy",(side*(step/6-s),0,f),(e,step/2-toe,strut))
                    b.box("Pilot",(0,0,f*1.5),(step/4,toe,e),j)
    for i in range(0,count,2):
        a=angle*i
        start,end=ring(0,-L,0,r+f,a),ring(0,L,0,r+f,a)
        b.bar("Alloy",start,end,strut)
        # Split-face rails run beside the pressure feeds.
        for offset in (-1,1):
            start,end=[ring(0,z,0,r+f*2,a+offset*angle/4) for z in (-L,L)]
            b.bar("Alloy",start,end,s)
        for j0 in range(lab["ladder"]):
            y=-L+(j0+.5)*2*L/lab["ladder"]
            p=ring(0,y,0,r+f*2,a-angle/4)
            q=ring(0,y,0,r+f*2,a+angle/4)
            b.bar("Fairing",p,q,e,warm if j0%3==0 else shell,sides=k["brace"])
    cupola(b)
    # A folded thermal barrier and separate inspection cap at the rear.
    b.bar("Foil",(0,L,0),(0,L+f,0),r-f,end=h,sides=k["profile"])
    b.rim("Shield",L+f,h,f,2*f)
    b.rim("Alloy",L+f*2,h,f/2,f)
    return b.make("Laboratory")


def parabola():
    b=Workshop()
    R=lab["dish"]
    depth=lab["curvature"]
    stalk=lab["cowl"]
    count=lab["reflector"]
    def point(u,t):
        r=stalk/4+(R-stalk/4)*u
        return ring(0,-depth*(r/R)**2,0,r,tau*t)
    for i in range(count):
        b.grid("Foil",lambda t,u:point(u,(i+t)/count),k["divisions"]//count,k["rails"],
               ink["snow"],reverse=True)
        b.pipe("Wire",[point(j0/k["rails"],i/count) for j0 in range(k["rails"]+1)],e,dark,k["brace"])
    tip=(0,-R,0)
    b.bar("Shield",(0,0,0),(0,stalk*2,0),stalk/2,end=stalk/4)
    b.bar("Alloy",(0,0,0),tip,s)
    b.oval("Fairing",tip,(f,f*2,f),shell)
    for j0 in range(count//2):
        b.bar("Alloy",point(1,j0/(count//2)),tip,e)
    b.rim("Metal",-depth,R+e,toe,toe)
    b.rivet((0,-R-f*2,0),toe,s,"Pilot")
    return b.make("Downlink")


def stays():
    b=Workshop()
    for x,m,z,bank in lab["drums"]:
        sign=1 if x>0 else -1
        ax=sign*spec["collar"]["outer"]
        # Stays meet the longitudinal spine, not the open flight path.
        for direction in (-1,1):
            foot=(x,m-spine["starts"][0]+direction*step,z)
            head=(ax,m-spine["starts"][0]+direction*L,0)
            b.bar("Fairing",foot,head,f,shell)
            b.bar("Alloy",head,(ax,m-spine["starts"][0],0),toe)
            b.box("Foil",head,(f*3,f*4,f*3),s)
    return b.make("Cradles")


def build():
    body=hull()
    dish=parabola()
    for i,(x,m,z,bank) in enumerate(lab["drums"]):
        root=place(body,"Drum-"+str(i),(x,m,z+k["head"]))
        root.rotation_euler[1]=radians(bank)
        sign=-1 if x>0 else 1
        anchor=Vector((x,m,z+k["head"]))
        point=anchor+Vector((sign*lab["cowl"],0,(r+lab["cowl"])*(-1 if i%3==1 else 1)))
        ob=place(dish,"Dish-"+str(i),point,turn=radians(bank/2))
        ob.rotation_euler[0]=(-1 if i%3!=1 else 1)*pi/4
    place(stays(),"Cradle-0",(0,spine["starts"][0],k["head"]))
