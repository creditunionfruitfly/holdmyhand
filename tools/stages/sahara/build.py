"""Generate the original Salt Road in an empty Blender file."""
import sys
from pathlib import Path
here = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(here),str(here.parent/'clock')]

import atelier
atelier.init('sahara')
import dunes
import stone
import inspect_land

dunes.soil()
stone.build()
atelier.bpy.context.view_layer.update()
inspect_land.check()
atelier.save()
