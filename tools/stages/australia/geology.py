"""Clay road, alluvial fan and the breaking edge of the Jump-Up."""
from country import *


def grade(x,y):
    u=abs(x)
    if u<=edge:
        return 0
    if u<=apron:
        return -min(rail/8,(u-edge)/4)
    wave=sin(x/bay)+sin(y/bay+x/chunk)*.5+cos(y/chunk)
    return -rail/8+min(1,(u-apron)/chunk)*(wave/2-rail/2)


def ribbon():
    # Each X interval has exactly one top. Both verges start on the
    # shared edge of the road, with no apron underneath the playable lane.
    lane=line(-half,half,tube)
    shoulder=[half,edge,edge+rail/2,(edge+apron)/2,apron]
    outer=line(apron,solid['plain'],land['panels'])
    period=finish['squares']['Clay'][1]
    for i,base in enumerate(range(start,end,chunk)):
        for hand in (0,-1,1):
            xs=lane if not hand else [hand*q for q in shoulder+outer[1:]]
            if hand<0:
                xs.reverse()
            ys=line(-bay,bay,tube)
            rows=len(xs)
            form=Kit()
            v=[]
            t=[]
            for y in ys:
                station=base+bay+y
                for x in xs:
                    v.append((x,y,grade(x,station)))
                    d=min(1,abs(x)/apron)
                    # The long pale wash in the dry creek bed breaks up the
                    # repeating grain. Evaluate at absolute station for the seam.
                    wash=cos(station/bay+x/edge)+sin(station/chunk-x/bay)
                    red=sin(station/edge+x/rail)
                    dark=1-d*.19+wash*.085
                    t.append((dark,dark+wash*.05+red*.04,dark+wash*.09-red*.05))
            faces=[(i,i+1,i+rows+1,i+rows) for i in range(len(v)-rows) if (i+1)%rows]
            form.poly(v,faces,'Clay',lambda index:t[index],True)
            label=('Gravel' if not hand else 'Plain-'+str(hand))+'-'+str(i)
            install(form,label,(0,base+bay,0))
            # Bend the tyre tracks together through the crossing. Keep the
            # same surface at both joins and at every metre of the road.
            mesh=meshes[label]
            uv=mesh.uv_layers.active
            for loop in mesh.loops:
                x,y,z=v[loop.vertex_index]
                absolute=base+bay+y
                warp=sin(absolute/chunk)*rail/4+sin(absolute/edge)*rail/16
                u=(x+warp)/period if abs(x)<=edge else (x+warp)/period+sin(x-edge*hand)/4
                uv.data[loop.index].uv=u,(y+cos(absolute/bay+x/chunk)/4)/period


def jumpup(number,layout,horizon):
    x,y,w,d,h=layout
    rng=random.Random(seed+number)
    n=land['panels'] if horizon else rim
    angular=[(i+rng.uniform(-.25,.25))*tau/n for i in range(n)]
    lobes=[1+.067*cos(3*t)+.05*sin(7*t)+rng.uniform(-.065,.062) for t in angular]
    rings=[]
    colours=[]
    for k,(z,r,cap) in enumerate(land['sections']):
        row=[]
        for i,t in enumerate(angular):
            radius=r*lobes[i]*(1+rng.uniform(-j,j))
            layer=z*(1+sin(t*2)/28+cos(t*5)/35+rng.uniform(-j/4,j/4))
            # The connected lower rim must pass below even the deepest
            # hollow between plain samples, including the low outer cap.
            base=-rail/8-rail*2
            row.append((w*cos(t)*radius,d*sin(t)*radius,h*layer if k else base))
            value=(.64 if cap else 1.1)*rng.uniform(.68,1.05)
            colours.append((value,value*(.85+z/5),value*(.79+z/4)))
        rings.append(row)
    form=Kit()
    form.loft(rings,'Gibber',lambda i:colours[i],cap=False)
    form.poly([*rings[-1],(0,0,h)],[(i,(i+1)%n,n) for i in range(n)],'Gibber',.84)
    if not horizon:
        # Crumbling prismatic blocks break the projecting outer shelf.
        rng=random.Random(seed+number)
        for _ in range(n):
            a=rng.uniform(-pi/2,pi/2)+(pi if x>0 else 0)
            k=rng.randrange(1,len(rings)-1)
            p=Vector(rings[k][round(n*a/tau)%n])
            extent=min(w,d)*rng.uniform(.032,.151)
            rough(form,rng,p,(extent,extent*rng.uniform(.62,1.34),h*rng.uniform(.046,.147)))
    install(form,('Mesa-' if horizon else 'Cut-')+str(number),(x,y,0))


def rough(form,rng,centre,size,n=tube//2,tone=1):
    angle=rng.uniform(0,tau)
    profile=[(cos(angle+i*tau/n)*rng.uniform(.7,1),
              sin(angle+i*tau/n)*rng.uniform(.72,1)) for i in range(n)]
    x,y,z=centre
    w,d,h=size
    rings=[[(x+w*u*r,y+d*v*r,z+h*k*rng.uniform(.71,1)) for u,v in profile]
           for k,r in ((-.44,.9),(.35,1),(.94,.62))]
    form.loft(rings,'Gibber',tone,cap=False)
    form.poly(rings[-1],[range(n)],'Gibber',tone)


def scree():
    # Repeat small stones as instances. The tall pieces live at the edge.
    for i in range(plants['groups']):
        form=Kit()
        rng=random.Random(seed^i)
        for k in range(land['pebbles']):
            size=j*rng.uniform(1,4 if k%3 else 12)
            x=half+size+rng.random()**2*bay
            y=rng.uniform(-bay+size,bay-size)
            z=grade(x,y)
            rough(form,rng,(x,y,z),(size,size*rng.uniform(.5,1),size*rng.uniform(.4,1.1)),
                  tube//2 if k%3==0 else tube//3,rng.uniform(.35,1.18))
        form.make('Talus-'+str(i))
    for i,y in enumerate(range(start,end,chunk)):
        for hand in (1,-1):
            choice=(i+hand)%plants['groups']
            place('Talus-'+str(choice),f'Scree-{i}-{hand}',(0,y+bay,0),0 if hand>0 else pi)


def country():
    ribbon()
    for group in ('ledges','mesas'):
        for i,profile in enumerate(land[group]):
            jumpup(i,profile,group=='mesas')
    scree()
