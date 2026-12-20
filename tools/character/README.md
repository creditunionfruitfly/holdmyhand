# P3 character pipeline

`art/character/rig/performance.blend` is the editable actor library. In Blender 5.3.1, append its **Performance** scene to a clean file. The scene holds the rigs, meshes, packed material maps and two pairs of synchronized actions. The [groom](../hair/README.md) lives separately. Source files and GLB intermediates stay out of both players.

Use the NLA editor to solo the same track on both armatures and the Portrait shape keys. `performance-left` and `performance-right` refer to the runner's hand. Each clip starts at frame 0 and ends at 955 at 60 Hz. The timeline markers match [the data](../../data/performance.json). Motion is relative to the running lane. The runner has two arms and a complete pose skeleton so that the player can use his animated eye midpoint.

## Rebuild

Install both frozen lockfiles. Build [Basis Universal 1.60](https://github.com/BinomialLLC/basis_universal/tree/323239a6a5ffa57d6570cfc403be99156e33a8b0) with its matching web transcoder. Set `BASIS_UNIVERSAL` to that checkout outside the game. From the project root run

```sh
git lfs pull --include="art/character/rig/**,assets/character/**"
blender -b -t 1 --factory-startup --python-exit-code 1 -P tools/character/export.py
node tools/character/compile.mjs
pnpm character:check
```

The compiler aligns the head and neck after Blender quantizes split normals. Positions and binding weights must already agree. RaySynapse compiles the two skins and transcodes UASTC mip chains to BC7. The guard reads the resulting packs, checks the whole timeline and rejects any morph touching the neck seam or body. Continuous pose and contact checks use the engine's animation player.

The take uses the four reactions and blinks. The remaining facial shapes, including the 15 speech channels, are available for separate animation. No dialogue track is included.
