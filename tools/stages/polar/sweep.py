"""A constant-radius turn in the open air. The rig remains in the running frame."""
from math import sin,cos,radians
from mathutils import Vector


def heading(arc,s):
    return radians(arc['degrees'])*max(0,min(1,(s-arc['begin'])/(arc['end']-arc['begin'])))


def project(arc,p):
    x,s,z=p
    if s<=arc['begin']:
        return Vector(p)
    bend=heading(arc,s)
    r=(arc['end']-arc['begin'])/radians(arc['degrees'])
    tail=max(0,s-arc['end'])
    return Vector(((r+x)*cos(bend)-r-tail*sin(bend),
                   arc['begin']+(r+x)*sin(bend)+tail*cos(bend),z))


def turn(scene,arc):
    # Rotate the detached moving parts and the entire final reach as
    # rigid bodies. Curving the fixed vertices on both sides of every
    # joint keeps the joins shut on the inside and outside of the bend.
    rigid=('Gate','Staff','Fly','Berg','Vein','Drift','Bank','Puff','Tumble',
           'Scree','Snow','Tower','Splinter','Punch','Wall','Swash','Lace','Dust','Mat')
    for obj in scene.objects:
        key=obj.name.split('-')[0]
        if key in ('Fjord','Ridge'):
            continue
        anchor=obj.location.copy()
        loc=project(arc,anchor)
        if key in rigid:
            obj.rotation_euler.z+=heading(arc,anchor.y)
        elif max(point[1] for point in obj.bound_box)+anchor.y>arc['begin']:
            assert obj.data.users==1 and obj.scale==Vector((1,1,1)) and not any(obj.rotation_euler)
            for vert in obj.data.vertices:
                vert.co=project(arc,anchor+vert.co)-loc
            obj.data.update()
        obj.location=loc
