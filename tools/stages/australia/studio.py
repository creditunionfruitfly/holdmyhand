"""Cycles inspection of the same vertex colours, UVs and maps used in the pack."""
from pathlib import Path
import json
import sys
from math import pi
import struct
import zlib
import numpy as np
import bpy
from mathutils import Vector

read=lambda name:json.loads(Path('data',name+'.json').read_text())
cfg=read('australia')
guide=cfg['studio']
root=Path('out/stages/australia').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'australia.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene

# Load the two intact takes, including original skin weights. Each
# clip runs on its own clock in the player. Both begin at frame one here.
traps=read('hazards')['australia']
mobs=[(y,x) for k,y,x in traps['crossings'] if k=='mob']
assert len(mobs)==len(cfg['hop']['mobs'])
s.render.fps=read('run')['hz']
s.frame_start=1
s.frame_end=1+max(d+n*cfg['hop']['ticks'] for group in cfg['hop']['mobs']
                  for *_,d,n in group)+cfg['hop']['planted']+cfg['hop']['hold']
for (y,x),side in zip(mobs,('east','west'),strict=True):
    with bpy.data.libraries.load(str(root/('mob-'+side+'.blend')),link=False) as (src,dst):
        dst.objects=src.objects
    rig,=[o for o in dst.objects if o.type=='ARMATURE']
    assert rig.animation_data.action and not rig.library
    for o in dst.objects:
        if o==rig or o.parent==rig:
            s.collection.objects.link(o)
    rig.location=(x,y,0)
    rig.rotation_euler.z=pi/2 if x>0 else -pi/2
    rig.hide_render=True

# Use the full-resolution export images, including tangent normals. Split
# the ambient/roughness/metal texture before using the green and blue lanes.
for mat in bpy.data.materials:
    if mat.name.startswith('Mob ') and not mat.name.startswith('Mob Fur'):
        tree=mat.node_tree
        bs=tree.nodes.get('Principled BSDF')
        coat=tree.nodes.new('ShaderNodeVertexColor')
        coat.layer_name='Patina'
        tree.links.new(coat.outputs[0],bs.inputs['Base Color'])
        continue
    if not mat.name.startswith(('Ember ','Mob Fur')):
        continue
    name='Coat' if mat.name.startswith('Mob Fur') else mat.name.split(' ')[1]
    square,_,emission,_,_=cfg['palette'][name]
    tree=mat.node_tree
    bs=tree.nodes.get('Principled BSDF')
    new=tree.nodes.new
    link=tree.links.new
    pigment=new('ShaderNodeVertexColor')
    pigment.layer_name='Patina'
    pigment=pigment.outputs[0]
    if mat.name.startswith('Mob Fur'):
        bs.inputs['Sheen Weight'].default_value=cfg['combustion']['nap']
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
    link(pigment,bs.inputs['Base Color'])
    if emission:
        link(pigment,bs.inputs['Emission Color'])


# The sun and packed smoke come from the same field as the baked probes.
x,z,y=cfg['field']['sun']
sun=Vector((x,-y,z)).normalized()
s.world=bpy.data.worlds.new('Ember Creek sky')
if not s.world.node_tree:
    s.world.use_nodes=True
# Match the radiance used in the stage solve. Positive Y points along
# the road in Blender. In the renderer that same direction is -Z.
def atmosphere(world):
    cloud=cfg['cloud']
    source=Path('assets/stages/australia-sky.pack').read_bytes()
    mark,width,rows,checksum=struct.unpack_from('<4sIII',source)
    assert mark==b'SMK1' and width==cloud['width'] and rows*4==width
    assert zlib.crc32(source[16:])==checksum
    # SMK1 stores a square-root encoded upper hemisphere, from the horizon up.
    # Fill the missing lower hemisphere with the same ground return as GI.
    sky=bpy.data.images.new('Inland radiance',width,2*rows,float_buffer=True)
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
    graph.links.new(env.outputs['Color'],background.inputs[0])
    background.inputs[1].default_value=guide['sky']

atmosphere(s.world)
def aim(o,direction):
    o.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()

bpy.ops.object.light_add(type='SUN')
light=bpy.context.object
energy=cfg['field']['direct']
light.data.energy=max(energy)
light.data.color=Vector(energy)/max(energy)
light.data.angle=cfg['solar']['spread']*2
aim(light,-sun)
s.render.engine='CYCLES'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.cycles.use_denoising=True
s.cycles.use_adaptive_sampling=False
s.cycles.max_bounces=guide['bounces']
# Ray through all guide meshes, including the folds behind the first bed.
s.cycles.transparent_max_bounces=cfg['kit']['divisions']
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
import flarestudy
flarestudy.draw(cfg,read)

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
    eye,point,lens,frame=guide['guides'][key]
    model=bpy.data.cameras.new(key)
    model.lens=lens
    model.clip_end=cfg['kit']['plain']*2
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
        if tex.name=='Inland radiance' or tex.name.startswith('Plume-'):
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
    index=guide['guides'][key][-1]
    assert s.frame_start<=index<=s.frame_end
    s.frame_set(index)
    s.camera=station(key)
    if save:
        s.timeline_markers.new(key,frame=index).camera=s.camera
        continue
    s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
    bpy.ops.render.render(write_still=True)

if save:
    portable(root/'Ember-Creek.blend')
