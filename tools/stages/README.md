# Building the Paris kit

Read [the dossier](../../docs/references/paris.md) and [the layout](../../data/paris.json) first. Coordinates use metres. In Blender, X points toward the river, Y along the course and Z up. After glTF export the runner travels down negative Z with Y up. Geometry must keep positive determinant, one UV set per material, the original object names and no external paths.

```sh
node tools/stages/library.mjs --download
```

The offline build verifies the SHA-256 of every CC0 input against the material catalogue. It reuses the local cache at `out/stages/library/`. The three surface maps are base colour, an OpenGL tangent-space normal, and linear occlusion, roughness and metalness. The separate sky uses a linear EXR. Keep these authoring inputs out of the player. See [credits](../../CREDITS.md) for each contributor and the [Poly Haven API terms](https://polyhaven.com/our-api) before using the download tool in a new production context.
