"""Generate the Miami Beach kit in Blender. The runner advances along +Y."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('miami')
import walk
import hotels
import market
import garden
import cabana
import towers
import launch
import gusts
import seating
import shore
import pier
import sailing
walk.courseway()
hotels.row()
market.displays()
garden.garden()
cabana.beach()
towers.row()
launch.fleet()
gusts.build()
seating.service()
seating.lamps()
shore.skyline()
shore.finale()
shore.inlets()
pier.promenades()
pier.skyline()
sailing.fleet()

atelier.bpy.context.view_layer.update()
for item in atelier.bpy.context.scene.objects:
    assert item.matrix_world.determinant()>0
    assert 0<=item.location.y<=atelier.solid['reach'],item.name
    if item.name.startswith('Beachwalk-'):
        assert max(v.co.z for v in item.data.vertices if abs(v.co.x)<=atelier.width/2+atelier.solid['joint'])==0
atelier.save()
