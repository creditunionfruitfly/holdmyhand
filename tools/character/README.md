# P3 character pipeline

`art/character/rig/performance.blend` is the editable actor library. In Blender 5.3.1, append its **Performance** scene to a clean file. The scene holds the rigs, meshes, packed material maps and two pairs of synchronized actions. The [groom](../hair/README.md) lives separately. Source files and GLB intermediates stay out of both players.

Use the NLA editor to solo the same track on both armatures and the Portrait shape keys. `performance-left` and `performance-right` refer to the runner's hand. Each clip starts at frame 0 and ends at 955 at 60 Hz. The timeline markers match [the data](../../data/performance.json). Motion is relative to the running lane. The runner has two arms and a complete pose skeleton so that the player can use his animated eye midpoint.

## Rebuild

Install both frozen lockfiles. Build [Basis Universal 1.60](https://github.com/BinomialLLC/basis_universal/tree/323239a6a5ffa57d6570cfc403be99156e33a8b0) with its matching web transcoder. Set `BASIS_UNIVERSAL` to that checkout outside the game. From the project root run

```sh
git lfs pull --include="art/character/rig/**,assets/character/**"
blender -b -t 1 --factory-startup --python-exit-code 1 -P tools/character/export.py
node tools/character/compile.mjs
pnpm character:check
```

The compiler aligns the head and neck after Blender quantizes split normals. Positions and binding weights must already agree. RaySynapse compiles the two skins and transcodes UASTC mip chains to BC7. The guard reads the resulting packs, checks the whole timeline and rejects any morph touching the neck seam or body. Continuous pose and contact checks use the engine's animation player.

The compiler also reads the three skin swatches recorded in `data/dermis.json`. These are locations in the original synthetic Blender colour bakes. The swatch scale is the median square root of rest triangle area divided by its UV area in pixels at the swatch. Remeasure after changing the UV layout. Channel differences at each scale are sampled in 3D bind space and blended into the wrists and neck before BC7 mip generation.

For the runner, [Flynn et al., Table I](https://stacks.cdc.gov/view/cdc/191640/cdc_191640_DS1.pdf#page=4) provides a forearm cylinder and fine hair dimensions. The compiler integrates their projected area as a small colour variation on the cylinder and wraps it around each arm. This approximation has no strand silhouette. It keeps the existing material, normal map and draw count.

The runner's two indigo sleeves share their last edge with the inside of the lighter rolled cuff. Keep those loops welded in Blender. The exporter splits them at the material boundary. The guard verifies their shared positions, normals and weights against [the measured count](../../data/performance.json). Any change to the order or shape of the garment vertices requires a [fresh contact bake](../bake/README.md) as well as the rig build.

The take uses the four reactions and blinks. The remaining facial shapes, including the 15 speech channels, are available for separate animation. No dialogue track is included.


## Rolled sleeves

Keep the runner's complete arms in the Blender library. On **Runner • body**, the first modifier uses the **UnderSleeve** group to hide skin beneath the indigo panels. Its boundary sits 28 mm down the forearm from the elbow in the rest pose. Apply that mask only to the export copy. An edited wrist must stay clear of it through the entire take.

The pressed return is part of the chambray surface. Each cuff has two rows of thread at [18 stitches per inch](https://propercloth.com/reference/high-quality-dress-shirt/). The thread width follows the 0.24 mm yarn height in [portrait.json](../../data/portrait.json). Each six-point arch meets its neighbours at a needle entry with separate normals. `pnpm character:check` follows both closed rows on each arm and checks the measured spacing in [performance.json](../../data/performance.json).

To check changes to the fit, run the following in Blender. Omit `-- --all` to check only markers and the last pose.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P tools/character/cuffs.py -- --all
```

The check applies the same mask and triangulation as the exporter. It tests the sleeve and cuff on both arms in both takes, including the free arm at peak elbow flexion. Only the inside return may touch the skin. The check uses the two fabric surfaces and leaves the overlapping threads out of the collision mesh.

## Hand material masks

The source bodies have two point attributes. `NailPlate` separates keratin and cuticle from skin. `Volar` distinguishes the palm from the back of each hand. Export writes their rest positions in glTF axes to the build folder. Compilation maps the values to the matching split vertices and checks every hand. To rebuild only the masks against the current rigs, run

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P tools/character/export.py -- --masks-only
node tools/character/hands.mjs
pnpm character:check
```

The player asset starts with `HMHMSK01`, then a byte pair per scene vertex in Her and Runner order. Both channels are zero on other materials. A trailing SHA-256 covers the scene vertex records and masks of both actors in order. The character check validates that digest and the presence of both sides of each hand.


## Anterior contours

The **Her • body** mesh stores its original 24 control cages in the `EnamelCage` property. The visible geometry already includes the [profile](../../data/smile.json). The cutting edges of the upper lateral incisors sit above the central pair, and the canines have rounded ridges. The lower row follows the height ratio of the two central incisors. The dimensions are modelling references for this synthetic character.

To revise a contour, change the profile, write a new library and inspect it before replacing the original. The script starts from the stored cages every time. It leaves the two rear halves of the arches, vertex groups and animation alone. If you edit the crown topology in Blender, update the stored arrays and profile together.

```sh
blender -b --factory-startup --python-exit-code 1 -P tools/character/crowns.py -- out/character/study.blend
```

After adopting the library, run the rebuild above and the [contact bake](../bake/README.md). The hand-mask digest covers the full mesh. The contact bake accounts for the changed opening below the lip. The rig check walks the exported triangles to confirm connectivity and measure the central-to-lateral step on both sides.

### Fine twill

Keep the closed UV repeat and the vertical fold grid in [performance.json](../../data/performance.json) together. The base colour integrates the original cosine dye ramp from 0.965 to 0.997 in linear RGB before mip generation. One tile covers a sixth of a leg. The 1024-pixel map now samples each band about 79 times. A single repeat over the whole leg produced uneven widths under magnification.

The fitted upper folds interpolate the original rings with monotone cubic Hermite curves. Preserve the seam, weights and lower rings. Re-export the rig, both masks and the visibility bake together. Check the moving hand view around amusement as well as the still. On the M5 review at 720p the temporal residual over the 86 × 179 pixel upper field fell from 2.823 to 2.447 code values. The 132 × 183 pixel fold went from 2.215 to 2.079.

### Live grip

[Hand controls](../../data/handhold.json) hold the nine authored stations. Measure both opposing wrists together. The play rig interpolates the controls at a specified distance by solving the quadratic for the difference between two moving wrists. Frame the palm with the middle metacarpal and the line between the index and pinky bases. Mirror the contact frame before fitting each thumb and finger. Both returned wrist offsets share one origin.

Run `ctest --preset cpu -V -R hand-stations` to compare the wrist centres and the three axes of each hand and phalanx against every animated sample. A changed pitch, bend, mirror, stance interval or gripping side should fail this comparison. Test the web preset as well.
