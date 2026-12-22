# Riptide Radio · Mac review

[Five-stage review player](https://github.com/creditunionfruitfly/holdmyhand/commit/d997faabc671e0479c39010bea4fdd7f2c7bc8b2) · [Phase checks](../sprints/P4-Miami.md) · [Budget](../../data/performance-budget.json)

The December 21 review reached 60.0 fps through both rebuilt stages on an Apple M5 with 16 GiB. The first 720p run had a stutter near the Tokyo awning that did not recur on the same course with the same hand, resolution and seed. Start with **Automatic**. **Use lighter renderer** remains available if other work is competing for the GPU.

## Three consecutive runs

Use `pnpm perf --stage 5 --scene miami --build web --no-log --hand left`, repeat with `--hand right`, then repeat the first run. The WebGPU timing build requested timestamp queries on Apple Metal 3, used seed 94309208, preloaded sound and played all five stages. Chromium muted the output. The game audio graph remained active. The launcher ships without profiling. The game calibrates on the moving pair before the start and holds the selected pixel budget during the run.

| Start UTC | Hand | Internal pixels | Pictures | fps | GPU p95 / p99 ms | Submit p95 ms | Long intervals |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| 04:49:36 | left | 1280 × 720 | 5,515 | 58.8 | 15.14 / 18.81 | 2.90 | 25 |
| 04:51:21 | right | 1088 × 612 | 5,619 | 60.0 | 13.70 / 15.34 | 1.80 | 0 |
| 04:53:08 | left | 1280 × 720 | 5,624 | 60.0 | 14.81 / 15.86 | 1.40 | 0 |

A long interval exceeds twice the median interval of that trial. All three trials met the GPU and submission budgets over the full run. The first exceeded the GPU budget locally in Tokyo and the final dissolve. Twenty of its 25 long intervals fell between 345 and 355 m. Delivery in the five metres from 350 m averaged 39.01 ms on that run and 16.66 ms on the repeat. The data do not isolate a cause. Keep that section in the regression route.

## Tokyo and Miami Beach

GPU times below come from the timing build. Light, scene and resolve can overlap. Each transition includes the intervals straddling its boundaries.

| Start UTC | Section | fps | Long | Light p95 ms | Scene p95 ms | Resolve p95 ms | GPU p95 / p99 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 04:49:36 | Tokyo | 55.1 | 22 | 0.98 | 18.48 | 17.17 | 19.60 / 38.34 |
| 04:49:36 | Dissolve | 54.7 | 0 | 0.66 | 15.40 | 15.27 | 18.09 / 19.53 |
| 04:49:36 | Miami Beach | 59.8 | 1 | 0.66 | 13.70 | 12.91 | 14.55 / 15.73 |
| 04:51:21 | Tokyo | 60.0 | 0 | 0.85 | 12.12 | 11.40 | 13.11 / 14.29 |
| 04:51:21 | Dissolve | 60.0 | 0 | 0.72 | 12.91 | 11.14 | 13.89 / 15.86 |
| 04:51:21 | Miami Beach | 60.0 | 0 | 0.79 | 12.71 | 11.53 | 13.63 / 15.66 |
| 04:53:08 | Tokyo | 60.0 | 0 | 0.85 | 13.63 | 12.85 | 14.55 / 15.66 |
| 04:53:08 | Dissolve | 60.0 | 0 | 0.59 | 14.02 | 12.71 | 14.81 / 15.86 |
| 04:53:08 | Miami Beach | 60.0 | 0 | 0.72 | 13.96 | 13.17 | 14.88 / 15.53 |

The final 720p run averaged 60.0 fps on all four transitions. Worst delivery intervals in route order were 17.70, 17.80, 17.80 and 17.80 ms. The two late stages use precomputed lighting. Use these measurements for real-time performance. The Cycles studies and frame-by-frame Cinematic recording show the art at higher sampling settings.

## Playback verification

The local app serves 110 files totalling 656,694,698 bytes, including 654,582,360 bytes of assets. We compared each payload with the web output and the trial app, excluding the version record. The signed bundle passed verification again after extraction. The Mac app hosts the web player on loopback, with a separate browser profile.

Both hands cleared all 50 gates with three hearts and 17,100 points. The two URL prefixes gave identical distance, clear count, score and health for all 5,630 ticks. The late start finished at 3,600 points. Intentionally missing the first wake left two hearts and 2,200 points. The launcher tests cover the Miami and Tokyo late starts, shorter runs, mute persistence, sound preloading, steering, restart and return. The physical Windows GPU check remains open.
