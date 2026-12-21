# Hold My Hand: Chaos Run — Technical Research and Refinement

> Mirrored on 19 December 2026 from the live research document, [Hold My Hand: Chaos Run — Technical Research and Refinement](https://claude.ai/artifact/Rop2Jjia32wXLfpcBXXcRK). The live document is the source of truth; this copy lets agents read it inside the repository.

## At a glance

Hold My Hand: Chaos Run is a first-person endless runner for Windows and desktop browsers. The player is the boyfriend, led by the hand through ten locations that morph into one another while slapstick and action-movie hazards close in. The first build is a refined vertical slice made in seven one-day sprints on RaySynapse, a C++23 renderer with Direct3D 12 and WebGPU builds.

- **One continuous shot.** The camera never cuts. Stages change through a shader dissolve over streamed chunks, so the hand-hold framing holds from Paris to orbit.
- **A believable partner.** She is a young adult Slavic woman with waist-length, sandy brown-blonde hair, deep blue eyes, full lips, a small, slightly bulbed nose and a slim build. Her face carries the 52 ARKit expression shapes plus 15 visemes.
- **Hair that moves like hair.** Guide strands are simulated on the GPU every frame and drive the render strands, which are shaded with a Marschner-style model and self-shadowed. RaySynapse has no hair, so the strands are the game's own extension on both builds.
- **The tether is the controller.** Strafe, jump and slide stretch a simulated arm-to-hand constraint. Its tension drives her reactions, the camera, the sound and the controller rumble.
- **Honest light.** RaySynapse's Direct3D 12 build can trace one bounce and rough reflections with inline DXR, and its WebGPU build is raster only. Neither path-traces a scene like this every frame, so real-time light comes from RaySynapse's photometric pipeline and probe grids traced on the CPU.
- **Comfort is adjustable.** Camera shake, head-bob, field-of-view kick, chromatic aberration and motion blur each have a slider that reaches zero.

![The CPU solves the tether; the GPU simulates hair, then draws the frame](images/frame-pipeline.png)

The top row runs once per fixed step on the CPU; the lower rows are the GPU frame, where the hair solve finishes before any pass that draws hair.

## Corrections to the pitch

Of 20 technical claims in the pitch, 5 stand as written, 5 need refining, 8 change and 2 cannot be verified from public sources. The engine row changes because the owner moved the game from three.js to RaySynapse. The sections below carry the evidence for each verdict.

| Pitch claim | Verdict | Refined spec |
| --- | --- | --- |
| Real-time path tracing on Apple silicon and ray-tracing GPUs | Change | RaySynapse's Direct3D 12 build adds optional inline DXR 1.1 for one diffuse bounce and rough reflections; its WebGPU build is raster only, and browsers expose no hardware ray tracing. Nothing path-traces this scene every frame, and Apple silicon runs only the browser build. |
| Three.js WebGPU backend | Change | Superseded by the owner's choice of RaySynapse: C++23, with Direct3D 12 on Windows and WebGPU through Emscripten. There is no WebGL fallback. |
| PBR with ACES | Refine | RaySynapse's photometric PBR offers neutral and filmic display curves, not ACES; choose between them from side-by-side frames. |
| 67 blendshapes for panic, exhilaration, amusement and shock | Accurate | 52 ARKit shapes plus 15 visemes as RaySynapse morph targets; reactions built from FACS action units. |
| 53-bone rig | Verify | A tool output with no public documentation; the game needs jaw and eye bones plus both arm chains for the grip IK. |
| charbaby head and ultrahuman body base | Verify | No public documentation found; treated as the owner's tools behind fixed hand-off formats, with MetaHuman as the fallback. |
| De-lit 4K PBR skin | Refine | Keep the maps, compressed to BC7; RaySynapse has no subsurface scattering, so separable SSS is the game's own pass. |
| 125,000 strands from 2,048 guides on GPU compute | Accurate | Within real scalp counts; built as the game's extension on both builds and proven on target GPUs in the hair sprint. |
| Kajiya-Kay and Marschner shading | Change | Marschner R, TT and TRT with dual scattering and deep opacity maps; Kajiya-Kay only for the lowest preset. |
| Wind turbulence and centripetal drag | Refine | World-space strands with relative-air drag and curl-noise gusts; Follow-The-Leader keeps them inextensible. |
| Spring-bone and soft-body hems and straps | Accurate | Spring-bone chains with sphere and capsule colliders on her body, written in the game and applied to RaySynapse bone transforms. |
| Her lower half and hair in the center of frame | Change | Her back, shoulders, hair and reaching arm against the landmark, as the trend frames it. |
| World-curvature and radial noise dissolve | Refine | A visual-only bend of projected positions and an opaque discard, both fork patches, with every asset resident first. |
| HRTF spatial audio | Accurate | Web Audio's HRTF panner in the browser; Microsoft Spatial Sound on Windows when the player has it on, stereo panning otherwise; Doppler computed once in shared code. |
| Score tempo scales with the Chaos Meter | Change | Tempo-tier stems switched on bar lines and scheduled on each build's audio clock, not a stretched mix. |
| Head-bob, FOV shifts and chromatic aberration rise with chaos | Refine | Each has a slider to zero, plus a reduced-motion preset, per Xbox Accessibility Guideline 117. |
| Controller haptics tied to tether tension | Accurate | XInput's low- and high-frequency motors on Windows; `dual-rumble` in Chrome, Edge and desktop Safari, absent in Firefox. |
| Looney Tunes (ACME) slapstick | Change | Keep the slapstick; props carry an original brand. |
| Indiana Jones-style temple | Change | Keep the rolling-boulder archetype without the hero's name, hat or whip. |
| "Tribal percussion" | Change | Named instruments per stage. |

## RaySynapse audit

RaySynapse can carry Hold My Hand's rendering on Direct3D 12 and WebGPU. It is also three days old, qualified on one GPU and missing the character systems this game leads with, so the plan pins a fork, builds those systems as extensions and qualifies its own hardware. The audit covers commit `059f0b5` of 19 December 2026.

RaySynapse is an MIT-licensed C++23 renderer, not a full engine. The host keeps the game loop, input, physics and sound; RaySynapse culls, draws, lights, shadows and post-processes the scene it is given ([README](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/README.md)).

| Aspect | Finding | Source |
| --- | --- | --- |
| License | MIT. GLM 1.0.3 is always linked; nlohmann/json 3.12.0 only for editor builds; browser builds embed Emscripten and Emdawnwebgpu runtime code | [NOTICES](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/NOTICES.md) |
| Maturity | 49 commits by one author between 17 and 19 December 2026; developer alpha `0.1.0-alpha.3`. APIs, shader layouts and pack formats may change during the alpha | [Releases](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/releases.md) |
| Builds | Direct3D 12 on Windows x64 (feature level 12.0, Shader Model 6.5, optional inline DXR 1.1). WebGPU through Emscripten, raster only. Linux and macOS build the CPU libraries and tests only | [Build and limits](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/build.md) |
| Shaders | Slang 2026.24, compiled to DXIL for Direct3D 12 and WGSL for WebGPU | [NOTICES](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/NOTICES.md) |
| Qualified hardware | One NVIDIA GeForce RTX 4090, with Direct3D 12 and desktop Chromium. Integrated GPUs, other architectures, non-Chromium browsers and mobile are not qualified, and the project claims no visual parity between the two APIs | [Build and limits](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/build.md) |
| Measured cost | Night Shift's photometric Pipeline at 1920 × 1080: 2.38 ms GPU p95 on Direct3D 12 and 2.52 ms on WebGPU (RTX 4090). On an integrated AMD GPU the same route took 236 ms | [Test log](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/progress.md) |
| Tests and CI | CPU suites and examples on Ubuntu and Windows runners; no GPU in CI. The Pages job builds the WebAssembly games with Emscripten 7.0.5 | [ci.yml](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/.github/workflows/ci.yml) |
| Size | About 46,000 lines of C++ and 4,000 lines of Slang in `engine/` | The audited checkout |

| What the game needs | RaySynapse at `059f0b5` | Plan |
| --- | --- | --- |
| Scene, camera, culling, instancing | Header-only render core; GPU culling is an experimental opt-in | Use as it is |
| Direct light and shadows | Photometric Pipeline (experimental): lux and candela, exposure from aperture, shutter and ISO, up to 4,096 clustered point and spot lights, directional cascades and shadow pages | Use, and qualify per stage |
| Bounce light | Raster: one diffuse bounce from the directional light's reflective shadow map. Direct3D 12 with DXR: one diffuse bounce and rough reflections. Room light: one local-probe box of eight samples per frame | Add traced probe grids |
| Anti-aliasing and post | Temporal resolve with one or four scene samples; neutral and filmic curves, grading and bloom; depth of field and motion blur | Use; add chromatic aberration and the flash limiter |
| Animation | Compiled rigs with clips, blends, layers, morph targets, two-link IK with a pole and aim constraints; CPU skinning by default, GPU compute skinning as an opt-in | Use |
| Streaming | Mesh pages and texture replacement during play; pack decoding on a worker thread natively, in cooperative steps in WebAssembly | Use, with the deformation patch |
| Skin scattering, eyes, hair | Not implemented: the roadmap lists skin scattering, eyes and hair as open, and keeps hair work on hold | Build as extensions |
| Audio, input, physics, haptics | None, by design | Game code |
| WebGL fallback | None: WebGPU is the only browser backend | No fallback tier |

[Roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md) · [Device guide](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/README.md) · [Animation](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/animation/README.md)

**Gaps that block this game.**

1. **One deformation suffix.** A `MeshStream` reserves the scene's whole deformation suffix, which skinned actors also occupy, so streamed chunks and skinned characters cannot share a scene today ([streaming](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/streaming.md)). The fork splits the suffix into declared ranges.
2. **Morphs block GPU skinning.** `writePose` refuses active morph targets, and a pipeline skins its whole suffix on the GPU or none of it ([skinning](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/skinning.md)). Her face is always morphing, so characters stay on the CPU path unless the fork adds morph deltas to the skinning pass.
3. **A fixed material model.** One vertex layout and a fixed set of shading programs, with no slot for skin, eye or strand shading; custom pipelines are host code written per backend ([drawing](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/drawing.md)). The fork adds pass hooks before the scene pass, before the resolve and before display encoding.
4. **One probe box.** Local probes allow one axis-aligned box with eight samples per frame and one light direction shared by red, green and blue ([local probes](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/local-probes.md)). A run crosses many rooms and streets, so the fork adds irradiance grids.
5. **No light maps.** The single UV set leaves no room for light-map coordinates. Static bounce comes from probe grids and occlusion baked into the material maps.

**Risks and how the plan handles them.**

- **A moving target.** The project changes daily and its pack formats can change, so the game builds against a fork, `creditunionfruitfly/raysynapse`, on a `holdmyhand` branch cut at `059f0b5`, and rebases only on purpose.
- **Patches that stay generic.** RaySynapse's own rule is that a new scene, model or effect must not require engine changes ([AGENTS.md](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/AGENTS.md)). Each fork patch takes caller data, has tests on both backends and is offered upstream; game content stays in the game.
- **Hardware nobody has measured.** The integrated-GPU result is about fourteen times over a 60 Hz frame. The owner names reference machines before Day 1, and the game qualifies them itself.
- **Browsers beyond Chromium.** Firefox and Safari ship WebGPU, but RaySynapse has never run there. The web build targets Chromium first and treats the others as unqualified until tested.

## Platforms: Direct3D 12 and WebGPU

One C++ codebase builds two players from the same scene, materials and Slang shaders: a native Windows player on Direct3D 12 and a browser player on WebGPU. Each build owns its window or canvas, input, sound and file access; RaySynapse supplies the renderer for both.

|  | Direct3D 12 build | WebGPU build |
| --- | --- | --- |
| Toolchain | MSVC from Visual Studio 2022 with C++23 and the Windows SDK; CMake 3.28 or later, Ninja, `slangc` | Emscripten 7.0.5 with the Emdawnwebgpu port; CMake 3.28 or later, Ninja, `slangc` |
| GPU requirement | Feature level 12.0 and Shader Model 6.5; inline DXR 1.1 where the hardware has it | A hardware WebGPU adapter; `texture-compression-bc` for BC7 maps |
| Ray tracing | Optional: one diffuse bounce and rough reflections | None: raster only |
| Threads | Native threads for asset decoding and the probe solver | Single-threaded WebAssembly on GitHub Pages; heavy CPU work runs in separate Web Workers |
| Pipeline states | Built when the renderer is created, with an opt-in disk cache (`RAYSYNAPSE_PSO_CACHE`) | Built when the renderer is created; the disk cache does not apply |
| Start-up | The player chooses the high-performance adapter; `Config::preferLowPower` asks for the other | The page requests the adapter and device and hands them to WebAssembly through `Module.preinitializedWebGPUDevice` |

Sources: [Build and limits](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/build.md), [Direct3D 12 adapter](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/d3d12/README.md), [WebGPU device](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/webgpu/README.md), [pipeline cache](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/pipeline-cache.md), [loading](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/loading.md).

**Why the browser build stays single-threaded.** WebAssembly threads need `SharedArrayBuffer`, which needs cross-origin isolation, which needs response headers GitHub Pages cannot send. RaySynapse's asset streams already run cooperatively without threads, so the browser player decodes packs in bounded steps and moves the probe solver into its own Web Worker, passing buffers by transfer.

**Where WebGPU runs.** WebGPU is on by default in Chrome, Edge, Firefox and Safari, though RaySynapse has been run only in desktop Chromium.

| Browser | Where WebGPU is on by default | Since version |
| --- | --- | --- |
| Chrome and Edge | Windows (Direct3D 12), macOS, ChromeOS | 113 |
| Chrome | Android 12 and later with Qualcomm or ARM GPUs | 121 |
| Chrome | Linux, rolling out from Intel Gen12 and later GPUs | 144 |
| Chrome | Linux on NVIDIA with drivers from 2024-05 or later, on Wayland | 147–148 |
| Firefox | Windows | 141 |
| Firefox | macOS Tahoe 26 on Apple silicon | 145 |
| Firefox | Every supported macOS version on Apple silicon | 147 |
| Safari | macOS Tahoe 26, iOS 26, iPadOS 26, visionOS 26 | 26 |

Firefox on Linux, Android and Intel Macs is still listed as in progress. Sources: [web.dev](https://web.dev/blog/webgpu-supported-major-browsers), [Chrome 144](https://developer.chrome.com/blog/new-in-webgpu-144), [Chrome 147–148](https://developer.chrome.com/blog/new-in-webgpu-147-148), [Firefox 147](https://developer.mozilla.org/en-US/Firefox/Releases/147). A browser without WebGPU gets the start page's explanation, not a reduced game: RaySynapse has no WebGL backend.

**Presets, not backend tiers.** Both builds share four presets (Performance, Balanced, High, Cinematic), set by render scale, scene samples, strand count and which optional paths are on. The Direct3D 12 build adds DXR rough reflections in enclosed stages where the adapter supports them. A short benchmark at start-up picks the preset. Its settings are fixed when the Pipeline is created, so a preset change rebuilds the Pipeline and happens only from the menu.

## Light without real-time path tracing

No browser exposes hardware ray tracing: WebGPU has no acceleration structures or ray queries, and the proposals for both were opened in the GPU for the Web group on 13 October 2026 and are still under review ([W3C activity](https://www.w3.org/groups/cg/gpu/activity/2026/)). RaySynapse's Direct3D 12 build can use inline DXR 1.1 for one diffuse bounce and a rough reflection per pixel; its WebGPU build is raster only. Neither path-traces skinned characters, strand hair and streamed sets every frame, so real-time light comes from RaySynapse's photometric Pipeline and from probe grids traced on the CPU.

| Need | RaySynapse at `059f0b5` | Use in this game |
| --- | --- | --- |
| Direct light | Photometric Pipeline: directional illuminance in lux, point and spot intensities in candela, exposure from aperture, shutter and ISO | Every stage, with values from references |
| Shadows | One directional map over a volume the host places; experimental shadow pages add directional cascades and selected point and spot lights | Sun cascades from the Balanced preset up, one sun map on Performance; pages for a few hero lamps |
| Many small lights | Clustered or tiled selection of up to 4,096 point and spot lights | Tokyo arcades, Miami neon, the station's panels |
| Bounce, raster | One diffuse bounce from the directional light's reflective shadow map. Thin geometry can leak, and the point light is unshadowed | Off once the grids land: its strength (`Effects::indirect`) is set to zero, so no bounce is counted twice |
| Bounce, DXR | Inline queries trace one diffuse bounce and a rough reflection; misses return black. Direct3D 12 only | Rough reflections only, in enclosed stages where few rays miss; the diffuse return stays off, as in raster |
| Rooms | A baked environment atlas, with no local parallax or visibility, plus one local-probe box with eight samples | Specular light from each stage's atlas; the local-probe box only until the grids land |
| Sky | Physical sky with aerial perspective (experimental), or an environment baked from an HDR panorama | Outdoor stages |
| Media and weather | Volume scattering and refraction helpers; rain, snow, dust, fog and fire fields | The sandstorm, smoke, cloud banks and blizzard |
| Anti-aliasing | Temporal resolve: jitter, depth rejection and a YCoCg neighborhood clamp, with one or four scene samples | Everywhere |
| Display | Neutral and filmic curves, temperature, contrast, saturation and bloom; depth of field and motion blur in the resolve | Grades per stage |

Sources: [device guide](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/README.md), [local probes](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/local-probes.md), [weather](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/weather.md), [finish](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/finish.md), [lens effects](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/game-optics.md).

**Traced probe grids.** Bounce light on the set and on everything that moves comes from grids of spherical-harmonic irradiance probes, path-traced on the CPU. This is the technique Tuxedo Cafe ships as its Ultra lighting ([ADR 0006](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/docs/decisions/0006-ultra-cafe-lighting.md), [transport.ts](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/src/render/gi/transport.ts)). RaySynapse's probe bakers already take a host function that returns the light arriving at a point from a direction, so one C++ tracer serves its environment capture and the new grids.

| Aspect | Tuxedo Cafe Ultra | Hold My Hand on RaySynapse |
| --- | --- | --- |
| Renderer | `WebGLRenderer`; GLSL spliced into built-in shaders with `onBeforeCompile` | The photometric Pipeline on both builds; a grid lookup added to RaySynapse's Slang surface shader by a fork patch |
| Hierarchy | Binned surface-area splits, flattened typed arrays, allocation-free traversal, early-out shadow rays | Same design, in C++ |
| Probes | 1,170 in one room grid, 0.62–0.69 m apart | One grid per chunk's running corridor, traced over the chunk and its neighbors; spacing tuned per stage |
| Paths | 96 Fibonacci directions shared by every probe; up to 3 cosine-weighted bounces; R2 low-discrepancy sequences, so a solve repeats exactly | Same starting values |
| Light | Three-color sky gradient; sun or moon through shadow rays; the 4 × 2 m window as an area light; emissive pendants; one power-weighted light sample per bounce | The stage's sky, sun or moon, area lights and emissive surfaces in RaySynapse's photometric units, so irradiance comes out in lux |
| Encoding | First-order (L1) harmonics, pre-convolved for irradiance; a room field and an outdoor field in four half-float 3D textures, 74,880 bytes | Second-order (L2) harmonics per color channel in a half-float 3D texture atlas |
| Deringing | All three channels' directional terms shrunk together until none exceeds 0.95 of the mean | The smallest per-band window that keeps irradiance non-negative, the strictest channel's applied to all three ([Sloan 2017](https://www.activision.com/cdn/research/Deringing_Spherical_Harmonics_PPS_V2.pdf)) |
| Lookup | 8 cm along the normal, clamped to texel centers | Along the normal, tuned in look-dev |
| Solves | On entry, then every minute near sunrise and sunset, otherwise every 5 minutes or on a cloud-band change; 841–958 ms in capture runs ([ADR 0007](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/docs/decisions/0007-local-daylight.md)) | Baked per chunk by the stage tool; re-solved live when a chunk is placed and when a chaos event changes its light |
| Fallback | The baked light map, if the worker fails to start | The chunk's baked grid |

**One source of bounce.** The grids are the only source of indirect diffuse light. Inside a grid's bounds the lookup replaces the environment atlas's diffuse term, which ignores geometry, and RaySynapse's own diffuse return is set to zero, so no bounce is counted twice. Specular light still comes from the atlas, and on Direct3D 12 from DXR rough reflections where few rays miss, since a miss returns black.

**L2 per channel.** Ramamoorthi and Hanrahan showed that nine coefficients represent irradiance with about 1% average error ([Stanford](https://graphics.stanford.edu/papers/envmap/)). RaySynapse's local probes store a mean and one direction shared by red, green and blue, so two opposite colored lamps blend; per-channel L2 keeps a red floor and a blue sky apart on her face. Behind a small, bright source both orders dip below zero; the windowing removes that for L2 as Tuxedo Cafe's shrinking does for L1.

**Where the solver runs.** On the CPU it uses otherwise idle cores and leaves the GPU a small texture upload, where a compute-shader tracer would compete with the frame. The Direct3D 12 build solves on a worker thread. The browser build has no threads on Pages, so the same tracer, compiled to its own WebAssembly module, runs in a Web Worker and exchanges transferable buffers, as Tuxedo Cafe's worker does.

**Morphs.** Inside a morph span the lookup evaluates both stages' grids and mixes them by the dissolve threshold, so the light changes exactly where the world does.

**Tests.** In a closed box whose walls have albedo ρ and emit radiance L\_e, irradiance after b bounces is the same in every direction:

```latex
E = \pi L_e \, \frac{1 - \rho^{\,b+1}}{1 - \rho}
```

An empty scene under a uniform sky of radiance L gives E = πL. Two solves of one chunk in one build are bit-identical. The C standard leaves the accuracy of math-library results to the implementation ([GCC manual](https://gcc.gnu.org/onlinedocs/gcc/c-implementation-defined-behavior/floating-point.html)), and the MSVC and Emscripten runtimes differ, so the baked grid and a browser's live solve agree within a tolerance, not bit for bit.

**Tone mapping.** RaySynapse's default display mapping applies x / (1 + x) to each exposed channel. Its Studio finish switches between that neutral curve and a filmic curve with a shared highlight shoulder, and adds temperature, contrast, saturation and bloom ([finish](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/finish.md), [controls](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/controls.md)). ACES is not built in. Choose the curve from side-by-side frames of skin, hair and the Paris sunset, then grade each stage with those controls; there is no 3D LUT stage.

**Photo mode.** The Pipeline rejects progressive accumulation, and RaySynapse keeps its offline reference setting unavailable ([roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md)). Version 1 pauses the run, raises the preset to Cinematic with four scene samples and depth of field, lets temporal history settle on the still camera, then captures. A converged, path-traced photo mode is a Direct3D 12 extension on RaySynapse's DXR hierarchy (`Rays`), after the slice.

## The protagonist

She is a fictional young adult. Art direction sets her face and build from an approved reference sheet: full lips, a small, slightly bulbed nose, deep blue eyes, a slim figure and waist-length, sandy brown-blonde hair. Physics sets how her skin, eyes and hair respond to light, and those specs follow.

**Face rig: 67 morph targets.** The 52 ARKit blend shapes (7 per eye, 27 for mouth and jaw, 10 for brows, cheeks and nose, 1 for the tongue) plus Meta's 15 visemes (sil, PP, FF, TH, DD, kk, CH, SS, nn, RR, aa, E, I, O, U) make exactly the 67 the pitch names ([Apple](https://developer.apple.com/documentation/arkit/arfaceanchor/blendshapelocation), [Meta](https://developers.meta.com/horizon/documentation/unity/audio-ovrlipsync-viseme-reference/)). Shape names stay exactly as those sources spell them, so ARKit capture data drives the rig without a remap. Lip-sync for her shouts comes from offline phoneme alignment mapped to the 15 visemes and stored as curves per line.

| Look-back reaction | Built from (FACS action units) | ARKit shapes driven |
| --- | --- | --- |
| Shock | Surprise: AU1 + AU2 + AU5 + AU26 | browInnerUp, browOuterUpLeft/Right, eyeWideLeft/Right, jawOpen |
| Panic | Fear: AU1 + AU2 + AU4 + AU5 + AU7 + AU20 + AU26 | The shock set plus browDownLeft/Right, eyeSquintLeft/Right, mouthStretchLeft/Right |
| Exhilaration | Happiness (AU6 + AU12) with AU1 + AU2 and AU26 | cheekSquintLeft/Right, mouthSmileLeft/Right, browInnerUp, browOuterUpLeft/Right, jawOpen |
| Amusement | Happiness (AU6 + AU12), one side stronger, with AU25 | cheekSquintLeft/Right, uneven mouthSmileLeft/Right, a slight jawOpen |

The action-unit sets come from the [Facial Action Coding System](https://en.wikipedia.org/wiki/Facial_Action_Coding_System); each pairs with its nearest ARKit shape and is tuned by eye. Her eyes start every look-back a few frames before her head turns.

**Skin.** RaySynapse has no subsurface scattering; its roadmap lists skin scattering among the open character work ([roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md)). Face and body skin get separable subsurface scattering, two 1D convolutions reported at under 0.5 ms per frame ([Jimenez et al. 2015](https://www.cg.tuwien.ac.at/research/publications/2015/Jimenez_SSS_2015)), as the game's own pass between RaySynapse's scene pass and its temporal resolve, masked to skin by a material-ID target the fork adds. Backlit ears, nostrils and fingers take a thickness-based transmission term after Barré-Brisebois and Bouchard (GDC 2011) in the same extension. Scan textures are de-lit before use, so baked light never doubles the game's light.

**Eyes.** Blue irises hold no blue pigment: the color is Tyndall scattering in a low-melanin stroma, and it shifts with the light ([Wikipedia](https://en.wikipedia.org/wiki/Blue_eyes)). The iris is authored from close-up reference shot under neutral light, with a darker limbal ring, never as one flat saturated blue. Each eye is an eyeball with sclera and iris under a refracting cornea, plus a tear-line strip and a soft occlusion shell where the lids meet it. The targets are cornea refraction, caustics, pupil dilation, limbal darkening and subsurface scattering ([Unity HDRP eye shader](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@15.0/manual/eye-shader.html)); pupil size follows scene exposure. RaySynapse's surfaces cover base color, normal, occlusion, roughness, metal, emission and coat, so the eye is a host shading program that RaySynapse's surface shader calls through a fork patch.

**Pipeline.** No public documentation for tools named charbaby or ultrahuman was found on 16 December 2026, so both are treated as the owner's local macOS tools. The hand-offs fix the formats, so any tool can fill a slot.

| Step | Input | Output | Tool |
| --- | --- | --- | --- |
| 1. Head | Multi-view photos of a consenting model, or a synthetic face | Quad head mesh; de-lit 4K albedo, normal, roughness and cavity maps | charbaby (owner's tool) |
| 2. Body | Slim adult female base in A-pose | Full-body mesh with a neck seam matching the head | ultrahuman (owner's tool) |
| 3. Assemble | Steps 1 and 2 | Welded mesh, skeleton with jaw and eye bones, 67 shapes, waist-length groom curves | Blender 5.1 |
| 4. Ship | Step 3 | glTF 2.0 binary, compiled by RaySynapse's rig compiler into a `.rig` with BC7 maps; the groom in the project's strand format | Blender exporter, RaySynapse's Node compiler |

RaySynapse's rig compiler decodes meshopt, generates missing tangents with MikkTSpace, keeps up to eight joint influences per vertex and stores morph targets as sparse deltas; a rig may hold up to 8,192 morphs, so 67 fit with room to spare ([animation](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/animation/README.md)). Because its GPU skinning refuses active morph targets, her actors skin on the CPU, uploading only changed ranges, until the fork's GPU morph pass is measured faster ([skinning](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/skinning.md)). MetaHuman is the fallback for steps 1 to 3: since Unreal Engine 5.6 it falls under the standard Unreal EULA and may ship in other engines ([CG Channel](https://www.cgchannel.com/2025/06/you-can-now-sell-metahumans-or-use-them-in-unity-or-godot/)).

**Likeness and consent.** A real person's face is used only with a signed release covering the game, its marketing and changes to the likeness; without one, the face is synthetic. Reference photos and releases stay outside the repository.

## Waist-length strand hair

Guide strands are simulated on the GPU every step and drive many more interpolated render strands, the split production engines use: Frostbite reported about a 5x gain from simulating roughly a tenth of the strands ([SIGGRAPH 2019](https://www.advances.realtimerendering.com/s2019/hair_presentation_final.pdf)). The pitch's 2,048 guides driving 125,000 render strands (about 61 per guide) sit between the roughly 100,000 hairs of an average head and the 150,000 listed for blondes ([Healthline, after Harvard BioNumbers](https://healthline.com/health/how-many-hairs-on-a-human-head)). For scale, Frostbite's long-hair test simulated and drew 10,000 strands of 24 points each in 4.7 ms of physics and 4.5 ms of rendering on a PS4, so the full count is proven on target GPUs in the hair sprint, not assumed.

**Length and cross-section.** Waist length measured from the crown is 61 to 63.5 cm on the three women, 158 to 170 cm tall, in Robbins's panel; measured from the front hairline it is 12.7 cm more ([Robbins 2003](https://library.scconline.org/v054n04/49)). Strands from the front hairline are therefore longer than strands from the nape, so every end reaches the same waist line. Cross-sections are elliptical: Blender's Huang model recommends an aspect ratio of 0.65 to 0.9 for Caucasian hair ([Blender manual](https://www.blender.org/manual/en/render/shader_nodes/shader/hair_principled.html)).

| Part | Method | Source |
| --- | --- | --- |
| Inextensibility | Dynamic Follow-The-Leader: zero stretch in one iteration per step, with a velocity correction scaled by s\_damping, which the paper suggests near 0.9 | [Müller, Kim and Chentanez 2012](https://matthias-research.github.io/pages/publications/FTLHairFur.pdf) |
| Fast root motion | Root acceleration propagated toward the tip with a 0-to-1 weight, so jumps, slides and tether yanks never stretch strands | TressFX sudden shock handling ([GPUOpen](https://gpuopen.com/tressfx-4-simulation-changes/)) |
| Body collision | Signed distance fields of her body and hands, rebuilt every frame from the skinned mesh | TressFX 4 ([GPUOpen](https://gpuopen.com/tressfx-4-simulation-changes/)) |
| Style | Shape constraints pulling each guide toward its rest groom | Groom keeps its part and fall at a run |
| Air | Drag against the air velocity relative to each segment (run speed plus wind), with divergence-free curl-noise gusts | Strands simulate in world space, so turning the run path yields the centripetal sweep the pitch asks for |
| Volume | Density-grid repulsion between neighboring strands | Stops long hair collapsing into a sheet |

The solver runs on fixed sub-steps from the simulation clock, in compute on both builds. RaySynapse has no hair and keeps hair work on hold, so the solver and the strand pass are the game's own Slang, compiled to DXIL and WGSL, and the strands draw into the Pipeline's HDR and motion targets before the temporal resolve through a pass hook the fork adds. GPU float results differ between devices, so gameplay and replays never read hair state.

**Shading.** The reference is Frostbite's: a far-field Marschner model with R, TT and TRT lobes and melanin-driven absorption, dual scattering for light that passes through many fibers, and four-layer deep opacity maps for self-shadowing. Light hair absorbs little, so its transmitted lobes and multiple scattering carry much of its color; Kajiya-Kay, which has neither, is kept only for the lowest preset. Color is calibrated against Blender's Principled Hair BSDF (Chiang model, default IOR 1.55), whose presets put blonde at melanin 0.25 and brown at 0.75: sandy brown-blonde sits between them with low melanin redness, matched to the approved reference in a side-by-side Cycles render.

**Rasterization.** Each strand is a camera-facing ribbon built in the vertex stage from the simulated points. A strand thinner than a pixel is widened to pixel size and its opacity reduced to keep coverage; Frostbite warns that widening alone makes hair look like "thicker spaghetti or straw". Coverage is resolved with dithered transparency under RaySynapse's temporal resolve and checked against a supersampled reference frame.

**Presets, not distance LOD.** She stays about 1.3 m from the camera, so hair detail is a preset rather than a distance switch. Lower presets draw fewer interpolated strands, each widened to hold coverage; the lowest uses hair cards on a CPU spring chain for adapters that miss the frame-time target with strands.

## The hand-hold rig

The camera is his eyes, and everything the player feels arrives through the linked arms, so the tether is a simulated constraint rather than an animation. She runs about 1.3 m ahead; with both arms near full reach that leaves little slack, so the stretch comes from shoulders and torso lean, and the hard limit is set from the two rigs' measured reach rather than a fixed number.

**Framing.** The pitch centers her lower half. The travel-photo trend the game parodies frames her back, shoulders, hair and outstretched arm against the landmark, and the camera follows that composition: her hair and reaching arm hold the center, and the landmark fills the space beyond her shoulder.

**Rig, in solve order.**

1. His arm and hers are two-bone IK chains (shoulder, elbow, wrist) that meet in an interlocked grip pose; RaySynapse's reach constraint solves each chain with an explicit pole.
2. Between the wrists sits an XPBD distance constraint: slack below rest length, compliant up to full reach, rigid at the limit. XPBD's total Lagrange multiplier gives a constraint-force estimate that can drive force-dependent effects and devices ([Macklin, Müller and Chentanez 2016](https://matthias-research.github.io/pages/publications/XPBD.pdf)); that estimate is the tension signal.
3. Strafe, jump and slide move his body. The constraint pulls her off her run line and drags the camera toward her, so a wide dodge yanks both.
4. Tension above a threshold triggers a look-back, and context picks the reaction from the protagonist table: shock when a hazard is close, panic at the limit, exhilaration after a near miss, amusement after a clean chain.

| Output | Driven by | Player control |
| --- | --- | --- |
| Camera pull and roll | Tension | Camera-motion slider down to 0 |
| Field of view | Speed | FOV slider, plus an FOV-kick slider down to 0 |
| Head-bob | Run cadence | Slider down to 0 |
| Camera shake | Impacts | Slider down to 0 |
| Chromatic aberration and motion blur | Chaos Meter | On/off toggles |
| Rumble | Tension on the strong (low-frequency) motors, impacts on the weak (high-frequency) motors | Haptics slider down to 0 |

**Comfort.** Xbox Accessibility Guideline 117 says to avoid camera shake, camera bobbing and motion blur or offer a way to turn them off, and to provide an adjustable field of view ([Microsoft](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117)). Every effect above ships with its control, and a reduced-motion preset sets them all to zero in one step. Lightning, plasma and signage follow WCAG 2.3.1: no more than three flashes in any one second unless the flashing area stays under 25% of a 10° visual field ([W3C](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html)); a flash limiter in the post stack enforces it.

**Haptics.** RaySynapse has no input layer, so each build drives rumble itself from one mixer that blends tension and impacts into a single effect per update. On Windows, XInput's left motor is the low-frequency rumble motor and the right the high-frequency one, each set from 0 to 65,535 ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/xinput/ns-xinput-xinput_vibration)). In the browser, `vibrationActuator.playEffect('dual-rumble', …)` takes `strongMagnitude` for the low-frequency motors and `weakMagnitude` for the high-frequency motors, and a new call overrides the one playing ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/GamepadHapticActuator/playEffect)). Chrome, Edge and desktop Safari from 16.4 support it; Firefox and Safari on iOS do not, and there rumble is simply absent ([caniuse](https://caniuse.com/mdn-api_gamepadhapticactuator_playeffect)).

## Seamless morphing and streaming

The run is one continuous track of chunks, and a stage change is a world-space dissolve between two sets that are both fully resident before it starts. Nothing compiles during a run; decoding runs off the frame, and uploads are capped per frame.

**Track.** Fixed-length chunks carry a stage tag. The spawner keeps the current chunk, the chunks ahead and a morph span where two stages overlap, and places hazards from a per-chunk seed so a run replays exactly. Positions use RaySynapse's grid coordinates, signed 64-bit cells plus double offsets, and the render origin moves with the camera, so float precision holds however far the run goes ([world coordinates](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/world/README.md)).

**Curvature.** A vertex-stage bend lowers each projected position by the square of its distance ahead, so new chunks rise over a horizon instead of popping in. The bend is visual only: physics, hazards and the tether run on the flat track, and shading uses the flat world position too, so shadow maps, probe-grid lookups and DXR rays all agree with the geometry they were built from. RaySynapse's own bend deforms one flexible mesh, so this is a fork patch in the scene pass, matched in the game's strand pass. It bends the previous frame's projected position as well, or motion vectors smear the horizon under the temporal resolve.

**Dissolve.** Inside the morph span each fragment compares world-space noise plus its distance from a seam ahead against a threshold that sweeps toward the player. The outgoing set discards fragments past the threshold and the incoming set discards those short of it, so both stay opaque, nothing needs sorting, and the temporal resolve smooths the dithered edge. A thin emissive rim marks the seam. The discard is a second fork patch, applied in the scene, shadow and light passes alike so a dissolved surface casts no shadow, and probe light blends between the two stages' grids by the same threshold.

| Hitch source | Fix |
| --- | --- |
| Pipeline creation | Every pipeline state, including the game's extension passes, is built when the renderer is created; the Direct3D 12 disk cache shortens later launches |
| Pack decoding | RaySynapse's asset stream decodes on a worker thread natively and in bounded steps in the browser, never touching the live scene |
| Geometry and texture upload | Mesh pages and texture replacement with a per-frame byte limit, published on the render thread ahead of the morph span |
| Scene topology | Streamed meshes reuse reserved pages, so the renderer is never rebuilt during a run |
| Allocation | Pooled hazards, particles and audio voices; no allocation in the update loop |
| Disposal | The outgoing stage's pages are released only after its dissolve has finished |
| Probe-grid solve | Traced off the frame; only a small 3D-texture upload reaches it, and a chunk whose live solve is late goes resident on its baked grid |

Sources: [streaming](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/streaming.md), [loading](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/loading.md), [pipeline cache](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/pipeline-cache.md). Each texture replacement request may charge up to 96 MiB of padded image data, and the device holds at most 512 MiB of replacements outstanding, so stage textures stream by chunk rather than by stage.

**Hosting.** The browser build deploys to GitHub Pages, which caps a published site at 1 GB, times out a deployment after 10 minutes and sets a soft bandwidth limit of 100 GB a month ([GitHub Docs](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits)). Pages ships a playtest texture tier fetched per stage. Full-resolution packs and the Windows player go to release assets, where each file must be under 2 GiB and GitHub limits neither a release's total size nor its download bandwidth ([GitHub Docs](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases)).

## The ten stages

Each stage keeps the pitch's hazards, anchored to how the place and the physics actually behave. Props in the cartoon tradition (anvils, rockets, giant springs) carry an original brand, Calamity Supply Co. as a placeholder, never ACME, the company from the Road Runner shorts ([Wikipedia](https://en.wikipedia.org/wiki/Acme_Corporation)).

| # | Stage | Accuracy anchor | Hazards, refined |
| --- | --- | --- | --- |
| 1 | Paris, golden hour | Daytime views of the Eiffel Tower are public domain; its illuminations are protected, and professional use of the lit tower needs SETE's authorization ([SETE](https://www.toureiffel.paris/en/business/use-image-of-eiffel-tower)). Golden hour keeps the lights off | Falling pianos, rolling wine barrels, swinging girders from a renovation scaffold |
| 2 | Cursed Temple | An invented ruin, not a real temple or sacred site | Rolling boulder, pendulum blades, dart walls, a collapsing floor |
| 3 | Sahara | Quicksand is about twice as dense as a person, so a body sinks to about the waist and no further; struggling makes it worse ([National Geographic](https://www.nationalgeographic.com/science/article/quicksand-science-why-it-traps-how-to-escape/)) | Sandstorm wall, tumbling boulders, quicksand that slows and holds rather than swallows |
| 4 | Tokyo | Shinkansen routes are fully grade-separated from road traffic and run on viaducts and through tunnels ([Wikipedia](https://en.wikipedia.org/wiki/Shinkansen)), so the bullet train passes on a viaduct beside the course, never across a street | Toppling arcade cabinets, Shibuya scramble crowds, vending machines, the viaduct train, an original kaiju |
| 5 | Miami Beach | Art Deco frontage and lifeguard towers set the read; debris travels with the hurricane wind, not toward the camera by default | Speedboats, flying umbrellas, wind-borne debris |
| 6 | Australia | Red kangaroos gather in mobs and pass 56 km/h ([NSW National Parks](https://nationalparks.nsw.gov.au/plants-and-animals/red-kangaroo)); Australians say bushfire | A crossing mob, boulders, a bushfire wall |
| 7 | St. Petersburg | [Mostotrest](https://mostotrest-spb.ru/news/utverzhden-grafik-razvodki-mostov-na-2026-god-1670) lists a first opening of Palace Bridge at 01:10 on scheduled navigation nights. A June White Night can include the opening. [Admiralty Embankment](https://en.mostotrest-spb.ru/embankments/admiraltejskaya-naberezhnaya) has a high granite parapet and the landing with copper lions. | [White Night](references/neva.md) imagines a rolling sphere at the pier and one Asteroid hitting open water. The swell lifts a fictional mooring deck. |
| 8 | Antarctica | Glacier ice looks blue because it absorbs red light, and the longer the path, the bluer it looks ([USGS](https://www.usgs.gov/faqs/why-glacier-ice-blue)) | Ice caves, avalanches, crevasses, calving icebergs |
| 9 | Skydiving | Belly-to-earth terminal velocity is about 200 km/h; head-down, 240 to 290 km/h ([Wikipedia](https://en.wikipedia.org/wiki/Speed_skydiving)) | Cloud banks, lightning within the flash limit, cargo crates under canopies, other skydivers |
| 10 | Space station finale | The ISS averages about 420 km up at 17,500 mph ([NASA](https://www.nasa.gov/wp-content/uploads/2023/06/lg-2023-05-010-jsc-iss-litho-updates.pdf)); vacuum carries no sound, so breaches are heard through suit and hull | Hull breaches, a debris field, re-entry plasma around a heat-shielded capsule, then the jump home |

**Out of bounds.**

- The temple stage's film hero: no name, hat or whip.
- Existing studio monsters in Tokyo; the kaiju is an original design.
- The Eiffel Tower's night lighting in anything published.
- The real people behind the travel-photo trend: no names, hashtags or recreations of their photos.
- Churches, cathedrals and sacred sites as destruction targets, including St. Petersburg's cathedrals and Uluru.
- Real brands and logos on props, vehicles and storefronts.

## Sound

RaySynapse has no audio dependency, so sound is game code with two backends: XAudio2 on Windows and the Web Audio API in the browser, as in RaySynapse's own fire example ([The Last Coal audio](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/examples/last-coal/audio/README.md)). The mix, Doppler and score logic are shared C++; only playback differs.

**Spatial audio.** In the browser, `PannerNode` with `panningModel: 'HRTF'` convolves each source with impulse responses measured on human subjects; the default, `equalpower`, is simple and efficient ([MDN](https://developer.mozilla.org/docs/Web/API/PannerNode/panningModel)). On Windows, Microsoft Spatial Sound renders positioned audio objects through whatever format the player has turned on, such as Windows Sonic for Headphones; with none turned on, the dynamic object count it reports is 0, and the game falls back to stereo panning ([Microsoft](https://learn.microsoft.com/windows/win32/coreaudio/spatial-sound)). Hazards, her voice and his footsteps are spatial; beds and crowds stay stereo.

**Doppler.** Web Audio no longer has a Doppler effect: the W3C Audio group removed it because it never handled smooth changes of position and velocity ([Chromium intent, 2014](https://groups.google.com/a/chromium.org/g/blink-dev/c/-1SI1GoHYO8)). Shared code computes the classical shift once for both builds and applies it as a frequency ratio, through `playbackRate` in Web Audio and the source voice's frequency ratio in XAudio2, gliding rather than stepping:

```latex
f' = f \, \frac{c + v_{l}}{c - v_{s}}
```

Here v\_l is the listener's speed toward the source, v\_s the source's speed toward the listener, and c about 343 m/s in air at 20 °C. In orbit there is no air, so there is no Doppler and nothing reaches the ear except through suit and hull.

**Adaptive score.** Tempo follows the Chaos Meter by switching, on the next bar line, between stems recorded at fixed tempo tiers, rather than time-stretching one mix. Each build schedules switches on its own audio clock: `AudioContext.currentTime` with a short look-ahead timer in the browser, the pattern in [A tale of two clocks](https://web.dev/articles/audio-scheduling), and the voices' played-sample counts on Windows, so a frame hitch never moves a downbeat. Loops play from sample-exact points because lossy encoders pad the start and end of a file. The pitch's arc of accordion, percussion, synthwave and zero-G choir stays; “tribal percussion” becomes named instruments, such as frame drums and low brass for the temple and desert-blues guitar with hand drums for the Sahara.

**Mix.** Her voice ducks the score, impacts duck ambience, and effects, voice and music each have their own volume control.

## Performance and testing

Performance is measured on real GPUs and correctness is checked in CI without one. RaySynapse's own gate is a useful template: on an RTX 4090 at 1672 × 941 with four samples, each trial must hold GPU p95 at or under 16.67 ms and p99 under 20 ms, and CPU submission p95 at or under 4 ms ([qualification](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/qualification.md)). The game keeps those frame-time targets but measures them on the reference machines the owner names, never on content limits.

**Measure.**

- Per-pass GPU times on both builds, split into hair simulation, hair drawing, skin scattering, the light and scene passes, the resolve and the display finish; the probe solver reports each solve's time and any solve that missed its chunk.
- Each stage has a fixed-seed autoplay run that logs frame-time percentiles (p50, p95, p99) and long frames per minute, on Direct3D 12 and in Chromium.
- Perf runs refuse a software adapter: Direct3D 12 players already skip software adapters, and the browser checks `adapter.info.isFallbackAdapter`, as Chromium's own WebGPU perf tests do ([Chromium commit](https://chromium.googlesource.com/chromium/src/+/b8e3efc5a6567a236256fc1eeaa5529e108d417e)).

**Scale.**

- RaySynapse renders at an internal size separate from the HUD (`scaledTarget`), but changing that size clears every target to black ([frame stats](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/frame-stats.md)), so render scale is set at start-up and from the menu, never during a run.
- Presets (Performance, Balanced, High, Cinematic) set render scale, scene samples, strand count, shadow pages, DXR reflections and live probe solves. During a run, measured frame time trims only what leaves the targets alone (strand count, live solves and DXR reflections), with hysteresis so the settings do not oscillate.

| Test | Runs on | Checks |
| --- | --- | --- |
| Unit and simulation | CTest in CI, native and under Node for the WebAssembly build | Fixed-step determinism, tether solver, spawner seeds, Doppler math; one seeded route hashed on both builds |
| Light transport | CTest in CI | The closed-box and open-sky cases against their exact irradiance; repeat solves bit-identical; no negative irradiance after deringing |
| Smoke, WebGPU build | Headless Chromium on SwiftShader in CI, with the flags Emscripten's CI uses ([Emscripten](https://chromium.googlesource.com/external/github.com/emscripten-core/emscripten/+/refs/heads/webgpu_testing%5E%21/)) | Pipelines build, compute runs, frames render; the fallback adapter is allowed only in this test mode |
| Smoke, Direct3D 12 build | The owner's GPU machine or a self-hosted runner | RaySynapse refuses software adapters, so hosted runners without a GPU cannot draw a frame |
| Visual regression | The owner's GPU machine | Fixed seed and camera path on both builds, compared within a tolerance; RaySynapse claims no visual parity between its two APIs |
| Hair | The owner's GPU machine | Strand length holds through a jump, slide and yank sequence; no strands inside the body |
| Comfort | Frame capture | Flashes per second within WCAG 2.3.1 in lightning and plasma; the reduced-motion preset zeroes every camera effect |

## Sources

Pages opened for this document, grouped by section.

**Engine and platforms**

- [RaySynapse README](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/README.md), [build and limits](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/build.md), [production roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md), [test log](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/progress.md), [qualification](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/qualification.md), [versions](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/releases.md), [NOTICES](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/NOTICES.md) and [contributor guidance](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/AGENTS.md), RaySynapse at commit 059f0b5, 19 December 2026
- [Device guide](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/README.md), [Direct3D 12 adapter](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/d3d12/README.md), [WebGPU device](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/webgpu/README.md), [pipeline cache](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/pipeline-cache.md), [frame stats](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/frame-stats.md) and [drawing coverage](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/drawing.md), RaySynapse
- [Animation](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/animation/README.md), [GPU skinning](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/skinning.md), [mesh streaming](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/streaming.md), [loading](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/loading.md) and [world coordinates](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/world/README.md), RaySynapse
- [CI workflow](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/.github/workflows/ci.yml), RaySynapse
- [WebGPU is now supported in major browsers](https://web.dev/blog/webgpu-supported-major-browsers), web.dev, 25 November 2025
- [What's New in WebGPU, Chrome 144](https://developer.chrome.com/blog/new-in-webgpu-144), Chrome for Developers, 7 January 2026
- [What's New in WebGPU, Chrome 147–148](https://developer.chrome.com/blog/new-in-webgpu-147-148), Chrome for Developers, 22 April 2026
- [Firefox 147 release notes for developers](https://developer.mozilla.org/en-US/Firefox/Releases/147), MDN, 13 January 2026
- [GPU for the Web Community Group, activity in 2026](https://www.w3.org/groups/cg/gpu/activity/2026/), W3C

**Light**

- [Local probes](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/local-probes.md), [weather](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/weather.md), [display finish](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/finish.md), [Studio controls](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/controls.md) and [lens effects](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/game-optics.md), RaySynapse
- [ADR 0006: Desktop Ultra lighting and cat shadows](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/docs/decisions/0006-ultra-cafe-lighting.md) and [ADR 0007: A local clock for the café sky](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/docs/decisions/0007-local-daylight.md), Tuxedo Cafe repository, commit f83dd5d
- [src/render/gi](https://github.com/creditunionfruitfly/tuxedocafe/tree/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/src/render/gi), Tuxedo Cafe's tracer, worker, field and shader at commit f83dd5d
- [An Efficient Representation for Irradiance Environment Maps](https://graphics.stanford.edu/papers/envmap/), Ramamoorthi and Hanrahan, SIGGRAPH 2001
- [Deringing Spherical Harmonics](https://www.activision.com/cdn/research/Deringing_Spherical_Harmonics_PPS_V2.pdf), Sloan, SIGGRAPH Asia 2017 Technical Briefs
- [Floating point: implementation-defined behavior](https://gcc.gnu.org/onlinedocs/gcc/c-implementation-defined-behavior/floating-point.html), GCC manual

**Protagonist and hair**

- [ARFaceAnchor.BlendShapeLocation](https://developer.apple.com/documentation/arkit/arfaceanchor/blendshapelocation), Apple Developer
- [Viseme reference](https://developers.meta.com/horizon/documentation/unity/audio-ovrlipsync-viseme-reference/), Meta for Developers
- [Facial Action Coding System](https://en.wikipedia.org/wiki/Facial_Action_Coding_System), Wikipedia
- [Separable Subsurface Scattering](https://www.cg.tuwien.ac.at/research/publications/2015/Jimenez_SSS_2015), Jimenez et al., Computer Graphics Forum 2015
- [Blue eyes](https://en.wikipedia.org/wiki/Blue_eyes), Wikipedia
- [Eye Shader](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@15.0/manual/eye-shader.html), Unity HDRP manual
- [You can now sell MetaHumans, or use them in Unity or Godot](https://www.cgchannel.com/2025/06/you-can-now-sell-metahumans-or-use-them-in-unity-or-godot/), CG Channel, 4 June 2025
- [Strand-based Hair Rendering in Frostbite](https://www.advances.realtimerendering.com/s2019/hair_presentation_final.pdf), Tafuri, SIGGRAPH 2019
- [How many hairs are on a human head?](https://healthline.com/health/how-many-hairs-on-a-human-head), Healthline
- [Scalp hair length II](https://library.scconline.org/v054n04/49), Robbins, Journal of Cosmetic Science 54(4), 2003
- [Principled Hair BSDF](https://www.blender.org/manual/en/render/shader_nodes/shader/hair_principled.html), Blender manual
- [Fast Simulation of Inextensible Hair and Fur](https://matthias-research.github.io/pages/publications/FTLHairFur.pdf), Müller, Kim and Chentanez, VRIPHYS 2012
- [TressFX 4 simulation changes](https://gpuopen.com/tressfx-4-simulation-changes/), AMD GPUOpen

**Rig, comfort, streaming and sound**

- [XPBD: Position-Based Simulation of Compliant Constrained Dynamics](https://matthias-research.github.io/pages/publications/XPBD.pdf), Macklin, Müller and Chentanez, MIG 2016
- [Xbox Accessibility Guideline 117](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117), Microsoft
- [Understanding SC 2.3.1: Three Flashes or Below Threshold](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html), W3C
- [GamepadHapticActuator: playEffect()](https://developer.mozilla.org/en-US/docs/Web/API/GamepadHapticActuator/playEffect), MDN, and [support table](https://caniuse.com/mdn-api_gamepadhapticactuator_playeffect), caniuse
- [GitHub Pages limits](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits) and [About releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases), GitHub Docs
- [PannerNode: panningModel](https://developer.mozilla.org/docs/Web/API/PannerNode/panningModel), MDN
- [Intent to Deprecate: WebAudio doppler effect](https://groups.google.com/a/chromium.org/g/blink-dev/c/-1SI1GoHYO8), blink-dev, December 2014
- [A tale of two clocks](https://web.dev/articles/audio-scheduling), Chris Wilson, web.dev
- [WebGPU perf test runtime fixes](https://chromium.googlesource.com/chromium/src/+/b8e3efc5a6567a236256fc1eeaa5529e108d417e), Chromium commit, 18 November 2025
- [Emscripten CI WebGPU flags](https://chromium.googlesource.com/external/github.com/emscripten-core/emscripten/+/refs/heads/webgpu_testing%5E%21/), Emscripten
- [XINPUT\_VIBRATION structure](https://learn.microsoft.com/en-us/windows/win32/api/xinput/ns-xinput-xinput_vibration), Microsoft Learn
- [Spatial Sound](https://learn.microsoft.com/windows/win32/coreaudio/spatial-sound), Microsoft Learn
- [Mix the fire](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/examples/last-coal/audio/README.md), RaySynapse's XAudio2 and Web Audio example

**Stages**

- [Acme Corporation](https://en.wikipedia.org/wiki/Acme_Corporation), Wikipedia
- [The Eiffel Tower image](https://www.toureiffel.paris/en/business/use-image-of-eiffel-tower), SETE
- [Quicksand science](https://www.nationalgeographic.com/science/article/quicksand-science-why-it-traps-how-to-escape/), National Geographic, 28 September 2005
- [Shinkansen](https://en.wikipedia.org/wiki/Shinkansen), Wikipedia
- [Red kangaroo](https://nationalparks.nsw.gov.au/plants-and-animals/red-kangaroo), NSW National Parks
- [List of bridges in Saint Petersburg](https://en.wikipedia.org/wiki/List_of_bridges_in_Saint_Petersburg), Wikipedia
- [Why is glacier ice blue?](https://www.usgs.gov/faqs/why-glacier-ice-blue), USGS
- [Speed skydiving](https://en.wikipedia.org/wiki/Speed_skydiving), Wikipedia
- [International Space Station lithograph](https://www.nasa.gov/wp-content/uploads/2023/06/lg-2023-05-010-jsc-iss-litho-updates.pdf), NASA
