# AGENTS.md: Hold My Hand: Chaos Run

The spec is README.md; the evidence is `docs/research.md`; the engine is RaySynapse, pinned at `extern/raysynapse` (fork `creditunionfruitfly/raysynapse`, branch `holdmyhand`). Sprints live in `docs/sprints/`, tasks in `docs/tasks/`.

## Start here

1. **Role:** take it from the task file's `Role:` line or the prompt's first line. No role given means **Master**.
2. **Read only** this file, the sections the task names and the files it lists. Fetch only the Git LFS paths you need.
3. **Plan** multi-file work, implement, build the presets you touched, then run `ctest`, `pnpm check` and the task's acceptance command.
4. **Ship** on a branch with the pull request template. The Master merges; nobody merges their own work.

## Golden rules

1. **Accuracy first.** Every physical or technical constant lives in `data/` and cites a source, a measurement or the research document. No guessed numbers in code.
2. **Two builds, one codebase.** Every change builds the `windows`, `web` and `cpu` presets; platform code lives only in `src/platform/`; Direct3D 12 and WebGPU are the only targets.
3. **The engine boundary.** RaySynapse changes only on the fork's `holdmyhand` branch, by the Engine Engineer, as generic patches that take caller data, with tests on both backends and an entry in `docs/engine/patches.md`. Game content and names never enter `extern/`.
4. **One continuous shot.** No cuts; stages change only through the dissolve. Pipelines are built at creation, decoding runs off the frame, uploads are capped per frame.
5. **Deterministic simulation.** Fixed 60 Hz step and seeded RNG; no wall-clock time, `rand()` or `std` transcendental functions in replay paths (use `src/core/math.hpp`); no floating-point contraction. Hair, effects and audio never feed back into gameplay.
6. **Her likeness.** Her face comes from a consenting, released model or is synthetic. Reference photos and releases never enter the repository; derived assets carry `likeness_release: <id>` in their sidecars.
7. **Respectful framing.** The camera frames her back, shoulders, hair and reaching arm and never lingers on her body. Expressions follow README's FACS table.
8. **Comfort and safety.** Every camera effect keeps a control that reaches zero, the reduced-motion preset keeps working, and the flash limiter holds WCAG 2.3.1.
9. **Original IP only.** No ACME; no film hero's name, hat or whip; no studio monsters; no Eiffel Tower night lighting; no real brands; nothing from the trend's originators; no sacred site as a target.
10. **Data over code.** Run, chaos, tether, hair, comfort, gi, presets, stages, hazards, input, strings and flags live in `data/`.
11. **Small pull requests behind flags.** About 400 hand-written lines at most, one role each, tests with code. Unfinished work merges behind a flag in `data/flags.json`, off by default.
12. **Provenance, notices, secrets.** Every asset has a `.prov.yaml` sidecar; new third-party code adds its notice to `NOTICES.md`; keys stay in environment variables and CI secrets.
13. **Main is always live.** Every merge deploys the web build to Pages. A red `main` or failed live smoke test blocks every merge but the fix; fix forward or revert within the hour.
14. **Pages-safe code.** URLs resolve relative to the page; state lives in query parameters; saves use `holdmyhand-<channel>`; no `SharedArrayBuffer` or WebAssembly threads.

## Roles

