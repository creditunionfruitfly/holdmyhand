"""Wind-cut gates. Leave the measured opening all the way across each arch."""
from ice import *

vault=finish['vault']
chip=vault['chip']
hem=traps['underside']
lip=read('hazards')['girder']['width']/2


def arch(i,at):
    q=Ice()
    rng=random.Random(seed+i)
    n=vault['teeth']
    cols=samples(-edge-apron['flank'],edge+apron['flank'],n)
    def outline(x):
        # The underside never dips below the measured bar. Air bubbles
        # and a torn back edge make a light line above the dark plane.
        return (j*(1+cos(17*x))+.09*abs(sin(6*x+i))+.057*abs(cos(3*x))
                +.65*ramp(link,edge,abs(x))+.31*ramp(half,edge,x*(-1)**i))
    levels=vault['levels']
    skins=[]
    for hand in (-1,1):
        rows=[]
        for h in levels:
            row=[]
            for k,x in enumerate(cols):
                u=h/vault['bell']
                sweep=1+u*.72
                yaw=sin(1.9*x+i+h*.47)+.29*cos(k*.69+h*2)+.58*cos(3*x-h*1.53)
                dx=x*sweep+.63*u*cos(x+at)
                dz=h*(1+u**3)+hem+outline(x)+.59*u*yaw+u*u*chip
                dy=hand*lip+h*(hand*.39+.15*yaw+.024*sin(k*3+1))
                row.append((dx,dy,dz))
            rows.append(row)
        skins.append(rows)
        def band(k):
            u=k%(n+1)
            return mix(rgb('white'),rgb('blue'),.21+.18*cos(u*2)+.16*(k//(n+1)))
        q.patch('Rime',rows[:3],band,inverse=hand>0)
        q.patch('Blue',rows[2:],lambda k:mix(rgb('white'),rgb('teal'),.39+.16*sin(k*7)+.18*(k//(n+1))/len(levels)),
                inverse=hand>0)
    q.patch('Needle',[k[0] for k in skins],rgb('white'),inverse=True)
    for k,x in enumerate(cols[1:-1]):
        if k%3==0:
            continue
        h=rng.uniform(chip*.73,chip*1.86)
        w=rng.uniform(j*1.55,j*4)
        z=hem+outline(x)
        q.taper('Needle',[(x,-lip-j,max(hem,z-chip*.5*rng.random()*ramp(1,half,abs(x))),j/3),
                          (x,-lip-h*.23,z+h*.56,w*.72),
                          (x+j,-lip-h*.33,z+h,w)],rgb('white'),n=tube//2)
    return q


def blade(i,kind):
    q=Ice()
    height=vault['spire'] if kind=='column' else vault['blade']
    a,b=traps['bladeSpan']/2,traps['bladeDepth']/2
    # A principal split and a spray of shards inset from the two
    # shoulder planes, never on the safe half even on a mirrored seed.
    q.spike('Blue',(.04*a,0,-kerb),(.78*a,b,height+kerb),rgb('white'),(-.19*a,0),i)
    for side in (-1,1):
        q.spike('Rime',(side*.58*a,0,-kerb),(.42*a,.84*b,height*(.58+side*.14)),
                rgb('mint'),seed=i+side,n=tube-2)
        for k in range(tube):
            x=side*(a-kerb)*k/tube
            y=sin(k*5)*b*.71
            q.spike('Rime',(x,y,-j),(kerb,kerb,chip*(1+.61*cos(k+side))),
                    rgb('white'),seed=seed+i+k,n=tube//2)
    return q


def build():
    for i,(tag,s,x) in enumerate(course):
        if tag=='arch':
            q=arch(i,s)
        elif tag in ('blade','column'):
            q=blade(i,tag)
        else:
            continue
        obj=install(q,'Gate-'+str(i),station(s,x))
        if tag=='arch':
            # One projection across the entire underside, even on the
            # steep flutes where the dominant axis changes rapidly.
            mesh=obj.data
            uv=mesh.uv_layers.active.data
            for face in mesh.polygons:
                if mesh.materials[face.material_index] not in (materials['Blue'],materials['Rime']):
                    continue
                for k in face.loop_indices:
                    p=mesh.vertices[mesh.loops[k].vertex_index].co
                    uv[k].uv=(p.x/bay,p.z/bay)
