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
cfg=read('miami')
guide=cfg['studio']
root=Path('out/stages/miami').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'miami.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene

# Repeat the renderer's material response on the same meshes in the
# path tracer. Procedural normal detail uses world metres and fixed time.
def salt(bs,new,link,water):
    geo=new('ShaderNodeNewGeometry')
    tex=new('ShaderNodeTexNoise')
    link(geo.outputs['Position'],tex.inputs['Vector'])
    tex.inputs['Scale'].default_value=1/cfg['kit']['kerb']
    tex.inputs['Detail'].default_value=guide['bounces']
    tex.inputs['Roughness'].default_value=cfg['look']['storm']
    bump=new('ShaderNodeBump')
    bump.inputs['Distance'].default_value=cfg['kit']['joint']
    link(tex.outputs['Fac'],bump.inputs['Height'])
    if water:
        link(bs.inputs['Normal'].links[0].from_socket,bump.inputs['Normal'])
        bump.inputs['Strength'].default_value=cfg['look']['storm']/2
        bs.inputs['IOR'].default_value=read('daylight')['surface']['waterIndex']
        bs.inputs['Coat IOR'].default_value=bs.inputs['IOR'].default_value
        bs.inputs['Coat Roughness'].default_value=cfg['squares']['Ripples'][-2]
        link(bump.outputs['Normal'],bs.inputs['Coat Normal'])
    else:
        # A ragged, translucent edge where aerated water breaks up.
        density=new('ShaderNodeMapRange')
        link(tex.outputs['Fac'],density.inputs['Value'])
        density.inputs['From Min'].default_value=(1-cfg['look']['storm'])/2
        density.inputs['From Max'].default_value=cfg['look']['storm']
        link(density.outputs['Result'],bs.inputs['Alpha'])
        bs.inputs['Transmission Weight'].default_value=cfg['look']['storm']
        bs.inputs['IOR'].default_value=read('daylight')['surface']['waterIndex']
    link(bump.outputs['Normal'],bs.inputs['Normal'])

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

    if name in ['Sea','Foam']:
        salt(bs,new,link,name=='Sea')

sun=Vector(guide['directions']).normalized()
s.world=bpy.data.worlds.new('Atlantic morning')
if not s.world.node_tree:
    s.world.use_nodes=True
# Match the radiance used in the stage solve. Positive Y points along
# the promenade in Blender. In the renderer that same direction is -Z.
def atmosphere(world):
    cloud=cfg['cloud']
    source=Path('assets/stages/miami-sky.pack').read_bytes()
    mark,width,rows,checksum=struct.unpack_from('<4sIII',source)
    assert mark==b'SQL1' and width==cloud['width'] and rows*4==width
    assert zlib.crc32(source[16:])==checksum
    # SQL1 stores a linear upper hemisphere, from the horizon up.
    # Fill the missing lower hemisphere with the same wet return as GI.
    sky=bpy.data.images.new('Atlantic radiance',width,2*rows,float_buffer=True)
    sky.colorspace_settings.name='Non-Color'
    rgba=np.empty((rows*2,width,4),dtype=np.float32)
    rgba[:rows,:,:3]=cloud['wet']
    rgba[rows:]=np.frombuffer(source,dtype=np.uint8,offset=16).reshape(rows,width,4)*(cloud['gain']/255)
    # Extend the marine horizon down to the edge of the finite set.
    # The number of rows follows the steepest sight line beyond the
    # water geometry. Leave the return underneath at the GI level.
    maxeye=max(v[0][2] for k,v in guide['guides'].items() if k!='_source')
    span=int(rows*2/pi*maxeye/cfg['kit']['deep'])+1
    t=np.linspace(0,1,span,dtype=np.float32)[:,None,None]
    rim=np.array(cfg['look']['skyline'],np.float32)
    rgba[rows-span:rows,:,:3]=np.array(cloud['wet'])*(1-t)+t*(rim*(1-t)+rgba[rows,:,:3]*t)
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
light.data.energy=guide['power']
light.data.angle=radians(guide['sunRadius']*2)
aim(light,-sun)
s.render.engine='CYCLES'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.cycles.use_denoising=True
s.cycles.max_bounces=guide['bounces']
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
    eye,point,lens=guide['guides'][key]
    model=bpy.data.cameras.new(key)
    model.lens=lens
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
        if tex.name=='Atlantic radiance':
            tex.file_format='OPEN_EXR'
            tex.filepath_raw='//Atlantic-radiance.exr'
        tex.pack()
        assert tex.packed_file,tex.name
        tex.filepath_raw='//'+Path(tex.filepath_raw).name
        tex.packed_files[0].filepath=tex.filepath_raw
    s.render.filepath='//review/'
    s.frame_end=len(keys)
    s.frame_set(keys.index('eye')+1 if 'eye' in keys else s.frame_start)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='VERTEX'
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True,relative_remap=False)


for index,key in enumerate(keys,1):
    s.camera=station(key)
    if save:
        s.timeline_markers.new(key,frame=index).camera=s.camera
        continue
    s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
    bpy.ops.render.render(write_still=True)

if save:
    portable(root/'Riptide-Radio.blend')
