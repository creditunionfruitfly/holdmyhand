# White Night · M5 review

[Review player](https://github.com/creditunionfruitfly/holdmyhand/commit/2b5279c7ced7a4e7ddb24c843308e472ce811b3b) · [Phase checks](../sprints/P4-White-Night.md) · [Method](README.md) · [Budget](../../data/performance-budget.json)

Start with **Automatic** on the 16 GiB Apple M5. Both grips averaged 60.0 fps at 1280 × 720. **Use lighter renderer** chose 960 × 540 and also averaged 60.0 fps. At this load, the loss of resolution bought little additional headroom. Automatic can make a different decision on each launch. It chose 1088 × 612 in the launcher trial and two of the short Practice runs.

## Seven stages in real time

The profiled player used WebGPU on Apple Metal 3, BC textures, one scene sample, GPU timestamps, a 1280 × 720 viewport and sound enabled with the Chromium output muted. Each trial started in Paris, used seed 94309208 and cleared all 70 obstacles with three hearts on simulation tick 8,901. The live clock kept running between calls. The view can render fewer frames than simulation steps. The films use a separate capture method.

Run `pnpm perf --build web --stage 7 --scene neva --no-log --quality auto --hand left`, repeat with `--hand right` and use `--quality performance --hand left` for the lighter pass. Each trial saves the samples, result and final screen under `out/perf/web/runs/`. Times in the tables are milliseconds. The starts are in UTC on 21 December 2026.

| Start | Setting | Render pixels | Frames | fps | Long | Delivery p95 | GPU p95 / p99 | CPU p95 | Submit p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 14:02:41 | Automatic · left | 1280 × 720 | 8,893 | 60.0 | 0 | 17.80 | 14.16 / 15.07 | 5.40 | 1.60 |
| 14:06:32 | Automatic · right | 1280 × 720 | 8,895 | 60.0 | 0 | 17.70 | 13.89 / 14.48 | 5.20 | 1.60 |
| 14:09:06 | Lighter · left | 960 × 540 | 8,895 | 60.0 | 0 | 17.70 | 14.09 / 14.81 | 5.20 | 1.60 |

A long interval exceeds twice that trial’s median frame interval. All three passed the 16.67 ms GPU p95, 20 ms GPU p99 and 4 ms submission p95 budgets. Delivery includes browser pacing. Passing those GPU budgets still allows individual presentation intervals above 16.67 ms.

## From the last fire line

The 660–680 m dissolve includes the intervals across each endpoint. The Asteroid window runs from the first visible streak at 802 m to the 850 m finish and overlaps the main White Night section. GPU passes also overlap.

| Run | Metres | fps | Long | Delivery p95 | Light p95 | Scene p95 | Resolve p95 | GPU p95 / p99 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 14:02:41 | 660–680 | 60.0 | 0 | 17.80 | 0.66 | 13.11 | 12.06 | 13.76 / 16.25 |
| 14:02:41 | 680–850 | 60.0 | 0 | 17.70 | 0.79 | 13.11 | 12.45 | 13.89 / 14.55 |
| 14:02:41 | 802–850 | 60.0 | 0 | 17.70 | 0.79 | 12.91 | 12.58 | 13.89 / 14.55 |
| 14:06:32 | 660–680 | 60.0 | 0 | 17.70 | 0.59 | 13.04 | 11.80 | 13.70 / 15.01 |
| 14:06:32 | 680–850 | 60.0 | 0 | 17.70 | 0.66 | 13.11 | 12.52 | 13.96 / 14.48 |
| 14:06:32 | 802–850 | 60.0 | 0 | 17.60 | 0.66 | 13.17 | 12.71 | 14.02 / 14.61 |
| 14:09:06 | 660–680 | 60.0 | 0 | 17.60 | 0.66 | 13.43 | 11.53 | 13.96 / 14.55 |
| 14:09:06 | 680–850 | 60.0 | 0 | 17.50 | 0.85 | 13.04 | 12.06 | 13.76 / 14.35 |
| 14:09:06 | 802–850 | 60.0 | 0 | 17.50 | 0.85 | 12.98 | 12.26 | 13.70 / 14.29 |

The longest delivery intervals during the dissolve were 18.10, 18.00, 18.00 ms in run order. Splitting 660–850 m into five-metre sections placed the highest GPU p95 for both Automatic runs at 660–665 m (16.25 and 14.88 ms). The lighter run peaked at 715–720 m (14.35 ms).

## Keyboard response

Six independent Practice runs used the signed review app’s files under the nested base path. Each ran with sound and real browser keyboard events, without the virtual controller. Four steering inputs sampled the dissolve. A cue reader then steered as needed, jumped three times and ducked twice. Every run finished with ten clears, 3,600 points and three hearts. The reduced-motion trials checked all seven comfort settings at the start and finish.

The probe observed the event timestamp, handler, first simulation advance, submission containing the first affected interpolated pose and the GPU queue completion callback. For steering it checked the sign of displacement on both the runner and the rendered pose. For a jump or a slide it checked the action and its positive pose weight. These software timestamps exclude keyboard scan and display scanout.

| Setting | Hand | Pixels | Inputs | fps | Submission median / p95 | Queue completion p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Automatic | left | 1088 × 612 | 12 | 60.0 | 18.4 / 19.8 | 36.3 |
| Automatic | right | 1280 × 720 | 12 | 60.0 | 18.4 / 19.5 | 36.9 |
| Automatic · reduced motion | left | 1088 × 612 | 12 | 60.0 | 18.4 / 18.9 | 36.7 |
| Automatic · reduced motion | right | 1280 × 720 | 12 | 60.0 | 18.3 / 19.0 | 44.4 |
| Lighter | left | 960 × 540 | 12 | 60.0 | 17.9 / 19.4 | 36.0 |
| Lighter | right | 960 × 540 | 12 | 60.0 | 18.1 / 20.0 | 37.2 |

Across all 72 key presses, median time to submission was 18.4 ms and p95 was 19.4 ms. Median queue completion was 35.1 ms and p95 was 36.7 ms. These results describe this machine and background load. The Direct3D 12 player still needs a physical Windows GPU trial.
