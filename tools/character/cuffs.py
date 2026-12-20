"""Check the runner's rolled sleeves on Blender's exported triangles."""
import json
from pathlib import Path
import sys

import bpy
from mathutils.bvhtree import BVHTree
import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from export import ROOT, cuff_mask, load, triangulate

PERFORMANCE = json.loads((ROOT / "data/performance.json").read_text())


def sleeve(mesh, suffix, side):
    def faces(material):
        slot = mesh.materials.find(material)
        out = [tuple(f.vertices) for f in mesh.polygons if f.material_index == slot]
        assert out and all(len(f) == 3 for f in out)
        return out

    arm = faces("forearm-" + side)
    roll = faces("Runner • chambray" + suffix)
    shirt = faces("Runner • indigo" + suffix)
    # Walk from the welded edge towards the wrist. The last rings turn
    # inwards under the roll so they can close against the forearm.
    strip = [set(f) for f in roll]
    seam = set().union(*strip).intersection(i for f in shirt for i in f)
    assert len(seam) == PERFORMANCE["cuff_vertices"]
    ring = {v: 0 for v in seam}
    layer = 0
    while seam:
        layer += 1
        seam = {v for f in strip if seam.intersection(f) for v in f} - ring.keys()
        ring.update({v: layer for v in seam})

    panel = roll + shirt
    # Compact once, retaining shared indices at the seam.
    ids = sorted({i for f in panel + arm for i in f})
    order = {v: i for i, v in enumerate(ids)}

    def indices(faces):
        return [tuple(order[v] for v in f) for f in faces]

    cloth = indices(panel)
    skin = indices(arm)
    seams = [set(f) for f in cloth]
    inner = {i for i, f in enumerate(roll)
             if min(ring[v] for v in f) >= PERFORMANCE["topstitch"]["return_ring"]}

    def verify(points, cue):
        xyz = points[ids].tolist()
        tree = BVHTree.FromPolygons(xyz, cloth, all_triangles=True)
        body = BVHTree.FromPolygons(xyz, skin, all_triangles=True)
        for i, j in tree.overlap(tree):
            assert not seams[i].isdisjoint(seams[j]), (cue, side, "fold", i, j)
        touch = tree.overlap(body)
        assert touch, (cue, side, "open cuff")
        for i, j in touch:
            assert i in inner, (cue, side, "exposed skin", i, j)

    return verify


def run():
    scene = load()
    body = scene.objects["Runner • body"]
    cuff_mask(body)
    triangulate(body)
    checks = [sleeve(body.data, "", "l"), sleeve(body.data, ".001", "r")]
    points = np.empty((len(body.data.vertices), 3), dtype=np.float32)
    tracks = body.parent.animation_data.nla_tracks
    frames = {v for k, v in PERFORMANCE["markers"].items() if k != "_source"}
    frames.add(scene.frame_end)
    if "--all" in sys.argv:
        frames = range(scene.frame_end + 1)
    for clip in PERFORMANCE["clips"]:
        for track in tracks:
            track.mute = track.name != clip
        assert sum(not t.mute for t in tracks) == 1
        for f in sorted(frames):
            scene.frame_set(f)
            mesh = body.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
            mesh.vertices.foreach_get("co", points.ravel())
            for check in checks:
                check(points, (clip, f))
        print(clip, len(frames), "frames, both rolled cuffs clear", flush=True)


if __name__ == "__main__":
    run()