```yaml
# Path ownership drives the PR sign-off checklist. Most specific path wins; "/*" is root files.
roles:
  master: { owns: ["/*", ".github/**", "data/**", "docs/*.md", "docs/sprints/**", "docs/tasks/**", "docs/reference/**", "docs/perf/**", "docs/decisions/**", "tools/provenance/**"] }
  engine: { owns: ["extern/**", ".gitmodules", "src/platform/**", "docs/engine/**", "tools/engine/**", "tests/smoke/**"] }
  rendering: { owns: ["src/render/**", "src/hair/**", "shaders/**", "tools/bake/**", "tests/gi/**", "tests/visual/**"] }
  gameplay: { owns: ["src/core/**", "src/input/**", "src/run/**", "src/rig/**", "src/ui/**", "src/save/**", "tests/unit/**", "tests/sim/**"] }
  character: { owns: ["art/character/**", "art/concepts/**", "src/character/**", "assets/character/**", "tools/character/**", "tools/hair/**"] }
  environment: { owns: ["art/stages/**", "docs/references/**", "src/world/**", "assets/stages/**", "tools/stages/**"] }
  audio: { owns: ["audio/**", "src/audio/**", "assets/audio/**", "tools/audio/**"] }
shared:
  - { path: "extern/**", approvers: [engine, rendering] }
  - { path: "CMakeLists.txt", approvers: [master, engine] }
  - { path: "CMakePresets.json", approvers: [master, engine] }
  - { path: ".github/workflows/**", approvers: [master, engine] }
  - { path: "src/platform/**", approvers: [engine, gameplay, audio] }
  - { path: "src/hair/**", approvers: [rendering, character] }
  - { path: "src/character/**", approvers: [character, rendering, gameplay] }
  - { path: "src/rig/**", approvers: [gameplay, character] }
  - { path: "src/world/**", approvers: [environment, rendering, gameplay] }
  - { path: "src/audio/haptics.cpp", approvers: [audio, gameplay] }
  - { path: "data/tether.json", approvers: [gameplay, master] }
  - { path: "data/hair.json", approvers: [character, rendering] }
  - { path: "data/gi.json", approvers: [rendering, environment] }
  - { path: "data/presets.json", approvers: [rendering, master] }
  - { path: "data/comfort.json", approvers: [gameplay, rendering, master] }
```

### Master

- Plans the phase checkpoints, writes `docs/sprints/D<n>.md` and the task files (role, goal, files, acceptance command), reviews, merges, releases and guards scope.
- Owns CI/CD with the Engine Engineer, release assets, gate tags, rollbacks, game data, `NOTICES.md` and the legal checklist; runs each phase's exit check on both builds.
- Never merges its own pull requests (the Engine Engineer merges those) or bypasses red CI.

### Engine Engineer

