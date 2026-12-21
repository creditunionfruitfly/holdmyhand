# P4 · Blue Passage

[Antarctica dossier](../references/polar.md) · [M5 measurements](../perf/2026-12-21-blue-passage.md) · [White Night](P4-White-Night.md) · [Below the Blue](../../audio/score/polar.json)

## Play the eight-stage review at 3b68d48a

In **HoldMyHand.app** select **Practice Antarctica**. Start on the Neva in the wake of the Asteroid. The last of the spray freezes over the landing, the raised leaves of Palace Bridge become rock faces and a seam of frost travels across the joined hands. The view stays with the pair. The route label changes at 860 m, halfway through the 850–870 m transition. The first warning waits until the change is complete.

A and D or the arrow keys steer. Space jumps. S, C or the down arrow slides. Press Escape to pause, R to restart and M on the menu to switch hands. **Run all eight** starts in Paris. To finish at the previous stage, select **End in St. Petersburg**.

| Distance from Paris | What to look for | Move |
| --- | --- | --- |
| 878 m | The first blue crack. Nine gentoos occupy a separate rock shelf on the left. | Jump the crack. Leave the birds in peace. |
| 895 m | A blade of ice marks the cave mouth. | Steer to the open side. |
| 913 m | Ice hangs low as the track descends 1.6 m. | Slide under the arch. |
| 931 m | A column stands between two skylights. | Follow the steering cue. |
| 950 m | A second crevasse crosses the blue floor. | Jump the gap. |
| 970 m | A low shelf cuts across the climb back to daylight. | Slide a second time. |
| 987 m | Powder comes down one side of the slope. | Move away from the avalanche core. |
| 1,004 m | A free-standing blade sits on the bend. | Follow the steering cue. |
| 1,021 m | A second avalanche rolls in. | Steer away and stay on the shelf. |
| 1,048 m | A block breaks off at 1,024 m and falls into the inlet at 1,038 m. The wave opens a fracture ahead. | Wait for the jump cue. The finish is 22 m beyond the crack. |

## Inspect

- **Gameplay** · Compare both hands on the same seed. Lose one heart at each new gate in separate runs. Confirm that three hits freeze the clock and that Practice has its own best score.
- **Character** · Follow the grip from the landing to the cave. Watch the look back by the column, the crosswind during each slide of snow and the lift of the spray. The moving hair must never steer the run.
- **Environment** · Check the birds’ feet and the flag shadows, then the changing width of the daylight bands on the ice. Scrub the five pieces of the falling block through the split, impact and wash. The [Blender instructions](../references/polar.md#inspect-in-blender) include a portable file check.
- **Rendering** · Inspect the turning shore, the blue face of the crack, the ceiling reflection, the softened snow edges and the light on both hands. Compare the cave in motion against the studio. Floor reflections, drift, exposure and the frost dissolve belong to the player.
- **Audio** · Listen for the last river phrase giving way to the glass figure in *Below the Blue*. Hear the two gentoo calls on the left, the dry crunch turning to bright footfalls, powder on the seeded side, and distinct fracture, water entry and wash sounds.
- **Engine** · Verify audio on and off, both URL depths, keyboard and controller, native HUD, reduced motion and the fallback to Paris. Test the extracted local launcher and the Windows GPU player separately.
- **Master** · Check all eight route tickets and six Practice starts, the archive boundary and the lossless site. Keep the public switches off for the review.

## Light and geometry

The [kit](../../tools/stages/polar) uses a 5.2 m running strip and a 20° turn. The checked scene has 371 nodes, 24 surface maps, 952,725 vertices and 812,322 submitted triangles. The surface maps, original sky, geometry and light are separate from the reference material.

`pnpm bake --stage 8` rebuilds the sky and light pack. The bake traced 181,440 paths for 1,890 diffuse probes, 102,236,160 surface access rays, 2,511,360 rays for reflected cave depth and 50,135,040 rays across 34 views of the inlet. It stores lighting for 683,865 fixed vertices. The player uses WebGPU or Direct3D 12 rasterization with the baked light. The 48-sample Cycles studies are offline.

Two worker counts reproduced the light pack with SHA-256 `efc7dbcbfd0e079ba0fe007d86a38b3b5b198e32129be81748d4a4081f59e55f`.

## Exit check

Use CTest on each preset. Run `pnpm check`, `pnpm stages:check`, `pnpm audio:check`, `pnpm character:check`, `pnpm hair:check` and `pnpm smoke`. On physical WebGPU, run `pnpm smoke:polar`, `pnpm smoke:shelf` and `node tests/smoke/native.mjs --polar`. On a Windows GPU use `pnpm smoke --build windows --scene polar`.

| Replay at seed 94309208 | Ticks | Gates | Points | Hearts | Hash |
| --- | ---: | ---: | ---: | ---: | --- |
| [Paris to the inlet](../../tests/sim/polar.hash) | 11,185 | 80 | 28,500 | 3 | `379f9b2a` |
| [Practice Antarctica](../../tests/sim/shelf.hash) | 2,434 | 10 | 3,600 | 3 | `e95f5777` |

[The review player](https://github.com/creditunionfruitfly/holdmyhand/commit/3b68d48a8ee4c13e3175436a006f5886cfb235c6) starts Practice on tick 8,751. The two hands matched at every simulation step. The Practice route matched the corresponding distance and gate count for the final 2,434 steps. Missing the first crack in the right-hand rehearsal ended with two hearts and 1,800 points. The seven-stage replay remains `fcd0eb51`.

Both frozen installs passed in the clean checkout. The 109 CPU, 108 web and 119 JavaScript checks passed. All 154 player files matched the local app. The launcher adds a build record. The compressed preview occupied 708,343,317 bytes. A Chromium check under the nested base decoded 120 assets to 1,248,957,099 bytes and matched all 120 SHA-256 digests. At each tick the compressed preview reproduced the original runs for both hands, including the missed jump in Practice.

All 121 LFS assets matched their object IDs in the workspace and clean checkout. All sidecars matched byte for byte. The extra Paris source pack supplies the separate native texture tier. Running `pnpm assets --tier full` in the clean checkout reproduced the original 148,989,502-byte pack with SHA-256 `1cf7b3cd2591ecf3504aaad177f5d725c6f9fbe0d43a0f5e20e275e8e88aae68`.

The [CPU](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50898467843/job/157112492667), [web](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50898467843/job/157112491771) and [Windows](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50898467843/job/157112492381) jobs passed on the review player. The Windows job passed 111 tests and packaged the Direct3D 12 build. The [archive test correction](https://github.com/creditunionfruitfly/holdmyhand/commit/0dc8440ec76aac9125effd880c9ef63728ae9412) lets Windows check restoration without Info-ZIP.

The local review leaves the public route disabled. Physical Windows gameplay and owner approval remain separate gates.
