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
cfg=read('polar')
guide=cfg['studio']
look=cfg['look']

root=Path('out/stages/polar').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'polar.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
s.render.fps=read("run")["hz"]

# Use the full-resolution export images, including tangent normals. Split
# the ambient/roughness/metal texture before using the green and blue lanes.
for mat in bpy.data.materials:
    if not mat.name.startswith('Polar '):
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
    else:
        bs.inputs['Roughness'].default_value=roughness
        mult=new('ShaderNodeMixRGB')
        mult.blend_type='MULTIPLY'
        mult.inputs[0].default_value=1
        link(pigment,mult.inputs[1])
        mult.inputs[2].default_value=(*colour,1)
        pigment=mult.outputs[0]
    link(pigment,bs.inputs['Base Color'])
    if name in ('Blue','Needle','Rime'):
        bs.inputs['Subsurface Weight'].default_value=look['scatter']
        bs.inputs['Subsurface Radius'].default_value=guide['radius']
        bs.inputs['Subsurface Scale'].default_value=guide['scale']
        bs.inputs['IOR'].default_value=guide['ior']
        link(pigment,bs.inputs['Emission Color'])
        bs.inputs['Emission Strength'].default_value=look['self'] if name=='Blue' else look['rime']
    if name in ('Spume','Plume'):
        # Match icePlume in inlet.slang. Grain modulates both the
        # scatter tint and coverage to break up the small powder lobes.
        point=new('ShaderNodeTexCoord').outputs['Object']
        drift=new('ShaderNodeTexNoise')
        drift.inputs['Scale'].default_value=1/look['vein']
        drift.inputs['Roughness'].default_value=look['grain']
        link(point,drift.inputs['Vector'])
        veil=new('ShaderNodeMath')
        veil.operation='MULTIPLY'
        veil.inputs[1].default_value=look['bubble']
        link(drift.outputs[0],veil.inputs[0])
        foam=new('ShaderNodeMixRGB')
        link(veil.outputs[0],foam.inputs[0])
        link(pigment,foam.inputs[1])
        foam.inputs[2].default_value=(*look['cap'],1)
        link(foam.outputs[0],bs.inputs['Base Color'])
        link(foam.outputs[0],bs.inputs['Emission Color'])
        link(veil.outputs[0],bs.inputs['Emission Strength'])
        coverage=new('ShaderNodeMath')
        coverage.operation='MULTIPLY_ADD'
        coverage.inputs[1].default_value=look['spray'] if name=='Spume' else look['bead']
        coverage.inputs[2].default_value=look['veil']
        link(drift.outputs[0],coverage.inputs[0])
        link(coverage.outputs[0],bs.inputs['Alpha'])
    if name=='Fjord':
        # Keep the roll of the inlet out of the ice reflections.
        bs.inputs['Roughness'].default_value=look['angle']
        waves=new('ShaderNodeTexNoise')
        waves.inputs['Scale'].default_value=1/look['period']
        waves.inputs['Roughness'].default_value=look['slip']
        link(new('ShaderNodeTexCoord').outputs['Object'],waves.inputs['Vector'])
        slopes=new('ShaderNodeBump')
        slopes.inputs['Distance'].default_value=look['wetSlope']
        link(waves.outputs[0],slopes.inputs['Height'])
        link(slopes.outputs[0],bs.inputs['Normal'])

s.world=bpy.data.worlds.new('Blue Passage')
if not s.world.node_tree:
    s.world.use_nodes=True
# Match the radiance used in the stage solve. Positive Y points along
# the road in Blender. In the renderer that same direction is -Z.
def atmosphere(world):
    cloud=cfg['cloud']
    source=Path('assets/stages/polar-sky.pack').read_bytes()
    mark,width,rows,checksum=struct.unpack_from('<4sIII',source)
    assert mark==b'BLU1' and width==cloud['width'] and rows*4==width
    assert zlib.crc32(source[16:])==checksum
    # BLU1 stores a square-root encoded upper hemisphere, from the horizon up.
    # Fill the missing lower hemisphere with the same ground return as GI.
    sky=bpy.data.images.new('Cove radiance',width,2*rows,float_buffer=True)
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
from poses import set_piece, smooth
from sweep import project, heading
from mathutils import Matrix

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
# Survey each camera in the running frame, then carry it around the bend.
def station(key):
    m,x,h,dx,dy,dz,f=guide['guides'][key]
    _,entry,deep,climb,exit,*_=cfg['sections']
    h+=cfg['kit']['drop']*(smooth(entry,deep,m)-smooth(climb,exit,m))
    model=bpy.data.cameras.new(key)
    model.lens=f
    model.clip_end=cfg['kit']['reach']*2
    camera=bpy.data.objects.new('Study '+key,model)
    s.collection.objects.link(camera)
    camera.location=project(cfg['arc'],(x,m,h))
    aim(camera,Matrix.Rotation(heading(cfg['arc'],m),3,'Z')@Vector((dx,dy,dz)))
    return camera


def portable(target):
    # The checked stage export stays independent of these Cycles nodes.
    # Pack the full-resolution maps and the radiance used by the world.
    for tex in bpy.data.images:
        if tex.name in ('Render Result','Viewer Node') or not tex.users:
            continue
        if tex.name=='Cove radiance':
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


# Only the inspection copy has camera cuts. Keep exact poses on the
# named frames and block out the movement between them for scrubbing.
s.frame_end=1+cfg['smoke']['ticks']-read('neva')['smoke']['ticks']
assert abs((s.frame_end-1)*guide['step']+guide['origin']-cfg['finish'])<guide['step']
marks={}
for key in keys:
    metres=guide['guides'][key][0]
    frame=1+round((metres-guide['origin'])/guide['step'])
    assert s.frame_start<=frame<=s.frame_end and frame not in marks
    marks[frame]=metres
    s.camera=station(key)
    if save:
        s.timeline_markers.new(key,frame=frame).camera=s.camera
    else:
        s.frame_set(frame)
        set_piece(s,cfg,read,metres)
        s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
        bpy.ops.render.render(write_still=True)

if save:
    frames=set(range(s.frame_start,s.frame_end,guide['stride']))|set(marks)|{s.frame_end}
    for frame in sorted(frames):
        s.frame_current=frame
        metres=marks.get(frame,min(cfg['finish'],guide['origin']+(frame-1)*guide['step']))
        set_piece(s,cfg,read,metres,True)
    portable(root/'Blue-Passage.blend')
