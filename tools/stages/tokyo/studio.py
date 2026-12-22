"""Path-traced district and editable twelve-person crossing, Blender 5."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import json
import bpy
from mathutils import Vector
import timeline

read=lambda name:json.loads(Path('data',name+'.json').read_text())
cfg=read('tokyo')
guide=cfg['studio']
root=Path('out/stages/tokyo').resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'tokyo.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
positions=timeline.stage(root,s)
kit,look,field=cfg['kit'],cfg['look'],cfg['field']
span=look['bay']

for mat in bpy.data.materials:
    if not mat.users or not mat.name.startswith(('Rain ','Cross ')):
        continue
    name=mat.name.split(' ')[1].split('.')[0]
    square=mat.get('square')
    tree=mat.node_tree
    bs=tree.nodes.get('Principled BSDF')
    new=tree.nodes.new
    link=tree.links.new
    attr=new('ShaderNodeVertexColor')
    attr.layer_name='Patina'
    pigment=new('ShaderNodeMixRGB')
    pigment.blend_type='MULTIPLY'
    pigment.inputs[0].default_value=1
    pigment.inputs[1].default_value=bs.inputs['Base Color'].default_value
    link(attr.outputs[0],pigment.inputs[2])
    if square:
        def load(key):
            texture=new('ShaderNodeTexImage')
            texture.image=bpy.data.images.load(str(root/(square+'-'+key+'.png')),check_existing=True)
            if key!='colour':
                texture.image.colorspace_settings.name='Non-Color'
            return texture.outputs[0]
        link(load('colour'),pigment.inputs[1])
        normal=new('ShaderNodeNormalMap')
        link(load('normal'),normal.inputs['Color'])
        link(normal.outputs[0],bs.inputs['Normal'])
        channels=new('ShaderNodeSeparateColor')
        link(load('arm'),channels.inputs[0])
        link(channels.outputs[1],bs.inputs['Roughness'])
        link(channels.outputs[2],bs.inputs['Metallic'])
    link(pigment.outputs[0],bs.inputs['Base Color'])
    if bs.inputs['Emission Strength'].default_value:
        link(pigment.outputs[0],bs.inputs['Emission Color'])
        bs.inputs['Emission Strength'].default_value*=guide['emissive']
    if name in ('Rain','Paint','Glass','Wet','Walk','Cabinet'):
        bs.inputs['Coat Weight'].default_value=1 if square=='Rain' else look['fillLevel']
        bs.inputs['Coat Roughness'].default_value=guide['wet']
        if square:
            link(normal.outputs[0],bs.inputs['Coat Normal'])

def aim(obj,direction):
    obj.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()


def lamp(kind,point,energy,colour,direction,size=None):
    light=bpy.data.lights.new('Street light',kind)
    light.energy=energy
    light.color=colour
    if size:
        light.shape='RECTANGLE'
        light.size,light.size_y=size
    obj=bpy.data.objects.new('Street light',light)
    group.objects.link(obj)
    obj.location=point
    aim(obj,Vector(direction))
    return obj


def blue_hour():
    s.world=bpy.data.worlds.new('Electric Rain')
    if not s.world.node_tree:
        s.world.use_nodes=True
    tree=s.world.node_tree
    new=tree.nodes.new
    link=tree.links.new
    tex=new('ShaderNodeTexCoord')
    parts=new('ShaderNodeSeparateXYZ')
    link(tex.outputs['Generated'],parts.inputs[0])
    sky=new('ShaderNodeMixRGB')
    edge=new('ShaderNodeMapRange')
    edge.inputs['To Max'].default_value=0
    edge.inputs['To Min'].default_value=1
    link(parts.outputs[2],edge.inputs[0])
    power=new('ShaderNodeMath')
    power.operation='POWER'
    power.inputs[1].default_value=4  # citySky in shaders/tokyo.slang
    link(edge.outputs[0],power.inputs[0])
    link(power.outputs[0],sky.inputs[0])
    sky.inputs[1].default_value=(*field['skyTop'],1)
    sky.inputs[2].default_value=(*field['skyBase'],1)
    link(sky.outputs[0],tree.nodes['Background'].inputs[0])
    x,y,z=field['sun']
    strength=max(field['direct'])
    lamp('SUN',(0,kit['ground'],kit['roof']),strength,
         [v/strength for v in field['direct']],(-x,z,-y))
    for shop in list(s.objects):
        if not shop.name.startswith(('Unit-','Station-','Arcade-')):
            continue
        key='cream' if any(k in shop.name for k in ('Noodles','Roast','Toys')) else 'white'
        point=shop.matrix_world@Vector((0,-cfg['late']['projection']/2,cfg['late']['hatch']-kit['curb']))
        lamp('AREA',point,guide['diffuser'],cfg['ink'][key],(0,0,-1),(cfg['late']['shelf'],span/2))
    for y in kit['scramble']:
        for side,key in [(-1,'warm'),(1,'cool')]:
            lamp('AREA',(side*kit['walk'],y,kit['awning']),guide['spill'],
                 look[key],(-side,0,-look['pool']),(span,kit['storey']))


def rain_air():
    # Separate the high-rises with distance as in the game. Use the sky
    # itself beyond the finite set and keep the pencil-thin shop strokes.
    s.view_layers[0].use_pass_z=True
    tree=bpy.data.node_groups.new('Street atmosphere','CompositorNodeTree')
    s.compositing_node_group=tree
    tree.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    new=tree.nodes.new
    link=tree.links.new
    layers=new('CompositorNodeRLayers')
    depth=layers.outputs['Depth']
    fog=new('ShaderNodeMapRange')
    link(depth,fog.inputs['Value'])
    fog.inputs['From Min'].default_value=span
    fog.inputs['From Max'].default_value=look['horizon']
    fog.inputs['To Max'].default_value=look['windowGain']
    finite=new('ShaderNodeMath')
    finite.operation='LESS_THAN'
    link(depth,finite.inputs[0])
    finite.inputs[1].default_value=kit['reach']
    fac=new('ShaderNodeMath')
    fac.operation='MULTIPLY'
    link(fog.outputs[0],fac.inputs[0])
    link(finite.outputs[0],fac.inputs[1])
    wash=new('ShaderNodeMix')
    wash.data_type='RGBA'
    link(fac.outputs[0],wash.inputs[0])
    link(layers.outputs[0],wash.inputs[6])
    wash.inputs[7].default_value=(*(v*look['fillLevel'] for v in field['skyBase']),1)
    glow=new('CompositorNodeGlare')
    glow.inputs['Type'].default_value='Fog Glow'
    glow.inputs['Strength'].default_value=look['lampHalo']
    glow.inputs['Size'].default_value=look['pearl']
    link(wash.outputs[2],glow.inputs[0])
    link(glow.outputs[0],new('NodeGroupOutput').inputs[0])


group=bpy.data.collections.new('Night lights')
s.collection.children.link(group)
blue_hour()
rain_air()
s.render.engine='CYCLES'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.view_settings.exposure=guide['exposure']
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


def dolly(eye):
    marks=read('hazards')['tokyo']
    hold=read('tether')['link_m']
    for y in positions:
        x,z=eye[0],eye[2]
        for kind,at,offset in marks['crossings']:
            u=1-min(1,max(0,abs(y-at)-hold)/(span/2))
            weight=u*u*(3-2*u)
            if offset:
                x-=(offset+eye[0])*weight
            elif kind in ('whisker','awning'):
                z+=(marks['underside']-kit['curb']-eye[2])*weight
            elif kind in ('cans','wake'):
                z+=marks['bandDepth']*weight
        yield x,y,z


def station(key):
    eye,point,lens,mark=guide['guides'][key]
    model=bpy.data.cameras.new(key)
    model.lens=lens
    camera=bpy.data.objects.new('Study '+key,model)
    s.collection.objects.link(camera)
    camera.location=eye
    aim(camera,Vector(point)-Vector(eye))
    frame=1+int(abs(positions-mark).argmin())
    if key=='street':
        timeline.curves(camera,dict(location=list(dolly(eye))))
    s.camera=camera
    s.frame_set(frame)
    return camera,frame


def portable(cameras):
    for tex in bpy.data.images:
        if tex.name in ('Render Result','Viewer Node') or not tex.users:
            continue
        tex.pack()
        assert tex.packed_file,tex.name
        tex.filepath_raw='//'+Path(tex.filepath_raw).name
        tex.packed_files[0].filepath=tex.filepath_raw
    # Leave all editorial markers unbound so changing the playhead
    # does not switch away from the user's selected camera.
    for key,(_,frame) in cameras.items():
        s.timeline_markers.new(key,frame=frame)
    s.camera,frame=cameras.get('crossing',next(iter(cameras.values())))
    s.frame_set(frame)
    s.render.filepath='//review/'
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='VERTEX'
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Electric-Rain.blend'),compress=True,relative_remap=False)


if save:
    portable({key:station(key) for key in keys})
else:
    for key in keys:
        station(key)
        s.render.filepath=str(root/(key+('-proof' if proof else '')+'.png'))
        bpy.ops.render.render(write_still=True)
