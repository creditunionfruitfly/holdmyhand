"""Generate editable Blender takes and one animated mesh per stream."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
from stride import *
from rainwear import Costume, fabrics, tailoring
from faces import face
from carry import finish


def build(index):
    atelier.init('tokyo')
    fabrics()
    rig,group=cast(index)
    figures=[]
    for actor in group:
        model=Costume(actor)
        tailoring(model)
        face(model)
        finish(model)
        figures.append(model.finish(rig))
    bpy.context.view_layer.update()
    return rig,figures


def export(index,stem):
    rig,figures=build(index)
    target=atelier.out/('scramble-'+stem)
    target.parent.mkdir(parents=True,exist_ok=True)
    # Preserve the original separate costumes in the studio copy. Join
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
        export_yup=True,export_apply=False,export_normals=True,export_texcoords=False,
        export_materials='EXPORT',export_vertex_color='NAME',export_vertex_color_name='Patina',
        export_all_vertex_colors=False,export_skins=True,export_influence_nb=4,
        export_all_influences=False,export_rest_position_armature=True,
        export_animations=True,export_animation_mode='ACTIONS',export_force_sampling=True,
        export_anim_slide_to_zero=True,export_optimize_animation_size=True,
        export_cameras=False,export_lights=False)
    assert 'FINISHED' in status


if __name__=='__main__':
    for i,lead in enumerate(('red','gold')):
        export(i,lead)
