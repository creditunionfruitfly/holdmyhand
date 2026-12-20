# Electric Rain · Mac review

On December 20 the sound-on four-stage run at [dc5ccb0](https://github.com/creditunionfruitfly/holdmyhand/commit/dc5ccb0c8503e815662fb53d00750b3d61eab696) averaged 60.0 fps on an Apple M5 with 16 GiB. The automatic renderer chose 1088 × 612 for this pass. The earlier 1280 × 720 pass had six long intervals. Leave the automatic setting in place for the review and keep the lighter option available.

## Conditions

Run `pnpm perf --stage 4 --scene tokyo --build web --no-log --hand right` after building the web preset. Repeat with `--hand left`. The measurement uses the timing build of the web player on Apple Metal 3, a standard gamepad replay, the automatic startup calibration and the full sound bank. The output device is muted in the test browser. Simulation runs at 60 Hz. The timing report counts submitted pictures separately from the 4,332 simulation steps.

The first two passes used the reflection changes in [c09910d](https://github.com/creditunionfruitfly/holdmyhand/commit/c09910dd06d261913ea13a07ec60725e5153513c) before commit. The last pass includes the launcher change. The shipped player files matched the trial byte for byte, with a new version record. The review app omits timing instrumentation. All trials used the same seed, 94309208.

| UTC | Hand | Pixels | fps | GPU p95 / p99 ms | Submit p95 ms | Long intervals |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 23:03:32 | Right | 1280 × 720 | 59.2 | 14.02 / 15.99 | 2.40 | 6 |
| 23:05:08 | Left | 1088 × 612 | 59.9 | 14.61 / 15.99 | 1.80 | 0 |
| 23:13:33 | Right | 1088 × 612 | 60.0 | 13.83 / 14.88 | 1.60 | 0 |

A long interval exceeds twice the median for that run. The [budget](../../data/performance-budget.json) applies to the whole run. At 720p the last transition averaged 52.2 fps with a GPU p95 of 17.43 ms and one long interval. Tokyo averaged 58.1 with five more. At 612p both grips averaged 60.0 from 295 to 315 m and from 315 to 410 m. The left grip dipped to 58.6 at the preceding Temple exit, with a 30.70 ms worst interval. System load varied. These trials cannot isolate resolution as the cause of the differences.

## Packaged revision, right grip

| Section | fps | Worst interval in ms | GPU p95 / p99 ms | Submit p95 ms |
| --- | ---: | ---: | ---: | ---: |
| River to Temple, 80–100 m | 60.0 | 17.70 | 14.42 / 17.04 | 3.00 |
| Temple to Sahara, 185–205 m | 60.0 | 17.70 | 13.89 / 14.75 | 1.90 |
| Sahara to Tokyo, 295–315 m | 60.0 | 17.70 | 14.09 / 15.66 | 1.30 |
| Tokyo, 315–410 m | 60.0 | 17.70 | 13.63 / 14.75 | 1.60 |

The [street bake](../../tools/bake/neon.cpp) traces the static set offline. It uses 153,216 paths for 1,596 irradiance probes and 8,388,608 reflected rays for 64 views of 256 × 128 pixels. The player rasterizes the scene and reprojects the two closest views using depth. The express lamps, amber eyes, whisker and wake use their moving transforms. The probe and reflection data stay resident throughout the run.

## Payload and coverage

The local review serves 93 files. The 59 approved assets total 451,031,176 bytes. Tokyo adds 52,533,272 bytes of scenery and lighting and 50,925,112 bytes of audio on disk. Only the selected route's ambience is decoded. The shorter routes keep their own banks. Public defaults stay off.

Use `pnpm smoke:tokyo` on hardware to check both grips under the two URL prefixes, all three changes of scenery, every gate, restart, score isolation and the recovery link. Use `pnpm smoke:canyon` for the late start and the missed whisker. Check the Direct3D 12 build separately with `pnpm smoke --build windows --scene tokyo`. A physical Windows GPU run is still outstanding.
