"""The windward and lee profiles, spring cuts and level landing bed."""
from math import exp, hypot, radians, sqrt, tan
from bisect import bisect_right
from atelier import *

edge = width/2
pitch = solid['pitch']
front, rear = finish['sections'][0]-chunk, solid['reach']
start, end = finish['sections'][0], finish['sections'][-1]
profiles = solid['profiles']
pool = {s:(x,y,w,d) for s,x,y,w,d in solid['pools']}
water = solid['water']


def ease(t):
    t = min(1,max(0,t))
    return t*t*(3-2*t)


def basin(x,y):
    centre,station,w,d = pool[1 if x>0 else -1]
    wave = sin(y/bay)+cos(x/bay+y/chunk)+sin(y)
    return hypot((abs(x)-centre)/w,(y-station)/d) + wave*kerb


def relief(x,y):
    q = max(0,abs(x)-edge)
    h = kerb/2*(sin(y/bay+x/chunk)+cos(x/bay+y/chunk))
    steep, soft = solid['face']
    for side,c,z,peak,swing,length in profiles:
        if side*x<=0:
            continue
        t = (y-z)*tau/length
        summit = c+swing*(sin(t)+sin(2*t)/4)
        level = peak*(1-solid['swell']*(1-cos(t))/2)
        distance = abs(x)-summit
        # A sharper lee runs down toward the negative X bank.
        slope = steep if side*distance < 0 else soft
        h = max(h,level-slope*abs(distance))
    # A changing toe pushes the crests out into individual scallops.
    toe = solid['shoulder']+bay*(1+sin(x/chunk+y/bay)+sin(y/chunk-x/bay)/2)/2
    h = min(steep*max(0,q-toe),h)
    # At low sun the earlier one-radian-per-metre swell read as
    # regular stripes on the high slopes. Keep its short wavelengths
    # around the toe. Blend into the longer bends of the escarpment.
    toeWash=sin(y*2/bay+x)+cos(y+x/bay)
    wind=sin(y/chunk+sin(x/bay)+cos((x-y)/bay))
    lee=cos((y+x)/bay+wind)+sin(x/chunk+y/chunk+wind)
    h+=kerb*(toeWash+(lee-toeWash)*ease(q/bay))*ease(q/pitch)
    h = min(steep*q,h)
    # The water cuts into the flat between two banks. Leave a low
    # sandstone shelf immediately beside the centre line.
    centre,station,w,d=pool[1 if x>0 else -1]
    radius=hypot((abs(x)-centre)/w,(y-station)/d)
    edgeWash=1-ease((radius-1)/solid['swell'])
    t=radius+(basin(x,y)-radius)*edgeWash
    rim=solid['bottom']*(1-ease(t-.5))+kerb*sin(y+x)*edgeWash
    h=min(h,rim+steep*w*max(0,t-1))
    return max(-q*steep,h)


def height(x,y):
    val = relief(x,y)
    for i,(z,gradient) in enumerate(zip(solid['cross'],solid['angles'])):
        t = (i+1)*x/z*tau+i*tau/3
        wave = z+chunk*(sin(t)+cos(2*t)/2)
        level = (z-end)*gradient*(1+solid['swell']*sin(2*t+i))
        val = max(val,level-abs(y-wave)*solid['face'][0])
    return val


survey = {}


def bounded(sign,rings,steps):
    # Lower peaks to the largest profile under the sampled surface
    # with a slope bound along each axis. A right triangle therefore
    # stays under the slip angle even when both gradients are maximal.
    slope = min(solid['face'][0],tan(radians(solid['slip']))/sqrt(2))
    data = {(r,z):height(sign*r,z) for r in rings for z in steps}
    for xs,ys in [(rings,steps),(rings[::-1],steps[::-1])]:
        for z in ys:
            for a,b in zip(xs,xs[1:]):
                data[b,z] = min(data[b,z],data[a,z]+slope*abs(b-a))
        for x in xs:
            for a,b in zip(ys,ys[1:]):
                data[x,b] = min(data[x,b],data[x,a]+slope*abs(b-a))
    # The angle constraint transports even centimetre-scale variations
    # in the waterline uphill. Convolve the dry crests along the course
    # with a bay-wide Gaussian after that projection.
    half=round(bay/pitch)
    kernel=[(k,exp(-2*(k/half)**2)) for k in range(-half,half+1)]
    total=sum(w for k,w in kernel)
    for x in rings:
        line=[data[x,z] for z in steps]
        line=[line[0]]*half+line+[line[-1]]*half
        for i,z in enumerate(steps):
            weight=ease((x-edge)/bay)*ease(basin(sign*x,z)-1)
            if weight>0:
                average=sum(line[half+i+k]*w for k,w in kernel)/total
                data[x,z]+=weight*(average-data[x,z])
    for z in steps:
        # Keep the two coincident rim vertices watertight, including
        # the transverse ridges beyond the playable road.
        data[edge,z] = height(sign*edge,z) if z>end else 0
    survey[sign] = rings,steps,data
    return lambda x,y:data[abs(x),y]


