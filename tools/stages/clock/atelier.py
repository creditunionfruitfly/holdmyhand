"""Build reusable mesh primitives in Blender. X right, Y down-course, Z up."""
import json
from pathlib import Path
from contextlib import contextmanager
from math import pi, tau, cos, sin
import random
import bpy
from mathutils import Vector, Matrix

def read(key):
    return json.loads(Path('data', key+'.json').read_text())

world, stage, finish = map(read, ['world','stages','temple'])
traps = read('hazards')['temple']
course = traps['crossings']
chunk = stage['chunk_m']
bay = chunk / world['bays']
width = read('gi')['quay']['settsWidth']
river = read('paris')['set']['water']
kerb = stage['blockout']['kerb']
seed = read('run')['seed']
out = Path('out/stages/clock')
palette = finish['palette']
solid = finish['kit']
materials = {}
meshes = {}


asset = 'temple'

def init(key='temple'):
    global asset, finish, traps, course, palette, solid, out
    title, prefix, folder = {
        'temple': ('The Flood Clock', 'Clock ', 'clock'),
        'sahara': ('The Salt Road', 'Salt ', 'sahara'),
        'flight': ('The Long Way Home', 'Flight ', 'flight'),
        'polar': ('Blue Passage', 'Polar ', 'polar'),
        'neva': ('White Night', 'Neva ', 'neva'),
        'australia': ('Ember Creek', 'Ember ', 'australia'),
        'miami': ('Riptide Radio', 'Tide ', 'miami'),
        'tokyo': ('Electric Rain', 'Rain ', 'tokyo')
    }[key]
    asset = key
    finish, traps = read(key), read('hazards')[key]
    course, palette, solid = traps['crossings'], finish['palette'], finish['kit']
    out = Path('out/stages',folder)
    materials.clear()
    meshes.clear()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.name = title
    random.seed(seed)
    for name,spec in palette.items():
        if name=='_source':
            continue
        square, colour, emit, roughness, double = spec
        mat = bpy.data.materials.new(prefix+name)
        mat.use_backface_culling = not double
        mat.use_nodes = True
        bs = mat.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value = (*colour,1)
        bs.inputs['Roughness'].default_value = roughness
        if name=='Metal':
            bs.inputs['Metallic'].default_value = 1
        if emit:
            bs.inputs['Emission Color'].default_value = (*colour,1)
            bs.inputs['Emission Strength'].default_value = emit
        if square:
            mat['square'] = square
        materials[name] = mat


