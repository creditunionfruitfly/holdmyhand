# Phase 4 · Mobile and Pages

The ordinary address opens [The Long Way Home](P4-The-Long-Way-Home.md). Paris is the only starting point on a new save. The desktop review link can still open all ten starts on loopback. The controls and memory trade-offs are described in [ADR 0008](../decisions/0008-mobile-journey.md).

## Release check

| Area | Evidence to collect |
| --- | --- |
| Engine | Check both frozen installs in a fresh clone. Keep RaySynapse at `059f0b58718fab3a8ef3ac75c763f11164610bba`. Run all three presets, including the same-seed replay. |
| Gameplay | Confirm rotation pauses immediately, releases a held direction and requires explicit resume. Try both hands, pause, clean view, settings, restart, a real loss, the single Practice offer and an earned start with its lead-in. |
| Rendering and character | Compare an adapter with native BC and a real GPU device requested without it. Inspect the hand link through the cue, run the scene and material checks, and verify the character and hair sidecars. |
| World | Keep all 114 crossings, ten earned starts including Paris, the return dive and the landing. Check the stage atlas and the approach to the first unlock. |
| Audio | Verify that the sound switch prevents requests when off. Count mono and stereo starts when enabled. Check there is no request for station music during a run ending at the Temple. |
| Master | Verify the current tip of each contributing branch belongs to the release history. Merge that history once after green CI, preserving its commits. Compare the deployed version and build index with the merge SHA. |

## Reproduction

Run the commands in [Getting started](../../README.md#getting-started) from a clean checkout. Use `pnpm smoke` for both local URL prefixes. On a hardware WebGPU machine run the following commands.

```bash
pnpm smoke:mobile --audio
pnpm smoke:mobile --full --audio
pnpm smoke:mobile --full --audio --bc
pnpm perf --stage 10 --scene finale --build web --quality auto
```

The mobile checks send browser contacts and advance the presentation clock one tick at a time. The reference run finishes with all hearts and 41,100 points at tick 16,897. Verify that **Don't show this again** and **Keep running** take that score into lap two. The timed run uses the hardware clock.

## Deployment

The playtest inventory has 152 files. In the Phase 4 packaging trial they decoded to 1,518,069,843 bytes, with every SHA-256 matching `data/distribution.json`. The packed site was about 899 MB. The Pages size check applies to the entire assembled site. Recheck available space before adding a separate frozen build.

Use `EXPECT_COMMIT=<merge-sha>` with both `pnpm smoke:live` and `pnpm smoke:mobile --live`. The former tests the 1,800-tick foundation replay on SwiftShader. The latter opens the public URL on a hardware adapter and earns Temple from a fresh profile.

The owner runs `pnpm smoke --build windows` and `pnpm smoke --build windows --scene finale` on a Direct3D 12 GPU before a release tag. A hosted Windows build alone cannot verify GPU playback.
