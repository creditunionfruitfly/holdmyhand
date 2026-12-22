"""Inspect a reopened Blue-Passage.blend with no external libraries or maps."""
import json
from pathlib import Path
import bpy

read=lambda name:json.loads(Path('data',name+'.json').read_text())
cfg=read('polar')
guide=cfg['studio']
s=bpy.context.scene
assert not bpy.data.libraries
assert s.render.fps==read('run')['hz']
assert s.frame_end==1+cfg['smoke']['ticks']-read('neva')['smoke']['ticks']
assets=[i for i in bpy.data.images if i.users and i.type=='IMAGE']
# Each square supplies colour, tangential normals and packed material channels.
assert len(assets)==3*len({m[0] for k,m in cfg['palette'].items() if k!='_source' and m[0]})+1
for image in assets:
    assert image.packed_file and image.packed_file.size>0,image.name
    assert image.filepath.startswith('//') and image.packed_files[0].filepath==image.filepath
    assert image.size[0]>0 and image.size[1]>0
sky=bpy.data.images['Cove radiance']
assert sky.is_float and tuple(sky.size)==(cfg['cloud']['width'],cfg['cloud']['width']//2)
print('Packed maps including radiance',len(assets))

poses=[]
hit=cfg['sections'][-2]
for mark in sorted(s.timeline_markers,key=lambda m:m.frame):
    s.frame_set(mark.frame)
    assert s.camera==mark.camera and s.camera.name=='Study '+mark.name
    station=guide['guides'][mark.name][0]
    assert mark.frame==1+round((station-guide['origin'])/guide['step'])
    assert s.objects['Punch-0'].hide_render==(not 0<station-hit<cfg['calve']['hang'])
    assert s.objects['Gate-9'].hide_render==(station>=hit)
    assert s.objects['Splinter-0'].hide_render==(station>hit)
    birds=[o for o in s.objects if o.name.startswith('Bird-') and not o.hide_render]
    assert len(birds)==len(cfg['rookery']['birds'])
    poses.append((tuple(s.objects['Bird-2'].location),tuple(s.objects['Tower-1'].rotation_euler)))
    print(mark.name,station,'m',sum(not o.hide_render for o in s.objects if o.type=='MESH'),'meshes')

assert len(poses)==len(guide['guides'])-1
# Each subject should have a start, an intermediate pose and an end.
assert all(len(set(component))>=3 for component in zip(*poses))
print(len(poses),'stations validated')
