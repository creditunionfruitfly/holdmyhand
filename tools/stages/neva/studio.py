"""Cycles inspection of the same vertex colours, UVs and maps used in the pack."""
from pathlib import Path
import json
import sys
from math import pi, radians
import struct
import zlib
import numpy as np
import bpy
from mathutils import Vector

read=lambda name:json.loads(Path('data',name+'.json').read_text())
cfg=read('neva')
guide=cfg['studio']
root=Path('out/stages/neva').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'neva.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
s.render.fps=read("run")["hz"]

# Use the full-resolution export images, including tangent normals. Split
# the ambient/roughness/metal texture before using the green and blue lanes.
for mat in bpy.data.materials:
    if not mat.name.startswith('Neva '):
        continue
    name=mat.name.split(' ')[1]
    square,colour,emission,roughness,double=cfg['palette'][name]
    tree=mat.node_tree
    bs=tree.nodes.get('Principled BSDF')
    new=tree.nodes.new
    link=tree.links.new
    pigment=new('ShaderNodeVertexColor')
    pigment.layer_name='Patina'
    pigment=pigment.outputs[0]
    if square:
        def load(key):
            texture=new('ShaderNodeTexImage')
            texture.image=bpy.data.images.load(str(root/(square+'-'+key+'.png')),check_existing=True)
            if key!='colour':
                texture.image.colorspace_settings.name='Non-Color'
            return texture.outputs[0]
        mult=new('ShaderNodeMixRGB')
        mult.blend_type='MULTIPLY'
        mult.inputs[0].default_value=1
        link(pigment,mult.inputs[1])
        link(load('colour'),mult.inputs[2])
        pigment=mult.outputs[0]
        normal=new('ShaderNodeNormalMap')
        link(load('normal'),normal.inputs['Color'])
        link(normal.outputs[0],bs.inputs['Normal'])
        channels=new('ShaderNodeSeparateColor')
        link(load('arm'),channels.inputs[0])
        link(channels.outputs[1],bs.inputs['Roughness'])
        link(channels.outputs[2],bs.inputs['Metallic'])
    if not square:
        mult=new('ShaderNodeMixRGB')
        mult.blend_type='MULTIPLY'
        mult.inputs[0].default_value=1
        link(pigment,mult.inputs[1])
        mult.inputs[2].default_value=(*colour,1)
        pigment=mult.outputs[0]
    link(pigment,bs.inputs['Base Color'])
    if emission:
        heat=pigment
        if name=='Core':
            # The in-game core squares its vertex tint, preserving dark
            # material between the hot fractures (beauty.slang).
            fire=new('ShaderNodeVectorMath')
            fire.operation='MULTIPLY'
            link(pigment,fire.inputs[0])
            link(pigment,fire.inputs[1])
            heat=fire.outputs[0]
        link(heat,bs.inputs['Emission Color'])

    if name in ('Foam','Wake'):
        # The thin, aerated sheets have sky return behind them in the
        # player. Carry the return across the folds using nevaFoam's rim.
        look=cfg['look']
        rim=new('ShaderNodeFresnel')
        rim.inputs[0].default_value=read('daylight')['surface']['waterIndex']
        back=new('ShaderNodeMixRGB')
        link(rim.outputs[0],back.inputs[0])
        back.inputs[1].default_value=(*cfg['glints']['spray'],1)
        back.inputs[2].default_value=(*[a+b for a,b in zip(look['ribbon'],look['fog'])],1)
        glow=new('ShaderNodeVectorMath')
        glow.operation='MULTIPLY'
        link(pigment,glow.inputs[0])
        link(back.outputs[0],glow.inputs[1])
        link(glow.outputs[0],bs.inputs['Emission Color'])
        bs.inputs['Emission Strength'].default_value=look['fill']

    if name=='River':
        look=cfg['look']
        uv=new('ShaderNodeTexCoord')
        mapping=new('ShaderNodeMapping')
        mapping.inputs['Scale'].default_value=(look['undulate'],1,1)
        noise=new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=1/look['period']
        bump=new('ShaderNodeBump')
        bump.inputs['Distance'].default_value=look['ripple']
        bump.inputs['Strength'].default_value=look['shine']
        link(uv.outputs['Object'],mapping.inputs[0])
        link(mapping.outputs[0],noise.inputs[0])
        link(noise.outputs['Fac'],bump.inputs['Height'])
        link(bump.outputs[0],bs.inputs['Normal'])
        bs.inputs['Roughness'].default_value=look['back']


