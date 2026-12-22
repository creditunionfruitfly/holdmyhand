"""Cycles proofs of exported objects, using the same tiled surfaces as the player."""
from pathlib import Path
from math import radians
import sys
import json

import bpy
from mathutils import Vector

root=Path("out/stages/flight").resolve()
read=lambda name:json.loads(Path("data",name+".json").read_text())
scene_data=read("flight")
sky=read("daybreak")
guide=read("polar")["studio"]
study=read("formation")["studio"]
view=read("stages")["view"]
args=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
target=Path(args[0]).resolve()
target.mkdir(exist_ok=True,parents=True)
proof="--proof" in args
bpy.ops.wm.open_mainfile(filepath=str(root/"flight.blend"),load_ui=False,use_scripts=False)
scene=bpy.context.scene
objects=list(scene.objects)
for mat in bpy.data.materials:
    if not mat.name.startswith("Flight "):
        continue
    name=mat.name.split(" ")[1]
    square,rgb,emit,rough,double=scene_data["palette"][name]
    tree=mat.node_tree
    link=tree.links.new
    new=tree.nodes.new
    bs=tree.nodes.get("Principled BSDF")
    paint=new("ShaderNodeVertexColor")
    paint.layer_name="Patina"
    mult=new("ShaderNodeMixRGB")
    mult.blend_type="MULTIPLY"
    mult.inputs[0].default_value=1
    link(paint.outputs[0],mult.inputs[1])
    mult.inputs[2].default_value=(*rgb,1)
    if square:
        def source(layer):
            texture=new("ShaderNodeTexImage")
            texture.image=bpy.data.images.load(str(root/(square+"-"+layer+".png")),check_existing=True)
            if layer!="colour":
                texture.image.colorspace_settings.name="Non-Color"
            return texture.outputs[0]
        link(source("colour"),mult.inputs[2])
        normal=new("ShaderNodeNormalMap")
        link(source("normal"),normal.inputs["Color"])
        link(normal.outputs[0],bs.inputs["Normal"])
        arm=new("ShaderNodeSeparateColor")
        link(source("arm"),arm.inputs[0])
        link(arm.outputs[1],bs.inputs["Roughness"])
        link(arm.outputs[2],bs.inputs["Metallic"])
    link(mult.outputs[0],bs.inputs["Base Color"])
    if name=="Sail":
        bs.inputs["Sheen Weight"].default_value=study["bleed"]
    if name=="Visor":
        bs.inputs["Coat Weight"].default_value=1
        bs.inputs["Coat Tint"].default_value=(*study["mask"],1)
        bs.inputs["Metallic"].default_value=study["bleed"]
    if emit:
        link(mult.outputs[0],bs.inputs["Emission Color"])

scene.render.engine="CYCLES"
scene.view_settings.view_transform="AgX"
scene.view_settings.look="AgX - Medium High Contrast"
scene.cycles.use_denoising=True
scene.cycles.use_adaptive_sampling=False
scene.cycles.max_bounces=guide["bounces"]
scene.cycles.samples=guide["passes"]//scene_data["kit"]["rails"] if proof else guide["passes"]
scene.render.image_settings.file_format="PNG"
scene.render.resolution_percentage=100
scale=1 if proof else guide["ratio"]
scene.render.resolution_x=int(view["width"]*scale)
scene.render.resolution_y=int(view["height"]*scale)
scene.world=bpy.data.worlds.new("Daybreak")
if not scene.world.node_tree:
    scene.world.use_nodes=True
nodes=scene.world.node_tree.nodes
links=scene.world.node_tree.links
background=nodes.get("Background")
mapping=nodes.new("ShaderNodeTexCoord")
split=nodes.new("ShaderNodeSeparateXYZ")
links.new(mapping.outputs["Normal"],split.inputs[0])
remap=nodes.new("ShaderNodeMapRange")
remap.inputs["From Min"].default_value=-1
remap.inputs["From Max"].default_value=1
links.new(split.outputs["Z"],remap.inputs[0])
ramp=nodes.new("ShaderNodeValToRGB")
ramp.color_ramp.elements.new(.5)
links.new(remap.outputs[0],ramp.inputs[0])
links.new(ramp.outputs[0],background.inputs[0])
bpy.ops.object.light_add(type="SUN")
sun=bpy.context.object
sun.data.angle=radians(study["sourceSize"])
bpy.ops.object.light_add(type="AREA")
fill=bpy.context.object
fill.data.shape="DISK"
fill.data.energy=study["watts"]
fill.data.color=study["diffuser"]
fill.data.size=study["rimSize"]
bpy.ops.object.camera_add()
camera=bpy.context.object
scene.camera=camera


def aim(item,direction):
    item.rotation_euler=direction.to_track_quat("-Z","Y").to_euler()


shots=study["shots"]
if Path("data/orrery.json").exists():
    shots+=read("orrery")["studio"]["shots"]
for label,anchor,eye,aim_at,lens in shots:
    subset=[s for s in args[1:] if not s.startswith("--")]
    if subset and label not in subset:
        continue
    node=scene.objects.get(anchor)
    if node is None:
        if subset:
            raise ValueError(anchor)
        continue
    centre=node.location.copy()
    orbit=scene_data["collar"][0]<=centre.y<=scene_data["shield"][1]
    direction=sky["limb"]["key"] if orbit else sky["day"]["sun"]
    energy=sky["limb"]["beam"] if orbit else sky["day"]["direct"]
    swatches=([sky["limb"][t] for t in ("darkSky","night","earthshine")] if orbit else
             [sky["day"]["top"],study["skyline"],sky["day"]["down"]])
    for stop,colour in zip(ramp.color_ramp.elements,swatches,strict=True):
        stop.color=(*colour,1)
    sun.data.energy=max(energy)
    sun.data.color=Vector(energy)/max(energy)
    aim(sun,-Vector((direction[0],-direction[2],direction[1])))
    fill.location=centre+Vector(study["fill"])
    aim(fill,centre-fill.location)
    camera.location=centre+Vector(eye)
    camera.data.lens=lens
    aim(camera,centre+Vector(aim_at)-camera.location)
    for ob in objects:
        hero=ob==node
        if label=="solo":
            hero=ob.name.split("-")[0] in {"Lift","BootL","BootR","GloveL","GloveR","Mask"} and ob.name.endswith("-2")
        elif orbit:
            hero=scene_data["collar"][0]<=ob.location.y<=scene_data["shield"][1]
        ob.hide_render=not hero
    scene.render.filepath=str(target/(label+".png"))
    bpy.ops.render.render(write_still=True)
