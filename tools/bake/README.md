# Character contact

The two rigs share one visibility bake. From a configured CPU checkout, run

```sh
cmake --build --preset cpu --target bake-contact
out/cpu/bake-contact assets/character assets/character/visibility.pack
```

Rebuild when a pose, cue, body surface or vertex order changes. The file starts with the eight bytes `HMHAO02\0`. Each hand holds one block for every cue and the final sample. Each block contains a linear byte per vertex in actor order, followed by the runner.

The baker traces a cosine-weighted hemisphere on both actors out to the fitted palm radius. It measures visibility, without any colour or lamp intensity. The player interpolates the two surrounding bakes and keeps the iris and globe colours. The hair casts its shadow at draw time.

A final pair of blocks covers the collar and jaw. Use the bind pose to collect skin vertices in ascending rig order. Each sample stores one byte per receiver. The last sample is always the last pose. The player interpolates at this higher rate independently of the main cue block. Reject older bakes and short reads.

The secondary trace reaches one head diameter. The weight is the surface cosine times the projected area of the upper or lower hemisphere. Scale the latter by the studio floor to sky ratio in green. The squared result accounts for the skin shader's square root response. Combine the more occluded of the two estimates over the exposed neck, fading smoothly across the jaw and under the collar.

# Paris light

```sh
git lfs pull --include="art/stages/paris/canopy.png,assets/stages/paris.pack"
cmake --preset cpu
cmake --build --preset cpu --target bake-quay
pnpm bake --stage 1
```

The bake records SHA-256 digests of the scene, original canopy, transport settings and resulting field in the light pack sidecar. `pnpm stages:check` verifies all four. A checkout with only `assets/**` hydrated uses the canopy object ID from its Git LFS pointer. Fetch the real PNG for a new bake. Rerun the bake after edits to the static scene, sky, probe geometry or sampler. A display grade alone leaves this record unchanged.

The native tool reads the [Paris pack](../stages/README.md) and thresholds the original canopy at the material cutoff. Set `HMH_BAKE_JOBS` to limit CPU use. Workers write disjoint rows, and the result replaces the last good bake only after validation. The player never runs this job.

The [grid](../../data/gi.json) has sixteen equal intervals per chunk. The same probe serves both sides of a chunk boundary. Irradiance uses nine RGB coefficients per site. The street and water reflections use separate filtered panoramas, and the static sun projection covers the carriageway and sidewalks. Moving obstacles and both characters are omitted from the static bake. All measurements share the [EXR scale](../../data/daylight.json).