# Apply each return to the same faces as src/render/gi/lamps.hpp.
def accent(group,material):
    if material=='Lamp': return 'amber'
    if material=='Pane': return 'honey'
    if material=='Pearl': return 'truss' if group in ('Span','Leaf') else 'pale'
    if group=='Leaf' and material=='Core': return 'beacon'
    if group in ('Span','Leaf'):
        if material in ('Enamel','Metal'): return 'upright' if group=='Leaf' else 'arch'
        if material in ('Rose','Stone'): return 'blade'
    if group in ('Seat','FixedSeat','Abut') and material=='Rose': return 'plinth'
    if group=='Skyline' and material in ('Gilt','Stucco'): return 'bell'
    if group=='Rostrum': return 'rust'
    if group in ('Portico','Pavilion','Exchange','Frieze','Relief','Palace'):
        if material not in ('Glass','Metal'): return 'port'


copies={}
for obj in list(s.objects):
    group=obj.name.split('-')[0]
    for slot in obj.material_slots:
        base=slot.material
        colour=accent(group,base.name.split(' ')[1])
        if not colour: continue
        tag=(base.name,colour)
        if tag not in copies:
            mat=base.copy()
            mat.name=base.name+' • '+colour
            tree=mat.node_tree
            bs=tree.nodes.get('Principled BSDF')
            glow=tree.nodes.new('ShaderNodeMixRGB')
            glow.blend_type='MULTIPLY'
            glow.inputs[0].default_value=1
            tree.links.new(bs.inputs['Base Color'].links[0].from_socket,glow.inputs[1])
            glow.inputs[2].default_value=(*cfg['facade'][colour],1)
            tree.links.new(glow.outputs[0],bs.inputs['Emission Color'])
            bs.inputs['Emission Strength'].default_value=1
            copies[tag]=mat
        slot.link='OBJECT'
        slot.material=copies[tag]

# Fill the lanes immediately beneath the carriage lenses. Use the emitting
# vertices for the centre so both sides follow the cast bracket.
for obj in list(s.objects):
    if not obj.name.startswith('Lamp-'): continue
    mesh=obj.data
    lamp=next(i for i,m in enumerate(mesh.materials) if m.name=='Neva Lamp')
    points={i for p in mesh.polygons if p.material_index==lamp for i in p.vertices}
    point=sum((mesh.vertices[i].co for i in points),Vector())/len(points)
    light=bpy.data.lights.new(obj.name+' globe','POINT')
    light.color=cfg['look']['warm']
    light.energy=4*pi*cfg['look']['cast']
    light.shadow_soft_size=cfg['quay']['globe']
    source=bpy.data.objects.new(light.name,light)
    s.collection.objects.link(source)
    source.location=obj.matrix_world@point

s.world=bpy.data.worlds.new('White Night')
if not s.world.node_tree:
    s.world.use_nodes=True
# Match the radiance used in the stage solve. Positive Y points along
# the road in Blender. In the renderer that same direction is -Z.
def atmosphere(world):
    cloud=cfg['cloud']
    source=Path('assets/stages/neva-sky.pack').read_bytes()
    mark,width,rows,checksum=struct.unpack_from('<4sIII',source)
    assert mark==b'WHN1' and width==cloud['width'] and rows*4==width
    assert zlib.crc32(source[16:])==checksum
    # WHN1 stores a square-root encoded upper hemisphere, from the horizon up.
    # Fill the missing lower hemisphere with the same ground return as GI.
    sky=bpy.data.images.new('Quay radiance',width,2*rows,float_buffer=True)
    sky.colorspace_settings.name='Non-Color'
    rgba=np.empty((rows*2,width,4),dtype=np.float32)
    rgba[:rows,:,:3]=cloud['wet']
    rgba[rows:]=np.frombuffer(source,dtype=np.uint8,offset=16).reshape(rows,width,4)/np.float32(255)
    rgba[rows:]**=2
    rgba[rows:]*=cloud['gain']
    rgba[:,:,3]=1
    sky.pixels.foreach_set(rgba.ravel())
    sky.update()
    graph=world.node_tree
    env=graph.nodes.new('ShaderNodeTexEnvironment')
    env.image=sky
    orient=graph.nodes.new('ShaderNodeMapping')
    orient.inputs['Rotation'].default_value[2]=-pi/2
    tex=graph.nodes.new('ShaderNodeTexCoord')
    graph.links.new(tex.outputs['Generated'],orient.inputs['Vector'])
    graph.links.new(orient.outputs['Vector'],env.inputs['Vector'])
    background=graph.nodes.get('Background')
    # Carry the ambient pool into diffuse-side samples without lifting
    # exposure on the background, specular or transmission rays.
    path=graph.nodes.new('ShaderNodeLightPath')
    fill=graph.nodes.new('ShaderNodeMixRGB')
    fill.blend_type='ADD'
    fill.inputs[2].default_value=(*[a*cfg['look']['fill'] for a in cfg['look']['fog']],1)
    graph.links.new(path.outputs['Is Diffuse Ray'],fill.inputs[0])
    graph.links.new(env.outputs['Color'],fill.inputs[1])
    graph.links.new(fill.outputs[0],background.inputs[0])
    background.inputs[1].default_value=guide['sky']

