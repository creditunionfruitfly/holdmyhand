"""Run from the repository root in Blender. Build only original film assets."""
from pathlib import Path
import importlib
import sys

sys.dont_write_bytecode=True
root=Path(__file__).resolve().parent
sys.path[:0]=[str(root),str(root.parent/"clock")]
import atelier
atelier.init("flight")

modules=["canopy","team","collar","blankets","habitat","devices"]
for piece in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []) or modules:
    importlib.import_module(piece).build()
atelier.bpy.context.view_layer.update()
scene=atelier.bpy.context.scene
for ob in scene.objects:
    assert 0<ob.location.y<=atelier.solid["reach"],(ob.name,ob.location)
    assert ob.name.split("-")[-1].isdigit(),ob.name
print("Film",len(scene.objects),"roots",sum(len(m.vertices) for m in atelier.bpy.data.meshes),"source points")
atelier.save()
