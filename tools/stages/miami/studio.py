"""Cycles inspection of the same vertex colours, UVs and maps used in the pack."""
from pathlib import Path
import json
import sys
from math import atan2, asin, radians
import bpy
from mathutils import Vector

read=lambda name:json.loads(Path('data',name+'.json').read_text())
cfg=read('miami')
guide=cfg['studio']
root=Path('out/stages/miami').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'miami.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene

# Use the full-resolution export images, including tangent normals. Split
# the ambient/roughness/metal texture before using the green and blue lanes.
for mat in bpy.data.materials:
    if not mat.name.startswith('Tide '):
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
    link(pigment,bs.inputs['Base Color'])
    if emission:
        link(pigment,bs.inputs['Emission Color'])
    if name in ['Glass','Sea','Enamel']:
        bs.inputs['Coat Weight'].default_value=1-roughness if not square else 1

sun=Vector(guide['directions']).normalized()
s.world=bpy.data.worlds.new('Atlantic morning')
s.world.use_nodes=True
t=s.world.node_tree
sky=t.nodes.new('ShaderNodeTexSky')
sky.sun_disc=False
sky.sun_elevation=asin(sun.z)
sky.sun_rotation=atan2(sun.x,sun.y)
background=t.nodes.get('Background')
t.links.new(sky.outputs[0],background.inputs[0])
background.inputs[1].default_value=guide['sky']
def aim(o,direction):
    o.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()

bpy.ops.object.light_add(type='SUN')
light=bpy.context.object
light.data.energy=guide['power']
light.data.angle=radians(guide['sunRadius']*2)
aim(light,-sun)
bpy.ops.object.camera_add()
s.camera=bpy.context.object
s.render.engine='CYCLES'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.cycles.use_denoising=True
s.cycles.max_bounces=guide['bounces']
s.render.image_settings.file_format='PNG'
s.render.resolution_percentage=100

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
proof='--proof' in args
keys=[k for k in args if k!='--proof'] or [k for k in guide['guides'] if k!='_source']
s.cycles.samples=guide['passes']//8 if proof else guide['passes']
ratio=guide['ratio']/(2 if proof else 1)
view=read('stages')['view']
s.render.resolution_x=round(view['width']*ratio)
s.render.resolution_y=round(view['height']*ratio)
for key in keys:
    eye,point,lens=guide['guides'][key]
    s.camera.location=eye
    s.camera.data.lens=lens
    aim(s.camera,Vector(point)-Vector(eye))
    s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
    bpy.ops.render.render(write_still=True)
