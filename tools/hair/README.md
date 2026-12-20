# Guide curves for Her

The source is a Blender object library with four regions and a hidden scalp mesh. Open a new scene, use **File → Append**, open `art/character/hair/groom.blend` and select its scene. The guide points, radii and scalp coordinates are in metres in Blender object space. Keep the region order, curve offsets and identity object transforms when editing.

From the checkout root with Blender 5.3.1 on the path, run

```sh
git lfs pull --include="art/character/hair/**,assets/character/**"
blender -b --factory-startup --python-exit-code 1 -P tools/hair/export_groom.py
pnpm hair:check
pnpm character:check
```

The runtime file is `assets/character/her.hair.bin`. It has no image data. The source library stays out of player builds. The exporter uses a private random generator initialized from `data/hair.json` and binds each root to guides on the same side and in the same region. Export and validation work independently of the renderer. The strand pass remains behind `flags.strands`.

## File layout

All fields are little endian. Coordinates use glTF metres with +Y up and +Z forward. There is no padding between sections.

| Section | Record |
| --- | --- |
| Header | Eight bytes `HMHHAIR\0`, then eight uint32 values giving version (1), scalp vertex count, triangle count, guide count, points per guide, strand count, guide influences per strand (3), bytes per strand (32) |
| Scalp | One float32 xyz per vertex, then three uint32 vertex indices per triangle |
| Guides | Guide-major float32 xyz samples, from root to tip |
| Strands | One record per root as described below |

Each strand has a uint32 triangle, float32 barycentric coordinates `u, v`, three uint16 guide indices, a uint16 region, two float32 guide weights and a uint32 random seed. For triangle `a,b,c`, reconstruct `a + u(b-a) + v(c-a)`. The last guide weight is `max(0, 1-w0-w1)` to absorb float rounding. Regions in order are right temple, left temple, right rear and left rear. The first record for each guide uses the guide's exact root. These first records let the validator check registration against the stored surface.

Each first segment must leave its scalp triangle on the outward side. Keep the original triangle winding. In the ear fitting, the outermost helix measured 89.55 mm from the head centreline on either side. Sweep temple curves outside that profile, preserving the chord lengths and the pinned controls at the part. The recorded preview can move a point relative to the full solve. At `ff9edf0`, quantization and interpolation added 876 segment hits across four temple guides. Round the measured 4.43 mm peak recording error up to the next 0.8 mm motion unit. The new fit adds this 4.8 mm allowance near the ear, easing out along the curve and renormalizing each segment.

Check the full turn on both grips and [rebuild the movement clip](../bake/README.md) after editing the guides.

The test rejects a missing asset, an unexpanded LFS pointer, malformed roots, invalid segment or curve lengths, bad guide indices, incompatible regions, duplicate root coordinates, duplicate seeds and invalid weights. A change in the measured length ranges needs a new measurement in `data/hair.json`.
