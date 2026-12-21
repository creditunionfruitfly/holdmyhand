"""Build Ember Creek without loading external models or bitmaps."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('australia')
import geology
import pump
import fences
import gums
import tussocks
import station
import hazards

geology.country()
pump.build()
fences.build()
gums.build()
tussocks.build()
station.build()
hazards.build()

atelier.bpy.context.view_layer.update()
for item in atelier.bpy.context.scene.objects:
    assert 0<=item.location.y<=atelier.solid['reach'],item.name
    if item.name.startswith('Gravel-'):
        assert max(v.co.z for v in item.data.vertices)==0
atelier.save()
