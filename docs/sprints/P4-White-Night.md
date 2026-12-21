# P4 · White Night

[St. Petersburg dossier](../references/neva.md) · [M5 timings](../perf/2026-12-21-white-night.md) · [Ember Creek](P4-Australia.md) · [The Second Splash](../../audio/score/neva.json)

Open **HoldMyHand.app** and choose **Practice White Night**. The subtitle **Start in Australia** puts the pair just through the last opening in the fire. Take **Run all seven** to start in Paris. On the local web build append `?scene=neva&practice=pier` or `?scene=neva` to the player URL. Each ticket keeps its own score. The public flags stay off.

## One shot

The last fence in Ember Creek gives way to a granite wall. Across the joined hands, a band of reflected light replaces the fire. Dust thins into blue sky. The tank’s ring settles into the first bar of a waltz. Keep running upstream with the Neva on the left. The bridge is already opening.

The HUD moves to St. Petersburg halfway through the 660–680 m dissolve. The descent starts at 724 m. By 748 m the runners are 1.6 m closer to the river. The landing curves 32° to the left and straightens at 778 m, bringing the moving leaves of Palace Bridge around in front of the pair.

| From Paris | Look for | Move |
| --- | --- | --- |
| 690 and 703 m | A photographer unfolds a tripod. A wheeled orchestra case blocks the other side. | Steer where the cue points for each one. |
| 716 and 729 m | A concert banner hangs low. A second tripod opens by the first lion. | Slide, then steer around the tripod. |
| 744 m | The other lion raises its paw. A copper ball drops onto the steps, bounces across the path and falls into the river. | Jump the ball. Look for Her laugh on the way down. |
| 766 and 781 m | Mooring bitts and a striped canopy come into view as the path bends. | Steer past the iron and slide below the hem. |
| 795 and 808 m | A hawser crosses the boards. A rack of fenders blocks one side. A streak appears over the Neva. | Jump the rope and follow the steering cue. |
| 818 and 834 m | A single Asteroid hits open water. Spray rises off the left edge. The wave lifts a brass hinge in the landing. | Hold the line until the jump cue. Clear the hinge and run through the spray to 850 m. |

A/D or the arrow keys steer. Space jumps. S, C or the down arrow slides. Press Escape to pause, R to restart and M on the menu to switch hands.

## Review

| Role | Check |
| --- | --- |
| Master | Inspect the seven route tickets and five Practice starts, independent best scores and the contents of the extracted archive. |
| Gameplay | Compare the first six stages with the Ember Creek replay. Pause at the transition, during the lift and near impact. Take the ball hit once, recover and restart. |
| Character | Check the joined hands in the light change and descent with both grips. Follow Her reaction after the ball. Keep the skyline behind Her shoulders as the path bends. |
| Environment | Compare the arch, scrolls on the pedestal, waiting crowd, island silhouette and unlit Rostral Columns against the dossier. Check the alignment of the paw, ball, ropes and hinge. |
| Rendering | Inspect both ends of the dissolve. Follow the bridge and its reflection through the turn. Verify the falling rock, rising water and retreating foam with reduced motion. |
| Audio | Listen for Tin Sky yielding to The Second Splash. Check the change from paired steps on granite to paired steps on boards, the three strikes of the ball and the two splashes. |
| Engine | Exercise both base paths, missing-pack recovery, the keyboard and controller, native HUD, lighter renderer and local app launcher. Run the Direct3D 12 player on a Windows GPU. |

## Rebuild the study

From the root, use Blender 5.3 and Python with NumPy and SciPy. Fetch the approved `assets/stages/neva-sky.pack` before the studio pass.

```sh
python3 tools/stages/neva/surfaces.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/neva/build.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/neva/studio.py -- --save
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/neva/studio.py -- --proof eyepiece lion span surge
```

Open `out/stages/neva/White-Night.blend`. Its 36 camera markers pose the bridge, paw, ball, Asteroid and water for inspection. The timeline orders the views. The game ties motion to progress along the route. The study packs 30 material maps and the sky radiance. Omit `--proof` for 48-sample Cycles views at 1920 × 1080 and omit the camera names for all 36.

To rebuild the game lighting from the approved stage geometry use `pnpm bake --stage 7`. The bake traces 103,680 paths for 1,080 diffuse probes and 21,626,880 reflection rays across 22 viewpoints along the route. The player rasterizes the scene and samples the baked lighting, with live water, effects and moving reflections. The M5 trials used WebGPU with device tracing off. Repeating the full lighting bake with four and six workers produced the same bytes.

## Exit check

Run CTest for each preset and `pnpm check`, `pnpm stages:check`, `pnpm audio:check`, `pnpm character:check`, `pnpm hair:check` and `pnpm smoke`. On hardware WebGPU, run `pnpm smoke:neva`, `pnpm smoke:pier` and `node tests/smoke/native.mjs --neva`. After the web build on a Mac use `pnpm review:mac` and `node tests/smoke/launcher.mjs`.

| Replay | Ticks | Gates | Score | Hearts | Hash |
| --- | ---: | ---: | ---: | ---: | --- |
| [Paris to White Night](../../tests/sim/neva.hash) | 8,901 | 70 | 24,600 | 3 | `fcd0eb51` |
| [Practice White Night](../../tests/sim/pier.hash) | 2,060 | 10 | 3,600 | 3 | `7ecd53b7` |

Both grips matched at all 8,901 ticks on distance, stage, cue, obstacle, tension, hearts, cleared gates and score. The grip stayed inside the frame throughout the handoff and the final stage. Practice begins at tick 6,841. All 2,060 clean Practice steps reproduced the distance, hearts and final ten clearances in the full run. Practice resets the partial chain, shifting the intermediate bonuses after the third and seventh obstacles. Deliberately missing the lion’s ball cost a heart and extended the run by 101 ticks. The pair finished with 2,200 points and two hearts.

The review player passed both frozen installs, 105 CPU tests, 104 web tests and 114 JavaScript tests in a clean checkout. The 139 web files matched the app byte for byte. Packaging adds the review version record. The Mac ZIP matched all 145 files in the signed app. The launcher served only the 140 listed files. SwiftShader completed 1,800 steps under each web base path. An initial screenshot timed out during simultaneous test and render work. The retry used the same test and timeout after CTest and hardware smoke finished. The seven-stage runs used physical WebGPU.

The [player commit](https://github.com/creditunionfruitfly/holdmyhand/commit/2b5279c7ced7a4e7ddb24c843308e472ce811b3b) passed the [CPU, web and Windows jobs](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50817544658). The remaining device check is `pnpm smoke --build windows --scene neva` on a physical Windows GPU. Keep the public release separate from this review.
