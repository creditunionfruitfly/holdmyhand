# ADR 0007 · Carry daylight through the Flood Clock

Proposed for [P4](../sprints/D5.md). Review the same views on Direct3D 12 before sign-off.

## Decision

Keep [study E](0004-quay-colour.md) on both sides of the moving boundary. Use a single white balance and exposure for the shot. The warm sun leaves the pair as the stone and spray pick up the blue return from the baked chamber grid. Grade the scene in linear light, then resolve and apply the shared display curve. Keep the dark-to-light pupil response separate from camera exposure.

The [chamber settings](../../data/temple.json) describe the sky tint, water veil, light gain and sun leakage. The gain matches ambient blue at hand height. Warm glass and the thin line on the floor add light locally. Keep the display curve independent of run distance, handedness, pause and the on-screen stage label.

## Matched views

In the same WebGPU build (b1132f8) on the M5, compare three versions of the return value of `quayLinear` in [coverage.slang](../../shaders/coverage.slang). Keep the initial sensor transform, tone input, temporal history, lamps, bloom limits and camera motion identical. The neutral control uses `c/(1+c)`, the filmic control uses `filmicShoulder(c)`, and E uses the production mix. Change only the display pass in isolated test builds.

Use the default clean Journey, left grip, one scene sample, 128 moving guides, 1280 × 720 for both render and display. Advance at exactly 60 ticks per second with the [controller](../../tests/smoke/route.mjs). All 2,047 recorded samples agreed in course distance, actions, grip position and reaction. Capture the river at tick 870, the threshold at 1,001 and the first turn inside at 1,216. Also inspect the last pendulum at 156 m and the clock at 189 m.

| Measurement | Neutral | Filmic | E |
| --- | ---: | ---: | ---: |
| River sky, red minus blue | 34.4 | 76.1 | 76.0 |
| Two hands at the threshold, luma difference | 38.1 | 42.2 | 52.0 |
| Cheek during the turn, luma | 132.0 | 132.6 | 146.6 |
| Cheek during the turn, red minus blue | 37.8 | 50.9 | 35.0 |
| Hair during the turn, luma range | 26.6 | 30.1 | 36.6 |

Values are means in 8-bit display RGB or Rec.709-weighted display luma. The range is the 90th percentile minus the 10th. Measure half-open pixel rectangles from the upper left. Sky spans (1010,120)–(1150,174). The two skin areas span (630,494)–(665,511) and (623,536)–(688,565). Cheek spans (605,249)–(622,272) and hair spans (559,211)–(591,262).

E retained the peach horizon, separated the two hands under mixed light and kept the copper in the hair without pushing the cheek toward orange. None of the sampled regions clipped to black or had a channel at 255. Recheck these views if the HDR field, skin albedo, camera or resolve changes.
