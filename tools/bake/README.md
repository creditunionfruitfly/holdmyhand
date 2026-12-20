# Character contact

The two rigs share one visibility bake. From a configured CPU checkout, run

```sh
cmake --build --preset cpu --target bake-contact
out/cpu/bake-contact assets/character assets/character/visibility.pack
```

Rebuild when a pose, cue, body surface or vertex order changes. The file starts with the eight bytes `HMHAO01\0`. Each hand holds one block for every cue and the final sample. Each block contains a linear byte per vertex in actor order, followed by the runner.

The baker traces a cosine-weighted hemisphere on both actors out to the fitted palm radius. It measures visibility, without any colour or lamp intensity. The player interpolates the two surrounding bakes and keeps the iris and globe colours. Very fast changes between cues and moving hair need separate contact evaluation.

# Paris light

```sh
git lfs pull --include="art/stages/paris/canopy.png,assets/stages/paris.pack"
cmake --preset cpu
cmake --build --preset cpu --target bake-quay
pnpm bake --stage 1
```

The native tool reads the [Paris pack](../stages/README.md) and thresholds the original canopy at the material cutoff. Set `HMH_BAKE_JOBS` to limit CPU use. Workers write disjoint rows, and the result replaces the last good bake only after validation. The player never runs this job.

The [grid](../../data/gi.json) has sixteen equal intervals per chunk. The same probe serves both sides of a chunk boundary. Irradiance uses nine RGB coefficients per site. The street and water reflections use separate filtered panoramas, and the static sun projection covers the carriageway and sidewalks. Moving obstacles and both characters are omitted from the static bake. All measurements share the [EXR scale](../../data/daylight.json).

The river probe must see open sky in the near field. Before capturing it, test the upward rays of the irradiance bundle out to one chunk. An obstructed ray fails the bake. The original survey at x = 10 m put the capture inside a barge, where the closest of 48 blocked rays hit the hull at 0.123 m. Moving out to x = 30 m cleared all 48. The game projects the reflection onto the bridge and far bank. At distance it converts the unresolved wave slopes to a wider highlight following [Bruneton, Neyret and Holzschuch, equation 4](https://anato-data.inrialpes.fr/Publications/2010/BNH10/article.pdf#page=3).

The renderer borrows the standard environment binding at creation. Only the game’s review shaders interpret this particular atlas. Its layout is documented in [grids.hpp](../../src/render/gi/grids.hpp). The stock engine, capsule and studio require no changes to their materials.


## Scripted groom playback

The review stores displacements from the animated scalp, at 60 Hz for both hands. Rebuild after editing the guide solver, head motion, collisions or guides. From the repository root, with the character assets checked out, run

```sh
cmake --preset cpu
cmake --build --preset cpu --target bake-groom record-tests
out/cpu/bake-groom assets/character assets/character/sway.pack
out/cpu/tests/record-tests assets/character --full
```

The little-endian HMHW recording contains the format version, frame count per hand, guide count, row width, metres per quantization unit, byte offsets and sparse residuals. Four-point interpolation predicts odd samples from the even ones along time and strand length. Sampling reconstructs just the required neighbourhood, then reprojects each segment to its measured length. The recording only applies to this take. Unscripted motion uses the solver.
