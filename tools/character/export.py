"""Blender 5.3.1. Export the two selected armature hierarchies from the actor library."""
from pathlib import Path

import struct
import sys

import bmesh
import bpy

ROOT = Path(__file__).resolve().parents[2]
LIBRARY = ROOT / "art/character/rig/performance.blend"
OUTPUT = ROOT / "out/character"


def load():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    with bpy.data.libraries.load(str(LIBRARY)) as (source, imported):
        imported.scenes = ["Performance"]
    scene = imported.scenes[0]
    bpy.context.window.scene = scene
    assert not bpy.data.texts
    assert all(image.packed_file and image.size[0] for image in bpy.data.images)
    assert scene.frame_start == 0
    scene.frame_set(0)
    return scene


def cuff_mask(body):
    """Keep the complete arm editable. Cull only skin covered throughout both takes."""
    key = "Concealed skin"
    mask = body.modifiers[key]
    assert (mask.type == "MASK" and mask.vertex_group == "UnderSleeve"
            and mask.invert_vertex_group and body.modifiers[0] == mask)
    bpy.context.view_layer.objects.active = body
    assert "FINISHED" in bpy.ops.object.modifier_apply(modifier=key)


def triangulate(body):
    # The glTF exporter needs triangles for tangent generation on the garment n-gons.
    mesh = body.data
    mesh.name = body.name
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=list(bm.faces), quad_method="BEAUTY", ngon_method="BEAUTY")
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    if mesh.color_attributes:
        mesh.color_attributes.active_color_index = 0
        mesh.color_attributes.render_color_index = 0


def hand_masks(body, actor):
    """Keep the two point attributes at their exact glTF rest positions."""
    mesh = body.data
    nail, palm = (mesh.attributes[name] for name in ("NailPlate", "Volar"))
    assert nail.domain == palm.domain == "POINT"
    indices = {i for poly in mesh.polygons
               if mesh.materials[poly.material_index].name.startswith(("palm-", "forearm-"))
               for i in poly.vertices}
    with (OUTPUT / (actor.lower() + ".hands")).open("wb") as out:
        for i in sorted(indices):
            x, y, z = mesh.vertices[i].co
            out.write(struct.pack("<5f", x, z, -y, nail.data[i].value, palm.data[i].value))


def export(scene, actor):
    armature = scene.objects[actor + " • rig"]
    triangulate(scene.objects[actor + " • body"])
    bpy.ops.object.select_all(action="DESELECT")
    for item in [armature, *armature.children]:
        item.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.context.view_layer.update()
    status = bpy.ops.export_scene.gltf(
        filepath=str(OUTPUT / (actor.lower() + ".glb")), export_format="GLB", use_selection=True,
        export_yup=True, export_apply=False, export_normals=True, export_tangents=True,
        export_texcoords=True, export_materials="EXPORT", export_vertex_color="NAME",
        export_vertex_color_name="Color", export_all_vertex_colors=False,
        export_skins=True, export_influence_nb=8, export_all_influences=False,
        export_rest_position_armature=True, export_morph=True, export_morph_normal=True,
        export_morph_tangent=False, export_morph_animation=True,
        export_animations=True, export_animation_mode="ACTIONS",
        export_force_sampling=False, export_anim_slide_to_zero=False,
        export_merge_animation="NLA_TRACK", export_anim_single_armature=False,
        export_optimize_animation_size=True,
        export_extras=False, export_cameras=False, export_lights=False)
    assert "FINISHED" in status


if __name__ == "__main__":
    source = load()
    OUTPUT.mkdir(parents=True, exist_ok=True)
    cuff_mask(source.objects["Runner • body"])
    for name in ("Her", "Runner"):
        hand_masks(source.objects[name + " • body"], name)
        if "--masks-only" not in sys.argv:
            export(source, name)
