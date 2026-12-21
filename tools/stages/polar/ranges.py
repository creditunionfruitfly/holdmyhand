"""Three relief surveys around the inlet. The snow mask follows local slope."""
from ice import *
from mathutils.noise import noise
from bisect import bisect_right
from functools import partial

field=finish['range']
centre=field['centre']


def relief(u,v,layer):
    p=Vector((u,v,layer))
    return noise(p,noise_basis='PERLIN_ORIGINAL')


def station_height(stops,a):
    k=bisect_right(stops,[a,2])
    if k==0 or k>=len(stops):
        return stops[0 if k==0 else -1][1]
    p,q=stops[k-1:k+1]
    u=(a-p[0])/(q[0]-p[0])
    # Keep some sharpness on the rising edge.
    return p[1]+(q[1]-p[1])*u*(.65+.35*u*(3-2*u))


def ridge(layer,spec):
    radius,high,n,m=spec
    profile=field['peaks'][layer]
    samples_a=samples(profile[0][0],profile[-1][0],n)
    peaks=[station_height(profile,a) for a in samples_a]
    phase=partial(relief,layer=layer+1)
    row=[]
    for k,t in enumerate(samples(-1,1,m)):
        arc=[]
        for i,angle in enumerate(samples_a):
            a=radians(angle)
            u_shift=phase(a*n,t*m)
            a+=u_shift*radians((samples_a[1]-samples_a[0])*.41)
            slope_t=t+.73/m*phase(t*m,a*n*2)
            # Offset the divide from its plan. Glacial valleys descend
            # towards the water between harder ribs of volcanic rock.
            u,v=a*4,slope_t*1.46
            cut=.27*phase(u*.71,v*.34)+.12*phase(u*1.2,v*1.4)
            crown=t-cut
            p=u+.24*phase(u,v)+.34*crown
            side=v*.71+.37*phase(u*.76,v)
            depth=radius*(1+.39*slope_t+.073*phase(u,.19)+.03*phase(u*3,t))
            envelope=peaks[i]
            flank=max(0,1-abs(crown)**1.28)
            steep=0
            for level in range(field['octaves']):
                f=field['lacuna']**level
                steep+=(.31-abs(phase(f*p,f*side)))/f
            fluting=phase(2*p,side)+phase(8*p,side)/3+phase(30*p,side*2)/8
            # Cut irregular gullies into the lower face, preserve large
            # smooth accumulation surfaces on the shoulder.
            steep+=abs(phase(5*p-u,side))*.21*abs(t)+.092*phase(u*19,v*13)
            setback=(.71 if layer==2 else .54 if layer==1 else .83)
            crest=high*((envelope+.27*steep)*flank+.086*fluting*(1-t*t)-.04)
            # Keep the foot under the sea at the ends of the section.
            h=min(crest,high*(1-t*t)-chunk)
            if layer:
                inlet=ramp(.044*layer,.31*layer,abs(a+.05))
                h=h*inlet-(1-inlet)*chunk
            else:
                h*=.72+.22*ramp(0,.78,abs(a))
            h*=setback+.14+.23*ramp(.26,1,abs(a))
            arc.append(Vector((depth*sin(a),depth*cos(a),water+h)))
        row.append(arc)

    q=Ice()
    pigments=[]
    cover=[]
    for y,curve in enumerate(row):
        for x,point in enumerate(curve):
            dx=curve[min(x+1,n)]-curve[max(x-1,0)]
            dy=row[min(m,y+1)][x]-row[max(y-1,0)][x]
            slope=dx.cross(dy).normalized().z
            shelf=ramp(0,high*.81,point.z)
            # The steep faces have dark cores. A granular edge lets
            # snow creep into the gullies, then cover the summit.
            fleck=phase(point.x/chunk,point.y/chunk)
            sky=slope+shelf*.11+fleck*.25
            cover.append(sky-(field['face']+field['talus'])/2)
            pigments.append(mix(rgb('blue'),rgb('white'),.31+.69*ramp(field['face'],field['talus']+.18,sky)))
    q.patch('Firn',row,lambda k:pigments[k])

    # Split the contours at their exact crossings with the grid rather
    # than assigning a whole quad to one material. Both surfaces use the
    # same interpolated contact vertices, even at a saddle.
    faces=q.sides
    q.sides,q.labels=[],[]
    edges={}
    def split(a,b):
        key=tuple(sorted((a,b)))
        if key not in edges:
            u=cover[a]/(cover[a]-cover[b])
            edges[key]=len(q.verts)
            q.tint[len(q.verts)]=mix(pigments[a],pigments[b],u)
            q.verts.append(q.verts[a].lerp(q.verts[b],u))
        return edges[key]
    for face in faces:
        signs=[cover[k]>=0 for k in face]
        uniform=all(signs) or not any(signs)
        for polygon in ([face] if uniform else (face[:3],(face[2],face[3],face[0]))):
            for on in (True,False):
                shape=[]
                for a,b in zip(polygon,polygon[1:]+polygon[:1]):
                    if (cover[a]>=0)==on:
                        shape.append(a)
                    if (cover[a]>=0)!=(cover[b]>=0):
                        shape.append(split(a,b))
                if len(shape)<3:
                    continue
                q.sides.append(tuple(shape))
                q.labels.append(('Firn' if on else 'Andesite',1,on))
    obj=install(q,'Ridge-'+str(layer),(0,centre,0))
    mesh=obj.data
    uv=mesh.uv_layers.active.data
    for item in uv:
        item.uv*=bay/radius*chunk


def build():
    for i,spec in enumerate(field['curtains']):
        ridge(i,spec)
    q=Ice()
    r=field['reach']
    q.poly([(x,y,0) for x,y in [(-r,-r),(r,-r),(r,r),(-r,r)]],[(0,1,2,3)],'Fjord')
    install(q,'Fjord-0',(0,centre,water))
