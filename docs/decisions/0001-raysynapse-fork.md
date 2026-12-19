# ADR 0001 — Pin RaySynapse to the game fork

Accepted for Day 1 by the project owner in [technical decisions D1 and D4](../../README.md#technical-decisions).

## Context

Both players need the same renderer. RaySynapse already has Direct3D 12 and WebGPU backends, but its alpha API is moving and the game needs extensions that upstream does not yet expose. Updating either backend independently would make a regression difficult to reproduce.

## Decision

Use [the public fork](https://github.com/creditunionfruitfly/raysynapse/tree/holdmyhand) on the `holdmyhand` branch. The submodule at `extern/raysynapse` starts at [059f0b58718fab3a8ef3ac75c763f11164610bba](https://github.com/creditunionfruitfly/raysynapse/commit/059f0b58718fab3a8ef3ac75c763f11164610bba). The gitlink fixes the renderer, shader sources, compiler helpers and CPU contracts for each game revision. Use `git submodule update --init` to reproduce the pin.

The game owns its hosts, loop, simulation, controls, scene data and sound. Day 1 uses the stock raster Pipeline on both backends. It requires no fork patch.

## Changes

1. The Engine Engineer develops generic changes on the fork's `holdmyhand` branch. Pass caller data through a public interface. Keep game types, names and assets in this repository.
2. Exercise the patch on Direct3D 12 and WebGPU and run existing engine tests. Offer the change upstream.
3. Update the gitlink in a reviewed game PR. Add one row per new commit to the [patch log](../engine/patches.md) with its full SHA, purpose, backend tests and upstream status. Obtain engine and rendering sign-off.
4. Run all three presets and `pnpm check`. The guard checks ancestry and the exact pinned range. Rebasing the fork requires a separate ADR that explains how the pin and history will migrate.

## Consequences

A game checkout has an extra clone step. Changes to the fork cannot silently change an existing build. To back out an incompatible update, restore the last working gitlink and the corresponding game changes in a reviewed fix.
