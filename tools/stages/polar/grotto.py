"""The inside, outside and reveal of each skylight share the same two grids."""
from ice import *

vault=finish['vault']
lo,hi=vault['span']
steps=vault['steps']
chip=vault['chip']


def profile(index,s,outer):
    u=max(0,min(1,index/rim))
    a=pi*u
    x=cos(a)
    y=sin(a)
    end=ramp(lo+link*3,lo,s)-ramp(hi-link*3,hi,s)
    # The front and back rims lean away from the lower ice.
    s+=end*(-y*link+.39*sin(4*a)+.14*cos(7*a))
    b=(s-lo)/(hi-lo)
    wave=sin(tau*b*2)
    offset=vault['shift']*(wave*.42+.44*y*cos(tau*b*3)+.14*sin(s))
    span=vault['width']+link*(.27*sin(s/3)+.39*wave+.12*sin(s*2+a*4))
    high=vault['crown']+link*(.61*cos(s/5)+.45*sin(s/3)+.18*sin(s/1.7))
    shade=.5+.21*cos(a*5+s*.55)+.17*sin(s*1.9+a*9)+.12*sin(s*.75)
    depth=vault['scoop']*(.51+.49*sin(s*.91+a*5))
    phase=a*9+2*sin(b*tau*3)+sin(s*.83)
    scallop=depth*(sin(phase)-abs(sin(s*2+a*4)))+.14*sin(phase*3+s*2)
    if outer:
        # Heavy shoulders, torn at the crown.
        scallop+=vault['skin']*(1+.17*wave+.23*sin(7*a+s*.17)+.06*cos(19*a+s*1.4))
        span+=half
    h=(high+scallop)*y
    # A separate straight run below each spring line seals the sides.
    if index<0 or index>rim:
        h=-apron['depth']
    p=station(s,(span+scallop)*x+offset,h)
    t=mix(rgb('white'),rgb('blue'),(.23 if outer else .88)*(1-shade))
    return p,t


def shaft(x,z):
    u=(x+.5)/rim
    s=lo+(hi-lo)*(z+.5)/steps
    return any(((u-c-.012*sin(s))/w)**2+((s-k)/d)**2 < 1+.11*cos(x*2+z)
               for c,k,w,d in vault['windows'])


def roof():
    holes={(x+1,z) for x in range(rim) for z in range(steps) if shaft(x,z)}
    assert all(0<x<rim and 0<z<steps-1 for x,z in holes)
    p=station((lo+hi)/2)
    q=Ice()
    # Relax the rim on the shell itself so even a small diagonal window
    # has a continuous silhouette. Keep every reveal vertex welded.
    neighbours={}
    for x,z in holes:
        for a,b,other in [((x,z),(x+1,z),(x,z-1)),((x+1,z),(x+1,z+1),(x+1,z)),
                          ((x+1,z+1),(x,z+1),(x,z+1)),((x,z+1),(x,z),(x-1,z))]:
            if other not in holes:
                neighbours.setdefault(a,[]).append(b)
                neighbours.setdefault(b,[]).append(a)
    faces=[]
    for outer in (False,True):
        rows=[]
        pigments=[]
        for s in samples(lo,hi,steps):
            row=[]
            for x in range(-1,rim+2):
                coord,tint=profile(x,s,outer)
                row.append(coord-p)
                pigments.append(tint)
            rows.append(row)
        for _ in range(3):
            relaxation={k:(rows[k[1]][k[0]]*2+rows[a[1]][a[0]]+rows[b[1]][b[0]])/4
                        for k,(a,b) in sorted((t,sorted(n)) for t,n in neighbours.items() if len(n)==2)}
            for (x,z),pos in relaxation.items():
                rows[z][x]=pos
        q.patch('Firn' if outer else 'Blue',rows,lambda i:pigments[i],inverse=outer,holes=holes)
        faces.append(rows)

    # Find boundary edges of the perforated skin, including the portals.
    # Cancel paired edges so there is no coincident wall within a hole.
    edges=set()
    for z in range(steps):
        for x in range(rim+2):
            if (x,z) in holes:
                continue
            path=[(x,z),(x+1,z),(x+1,z+1),(x,z+1),(x,z)]
            for a,b in zip(path,path[1:]):
                if (b,a) in edges:
                    edges.remove((b,a))
                else:
                    edges.add((a,b))

    def reveal(id,t):
        x,z=id
        point=faces[0][z][x].lerp(faces[1][z][x],t)
        rough=2*t*(1-t)*chip
        return point+Vector((sin(9*x+z),cos(x+z*3),sin(z+x*5)))*rough

    for a,b in sorted(edges):
        if a[0]==b[0] and a[0] in (0,rim+2):
            continue
        q.patch('Rime',[[reveal(k,t) for k in (b,a)] for t in samples(0,1,4)],
                lambda i:mix(rgb('mint'),rgb('white'),(i//2)/4),smooth=True)
    key=q.make('Shell-0')
    # Unwrap down the length of the chamber. A change in the dominant
    # normal must never change the UV projection in the middle of a fold.
    count=(steps+1)*(rim+3)
    mesh=meshes[key]
    uv=mesh.uv_layers.active.data
    for k,loop in enumerate(mesh.loops):
        i=loop.vertex_index
        if i<2*count:
            y,x=divmod(i%count,rim+3)
            uv[k].uv=(x*pi*vault['crown']/rim/bay,y*(hi-lo)/steps/bay)
    place(key,key,p)


def icicles():
    rand=random.Random(seed+lo)
    for k,s in enumerate(vault['eaves']):
        q=Ice()
        pivot=station(s)
        side=(-1)**k
        for i in range(rim):
            index=(rim//4 if side>0 else 3*rim//4)+rand.randrange(-rim//8,rim//8)
            s0=s+rand.uniform(-link,link)
            anchor=profile(index,s0,False)[0]-pivot
            t=rand.uniform(chip,link)
            reach=min(t,anchor.z-link*2)
            if reach<chip or shaft(index,(s0-lo)*steps/(hi-lo)):
                continue
            w=rand.uniform(j*2,chip/2)
            q.taper('Needle',[(*(anchor+Vector((j,0,w*2))),w),(*anchor,w*.85),
                               (*(anchor-Vector((j,0,reach*.5))),w*.31),
                               (*(anchor-Vector((j,j,reach))),j*.36)],rgb('mint'),n=tube//2)
        if q.verts:
            install(q,'Eaves-'+str(k),pivot)


def build():
    roof()
    icicles()
