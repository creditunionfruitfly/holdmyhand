"""Start with an empty file. All forms, lettering and pigments are original."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

import atelier
atelier.init('tokyo')
import concourse
import pavement
import fixtures
import avenue
import blocks
import hazards
import express
import crowd
import bell

avenue.boulevard()
avenue.lights()
blocks.blocks()
pavement.street()
fixtures.services()
blocks.concourse()
concourse.install()
express.build()
hazards.build()
crowd.build()
bell.build()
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
for j,(kind,y,x) in enumerate(atelier.course):
    obj=atelier.bpy.data.objects['Gate-'+str(j)]
    z=atelier.traps['underside'] if kind in ('whisker','awning') else 0
    assert (obj.location-atelier.Vector((x,y,z))).length<atelier.solid['joint']
    if kind in ('arcade','vend','crowd'):
        span=atelier.traps['crowdSpan' if kind=='crowd' else 'caseSpan']
        assert max(abs(v.co.x) for v in obj.data.vertices)<=span/2+atelier.solid['joint']*2
for part,n in [('Bell',1),('Spine',bell.fish['rings']),('Fin',bell.fish['fins']),
               ('Fluke',2),('Barbel',2*bell.fish['rings']),('Chime',bell.fish['bells'])]:
    assert all(atelier.bpy.data.objects[part+'-'+str(i)].data.vertices for i in range(n))
atelier.save()
