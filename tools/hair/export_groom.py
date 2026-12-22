"""Run from the checkout with blender -b --factory-startup --python-exit-code 1 -P tools/hair/export_groom.py."""

import json
import random
import struct
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree


ROOT = Path(__file__).resolve().parents[2]
CFG = json.loads((ROOT / "data/hair.json").read_text(encoding="utf8"))
HEADER = struct.Struct("<8s8I")
STRAND = struct.Struct("<Iff4HffI")


def read_library():
    with bpy.data.libraries.load(str(ROOT / "art/character/hair/groom.blend")) as (src, dst):
        dst.objects = src.objects
    scalp, = [o for o in dst.objects if o.name == "Scalp"]
    verts = np.array([v.co for v in scalp.data.vertices], dtype="<f4")
    faces = np.array([p.vertices[:] for p in scalp.data.polygons], dtype="<u4")
    curves = sorted((o for o in dst.objects if o.type == "CURVES"), key=lambda o: o["region"])
    guides = []
    regions = []
    for obj in curves:
        assert len(guides) == obj["guide_start"]
        points = np.empty(len(obj.data.points) * 3, dtype="<f4")
        obj.data.attributes["position"].data.foreach_get("vector", points)
        for curve in obj.data.curves:
            assert curve.points_length == CFG["points_per_guide"]
            i = 3 * curve.first_point_index
            guides.append(points[i:i + 3 * curve.points_length].reshape(-1, 3))
            regions.append(obj["region"])
    assert len(guides) == CFG["guides"]
    return verts, faces, np.array(guides, dtype="<f4"), np.array(regions)


def bind(verts, faces, guides, regions):
    count = CFG["strands"]
    rng = random.Random(CFG["seed"])
    seeds = rng.sample(range(1 << 32), count)
    surface = BVHTree.FromPolygons(verts.tolist(), faces.tolist(), all_triangles=True)
    tris = [[Vector(v) for v in verts[f]] for f in faces]
    maps = {}
    for region in np.unique(regions):
        ids = np.flatnonzero(regions == region)
        tree = maps[region] = KDTree(len(ids))
        for i in ids:
            tree.insert(guides[i, 0], int(i))
        tree.balance()
    for k, seed in enumerate(seeds):
        # Cycle over guide roots for even coverage. Interpolate only within one fall.
        guide = k % len(guides)
        region = regions[guide]
        offset = Vector() if k < len(guides) else Vector(rng.gauss(0, CFG["root_spread_m"]) for _ in range(3))
        p, _, face, _ = surface.find_nearest(Vector(guides[guide, 0]) + offset)
        a, b, c = tris[face]
        e, f, d = b - a, c - a, p - a
        n = e.cross(f)
        u = max(0., min(1., n.dot(d.cross(f)) / n.length_squared))
        v = max(0., min(1. - u, n.dot(e.cross(d)) / n.length_squared))
        # A projection beyond an edge could stack many roots on the same vertex.
        if k >= len(guides) and (min(u, v) == 0 or u + v >= 1):
            u, v = rng.random(), rng.random()
            if u + v > 1:
                u, v = 1 - u, 1 - v
            p = a + u * e + v * f
        nearest = maps[region].find_n(p, CFG["interpolation_guides"])
        ids = [i for _, i, _ in nearest]
        inv = [1 / max(dist * dist, np.finfo(np.float32).tiny) for _, _, dist in nearest]
        weights = [w / sum(inv) for w in inv]
        yield STRAND.pack(face, u, v, *ids, region, *weights[:2], seed)


def player(points):
    # Blender +Z up, -Y forward to glTF +Y up, +Z forward.
    xyz = points[..., [0, 2, 1]].copy()
    xyz[..., 2] *= -1
    return xyz.tobytes()


def export():
    verts, faces, guides, regions = read_library()
    header = HEADER.pack(b"HMHHAIR\0", 1, len(verts), len(faces), *guides.shape[:2],
                         CFG["strands"], CFG["interpolation_guides"], STRAND.size)
    strands = b"".join(bind(verts, faces, guides, regions))
    dest = ROOT / "assets/character/her.hair.bin"
    dest.write_bytes(header + player(verts) + faces.tobytes() + player(guides) + strands)
    print(f"Wrote {dest.name} with {len(guides)} guides and {len(strands) // STRAND.size} bindings")


if __name__ == "__main__":
    export()
