# P4 · Riptide Radio

[Miami Beach](../references/miami.md) · [Electric Rain](../references/tokyo.md) · [Frame times](../perf/2026-12-21-riptide-radio.md) · [Run it](../../README.md#getting-started)

The local review carries the Paris run through the Temple, the Sahara and Tokyo to the Miami Beach pier. Choose **Practice Miami** to start in Tokyo at the end of the storm. To inspect the two groups of commuters, select **End in Tokyo** and **Practice Tokyo**.

## The shot

The dissolve starts at 405 m. At 415 m the light crosses the grip. By 425 m the promenade fills the frame. Position, hand, inputs, damage and the score survive the crossing. Speedboats turn out past the edge of the walk, sending breakers across the path at 474 and 525 m. Land together and run through the arch at 535 m.

| Role | Review |
| --- | --- |
| Master | Keep five tickets, three late starts and their best scores distinct. Check that the local review uses its own save channel and that the public flags stay off. |
| Environment | Compare the original Deco hotels, balconies, tower decks, sailing groups and furnished counters against the dossier. Inspect the rebuilt shops, bikes, scooters, station and waiting commuters on both sides of the Tokyo crossing. |
| Gameplay | Exercise every cue, each miss and the terminal states with both grips. Keep the late start on the full route clock and score only the last ten gates. |
| Character | Inspect hand contact, hair and the look back against cloud, sun and moving signs. Keep the two six-person groups in step with their contact shadows. Check wrists, umbrella clearance and planted shoes. |
| Rendering | Inspect wet reflections and light below the awnings. Follow the return from neon to sun on the shared pair. Track the wakes, hull reflections and foam through both turns. |
| Audio | Listen for the first downbeat of Riptide Radio, the shift in footfalls from asphalt to paving and each engine leading its wake. Confirm that switching hands leaves the boats on the seaward side. |
| Engine | Start from the app, test both web prefixes, check asset failure recovery, confirm no reads over the network during play and measure the transitions on a timing build. |

## Inspect the sets

The [Tokyo instructions](../references/tokyo.md#inspect-the-moving-district) rebuild both armatures, their NLA strips and the gameplay camera. For Miami, run these commands at the root with Blender 5.3, Python, NumPy and SciPy. The local sky pack must be present.

```sh
python3 tools/stages/miami/surfaces.py
blender -b --factory-startup --python-exit-code 1 -P tools/stages/miami/build.py
blender -b --factory-startup --python-exit-code 1 -P tools/stages/miami/studio.py -- --save
blender -b --factory-startup --python-exit-code 1 -P tools/stages/miami/studio.py -- --proof eye bar tower bank pier
```

Open `out/stages/miami/Riptide-Radio.blend`. Each frame selects a camera. Remove `--proof` for the 1080p Cycles settings. Omit the list to render all 22 angles. These are lighting and modelling studies. Use the running player to judge the dissolve, foam, cues and frame delivery.

## Exit check

Compare the [full run](../../tests/sim/miami.hash) and [late start](../../tests/sim/breaker.hash) across the three presets. Run `pnpm smoke:miami`, `pnpm smoke:breaker`, `pnpm smoke:tokyo`, `pnpm smoke:canyon` and `node tests/smoke/native.mjs --miami`. The five-stage replay ends with 50 clears, 17,100 points and three hearts at tick 5,630. The late start covers 1,370 ticks for 3,600 points. On a Mac, build with `pnpm review:mac` after the web preset and run `node tests/smoke/launcher.mjs`. The [app commit](https://github.com/creditunionfruitfly/holdmyhand/commit/d997faabc671e0479c39010bea4fdd7f2c7bc8b2) passed [CPU, web and Windows CI](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50730217256). Windows sign-off still needs the Direct3D 12 player on a physical GPU.
