# Paris timing

Run `pnpm perf --stage 1 --build web` on a WebGPU machine after installing the build tools and Chromium. From a VS x64 shell on a Direct3D 12 machine use `pnpm perf --stage 1 --build windows`. Both commands build a separate executable with `HMH_GPU_TIMING=ON` under `out/perf`. The performance follows the same fixed take, seed, resolution and grip on every trial.

* Add `--hand right` to measure the other grip. The default is left.
* Web runs use Web Audio, with Chromium's output muted. `--silent` measures playback without the sound graph.
* Windows measures silent playback. The optional RaySynapse benchmark waits after each submission. Its serialized frame intervals include the wait. Compare it with earlier Windows trials under the same conditions.
* The command appends a summary to a dated Markdown file here. Use `--no-log` to keep all evidence under `out/perf/<build>/runs`. Each trial saves the raw samples, build revision, machine description and summary. Web trials capture the last picture after timing ends.

Intervals are between successive draw calls for the moving take. They estimate frame delivery and can include browser pacing and background activity. Frames per second is the reciprocal of the mean interval. A long interval exceeds twice the median. The per-minute figure extrapolates the count over the measured span.

The three GPU rows cover shadows, the shaded scene and the temporal resolve including the finish. On WebGPU the intervals can overlap. Use the GPU span for the budget check. [Browser timestamp quantization](https://developer.chrome.com/blog/new-in-webgpu-121) limits precision. Whole-scene GPU results include the hair and skin shaders.

The CPU scopes separate the guide update, stage props, body deformation, ground lighting, facial details, hair geometry and opacity, contact shadows, surface finishing and final submission. The submission scope includes camera and draw setup. The overall CPU row includes every scope. A trial can satisfy the [GPU and submission budgets](../../data/performance-budget.json) and still miss the desired frame cadence. Check delivery and total CPU time too.

On a browser with more than one logical processor, the lookdev player can prepare hair in an isolated worker. The `worker` row times its calculations. Its duration overlaps skinning and ambient contact. The `locks` row includes the time the host spends dispatching the work and waiting for the rest of the result. Add `&groom=serial` to the review URL for the synchronous comparison. Inspect `window.holdMyHand.groom` to confirm the path in use.

Reserve comparisons for the same physical machine and conditions. Record background work alongside any result used for a decision. An unsupported adapter, software renderer or missing timestamp feature prevents a hardware report.