The river probe must see open sky in the near field. Before capturing it, test the upward rays of the irradiance bundle out to one chunk. An obstructed ray fails the bake. The original survey at x = 10 m put the capture inside a barge, where the closest of 48 blocked rays hit the hull at 0.123 m. Moving out to x = 30 m cleared all 48. The game projects the reflection onto the bridge and far bank. At distance it converts the unresolved wave slopes to a wider highlight following [Bruneton, Neyret and Holzschuch, equation 4](https://anato-data.inrialpes.fr/Publications/2010/BNH10/article.pdf#page=3).

Pavement samples cover the width between the building frontage and the river bank, from the first to the last longitudinal probe. Trace to the local kerb height and integrate the upward half of the same equal-area bundle there. Cosine weighting gives the fraction of open irradiance. Fade the near occluders out over one probe interval, where the larger-scale solve takes over. Apply the result only to indirect light. The direct shadow remains separate.

The flat setts receive a separate direct visibility field. Align the long axis with the change in railing shadows, at constant `−z + x × sun.z / sun.x` along each projected ray. Sample the stage from the four quadrants of each surface cell. Split each of the 27 solar texels into four directions, weighted by projected irradiance. The 126 by 2,626 field needs 142,938,432 visibility rays. Keep the measured colour, normal map, moving shadows and diffuse bounce at draw time.

Seven squares in tiles 8, 9 and 11 hold 21 overlapping strips with the same packing as the contact field. Three coarser levels fit below the irradiance coefficients in tile 10. Average the fine samples over boxes centred on the same grid, then interpolate along the projected pixel footprint. The last level retains the transverse detail of the previous one. `field-layout` checks every strip join and coarse average against the shipped data.

The integral table occupies its native 126 by 126 texels at the top left of tile 11. The 384 rows below it hold six overlapping strips, two across and three in the colour channels. Each has 255 columns. Adjacent strips share one row so one bilinear sample suffices even at a boundary. Encoding red in the upper half and green in the lower half keeps the packet valid under RaySynapse’s integral checks. The shader and native decoder invert these ranges.

On the Seine the sun clears the far buildings only for part of the take. The 26 degree study used a 1.65 m eye on the centre line. Trace from the flat mirror point every two metres through 82 m. The first sixteen of 42 samples had a clear path back to the sun. The player uses the full coloured cap from the sky, with visibility at 252 by 252 points. At the bridge, a second bake stores cumulative path radiance and coverage up each column of the arch facade. The difference between two samples gives a filtered reflection over the wave slope footprint.

The sharp sky remains available for mirror directions. For diffuse bounces, select the angular footprint using the [filtered importance sampling method of Colbert and Křivánek](https://developer.nvidia.com/gpugems/gpugems3/part-iii-rendering/chapter-20-gpu-based-importance-sampling). The sample area for cosine sampling is π divided by the product of ray count and incident cosine. Use equatorial texel area for a conservative bound on blur. The filtered levels integrate the latitude bands by solid angle after removing the direct emitter. In the unfiltered survey, the 39th direction at cell (23, 4, 142) hit the solar fringe on a bounce and returned 145.25 in red. Filtering reduced the most negative signed coefficient from −7.79229 to −1.25356 over all 25,350 sites. No value is clamped to fit the packet.

The renderer borrows the standard environment binding at creation. Only the game’s review shaders interpret this particular atlas. Its layout is documented in [grids.hpp](../../src/render/gi/grids.hpp). The stock engine, capsule and studio require no changes to their materials.


## Scripted groom playback

The review stores displacements from the animated scalp, at 60 Hz for both hands. Rebuild after editing the guide solver, head motion, collisions or guides. From the repository root, with the character assets checked out, run

```sh
cmake --preset cpu
cmake --build --preset cpu --target bake-groom record-tests drape-tests
out/cpu/bake-groom assets/character assets/character/sway.pack
out/cpu/tests/record-tests assets/character --full
out/cpu/tests/drape-tests assets/character --full
pnpm assets --tier full --record
```

Measure cloth clearance against the animated triangles. On the original two takes at `81fae73`, the 2,048 guides crossed the trousers on 1,243 segments. The left hand take accounted for 23 during the leap and slide, the right for 1,220 during the slide. Two hip-to-knee capsules follow the thigh joints. Their radius covers the most distant intersection, 104.38 mm from the bone axis.

The quick `guide-clearance` CTest checks 512 recorded guides at all eight review cues and throughout the step into the slide, with each hand. The full command checks playback and the 2,048-guide solver on every frame. It tests whole segments against the animated head, neck, hands, arms, shirts and trousers. At the scalp, allow one unit of the recorded displacement at the start of the first segment. [The root check](../hair/README.md) requires the segment to leave the scalp outwards.

The full test and the compressed playback test catch different errors. The original clip at `ff9edf0` crossed a temple on frame 166 while its solver stayed clear. The test measures guide centrelines. Individual fibres have width and secondary motion of their own.

The little-endian HMHW recording contains the format version, frame count per hand, guide count, row width, metres per quantization unit, byte offsets and sparse residuals. Four-point interpolation predicts odd samples from the even ones along time and strand length. Sampling reconstructs just the required neighbourhood, then reprojects each segment to its measured length. The recording only applies to this take. Unscripted motion uses the solver.

## The Flood Clock

Build the CPU preset, fetch the approved Paris and temple packs, then run `pnpm bake --stage 2`. The bake retains the Paris sky orientation and the shared solar colour. Moving parts stay out of the static hierarchy. The lamps, spillway and open roof light the scene at every probe, with the same path count and bounce limit as the quay. The last strip stores a capture in the final chamber and a separate local access term for the floor.

The FLC1 packet contains four little-endian words (magic, row pitch in texels, height and CRC-32), followed by RGBA16F rows. The [atlas survey](../../docs/decisions/0006-flood-clock.md) describes publication. A change to the scene, tile returns, projection or sky invalidates the sidecar. Run `pnpm stages:check` and review before refreshing `data/distribution.json`.
## The Salt Road

With the CPU preset configured and the three stage packs fetched, run
`pnpm bake --stage 3`. The desert uses a separate cobalt sky and warm key.
Both follow the measured direction in the Salt Road camera survey. The same native
tracer samples the room and the desert. Exclude moving sails, pennants and rollers.
Capture the spring at eye height in the oasis.

The ERG2 header has six little-endian words. They hold the magic, RGB field length
in texels, shadow rows and columns, and independent CRC-32 values for each plane.
Nine RGB coefficients per probe and four roughness captures share the field
with the prior sets. The second plane stores twelve bits of sunward elevation
per ray in a 16-bit word. The narrower central pitch follows the course.

At load, the three-stage player validates every original depth. In the lower
945 rows, a Paris word fits in a band of seven half-precision exponents.
Each of four placements of this band keeps its mantissa and contributes two
bits to the desert depth. Two adjacent RGB texels carry one ray. Both maps
use integer addressing and exact reads. All four edges and the opaque channels
still pass RaySynapse's environment checks. No extra sampler or upload at the
join. Run `erg-layout` to compare every reconstructed word with both packets.
The sidecar pins the preceding fields, stage, layout and solve settings.

## The Long Way Home

Configure the CPU preset and run `pnpm bake --stage 9`. The station and re-entry reuse these three sky layers. Set `HMH_PYTHON` to a Python 3 executable with NumPy and SciPy. The original proof used Python 3.13, NumPy 2.5.5 and SciPy 1.18.1. The 3D periodic cloud volume uses the project's seeded generator. Weather details and the city use an offline NumPy generator with the same seed. Neither consumes gameplay draws.

The `ARC1` header stores side, bytes per chain, then three CRCs as little-endian 32-bit words. Each chain runs from the base image to a single texel. Planet and city use square-root-encoded linear colour with water coverage in alpha. The deck stores direct, scattered and first height moment weighted by opacity, then opacity. All four channels filter linearly. Relight the deck in the player. Keep the returned Paris pack for ground-level detail.

### Light through the arrays

With the CPU preset configured, run `pnpm bake --stage 10` to produce `flight-light.pack` from the complete `flight.pack`. This is the surface and actor lighting used on both dives and aboard the station. The material means in `data/flight.json` include the actual non-metallic fraction and cavity mask. Keep the sky and station light settings synchronised through `data/daybreak.json`.

The beam ends and all four corners of a solar cell can be inside a metal frame. Sampling visibility at a corner produced a black panel in the first bake. The ORR1 compiler chooses incident triangles by area, then samples the interior in proportion to the corner’s barycentric weight. It traces 192 cosine-weighted paths per unique vertex, separating the front and back hemispheres of double-sided sheets. Three diffuse bounces include reflected light, the solar key and sampled area lamps. Repeated moving parts keep just their local direct shadows. Full structures cast into the three-height corridor field sampled for the actors.

The surface block packs a square-root RGB return relative to open sky plus solar access. The corridor stores the fraction of the source blocked at each of three elevations. The two blocks have independent checksums. `pnpm stages:check` verifies the input signatures and walks both photovoltaic faces to catch a dark panel.
