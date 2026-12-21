# P4 · Ember Creek

[Stage dossier](../references/australia.md) · [M5 timings](../perf/2026-12-21-ember-creek.md) · [Miami Beach](P4-Miami.md) · [Tin Sky](../../audio/score/australia.json)

Open **HoldMyHand.app** and choose **Run all six** for the full journey. Click **Practice Australia** (labelled **Start in Miami**) to rehearse the final transition. On the web, use `?scene=australia` or `?scene=australia&practice=creek` on the local review URL. Both use the same 60 Hz simulation. The public flags stay off.

## One shot

The last speedboat wake crosses the Miami pier at 525 m. Practice picks up at tick 5,542 when both runners have cleared the water. The transition starts at 530 m. By 538 m a wall of spray has swept in from the left. The change from blue sky to smoke, the shift in the light on Her sleeve, and the gravel replacing the boards follow the same front. The HUD changes at 540 m. At 544 m red clay fills the foreground. The transition ends at 550 m with ten metres to the first rolling rock.

| From Paris | Passing cue |
| --- | --- |
| 560 and 570 m | Steer around the first rock and jump the fallen trunk. |
| 580 and 590 m | Pass the first mob, then slide under the fork of the gum. |
| 600 and 610 m | Dodge the second rock and take the opening in the fire line. |
| 620 and 630 m | Jump the trunk, then give the second group room to cross. |
| 640 and 650 m | Slide once more and take the opposite gap. The ridge is ten metres ahead. |

Use the direction shown on the HUD. Both hands are playable. A missed animal crossing costs one heart and the animal turns away.

## Review

| Role | What to check |
| --- | --- |
| Master | Keep the six distances, four Practice starts and their saved best scores separate. Verify the 126-file allowlist and the archive after extraction. |
| Gameplay | Check every gate from both sides. Pause at the middle of the handoff, resume, miss the first mob and restart. Compare the late start with the final 1,386 ticks of the route. |
| Character | Follow the grip, sleeve and eyeline under the inland key. Check the animals’ planted hind feet, ear follow-through and tail clearance in both directions. |
| Environment | Look along the screen-left Miami curb at 432 m, then over the ironstone ledges and into the shearing yard. Compare the stone, log, branch and lane edges with the contact marks. |
| Rendering | Inspect the world and sky at both limits of the dissolve. Check the three depths of flame, charcoal, cinders and contact shadows. Inspect the vertex uploads for the second Tokyo group and both mobs. |
| Audio | Listen across the change from Riptide Radio to Tin Sky. Spot two windpumps, 36 paired landings, two fire fronts, cinders and the ridge cue. Check the first downbeat at the Practice offset. |
| Engine | Try both web base paths, missing lighting data, the native HUD, external URL rejection, renderer choice, hand changes and every route back to Paris. Check the Direct3D 12 player on a physical GPU. |

## Rebuild the studio

Use Blender 5.3, Python, NumPy and SciPy from the repository root. Fetch the approved Australia sky pack before running the last two commands. The export scripts create original materials, the road and two skinned casts under `out/stages/australia/`.

```sh
python3 tools/stages/australia/surfaces.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/australia/build.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/australia/mob.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/australia/studio.py -- --save
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/stages/australia/studio.py -- --proof eye leap toes sparks
```

Open `out/stages/australia/Ember-Creek.blend`. Its 28 camera markers share the 238-frame timeline. Each mob has four separately skinned animals and an 88-bone rig. The two clips start together in Blender. The game cues them at separate crossings.

The file contains 21 material maps, the sky radiance and six emission and transmission maps for one instant of the two fires. Omit `--proof` for 48-sample Cycles views at 1920 × 1080. Omit the camera list for all 28 views. The player uses the baked probe field, real-time rasterization and animated flames.

## Exit check

Run `pnpm check`, `pnpm stages:check`, `pnpm audio:check` and CTest for each preset. Run `pnpm smoke:australia`, `pnpm smoke:creek` and `node tests/smoke/native.mjs --australia` with hardware WebGPU. Keep the Tokyo and Miami replays in the regression set. After building the web preset on a Mac, run `pnpm review:mac` and `node tests/smoke/launcher.mjs`.

| Replay | Ticks | Gates | Score | Hearts | Hash |
| --- | ---: | ---: | ---: | ---: | --- |
| [Paris to Ember Creek](../../tests/sim/australia.hash) | 6,928 | 60 | 21,000 | 3 | `da2aa686` |
| [Practice Australia](../../tests/sim/creek.hash) | 1,386 | 10 | 3,600 | 3 | `3858d192` |

Both hands reached 660 m with matching distance, stage, score, clear count and hearts on all 6,928 ticks. The clean Practice route matched the last 1,386 ticks of the six-stage run. Letting the first mob catch the pair cost one heart. The run finished at tick 6,997 with 1,900 points and two hearts.

The screen-left Miami curb was checked again at ticks 4,500–4,679. Starting in Miami Practice reproduced the distance and grip at each of the 180 ticks in the six-stage course. The 660 × 330 crop at (0, 500) in the 1920 × 1080 Cinematic view differed from the [repaired player](https://github.com/creditunionfruitfly/holdmyhand/commit/b50443145a08e6bc8f860f1493edc26b36fd3752) by at most one 8-bit step in any channel. Of 39,204,000 pixel samples, 3,234 changed.

The clean checkout passed both frozen installs, 102 CPU tests, 101 web tests and 111 JavaScript tests. The software smoke test completed 1,800 ticks under both web base paths. Hardware WebGPU covered the six-stage course, both Practice outcomes, missing-pack recovery to Paris, the native HUD at two sizes and the shorter Tokyo and Miami routes. All 131 files in the Mac ZIP matched the installed bundle, including 126 served files.

The [review player](https://github.com/creditunionfruitfly/holdmyhand/commit/cb35696b401a6301526a8c0ea8e7c56826228880) passed the [CPU, web and Windows jobs](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50776153338). On a Windows GPU machine, run `pnpm smoke --build windows --scene australia` for the outstanding device check. Keep release and public deployment separate from this review.
