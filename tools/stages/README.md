# Building the Paris kit

Read [the dossier](../../docs/references/paris.md) and [the layout](../../data/paris.json) first. Coordinates use metres. In Blender, X points toward the river, Y along the course and Z up. After glTF export the runner travels down negative Z with Y up. Geometry must keep positive determinant, one UV set per material, the original object names and no external paths.

```sh
node tools/stages/library.mjs --download
```

The offline build verifies the SHA-256 of every CC0 input against the material catalogue. It reuses the local cache at `out/stages/library/`. The three surface maps are base colour, an OpenGL tangent-space normal, and linear occlusion, roughness and metalness. The separate sky uses a linear EXR. Keep these authoring inputs out of the player. See [credits](../../CREDITS.md) for each contributor and the [Poly Haven API terms](https://polyhaven.com/our-api) before using the download tool in a new production context.

In Blender 5.3.1 append the scene from `art/stages/paris/paris.blend`. The library stores the mesh and material assignments. The compiler binds the texture inputs. Keep `Pass-i` and `Line-i` aligned to the zero-based row in [hazards](../../data/hazards.json). A line moves with its girder. The ten crossings follow the P3 performance at 60 Hz.

Set `BASIS_UNIVERSAL` as for [the character compiler](../character/README.md). After downloading the inputs above, run these commands at the project root.

```sh
git lfs pull --include="art/stages/paris/**"
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/export.py
node tools/stages/compile.mjs
pnpm stages:check
```

The seven bookstalls share a sheet of original prints and bindings. Edit `art/stages/paris/editions.svg` and rasterize it to the adjacent opaque sRGB PNG at native size. The SVG contains the lettering as paths. The player uses only the compiled `Editions-Diffuse` mip chain. Keep UVs inside the gutters in `data/paris.json`. A moved edge or a missing binding fails `pnpm stages:check`. Recalculate the mean linear RGB in `data/daylight.json` after changing the palette and run `pnpm bake --stage 1` after changing static geometry.

The pack includes sRGB albedo, linear normals and material channels, a cutout canopy and a half-float sky. The radiance scale lives in [paris.json](../../data/paris.json). Every image contains its full mip chain. Only the player pack belongs in the distribution.

## Native Windows textures

The Paris release adds one level at the top of seven mip chains. The **Pavers** and **Lutetian stone** materials use the 2048-pixel original colour, normal and packed surface maps. The sky uses the 4096-pixel upper hemisphere. The other authored tiles already run at source resolution. All lower levels, UVs, geometry, collisions and the separate light field stay the same.

After exporting the Blender scene and building the normal playtest pack, run

```sh
node tools/stages/compile.mjs --native
node tools/stages/detail.mjs
pnpm stages:check
```

The exporter writes the original hemisphere to `out/stages/sky-native.f16`. The compiler transcodes the six stone maps and stores only the new levels in `assets/stages/paris-detail-full.pack`. This is an assembly input. It starts with `HMHMIP01`, then SHA-256 digests of the selected parent records and of the payload. The levels follow the order of the playtest images. The full stage assembled with `fullStage()` is a standard RaySynapse scene. The player loads it as `assets/stages/paris.pack` beside the existing `paris-light.pack`. Keep the playtest copy if you plan to switch back.

## The Flood Clock

Use [the temple dossier](../../docs/references/temple.md) and the original [surface palette](../../data/temple.json). Work in the same metre coordinates as Paris. Generate the five seamless sets locally with Python, NumPy 2.5.5 and SciPy 1.18.1. Set `BASIS_UNIVERSAL` as above.

```sh
python3 tools/stages/clock/maps.py
node tools/stages/clock/pack.mjs --cache
```

The normal maps use positive green toward increasing V. The packed linear channels store occlusion, roughness and metalness. The colour textures use sRGB. The cache check encodes all 15 maps and verifies the BC7 mip chains. Recheck the measured diffuse returns in `out/stages/clock/means.json` against the palette before rebaking light after a surface edit. All intermediates stay under `out/stages/clock/`.

Build the prelit geometry inputs from the repository root. The Blender source of record is the set of modelling scripts and dimensions in `data/temple.json`. The scripts make a clean scene with no linked libraries.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/clock/build.py
node tools/stages/clock/inspect.mjs
node tools/stages/clock/pack.mjs
```

Open `out/stages/clock/temple.blend` to inspect the editable instances. The runner moves along positive Y in Blender and negative Z in the resulting RaySynapse scene. Review the span report before accepting `out/stages/clock/temple.pack`. The exported neutral position of each moving gate is its crossing point. The runtime rotates the hanging blades about the exported pivots and translates the bolts relative to their centre line. Bring the pack and its light field forward together after changing the static geometry.

## The Salt Road

Use the [Sahara dossier](../../docs/references/sahara.md) and the [stage recipes](../../data/sahara.json).
The sand, stratified rock, salt crust, palm leaves and sailcloth share the Flood Clock
texel density and colour convention. All five sets start with a seed. Generate them
in the Python environment above. Reuse the same Basis Universal checkout.

```sh
python3 tools/stages/sahara/maps.py
node tools/stages/clock/pack.mjs --sahara --cache
```

Compare the measured returns in `out/stages/sahara/means.json` to the recipe.
The encoder rejects a stale measurement or missing mip. The small tiles carry ten
levels, the full tiles eleven. Keep the generated images and cache out of the player.

Generate and check the stage from the project root.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/sahara/build.py
node tools/stages/clock/pack.mjs --sahara
```

The Blender check measures the steepest dry dune, the flat landing strip,
the stone radius and the sail opening. Inspect the editable scene in
`out/stages/sahara/sahara.blend`. Bring the compiled scene to
`assets/stages/sahara.pack` and update its provenance after an edit.
Run `node tools/stages/sahara/check.mjs` to verify root transforms,
vertex clearances, wet gaps, planting and material bindings in the packed bytes.
Rebake the lighting whenever the geometry or swatches change.
