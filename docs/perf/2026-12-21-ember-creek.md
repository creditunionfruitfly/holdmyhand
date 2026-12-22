# Ember Creek · Mac review

[Review build](https://github.com/creditunionfruitfly/holdmyhand/commit/cb35696b401a6301526a8c0ea8e7c56826228880) · [Phase checks](../sprints/P4-Australia.md) · [Measurement method](README.md) · [Frame budget](../../data/performance-budget.json)

An Apple M5 with 16 GiB ran the six-stage WebGPU course on Metal 3. All four complete runs averaged 60.0 fps with no intervals longer than twice the run median. Automatic chose 1280 × 720 with either grip. Use **Practice Australia** for a short check of the handoff. Use the full run to measure the Tokyo crowd and the Miami pier before it.

## Method

Run `pnpm perf --build web --stage 6 --scene australia --no-log --quality auto --hand left`, then repeat with `--hand right`. For the lighter setting use `--quality performance --hand left`. The table includes both lighter runs. Run order comes from the UTC times on December 21. Each starts in Paris with seed 94309208. Browser output was muted throughout. The game still ran its audio graph.

| Start UTC | Mode and hand | Internal pixels | Frames | fps | Long | Delivery p95 | GPU p95 / p99 | CPU p95 | Submit p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 10:09:22 | Lighter · left | 960 × 540 | 6,923 | 60.0 | 0 | 17.70 | 13.83 / 14.35 | 5.10 | 1.40 |
| 10:11:44 | Auto · left | 1280 × 720 | 6,923 | 60.0 | 0 | 17.80 | 13.83 / 14.42 | 5.20 | 1.40 |
| 10:13:47 | Auto · right | 1280 × 720 | 6,924 | 60.0 | 0 | 17.80 | 14.35 / 15.27 | 5.30 | 1.50 |
| 10:15:51 | Lighter · left | 960 × 540 | 6,923 | 60.0 | 0 | 17.80 | 13.76 / 14.35 | 5.20 | 1.40 |

Times are in milliseconds. Long intervals exceed twice the median for that trial. Timings use timestamp queries and include missed frames. The app omits profiling. The Cinematic recording captures every simulation tick at 1920 × 1080 and four samples per pixel. Use the live measurements above to judge responsiveness.

## From the promenade to the ridge

The promenade window covers 425–530 m. The dissolve includes both straddling frame intervals at 530 and 550 m. The new sector ends at 660 m. In trial order, the worst delivery intervals during the change were 18.70, 18.70, 18.60, 18.60 ms.

| Start UTC | Region | fps | Long | Delivery p95 | Light p95 | Scene p95 | Resolve p95 | GPU p95 / p99 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 10:09:22 | Miami Beach | 60.0 | 0 | 17.70 | 0.92 | 12.78 | 11.60 | 13.63 / 14.09 |
| 10:09:22 | Dissolve | 60.0 | 0 | 18.20 | 0.66 | 13.57 | 11.01 | 14.29 / 16.38 |
| 10:09:22 | Ember Creek | 60.0 | 0 | 17.70 | 0.72 | 13.04 | 11.60 | 13.70 / 14.55 |
| 10:11:44 | Miami Beach | 60.0 | 0 | 17.80 | 0.72 | 12.85 | 11.99 | 13.70 / 14.09 |
| 10:11:44 | Dissolve | 60.0 | 0 | 17.80 | 0.52 | 13.50 | 11.47 | 14.29 / 16.12 |
| 10:11:44 | Ember Creek | 60.0 | 0 | 17.80 | 0.59 | 13.24 | 12.19 | 13.89 / 14.35 |
| 10:13:47 | Miami Beach | 60.0 | 0 | 17.80 | 0.72 | 13.30 | 12.39 | 14.16 / 14.88 |
| 10:13:47 | Dissolve | 60.0 | 0 | 17.80 | 0.52 | 13.50 | 11.67 | 14.35 / 14.75 |
| 10:13:47 | Ember Creek | 60.0 | 0 | 17.70 | 0.59 | 13.37 | 12.26 | 13.96 / 14.48 |
| 10:15:51 | Miami Beach | 60.0 | 0 | 17.70 | 0.85 | 12.91 | 11.67 | 13.70 / 14.29 |
| 10:15:51 | Dissolve | 60.0 | 0 | 17.90 | 0.66 | 13.50 | 11.01 | 14.16 / 15.27 |
| 10:15:51 | Ember Creek | 60.0 | 0 | 17.70 | 0.72 | 13.17 | 11.80 | 13.89 / 14.35 |

The light, scene and resolve intervals can overlap. Do not sum the passes. Static probe lighting comes from the bake. The foreground and both sets share one shot.

## Two upload changes

[Separate the inland rigs](https://github.com/creditunionfruitfly/holdmyhand/pull/343). Finishing a deferred hair job extends the last published vertex range. Publishing the mobs first keeps 7,818,880 bytes of idle Tokyo vertices out of that update. The range test failed on the original order. Of 52 matched images, 49 were identical. Only 12 pixels differed across the other three, by at most one 8-bit step.

[Keep the Tokyo pair together](https://github.com/creditunionfruitfly/holdmyhand/pull/346). When the first crossing leaves view, splitting the second group into its own 3,941,440-byte write coincided with two delivery spikes at 378.21 m in the lighter setting. Grouping both adjacent lines with the foreground also copies the first group for this short interval. It preserves the separate inland update. The regression test covers both cases with a deferred worker.

The comparison uses the same seed, sound setting, 960 × 540 target and left hand. It includes frames after the first group departs at 377.95 m through the departure of the second at 386.45 m. The limits use each gate centre, the link and half the crowd depth.

| Start UTC | Upload | Frames | Submit p95 | Submit peak | Delivery peak |
| --- | --- | ---: | ---: | ---: | ---: |
| 09:46:32 | Split | 87 | 13.2 | 30.2 | 34.5 |
| 09:48:45 | Split | 87 | 12.8 | 28.5 | 32.5 |
| 10:09:22 | Grouped | 88 | 1.6 | 1.6 | 18.8 |
| 10:15:51 | Grouped | 88 | 1.5 | 1.6 | 18.5 |

The final player and the [previous build](https://github.com/creditunionfruitfly/holdmyhand/commit/e9d45ae5697795a17d514da91afff74059b9251e) used the same 40 positions with each hand at 1280 × 720. Each pair matched on tick, distance, stage, hearts, score, gate count and grip. All 46 pairs around the Tokyo crossing matched byte for byte, as did both views of the Miami curb and five positions per hand through the dissolve.

The complete screenshot comparison found 78 byte matches out of 80. A one-level tolerance caught four pixels with a peak difference of 17 out of 255. The two images were at 625 m with the right hand and 629 m with the left. Both differed only at (1210, 616) and (1210, 633), immediately outside the top and bottom corners of the HUD steering marker. In Practice, those same ticks and grips matched pixel for pixel across builds with the HUD hidden, with the HUD visible and with just the marker shadow disabled. The initial difference did not recur.

## Platform coverage

The [CI jobs](https://github.com/creditunionfruitfly/holdmyhand/actions/runs/50776153338) passed for CPU, Windows and web. The WebGPU timing device reported BC texture compression, timestamp queries, no hardware tracing and no fallback adapter. The Windows build and CPU tests leave live Direct3D 12 performance unmeasured.
