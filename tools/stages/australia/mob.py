"""Join each group for the player. Keep separate skinned actors in Blender."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

from bound import *
from muzzle import *


def export(index,name):
    atelier.init('australia')
    materials()
    rig,group=cast(index)
    figures=[]
    for actor in group:
        shape=Pelt(actor)
        torso(shape)
        limbs(shape)
        portrait(shape)
        figures.append(shape.upload(rig))
    bpy.context.view_layer.update()
    target=atelier.out/('mob-'+name)
    target.parent.mkdir(parents=True,exist_ok=True)
    # Preserve the original separate kangaroos in the studio copy. Join
    # before export to share the skin and material slots on both devices.
    bpy.ops.wm.save_as_mainfile(filepath=str(target.with_suffix('.blend')),compress=True)
    bpy.ops.object.select_all(action='DESELECT')
    for item in figures:
        item.select_set(True)
    bpy.context.view_layer.objects.active=figures[0]
    bpy.ops.object.join()
    rig.select_set(True)
    bpy.context.view_layer.objects.active=rig
    bpy.context.view_layer.update()
    status=bpy.ops.export_scene.gltf(
        filepath=str(target.with_suffix('.glb')),export_format='GLB',use_selection=True,
        export_yup=True,export_apply=False,export_normals=True,export_texcoords=True,
        export_materials='EXPORT',export_vertex_color='NAME',export_vertex_color_name='Patina',
        export_all_vertex_colors=False,export_skins=True,export_influence_nb=4,
        export_all_influences=False,export_rest_position_armature=True,
        export_animations=True,export_animation_mode='ACTIONS',export_force_sampling=True,
        export_anim_slide_to_zero=True,export_optimize_animation_size=True,
        export_cameras=False,export_lights=False)
    assert 'FINISHED' in status


if __name__=='__main__':
    for index,name in enumerate(('east','west')):
        export(index,name)
