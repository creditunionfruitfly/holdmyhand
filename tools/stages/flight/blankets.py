"""Open girder sections, cable ladders and two-sided solar wings."""
from math import cos, sin, tan, radians, pi
from craft import Workshop, k, ink, read, place, toe, s, e, j

spec=read("orrery")
w=spec["skeleton"]
bay=w["bay"]
half=w["diameter"]/2
rod=w["rail"]
thin=w["brace"]
edge=w["edge"]
warm=ink["copper"]
dark=ink["carbon"]
steel=ink["grey"]
shell=ink["shell"]
nacelle=w["nacelle"]


def spine(count,service):
    b=Workshop()
    length=count*bay
    r=half if not service else half/2
    def tube(p,q,radius=thin,shade=shell):
        b.bar("Alloy",p,q,radius,shade,sides=k["brace"])
    for i in (-1,1):
        for h in (-1,1):
            tube((-length/2,i*r,h*r),(length/2,i*r,h*r),rod)
        tube((-length/2,i*r,0),(length/2,i*r,0),thin,steel)
        tube((-length/2,0,i*r),(length/2,0,i*r),thin,warm)
    for m in range(count):
        x=m*bay-length/2
        end=x+bay
        direction=1 if m%2 else -1
        for z in (-r,r):
            tube((x,-r,z),(x,r,z))
            tube((x,z,-r),(x,z,r))
            tube((x,z,r*direction),(end,z,-r*direction))
            tube((x,r*direction,z),(end,-r*direction,z))
            if not service:
                tube((x,z,-r*direction),(end,z,r*direction),e)
        if m%w["pairs"]==0:
            b.box("Fairing",(x,0,0),(edge,2*r+toe,2*r+toe),0,shell)
            b.box("Alloy",(x,0,0),(edge+s,r*2,r*2),0,steel)
            b.box("Fairing",(x,-r-toe,0),(r,toe*2,r),s,warm)
            b.rivet((x,-r-2*toe,0),s,toe,"Pearl")
        elif not service:
            b.box("Foil",((end+x)/2,0,-r/2),(bay-2*edge,r,r-toe))
        for sign in (-1,1):
            b.box("Metal",(x,-r,sign*r),(rod*3,rod*3,rod*3))
    return b.make("Umbilical" if service else "Aperture beam")


def panel(b,mat,location,size,front):
    # Distinct front and back skins. Recess the coloured sheet
    # inside the runners, leave a clear line through each hinge.
    x,y,z=location
    width,height=size
    b.box("Shield",(x,y,z),(width,s,height))
    at=y-s if front else y+s
    b.quad(mat,(x,at,z),width,height)
    b.quad("Cell" if mat=="Amber" else "Amber",(x,y*2-at,z),width,height)
    for sign in (-1,1):
        side=x+sign*width/2
        b.box("Alloy",(side,y,z),(s,edge,height+e))
        b.box("Fairing",(x,y,z+sign*height/2),(width,toe,e),0,shell)
        # Printed power bus on the shorter edges.
        b.box("Alloy",(x,at,z+sign*(height/2-toe)),(width,e,s),0,ink["foil"])


