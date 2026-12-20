"""Export the unlit authored layout, keeping the colour, material and UV data."""
import json
from pathlib import Path

import bpy
import numpy as np

out = Path.cwd() / 'out/stages'
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
with bpy.data.libraries.load(str(Path.cwd() / 'art/stages/paris/paris.blend')) as (src, dst):
    dst.scenes = src.scenes
assert len(dst.scenes) == 1 and not bpy.data.texts
bpy.context.window.scene = dst.scenes[0]
settings = json.loads(Path('data/paris.json').read_text())['textures']
image = bpy.data.images.load(str(out / 'library/qwantani_sunset_puresky-hdri.exr'))
width, height = image.size
side = settings['skySide']
assert (width, height) == (side * 2, side)
assert image.colorspace_settings.name == 'Linear Rec.709'
pixels = np.empty(width * height * 4, 'f')
image.pixels.foreach_get(pixels)
# Parallel samples start at the zenith. Only the upper hemisphere ships.
dome = pixels.reshape(height, width, 4)[::-1][:height // 2]
texels = dome.reshape(side // 4, 2, side, 2, 4).mean((1, 3))
texels[:, :, :3] /= settings['skyRange']
assert np.isfinite(texels).all() and texels.min() >= 0 and texels.max() <= np.finfo('e').max
texels.tofile(out / 'sky.f32')
# The native Windows pack adds one level above the shared sky chain.
dome[:, :, :3] /= settings['skyRange']
assert np.isfinite(dome).all() and dome.min() >= 0 and dome.max() <= np.finfo('e').max
dome.astype('<f2').tofile(out / 'sky-native.f16')
bpy.data.images.remove(image)
for obj in bpy.context.scene.objects:
    assert obj.matrix_world.determinant() > 0, obj.name
    if obj.type == 'MESH':
        assert len(obj.data.uv_layers) == 1, obj.name
        assert obj.data.color_attributes.active_color, obj.name
bpy.ops.export_scene.gltf(
    filepath=str(out / 'paris.glb'), export_format='GLB', export_yup=True,
    export_vertex_color='ACTIVE', export_active_vertex_color_when_no_material=True,
    export_texcoords=True, export_extras=True, export_animations=False
)
