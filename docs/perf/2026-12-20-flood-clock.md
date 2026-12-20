# Paris and the Flood Clock

The local build at 2dd1859 includes the first two stages. The [plan](../sprints/D5.md) and [colour study](../decisions/0007-flood-colour.md) describe the crossing. Both sets and the audio bank were ready before launch. No live probe solve ran in these trials.

## December 20 · Apple M5, 16 GiB

Run `pnpm perf --stage 2 --scene journey --build web --hand left --no-log` and repeat with `--hand right`. The renderer selected 1280 × 720 with 128 moving guides for each. The stereo graph ran with muted device output. These were sequential hardware trials with no other project builds running. Other desktop activity was uncontrolled.

| Metric | Left | Right |
| --- | ---: | ---: |
| Moving frames | 2,041 | 2,042 |
| Frames per second | 60.0 | 60.0 |
| Frame interval p95, ms | 17.40 | 17.40 |
| GPU span p95 / p99, ms | 13.83 / 15.07 | 13.76 / 14.88 |
| Light pass p95, ms | 0.72 | 0.85 |
| Scene pass p95, ms | 12.71 | 12.65 |
| Resolve p95, ms | 11.53 | 11.47 |
| CPU submission p95, ms | 0.90 | 0.90 |
| Interval above twice the median | 0 | 0 |
| 80–100 m, frames per second | 60.0 | 60.0 |
| 80–100 m, longest interval, ms | 17.60 | 17.50 |
| 80–100 m, GPU p95, ms | 14.29 | 13.70 |

Individual GPU passes overlap. See the [timing notes](README.md) for interpretation. The captures started at 18:51:39 and 18:52:20 UTC. They measure the browser frame loop. End-to-end display latency and physical controller response require a separate test.

## Character and replay

Both routes retained their original seed and fixed step. A clean Journey took 2,047 ticks and crossed 20 gates at 190 m with all hearts and 6,000 points. The paired hair sweep at 512 moving guides checked every step and half-step against the animated surfaces with both grips. It passed 8,188 poses on the clean line and 8,164 with an early brush. Run `out/cpu/tests/drape-tests assets/character --journey-full` and repeat with `--journey-brush-full`.

Keep the public defaults off until the Windows hardware review and approvals are in. Run the player with `--scene journey` for this crossing. This is independent of the Foundation tag and its owner's Windows smoke gate.