atmosphere(s.world)
def aim(o,direction):
    o.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()

bpy.ops.object.light_add(type='SUN')
light=bpy.context.object
energy=cfg['field']['direct']
light.data.energy=max(energy)
light.data.color=Vector(energy)/max(energy)
light.data.angle=radians(guide['soft'])
x,y,z=cfg['field']['sun']
sun=Vector((x,-z,y))
aim(light,-sun)
s.render.engine='CYCLES'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.cycles.use_denoising=True
s.cycles.use_adaptive_sampling=False
s.cycles.max_bounces=guide['bounces']
# Ray through all guide meshes, including the folds of the first plume.
s.cycles.transparent_max_bounces=cfg['kit']['divisions']
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from poses import set_piece

s.render.image_settings.file_format='PNG'
s.render.resolution_percentage=100

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
proof='--proof' in args
save='--save' in args
keys=[k for k in args if k not in ('--proof','--save')] or [k for k in guide['guides'] if k!='_source']
s.cycles.samples=guide['passes']//8 if proof else guide['passes']
ratio=guide['ratio']/(2 if proof else 1)
view=read('stages')['view']
s.render.resolution_x=round(view['width']*ratio)
s.render.resolution_y=round(view['height']*ratio)
# Use named cameras as reproducible inspection stations. In the saved
# study the timeline markers switch cameras, without changing the run.
def station(key):
    eye,point,lens,frame,metres=guide['guides'][key]
    model=bpy.data.cameras.new(key)
    model.lens=lens
    model.clip_end=cfg['kit']['reach']*2
    camera=bpy.data.objects.new('Study '+key,model)
    s.collection.objects.link(camera)
    camera.location=eye
    aim(camera,Vector(point)-Vector(eye))
    return camera


def portable(target):
    # The checked stage export stays independent of these Cycles nodes.
    # Pack the full-resolution maps and the radiance used by the world.
    for tex in bpy.data.images:
        if tex.name in ('Render Result','Viewer Node') or not tex.users:
            continue
        if tex.name=='Quay radiance':
            tex.file_format='OPEN_EXR'
            tex.filepath_raw='//'+tex.name.replace(' ','-')+'.exr'
        tex.pack()
        assert tex.packed_file,tex.name
        tex.filepath_raw='//'+Path(tex.filepath_raw).name
        tex.packed_files[0].filepath=tex.filepath_raw
    s.render.filepath='//review/'
    assert not any(o.library for o in bpy.data.objects)
    assert len(set(m.frame for m in s.timeline_markers))==len(keys)
    first=min(s.timeline_markers,key=lambda m:m.frame)
    s.frame_set(first.frame)
    s.camera=first.camera
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='VERTEX'
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True,relative_remap=False)


for key in keys:
    index,metres=guide['guides'][key][-2:]
    assert s.frame_start<=index<=s.frame_end
    s.frame_set(index)
    set_piece(s,cfg,read,metres,save)
    s.camera=station(key)
    if save:
        s.timeline_markers.new(key,frame=index).camera=s.camera
        continue
    s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
    bpy.ops.render.render(write_still=True)

if save:
    portable(root/'White-Night.blend')
