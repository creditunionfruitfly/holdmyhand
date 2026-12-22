"""Blue Passage. Run Blender in background mode with this file from the repository root."""
import sys
from pathlib import Path
import importlib

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('polar')
steps=['apron','grotto','arches','ranges','cascades','gentoo','glacier','brash','avalanche','calving']
for part in (sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []) or steps:
    importlib.import_module(part).build()

atelier.bpy.context.view_layer.update()
scene=atelier.bpy.context.scene
from sweep import turn
turn(scene,atelier.finish['arc'])
atelier.bpy.context.view_layer.update()
for item in scene.objects:
    assert 0<=item.location.y<=atelier.solid['reach'],item.name
print(len(scene.objects),'objects',sum(len(m.vertices) for m in atelier.bpy.data.meshes),'source points')
atelier.save()
