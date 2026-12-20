# Character contact

The two rigs share one visibility bake. From a configured CPU checkout, run

```sh
cmake --build --preset cpu --target bake-contact
out/cpu/bake-contact assets/character assets/character/visibility.pack
```

Rebuild when a pose, cue, body surface or vertex order changes. The file starts with the eight bytes `HMHAO01\0`. Each hand holds one block for every cue and the final sample. Each block contains a linear byte per vertex in actor order, followed by the runner.

The baker traces a cosine-weighted hemisphere on both actors out to the fitted palm radius. It measures visibility, without any colour or lamp intensity. The player interpolates the two surrounding bakes and keeps the iris and globe colours. Very fast changes between cues and moving hair need separate contact evaluation.
