"""Regenerate the anterior profiles from their original local Blender control points."""
import json
from math import radians, tan
from pathlib import Path
import sys

import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
CONFIG = json.loads((ROOT / "data/smile.json").read_text())
LIBRARY = ROOT / "art/character/rig/performance.blend"
CAGE = "EnamelCage"


def sculpt(points):
    """Keep both arches fixed at the gums. Work in Blender's Z-up frame."""
    n = CONFIG["islands_per_quadrant"]
    upper = points[0, :, :, 2]
    lower = points[2*n, :, :, 2]
    front = (upper.min(), lower.max())
    ratio = np.ptp(lower) / np.ptp(upper)
    slope = 1 / tan(radians(CONFIG["cusp_degrees"]) / 2)
    for i, surface in enumerate(points):
        index = i % n
        if index > 2:
            continue
        bottom = i >= 2*n
        sign = -1 if bottom else 1
        scale = ratio if bottom else 1
        step = scale * CONFIG["lateral_step_m"]
        depth = scale * CONFIG["tip_depth_m"]
        bevel = scale * CONFIG["bevel_m"]
        ring = surface[len(surface)//2]
        centre = ring.mean(axis=0)
        across = ring[0] - centre
        palate = ring[len(ring)//4] - centre
        rx, ry = np.linalg.norm(across), np.linalg.norm(palate)
        across /= rx
        palate /= ry
        across[2] = palate[2] = 0
        x = (surface - centre) @ across
        y = (surface - centre) @ palate
        edge = surface[-1 if bottom else 0, 0, 2]
        h = sign * (surface[..., 2] - edge)
        t = np.clip(h / (sign * (centre[2] - edge)), 0, 1)
        fade = 1 - t*t*(3 - 2*t)
        if index == 1:
            h += fade * (step - sign * (edge - front[bottom]))

        # Taper towards the lips. Preserve contacts along the arch at
        # the sides of each crown, and retain the rear half of its root.
        tip = bevel - ry + (depth/2) * (y/ry)
        across2 = (x/rx)**2
        amount = fade * (1 - across2)
        if index == 2:
            # Round both ridges into the cusp with a continuous derivative.
            cusp = slope * (np.hypot(x, bevel) - bevel)
            h += fade * (np.hypot(h + bevel, cusp) - h - bevel)
            amount **= 2
        else:
            distal = x * np.sign(centre[0]) > 0
            corner = np.where(distal, bevel, step if index else 0)
            h += corner * across2 * amount
        surface += (amount * (tip - y))[..., None] * palate
        surface[..., 2] = edge + sign*h
    for quadrant in (0, n):
        heights = points[quadrant:quadrant+2, :, :, 2].min(axis=(1, 2))
        assert np.isclose(heights[1] - heights[0], CONFIG["lateral_step_m"])


def update(mesh):
    slot = mesh.materials.find("Enamel")
    ids = sorted({i for p in mesh.polygons if p.material_index == slot for i in p.vertices})
    shape = (4 * CONFIG["islands_per_quadrant"], CONFIG["rings"], CONFIG["sides"], 3)
    assert len(ids) * 3 == np.prod(shape)
    if CAGE not in mesh:
        mesh[CAGE] = [x for i in ids for x in mesh.vertices[i].co]
    xyz = np.array(mesh[CAGE], dtype=float).reshape(shape)
    sculpt(xyz)
    for i, p in zip(ids, xyz.reshape(-1, 3), strict=True):
        mesh.vertices[i].co = p
    mesh.update()


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    with bpy.data.libraries.load(str(LIBRARY)) as (_, dest):
        dest.scenes = ["Performance"]
    scene, = dest.scenes
    bpy.context.window.scene = scene
    scene.frame_set(0)
    update(scene.objects["Her • body"].data)
    # Packed maps travel with the library. Do not embed the workstation's
    # bake paths in either of Blender's copies of their names.
    for image in bpy.data.images:
        assert len(image.packed_files) == 1
        name = "//textures/character/performance/" + Path(image.filepath_raw).name
        image.filepath_raw = name
        image.packed_files[0].filepath = name
    assert not bpy.data.texts
    bpy.context.view_layer.update()
    output = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    bpy.data.libraries.write(str(output), {scene}, fake_user=True, compress=True)
