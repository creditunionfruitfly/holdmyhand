# ADR 0005 — Deformation for the Paris review

Proposed for the P3 and P2 review branches, 2026-12-20.

Keep both actors on RaySynapse's CPU morph and skin path for the first playable Paris review. Use the same fitted bodies, face curves, grip and material masks in the motion study and the run. Keep animation independent of the graphics device. The game evaluates the two poses, submits isolated card generation, skins only the changing actors and updates the previous positions for temporal reconstruction. The worker receives a copy of the guide state. It cannot write to gameplay.

The pin supports these paths through the existing animation, dynamic vertex and pass interfaces. The engine fork stays at the [original commit](0001-raysynapse-fork.md). A future GPU morph path needs an Engine Engineer patch with independent parity tests. Compare the same poses and masks on WebGPU and D3D12 before switching. No GPU skinning speedup is assumed.

## Evidence

Two consecutive right-hand runs on the M5, 16 GB, Chromium Metal WebGPU with timestamps, 1280 × 720 and sound. Both used the fine-twill export at fef58df. The workstation was shared with other work. Times in ms. GPU times refer to the complete frame. CPU timings are wall times on the browser thread and overlap worker and device execution.

| Run | Delivered fps | CPU skin p50 / p95 | Submit p95 | GPU p50 / p95 / p99 |
| --- | ---: | ---: | ---: | ---: |
| 1 | 45.57 | 5.6 / 7.2 | 3.2 | 16.97 / 20.58 / 22.81 |
| 2 | 46.46 | 5.4 / 7.0 | 3.3 | 16.84 / 20.32 / 21.89 |

The [frame budget](../../data/performance-budget.json) is still open. The occupied-machine results establish a comparison for controller work. Repeat on a quiet M5 and the Windows reference GPU. The full-count CPU guide collision test does not establish the cost of rendering a full strand groom. The interactive path still uses cards.
