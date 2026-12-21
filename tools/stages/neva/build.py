"""White Night. From the repository root, blender -b -P tools/stages/neva/build.py"""
from pathlib import Path
import sys
import importlib

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('neva')

steps=['esplanade','drawbridge','lions','admiralty','lamplight','spit','launches','watchers','concert','mooring','asteroid','surge']
for module in (sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []) or steps:
    importlib.import_module(module).build()

atelier.bpy.context.view_layer.update()
scene=atelier.bpy.context.scene
for item in scene.objects:
    assert 0<=item.location.y<=atelier.solid['reach'],item.name
print(len(scene.objects),'objects',sum(len(m.vertices) for m in atelier.bpy.data.meshes),'points')
atelier.save()
