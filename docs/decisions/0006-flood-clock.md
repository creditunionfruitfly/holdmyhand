# ADR 0006 · One live route through two resident sets

The first P4 review has two known sets. Load both before enabling Journey. Keep the Paris-only path available on the same device. A missing temple asset must leave a useful load error and a way back to Paris.

## Crossing the river

Measure distance from the same starting line for both sets. Keep the grip, gait, replay, score and audio clocks alive. The point of no return for the last Paris obstacle precedes the morph. Reserve a clear approach to the first temple obstacle. The controls remain live over the entire span.

Use the same noise evaluated in track metres for both draws. Below a moving threshold keep the quay. At and above it keep the temple. Write opaque depth for each retained fragment. Make the advancing edge visible on the paving and let daylight persist through the first roof opening. The actors receive both light fields near the threshold and never participate in the discard. Use one display transform and keep the temporal history across the change.

## Constraints

The game can fill unused space in its existing lighting atlas. Tile 8 stores ten reflection levels and two pavement strips, leaving a square of two by two reflection faces in its lower right corner. The river has its own projection in tile 9. Use the spare square for the incoming light field. The static sets carry baked visibility. Keep moving hazards clear of the morph and keep contact shadows on the pair throughout.

This approach supports one pair of preloaded sets with a known clear span. It does not solve the general case of arbitrary live overlap. Paged streaming, projected curvature, clipping moving shadow casters and mutable irradiance textures remain separate engine work under the [fork policy](0001-raysynapse-fork.md).
