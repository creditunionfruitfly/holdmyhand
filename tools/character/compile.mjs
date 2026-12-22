import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { createHash } from "node:crypto";
import { compileRig } from "../../extern/raysynapse/engine/animation/gltf.mjs";
import { stitch } from "./seam.mjs";
import { skinMaps } from "./dermis.mjs";
import { bakeHands } from "./hands.mjs";

assert(process.env.BASIS_UNIVERSAL, "Set BASIS_UNIVERSAL to the pinned Basis Universal checkout");
const base = resolve(process.env.BASIS_UNIVERSAL);
const basisDirectory = join(base, "webgl/transcoder/build");
const basisu = join(base, "bin", process.platform === "win32" ? "basisu.exe" : "basisu");
const work = resolve("out/character");
const scratch = join(work, "textures");
mkdirSync(scratch, { recursive: true });

function encodeImage({ image, kind }, skin) {
  assert.equal(image.getMimeType(), "image/png");
  const key = image.getName();
  const replace = kind === "base" && skin.has(key);
  const bytes = replace ? skin.get(key) : image.getImage();
  if (replace) skin.delete(key);
  const file = join(scratch, createHash("sha256").update(bytes).update(kind).digest("hex"));
  writeFileSync(file + ".png", bytes);
  // Preserve linear tangent-space normals through mip generation and BC7 transcoding.
  const filter = kind === "normal" ? ["-normal_map", "-mip_renorm"]
    : kind === "base" ? ["-mip_srgb"] : ["-linear"];
  execFileSync(basisu, [
    "-ktx2", "-uastc", "-mipmap", "-no_alpha", ...filter,
    "-max_threads", "1", "-file", file + ".png", "-output_file", file + ".ktx2",
  ]);
  return image.setImage(new Uint8Array(readFileSync(file + ".ktx2"))).setMimeType("image/ktx2");
}

for (const actor of ["her", "runner"]) {
  const source = join(work, actor + ".glb");
  const input = actor === "her" ? await stitch(source, join(work, "joined.glb")) : source;
  const output = resolve("assets/character", actor + ".rig");
  const skin = await skinMaps(input);
  const stats = await compileRig(input, output, {
    basisDirectory, texturePrefix: actor + "-", encodeImage: entry => encodeImage(entry, skin),
  });
  assert.equal(skin.size, 0, "unmatched skin maps");
  console.log(actor, stats);
}

bakeHands();