def ground(x,y):
    xs,ys,data = survey[1 if x>0 else -1]
    def span(vec,t):
        j = max(1,min(len(vec)-1,bisect_right(vec,t)))
        a,b = vec[j-1:j+1]
        return a,b,(t-a)/(b-a)
    a,b,u = span(xs,max(edge,abs(x)))
    c,d,v = span(ys,y)
    return (1-v)*((1-u)*data[a,c]+u*data[b,c])+v*((1-u)*data[a,d]+u*data[b,d])


def colour(x,y,h):
    d = basin(x,y)
    shadow = solid['summit']
    flow = sin(y/bay+x/bay)*cos(y/chunk-x/bay)
    exposure = 1-kerb*(1+flow)
    dry = (exposure, exposure*(shadow+(1-shadow)*ease(h/bay)),
           exposure*(shadow+(1-shadow)*ease(h/chunk)))
    wet = (shadow**2,shadow,1)
    t = ease((d-1)*4)
    return tuple(b+(a-b)*t for a,b in zip(dry,wet))


def grid(xs,ys,surface,elevation,pigment,name,smooth=True):
    # Use global metric UVs on the land. A single vertex normal is
    # shared across every boundary of the coarsening rings.
    vertices = [(x,y,elevation(x,y)) for y in ys for x in xs]
    shade = [pigment(*v) for v in vertices]
    m = Form()
    n = len(xs)
    for j in range(len(ys)-1):
        for i in range(n-1):
            k = j*n+i
            quad = (k,k+1,k+1+n,k+n)
            if xs[0]>xs[1]:
                quad = quad[::-1]
            label = surface((xs[i]+xs[i+1])/2,(ys[j]+ys[j+1])/2)
            m.sides.append(quad)
            m.labels.append((label,1,smooth))
    m.verts = list(map(Vector, vertices))
    m.tint = dict(enumerate(shade))
    key = m.make(name)
    # An oblique grain runs continuously across the shoulders. Vary
    # the phase with the same long swell on either side of a boundary.
    mesh = meshes[key]
    uv = mesh.uv_layers.active
    for loop in mesh.loops:
        x,y,z = m.verts[loop.vertex_index]
        u = x+solid['drift']*sin(y/bay)+kerb*sin(y+x)
        v = y+solid['drift']*sin(x/bay-y/chunk)+kerb*cos(x+y/bay)
        uv.data[loop.index].uv = (u,v)
    for face in mesh.polygons:
        square = mesh.materials[face.material_index]['square']
        period = finish['squares'][square][1]
        for j in face.loop_indices:
            uv.data[j].uv /= period
    # Localise only after projection so periods remain continuous.
    pivot = (ys[0]+ys[-1])/2
    meshes[key].transform(Matrix.Translation((0,-pivot,0)))
    return place(key,name,(0,pivot,0))


def soil():
    def bed(x,y,h):
        hot = solid['summit']
        drift = solid['drift']*sin(y/bay)+kerb*cos(y)
        rut = sum(exp(-((abs(x+drift)-v)/kerb)**2) for v in solid['roadRuts'][1:3])
        bank = ease((abs(x+drift)-width/4)/(width/4))
        k = (1-kerb*rut)*(1-bank*(1-hot))
        wet = 1-ease((basin(x,y)-1)*2)
        edgeColour = colour(x,y,h)
        t = ease((abs(x)-width/4)/(width/4))
        worn = (k*(1-kerb*wet), k*(1-kerb*bank), k*(1+kerb*wet))
        return tuple(a+(b-a)*t for a,b in zip(worn,edgeColour))

    xs = [0]+solid['roadRuts']+[edge]
    xs = [-v for v in xs[:0:-1]]+xs
    steps = [front+i*pitch for i in range(round((rear-front)/pitch)+1)]
    # Quicksand owns an exact 0.6 m gap. Its local origin stays fixed
    # when a missed plant pauses the clock.
    half = traps['wetDepth']/2
    cuts = [(z-half,z+half) for k,z,x in course if k=='silt']
    for a,b in zip([front]+[b for _,b in cuts],[a for a,_ in cuts]+[rear]):
        ys = [a]+[v for v in steps if a+solid['joint']<v<b-solid['joint']]+[b]
        grid(xs,ys,lambda *_:'Road',lambda x,y:height(x,y) if y>end else 0,
             bed,'Bed-'+str(a))
    rings = [edge]
    for step,count in solid['columns']:
        rings.extend([rings[-1]+(j+1)*step for j in range(count)])
    def mat(x,y):
        return 'Salt' if basin(x,y)<1+solid['swell'] else 'Dune'
    for sign in (-1,1):
        grid([sign*q for q in rings],steps,mat,bounded(sign,rings,steps),colour,'Sea-'+str(sign))
        centre,station,w,d = pool[sign]
        m = Form()
        u,v = edge,centre+w+bay
        m.poly([(sign*x,y,0) for x,y in [(u,-d-bay),(v,-d-bay),(v,d+bay),(u,d+bay)]],
               [range(4) if sign>0 else range(3,-1,-1)],'Spring')
        name = 'Spring-'+str(sign)
        place(m.make(name),name,(0,station,water))