class Form:
    def __init__(self):
        self.verts = []
        self.sides = []
        self.tint = {}
        self.labels = []
        self.transform = Matrix.Identity(4)

    def poly(self, verts, faces, material, tint=1, smooth=False):
        base = len(self.verts)
        self.verts.extend(self.transform @ Vector(v) for v in verts)
        rgb = (tint,)*3 if isinstance(tint,(int,float)) else tint
        if callable(tint):
            self.tint.update((base+i, tint(i)) for i in range(len(verts)))
        for f in faces:
            self.sides.append(tuple(base+i for i in f))
            self.labels.append((material,rgb,smooth))

    def loft(self, rings, mat, tint=1, cap=True, smooth=False, inverse=False):
        n = len(rings[0])
        verts = [v for ring in rings for v in ring]
        quads = [(a+i,a+(i+1)%n,a+(i+1)%n+n,a+i+n)
                 for a in range(0,len(verts)-n,n) for i in range(n)]
        if inverse:
            quads = [q[::-1] for q in quads]
        self.poly(verts, quads, mat, tint, smooth)
        if cap:
            for layer in (rings[0][::-1],rings[-1]):
                self.poly(layer,[range(n)],mat,tint)

    def box(self, mat, centre, size, bevel=0, tint=1, yaw=0):
        x,y,z = centre
        w,d,h = (v/2 for v in size)
        if not min(w,d,h)>0:
            raise ValueError((mat,size))
        def rotate(a,b,c):
            return x+a*cos(yaw)-b*sin(yaw),y+b*cos(yaw)+a*sin(yaw),z+c
        if bevel<=0:
            self.loft([[rotate(a*w,b*d,u*h) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]]
                       for u in (-1,1)],mat,tint)
            return
        e = min(bevel,min(w,d,h)/2)
        def ring(level,inset):
            a,b=w-inset,d-inset
            rim=e*(2**.5-1) if inset else e
            return [rotate(i,j,level) for i,j in [
                (-a+rim,-b),(a-rim,-b),(a,-b+rim),(a,b-rim),
                (a-rim,b),(-a+rim,b),(-a,b-rim),(-a,-b+rim)]]
        self.loft([ring(-h,e),ring(-h+e,0),ring(h-e,0),ring(h,e)],mat,tint)

    def bar(self, mat, a, b, r, tint=1, end=None, sides=None, smooth=True):
        v = Vector(b)-Vector(a)
        basis = v.to_track_quat('Z','Y').to_matrix()
        n = sides or solid['shaftSides']
        def ring(c, radius):
            return [Vector(c)+basis@Vector((cos(i*tau/n)*radius,sin(i*tau/n)*radius,0))
                    for i in range(n)]
        self.loft([ring(a,r),ring(b,end if end is not None else r)],mat,tint,smooth=smooth)

    def arch(self, mat, centre, outer, inner, depth, start=0, stop=tau, steps=None, tint=1):
        # Voussoirs and the clockwork share one local section. Each
        # winding follows the outward normal of its own arc.
        x,y,z = centre
        steps = steps or solid['divisions']
        verts = []
        for i in range(steps+1):
            t = start+(stop-start)*i/steps
            for r,k in [(outer,-1),(inner,-1),(inner,1),(outer,1)]:
                verts.append((x+cos(t)*r,y+k*depth/2,z+sin(t)*r))
        faces=[]
        for i in range(steps):
            for j in range(4):
                p,q = i*4+j,i*4+(j+1)%4
                faces.append((p,p+4,q+4,q))
        if stop-start<tau:
            faces.extend([(0,1,2,3), tuple(range(steps*4+3,steps*4-1,-1))])
        self.poly(verts,faces,mat,tint)

    @contextmanager
    def at(self,where,yaw=0,pitch=0,roll=0):
        save=self.transform
        self.transform=(save@Matrix.Translation(where)@Matrix.Rotation(yaw,4,'Z')
                        @Matrix.Rotation(pitch,4,'X')@Matrix.Rotation(roll,4,'Y'))
        try:
            yield
        finally:
            self.transform=save

    def quad(self,material,centre,w,h,t=1):
        x,y,z=centre
        self.poly([(x+a*w/2,y,z+b*h/2) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],
                  [[0,1,2,3]],material,t)

    def oval(self,material,centre,size,t=1,n=None,m=None):
        n=n or solid['shaftSides']
        m=m or n//2
        x,y,z=centre
        a,b,c=size
        rings=[]
        # Two short cap fans avoid the duplicated vertices of a UV sphere.
        for j in range(1,m):
            lat=(j/m-.5)*pi
            rings.append([(x+a*cos(lat)*cos(i*tau/n),y+b*cos(lat)*sin(i*tau/n),z+c*sin(lat)) for i in range(n)])
        self.loft(rings,material,t,cap=False,smooth=True)
        for sign,base in [(-1,rings[0][::-1]),(1,rings[-1])]:
            self.poly([*base,(x,y,z+sign*c)],[(i,(i+1)%n,n) for i in range(n)],material,t,True)

    def pipe(self,mat,points,r,t=1,n=None):
        for a,b in zip(points,points[1:]):
            self.bar(mat,a,b,r,t,sides=n)

    def make(self, name):
        if not self.verts:
            raise ValueError('Empty mesh '+name)
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.verts,[],self.sides)
        assert not mesh.validate(), name
        mesh.update()
        layer = mesh.uv_layers.new(name='Stone')
        colours = mesh.color_attributes.new('Patina','FLOAT_COLOR','CORNER')
        mats = {}
        for face, (mat,tint,smooth) in zip(mesh.polygons,self.labels,strict=True):
            if mat not in mats:
                mats[mat] = len(mats)
                mesh.materials.append(materials[mat])
            face.material_index = mats[mat]
            face.use_smooth = smooth
            # Stable metric UVs on the dominant surface plane. The normal
            # map's tangent is built after the UV seams are split.
            n = face.normal
            axis = max(range(3),key=lambda j:abs(n[j]))
            a,b = ((1,2),(0,2),(0,1))[axis]
            surface = palette[mat][0]
            period = finish['squares'][surface][1] if surface else bay
            for j in face.loop_indices:
                p = self.verts[mesh.loops[j].vertex_index]
                layer.data[j].uv = p[a]/period,p[b]/period
                colours.data[j].color = (*self.tint.get(mesh.loops[j].vertex_index, tint),1)
        mesh.color_attributes.active_color_index=0
        meshes[name]=mesh
        return name


def place(key, name, pos=(0,0,0), turn=0, scale=(1,1,1)):
    obj = bpy.data.objects.new(name,meshes[key])
    bpy.context.collection.objects.link(obj)
    obj.location = pos
    obj.rotation_euler[2] = turn
    obj.scale = scale
    assert obj.name==name, name
    return obj


def save():
    out.mkdir(exist_ok=True,parents=True)
    bpy.context.view_layer.update()
    for obj in bpy.context.scene.objects:
        assert obj.matrix_world.determinant()>0 and obj.parent is None
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(asset+'.blend')),compress=True)
    bpy.ops.export_scene.gltf(
        filepath=str(out/(asset+'.glb')),export_format='GLB',export_yup=True,
        export_vertex_color='ACTIVE',export_active_vertex_color_when_no_material=True,
        export_texcoords=True,export_extras=True,export_animations=False)