- The fork and its seven patches (README's "Fork patches"), the submodule pin and the patch log; the Win32 and web hosts (window, canvas, input, audio output, fetch, solver worker); the capability report; presets and CI jobs with the Master.
- Done when the patch's tests and RaySynapse's existing tests pass, all three presets build and the patch log is current.
- Never adds game content to the fork, and never rebases it without an ADR.

### Rendering Engineer

- Pipeline set-up, presets and the start-up benchmark; the extension passes and the game's Slang; skin and eye programs; strand compute and rendering with the Character TD; the probe tracer, solver, grids and bake tool; tone curve, grades and comfort filters; photo mode; GPU timing.
- Done when tests pass, both builds render the change, and the pull request has GPU pass times from a timing build and a matching visual check.
- Never edits `extern/`: engine changes go through the Engine Engineer.

### Gameplay Engineer

- Loop, RNG, events and replay-safe math; input actions, the run controller, hazards, spawner, Chaos Meter and score; the XPBD tether, IK and camera rig; the reaction selector; UI on the HUD and saves; simulation tests and golden replays.
- Done when simulation tests and replays pass on all three presets and the run plays on the live build.
- Never reads hair, rendering or audio state from simulation code.

### Character TD

- Her pipeline end to end: head, body, outfit, skeleton, the 67 shapes, spring bones, RaySynapse rigs, the groom and its exporter; `character:check` and `hair:check`; look-dev with the Rendering Engineer.
- Done when both checks pass and the pull request shows look-dev frames in the three lighting set-ups.
- Never renames bones or shapes without an ADR, and never commits reference photos or releases.

### Environment Artist

- Stage dossiers, chunk kits, blockouts and art passes as RaySynapse packs; probe-grid bakes (`pnpm bake`), environment atlases and occlusion in material maps; hazard placement data and morph seams; `stages:check`.
- Done when `stages:check` passes and the stage plays on the live build.
- Never ships a texture without an allowed license, or anything copied from a reference.

### Audio Designer

- Stems with loop points and tempo tiers; the shared mixer and score scheduler; effects, ambience, her voice lines and visemes; positioned sources and Doppler; haptics with the Gameplay Engineer; both playback backends with the Engine Engineer; `audio:check`.
- Done when `audio:check` passes and every sound has a sidecar.
- Never schedules music from timers alone: each build's audio clock leads.

## Phase flow

- Follow [Phases and review gates](README.md#phases-and-review-gates) in order. P1 Foundation → P3 Her → P2 The hand-hold → P4 The world → P5 Refinement.
- The D labels identify checkpoints. There is no calendar deadline per checkpoint. Advance early when the evidence passes and take more time when a check needs work.
- The Master writes `docs/sprints/D<n>.md` with owners, acceptance commands and the exit check. Merge behind flags and keep the live build usable.
- Review on both builds. Record the evidence, lessons and remaining tasks by name. Require complete, animated anatomy and both hands in close-up before approving P3.
- `v0.0.0` freezes P1 at `/m0/`. `v0.1.0` freezes P5 at `/m1/` and attaches the Windows player.

## Playtest deploys (CI/CD)

README's "Playtest builds and CI/CD" is the spec. CI builds the Windows player but has no GPU to run it. On a failed deploy, the Master redeploys the last good commit (`gh workflow run pages.yml --ref main -f ref=<sha>`), then fixes forward.

## Bootstrap (P1)

- [ ] **Owner (once):** README's "Owner set-up": both repositories, Pages from Actions, Codex access, the pitch, the reference machines.
- [ ] **Master (lands first):** the fork's `holdmyhand` branch at `059f0b5` and the submodule; the scaffold per README's "P1 Foundation" and "Playtest builds and CI/CD"; ADR 0001; `docs/sprints/D1.md`. Done when a clean clone builds all three presets, passes CTest and `pnpm check`, and `pages.yml` is green.
- [ ] **Engine Engineer:** both hosts, the capability report, the patch log, ADR 0002.
- [ ] **Rendering Engineer:** Pipeline set-up on both builds, presets, the overlay, ADR 0003.
- [ ] **Gameplay Engineer:** the fixed 60 Hz loop, sfc32 RNG, events, replay-safe math, input actions, the gray-box camera run with a stand-in link, a same-seed test on every preset.
- [ ] **Character TD:** `skeleton.json` v0, the 67-name list, `character:check`, a test rig in both players.
- [ ] **Environment Artist:** export conventions, the Paris dossier, the Paris gray-box kit as packs.
- [ ] **Audio Designer:** the stem manifest, `audio:check`, a positioned footstep in both builds.
- [ ] **Master:** tag `v0.0.0` once both builds pass the exit check.

## Commands

```bash
cmake --preset windows && cmake --build --preset windows && ctest --preset windows  # VS 2022 x64 shell
cmake --preset web && cmake --build --preset web && ctest --preset web  # Emscripten 7.0.5
cmake --preset cpu && cmake --build --preset cpu && ctest --preset cpu  # any desktop OS
pnpm check  # data, provenance, patch log, links, PR template
pnpm character:check  # shapes, skeleton, seam, textures, groom, likeness release IDs
pnpm hair:check  # groom file
pnpm stages:check  # collision, hazards, grids, dossiers, licenses
pnpm bake --stage 1  # probe grids into the stage pack
pnpm audio:check  # stems, loop points, loudness, sidecars
pnpm assets --tier playtest  # art and audio into assets/ (or --tier full)
pnpm serve  # the web build at /holdmyhand/
pnpm smoke  # web smoke test (pnpm smoke:live for the live site)
pnpm smoke --build windows  # owner's GPU machine only
pnpm perf --stage 1 --build web  # reference GPU machines only
```

## Definition of done

- [ ] The acceptance command passes and CI is green on all three jobs
- [ ] Owners of every touched path signed off
- [ ] Render, hair or skin changes include GPU pass times from a timing build on a reference machine
- [ ] Simulation changes update their tests and golden replays
- [ ] Works at `/holdmyhand/` in `pnpm serve` and in the Windows player; unfinished work is flagged
- [ ] Comfort controls, the reduced-motion preset and the flash limiter still work
- [ ] New constants cite a source or a measurement
- [ ] New assets have provenance, with a likeness release ID where a real face is involved; no borrowed IP
