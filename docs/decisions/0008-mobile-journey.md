# ADR 0008 — Play the same Journey on a touch screen

Phase 4 extends [D12](../../README.md#technical-decisions) to the landscape web player. The owner requested full controls and a rotation reminder. The engine stays at the existing RaySynapse pin.

## Controls and progress

A touch screen with a coarse pointer gets a modal rotation prompt in portrait. Wait for landscape before opening WebGPU or downloading packs. If the high-performance request yields no device on touch, let the browser try its default adapter. If the orientation changes during a run, pause, release held inputs and wait for an explicit resume. Keep the prompt above open dialogs. A software adapter remains restricted to the automated foundation test.

Two independent touch zones use the same signed steering axis, tap latch and action edges as keyboard and controller input. A finger can cross the steering divider during a jump. The right buttons change names in flight. Clean view is available on pause and a tap on the scene brings the menu back.

The bare address opens the full route with separate per-channel progress. Only Journey earns starts. The second skydive records the eleventh arrival but can only be retried through Practice. An explicit loopback scene can open review starts in a separate journal. No public query option enables review progress.

## Art, sound and memory

Keep one set of reviewed packs. The player requests BC compression only if the touch adapter offers it. Otherwise the web host decodes BC7 using the [vendored decoder](../../NOTICES.md) before GPU installation. It expands the next authored mip to RGBA8, retaining linear or sRGB interpretation. With four times as many bytes per texel, halving both dimensions keeps the large maps within the native memory budget. A one-level map retains its only level. The trade-off is less fine texture detail on adapters without BC. Neither the PC maps nor the source assets change.

Process one touch download at a time. Once a synchronous reader has taken ownership, release the browser's temporary source. Hold the groom until worker setup. Keep all stages in the same scene and use the existing dissolve throughout.

On touch and Pages, open the sound context on the play gesture. Decode the current music first and keep adjacent acts for transitions. A late group joins at the current audio sample. The optional local app preload still prepares the whole bank. The authored eleven acts use about 599 MiB of stereo music at float precision. Three acts use about 163 MiB, calculated from the loop lengths, channel counts and stems in the generated arrangement. This excludes ambience, effects, temporary decodes and playing sources.

## Verification

- Run the CPU and web presets, including `portable-materials` and `cinematic-scene`, and run `pnpm check`.
- On a hardware WebGPU machine, run `pnpm smoke:mobile --full --audio`. The browser requests a device without BC, uses real pointer contacts on a controlled presentation clock and checks the victory and carry into the next lap. Repeat with `--bc` for the adapter's native features.
- Run `pnpm smoke:mobile --live` after deployment. This checks the actual root address, locked map, controls, loss, Practice and the first earned start. `pnpm smoke:live` separately checks the deterministic foundation route with SwiftShader.
- Record hardware, simulator and emulation results separately. A simulated touch session cannot establish sustained frame rate or memory headroom on a physical phone.
