<!-- Generated from AGENTS.md by .github/scripts/gen-pr-template.mjs -->

## Task and change

<!-- Link the task, name the flag and explain the change. -->

## Verification

<!-- Include commands, results, replay hash and visual or timing evidence as applicable. -->

## Owner sign-off

Check every applicable owner. The most specific path wins.

- [ ] **master** covers `/*`, `.github/**`, `data/**`, `docs/*.md`, `docs/sprints/**`, `docs/tasks/**`, `docs/reference/**`, `docs/perf/**`, `docs/decisions/**`, `tools/provenance/**`
- [ ] **engine** covers `extern/**`, `.gitmodules`, `src/platform/**`, `docs/engine/**`, `tools/engine/**`, `tests/smoke/**`
- [ ] **rendering** covers `src/render/**`, `src/hair/**`, `shaders/**`, `tools/bake/**`, `tests/gi/**`, `tests/visual/**`
- [ ] **gameplay** covers `src/core/**`, `src/input/**`, `src/run/**`, `src/rig/**`, `src/ui/**`, `src/save/**`, `tests/unit/**`, `tests/sim/**`
- [ ] **character** covers `art/character/**`, `art/concepts/**`, `src/character/**`, `assets/character/**`, `tools/character/**`, `tools/hair/**`
- [ ] **environment** covers `art/stages/**`, `docs/references/**`, `src/world/**`, `assets/stages/**`, `tools/stages/**`
- [ ] **audio** covers `audio/**`, `src/audio/**`, `assets/audio/**`, `tools/audio/**`

## Shared approvals

- [ ] `extern/**` requires engine, rendering
- [ ] `CMakeLists.txt` requires master, engine
- [ ] `CMakePresets.json` requires master, engine
- [ ] `.github/workflows/**` requires master, engine
- [ ] `src/platform/**` requires engine, gameplay, audio
- [ ] `src/hair/**` requires rendering, character
- [ ] `src/character/**` requires character, rendering, gameplay
- [ ] `src/rig/**` requires gameplay, character
- [ ] `src/world/**` requires environment, rendering, gameplay
- [ ] `src/audio/haptics.cpp` requires audio, gameplay
- [ ] `data/tether.json` requires gameplay, master
- [ ] `data/hair.json` requires character, rendering
- [ ] `data/gi.json` requires rendering, environment
- [ ] `data/presets.json` requires rendering, master
- [ ] `data/comfort.json` requires gameplay, rendering, master

## Definition of done

- [ ] The acceptance command passes and CI is green on all three jobs
- [ ] Owners of every touched path signed off
- [ ] Render, hair or skin changes include GPU pass times from a timing build on a reference machine
- [ ] Simulation changes update their tests and golden replays
- [ ] Works at `/holdmyhand/` in `pnpm serve` and in the Windows player; unfinished work is flagged
- [ ] Comfort controls, the reduced-motion preset and the flash limiter still work
- [ ] New constants cite a source or a measurement
- [ ] New assets have provenance, with a likeness release ID where a real face is involved; no borrowed IP
