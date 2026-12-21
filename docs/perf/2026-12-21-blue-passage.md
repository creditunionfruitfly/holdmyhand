# Blue Passage · M5 review

[Review player](https://github.com/creditunionfruitfly/holdmyhand/commit/3b68d48a8ee4c13e3175436a006f5886cfb235c6) · [Practice route](../sprints/P4-Blue-Passage.md) · [Method](README.md) · [Frame budgets](../../data/performance-budget.json)

Start with **Automatic**. Both hands averaged 60.0 fps on the Apple M5 with 16 GiB. Both runs chose 1088 × 612 and finished with all three hearts. The 850–870 m dissolve took about 3.5 seconds. Its longest observed delivery interval was 18.2 ms across the two runs.

## Paris to Antarctica

Each timing trial started in a new Chromium session on 21 December 2026. The WebGPU adapter reported Apple Metal 3, BC textures and GPU timestamps. We used a 1280 × 720 viewport with one scene sample. The game mixed sound while the browser muted its output. The simulation ran on its own clock at seed 94309208. Each run cleared 80 gates at 1,070 m, finishing on tick 11,185 with 28,500 points.

The table counts frames received by the timing tool. The clock can advance several simulation steps between rendered frames. GPU passes overlap. Starts are in UTC and timings in milliseconds.

| Start | Setting | Render pixels | Frames | fps | Long | Delivery p95 | GPU p95 / p99 | CPU p95 | Submit p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 21:00:51 | Automatic · left | 1088 × 612 | 11,170 | 60.0 | 0 | 17.30 | 14.16 / 15.27 | 5.20 | 1.70 |
| 21:05:06 | Automatic · right | 1088 × 612 | 11,179 | 60.0 | 0 | 17.40 | 13.89 / 14.75 | 5.20 | 1.70 |
| 22:06:39 | Lighter 1 · left | 960 × 540 | 10,914 | 58.6 | 5 | 19.90 | 15.01 / 16.65 | 14.70 | 4.10 |
| 22:23:40 | Lighter 2 · left | 960 × 540 | 11,100 | 59.6 | 1 | 18.20 | 14.48 / 16.12 | 13.80 | 4.00 |

A long delivery interval exceeds twice the run median. The GPU budgets are p95 at most 16.67 ms and p99 below 20 ms. CPU submission p95 must stay at or below 4 ms. A full run missed at least one budget. Review the table before increasing quality. Delivery includes browser pacing, so a single frame can take longer than one refresh.

The first lighter trial followed a long sequence of offline renders and frame captures. Those jobs had finished before the test. Its GPU passed. Submission p95 was 4.10 ms, 0.10 ms above target. Four of the five long intervals fell between 886 and 893 m. The fifth fell before St. Petersburg. Repeating the same route, seed, hand and setting gave 59.6 fps and 4.00 ms submission p95. The repeat met all three budgets. Other work on the machine was uncontrolled. The runs alone cannot establish why the timings differ.

## The last 220 metres

The 850–870 m interval includes both boundaries of the dissolve. The ice cave at 900–982 m and the calving front at 1,024–1,070 m are parts of the 870–1,070 m shelf. The light, scene and resolve columns give GPU pass times. The scene includes Her hair and skin.

| Start | Metres | fps | Long | Delivery p95 | Light p95 | Scene p95 | Resolve p95 | GPU p95 / p99 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 21:00:51 | 850–870 | 60.0 | 0 | 17.30 | 0.52 | 13.37 | 12.26 | 14.02 / 16.71 |
| 21:00:51 | 870–1,070 | 60.0 | 0 | 17.30 | 0.66 | 13.37 | 12.65 | 13.96 / 14.48 |
| 21:00:51 | 900–982 | 60.0 | 0 | 17.30 | 0.59 | 13.37 | 12.58 | 13.96 / 14.48 |
| 21:00:51 | 1,024–1,070 | 60.0 | 0 | 17.20 | 0.59 | 13.24 | 12.65 | 13.89 / 14.48 |
| 21:05:06 | 850–870 | 60.0 | 0 | 17.60 | 0.59 | 13.30 | 11.93 | 13.96 / 15.40 |
| 21:05:06 | 870–1,070 | 60.0 | 0 | 17.60 | 0.66 | 13.04 | 12.26 | 13.70 / 14.22 |
| 21:05:06 | 900–982 | 60.0 | 0 | 17.50 | 0.66 | 12.91 | 12.06 | 13.57 / 13.83 |
| 21:05:06 | 1,024–1,070 | 60.0 | 0 | 17.70 | 0.66 | 13.24 | 12.58 | 13.96 / 14.42 |
| 22:06:39 | 850–870 | 60.0 | 0 | 18.00 | 0.59 | 13.43 | 12.26 | 13.96 / 16.32 |
| 22:06:39 | 870–1,070 | 58.9 | 4 | 19.40 | 0.59 | 13.83 | 13.04 | 14.48 / 16.06 |
| 22:06:39 | 900–982 | 59.4 | 0 | 19.10 | 0.59 | 14.35 | 13.57 | 15.07 / 16.32 |
| 22:06:39 | 1,024–1,070 | 60.0 | 0 | 17.50 | 0.46 | 13.43 | 12.78 | 14.09 / 15.20 |
| 22:23:40 | 850–870 | 60.0 | 0 | 18.30 | 0.59 | 13.89 | 12.52 | 14.48 / 15.66 |
| 22:23:40 | 870–1,070 | 60.0 | 0 | 17.70 | 0.59 | 13.24 | 12.39 | 13.76 / 15.01 |
| 22:23:40 | 900–982 | 60.0 | 0 | 17.80 | 0.59 | 13.04 | 12.19 | 13.57 / 15.27 |
| 22:23:40 | 1,024–1,070 | 60.0 | 0 | 17.60 | 0.52 | 13.37 | 12.71 | 13.89 / 15.20 |

For a closer look, group the measured frames into five-metre sections using the distance conversion in [the timing code](../../tools/engine/metrics.mjs). The busiest section by GPU p95 can be different from the section where delivery takes longest.

| Start | Worst delivery during dissolve | Highest GPU p95 section (m) | Frames | GPU p95 | Submit p95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 21:00:51 | 17.70 | 855–860 | 52 | 14.88 | 1.60 |
| 21:05:06 | 18.20 | 850–855 | 52 | 15.07 | 1.60 |
| 22:06:39 | 18.60 | 910–915 | 51 | 16.52 | 2.70 |
| 22:23:40 | 19.60 | 850–855 | 52 | 15.53 | 2.10 |

## Keyboard response

Six Practice runs used the signed Mac review’s player files at the nested base path. Playwright sent keyboard events with sound enabled and the virtual controller off. Each hand made four steering taps on the 850–870 m crossing, then followed the ten prompts with three jumps, two slides and steering as needed. Each run scored 3,600 with three hearts. The reduced-motion runs checked the seven [comfort settings](../../data/comfort.json) at both ends.

For each keydown we measured from the browser event time to submission of the first affected pose. Steering had to move both the runner and the interpolated handhold in the requested direction. The two vertical actions had to appear with positive weight. The queue callback measured when the browser reported completion of the submitted GPU work. Neither measurement includes the keyboard scan or display scanout.

| Mode | Hand | Pixels | Inputs | fps | Long | Submit median / p95 | Queue completion p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| Automatic | left | 1088 × 612 | 11 | 60.0 | 0 | 18.0 / 18.8 | 42.3 |
| Automatic | right | 1088 × 612 | 11 | 59.8 | 2 | 19.6 / 21.5 | 38.8 |
| Automatic · reduced motion | left | 1088 × 612 | 11 | 52.2 | 3 | 29.2 / 39.4 | 88.0 |
| Automatic · reduced motion | right | 1088 × 612 | 11 | 57.0 | 2 | 24.6 / 34.6 | 79.2 |
| Lighter | left | 960 × 540 | 11 | 59.9 | 1 | 19.7 / 26.4 | 60.4 |
| Lighter | right | 960 × 540 | 11 | 59.9 | 1 | 20.4 / 30.7 | 56.3 |

Across 66 inputs, the time from keydown to submission was 20.3 ms median and 36.3 ms p95. Time to the queue callback was 38.0 ms median and 79.9 ms p95.

### Reduced motion repeat

The first pair of reduced-motion trials showed the lowest submission rate of the six runs. We repeated both in new browser sessions using the same route and input method. Both repeats scored 3,600 with all seven comfort settings checked. The first six trials remain in the aggregate above. Background load was uncontrolled across the sessions.

| Hand | Pixels | Inputs | fps | Long | Submit median / p95 | Queue completion p95 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| left | 1088 × 612 | 11 | 59.9 | 1 | 20.0 / 34.6 | 54.5 |
| right | 1088 × 612 | 11 | 59.9 | 1 | 21.0 / 29.0 | 57.5 |

## When to press

Use the change from **Get ready** to **Jump** or **Slide**. The game gives an early warning. On the standard seed the **Jump** prompt follows 26 simulation ticks later. Waiting until the leading edge of the crack can cost a heart.

We copied the clean C++ simulation state at every candidate input tick, pressed once and advanced through contact. The five windows matched between Practice and the full run. The table records the tick displayed before each input, with both ends included. The final column measures simulation time from the actionable prompt to the last successful input. Display and input delays consume part of that time.

| Gate | Action | Warning | Prompt | Replay | Last safe | Valid ticks | Offset (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 878 m | jump | 9,125 | 9,151 | 9,167 | 9,168 | 18 | 283.3 |
| 913 m | slide | 9,471 | 9,492 | 9,509 | 9,536 | 45 | 733.3 |
| 950 m | jump | 9,872 | 9,898 | 9,915 | 9,917 | 20 | 316.7 |
| 970 m | slide | 10,063 | 10,084 | 10,101 | 10,128 | 45 | 733.3 |
| 1,048 m | jump | 10,890 | 10,916 | 10,933 | 10,935 | 20 | 316.7 |

The first keyboard probe waited for the replay’s press point before sending the event through the browser. Its right-hand run missed the first and last jumps by two ticks and one tick respectively. On the left, the first jump landed on the last safe tick. Replaying those button timings in the CPU simulation reproduced both results. The six keyboard trials above instead reacted to the visible prompt. The [regression test](../../tests/sim/polar.cpp) checks every tick from that prompt through the normal replay input.

## Other quality settings

Four more left-hand Practice runs tested the explicit quality choices. Each started with a fresh profile, a viewport at least as wide as the requested render size, sound on and the standard comfort settings. Each cleared all ten obstacles with three hearts. These are short keyboard trials on the local player. The intervals measure successive submissions. We kept them separate from the six runs above.

| Choice | Render pixels | Scene samples | fps | Interval p95 | Submit after input p95 | Queue completion p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Balanced | 1280 × 720 | 1 | 59.4 | 18.80 | 28.7 | 110.9 |
| Smooth edges · 4× MSAA | 960 × 540 | 4 | 60.0 | 18.60 | 24.2 | 65.7 |
| High detail | 1600 × 900 | 1 | 41.1 | 34.50 | 50.8 | 158.0 |
| Cinematic · 4× MSAA | 1920 × 1080 | 4 | 25.0 | 48.90 | 57.5 | 270.7 |

For smoother outlines on this machine, **Smooth edges** is worth trying alongside Automatic. Both preserved a responsive handhold in the measured runs. At 1600 × 900 and above the longer queue times could make a late jump harder. Keep Cinematic available for stills and faster hardware.

## Reproduce

Run `pnpm perf --build web --stage 8 --scene polar --no-log --quality auto --hand left`. Repeat with `--hand right`. Select `--quality performance --hand left` for **Use lighter renderer**. The samples, final frame and timing report go under `out/perf/web/runs/`. The first run used [de1fbb08](https://github.com/creditunionfruitfly/holdmyhand/commit/de1fbb08e48c3d242598af46ee9bcf354dd8dbf3) and the second used [3b68d48a](https://github.com/creditunionfruitfly/holdmyhand/commit/3b68d48a8ee4c13e3175436a006f5886cfb235c6). The lighter trials used [f28e0295](https://github.com/creditunionfruitfly/holdmyhand/commit/f28e02950ec77b209d284a1e3323325f6de39508) and [cf8e5f5f](https://github.com/creditunionfruitfly/holdmyhand/commit/cf8e5f5fdd62eb2356c3af08159228345637bd6a). The web renderer, route and simulation match across these revisions.

These measurements describe the tested background load. Automatic may choose another resolution at launch. The separate cinematic capture advances one step per image at 1920 × 1080 with four samples. Its 60 fps playback rate does not measure live throughput. Physical Windows testing is still pending.
