import assert from "node:assert/strict";
import { NodeIO } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { mkdirSync, readFileSync, existsSync, writeFileSync } from "node:fs";
import { resolve, join } from "node:path";
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { compileScene } from "../../extern/raysynapse/engine/assets/gltf.mjs";
import { extension, topLevels, fullStage } from "./detail.mjs";
import { radiance, texture, transcoder } from "../../extern/raysynapse/engine/assets/textures.mjs";
import { inspect, inputFile } from "./library.mjs";

const work = resolve("out/stages");
const { textures, materials } = JSON.parse(readFileSync("data/paris.json"));
const inputs = await inspect();
assert(process.env.BASIS_UNIVERSAL, "Set BASIS_UNIVERSAL as in tools/character/README.md");
const base = resolve(process.env.BASIS_UNIVERSAL);
const basisDirectory = join(base, "webgl/transcoder/build");
const tool = join(base, "bin", process.platform === "win32" ? "basisu.exe" : "basisu");
const cache = join(work, "cache");
mkdirSync(cache, { recursive: true });

function encode(id, kind, native = false) {
  const alpha = kind === "canopy";
  const source = alpha ? "art/stages/paris/canopy.png"
    : id === "Impressions" ? "art/stages/paris/editions.png" : inputFile(id, kind);
  const filter = kind === "nor_gl" ? ["-normal_map", "-mip_renorm"]
    : kind === "Diffuse" || alpha ? ["-mip_srgb"] : ["-linear"];
  const side = String(native || id === "cobblestone_pavement" || alpha ? textures.closeSide : textures.kitSide);
  const args = ["-ktx2", "-uastc", "-mipmap", ...(alpha ? [] : ["-no_alpha"]), ...filter,
    "-resample", side, side, "-max_threads", "1"];
  const key = createHash("sha256").update(readFileSync(source)).update(JSON.stringify(args)).digest("hex");
  const dest = join(cache, key + ".ktx2");
  if (!existsSync(dest)) execFileSync(tool, [...args, "-file", source, "-output_file", dest]);
  return new Uint8Array(readFileSync(dest));
}

if (process.argv.includes("--native")) {
  const scene = readFileSync("assets/stages/paris.pack");
  const basis = await transcoder(basisDirectory);
  const bytes = topLevels(scene, ({ name, sky, format, w, h }) => {
    if (sky) return readFileSync(join(work, "sky-native.f16"));
    const [id, kind] = name.split("-");
    const image = texture(basis, {
      getImage: () => encode(id, kind, true), getMimeType: () => "image/ktx2",
    }, kind === "Diffuse");
    assert.deepEqual([image.width, image.height, image.format], [w * 2, h * 2, format]);
    return image.mips[0];
  });
  const full = fullStage(scene, bytes);
  writeFileSync(extension, bytes);
  console.log("Native levels", bytes.length, "bytes. Full stage", full.length, "bytes.");
  process.exit(0);
}

if (process.argv.includes("--cache")) {
  for (const { id, maps, tile } of materials) {
    if (!tile) continue;
    for (const [kind] of maps) encode(id, kind);
    console.log("Prepared", id);
  }
  process.exit(0);
}

const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
const doc = await io.read(join(work, "paris.glb"));
const maps = new Map();
for (const material of doc.getRoot().listMaterials()) {
  const { surface, strength } = material.getExtras();
  if (material.getName() === "Canopy") {
    const record = doc.createTexture("Foliage").setImage(readFileSync("art/stages/paris/canopy.png"))
      .setMimeType("image/png");
    material.setBaseColorTexture(record).setAlphaMode("MASK");
    maps.set(record.getName(), { record, kind: "canopy", surface: "Canopy" });
  }
  if (material.getName() === "Impressions") {
    const record = doc.createTexture("Editions-Diffuse")
      .setImage(readFileSync("art/stages/paris/editions.png")).setMimeType("image/png");
    material.setBaseColorTexture(record);
    maps.set(record.getName(), { record, kind: "Diffuse", surface: material.getName() });
  }
  if (!surface) continue;
  assert(inputs.has(surface), "Unknown map " + surface);
  function image(kind) {
    const name = surface + "-" + kind;
    if (!maps.has(name)) {
      const record = doc.createTexture(name).setImage(readFileSync(inputFile(surface, kind))).setMimeType("image/jpeg");
      maps.set(name, { record, kind, surface });
    }
    return maps.get(name).record;
  }
  material.setBaseColorTexture(image("Diffuse")).setNormalTexture(image("nor_gl"))
    .setNormalScale(strength).setMetallicRoughnessTexture(image("arm")).setOcclusionTexture(image("arm"));
}
const source = join(work, "surfaces.glb");
await io.write(source, doc);

function daylight() {
  const width = textures.skySide, height = width / 4;
  const data = readFileSync(join(work, "sky.f32"));
  assert.equal(data.length, width * height * 4 * Float32Array.BYTES_PER_ELEMENT);
  const pixels = new Float32Array(data.buffer, data.byteOffset, width * height * 4);
  return { name: "Sky radiance", ...radiance({ width, height, pixels }) };
}

const file = resolve("assets/stages/paris.pack");
const stats = await compileScene(source, file, {
  basisDirectory,
  prepareTextures(images) {
    for (const item of images) {
      const { surface, kind } = maps.get(item.getName());
      item.setImage(encode(surface, kind)).setMimeType("image/ktx2");
    }
  },
  extraTextures: [daylight],
});
console.log(file, stats);
