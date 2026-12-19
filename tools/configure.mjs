import { mkdirSync, readFileSync, writeFileSync } from "node:fs";

const out = process.argv[2];
const read = name => JSON.parse(readFileSync(`data/${name}.json`, "utf8"));
const { _source, sfc32, replay, ...run } = read("run");
const { view, palette, blockout, tower, name, chunk_m } = read("stages");
const { sunDirection, ...dimensions } = blockout;
const tether = read("tether"), presets = read("presets");
const { _source: source, ...strings } = read("strings");
const input = read("input");

// Compile the same source measurements into both players. No runtime filesystem reads.
const header = ["#pragma once", "namespace hmh::config {", "struct RGB { float r, g, b; };"];
function constants(type, values) {
  for (const [key, value] of Object.entries(values)) {
    if (key === "_source") continue;
    const fields = Array.isArray(value) ? value : [value];
    if (!/^[a-zA-Z]\w*$/.test(key) || !fields.every(Number.isFinite))
      throw new Error(`Invalid setting ${key}`);
    const numbers = fields.map(n => type === "float" || type === "RGB" ? `${n}${Number.isInteger(n) ? ".0" : ""}f` : n);
    header.push(`inline constexpr ${type} ${key}{${numbers.join(", ")}};`);
  }
}
constants("unsigned", {
  hz: run.hz, seed: run.seed, smokeTicks: run.autoplay_seconds * run.hz, ...sfc32, ...replay,
  width: view.width, height: view.height, samples: presets[presets.active].scene_samples,
  shadowSize: presets.shadow_resolution, chunks: Math.ceil(view.farClip / chunk_m) + 1
});
constants("double", { maxFrame: run.max_frame_seconds, speed: run.speed_mps, chunkMetres: chunk_m });
constants("float", {
  eyeHeight: run.eye_height_m, link: tether.link_m, ...tether.standIn, ...dimensions, ...tower,
  fov: view.fov, nearClip: view.nearClip, farClip: view.farClip
});
constants("float", { sunX: sunDirection[0], sunY: sunDirection[1], sunZ: sunDirection[2] });
constants("RGB", palette);
header.push("}");
mkdirSync(out, { recursive: true });
writeFileSync(`${out}/config.hpp`, header.join("\n") + "\n");
const web = { run, strings, stage: name, pauseKey: input.pause, view: { width: view.width, height: view.height } };
writeFileSync(`${out}/settings.mjs`, Object.entries(web)
  .map(([key, value]) => `export const ${key} = ${JSON.stringify(value)};\n`).join(""));
