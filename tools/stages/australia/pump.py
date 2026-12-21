"""Lattice towers, cam, vane, curved sails and corrugated water tanks."""
from country import *
from geology import grade

r=yard['radius']
h=yard['spindle']
deck=yard['deck']
s=rail
metal=c('glint')
red=c('rust')
weather=c('paper')
bolt=c('slate')


def fan():
    f=Kit()
    count=yard['blades']
    # Each blade is twisted along its length. Turn both leading and
    # trailing edges over so the blades retain a lip in profile.
    for k in range(count):
        angle=k*tau/count
        with f.at((0,0,0),roll=angle):
            tints=[weather,c('glint',.88),c('snow',.8),c('cream'),weather]
            paint=tints[k%len(tints)]
            if (k+1)%(count//3)==0:
                paint=red
            strips=[]
            for v in (0,1/3,2/3,1):
                height=r*(.37+v*.63)
                span=height*pi/count*.86
                points=[]
                for u in (-1,-.9,-.5,0,.5,.9,1):
                    x=span*(u+v*.13)
                    depth=span*(u*(.45-.2*v)+u*u*.15)
                    if abs(u)==1:
                        depth+=j
                    points.append((x,depth,height))
                strips.append(points)
            n=len(strips[0])
            vertices=[p for line in strips for p in line]
            shell=[(t,t+1,t+1+n,t+n) for t in range(len(vertices)-n) if (t+1)%n]
            f.poly(vertices,shell,'Paint',paint,True)
            back=[(x,y+j/3,z) for x,y,z in vertices]
            f.poly(back,[a[::-1] for a in shell],'Paint',tuple(q*.86 for q in paint),True)
            ids=(*range(n),*(i*n-1 for i in range(2,len(strips)+1)),
                 *range(len(vertices)-2,len(vertices)-n-1,-1),
                 *(i*n for i in range(len(strips)-2,0,-1)))
            end=len(vertices)
            f.poly(vertices+back,[(a,a+end,b+end,b) for a,b in zip(ids,ids[1:]+ids[:1])],
                   'Paint',metal)
            if k%3==0:
                f.bar('Metal',(0,s/4,0),(0,s/4,r*.86),2*j,bolt,sides=tube//2)
                for y in (-1,1):
                    f.bar('Metal',(0,s/4,s/4),(y*r/5,s/4,r*.8),j,metal,sides=tube//3)
            for scale in (.42,.84):
                f.bar('Metal',(0,0,r*scale),(0,s/4,r*scale),j,metal,sides=tube//3)
                f.rivet((0,-j,r*scale),j*1.75,bolt)
    for k in (.42,.84):
        f.ring('Metal',(0,s/4,0),r*k,j*3,bolt)
    f.bar('Metal',(0,-s/6,0),(0,s/2,0),s/5,red)
    f.oval('Paint',(0,-s/6,0),(s/5,s/8,s/5),c('red'))
    for a in line(0,tau,tube)[:-1]:
        f.rivet((s/8*cos(a),-s/4,s/8*sin(a)),2*j,metal)
    return f.make('Sail wheel')


def derrick():
    f=Kit()
    # Tapered lattice with crossing rods on opposite sides of the beam.
    def span(z):
        return s*(1.35-1.15*z/h)
    height=line(0,h,4)
    for a in line(0,tau,4)[:-1]:
        with f.at((0,0,0),yaw=a):
            f.bar('Metal',(-span(0),-span(0),0),(-span(h),-span(h),h),j*6,metal,j*4,4,False)
            f.box('Gibber',(-span(0),-span(0),0),(s/2,s/2,s/2),j*2,1.12)
            for low,high in zip(height,height[1:]):
                w,d=span(low),span(high)
                for hand in [-1,1]:
                    f.bar('Metal',(hand*w,-w+hand*j*2,max(s/6,low)),
                          (-hand*d,-d+hand*j*2,high),j*1.5,metal if hand<0 else red,sides=4)
                f.box('Metal',(0,-d,high),(2*d,6*j,8*j),0,metal)
                f.rivet((-d,-d-4*j,high),j*2,red)
    # Ladder, platform and live rod guide.
    for hand in (-1,1):
        f.bar('Metal',(hand*s/4,-span(0),0),(hand*s/4,-span(deck),deck),j*2,metal,sides=6)
    for z in line(s/4,deck,round(deck*3/s)):
        f.bar('Metal',(-s/4,-span(z),z),(s/4,-span(z),z),j*2,red,sides=6)
    for x in line(-s,s,10):
        f.box('Timber',(x,0,deck),(s/5-j,s*2,j*6))
    for x in (-s,s):
        f.box('Timber',(0,x,deck-6*j),(s*2,6*j,j*7),tint=.8)
    f.bar('Metal',(0,0,0),(0,0,h/2),5*j,bolt)
    for z in [s/2,h/2,deck]:
        f.bar('Metal',(0,0,z-4*j),(0,0,z+4*j),9*j,red)
    f.box('Iron',(0,0,h-s/5),(s*.72,s*.82,s*.63),j*5)
    f.bar('Metal',(0,-s*.75,h),(0,s*2,h),j*8,metal)
    f.bar('Metal',(0,0,h),(0,r,h+s/2),j*3,red)
    # Twin enamel faces and folded edges around a lozenge tail vane.
    shape=[(r*.41,h-s/8),(r,h-s/2),(r*1.15,h+s/2),(r*.55,h+s/3)]
    f.loft([[(x,y,z) for y,z in shape] for x in (-j,j)],'Paint',weather)
    for x in (-1,1):
        f.bar('Paint',(j*x,r*.83,h),(j*2*x,r*.83,h),s/4,c('red'))
    for (y,z),(q,p) in zip(shape,shape[1:]+shape[:1]):
        f.bar('Metal',(0,y,z),(0,q,p),2*j,red,sides=4)
    return f.make('Headworks')


def barrel():
    f=Kit()
    rho=r/2
    # The top of the tank sits below the vanes. Wet rust at the bottom lip.
    for a in line(0,tau,6)[:-1]:
        with f.at((0,0,0),yaw=a):
            f.bar('Timber',(0,-rho*.77,0),(0,-rho*.77,s),s/10,sides=6)
            f.bar('Timber',(0,-rho*.77,s/5),(-rho*.77*sin(pi/3),-rho*.77*cos(pi/3),s),
                  3*j,sides=4)
    for z,d,a,b,material,t in [(s,10*j,rho*1.13,rho*1.13,'Timber',1),
                              (2*s,s,rho,rho,'Iron',1.05),
                              (3*s+s/8,s/8,rho*1.05,s/8,'Iron',.85),
                              (3*s+s/4,j*2,s/6,s/6,'Metal',red)]:
        f.bar(material,(0,0,z-d),(0,0,z+d),a,t,b,rim)
    for i,z in enumerate(line(s,3*s,round(s/(4*j)))):
        f.bar('Metal',(0,0,z-j*1.25),(0,0,z+j*1.25),rho+j,red if i%7==0 else metal,sides=rim)
    # Trunk, elbow, sight gauge, shutoff wheel, spill return.
    f.sweep('Metal',[(0,-rho,s*1.43,5*j),(0,-rho-s/6,s*1.43,5*j),
                     (0,-rho-s/4,s*1.36,5*j),(0,-rho-s/4,s/2,5*j),
                     (0,-rho-s*.34,s*.43,5*j),(0,-rho-s/2,s*.43,5*j)],bolt)
    f.bar('Metal',(0,-rho-s/4,s),(0,-rho-s/2,s),3*j,red)
    f.ring('Paint',(0,-rho-s/2,s),s/6,2*j,c('red'),tube*2)
    for t in line(0,pi,3)[:-1]:
        f.bar('Paint',(s/6*cos(t),-rho-s/2,s+s/6*sin(t)),
              (-s/6*cos(t),-rho-s/2,s-s/6*sin(t)),j,c('red'),sides=4)
    with f.at((0,0,0),yaw=pi/5):
        for z in (s*1.25,s*2.75):
            f.bar('Metal',(0,-rho,z),(0,-rho-s/4,z),j*5,bolt)
        f.bar('Glass',(0,-rho-s/5,s*1.25),(0,-rho-s/5,s*2.75),j*3,c('marine'))
        for z in line(s*1.5,s*2.5,4):
            f.bar('Metal',(0,-rho-s/5,z),(0,-rho-s/5,z+2*j),j*4,metal)
    # Continuous cylindrical UVs across the galvanised bands.
    name=f.make('Cistern')
    mesh=meshes[name]
    layer=mesh.uv_layers.active
    for poly in mesh.polygons:
        if mesh.materials[poly.material_index]!=materials['Iron'] or abs(poly.normal.z)>1/2:
            continue
        previous=None
        for a in poly.loop_indices:
            x,y,z=mesh.vertices[mesh.loops[a].vertex_index].co
            phase=atan2(y,x)/tau
            if previous is not None:
                phase+=round(previous-phase)
            previous=phase
            layer.data[a].uv=z/r,phase*3
    return name


def build():
    top,blade,tank=derrick(),fan(),barrel()
    for i,(x,y,scale) in enumerate(yard['pumps']):
        z=grade(x,y)
        a=pi/7*(1 if x>0 else -1)
        size=(scale,)*3
        place(top,'Derrick-'+str(i),(x,y,z),a,size)
        d=s*scale
        place(blade,'Pump-'+str(i),(x+d*sin(a),y-d*cos(a),z+h*scale),a,size)
    for i,(x,y) in enumerate(yard['tanks']):
        place(tank,'Cistern-'+str(i),(x,y,grade(x,y)),(-1 if x>0 else 1)*pi/3)
