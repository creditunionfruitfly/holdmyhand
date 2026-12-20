"""Start with an empty file. All forms, lettering and pigments are original."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('tokyo')
import avenue
import blocks

avenue.boulevard()
avenue.lights()
blocks.blocks()
atelier.bpy.context.view_layer.update()
for item in atelier.bpy.context.scene.objects:
    assert item.matrix_world.determinant()>0
    assert 0<=item.location.y<=atelier.solid['reach'],item.name
    if item.name.startswith('Street-'):
        bed=[]
        for face in item.data.polygons:
            pts=[item.data.vertices[i].co for i in face.vertices]
            if min(p.x for p in pts)<atelier.width/2 and max(p.x for p in pts)>-atelier.width/2:
                bed.extend(p.z for p in pts)
        assert max(bed)==0,item.name
atelier.save()
