import { existsSync, globSync, readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import assert from "node:assert/strict";

export function sources(record, path) {
  const { _source, ...fields } = record;
  for (const [key, value] of Object.entries(fields)) {
    const location = `${path}.${key}`;
    if (value && typeof value === "object" && !Array.isArray(value)) {
      sources(value, location);
      continue;
    }
    const source = typeof _source === "string" ? _source : _source?.[key];
    assert(typeof source === "string" && source.trim(), `Missing _source for ${location}`);
    if (Array.isArray(value)) {
      for (const item of value.flat(Infinity)) if (item && typeof item === "object") sources(item, location);
    }
  }
}

function links(file) {
  const md = readFileSync(file, "utf8").replace(/```[\s\S]*?```/g, "");
  for (const [, href] of md.matchAll(/\]\(([^)\s]+)\)/g)) {
    if (/^https?:/.test(href)) { new URL(href); continue; }
    const [name, anchor] = decodeURIComponent(href).split("#");
    const target = name ? resolve(dirname(file), name) : file;
    assert(existsSync(target), `Missing link in ${file}: ${href}`);
    if (anchor && target.endsWith(".md")) {
      const slug = text => text.toLowerCase().replace(/[^\p{L}\p{N}\s_-]/gu, "").replaceAll(" ", "-");
      const headings = readFileSync(target, "utf8").matchAll(/^#+ (.+)$/gm);
      assert(Array.from(headings, m => slug(m[1])).includes(anchor), `Missing heading in ${file}: ${href}`);
    }
  }
}

if (import.meta.main) {
  const required = "run chaos tether hair comfort gi presets stages hazards input strings flags character".split(" ");
  const data = {};
  for (const file of globSync("data/**/*.json")) {
    const values = JSON.parse(readFileSync(file, "utf8"));
    sources(values, file);
    data[file.replaceAll("\\", "/").slice(5, -5)] = values;
  }
  for (const name of required) assert(Object.keys(data[name] ?? {}).length, `Missing data/${name}.json`);
  const { run, tether, flags, stages, comfort, presets } = data;
  assert.equal(data.strings.lead, "Her", "Use only Her in the player");
  assert(data.character.height_m > 0);
  for (const { size_px: [width, height], grip_px, crown_px } of data.character.framing) {
    for (const [x, y] of [grip_px, crown_px]) assert(x >= 0 && x < width && y >= 0 && y < height);
  }
  assert(run.hz === 60 && run.max_frame_seconds === 0.25 && run.speed_mps > 0 && run.autoplay_seconds === 30);
  assert(Number.isInteger(run.seed) && run.seed >= 0 && run.seed <= 0xffffffff);
  assert(tether.link_m > 0 && stages.chunk_m > 0 && stages.view.farClip > stages.view.nearClip);
  assert([1, 4].includes(presets[presets.active]?.scene_samples));
  assert(comfort.max_flashes_per_second <= 3);
  for (const [key, value] of Object.entries(comfort.reduced_motion))
    if (key !== "_source") assert(value === 0 || value === false, `Reduced motion enables ${key}`);
  for (const [key, value] of Object.entries(flags))
    if (key !== "_source") assert.equal(typeof value, "boolean", `Invalid flag ${key}`);
  for (const file of globSync(["*.md", "docs/**/*.md"])) links(file);
  console.log("Data sources, comfort defaults and local documentation links verified.");
}
