"""Validate the rendered flat and slope bounds in exported triangles."""
from math import acos, degrees
from atelier import *

def check():
    steep = 0
    for name,mesh in meshes.items():
        if not name.startswith(('Sea-','Bed-')):
            continue
        mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            face=mesh.polygons[tri.polygon_index]
            angle=degrees(acos(max(-1,min(1,tri.normal.z))))
            if name.startswith('Sea-') and mesh.materials[face.material_index]==materials['Dune']:
                if angle>steep:
                    steep=angle
                    where = tuple(mesh.vertices[tri.vertices[0]].co)
            if name.startswith('Bed-'):
                for i in tri.vertices:
                    p = bpy.data.objects[name].matrix_world @ mesh.vertices[i].co
                    if p.y<=finish['sections'][-1]:
                        assert abs(p.z)<solid['joint'], (p,name)
    print('Maximum loose face',steep,'at',where,flush=True)
    assert 0<steep<=solid['slip']
