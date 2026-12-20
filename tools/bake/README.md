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

The renderer borrows the standard environment binding at creation. Only the game’s review shaders interpret this particular atlas. Its layout is documented in [grids.hpp](../../src/render/gi/grids.hpp). The stock engine, capsule and studio require no changes to their materials.