def blanket(amber):
    b=Workshop()
    width,height=w["width"],w["height"]
    gap=w["spacer"]
    leaves=w["leaves"]
    z0=nacelle*2
    period=(height-z0)/leaves
    for side in (-1,1):
        a=side*z0
        end=side*height
        b.box("Foil",(0,0,a),(width+edge,nacelle,nacelle/2),s)
        b.box("Alloy",(0,0,end),(width+edge,edge*2,edge),e)
        b.bar("Metal",(0,0,0),(0,0,end),toe)
        for sign in (-1,1):
            foot=(sign*(width/2-toe),0,a)
            b.bar("Alloy",(0,0,0),foot,toe)
            b.box("Fairing",foot,(nacelle/2,nacelle+toe,nacelle),s,warm)
            b.rivet((foot[0],-nacelle/2,a),toe,toe,"Pilot")
        for i in range(leaves):
            z=a+side*period*(i+.5)
            mat="Amber" if amber else "Cell"
            for sign in (-1,1):
                p=width*sign/4
                panel(b,mat,(p,0,z),(width/2-gap,period-edge),True)
                # Working strands on the reverse of the blanket.
                for delta in (-1,1):
                    b.bar("Alloy",(p-(width/4-gap),edge,z+delta*(period/2-edge)),
                          (p+(width/4-gap),edge,z-delta*(period/2-edge)),e,sides=k["brace"])
                b.box("Metal",(sign*width/2,0,z+period/2),(edge,nacelle/2,edge))
    # One spindle. Both wings pivot about the same exposed bearing.
    b.bar("Alloy",(-nacelle,0,0),(nacelle,0,0),nacelle,sides=k["profile"])
    b.bar("Fairing",(0,-nacelle-e,0),(0,nacelle,0),nacelle,ink["snow"],sides=k["profile"])
    for i in (-1,1):
        b.bar("Shield",(i*nacelle/2,0,0),(i*nacelle,0,0),nacelle+toe)
    b.rivet((0,-nacelle-e,0),edge,nacelle-toe,"Foil")
    b.rivet((0,-nacelle-edge,0),toe,nacelle/2,"Shield")
    b.rivet((0,-nacelle-edge-toe,0),e,nacelle/4,"Pilot")
    return b.make("Facing the light" if amber else "Cold blanket")


def ends():
    # The radiator ears make up the difference between the
    # 94 m spine and the overall 109 m lateral silhouette.
    b=Workshop()
    length=(w["wingspan"]-w["span"])/2
    z=w["width"]/2
    n=w["leaves"]
    b.bar("Alloy",(0,0,0),(length,0,0),edge)
    for i in range(n):
        x=length*(i+.5)/n
        b.box("Fairing",(x,0,0),(length/n-edge,edge,z*2),s,ink["snow"])
        for sign in (-1,1):
            b.bar("Metal",(x,-edge,sign*toe),(x,-edge,sign*z),e,sides=k["brace"])
            b.box("Alloy",(x,0,sign*z),(length/n,edge,edge))
    return b.make("Radiator ear")


def support(bank,z,index):
    # Meet both yawed beams at their true height. The braces follow
    # the canted section all the way back to the service spine.
    b=Workshop()
    for direction in (-1,1):
        x=direction*spec["collar"]["outer"]
        head=z+x*tan(bank)
        b.bar("Alloy",(x,0,0),(x,0,head),edge)
        for side in (-1,1):
            anchor=(x,side*bay,0)
            b.box("Foil",anchor,(half+edge,half,half+edge),s)
            b.bar("Alloy",anchor,(x,0,head),rod)
            outer=x+side*bay
            b.bar("Fairing",(x,0,head/2),(outer,0,z+outer*tan(bank)),rod,shell,sides=k["rails"])
            b.bar("Alloy",(x,side*edge,head/2),(x,side*bay,0),thin)
        b.box("Fairing",(x,0,head/2),(half,half,half),s,shell)
        b.rivet((x,-half/2,head/2),edge,edge,"Shield")
        b.rivet((x,-half/2-edge,head/2),s,toe,"Pilot")
    return b.make("Transverse bearings "+str(index))


def build():
    rail=spine(round(w["span"]/bay),False)
    along=spine(w["long"],True)
    outer=ends()
    wings=[blanket(True),blanket(False)]
    level=k["head"]
    for i,(m,z,bank) in enumerate(w["cross"]):
        a=radians(bank)
        ob=place(rail,"Rail-"+str(i),(0,m,level+z))
        ob.rotation_euler[1]=-a
        place(support(a,z,i),"Frame-"+str(i),(0,m,level))
        for dirn in (0,1):
            sign=1-2*dirn
            x=w["span"]/2*sign
            root=(x*cos(a),m,z+level+x*sin(a))
            ob=place(outer,"Ear-"+str(i*2+dirn),root)
            ob.rotation_euler[1]=pi*dirn-a
    for i,m in enumerate(w["starts"]):
        for dirn in (0,1):
            sign=1-2*dirn
            place(along,"Service-"+str(i*2+dirn),(spec["collar"]["outer"]*sign,m,level),pi/2)
    for i,(x,m,z,yaw,roll) in enumerate(w["positions"]):
        root=place(wings[(i+1)//2%2],"Wing-"+str(i),(x,m,z+level),radians(yaw))
        root.rotation_euler[1]=radians(roll)
